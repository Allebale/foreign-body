# The whole level: what stands where, the light, the models. Used by data.py (the mod's numbers) and export.py (the .smsworld)
import sys, json, base64, io, math, os, pickle, collections
import numpy as np, fast_simplification
from sdf import *
import carve, props as R, textures as TX
from carve import air, OFF, ROOMS
from view import frame
rng = np.random.default_rng(77)
def grad(P, e=12.): g = np.stack([air(P + A(*(e if j == i else 0 for j in range(3)))) - air(P - A(*(e if j == i else 0 for j in range(3)))) for i in range(3)], -1); return g / np.maximum(L(g), 1e-9)[:, None]
def inside(p): return air(np.array([p], float))[0] < 0
def floor_at(x, z, y):  # the ground under a place
    ys = np.arange(y, y - 2600, -10.); d = air(np.stack([np.full(len(ys), float(x)), ys, np.full(len(ys), float(z))], 1)); k = np.nonzero(d > 0)[0]; return ys[k[0]] + d[k[0]] * 0 + 5 if len(k) else None
def ray(o, d, far=2500):
    o, d = A(*o), A(*d) / np.linalg.norm(d); t = np.arange(0, far, 10.); v = air(o + d * t[:, None]); k = np.nonzero(v > 0)[0]
    if not len(k): return None
    p = o + d * t[max(0, k[0] - 1)]; return p, -grad(p[None])[0]
# ---------------------------------------------------------------- what stands where
OBJ, SOLID, LAMPS, GLOWS = [], [], [], []   # (mesh, frame, texture) / hidden collision soups / (at, colour, reach) / what glows, for the mod
_m = {}
def got(k, f):
    if k not in _m: _m[k] = f()
    return _m[k]
def place(key, f, at, yaw=0, s=1., pitch=0, roll=0, solid=0):
    m = got(key, f); F = frame(at, math.radians(yaw), math.radians(pitch), math.radians(roll), s); OBJ.append((m, F))
    if solid:
        def mk():
            P, I = fast_simplification.simplify(m.P.astype('f4'), m.I.astype('i4'), target_reduction=max(0, 1 - solid / len(m.I)), agg=8); return P.astype(float), I
        P, I = got(key + '#%d' % solid, mk); SOLID.append((P @ F[:3, :3].T + F[:3, 3], I))
    return F

def glow(at, s=1., col=(1.0, .80, .40), reach=2300): GLOWS.append((*at, s, *col)); LAMPS.append((A(*at) + A(0, 40, 0), A(*col), reach))
def floor_near(x, z, y): f = floor_at(x, z, y); assert f is not None, ('no floor', x, z, y); return f
def gland(x, z, y, s=1., col=(1.0, .80, .40), reach=2300): f = floor_near(x, z, y); place('gland', R.gland, (x, f - 6, z), rng.uniform(0, 360), s, solid=50); glow((x, f + 184 * s, z), s, col, reach)
def stand(key, f, x, z, y, yaw=None, s=1., up=0, solid=0, pitch=0, roll=0): g = floor_near(x, z, y); place(key, f, (x, g + up * s, z), rng.uniform(0, 360) if yaw is None else yaw, s, pitch, roll, solid)
def polyp(x, z, y, s=1.): k = int(rng.integers(3)); stand('polyp%d' % k, lambda: R.polyps(k + 1), x, z, y, None, s)
def villus(x, z, y, s=1.): k = int(rng.integers(3)); stand('villi%d' % k, lambda: R.villi(k + 1), x, z, y, None, s)
def husk(x, z, y, s=1.): stand('husk', lambda: R.husk(3), x, z, y, None, s, 90, 0, rng.uniform(-.4, .4) * 57)
def onwall(key, f, o, d, s=1., sink=0, reach=3000):  # grown out of the wall that way: its up along the wall's outward
    q = ray(o, d, reach)
    if not q: return
    p, n = q; yaw = math.degrees(math.atan2(n[0], n[2])); pitch = math.degrees(math.acos(np.clip(n[1], -1, 1))); place(key, f, tuple(p - n * sink * s), yaw, s, pitch)
