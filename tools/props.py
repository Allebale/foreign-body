# What stands about in the body: what was swallowed, glands that glow, and its own parts. Each a Mesh in its own frame, unlit (the level lights it)
import numpy as np, functools, math
from sdf import *
from creatures import tone, paint, spot, fib, PARTS
def S(f, lo, hi, st, t, c): return sculpt(f, lo, hi, st, t, c, light=False)
def shadeo(c, o): return c * (.45 + .55 * np.clip(o, 0, 1))[:, None]
def pill():  # a capsule, half white half blue, lying; 760 long
    f = lambda p: np.minimum(cap(p, (-240, 0, 0), (40, 0, 0), 140), cap(p, (20, 0, 0), (250, 0, 0), 128)) + 2 * noise(p, 60, 2)
    def c(P, N, o): return shadeo(paint(tone(P, A(.95, .93, .86), A(.80, .78, .66), 90), P[:, 0] > 30, A(.20, .55, .90)), o)
    return S(f, (-400, -160, -160), (400, 160, 160), 24, 620, c)
def fishbone():  # a swallowed fish's bones, 2600 long, from a skull at z 0 back along -z
    def f(p):
        sp = [(0, 60 * math.sin(i * .5), -i * 260) for i in range(10)]; b = chain(p, sp, [52 - i * 3.6 for i in range(10)], 14) + 8 * np.cos(p[..., 2] * .048)
        for i in range(1, 9):
            for s in (-1, 1): l = 520 * math.sin(.5 + i * .29); b = np.minimum(b, chain(p, [sp[i], (s * l * .55, sp[i][1] + 70, sp[i][2] - 60), (s * l, sp[i][1] - 90, sp[i][2] - 170), (s * l * 1.05, sp[i][1] - 340, sp[i][2] - 240)], [36, 32, 27, 20]))
        h = smin(ell(p, (0, 10, 190), (120, 190, 260)), cap(p, (0, -40, 260), (0, -20, 460), 90, 44), 50); 
        for s in (-1, 1): h = smax(h, -ell(p, (s * 120, 60, 250), (70, 74, 74)), 14)
        h = smax(h, -ell(p, (0, -50, 440), (110, 26, 190)), 10); b = smin(b, h, 30)
        for i in range(5): b = np.minimum(b, cap(p, sp[9], (0, sp[9][1] + (i - 2) * 160, -2720 - 30 * abs(i - 2)), 18, 5))
        return b
    return S(f, (-620, -560, -2800), (620, 420, 520), 34, 3600, lambda P, N, o: shadeo(tone(P, A(.92, .86, .68), A(.62, .55, .36), 160), o))
def core():  # an apple's, bitten round. 700 high
    def f(p): y = p[..., 1]; r = np.sqrt(p[..., 0] ** 2 + p[..., 2] ** 2); w = 95 + 160 * np.clip(np.abs(y) / 300, 0, 1) ** 2.2; b = smax(r - w + 14 * noise(p, 60, 4), np.abs(y) - 300, 60); b = smax(b, -ell(p, (0, 330, 0), (90, 60, 90)), 30); return smin(b, chain(p, [(0, 260, 0), (20, 380, 10), (60, 460, 30)], [18, 15, 20]), 8)
    def c(P, N, o): t = np.abs(P[:, 1]); r = np.hypot(P[:, 0], P[:, 2]); q = tone(P, A(.93, .84, .52), A(.70, .50, .22), 60); q = paint(q, (t > 190) & (r > 150), A(.78, .12, .10)); q = paint(q, (P[:, 1] > 300) & (r < 70), A(.30, .18, .08)); return shadeo(q, o)
    return S(f, (-280, -330, -280), (280, 500, 280), 26, 900, c)
