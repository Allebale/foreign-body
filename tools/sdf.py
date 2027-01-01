# Sculpting: shapes as distance fields, blended smoothly, turned into a mesh (marching cubes), made lighter, coloured.
import numpy as np, fast_simplification
from skimage.measure import marching_cubes
def L(v): return np.sqrt((v * v).sum(-1))
def A(*p): return np.array(p, float)
def smin(a, b, k):
    h = np.clip(.5 + .5 * (b - a) / k, 0, 1); return b * (1 - h) + a * h - k * h * (1 - h)
def smax(a, b, k): return -smin(-a, -b, k)
def sph(p, c, r): return L(p - A(*c)) - r
def ell(p, c, r):
    q = (p - A(*c)); r = A(*r); k0 = L(q / r); k1 = L(q / (r * r)); return k0 * (k0 - 1) / np.maximum(k1, 1e-6)
def cap(p, a, b, r0, r1=None):
    a, b = A(*a), A(*b); r1 = r0 if r1 is None else r1; pa = p - a; ba = b - a; h = np.clip((pa @ ba) / (ba @ ba), 0, 1); return L(pa - h[..., None] * ba) - (r0 + (r1 - r0) * h)
def chain(p, pts, rs, k=None):
    d = None
    for i in range(len(pts) - 1):
        e = cap(p, pts[i], pts[i + 1], rs[i], rs[i + 1]); d = e if d is None else (np.minimum(d, e) if k is None else smin(d, e, k))
    return d
def box(p, c, h, r=0):
    q = np.abs(p - A(*c)) - A(*h) + r; return L(np.maximum(q, 0)) + np.minimum(q.max(-1), 0) - r
def torus(p, c, n, R, r):
    n = A(*n) / np.linalg.norm(n); q = p - A(*c); y = q @ n; x = L(q - y[..., None] * n) - R; return np.sqrt(x * x + y * y) - r
def noise(p, s, seed=0):
    # smooth value noise from sums of turned waves (cheap, no lattice)
    r = np.random.default_rng(seed); o = 0
    for i in range(6):
        d = r.normal(size=3); d /= np.linalg.norm(d); o = o + np.sin((p @ d) / s * r.uniform(.8, 1.6) * 2 + r.uniform(0, 6.28) + 1.3 * np.sin((p @ r.normal(size=3)) / s * .7))
    return o / 6
class Mesh:  # P positions, N normals, C colours 0..1, I triangles
    def __init__(s, P, N, C, I): s.P, s.N, s.C, s.I = P, N, C, I
    def soup(s): return s.P[s.I], s.N[s.I], s.C[s.I]
def sculpt(f, lo, hi, step, tris=2000, colour=None, light=True, ao=None, side=None):
    lo, hi = A(*lo), A(*hi); n = np.ceil((hi - lo) / step).astype(int) + 1; g = np.stack(np.meshgrid(*[lo[i] + np.arange(n[i]) * step for i in range(3)], indexing='ij'), -1)
    d = np.stack([f(g[i]) for i in range(n[0])]); P, I, _, _ = marching_cubes(d, 0, spacing=(step,) * 3); P = P + lo
    if len(I) > tris: P, I = fast_simplification.simplify(P.astype('f4'), I.astype('i4'), target_reduction=1 - tris / len(I), agg=8)
    P = P.astype(float); e = step * .5; N = np.stack([f(P + A(*(e if j == i else 0 for j in range(3)))) - f(P - A(*(e if j == i else 0 for j in range(3)))) for i in range(3)], -1); N /= np.maximum(L(N), 1e-9)[:, None]
    # outward facing
    T = P[I]; fn = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); w = (fn * N[I].mean(1)).sum(-1) < 0; I = I.copy(); I[w] = I[w][:, ::-1]
    s = ao or (hi - lo).max() * .05; occ = np.ones(len(P))
    for k, h in ((.5, s * .5), (.3, s), (.2, s * 2)): occ -= k * np.clip(1 - f(P + N * h) / h, 0, 1)
    C = np.broadcast_to(A(*colour) if isinstance(colour, tuple) else colour(P, N, occ), P.shape).astype(float).copy()
    if light:
        key = N @ (A(.45, .75, .55) / np.linalg.norm((.45, .75, .55))); under = np.clip(-N[:, 1], 0, 1); C = C * (.42 + .58 * np.clip(key * .6 + .4, 0, 1))[:, None] * (.25 + .75 * np.clip(occ, 0, 1))[:, None] + under[:, None] * A(.16, .04, .01)
    return Mesh(P, N, np.clip(C, 0, 1 if light else 2), I)