def scatter(kind, c, r, y, n, seed=None, keep=0):  # n of a thing on the floor round a place, beyond `keep` from the middle
    for _ in range(n):
        for t in range(20):
            a, d = rng.uniform(0, 6.28), rng.uniform(keep, r); x, z = c[0] + d * math.sin(a), c[1] + d * math.cos(a)
            if inside((x, y, z)) and floor_at(x, z, y) is not None and floor_at(x, z, y) > y - 420: kind(x, z, y, rng.uniform(.7, 1.3)); break
def rings(name, cx, cz, R_, ys): [place(name, lambda: R.gristle(R_), (cx, y, cz), 0) for y in ys]
WARM, RED, ROSE, BLUE, LIME, DAY = (1.0, .88, .58), (1.0, .34, .24), (1.0, .55, .50), (.50, .68, 1.0), (.72, 1.0, .30), (.72, .90, 1.0)
def dress():
    if OBJ: return
    # ---- the stomach: he starts on a pill, among what was eaten
    I = carve.STOMACH; Y = 700
    place('pill', R.pill, (-620, 150, -3010), 62, 1.0, -12, solid=40); place('pill', None, (1150, 80, -2300), -40, .9, 10, solid=40); place('pill', None, (-2300, 90, 1700), 115, .8, -8)
    place('fish', R.fishbone, (1750, 420, 1900), 24, 1.05, -6); place('core', R.core, (-1950, 230, -1500), 30, 1.15, 14, 12, solid=80); place('core', None, (2380, 240, 700), 0, .8, -35, 40)
    for x, y, z, s in ((-1250, 60, 780, 1), (1500, 40, 1050, 1.1), (900, 20, -1950, .9), (-900, 20, -2200, 1), (2350, 50, -1500, 1), (-2500, 30, -700, 1.2)): place('corn' if x > 0 else 'pea', R.corn if x > 0 else R.pea, (x, y - 60, z), rng.uniform(0, 360), s, 50)
    place('pea', R.pea, (650, 10, 1600), 0, .9); place('corn', R.corn, (-700, 0, 2100), 20, .9, 70)
    for x, z, k in ((330, -3080, 1), (-720, 520, 1.15), (720, -520, 1.15), (380, 3080, 1), (-2230, 60, 1), (2230, -330, 1)): gland(x, z, Y, k, WARM, 2700)
    for x, z in ((-1900, -1900), (1900, 1500), (0, -900), (-1700, 1100), (1500, -900), (0, 1900)): LAMPS.append((A(x, 60, z), A(.55, .80, .22) * .7, 2300))
    LAMPS.append((A(0, 2400, 0), A(.95, .50, .36), 4600)); villus(-420, -2720, Y); villus(480, 480, Y, .8); polyp(-560, -600, Y, .9); husk(520, 660, Y, 1.0); husk(300, -2650, Y, .8)
    for a in np.arange(0, 6.28, .33): onwall('polyp%d' % int(a * 7 % 3), lambda: R.polyps(1), (0, 1000 + 700 * math.sin(a * 5), 1200 * math.sin(a * 2)), (math.cos(a), .15 * math.sin(a * 3), math.sin(a)), 1.6, 20, 5000)
    for a in np.arange(.1, 6.28, .4): onwall('villi%d' % int(a * 7 % 3), lambda: R.villi(int(a * 7 % 3) + 1), (0, 1900, 0), (math.cos(a), .5 * math.sin(a * 3) + .3, math.sin(a)), 1.8, 20, 6000)
    # ---- the gullet
    gx, gz = carve.GUL['c']
    for i in range(12):
        t = .25 + i * .28; a = math.pi + t * 2 * math.pi; h = 560 + 900 * t; x, z = gx + 1120 * math.sin(a), gz + 1120 * math.cos(a); gland(x, z, h + 200, .75, ROSE if i % 2 else WARM, 1700)
    for i in range(22): a = i * 2.4; onwall('villi%d' % (i % 3), lambda: R.villi(i % 3 + 1), (gx, 800 + i * 150, gz), (math.sin(a), -.08, math.cos(a)), .9, 26)
    LAMPS.append((A(gx, 2200, gz), A(.9, .42, .38), 2600)); LAMPS.append((A(gx, 4300, gz), A(1, .55, .42), 2200)); LAMPS.append((A(gx, 900, gz), A(.8, .7, .3), 1700))
    # ---- the artery
    for x, z in ((230, 7000), (-620, 7980), (-1480, 8500), (-920, 9500), (-420, 10480), (260, 11250)): gland(x, z, 4100, .7, RED, 1700)
    for i, (x, z, s) in enumerate(((-280, 6900, .7), (-1000, 7800, .8), (-1500, 9350, .8), (-300, 10150, .7), (280, 10950, .6))): stand('plaque%d' % (i % 2), lambda: R.plaque(i % 2 + 1), x, z, 4100, None, s, 10)
    for x, y, z, p, r in ((-120, 4300, 7200, 30, 20), (-700, 4380, 7700, 60, 0), (-1330, 4350, 8300, 15, 50), (-1080, 4420, 9100, 70, 20), (-700, 4400, 10000, 20, 70), (120, 4450, 10800, 50, 30)): place('disc', R.disc, (x, y, z), 0, .45, p, r)
    stand('husk', None, -2450, 9080, 4100, None, .9, 80); stand('plaque0', lambda: R.plaque(1), -2560, 8640, 4100, None, .8, 0); gland(-2250, 8640, 4100, .7, WARM, 1300)
    # ---- the heart
    H = 3850
    for k, a in enumerate((35, 145, 215, 325)): x, z = 1500 * math.sin(math.radians(a)), 13900 + 1500 * math.cos(math.radians(a)); place('strings%d' % (k % 2), lambda: R.strings(2900, k % 2 + 1), (x, H - 12, z), a, 1, solid=120)
    place('node', R.node, (0, 6500, 13900), 0, 1.0); glow((0, 6450, 13900), 4, (1.0, .72, .30), 4800)
    for a in range(0, 360, 45): x, z = 2080 * math.sin(math.radians(a + 22)), 13900 + 2080 * math.cos(math.radians(a + 22)); gland(x, z, H + 700, 1.0, RED if a % 90 else WARM, 1900)
    for i in range(12): a = i * .5236 + .2; onwall('polyp%d' % (i % 3), lambda: R.polyps(i % 3 + 1), (0, H + 1100 + 300 * (i % 3), 13900), (math.sin(a), 0, math.cos(a)), 1.7, 20)
    for i, (x, z) in enumerate(((-900, 12500), (1000, 15100), (300, 12300), (-1300, 14200))): stand('disc', None, x, z, H + 400, None, .5, 60, 0, 12)
    for i in range(6): a = i * 1.047 + .3; place('vessel%d' % (i % 2), lambda: R.tube([(0, 0, 0), (180, 500, 40), (-120, 1100, 60), (260, 1700, -240), (520, 2300, -700)], [120, 105, 95, 80, 60], (.70, .10, .14), (.40, .12, .40), 560, 40, 6), (2330 * math.sin(a), H + 300, 13900 + 2330 * math.cos(a)), math.degrees(a) + 90, 1)
    # ---- to the lung
    for x, z in ((-260, 17000), (300, 17500), (800, 18500), (1330, 19200)): gland(x, z, 4300, .75, ROSE, 1700)
    for x, y, z in ((100, 4500, 16900), (500, 4550, 17900), (1000, 4600, 19000)): place('disc', None, (x, y, z), 0, .45, 60, 20)
    # ---- the lung: pale, blue and wide; airways hang from its roof
    for i, (x, z, r, h) in enumerate(carve.LUNG):
        if r > 400: gland(x + r * .62, z + r * .35, h + 260, .9, BLUE if i % 2 else ROSE, 2500)
        if i in (0, 4, 7, 10, 13): scatter(villus, (x, z), r * .8, h + 260, 1, keep=r * .5)
    LAMPS.append((A(0, 7000, 23000), A(.95, .98, 1.2), 5200)); LAMPS.append((A(-2600, 6000, 24500), A(.95, .60, .62), 3300)); LAMPS.append((A(2600, 6000, 21000), A(.95, .60, .62), 3300))
    T = ((0, 0, 0), (0, 900, 60), (60, 1900, 0))
    place('trunk', lambda: R.tube([(0, 0, 0), (40, -700, 0), (-30, -1300, 40)], [430, 380, 330], (.92, .66, .62), (.74, .40, .42), 700, 60, 22), (0, 7900, 23000), 0, 1)
    for i in range(7): a = i * .8976 + .3; place('airway%d' % (i % 3), lambda: R.tube([(0, 0, 0), (0, -260, 620), (120 * (i % 3 - 1), -180, 1300), (260 * (i % 3 - 1), -620, 1900)], [230, 190, 140, 90], (.90, .62, .60), (.72, .36, .42), 620, 44, 12), (0, 6700 + 90 * (i % 3), 23000), math.degrees(a), 1); x, z = 1900 * math.sin(a) + 260 * (i % 3 - 1) * math.cos(a), 23000 + 1900 * math.cos(a) - 260 * (i % 3 - 1) * math.sin(a); place('bubbles%d' % (i % 2), lambda: R.bubbles(i % 2 + 1), (x, 5960 + 90 * (i % 3), z), i * 50, 1.15)
    for i in range(20): a = i * 1.7; onwall('bubbles%d' % (i % 2), lambda: R.bubbles(i % 2 + 1), (900 * math.sin(a * 2), 4500 + i * 120, 23000 + 900 * math.cos(a * 2)), (math.sin(a), -.1, math.cos(a)), 1.1 + .4 * (i % 3), -60, 6000)
    # ---- the windpipe
    wx, wz = carve.WIN['c']; rings('gristle', wx, wz, 930, range(5400, 9300, 480)); gland(300, 26500, 5200, .7, WARM, 1500); gland(-560, 28300, 5300, .8, WARM, 1900); gland(560, 28500, 5300, .8, WARM, 1900)
    for i, (q, h) in enumerate(carve.ledges()):
        if i % 3 == 1: a = math.radians(q); gland(wx + 830 * math.sin(a), wz + 830 * math.cos(a), h + 150, .6, WARM if i % 2 else ROSE, 1900)
    LAMPS.append((A(wx, 9300, wz), A(1, .8, .7), 2600)); LAMPS.append((A(wx, 6900, wz), A(1, .75, .62), 2300))
    # ---- the throat
    Q = 8600
    for s in (-1, 1): place('tonsil%d' % (s > 0), lambda: R.tonsil(2 + s), (s * 1780, Q - 40, 24500), 90 * s, 1.25, solid=110); glow((s * 1180, Q + 1500, 24500), 2, RED, 2300)
    place('uvula', R.uvula, (0, Q + 3080, 23500), 0, 1.15); LAMPS.append((A(0, Q + 1900, 24200), A(1, .46, .40), 4000))
    for x, z in ((-900, 22700), (900, 22700), (-1100, 25900), (1100, 25900), (-600, 24300), (600, 24300)): gland(x, z, Q + 400, 1.1, WARM if abs(x) < 1000 else ROSE, 2100)
    scatter(polyp, (0, 24200), 2000, Q + 400, 7, keep=1300); husk(-300, 25400, Q + 300); husk(1300, 23400, Q + 300, 1.2)
    # ---- the nose
    for x, z, y in ((-300, 21200, 9000), (300, 20200, 9500), (-1200, 18700, 9700), (1200, 18000, 9700), (-1100, 16700, 9700), (1200, 16000, 9700), (-300, 14900, 9700), (300, 13700, 9700)): gland(x, z, y, .8, LIME if abs(x) > 1000 else WARM, 2000)
    for k, (x, z, h) in enumerate(((-1450, 17800, 900), (1500, 17200, 800), (-1350, 15600, 1000), (900, 16900, 700), (-850, 17500, 750), (1350, 15300, 1000), (-560, 15900, 800), (520, 18400, 700))): stand('hair%d' % (k % 3), lambda: R.hair(1500, k % 3 + 1), x, z, 9650, None, h / 1500 * 1.0, solid=16)
    scatter(lambda x, z, y, s: stand('slime%d' % (int(x) % 2), lambda: R.slime(int(x) % 2 + 1), x, z, y, None, s), (0, 17000), 1700, 9650, 9, keep=700); stand('pollen', R.pollen, 1000, 18600, 9700, None, .8, 180); stand('pollen', None, -950, 15300, 9700, None, .7, 180)
    # ---- behind the nostrils: a wood of hairs, the day beyond
    for k in range(13):
        a = math.radians(k * 27.7 + 14); r = 2440 + 140 * (k % 3); x, z = r * math.sin(a), 10700 + r * math.cos(a)
        if abs(x) > 620 or z < 10700: place('hair%d' % (k % 3), lambda: R.hair(1500, k % 3 + 1), (x, 8800, z), k * 70, 1.5 + .3 * (k % 3), solid=16)
    for k, (x, z) in enumerate(((-1700, 11700), (1700, 11700), (-1500, 9500), (1500, 9500))): gland(x, z, 9700, 1.2, LIME, 2100)
    stand('pollen', None, -800, 12250, 9700, None, .9, 180); stand('pollen', None, 1250, 10200, 9700, None, 1.0, 180); husk(700, 12300, 9700, 1.1); husk(-1700, 10500, 9700, 1.2)
    for s in (-1, 1): LAMPS.append((A(s * 950, 10900, 7700), A(*DAY) * 1.5, 4300)); LAMPS.append((A(s * 1000, 10800, 6500), A(*DAY) * 2, 2200))
    LAMPS.append((A(0, 12200, 10700), A(.95, .72, .52), 3800))
    for i in range(10): a = i * .628; onwall('slime%d' % (i % 2), lambda: R.slime(i % 2 + 1), (0, 10300 + 260 * (i % 4), 10700), (math.sin(a), 0, math.cos(a)), 1.7, 0)
