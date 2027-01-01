# What the body sends after him: each piece in its own frame (x right, y up, z forward; about a centimetre a unit), joints as src/body.cpp puts them
import numpy as np, os, struct
from sdf import *
PALE, PINK, DEEP, NUC, YEL, WHITE, DARK = A(.86, .80, .70), A(.92, .52, .50), A(.55, .08, .10), A(.36, .12, .52), A(.93, .78, .30), A(.95, .93, .88), A(.05, .01, .03)
def tone(P, a, b, s=12, seed=3): t = np.clip(.5 + noise(P, s, seed), 0, 1)[:, None]; return a * (1 - t) + b * t
def paint(c, m, col): return np.where(np.asarray(m)[:, None], col, c)
def spot(P, c, at, r, col, soft=1.): t = np.clip((r - L(P - A(*at))) / (r * .3 * soft), 0, 1)[:, None]; return c * (1 - t) + A(*col) * t
def fib(n, k=0): i = np.arange(n) + .5; y = 1 - 2 * i / n; a = i * 2.39996 + k; q = np.sqrt(1 - y * y); return np.stack([q * np.cos(a), y, q * np.sin(a)], 1)
def eyeball(P, c, at, r, look=(0, 0, 1), iris=(.95, .55, .05), lit=1.):
    u = P - A(*at); l = L(u); t = (u @ A(*look)) / np.maximum(l, 1e-6); d = l < r * 1.09; c = paint(c, d, WHITE * lit); c = paint(c, d & (t > .62), A(*iris) * lit); return paint(c, d & (t > .87), DARK)
# --- the antibody: a Y on two legs, an eye in its fork, a clamp on each arm. about 220 high
def ab_trunk(p):
    y = p[..., 1]; b = chain(p, [(-7, 78, 0), (-7, 118, 0), (-5, 146, 0)], [9.5, 10.5, 10], 5); b = smin(b, chain(p, [(7, 78, 0), (7, 118, 0), (5, 146, 0)], [9.5, 10.5, 10], 5), 2.2)  # two strands, side by side
    b = b + .9 * np.cos(y * .62); b = smin(b, ell(p, (0, 74, 0), (17, 11, 12)), 6)
    for s in (-1, 1): b = smin(b, chain(p, [(s * 4, 144, 0), (s * 17, 158, 0), (s * 29, 170, 0)], [11, 10, 9], 5), 6)
    b = smin(b, sph(p, (0, 164, 5), 13.5), 4); lid = smax(sph(p, (0, 164, 5), 15.5), p[..., 2] - 9 - (p[..., 1] - 164) * .7, 2); return np.minimum(b, lid) + noise(p, 5, 4) * .5
def ab_trunk_c(P, N, o):
    c = tone(P, A(.93, .74, .34), A(.80, .45, .22), 10); c = c * (.62 + .38 * np.clip(np.cos(P[:, 1] * .62) + .6, 0, 1))[:, None]; c = paint(c, np.abs(P[:, 0]) < 1.6 * (P[:, 1] < 146), A(.45, .16, .14)); lid = L(P - A(0, 164, 5)) > 14.6; e = eyeball(P, c, (0, 164, 5), 13.6, (0, -.05, 1), (.85, .10, .10)); return np.where(lid[:, None], c, e)
def ab_arm(p): b = smin(chain(p, [(-3, 0, 0), (-3.5, -18, 0), (-2, -36, 0)], [6.8, 6.8, 5.6], 4), chain(p, [(3.5, 0, 0), (4, -18, 0), (2, -36, 0)], [6.2, 6.4, 5.4], 4), 1.6); return smin(b, sph(p, (0, 0, 0), 9), 4) + .7 * np.cos(p[..., 1] * .7)
def ab_arm_c(P, N, o): return tone(P, A(.95, .70, .30), A(.80, .40, .20), 9) * (.7 + .3 * np.clip(o, 0, 1))[:, None]
def ab_claw(p):  # the forearm and what it binds with: two lobes with a notch, hooked
    b = chain(p, [(0, 0, 0), (0, -14, 0), (0, -26, 0)], [6, 6.6, 6], 4)
    for s in (-1, 1): b = smin(b, chain(p, [(s * 3, -26, 0), (s * 12, -40, 1), (s * 12.5, -56, 3), (s * 5.5, -68, 5)], [6.4, 6.6, 5, 1.0]), 3); b = np.minimum(b, np.minimum(cap(p, (s * 8, -46, 2), (s * 3.2, -49, 3), 1.8, .4), cap(p, (s * 8, -55, 3), (s * 3, -58, 4), 1.7, .4)))
    return b + noise(p, 4, 6) * .4
