# Pictures from inside the built level, as Mario's eyes see it: python3 walk.py out.png [name ...]
import pickle, sys, numpy as np
from view import *
import textures as TX
import level; from level import Model
BG = (.10, .03, .035)
def batches(D):
    o = []
    for M in D['ms'] + D['deco']:
        for t, P, N, U, C, I in M.parts(): i = I.ravel(); o.append(Batch(P[i], np.clip(C[i], 0, 1), U[i], tex(t, TX.ALL[t]())))
    return o
V = dict(start=((0, 480, -3150), (0, 200, 0)), stomach=((900, 420, -700), (-900, 300, 2600)), stomach2=((-2100, 260, 200), (1500, 500, 900)), gullet=((0, 740, 4350), (300, 1500, 6500)), gullet2=((-900, 2650, 5400), (700, 1700, 5900)), artery=((0, 3900, 6700), (-1200, 4000, 8800)), artery2=((-1200, 3980, 9200), (0, 4050, 11000)), heart=((0, 4030, 11900), (0, 4700, 14900)), heart2=((1700, 4500, 12900), (-900, 4300, 14600)), lung=((1100, 4240, 19600), (-500, 4900, 23500)), lung2=((0, 4650, 23000), (-2000, 5100, 25200)), lung3=((2500, 4980, 24100), (-1500, 4600, 21700)),
    windpipe=((0, 5180, 27500), (0, 6500, 28900)), windpipe2=((0, 8800, 27700), (0, 6800, 28900)), throat=((0, 8800, 26000), (0, 9400, 22500)), throat2=((-1500, 9000, 22600), (900, 9200, 25300)), nose=((300, 9480, 19100), (900, 9900, 16000)), nose2=((-900, 9480, 18000), (-900, 9700, 15000)), nostril=((0, 9480, 13300), (0, 10300, 8000)), nostril2=((-1700, 9500, 9500), (900, 9700, 12200)))
if __name__ == '__main__':
    b = batches(pickle.load(open('/tmp/body/built.pkl', 'rb'))); names = sys.argv[2:] or list(V); w = 4 if len(names) > 6 else 2; k = 1 if w == 4 else 2; W = Image.new('RGB', (w * 480 * k, -(-len(names) // w) * 300 * k)); s = (480 * k, 300 * k)
    for i, n in enumerate(names): e, a = V[n]; W.paste(shot(b, e, a, s, 72, BG, 16000), (i % w * s[0], i // w * s[1]))
    W.save(sys.argv[1])
