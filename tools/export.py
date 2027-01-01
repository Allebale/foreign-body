# The World editor's file: python3 export.py template.smsworld out.smsworld   (and /tmp/body/ground.bin, the ground for the tests)
import sys, json, hashlib, pickle, copy, math
src, out = sys.argv[1:3]
import level; from level import *
import data
def main():
    T = json.load(open(src)); ms, deco = build(); D = dict(ms=ms, deco=deco, solid=SOLID); pickle.dump(D, open('/tmp/body/built.pkl', 'wb'))
    S = {k: copy.deepcopy(T[k]) for k in ('format', 'version', 'base', 'disc', 'stamp', 'edits', 'blank', 'plain', 'sun')}; S.update(name='Foreign Body', author='Allebale', description='Mario was swallowed, and the body takes him for a virus. Up from the stomach, out through the nose.', added=[], paint={}, texturePaint={}, pieces=[], textures=[], models=[], retextures={}, wires=[], messages=[], emptyAll=True, stageObjects=False)
    S['requires'] = [dict(id='foreign-body', name='Foreign Body', version='0.1.0'), dict(id='fludd-weapons', name='FLUDD Weapons', version='1.6.0'), dict(id='brutal-mario', name='Brutal Mario', version='1.2.0'), dict(id='first-person', name='First Person', version='1.3.2')]
    at = lambda x, y, z: [round(x + OFF[0]), round(y + OFF[1]), round(z + OFF[2])]
    f = floor_near(0, -2980, 600); S['start'] = dict(position=at(0, f + 20, -2980), yaw=0); S['flyIn'] = dict(a=at(0, 1500, 1200), b=at(0, 520, -2700))
    def piece(m, label, solid, ground, hidden=False): i = m['id']; S['models'].append(m); S['pieces'].append(dict(uid='p' + i[6:], kind='model', ref=i, label=label, position=[0, 0, 0], yaw=0, scale=1, solid=solid, ground=ground, **({'hidden': True} if hidden else {})))
    ident = lambda s: 'model-' + hashlib.sha1(s.encode()).hexdigest()[:12]
    for M in ms: piece(M.out(ident(M.label)), M.label, True, 'stone')
    for k, M in enumerate(deco): piece(M.out(ident(M.label), k < 2), M.label, False, 'stone')
    H = Model('Body: what is solid of the things (hidden)')
    for P, I in SOLID: H.add('grain', P, np.tile(A(0, 1, 0), (len(P), 1)), P[:, [0, 2]] / 500, np.ones((len(P), 3)), I)
    piece(H.out(ident(H.label), False), H.label, True, 'stone', True)
    B = Model('Body: under everything (hidden)'); q = np.array([(x, -2700., z) for x in (-9000, 0, 9000) for z in np.linspace(-8000, 34000, 6)]); i = np.arange(18).reshape(3, 6); a, b, c, d = i[:-1, :-1].ravel(), i[:-1, 1:].ravel(), i[1:, 1:].ravel(), i[1:, :-1].ravel(); B.add('grain', q, np.tile(A(0, 1, 0), (18, 1)), q[:, [0, 2]] / 5000, np.ones((18, 3)), np.concatenate([np.stack([a, b, c], 1), np.stack([a, c, d], 1)])); piece(B.out(ident(B.label), False), B.label, True, 'death-plane', True)
    tm = {}
    for q in T['added']: tm.setdefault(q['key'], q)
    n = [0]
    def obj(key, p, yaw=0, **kw):
        q = copy.deepcopy(tm[key]); [q.pop(k, None) for k in ('name', 'shine', 'appear', 'exit')]; n[0] += 1; q.update(uid='body-%d' % n[0], transform=dict(position=p, rotation=[0, yaw, 0], scale=[1, 1, 1]), **kw); S['added'].append(q)
    obj('Coin:invisible_coin', at(0, 3400, -2900), name='Foreign Body'); obj('Shine:shine', at(0, 30000, 10700), name='Body Shine', shine=0)
    R_ = lambda cx, cz, r, k, y: [(cx + r * math.sin(i * 2 * math.pi / k), cz + r * math.cos(i * 2 * math.pi / k), y) for i in range(k)]
    C = R_(0, 0, 560, 8, 500) + [data.ramp(.2 + i * .22, 960) for i in range(15)] + [(x, z, 4200) for x, z in ((0, 6700), (0, 7200), (-600, 7750), (-1200, 8300), (-1200, 9500), (0, 10700))] + R_(0, 13900, 1000, 10, 4300) + [(x, z, h + 300) for x, z, r, h in carve.LUNG if r < 300] + [(700 * math.sin(math.radians(q)), 28250 + 700 * math.cos(math.radians(q)), h + 150) for q, h in carve.ledges()[::2]] + R_(0, 24200, 1100, 10, 9000) + [(s * 900, 15400 + i * 640, 9700) for i in range(6) for s in (-1, 1)] + R_(0, 10700, 1500, 12, 9700)
    for x, z, y in C: q = data.snap(x, z, y, 60); obj('Coin:coin', at(q[0], q[1] + 60, q[2]))
    obj('Mushroom1upX:mushroom1upx', at(1350, 65, -1500))  # (an islet the tide takes)
    for x, z, y in ((0, 5400, 900), (-2650, 8850, 4200), (2150, 13900, 4900), (-1500, 16900, 9700), (1500, 17200, 9700)): q = data.snap(x, z, y, 60); obj('Mushroom1upX:mushroom1upx', at(q[0], q[1] + 20, q[2]))
    import walk; im = walk.shot(walk.batches(D), *walk.V['lung2'], (480, 270), 66, walk.BG, 16000); b = io.BytesIO(); im.save(b, 'PNG'); S['picture'] = 'data:image/png;base64,' + base64.b64encode(b.getvalue()).decode(); S['savedAt'] = '2026-12-31T23:59:00.000Z'
    json.dump(S, open(out, 'w'), ensure_ascii=False, separators=(',', ':')); print(len(S['added']), 'objects', round(len(open(out).read()) / 1e6, 1), 'MB')
    np.concatenate([np.concatenate([(P + OFF)[I].reshape(-1, 9) for M in ms for _, P, N, U, C, I in M.parts()]), np.concatenate([(P + OFF)[I].reshape(-1, 9) for P, I in SOLID])]).astype('<f4').tofile('/tmp/body/ground.bin')
main()