def ab_claw_c(P, N, o): c = ab_arm_c(P, N, o); t = np.clip((-P[:, 1] - 30) / 16, 0, 1)[:, None]; c = c * (1 - t) + tone(P, A(.86, .16, .20), A(.55, .05, .16), 7) * t; return paint(c, (np.abs(P[:, 0]) < 6.4) & (P[:, 1] < -43) & (P[:, 1] > -62), PALE)
def ab_thigh(p): return chain(p, [(0, 0, 0), (0, -20, 2), (0, -42, 0)], [8, 6.8, 4.6], 4) + .5 * np.cos(p[..., 1] * .7)
def ab_shin(p):
    b = chain(p, [(0, 0, 0), (0, -16, -2), (0, -36, 0)], [5, 4.6, 3.4], 3)
    for x, z in ((-8, 10), (0, 15), (8, 10), (0, -9)): b = smin(b, chain(p, [(0, -36, 0), (x * .6, -39, z * .6), (x, -42, z)], [3.4, 3, 1.6]), 2)
    return b
# --- the killer cell: a ball bristling with feelers over a skirt of tentacles; it throws what dissolves. about 270 high
_kf = fib(46, .7)
def k_body(p):
    c = A(0, 168, 0); q = p - c; b = L(q) - 58 + 3.4 * noise(p, 17, 3)
    for d in _kf:
        if d[2] > .62 and abs(d[1]) < .55: continue
        e = np.minimum(cap(q, d * 54, d * 80, 3.2, 2.4), sph(q, d * 83, 5.6)); b = np.where(e < 14, smin(b, e, 3), b)
    b = smax(b, -ell(q, (0, -13, 57), (31, 12, 22)), 4)
    for i in range(-4, 5): x = i * 6.6; b = np.minimum(b, np.minimum(cap(q, (x, -4 - abs(i) * .9, 50 - abs(i) * 1.7), (x, -14, 52 - abs(i) * 1.7), 2.6, .5), cap(q, (x + 3.3, -23 + abs(i) * .9, 49 - abs(i) * 1.7), (x + 3.3, -14, 51 - abs(i) * 1.7), 2.4, .5)))
    for x, y, r in ((-20, 18, 9), (20, 18, 9), (0, 27, 11)): b = np.minimum(b, sph(q, (x, y, 47 if x else 48), r)); b = smin(b, smax(sph(q, (x, y, 46 if x else 47), r + 3), -(q[..., 1] - y - r * .42), 1), 1.5)
    return b
def k_body_c(P, N, o):
    q = P - A(0, 168, 0); c = tone(P, A(.42, .62, .86), A(.26, .30, .66), 20); c = c + np.clip(noise(P, 9, 8) * 3 - 1.4, 0, 1)[:, None] * A(.4, .45, .3); l = L(q); c = paint(c, l > 74, A(.96, .60, .28)); c = paint(c, (np.abs(q[:, 0]) < 33) & (np.abs(q[:, 1] + 13) < 14) & (q[:, 2] > 34) & (l < 56), A(.20, .02, .10)); t = (np.abs(q[:, 0]) < 32) & (np.abs(q[:, 1] + 13.5) < 10.5) & (q[:, 2] > 40) & (o > .55); c = paint(c, t, PALE)
    for x, y, r in ((-20, 18, 9), (20, 18, 9), (0, 27, 11)): c = eyeball(q, c, (x, y, 47 if x else 48), r, (0, -.1, 1), (.98, .85, .10), 1.05)
    return c
