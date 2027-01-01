# The body's hollows as one distance field (negative: air). y up. All of it is moved by OFF at the very end.
# The way: stomach (z -3400..3400) - gullet, a shaft with a ramp round it - artery - heart - lung - windpipe, a shaft with ledges -
# then back over the top of all that: throat - nose - the nostrils (z about 8000, 9300 up).
import numpy as np
from sdf import *
OFF = A(0, -4500, -13000)
nz = noise
class Room:  # a round or square hall; pit(x, z): its floor's height
    def __init__(s, name, kind, c, size, floor, top, vault=.35, rough=70, r=300, pit=None, skin=None): s.name, s.kind, s.c, s.size, s.floor, s.top, s.vault, s.rough, s.r, s.pit, s.skin = name, kind, c, size, floor, top, vault, rough, r, pit, skin
    def flat(s, x, z):
        dx, dz = x - s.c[0], z - s.c[1]
        if s.kind == 'round': return np.sqrt(dx * dx + dz * dz) - s.size[0]
        qx, qz = np.abs(dx) - s.size[0] + s.r, np.abs(dz) - s.size[1] + s.r; return np.sqrt(np.maximum(qx, 0) ** 2 + np.maximum(qz, 0) ** 2) + np.minimum(np.maximum(qx, qz), 0) - s.r
    def d(s, p):
        x, y, z = p[..., 0], p[..., 1], p[..., 2]; e = s.flat(x, z); up = np.clip((y - s.floor) / 400, 0, 1); w = e + s.rough * nz(p, 420, 11) * up
        if s.skin: w = w + s.skin(p) * up
        f = s.floor if s.pit is None else s.pit(x, z); m = min(s.size); low = s.floor if s.pit is None else np.minimum(f, s.floor)
        top = s.floor + s.top * (1 - s.vault * np.clip(1 + e / m, 0, 1) ** 2); c = y - top + s.rough * nz(p, 330, 13) + (s.skin(p) * .8 if s.skin else 0); return smax(smax(w, f - y + 7 * nz(p, 260, 5), 70), c, 420)
class Way:  # a passage along points (x, floor, z): a tube with a flat floor; fold: rings along it (height, how far apart)
    def __init__(s, name, pts, w, h, rough=40, arch=1., fold=None): s.name, s.p, s.w, s.h, s.rough, s.arch, s.fold = name, np.array(pts, float), w, h, rough, arch, fold
    def d(s, p):
        x, y, z = p[..., 0], p[..., 1], p[..., 2]; out = None; run = 0
        for i in range(len(s.p) - 1):
            a, b = s.p[i], s.p[i + 1]; vx, vz = b[0] - a[0], b[2] - a[2]; ln = np.hypot(vx, vz); t = np.clip(((x - a[0]) * vx + (z - a[2]) * vz) / (ln * ln), 0, 1); e = np.sqrt((x - a[0] - vx * t) ** 2 + (z - a[2] - vz * t) ** 2); f = a[1] + (b[1] - a[1]) * t
            u = y - f; r = s.w / 2; up = np.clip(u / 200, 0, 1); n = s.rough * nz(p, 300, 21) * up
            if s.fold: n = n + s.fold[0] * (np.abs(np.sin((run + ln * t) / s.fold[1] * np.pi)) ** .6 * -1 + .6) * up
            q = np.sqrt((e / r) ** 2 + (np.maximum(u - s.h * .45, 0) / (s.h * .55)) ** 2 * s.arch) - 1; g = smax(q * r * .9 + n, -u + 5 * nz(p, 240, 5), 50); out = g if out is None else np.minimum(out, g); run += ln
        return out
class Fn:
    def __init__(s, name, f): s.name, s.d = name, f
def isles(L_, base, slope=7, wob=26):
    def f(x, z):
        o = np.full(np.broadcast(x, z).shape, float(base))
        for cx, cz, r, h in L_: e = np.sqrt((x - cx) ** 2 + (z - cz) ** 2) + wob * np.sin(np.arctan2(x - cx, z - cz) * 5 + cx) - r; o = np.maximum(o, h - np.clip(e, 0, 4000) * slope)
        return o
    return f
# ---- the stomach: what he can stand on (x, z, radius, height). The acid goes from -140 to 70
STOMACH = [(0, -2900, 520, 300), (-330, -1950, 250, 180), (230, -1470, 250, 150), (0, 0, 1020, 125), (-180, 1480, 260, 220), (330, 2020, 250, 330), (-60, 2560, 230, 450),
           (-1430, -330, 270, 45), (-2100, 130, 360, 95), (1430, 250, 270, 45), (2100, -250, 360, 95), (1350, -1500, 260, 40), (-1500, 1500, 280, 50)]