def corn(): return S(lambda p: smin(ell(p, (0, 60, 0), (170, 190, 110)), ell(p, (0, -120, 0), (80, 90, 70)), 60) + 5 * noise(p, 50, 1), (-200, -230, -140), (200, 270, 140), 26, 380, lambda P, N, o: shadeo(paint(tone(P, A(1, .80, .18), A(.90, .58, .08), 80), P[:, 1] < -110, A(.95, .90, .70)), o))
def pea(): return S(lambda p: L(p) - 130 + 8 * noise(p, 40, 2), (-150,) * 3, (150,) * 3, 26, 240, lambda P, N, o: shadeo(tone(P, A(.42, .66, .16), A(.28, .48, .10), 60), o))
def gland(s=1):  # what lights the way: a bulb on a stalk among folds; its bulb at 0 190 0
    def f(p):
        b = chain(p, [(0, -20, 0), (6, 60, 4), (0, 130, 0)], [46, 26, 30], 16); b = smin(b, sph(p, (0, 190, 0), 62) + 2 * noise(p, 20, 3), 12)
        for i in range(7): w = i * .9; b = smin(b, chain(p, [(26 * np.sin(w), 0, 26 * np.cos(w)), (80 * np.sin(w), 26, 80 * np.cos(w)), (118 * np.sin(w), -14, 118 * np.cos(w))], [24, 19, 12]), 14)
        return b
    return S(f, (-140, -40, -140), (140, 262, 140), 15, 640, lambda P, N, o: np.where((P[:, 1] > 138)[:, None], A(1.75, 1.45, .62), shadeo(tone(P, A(.86, .40, .42), A(.62, .18, .26), 40), o)))
def polyps(seed):  # a cluster of growths, about 260 across
    r = np.random.default_rng(seed); q = [(r.uniform(-120, 120), r.uniform(-120, 120), r.uniform(60, 210), r.uniform(28, 58)) for _ in range(9)]
    def f(p):
        b = ell(p, (0, -20, 0), (190, 46, 190))
        for x, z, h, k in q: b = smin(b, chain(p, [(x * .6, 0, z * .6), (x, h * .6, z)], [k * .5, k * .45], 8), 18); b = smin(b, ell(p, (x * 1.1, h, z * 1.1), (k, k * .8, k)), 10)
        return b
    def c(P, N, o): t = np.clip(P[:, 1] / 170, 0, 1)[:, None]; return shadeo(tone(P, A(.70, .16, .22), A(.56, .10, .26), 50) * (1 - t) + A(.96, .55, .50) * t, o)
    return S(f, (-240, -70, -240), (240, 280, 240), 19, 560, c)
def villi(seed):  # a patch of the lining's fingers
    r = np.random.default_rng(seed); q = [(r.uniform(-200, 200), r.uniform(-200, 200), r.uniform(110, 230), r.uniform(-50, 50), r.uniform(-50, 50)) for _ in range(17)]
    def f(p):
        b = ell(p, (0, -24, 0), (260, 40, 260))
        for x, z, h, u, w in q: b = smin(b, chain(p, [(x, -10, z), (x + u * .4, h * .55, z + w * .4), (x + u, h, z + w)], [30, 25, 20]), 12)
        return b
    return S(f, (-300, -60, -300), (300, 270, 300), 21, 760, lambda P, N, o: shadeo(tone(P, A(.92, .46, .40), A(.78, .26, .28), 60) * (.55 + .5 * np.clip(P[:, 1] / 200, 0, 1))[:, None], o))
def disc(): m = PARTS['tRed']; k = 7.; return S(lambda p: m[0](p[..., [0, 2, 1]] / k) * k, (-190, -76, -190), (190, 76, 190), 20, 330, lambda P, N, o: shadeo(paint(tone(P, A(.92, .10, .10), A(.74, .04, .07), 80), np.hypot(P[:, 0], P[:, 2]) < 70, A(.60, .02, .05)), o))
def plaque(seed): r = np.random.default_rng(seed); q = [(r.uniform(-190, 190), r.uniform(-10, 90), r.uniform(-120, 120), r.uniform(60, 120)) for _ in range(9)]; return S(lambda p: functools.reduce(lambda a, b: smin(a, b, 34), [ell(p, (x, y, z), (k, k * .8, k)) for x, y, z, k in q]) + 10 * noise(p, 36, 3), (-330, -110, -260), (330, 210, 260), 25, 560, lambda P, N, o: shadeo(tone(P, A(.96, .84, .48), A(.78, .58, .24), 50), o))
def strings(h, seed):  # the heart's strings: a hill of muscle, cords from it up to the roof
    r = np.random.default_rng(seed); q = [(r.uniform(0, 6.28), r.uniform(60, 150), r.uniform(120, 420)) for _ in range(9)]
    def f(p):
        y = p[..., 1]; a = np.arctan2(p[..., 0], p[..., 2]); d = np.sqrt(p[..., 0] ** 2 + p[..., 2] ** 2); b = smax((d - 250 + np.clip(y, 0, 900) * .20 + 13 * np.sin(a * 11 + y * .008)) * .9, y - 760 + d * .5, 60)
        for w, r0, r1 in q: b = smin(b, chain(p, [(r0 * np.sin(w), 560, r0 * np.cos(w)), (r0 * 1.1 * np.sin(w), h * .6, r0 * 1.1 * np.cos(w)), (r1 * np.sin(w), h, r1 * np.cos(w))], [34, 17, 26]), 22)
        return b
    def c(P, N, o): t = np.clip((P[:, 1] - 620) / 260, 0, 1)[:, None]; return shadeo(tone(P, A(.72, .10, .10), A(.44, .03, .05), 60) * (1 - t) + A(.95, .84, .74) * t, o)
    return S(f, (-460, -20, -460), (460, h + 20, 460), 30, 1500, c)
