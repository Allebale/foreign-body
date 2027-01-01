# What the mod needs of the level: src/level_data.h (ways that shut, fights, enemies, weapons, feelers, what glows, acid and slime)
import math, numpy as np
from level import *
AB, KI, NE, PL, ST, MA = 'ANTIBODY', 'KILLER', 'NEUTRO', 'PLATELET', 'STAR', 'MACRO'
# name, x, z, floor hint, width, height, the way it faces (degrees). They are drawn as a ring of muscle, wider than the way
DOORS = [('cardia', 0, 3850, 900, 820, 640, 0), ('valve1', -1200, 9150, 4200, 900, 880, 0), ('valve2', -500, 10180, 4200, 900, 880, 50), ('mitral', 0, 11130, 4200, 900, 880, 0), ('pulmo', 0, 16750, 4200, 880, 880, 0), ('carina', 0, 26560, 5300, 840, 690, 0), ('glottis', 0, 26950, 9000, 840, 880, 0), ('choana', 0, 21500, 9000, 900, 920, 0), ('vesti', 0, 14150, 9700, 900, 980, 0)]
# pools: round (x, z, radius) or box (x0, z0, x1, z1), its height, the bottom of it (he is over it only above that), slime or acid
POOLS = [('stomach', 'box', -3300, -3700, 3300, 3150, -140, -900, 0), ('reflux', 'round', 0, 5400, 1330, 0, -900, 300, 0), ('lung', 'box', -4000, 19300, 4000, 26400, 3760, 3000, 1), ('moat', 'round', 0, 10700, 3200, 0, 9060, 8300, 1)]
def snap(x, z, y, room=95):  # the nearest place to stand by there, clear of the walls and of what is solid
    for d in range(0, 700, 35):
        for k in range(max(1, d // 18)):
            w = k * 2 * math.pi / max(1, d // 18); px, pz = x + d * math.cos(w), z + d * math.sin(w)
            if not inside((px, y, pz)): continue
            f = floor_at(px, pz, y)
            if f is None or f < y - 680: continue
            if any((math.hypot(px - q[2], pz - q[3]) < q[4] if q[1] == 'round' else q[2] < px < q[4] and q[3] < pz < q[5]) and q[7] < f < (q[6] + 40 if q[0] != 'stomach' else 75) for q in POOLS): continue
            if any(abs(f - q[:, 1].min()) < 260 and q[:, 0].min() - 60 < px < q[:, 0].max() + 60 and q[:, 2].min() - 60 < pz < q[:, 2].max() + 60 and np.ptp(q[:, 0]) < 1300 for q, _ in SOLID): continue
            e = [floor_at(px + 60 * a, pz + 60 * b, f + 100) for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))]
            if all(v is not None and abs(v - f) < 60 for v in e) and (air(np.array([(px + room * a, f + 130, pz + room * b) for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))])) < 0).all(): return px, f, pz
    raise SystemExit(('nowhere', x, z, y))