def k_tent(p): b = chain(p, [(0, 0, 0), (0, -34, 7), (0, -66, 5), (0, -92, 14), (0, -104, 27)], [13, 10.5, 8, 6, 2.2], 5); return b + 1.3 * np.cos(p[..., 1] * .5) + np.where(p[..., 2] > 4, 0, 0)
def k_tent_c(P, N, o): c = tone(P, A(.36, .52, .82), A(.22, .22, .56), 12); return paint(c, (N[:, 2] > .55) & (np.cos(P[:, 1] * .5) < -.1), A(.95, .72, .60))
# --- the neutrophil: fast, on four stubs, see-through pale with its strung-out nucleus showing. about 125 high
def n_body(p):
    b = chain(p, [(0, 82, 42), (0, 88, 4), (0, 80, -42)], [27, 25, 21], 14) + 3.2 * noise(p, 14, 2); b = smin(b, chain(p, [(0, 90, 50), (0, 104, 64), (0, 108, 74)], [19, 15, 13], 6), 7)
    for i, (x, y, z) in enumerate(((7, 110, 30), (-6, 113, 6), (6, 108, -18), (-3, 100, -40))): b = smin(b, sph(p, (x, y, z), 11), 3)
    return smin(b, chain(p, [(0, 82, -55), (0, 78, -76), (4, 88, -96)], [12, 7, 2]), 6)
def n_body_c(P, N, o):
    c = tone(P, A(.93, .84, .86), A(.80, .60, .70), 14); c = c - np.clip(noise(P, 3.4, 9) * 3 - 1.3, 0, 1)[:, None] * A(.25, .45, .25)
    for x, y, z in ((7, 110, 30), (-6, 113, 6), (6, 108, -18), (-3, 100, -40)): c = spot(P, c, (x, y, z), 15, NUC)
    return paint(c, cap(P, (7, 110, 30), (-6, 113, 6), 5) < 1, NUC)
def n_head(p):  # its neck's end at 0
    b = smin(ell(p, (0, 9, 6), (17, 14, 18)), cap(p, (0, 8, 14), (0, 6, 36), 12, 8), 6); b = smin(b, cap(p, (0, -5, 4), (0, -15, 31), 9, 6), 3)
    for i in range(6):
        for s in (-1, 1): z = 16 + i * 4.6; b = np.minimum(b, cap(p, (s * (8.6 - i * .5), 2, z), (s * (8.4 - i * .5), -6 - (i == 4) * 3, z + 1), 1.9, .4)); b = np.minimum(b, cap(p, (s * (6.6 - i * .4), -9 - i * 1.0, z - 2), (s * (6.8 - i * .4), -1, z - 1), 1.7, .4))
    for s in (-1, 1): b = np.minimum(b, sph(p, (s * 10, 16, 15), 6.2)); b = smin(b, chain(p, [(s * 9, 20, 2), (s * 16, 32, -6), (s * 15, 44, -4)], [4, 3, 2.6]), 3)
    return b + noise(p, 6, 6) * .7
def n_head_c(P, N, o):
    c = tone(P, A(.95, .85, .85), A(.82, .60, .68), 9); m = (np.abs(P[:, 0]) < 9) & (P[:, 1] < 2.5) & (P[:, 1] > -13) & (P[:, 2] > 10) & (P[:, 2] < 39); c = paint(c, m & (o < .5), A(.45, .04, .12)); c = paint(c, m & (o >= .5) & (np.abs(P[:, 0]) > 5.2), WHITE)
    for s in (-1, 1): c = eyeball(P, c, (s * 10, 16, 15), 6.3, (s * .45, .1, .88), (.95, .10, .25), 1.05); c = spot(P, c, (s * 15, 44, -4), 5, (.95, .35, .45))
    return c
def n_leg(p): b = chain(p, [(0, 0, 0), (0, -26, 5), (0, -52, -3), (0, -72, 2)], [14, 10.5, 8, 8], 6); return smin(b, ell(p, (0, -78, 7), (12, 6, 15)), 4) + noise(p, 8, 5) * 1.1
def n_leg_c(P, N, o): return tone(P, A(.93, .82, .84), A(.76, .54, .66), 10)
# --- the platelet: woken, a spiked disc that spins; its eye in the middle
def p_disc(p):
    a = np.arctan2(p[..., 0], p[..., 2]); r = np.hypot(p[..., 0], p[..., 2]); y = np.abs(p[..., 1]); b = np.sqrt((r / 33) ** 2 + (y / 11) ** 2); b = (b - 1) * 11 + 1.2 * noise(p, 8, 3)
    for i in range(11):
        w = i * 2 * np.pi / 11 + .12 * np.sin(i * 5); l = 62 + 10 * np.sin(i * 2.3); d = A(np.sin(w), 0, np.cos(w)); t = A(np.cos(w), 0, -np.sin(w)); b = smin(b, chain(p, [d * 26, d * 46 + t * 6, d * l + t * 17], [8, 5, .5]), 4)
    return b