# ---------------------------------------------------------------- light
AMB = A(.46, .35, .35)
def lit(P, N, occ, lamps, shadow=True):
    C = np.tile(AMB, (len(P), 1)) * (1 + .25 * N[:, 1:2]) * np.clip(occ, .15, 1)[:, None]
    for at, col, reach in lamps:
        d = at - P; r = L(d); m = np.nonzero(r < reach)[0]
        if not len(m): continue
        dn = d[m] / r[m, None]; k = np.clip((N[m] * dn).sum(1) * .75 + .25, 0, 1) * (1 - r[m] / reach) ** 2 * 1.7
        if shadow:
            v = np.ones(len(m)); w = P[m] + N[m] * 45
            for t in (.12, .25, .4, .55, .7, .85): v = np.minimum(v, np.clip(.55 - air(w + (at - w) * t) / 160, 0, 1))
            k = k * v
        C[m] += k[:, None] * col * np.clip(occ[m] * 1.15, .2, 1)[:, None]
    return C
# ---------------------------------------------------------------- models
SC = dict(mucosa=1150, muscle=1250, sac=1000, tissue=760, lining=820, sore=1000, nasal=950, light=1500, grain=420)
MAT = dict(stomach=('mucosa', 'tissue', 'mucosa'), cardia=('mucosa', 'tissue', 'mucosa'), gullet=('mucosa', 'tissue', 'mucosa'), artery=('muscle', 'tissue', 'muscle'), clot=('muscle', 'tissue', 'muscle'), heart=('muscle', 'tissue', 'muscle'), pulmo=('muscle', 'tissue', 'muscle'), lung=('sac', 'tissue', 'sac'), carina=('lining', 'tissue', 'lining'), windpipe=('lining', 'lining', 'lining'), glottis=('sore', 'tissue', 'sore'), throat=('sore', 'tissue', 'sore'), choana=('nasal', 'tissue', 'nasal'), nose=('nasal', 'tissue', 'nasal'), vesti=('nasal', 'tissue', 'nasal'), nostril=('nasal', 'nasal', 'nasal'), out=('nasal', 'nasal', 'nasal'))
GROUP = dict(stomach=0, cardia=0, gullet=0, artery=0, clot=0, heart=1, pulmo=1, lung=1, carina=2, windpipe=2, glottis=2, throat=2, choana=2, nose=2, vesti=2, nostril=2, out=2)
GN = ('the stomach, the gullet and the artery', 'the heart and the lung', 'the windpipe, the throat and the nose')
def cave(tris):
    P, I = carve.mesh(80); P, I = fast_simplification.simplify(P.astype('f4'), I.astype('i4'), target_reduction=1 - tris / len(I), agg=7); P = P.astype(float); N = -grad(P); T = P[I]; fn = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); w = (fn * N[I].mean(1)).sum(-1) < 0; I = I.copy(); I[w] = I[w][:, ::-1]; fn[w] *= -1; ar = np.linalg.norm(fn, axis=1); keep = ar > 1; I, fn = I[keep], fn[keep] / ar[keep][:, None]
    occ = np.ones(len(P)); 
    for k, h in ((.45, 60), (.3, 150), (.2, 330)): occ -= k * np.clip(1 + air(P + N * h) / h, 0, 1)
    return P, N, np.clip(occ, 0, 1), I, fn