if not OBJ: dress()
def ramp(t, r=960): a = math.pi + t * 2 * math.pi; return 1 * (carve.GUL['c'][0] + r * math.sin(a)), carve.GUL['c'][1] + r * math.cos(a), 560 + 900 * t + 250
I_, U_ = carve.STOMACH, carve.LUNG
# weapons and nerves: kind, x, z, hint, how high over the floor
ITEMS = [('SMG', 0, 0, 500, 110), ('SHOTGUN', I_[8][0], I_[8][1], 500, 90), ('RIFLE', -2450, 8850, 4200, 90), ('BAZOOKA', 0, 25500, 9000, 90), ('NERVE1', U_[7][0], U_[7][1], 5100, 170), ('NERVE2', U_[10][0], U_[10][1], 5100, 170), ('NERVE3', U_[13][0], U_[13][1], 5200, 170)]
for x, z, y in ((200, -3050, 600), (-500, 150, 500), (500, -300, 500), (I_[10][0], I_[10][1], 500), (I_[4][0], I_[4][1], 600), (0, 4300, 900), ramp(.9), ramp(1.9), ramp(2.9), (120, 6800, 4200), (-1100, 8300, 4200), (100, 10700, 4200), (-1500, 13000, 4300), (1500, 13000, 4300), (-900, 15600, 4300), (900, 15600, 4300), (300, 17300, 4300), (1300, 20100, 4500), (400, 23300, 4900), (-400, 22700, 4900), (300, 26250, 5400), (0, 27700, 5400), (600, 27900, 5400), (-500, 26000, 9000), (500, 26000, 9000), (-1300, 22600, 9000), (1300, 22600, 9000), (0, 19300, 9700), (900, 18000, 9700), (-900, 16200, 9700), (0, 13900, 9700), (-1400, 10700, 9700), (1400, 10700, 9700), (-900, 12200, 9700), (900, 12200, 9700), (0, 9300, 9700)): ITEMS.append(('AMMO', *snap(x, z, y), None))
for x, z, y in ((-250, -3050, 600), (650, 300, 500), (I_[8][0] - 120, I_[8][1] + 100, 500), (0, 3500, 900), ramp(1.4), ramp(2.4), ramp(3.4), (-1300, 9500, 4200), (0, 15800, 4300), (0, 12200, 4300), (1000, 18700, 4400), (0, 22650, 4900), (-1900, 24900, 5200), (0, 28900, 5400), (0, 25800, 9000), (-1600, 23200, 9000), (1500, 25700, 9000), (-900, 18300, 9700), (900, 15800, 9700), (0, 14700, 9700), (-1300, 12000, 9700), (1300, 12000, 9700), (0, 11900, 9700)): ITEMS.append(('HEALTH', *snap(x, z, y), None))
ITEMS = [(k, x, y + 45, z) if u is None else (k, x, floor_near(x, y, z) + u, y) for k, x, y, z, u in ITEMS]
ring = lambda k, cx, cz, r, n, y, off=0: [(k, cx + r * math.sin(2 * math.pi * i / n + off), cz + r * math.cos(2 * math.pi * i / n + off), y) for i in range(n)]
H, Q, N = 4300, 9000, 9700
# name, trigger (x, z, radius, hint), what shuts while it lasts, what its end opens, waves
FIGHTS = [
    ('stomach', (0, 0, 420, 500), ['cardia'], ['cardia'], [ring(AB, 0, 0, 690, 5, 500, .4), ring(AB, 0, 0, 700, 4, 500, .9) + ring(PL, 0, 0, 500, 3, 500), ring(NE, 0, 0, 650, 3, 500, .3) + ring(AB, 0, 0, 600, 4, 500)]),
    ('heart', (0, 13500, 1500, H), ['mitral', 'pulmo'], ['mitral', 'pulmo'], [ring(AB, 0, 13900, 1300, 8, H) + ring(KI, 0, 13900, 1900, 2, H + 500, 1.57), ring(NE, 0, 13900, 1500, 5, H, .3) + ring(PL, 0, 13900, 1000, 5, H) + ring(KI, 0, 13900, 1100, 2, H, .5), [(MA, 0, 15300, H)] + ring(AB, 0, 13900, 1250, 7, H, .4) + ring(ST, 0, 13900, 900, 2, H, 1)]),
    ('throat', (0, 24500, 900, Q), ['glottis', 'choana'], ['glottis', 'choana'], [ring(AB, 0, 24000, 1100, 9, Q, .3) + ring(NE, 0, 24000, 800, 3, Q), ring(ST, 0, 24000, 900, 3, Q) + ring(PL, 0, 24000, 700, 6, Q) + ring(KI, 0, 24000, 1050, 3, Q, .5), [(MA, -900, 22800, Q), (MA, 900, 22800, Q)] + ring(NE, 0, 24200, 1000, 4, Q) + ring(KI, 0, 24000, 900, 2, Q, 1.2) + ring(AB, 0, 24000, 700, 4, Q)]),
    ('nose', (0, 11600, 900, N), ['vesti'], [], [])]