_st = isles(STOMACH, -700)
def stomach_floor(x, z): return np.maximum(_st(x, z), np.where(z > 2800, 560., -700.) - np.clip(2800 - z, 0, 4000) * 0)
def rugae(p): a = np.arctan2(p[..., 0], p[..., 1] - 1200); return 95 * (np.abs(np.sin(a * 9 + p[..., 2] * .0011 + 1.6 * nz(p, 900, 41))) ** .7 - .6)
# ---- the gullet: a shaft, a ramp round it three and a half times, open in the middle
GUL = dict(c=(0, 5400), R=1250, inner=660, y0=560., pitch=900., turns=3.5, thick=230)
def gullet(p):
    x, y, z = p[..., 0], p[..., 1], p[..., 2]; g = GUL; dx, dz = x - g['c'][0], z - g['c'][1]; r = np.sqrt(dx * dx + dz * dz); up = np.clip((y - g['y0']) / 200, 0, 1)
    w = r - g['R'] + (30 * nz(p, 420, 11) + 46 * (.5 - np.abs(np.sin(y / 300 * np.pi)) ** .5)) * up; top = g['y0'] + g['pitch'] * g['turns'] + 1150 - 500 * np.clip(r / g['R'], 0, 1) ** 2
    d = smax(smax(w, g['y0'] - y + 5 * nz(p, 260, 5), 60), y - top, 300); u = (np.arctan2(dx, dz) / (2 * np.pi) + .5) % 1.; s = np.full(d.shape, 1e4); rr = np.maximum(r, 300)
    for k in range(-1, 5):
        t = u + k; h = g['y0'] + g['pitch'] * t; q = np.abs(y - h + g['thick'] / 2) - g['thick'] / 2; q = np.maximum(q, np.maximum(-t, t - g['turns'] - .03) * 2 * np.pi * rr); s = np.minimum(s, q)
    return smax(d, -smax(s, g['inner'] - r, 40), 20)
# ---- the windpipe: a shaft with ledges of gristle, each a plain jump from the last
WIN = dict(c=(0, 28250), R=980, inner=500, y0=5000., n=22, y1=8600., step=44., half=185, thick=230)
def ledges(): return [(180 - (WIN['n'] - i) * WIN['step'], WIN['y0'] + (WIN['y1'] - WIN['y0']) * i / WIN['n']) for i in range(1, WIN['n'] + 1)]
def windpipe(p):
    x, y, z = p[..., 0], p[..., 1], p[..., 2]; g = WIN; dx, dz = x - g['c'][0], z - g['c'][1]; r = np.sqrt(dx * dx + dz * dz); up = np.clip((y - g['y0']) / 200, 0, 1); back = np.clip(dz / g['R'] * 3 - 1.6, 0, 1)
    w = r - g['R'] + (20 * nz(p, 420, 11) + 60 * (.5 - np.abs(np.sin(y / 330 * np.pi)) ** .5) * (1 - back)) * up; top = g['y1'] + 1250 - 450 * np.clip(r / g['R'], 0, 1) ** 2
    d = smax(smax(w, g['y0'] - y + 5 * nz(p, 260, 5), 60), y - top, 300); a = np.degrees(np.arctan2(dx, dz)); s = np.full(d.shape, 1e4)
    for i, (q, h) in enumerate(ledges()):
        da = np.radians((a - q + 180) % 360 - 180) * np.maximum(r, 300); half = g['half'] * (1.7 if i == g['n'] - 1 else 1); s = np.minimum(s, np.maximum(np.abs(da) - half, np.abs(y - h + g['thick'] / 2) - g['thick'] / 2))
    return smax(d, -smax(s, g['inner'] - r, 40), 20)
# ---- the heart: a crescent of a gallery each side
def heart_floor(x, z):
    r = np.sqrt(x ** 2 + (z - 13900) ** 2); a = np.degrees(np.arctan2(x, z - 13900)); lift = np.zeros_like(r)
    for a0 in (90, -90): da = np.abs((a - a0 + 180) % 360 - 180); lift = np.maximum(lift, np.clip((44 - da) / 18, 0, 1) * 380)
    return 3850. + np.where(r > 1850, lift, 0)