def hue(C): m = C.max(1, keepdims=True); s = np.where(m > .6, .6 + .4 * (1 - np.exp(-(m - .6) / .4)), m); return C * s / np.maximum(m, 1e-6)  # bright light keeps its colour
e64 = lambda a, t: base64.b64encode(np.ascontiguousarray(a).astype(t).tobytes()).decode()
def png(n): f = io.BytesIO(); TX.ALL[n]().save(f, 'PNG'); return base64.b64encode(f.getvalue()).decode()
class Model:
    def __init__(s, label): s.label = label; s.b = collections.OrderedDict()
    def add(s, tex, P, N, U, C, I): s.b.setdefault(tex, []).append((P, N, U, C, I))
    def parts(s):
        for t, L_ in s.b.items():
            n = 0; o = [[], [], [], [], []]
            for P, N, U, C, I in L_: o[0].append(P); o[1].append(N); o[2].append(U); o[3].append(C); o[4].append(I + n); n += len(P)
            r = [np.concatenate(q) for q in o]; r[3] = hue(r[3]); yield (t, *r)
    def out(s, id_, separate=True):
        pr = []; tri = 0; al = []; cor = 0
        for t, P, N, U, C, I in s.parts():
            Q = P + OFF; al.append(Q); tri += len(I); cor += len(P); C = hue(C); c = np.concatenate([np.clip(C, 0, 1) * 255, np.full((len(C), 1), 255)], 1).round(); pr.append(dict(png=png(t), cutout=False, unlit=True, wrap=[1, 1], position=e64(Q, '<f4'), normal=e64(N, '<f4'), uv=e64(U, '<f4'), color=e64(c, 'u1'), index=e64(I, '<u4')))
        Q = np.concatenate(al); d = dict(id=id_, label=s.label, triangles=int(tri), size=[int(math.ceil(v)) for v in np.ptp(Q, axis=0)], parts=pr); print('  %-46s %6d triangles %6d corners' % (s.label, tri, cor))
        if separate: d['separate'] = True
        assert cor < 65000 and tri < 99900, (s.label, cor, tri); return d