# those that wait: kind, x, z, hint, after which place (a life lost past it: they are not there again)
ROAM = [(AB, 300, -2650, 600, 0), (PL, 230, -1470, 600, 0), (AB, -700, 100, 500, 0), (PL, I_[8][0], I_[8][1], 500, 0), (KI, I_[8][0] + 60, I_[8][1] - 80, 500, 0), (PL, I_[10][0], I_[10][1], 500, 0), (NE, I_[10][0], I_[10][1], 500, 0), (PL, 330, 2020, 700, 0), (AB, 0, 3400, 900, 0)]
ROAM += [(AB, *ramp(t), 1) for t in (.35, 1.05, 1.15, 2.05, 2.15, 2.9)] + [(PL, *ramp(t), 1) for t in (.7, 1.6, 2.5, 3.1)] + [(KI, *ramp(1.7), 1), (KI, *ramp(3.35), 1), (NE, *ramp(2.7), 1)]
ROAM += [(NE, -400, 7600, H, 2), (AB, -1000, 8000, H, 2), (PL, -1200, 8700, H, 2), (AB, -1250, 9550, H, 2), (NE, -900, 9900, H, 2), (KI, -250, 10400, H, 2), (PL, 0, 10800, H, 2), (MA, -2100, 8850, H, 2), (AB, -2500, 8750, H, 2)]
ROAM += [(NE, 100, 17500, H, 3), (NE, 500, 17800, H, 3), (KI, 1100, 18700, H, 3), (AB, 1100, 19100, H, 3), (PL, 250, 21370, 4700, 3), (AB, 300, 22800, 4900, 3), (AB, -400, 23200, 4900, 3), (KI, 100, 23400, 4900, 3), (PL, -1150, 22800, 5000, 3), (KI, -2700, 22300, 5100, 3), (AB, -2800, 21950, 5100, 3), (PL, 1150, 23250, 5000, 3), (ST, 2600, 23900, 5100, 3), (NE, 2500, 24100, 5100, 3), (PL, -300, 24150, 5000, 3), (ST, -1750, 25050, 5200, 3), (AB, -1900, 25250, 5200, 3), (PL, 500, 25400, 5200, 3), (AB, -200, 26200, 5400, 3)]
ROAM += [(AB, -300, 28500, 5400, 5), (AB, 300, 28500, 5400, 5)] + [(PL, 700 * math.sin(math.radians(q)), 28250 + 700 * math.cos(math.radians(q)), h + 150, 5) for q, h in carve.ledges()[3::4]] + [(KI, 0, 27500, 9000, 5)]
ROAM += [(NE, 100, 20800, 9200, 7), (NE, -100, 20000, 9600, 7), (AB, 0, 19400, N, 7), (KI, -900, 18400, N, 7), (AB, -1000, 17300, N, 7), (MA, -900, 16300, N, 7), (PL, -700, 15600, N, 7), (KI, 900, 17600, N, 7), (AB, 1000, 16700, N, 7), (NE, 900, 16000, N, 7), (ST, 800, 15300, N, 7), (PL, 700, 18800, N, 7), (AB, 0, 14600, N, 7)]
ROAM = [(k, *snap(x, z, y), g) for k, x, z, y, g in ROAM]; FIGHTS = [(n, t, a, b, [[(k, *snap(x, z, y)) for k, x, z, y in w] for w in W]) for n, t, a, b, W in FIGHTS]
CHECK = [('start', 0, -2980, 600, 0), ('gullet', 0, 4180, 900, 0), ('artery', 0, 6900, 4200, 0), ('lung', 0, 17100, 4300, 0), ('trunk', 0, 22900, 4900, 0), ('wind', 0, 27500, 5300, 0), ('throat', 0, 27350, 9000, 180), ('nose', 0, 21100, 9100, 180), ('end', 0, 14700, 9700, 180)]
def feelers():  # what reaches out of the walls: a feeler, or a blister that bursts by him
    o = []; r = np.random.default_rng(12)
    def one(p, d, k, reach=1500):
        q = ray(p, d, reach)
        if q and abs(q[1][1]) < .75: o.append((*(q[0] - q[1] * 14), *q[1], 1 if r.random() < k else 0))
    def along(name, n, blister, hs=(110, 330)):
        pts = next(w.p for w in ROOMS if w.name == name); s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(pts, axis=0), axis=1))]
        for i in range(n):
            t = (i + r.uniform(.15, .85)) / n * s[-1]; k = min(np.searchsorted(s, t, 'right') - 1, len(pts) - 2); u = (t - s[k]) / (s[k + 1] - s[k]); p = pts[k] + (pts[k + 1] - pts[k]) * u; d = pts[k + 1] - pts[k]; side = 1 if i % 2 else -1; one(p + A(0, r.uniform(*hs), 0), (side * d[2] + d[0] * r.uniform(-.2, .2), 0, -side * d[0] + d[2] * r.uniform(-.2, .2)), blister)
    for i in range(34): t = .15 + i * .097; a = math.pi + t * 2 * math.pi; one(A(960 * math.sin(a), 560 + 900 * t + r.uniform(110, 300), 5400 + 960 * math.cos(a)), (math.sin(a), 0, math.cos(a)), .25)
    along('cardia', 6, .2); along('artery', 22, .55); along('clot', 6, .5); along('pulmo', 18, .4); along('carina', 6, .2); along('glottis', 6, .3); along('choana', 26, .15); along('vesti', 8, .2)
    for i in range(22): z = 15200 + (i // 2) * 330; one(A((1 if i % 2 else -1) * 900, 9300 + r.uniform(110, 330), z), ((1 if i % 2 else -1), 0, .1), .3)
    return o
O = lambda x, y, z: (x + OFF[0], y + OFF[1], z + OFF[2])
def f3(*v): return ', '.join('%.1ff' % q for q in v)
def write(path):
    H_ = feelers(); dn = [d[0] for d in DOORS]; o = ['// Made by tools/data.py from the level: do not edit.', '#pragma once', 'enum Kind { ANTIBODY, KILLER, NEUTRO, PLATELET, STAR, MACRO, KINDS };', 'enum ItemKind { I_SMG, I_SHOTGUN, I_RIFLE, I_BAZOOKA, I_NERVE1, I_NERVE2, I_NERVE3, I_AMMO, I_HEALTH };']
    o.append('enum DoorId { ' + ', '.join('D_' + n.upper() for n in dn) + ', DOORS };')
    row = lambda decl, L_: o.append(decl + ' = {\n' + ',\n'.join('\t{%s}' % q for q in L_) + '};')
    row('struct DoorAt { float x, y, z, width, height, yaw; };\nconst DoorAt kDoors[]', [f3(*O(x, floor_near(x, z, h), z), w, t, y) for n, x, z, h, w, t, y in DOORS])
    row('struct ItemAt { int kind; float x, y, z; };\nconst ItemAt kItems[]', ['I_%s, %s' % (k, f3(*O(x, y, z))) for k, x, y, z in ITEMS])
    row('struct SpawnAt { int kind; float x, y, z; int after; };\nconst SpawnAt kRoam[]', ['%s, %s, %d' % (k, f3(*O(x, y, z)), g) for k, x, y, z, g in ROAM])
    for n, t, s, e, W in FIGHTS:
        for i, L_ in enumerate(W): o.append('const SpawnAt kWave_%s_%d[] = {%s};' % (n, i, ', '.join('{%s, %s, 0}' % (k, f3(*O(x, y, z))) for k, x, y, z in L_)))
    mask = lambda L_: '0' if not L_ else ' | '.join('1u << D_%s' % q.upper() for q in L_)
    row('struct WaveAt { const SpawnAt* at; int count; };\nstruct FightAt { const char* name; float x, y, z, radius; unsigned shut, open; int waves; WaveAt wave[4]; };\nenum FightId { ' + ', '.join('F_' + f[0].upper() for f in FIGHTS) + ', FIGHTS };\nconst FightAt kFights[]', ['"%s", %s, %s, %s, %d, {%s}' % (n, f3(*O(t[0], floor_near(t[0], t[1], t[3]), t[1]), t[2]), mask(s), mask(e), len(W), ', '.join('{kWave_%s_%d, %d}' % (n, i, len(q)) for i, q in enumerate(W)) or '{0, 0}') for n, t, s, e, W in FIGHTS])
    row('enum CheckId { ' + ', '.join('C_' + c[0].upper() for c in CHECK) + ', CHECKS };\nstruct CheckAt { float x, y, z, yaw; };\nconst CheckAt kChecks[]', [f3(*O(x, floor_near(x, z, h) + 20, z), y) for n, x, z, h, y in CHECK])
    row('struct HandAt { float x, y, z, nx, ny, nz; int blister; };\nconst HandAt kHands[]', ['%s, %.3ff, %.3ff, %.3ff, %d' % (f3(*O(*h[:3])), *h[3:6], h[6]) for h in H_])
    row('struct GlowAt { float x, y, z, size, r, g, b; };\nconst GlowAt kGlows[]', ['%s, %.2ff, %.2ff, %.2ff, %.2ff' % (f3(*O(*g[:3])), *g[3:]) for g in GLOWS])
    row('enum PoolId { ' + ', '.join('P_' + q[0].upper() for q in POOLS) + ', POOLS };\nstruct PoolAt { int round; float a, b, c, d, y, bottom; int slime; }; // round: x, z, radius; else x0, z0, x1, z1\nconst PoolAt kPools[]', ['%d, %s, %d' % (q[1] == 'round', f3(q[2] + OFF[0], q[3] + OFF[2], q[4] + (0 if q[1] == 'round' else OFF[0]), q[5] + (0 if q[1] == 'round' else OFF[2]), q[6] + OFF[1], q[7] + OFF[1]), q[8]) for q in POOLS])
    P = lambda n, x, y, z: 'const float k%sX = %.1ff, k%sY = %.1ff, k%sZ = %.1ff;' % (n, x + OFF[0], n, y + OFF[1], n, z + OFF[2])
    g, w = carve.GUL, carve.WIN; o += [P('Boss', 0, 8850, 8350), P('Pit', 0, 9300, 10700), 'const float kPitR = 2250;', P('Gullet', g['c'][0], g['y0'], g['c'][1]), 'const float kGulletR = %.1ff, kGulletTop = %.1ff;' % (g['R'], g['y0'] + g['pitch'] * g['turns'] + OFF[1]), P('Wind', w['c'][0], w['y0'], w['c'][1]), 'const float kWindR = %.1ff, kWindTop = %.1ff;' % (w['R'], w['y1'] + OFF[1]), P('Heart', 0, 3850, 13900), P('Node', 0, 6500, 13900), P('Lung', 0, 3300, 22950)]
    row('const SmsVec3 kVessel[]', [f3(*O(*q)) for n in ('artery', 'pulmo') for q in next(r.p for r in ROOMS if r.name == n)][:0] + [f3(*O(x, y + 480, z)) for n in ('artery',) for x, y, z in next(r.p for r in ROOMS if r.name == n)] + [f3(*O(0, 4700, 13000)), f3(*O(0, 4700, 15000))] + [f3(*O(x, y + 480, z)) for x, y, z in next(r.p for r in ROOMS if r.name == 'pulmo')])
    open(path, 'w').write('\n'.join(o) + '\n'); print(len(H_), 'feelers', len(ROAM), 'roaming', sum(len(q) for f in FIGHTS for q in f[4]), 'in fights', len(ITEMS), 'things')
if __name__ == '__main__': write(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../src/level_data.h'))