def fibres(p): a = np.arctan2(p[..., 0], p[..., 2] - 13900); return 70 * (np.abs(np.sin(a * 14 + p[..., 1] * .003 + nz(p, 700, 43))) ** .6 - .6)
# ---- the lung
LUNG = [(1100, 19950, 560, 4050), (700, 20780, 260, 4170), (250, 21370, 250, 4290), (-150, 21880, 240, 4400), (0, 23000, 750, 4470),
        (-1150, 22800, 235, 4590), (-1750, 22350, 235, 4690), (-2650, 22100, 490, 4740), (1150, 23250, 235, 4590), (1700, 23750, 235, 4710), (2600, 23900, 490, 4790),
        (-300, 24150, 245, 4600), (-900, 24560, 235, 4720), (-1750, 25050, 490, 4850), (200, 24780, 240, 4740), (500, 25400, 240, 4870), (0, 26150, 560, 5000)]
_lu = isles(LUNG, 3300, 8)
def lung_floor(x, z): return np.maximum(_lu(x, z), np.where((z < 19750) & (np.abs(x - 1100) < 480), 4050., 3300.))
def sacs(p): k = 1 / 330.; return -190 * (np.abs(np.sin(p[..., 0] * k + .7 * np.sin(p[..., 1] * k * .9)) * np.sin(p[..., 1] * k * 1.05 + 1) * 1.) * .5 + np.abs(np.sin(p[..., 2] * k + .6 * np.sin(p[..., 0] * k)) * np.sin(p[..., 1] * k)) * .5 - .25)
# ---- the nose: a wall down its middle, and shelves (the conchae) from its sides
def nose(p):
    x, y, z = p[..., 0], p[..., 1], p[..., 2]; R_ = Room('n', 'box', (0, 17000), (1750, 2300), 9300, 2900, .3, 60, 500); d = R_.d(p)
    s = smax(np.abs(x + 40 * np.sin(z / 500)) - 120, np.abs(z - 17000) - 1650, 60)
    for k in (-1, 1):
        for h, l in ((880, 900), (1750, 760)):
            q = np.stack([(x * k - 1750), y - 9300 - h - 120 * np.sin((x * k) / 700)], -1); sh = np.maximum(np.abs(q[..., 0]) - l, np.abs(q[..., 1]) - 95); curl = np.sqrt((x * k - 1750 + l) ** 2 + (y - 9300 - h + 110) ** 2) - 210; sh = smin(sh, curl, 90); s = np.minimum(s, smax(sh, np.abs(z - 17000) - 1500 + 180 * np.sin(x / 260), 90))
    return smax(d, -s, 60)
# ---- the last hall behind the nostrils: a floor in a moat of slime, two ways out into the light
NOS = dict(c=(0, 10700), R=2900, floor=2250, y=9300.)
def nostril_floor(x, z): r = np.sqrt(x ** 2 + (z - 10700) ** 2) + 36 * np.sin(np.arctan2(x, z - 10700) * 7); f = 9300 - np.clip(r - 2250, 0, 3000) * 5; c = 9300 - np.clip(np.abs(x) - 430, 0, 3000) * 5; return np.maximum(np.where(z > 12700, np.maximum(f, c), f), 8600)
def nostrils(p): return np.minimum(cap(p, (-900, 11000, 8500), (-1050, 10700, 5900), 640, 760), cap(p, (900, 11000, 8500), (1050, 10700, 5900), 640, 760)) + 40 * nz(p, 300, 3)
ROOMS = [
    Room('stomach', 'box', (0, 0), (3000, 3400), -700, 4300, .45, 90, 1700, stomach_floor, rugae),
    Way('cardia', [(0, 560, 3100), (0, 560, 4500)], 820, 640, 25, 1.), Fn('gullet', gullet),
    Way('artery', [(0, 3710, 6350), (0, 3710, 7300), (-1200, 3760, 8200), (-1200, 3800, 9600), (0, 3850, 10600), (0, 3850, 11700)], 900, 900, 30, 1., (45, 420)), Way('clot', [(-1300, 3775, 8850), (-2700, 3775, 8850)], 700, 680, 60),
    Room('heart', 'round', (0, 13900), (2400,), 3850, 3400, .35, 90, pit=heart_floor, skin=fibres),
    Way('pulmo', [(0, 3850, 16000), (0, 3880, 17400), (1100, 4000, 18400), (1100, 4050, 19700)], 880, 900, 30, 1., (45, 420)),
    Room('lung', 'box', (0, 22950), (3700, 3350), 3300, 4600, .35, 60, 1300, lung_floor, sacs),
    Way('carina', [(0, 5000, 26000), (0, 5000, 27200)], 840, 700, 20, 1., (40, 330)), Fn('windpipe', windpipe),
    Way('glottis', [(0, 8600, 27500), (0, 8600, 26200)], 840, 900, 30), Room('throat', 'box', (0, 24200), (2300, 2300), 8600, 3300, .35, 110, 900),
    Way('choana', [(0, 8600, 22100), (0, 8650, 21300), (0, 9300, 19500), (0, 9300, 18900)], 900, 950, 50), Fn('nose', nose),
    Way('vesti', [(0, 9300, 15000), (0, 9300, 13300)], 900, 1000, 40), Room('nostril', 'round', NOS['c'], (NOS['R'],), 8600, 4600, .35, 130, pit=nostril_floor), Fn('out', nostrils)]