def p_disc_c(P, N, o): r = np.hypot(P[:, 0], P[:, 2]); t = np.clip((r - 28) / 26, 0, 1)[:, None]; return tone(P, A(.96, .82, .52), A(.88, .55, .34), 8) * (1 - t) + A(.70, .10, .12) * t
def p_eye(p): b = sph(p, (0, 0, 0), 17); return np.minimum(b, smax(sph(p, (0, 0, 0), 20), 9 - np.abs(p[..., 1]) - np.where(p[..., 2] < 0, 30, 0), 2))
def p_eye_c(P, N, o): c = tone(P, A(.92, .60, .40), A(.80, .35, .28), 7); return np.where((L(P) < 18.2)[:, None], eyeball(P, c, (0, 0, 0), 17, (0, 0, 1), (.98, .30, .08), 1.05), c)
# --- five antibodies joined at their feet: the star that hangs in the air and stares
def s_core(p):
    b = torus(p, (0, 0, 0), (0, 0, 1), 34, 9) + 1.4 * np.cos(np.arctan2(p[..., 0], p[..., 1]) * 20); b = np.minimum(b, sph(p, (0, 0, 0), 27))
    for i in range(5): w = i * 2 * np.pi / 5; b = smin(b, sph(p, (34 * np.sin(w), 34 * np.cos(w), 0), 13), 3)
    return b
def s_core_c(P, N, o): c = tone(P, A(.95, .72, .30), A(.75, .36, .18), 9); return np.where((L(P) < 28.6)[:, None], eyeball(P, c, (0, 0, 0), 27, (0, 0, 1), (.55, .12, .85), 1.1), c)
def s_ray(p):  # one of the five, out along +y
    b = smin(chain(p, [(-5, 34, 0), (-5.5, 60, 0), (-5, 78, 0)], [7, 7.4, 7], 4), chain(p, [(5, 34, 0), (5.5, 60, 0), (5, 78, 0)], [7, 7.4, 7], 4), 1.6) + .8 * np.cos(p[..., 1] * .6)
    for s in (-1, 1): b = smin(b, chain(p, [(s * 4, 77, 0), (s * 19, 96, 0), (s * 32, 114, 0)], [7.5, 7, 6.6], 4), 4); b = smin(b, np.minimum(chain(p, [(s * 32, 114, 0), (s * 30, 128, 3), (s * 34, 140, 5)], [6, 4, .6]), chain(p, [(s * 32, 114, 0), (s * 46, 121, 3), (s * 54, 132, 5)], [6, 4, .6])), 2)
    return b
def s_ray_c(P, N, o): t = np.clip((P[:, 1] - 104) / 16, 0, 1)[:, None]; return tone(P, A(.95, .72, .30), A(.78, .40, .20), 9) * (1 - t) + A(.66, .10, .42) * t
# --- the macrophage: a hill that eats. about 340 high
def m_body(p):
    b = smin(ell(p, (0, 148, 0), (112, 104, 92)), ell(p, (10, 236, -10), (84, 62, 66)), 34); b = smin(b, ell(p, (-46, 82, 14), (58, 42, 58)), 24); b = smin(b, ell(p, (52, 84, 0), (56, 44, 60)), 24); b = b + 7 * noise(p, 34, 5) + 2.4 * noise(p, 12, 6)
    b = smax(b, -ell(p, (0, 150, 98), (54, 44, 60)), 12)
    for i in range(12):
        a = i * 2 * np.pi / 12; x, y = 53 * np.cos(a), 150 + 43 * np.sin(a); b = np.minimum(b, cap(p, (x * 1.03, 150 + (y - 150) * 1.04, 78 - abs(x) * .16), (x * .62, 150 + (y - 150) * .58, 92 - abs(x) * .16), 8, 1))
    for x, y, z, r in ((-34, 252, 44, 17), (30, 262, 46, 22), (2, 226, 62, 13), (66, 226, 30, 12)): b = np.minimum(b, sph(p, (x, y, z), r)); b = smin(b, smax(sph(p, (x, y, z - 1), r + 4.5), -(p[..., 1] - y - r * .4), 2), 5)
    return b