def node():  # a pacing node's knot of nerves, hung in the heart's roof
    def f(p):
        b = ell(p, (0, 0, 0), (260, 200, 260)) + 16 * noise(p, 70, 4)
        for i, d in enumerate(fib(16, .3)): t = np.cross(d, (0, 1, .2)); b = smin(b, chain(p, [d * 180, d * 380 + t * 60, d * 620 - t * 50, d * 800 + A(0, 200, 0)], [64, 34, 22, 8]), 36)
        return b
    return S(f, (-860, -760, -860), (860, 960, 860), 42, 2200, lambda P, N, o: shadeo(tone(P, A(1.25, .95, .42), A(.95, .55, .30), 90), o) + np.exp(-(L(P) / 300) ** 2)[:, None] * A(.8, .6, .2))
def tube(pts, rs, col, col2, t=700, st=26, ring=0.):  # a vessel or an airway along points
    pts = [A(*q) for q in pts]; lo = np.min(pts, 0) - max(rs) * 1.5; hi = np.max(pts, 0) + max(rs) * 1.5
    return S(lambda p: chain(p, pts, rs, max(rs) * .5) + (ring * np.cos(L(p - pts[0]) * .07) if ring else 0) + 4 * noise(p, 50, 3), lo, hi, st, t, lambda P, N, o: shadeo(tone(P, A(*col), A(*col2), 90), o))
def bubbles(seed, n=11):  # a bunch of the lung's little sacs, about 560 across
    r = np.random.default_rng(seed); d = fib(n, seed); q = [(*(d[i] * r.uniform(170, 230) * A(1, .8, 1)), r.uniform(105, 160)) for i in range(n)]
    def f(p): b = sph(p, (0, 0, 0), 150); return functools.reduce(lambda a, k: smin(a, sph(p, k[:3], k[3]), 13), q, b)
    def c(P, N, o): v = np.abs(noise(P, 46, 7)); k = tone(P, A(.96, .68, .68), A(.88, .50, .56), 80); k = paint(k, v < .07, A(.74, .12, .18)); return shadeo(k, o)
    return S(f, (-400, -360, -400), (400, 360, 400), 27, 820, c)
def gristle(R, s=1.):  # one of the windpipe's C rings, open at +z
    a = np.linspace(.62, 2 * np.pi - .62, 20); return S(lambda p: chain(p * A(1, .75, 1), [(R * np.sin(q), 0, R * np.cos(q)) for q in a], [62] * 20) + 5 * noise(p, 60, 2), (-R - 100, -100, -R - 100), (R + 100, 100, R + 100), 34, 620, lambda P, N, o: shadeo(tone(P, A(.95, .92, .86), A(.80, .74, .68), 120), o))
def tonsil(seed):  # pitted, swollen; about 1300 high
    r = np.random.default_rng(seed); d = fib(26, seed)
    def f(p):
        b = ell(p, (0, 560, 0), (420, 640, 470)) + 22 * noise(p, 130, 3)
        for i, k in enumerate(d): b = smax(b, -sph(p, A(0, 560, 0) + k * A(430, 650, 480), 54 + i % 4 * 16), 24)
        return b
    def c(P, N, o): k = tone(P, A(.92, .34, .34), A(.70, .14, .20), 130); h = o < .62; k = paint(k, h, A(.94, .90, .62)); return shadeo(k, o + .25 * h)
    return S(f, (-500, -60, -560), (500, 1260, 560), 40, 1700, c)