RB = dict(stomach=((-3500, 3500), (-3900, 3700)), cardia=((-600, 600), (2700, 4900)), gullet=((-1500, 1500), (3900, 6900)), artery=((-1900, 700), (5900, 12200)), clot=((-3300, -800), (8300, 9400)), heart=((-2900, 2900), (11000, 16800)), pulmo=((-700, 1800), (15600, 20200)),
          lung=((-4300, 4300), (19200, 26700)), carina=((-600, 600), (25600, 27900)), windpipe=((-1200, 1200), (27000, 29500)), glottis=((-600, 600), (25800, 27900)), throat=((-2800, 2800), (21400, 27000)), choana=((-700, 700), (18400, 22600)), nose=((-2200, 2200), (14300, 19700)), vesti=((-650, 650), (12900, 15400)), nostril=((-3400, 3400), (7300, 14000)), out=((-2100, 2100), (5100, 9500)))
YB = dict(stomach=(-900, 4100), cardia=(400, 1500), gullet=(300, 5300), artery=(3500, 5000), clot=(3500, 4800), heart=(3600, 7700), pulmo=(3600, 5300), lung=(3000, 8300), carina=(4800, 6100), windpipe=(4700, 10300), glottis=(8400, 9900), throat=(8400, 12400), choana=(8400, 10700), nose=(9100, 12700), vesti=(9100, 10700), nostril=(8300, 13700), out=(9200, 12200))
def air(p):
    lo, hi = p.reshape(-1, 3).min(0), p.reshape(-1, 3).max(0); d = np.full(p.shape[:-1], 600.)
    for r in ROOMS:
        (a, b), (c, e) = RB[r.name]; f, g = YB[r.name]
        if hi[0] < a or lo[0] > b or hi[2] < c or lo[2] > e or hi[1] < f or lo[1] > g: continue
        m = (p[..., 0] >= a) & (p[..., 0] <= b) & (p[..., 2] >= c) & (p[..., 2] <= e) & (p[..., 1] >= f) & (p[..., 1] <= g)
        if m.any(): d[m] = smin(d[m], r.d(p[m]), 50)
    return d
def region(P):
    n = np.zeros(len(P), int); best = np.full(len(P), 1e9)
    for i, r in enumerate(ROOMS):
        (a, b), (c, e) = RB[r.name]; f, g = YB[r.name]; m = (P[:, 0] >= a) & (P[:, 0] <= b) & (P[:, 2] >= c) & (P[:, 2] <= e) & (P[:, 1] >= f) & (P[:, 1] <= g)
        if m.any(): d = np.full(len(P), 1e9); d[m] = r.d(P[m]); w = d < best; best[w] = d[w]; n[w] = i
    return n
def mesh(step=90):
    from skimage.measure import marching_cubes
    lo, hi = A(-4400, -1000, -4000), A(4400, 13800, 29700); X, Y, Z = [np.arange(lo[i], hi[i] + step, step) for i in range(3)]; D = np.full((len(X), len(Y), len(Z)), 600., 'f4'); B = 20
    for i in range(0, len(X), B):
        for j in range(0, len(Y), B):
            for k in range(0, len(Z), B): D[i:i + B, j:j + B, k:k + B] = air(np.stack(np.meshgrid(X[i:i + B], Y[j:j + B], Z[k:k + B], indexing='ij'), -1))
    P, I, _, _ = marching_cubes(D, 0, spacing=(step,) * 3); return P + lo, I
if __name__ == '__main__':
    import time; t = time.time(); P, I = mesh(); r = region(P); T = P[I]; ar = np.linalg.norm(np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]), axis=1) / 2
    from scipy.sparse.csgraph import connected_components; from scipy.sparse import coo_matrix
    n, lab = connected_components(coo_matrix((np.ones(len(I) * 2), (np.r_[I[:, 0], I[:, 1]], np.r_[I[:, 1], I[:, 2]])), shape=(len(P),) * 2)); print(round(time.time() - t), 's', len(P), len(I), 'area', ar.sum() / 1e6, 'pieces', np.sort(np.bincount(lab))[::-1][:6]); print({ROOMS[k].name: (int((r[I[:, 0]] == k).sum()), round(ar[r[I[:, 0]] == k].sum() / 1e6)) for k in range(len(ROOMS))}); print(P.min(0), P.max(0))