def cave_models(P, N, occ, I, fn, C):
    reg = carve.region(P); cen = P[I].mean(1); rt = reg[I[:, 0]]; mats = sorted(SC); out_ = []
    ny = fn[:, 1]; mat = np.array([[mats.index(m) for m in MAT[r.name]] for r in ROOMS])[rt]; tx = np.where(ny > .62, mat[:, 1], np.where(ny < -.45, mat[:, 2], mat[:, 0])); grp = np.array([GROUP[r.name] for r in ROOMS])[rt]
    nm = np.array([r.name for r in ROOMS])[rt]; day = (nm == 'out') & (cen[:, 2] < 6350); tx = np.where(day, mats.index('light'), tx)
    ax = np.abs(fn).argmax(1); ax = np.where(ny > .62, 1, ax)
    for k, name in enumerate(GN):
        M = Model('Body: ' + name)
        for t in np.unique(tx[grp == k]):
            for a in range(3):
                s = (grp == k) & (tx == t) & (ax == a)
                if not s.any(): continue
                v, inv = np.unique(I[s].ravel(), return_inverse=True); q = P[v]; sc = SC[mats[t]]; U = np.stack([(q[:, 2], -q[:, 1]), (q[:, 0], q[:, 2]), (q[:, 0], -q[:, 1])][a], 1) / sc; M.add(mats[t], q, N[v], U, np.full((len(v), 3), 1.) if mats[t] == 'light' else C[v], inv.reshape(-1, 3))
        out_.append(M)
    return out_
