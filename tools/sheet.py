# The creatures standing, as src/body.cpp joins them: python3 sheet.py out.png
import sys, pickle, math
from view import *
from creatures import mirror
M = pickle.load(open('/tmp/body/creatures.pkl', 'rb'))
for k in list(M): M['~' + k] = mirror(M[k])
def pose(L_):
    P, C, fr = [], [], []
    for part, par, at, pi, ya, ro, s in L_: F = frame(at, ya, pi, ro, s); F = fr[par] @ F if par is not None else F; fr.append(F); p, c = put(M[part], F); P.append(p); C.append(c)
    return Batch(np.concatenate(P), np.concatenate(C), None, None, True)
Y = [('yTrunk', None, (0, 0, 0), .1, 0, 0, 1)] + [q for s, m in ((1, ''), (-1, '~')) for q in ((m + 'yArm', 0, (s * 29, 170, 0), -.9, 0, s * 2.2, 1.1), (m + 'yClaw', None, (0, 0, 0), 0, 0, 0, .01), (m + 'yThigh', 0, (s * 9, 80, 0), .2 * s, 0, 0, 1), (m + 'yShin', None, (0, 0, 0), 0, 0, 0, .01))]
Y[2] = ('yClaw', 1, (0, -36, 0), -.9, 0, -.2, 1); Y[4] = ('yShin', 3, (0, -42, 0), .2, 0, 0, 1); Y[6] = ('~yClaw', 5, (0, -36, 0), -.9, 0, .2, 1); Y[8] = ('~yShin', 7, (0, -42, 0), .3, 0, 0, 1)
K = [('kBody', None, (0, 0, 0), 0, 0, 0, 1)] + [('kTent', 0, (28 * math.sin(a), 118, 28 * math.cos(a)), -.25, a, 0, 1) for a in [i * math.pi / 3 + .5 for i in range(6)]]
N = [('nBody', None, (0, 0, 0), 0, 0, 0, 1), ('nHead', 0, (0, 108, 76), .1, 0, 0, 1)] + [('nLeg', 0, (s * 17, 84, z), .25 * s * (1 if z > 0 else -1), 0, 0, 1) for s in (-1, 1) for z in (38, -36)]
P_ = [('pDisc', None, (0, 130, 0), .3, 0, .2, 1.2), ('pEye', None, (0, 130, 0), 0, 0, 0, 1.2)]
S = [('sCore', None, (0, 170, 0), 0, 0, 0, 1)] + [('sRay', 0, (0, 0, 0), 0, 0, i * 2 * math.pi / 5, 1) for i in range(5)]
G = [('mBody', None, (0, 0, 0), 0, 0, 0, 1)] + [(m, 0, (s * 92, 206, 0), -.5, 0, s * .4, 1) for s, m in ((1, 'mArm'), (-1, '~mArm'))] + [(m, None, (s * 50, 88, 0), 0, 0, 0, 1) for s, m in ((1, 'mLeg'), (-1, '~mLeg'))]
B = [('bBody', None, (0, 110, 0), 0, 0, 0, 1), ('bEye', 0, (12, 84, 34), 0, 0, 0, 1)] + [(m, 0, (s * 46, 74, 4), -.6, 0, s * 1.0, 1.2) for s, m in ((1, 'bArm'), (-1, '~bArm'))]
B += [(m, 2 + i, (0, -34, 0), -.8, 0, 0, 1) for i, m in enumerate(('bHand', '~bHand'))]
if __name__ == '__main__':
    W = Image.new('RGB', (2000, 1500)); z = lambda k: [(k, None, (0, 0, 0), 0, .4, 0, 1)]
    fold = [('tFold', None, (0, 450, 0), 0, 0, i * math.pi / 5, 1) for i in range(10)]
    for i, (l, h, d) in enumerate(((Y, 110, 330), (K, 150, 470), (N, 80, 330), (P_, 130, 280), (S, 170, 460), (G, 160, 640), (B, 120, 480), (z('tNerve'), 0, 260), (z('tRed'), 0, 100), (z('tDrop'), 5, 100), (fold, 450, 1700), (z('vTip'), -30, 130))): W.paste(shot([pose(l)], (d * .42, h + d * .12, d * .9), (0, h, 0), (500, 500), 45, (.25, .2, .25)), (i % 4 * 500, i // 4 * 500))
    W.save(sys.argv[1])