def uvula(): return S(lambda p: smin(chain(p, [(0, 0, 0), (0, -420, 10), (0, -800, 0)], [330, 190, 120], 90), ell(p, (0, -960, 0), (190, 230, 180)), 70) + 9 * noise(p, 80, 3), (-380, -1230, -380), (380, 60, 380), 36, 760, lambda P, N, o: shadeo(tone(P, A(.94, .36, .36), A(.72, .16, .20), 130), o))
def hair(h, seed):  # one of the nose's, thick as a tree
    r = np.random.default_rng(seed); u, w = r.uniform(-.35, .35, 2); pts = [(u * h * t ** 2, h * t, w * h * t ** 2) for t in np.linspace(0, 1, 8)]
    return S(lambda p: smin(chain(p, pts, [58 * (1 - t * .8) for t in np.linspace(0, 1, 8)], 10), ell(p, (0, 0, 0), (120, 50, 120)), 40) + 3 * np.cos(p[..., 1] * .06), (min(0, u * h) - 130, -60, min(0, w * h) - 130), (max(0, u * h) + 130, h + 40, max(0, w * h) + 130), 24, 420, lambda P, N, o: shadeo(paint(tone(P, A(.34, .19, .10), A(.18, .09, .05), 70), P[:, 1] < 24, A(.90, .52, .44)), o))
def slime(seed):  # what the nose makes
    r = np.random.default_rng(seed); q = [(r.uniform(-150, 150), r.uniform(-20, 60), r.uniform(-150, 150), r.uniform(60, 130)) for _ in range(6)]; return S(lambda p: smax(functools.reduce(lambda a, b: smin(a, b, 60), [ell(p, (x, y, z), (k, k * .7, k)) for x, y, z, k in q]), -p[..., 1] - 30, 20), (-310, -60, -310), (310, 190, 310), 25, 440, lambda P, N, o: shadeo(tone(P, A(.66, .84, .22), A(.42, .60, .10), 80), o) + .16)
def pollen():  # breathed in: a ball of spikes
    d = fib(34, .1)
    def f(p): b = L(p) - 190; return np.minimum(functools.reduce(np.minimum, [cap(p, k * 180, k * 262, 26, 4) for k in d]), b) + 5 * noise(p, 40, 2)
    return S(f, (-280,) * 3, (280,) * 3, 24, 1100, lambda P, N, o: shadeo(paint(tone(P, A(1, .80, .20), A(.88, .56, .10), 70), L(P) > 212, A(1, .92, .52)), o))
def husk(seed):  # another that came this way before him: a dead virus, dried up, its feelers in the air
    d = fib(20, seed)
    def f(p):
        b = ell(p, (0, 0, 0), (120, 104, 120)) + 12 * noise(p, 34, seed)
        for i, k in enumerate(d): t = np.cross(k, (0, 1, .1)); b = smin(b, chain(p, [k * 108, k * 158 + t * (i % 3 - 1) * 12, k * 186 + t * (i % 3 - 1) * 26], [11, 8, 8]), 6); b = smin(b, ell(p, k * 192 + t * (i % 3 - 1) * 30, (20, 16, 20)), 4)
        for s in (-1, 1): b = smax(b, -sph(p, (s * 40, 18, 104), 21), 5)
        return smax(b, -ell(p, (0, -34, 104), (34, 12, 24)), 5)
    def c(P, N, o): k = tone(P, A(.46, .56, .40), A(.30, .36, .30), 50); k = paint(k, L(P) > 172, A(.62, .34, .30)); return shadeo(paint(k, (o < .5) & (P[:, 2] > 70), A(.05, .03, .05)), o)
    return S(f, (-226,) * 3, (226,) * 3, 13, 1500, c)
if __name__ == '__main__':
    import sys; from view import *; L_ = [pill(), fishbone(), core(), corn(), gland(), polyps(1), villi(1), disc(), plaque(1), strings(3000, 1), node(), bubbles(1), gristle(980), tonsil(1), uvula(), hair(1500, 1), slime(1), pollen(), husk(1), pea()]; W = Image.new('RGB', (2000, 1600))
    for i, m in enumerate(L_):
        c = (m.P.min(0) + m.P.max(0)) / 2; r = np.ptp(m.P, axis=0).max(); k = (.35 + .65 * np.clip(m.N @ A(.4, .7, .6), 0, 1))[:, None]; W.paste(shot([Batch(m.P[m.I], (m.C * k)[m.I], None, None, True)], c + A(.5, .35, 1.0) * r * 1.05, c, (400, 400), 50, (.25, .2, .25)), (i % 5 * 400, i // 5 * 400))
    W.save(sys.argv[1]); print(sum(len(m.I) for m in L_))