MEYES = ((-34, 252, 44, 17), (30, 262, 46, 22), (2, 226, 62, 13), (66, 226, 30, 12))
def m_body_c(P, N, o):
    c = tone(P, A(.80, .74, .84), A(.60, .46, .68), 34); c = c * (.8 + .35 * np.clip(noise(P, 11, 3) + .4, 0, 1))[:, None]
    for x, y, z, r, q in ((70, 170, 58, 22, (.86, .30, .22)), (-86, 150, 40, 26, (.44, .66, .28)), (-70, 90, 62, 20, (.92, .72, .26)), (40, 92, 60, 18, (.80, .22, .26)), (-20, 200, -72, 40, (.38, .14, .52)), (30, 170, -86, 34, (.38, .14, .52))): c = spot(P, c, (x, y, z), r * 1.35, q, 1.6)  # what it has eaten shows through
    i = L((P - A(0, 150, 84)) / A(56, 46, 60)) < 1; c = paint(c, i, A(.40, .03, .12)); 
    for k in range(12): a = k * 2 * np.pi / 12; x, y = 53 * np.cos(a), 43 * np.sin(a); c = paint(c, cap(P, (x * 1.0, 150 + y, 80 - abs(x) * .16), (x * .62, 150 + y * .58, 92 - abs(x) * .16), 8.6, 1.8) < 0, PALE)
    for x, y, z, r in MEYES: c = eyeball(P, c, (x, y, z), r, (0, -.12, .99), (.55, .90, .15), 1.05)
    return c
def m_arm(p):
    b = chain(p, [(0, 0, 0), (10, -48, 4), (4, -104, 16)], [36, 27, 25], 16); b = smin(b, ell(p, (4, -128, 20), (30, 27, 26)), 10)
    for i in (-1, 0, 1): b = smin(b, chain(p, [(4 + i * 15, -140, 30), (4 + i * 21, -164, 42), (4 + i * 17, -182, 56)], [12, 9.5, 5]), 6); b = smin(b, sph(p, (4 + i * 17, -184, 58), 8.5), 3)
    return b + noise(p, 14, 2) * 2
def m_arm_c(P, N, o): c = tone(P, A(.80, .74, .84), A(.62, .46, .68), 26); t = np.clip((-P[:, 1] - 150) / 26, 0, 1)[:, None]; return c * (1 - t) + A(.86, .44, .60) * t
def m_leg(p): b = chain(p, [(0, 0, 0), (0, -40, 3), (0, -64, 0)], [42, 36, 34], 12); return smin(b, ell(p, (0, -76, 14), (46, 14, 54)), 12) + noise(p, 16, 6) * 2.4
def m_leg_c(P, N, o): return tone(P, A(.76, .68, .80), A(.56, .42, .64), 24)
# --- the mother cell: what makes the antibodies. Its nucleus sits aside, marked like a clock's face. drawn about 11 times this
_bf = fib(60, .2)
def b_body(p):
    b = ell(p, (0, 60, 0), (52, 58, 46)) + 2.6 * noise(p, 13, 3); b = smin(b, ell(p, (0, 4, 0), (32, 30, 28)), 16)
    for i in range(11): w = i * 2 * np.pi / 11; b = smin(b, chain(p, [(26 * np.sin(w), 0, 24 * np.cos(w)), (34 * np.sin(w), -34, 32 * np.cos(w)), (40 * np.sin(w + .3), -72, 38 * np.cos(w + .3)), (54 * np.sin(w + .2), -104, 50 * np.cos(w + .2))], [9, 6.5, 5, 3]), 6)
    b = smax(b, -ell(p, (0, 34, 46), (23, 12, 20)), 3)
    for i in range(-4, 5): b = np.minimum(b, np.minimum(cap(p, (i * 4.8, 44 - abs(i) * .8, 39 - abs(i) * 1.2), (i * 4.8, 34, 41 - abs(i) * 1.2), 1.9, .4), cap(p, (i * 4.8 + 2.4, 25 + abs(i) * .8, 38 - abs(i) * 1.2), (i * 4.8 + 2.4, 34, 40 - abs(i) * 1.2), 1.8, .4)))
    for d in _bf:  # little ones budding all over it
        if d[2] > .35 or d[1] < -.5: continue
        q = A(0, 60, 0) + d * A(50, 56, 44); e = q + d * 11; t = np.cross(d, (0, 1, .1)); t = t / np.linalg.norm(t); m = L(p - q) < 26
        if m.any(): w = p[m]; b[m] = smin(b[m], np.minimum(cap(w, q, e, 1.9), np.minimum(cap(w, e, e + d * 6 + t * 6, 1.7, 1.3), cap(w, e, e + d * 6 - t * 6, 1.7, 1.3))), 1.2)
    return b