def build(tris=(34000, 36000, 34000)):
    dress(); print(len(OBJ), 'things', len(LAMPS), 'lamps', sum(len(m.I) for m, _ in OBJ), 'triangles'); P, N, occ, I, fn = cave(sum(tris)); C = lit(P, N, occ, LAMPS); ms = cave_models(P, N, occ, I, fn, C * 1.45)
    AA = [Model('Body: what stands in it %d (not solid)' % (i + 1)) for i in range(3)]; PC = []
    for m, F in OBJ:
        q = m.P @ F[:3, :3].T + F[:3, 3]; n = m.N @ F[:3, :3].T; n = n / np.maximum(L(n), 1e-9)[:, None]; near_ = [l for l in LAMPS if L(l[0] - F[:3, 3]) < l[2] + 1500]; c = lit(q, n, np.ones(len(q)), near_, False) * np.minimum(m.C, 1.) * 1.6; hot = m.C.max(1) > 1.2; c[hot] = np.maximum(c[hot], m.C[hot]); va = np.abs(n).argmax(1)[m.I]; fa = np.where(va[:, 1] == va[:, 2], va[:, 1], va[:, 0])
        T = q[m.I]; big = np.linalg.norm(T - np.roll(T, 1, 1), axis=2).max(1) > 40; fa = np.where(big[:, None], fa[:, None], va)
        k, inv = np.unique((m.I * 3 + fa).ravel(), return_inverse=True); v, ax = k // 3, k % 3; q, n, c = q[v], n[v], c[v]; U = np.where((ax == 0)[:, None], q[:, [2, 1]], np.where((ax == 1)[:, None], q[:, [0, 2]], q[:, [0, 1]])) / SC['grain']
        PC.append((q, n, U, c, inv.reshape(-1, 3), F[2, 3] + (100000 if F[1, 3] > 8300 else 0)))
    PC.sort(key=lambda q: q[5]); cum = np.cumsum([len(q[4]) for q in PC])
    for i, q in enumerate(PC): AA[0 if cum[i] < cum[-1] * .33 else 1 if cum[i] < cum[-1] * .665 else 2].add('grain', *q[:5])
    return ms, AA
def tally():
    n = collections.Counter(); 
    for m, F in OBJ: n[next(k for k, v in _m.items() if v is m)] += len(m.I)
    print(n.most_common(30))
if __name__ == '__main__':
    import time; t = time.time(); ms, deco = build(); pickle.dump(dict(ms=ms, deco=deco, solid=SOLID), open('/tmp/body/built.pkl', 'wb')); print(round(time.time() - t), 's'); tally(); [m.out('x') for m in ms + deco]; print('solid things', sum(len(i) for _, i in SOLID))