def b_body_c(P, N, o):
    c = tone(P, A(.56, .34, .76), A(.36, .22, .62), 18); c = c + np.clip(noise(P, 5, 9) * 3 - 1.3, 0, 1)[:, None] * A(.14, .2, .3); r = L((P - A(0, 60, 0)) / A(52, 58, 46)); c = paint(c, (r > 1.07) & (P[:, 1] > 25), A(.96, .74, .30)); i = L((P - A(0, 34, 41)) / A(25, 13.5, 21)) < 1; c = paint(c, i, A(.34, .02, .12)); c = paint(c, i & (o > .55), PALE); t = np.clip((-P[:, 1] - 20) / 70, 0, 1)[:, None]; return c * (1 - t) + A(.92, .52, .62) * t
def b_eye(p):  # the nucleus: a great eye, its marks round it
    b = sph(p, (0, 0, 0), 21); return np.minimum(b, smin(torus(p, (0, 0, 4), (0, 0, 1), 21, 4.4), smax(sph(p, (0, 0, 0), 24), p[..., 2] - 2, 2), 3))
def b_eye_c(P, N, o):
    a = np.arctan2(P[:, 0], P[:, 1]); c = tone(P, A(.50, .20, .60), A(.34, .12, .48), 8); u = P / np.maximum(L(P), 1e-6)[:, None]; f = (L(P) < 22) & (u[:, 2] > .2); c = paint(c, f, WHITE); c = paint(c, f & (u[:, 2] < .80) & (np.abs(((a / (2 * np.pi) * 10) % 1) - .5) > .30), A(.42, .10, .55)); c = paint(c, f & (u[:, 2] > .80), A(1.0, .62, .08) * 1.1); return paint(c, f & (u[:, 2] > .935), DARK)
def b_arm(p): return chain(p, [(0, 0, 0), (0, -34, 0)], [9.5, 7.6]) + .8 * np.cos(p[..., 1] * .7) + noise(p, 7, 3) * .8
def b_hand(p):
    b = chain(p, [(0, 0, 0), (0, -30, 0), (0, -40, 0)], [7.6, 6.4, 8], 4)
    for i in range(5): w = i * 2 * np.pi / 5; b = smin(b, chain(p, [(3 * np.sin(w), -40, 3 * np.cos(w)), (13 * np.sin(w), -47, 13 * np.cos(w)), (15 * np.sin(w), -57, 15 * np.cos(w))], [4.4, 3.4, 2.4]), 2.4); b = smin(b, sph(p, (15 * np.sin(w), -58, 15 * np.cos(w)), 3.9), 1.5)
    return b + .6 * np.cos(p[..., 1] * .7)
def b_arm_c(P, N, o): return tone(P, A(.62, .40, .78), A(.42, .24, .62), 9)
def b_hand_c(P, N, o): t = np.clip((-P[:, 1] - 38) / 12, 0, 1)[:, None]; return b_arm_c(P, N, o) * (1 - t) + A(.95, .50, .62) * t
# --- things: one of a sphincter's ten folds, a drop, a red cell full of breath, a nerve's knot, a feeler's two halves, a blister
def t_fold(p):  # its tip at 0, out along +y to 640; ten of them shut a way 900 across
    y = p[..., 1]; w = np.maximum(y, 0) * np.tan(np.pi / 10) * 1.12 + 26; b = np.sqrt((p[..., 0] / w) ** 2 + (p[..., 2] / (54 + 22 * np.cos(y * .035))) ** 2) - 1; b = b * np.minimum(w, 54) * .75; b = smax(b, -y - 18, 20); return smax(b, y - 640, 20) + 5 * noise(p, 40, 3) + 2.4 * np.cos(p[..., 0] * .16)
def t_fold_c(P, N, o): t = np.clip(P[:, 1] / 300, 0, 1)[:, None]; c = (A(1.5, .52, .52) * (1 - t) + A(1.15, .34, .32) * t) * (.8 + .3 * noise(P, 26, 5))[:, None]; return c * (.88 + .12 * np.cos(P[:, 0] * .16))[:, None]
def t_drop(p): return smin(sph(p, (0, 0, 0), 17), chain(p, [(0, 8, 0), (0, 22, 0), (0, 36, 0)], [12.5, 6, .6]), 5)
def t_drop_c(P, N, o): c = A(.30, .70, 1.0) * np.ones((len(P), 1)); return spot(P, c, (-6, 6, 13), 6, (1, 1, 1))
def t_red(p): r = np.hypot(p[..., 0], p[..., 1]); h = 5.2 + 3.6 * np.exp(-((r - 17) / 7.5) ** 2) * 1.4 - 2.8 * np.exp(-(r / 9) ** 2); return smax(np.abs(p[..., 2]) - h, r - 25, 7)
def t_red_c(P, N, o): r = np.hypot(P[:, 0], P[:, 1]); t = np.exp(-(r / 10) ** 2)[:, None]; return A(.95, .10, .10) * (1 - t) + A(.62, .02, .05) * t
_nf = fib(13, .4)
def t_nerve(p):
    b = sph(p, (0, 0, 0), 24) + 1.8 * noise(p, 9, 3)
    for i, d in enumerate(_nf): t = np.cross(d, _nf[(i * 5 + 3) % 13]); b = smin(b, chain(p, [d * 20, d * 36 + t * 5, d * 48 - t * 4, d * (60 + i % 3 * 9) + t * 8], [7.5, 4.2, 3, .9]), 4); b = smin(b, cap(p, d * 48 - t * 4, d * 62 - t * 16, 2.6, .8), 2)
    return b
def t_nerve_c(P, N, o): t = np.clip((L(P) - 22) / 40, 0, 1)[:, None]; return A(1.0, .90, .45) * (1 - t) + A(.55, .70, 1.0) * t
def v_root(p): b = chain(p, [(0, 0, 0), (0, -34, 0)], [10, 7.6]); return b + .9 * np.cos(p[..., 1] * .75)
def v_root_c(P, N, o): return tone(P, A(.92, .42, .42), A(.74, .22, .28), 8) * (.8 + .2 * np.cos(P[:, 1] * .75))[:, None]
def v_tip(p):
    b = chain(p, [(0, 0, 0), (0, -24, 0), (0, -46, 3), (0, -56, 6)], [7.6, 6, 4.8, 6.6], 3) + .7 * np.cos(p[..., 1] * .75)
    for i in range(5): b = smin(b, sph(p, (0, -10 - i * 9, 6.8 - i * .5), 3.2 - i * .25), 1.2)
    return b
def v_tip_c(P, N, o): c = v_root_c(P, N, o); c = paint(c, (N[:, 2] > .5) & (P[:, 1] < -5), A(.98, .78, .66)); return spot(P, c, (0, -57, 6), 9, (1.0, .72, .22))
def v_sac(p): return ell(p, (0, 0, 0), (17, 17, 15)) + 1.0 * noise(p, 8, 4)
def v_sac_c(P, N, o): t = np.clip((P[:, 2] - 2) / 12, 0, 1)[:, None]; c = tone(P, A(.86, .26, .26), A(.64, .10, .20), 7) * (1 - t) + A(.95, .90, .46) * t; return paint(c, np.abs(noise(P, 6, 7)) < .05, A(.55, .02, .10))
def mirror(m): S = A(-1, 1, 1); return Mesh(m.P * S, m.N * S, m.C, m.I[:, ::-1])
PARTS = dict(tFold=(t_fold, t_fold_c, (-260, -50, -100), (260, 660, 100), 13, 700), tDrop=(t_drop, t_drop_c, (-20, -20, -20), (20, 40, 20), 1.3, 500), tRed=(t_red, t_red_c, (-28, -28, -12), (28, 28, 12), 1.4, 700), tNerve=(t_nerve, t_nerve_c, (-86, -86, -86), (86, 86, 86), 2.2, 2600),
    yTrunk=(ab_trunk, ab_trunk_c, (-42, 58, -18), (42, 184, 24), 1.3, 2400), yArm=(ab_arm, ab_arm_c, (-14, -46, -13), (14, 12, 13), 1.1, 500), yClaw=(ab_claw, ab_claw_c, (-22, -72, -10), (22, 10, 12), 1.0, 1300), yThigh=(ab_thigh, ab_arm_c, (-12, -50, -12), (12, 12, 12), 1.2, 340), yShin=(ab_shin, ab_arm_c, (-14, -46, -14), (14, 8, 20), 1.1, 620),
    kBody=(k_body, k_body_c, (-94, 74, -94), (94, 262, 94), 2.3, 5600), kTent=(k_tent, k_tent_c, (-17, -110, -17), (17, 17, 34), 1.8, 620),
    nBody=(n_body, n_body_c, (-34, 48, -102), (34, 128, 92), 2.1, 2400), nHead=(n_head, n_head_c, (-24, -26, -18), (24, 50, 50), 1.2, 3000), nLeg=(n_leg, n_leg_c, (-20, -90, -18), (20, 18, 28), 1.8, 620),
    pDisc=(p_disc, p_disc_c, (-84, -16, -84), (84, 16, 84), 1.7, 2200), pEye=(p_eye, p_eye_c, (-22, -22, -22), (22, 22, 22), 1.2, 1000),
    sCore=(s_core, s_core_c, (-52, -52, -30), (52, 52, 30), 1.6, 2600), sRay=(s_ray, s_ray_c, (-60, 22, -10), (60, 146, 12), 1.5, 1100),
    mBody=(m_body, m_body_c, (-140, 26, -120), (140, 312, 116), 4.0, 7000), mArm=(m_arm, m_arm_c, (-52, -200, -46), (56, 46, 74), 3.0, 1300), mLeg=(m_leg, m_leg_c, (-60, -98, -54), (60, 50, 76), 3.6, 700),
    bBody=(b_body, b_body_c, (-82, -112, -80), (82, 142, 66), 2.2, 11000), bEye=(b_eye, b_eye_c, (-29, -29, -28), (29, 29, 26), 1.3, 2600), bArm=(b_arm, b_arm_c, (-14, -46, -14), (14, 14, 14), 1.3, 500), bHand=(b_hand, b_hand_c, (-22, -66, -22), (22, 12, 22), 1.2, 1700),
    vRoot=(v_root, v_root_c, (-14, -46, -14), (14, 14, 14), 1.5, 260), vTip=(v_tip, v_tip_c, (-12, -68, -12), (12, 12, 18), 1.2, 620), vSac=(v_sac, v_sac_c, (-22, -22, -20), (22, 22, 20), 1.5, 460))
MIRRORED = ('yArm', 'yClaw', 'yThigh', 'yShin', 'mArm', 'mLeg', 'bArm', 'bHand')
def one(n): f, c, lo, hi, st, t = PARTS[n]; return n, sculpt(f, lo, hi, st, t, c)
def build(names=None):
    from multiprocessing import Pool
    with Pool(2) as q: return dict(q.map(one, names or list(PARTS), 1))
def lite(m, cut=.76):
    import fast_simplification; from scipy.spatial import cKDTree; P, I = fast_simplification.simplify(m.P.astype('f4'), m.I.astype('i4'), target_reduction=cut, agg=8); k = cKDTree(m.P).query(P)[1]; return Mesh(P.astype(float), m.N[k], m.C[k], I)
def export(M):  # mod/models/body.bin: 'BODY', how many; each: name (16), triangles full, light and lighter, then their corners (3 floats, 4 bytes)
    f = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../mod/models/body.bin'), 'wb'); f.write(b'BODY' + struct.pack('<I', len(M)))
    for n, m in M.items():
        l = lite(m); z = lite(m, .94); f.write(n.encode().ljust(16, b'\0') + struct.pack('<III', len(m.I), len(l.I), len(z.I)))
        for q in (m, l, z): a = np.zeros(len(q.I) * 3, dtype=[('p', '<3f4'), ('c', '4u1')]); i = q.I.ravel(); a['p'] = q.P[i]; a['c'][:, :3] = np.round(np.clip(q.C[i], 0, 1) * 255); a['c'][:, 3] = 255; f.write(a.tobytes())
if __name__ == '__main__':
    import pickle, time; t = time.time(); M = build(); pickle.dump(M, open('/tmp/body/creatures.pkl', 'wb')); export(M); print(round(time.time() - t), 's', {n: len(m.I) for n, m in M.items()}, sum(len(m.I) for m in M.values()))
