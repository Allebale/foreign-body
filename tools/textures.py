# Every picture of the level, drawn here: tiling 256x256, shaded from a height map. python3 textures.py: a sheet of them
import numpy as np, functools
from PIL import Image
from scipy.ndimage import gaussian_filter, distance_transform_edt
N = 256; Y, X = np.mgrid[0:N, 0:N] / N
def fbm(seed, base=4, oct=5, p=.55):
    r = np.random.default_rng(seed); o = np.zeros((N, N)); a = 1
    for k in range(oct):
        n = base * 2 ** k
        if n > N: break
        g = r.random((n, n)); fx, fy = X * n, Y * n; i, j = fx.astype(int), fy.astype(int); u, v = fx - i, fy - j; u, v = u * u * (3 - 2 * u), v * v * (3 - 2 * v); G = lambda b, c: g[b % n, c % n]
        o += a * ((G(j, i) * (1 - u) + G(j, i + 1) * u) * (1 - v) + (G(j + 1, i) * (1 - u) + G(j + 1, i + 1) * u) * v); a *= p
    return (o - o.min()) / (o.max() - o.min())
def cells(seed, n):  # distances to the nearest and second points, tiling
    r = np.random.default_rng(seed); q = r.random((n, 2)); d = np.stack([np.hypot((X - a + .5) % 1 - .5, (Y - b + .5) % 1 - .5) for a, b in q]); s = np.sort(d, 0); return s[0], s[1], d.argmin(0)
def shade(h, k=6.):
    gx = np.roll(h, -1, 1) - np.roll(h, 1, 1); gy = np.roll(h, -1, 0) - np.roll(h, 1, 0); n = np.stack([-gx * k * 8, -gy * k * 8, np.ones_like(h)], -1); n /= np.linalg.norm(n, axis=-1, keepdims=True); l = np.array((-.45, -.6, .66)); return np.clip(n @ l, 0, 1) * .85 + .3
def mix(a, b, t): t = np.clip(t, 0, 1)[..., None]; return np.asarray(a, float) * (1 - t) + np.asarray(b, float) * t
def out(c, k=1.75): c = np.asarray(c) * k; c = c / np.maximum(c.max(-1, keepdims=True), 1); return Image.fromarray(np.uint8(np.clip(c, 0, 1) * 255))

def wet(c, h, k, gloss=.9): s = shade(h, k); return out(c * s[..., None] + np.clip(s - 1.0, 0, 1)[..., None] * gloss)
def veins(seed, n, w): return np.exp(-(np.abs(fbm(seed, n, 4) - .5) * w) ** 2)
@functools.lru_cache(None)
def mucosa():  # the stomach's lining: folds, pits, a yellow slick
    r = np.abs(np.sin((X * 4 + fbm(3, 3, 3) * 1.3) * 2 * np.pi * .5)) ** .5; a, b, _ = cells(4, 160); pit = np.clip(a * 26, 0, 1); h = r * .45 + pit * .16 + fbm(7, 8, 4) * .28; c = mix((.40, .10, .09), (.86, .44, .33), h); c = mix(c, (.80, .62, .22), np.clip(fbm(8, 3, 4) * 2.6 - 1.45, 0, 1) * .75); c = mix(c, (.42, .05, .12), veins(9, 4, 40) * .6); return wet(c, h, 5)
@functools.lru_cache(None)
def muscle():  # red fibres, white sinew between
    u = Y * 26 + fbm(11, 3, 4) * 3.4; f = np.abs(np.sin(u * np.pi)); g = np.abs(np.sin((X * 40 + fbm(12, 4, 2) * 2) * np.pi)); h = f ** .6 * .5 + g * .06 + fbm(13, 6, 4) * .25; c = mix((.42, .06, .06), (.78, .20, .17), h); s = np.clip(fbm(14, 3, 4) * 3.2 - 1.9, 0, 1) * (f < .45); c = mix(c, (.80, .62, .54), s * .7); c = mix(c, (.30, .05, .28), veins(15, 3, 34) * .7); return wet(c, h, .75)
@functools.lru_cache(None)
def sac():  # the lung's little sacs, a net of fine vessels on each
    a, b, _ = cells(21, 40); e = np.clip((b - a) * 11, 0, 1); h = np.sqrt(np.clip(1 - (a * 6.2) ** 2, 0, 1)) * .6 + fbm(22, 8, 4) * .12; c = mix((.52, .20, .25), (.95, .66, .64), h + e * .25); c = mix(c, (.72, .08, .10), veins(23, 9, 26) * .75); c = mix(c, (.25, .16, .52), veins(24, 6, 34) * .6); return wet(c * (.55 + .45 * e)[..., None], h, 4)
@functools.lru_cache(None)
def tissue():  # what he walks on: a pavement of cells, each with its nucleus
    a, b, i = cells(31, 46); e = gaussian_filter(np.clip((b - a) * 13, 0, 1), 1.2, mode='wrap'); k = np.random.default_rng(4).random(46)[i]; nu = np.clip(1 - np.abs(a * 34) ** 2, 0, 1); h = e ** .5 * .42 + nu * .16 + fbm(32, 8, 4) * .14; c = mix((.50, .18, .17), (.84, .50, .43), e * .75 + k * .25); c = mix(c, (.46, .14, .34), nu * .85); return wet(c, h, 2.2, .6)
@functools.lru_cache(None)
def lining():  # the windpipe's: pale, ringed, with a nap of fine hairs
    h = fbm(41, 5, 5) * .4 + np.abs(np.sin((X * 90 + fbm(42, 5, 3) * 8) * np.pi)) * .14 + .12 * np.sin(Y * 8 * np.pi); c = mix((.62, .32, .30), (.97, .80, .70), h + .25); c = mix(c, (.72, .14, .16), veins(43, 5, 30) * .6); c = mix(c, (.72, .78, .36), np.clip(fbm(44, 3, 4) * 3 - 1.9, 0, 1) * .6); return wet(c, h, 3.8)
@functools.lru_cache(None)
def sore():  # the throat's: raw, spotted white
    a, b, i = cells(51, 34); sp = np.clip(1 - (a / (.022 + .03 * np.random.default_rng(6).random(34)[i])) ** 2, 0, 1) * (np.random.default_rng(7).random(34)[i] > .5); h = fbm(52, 6, 5) * .5 + sp * .3; c = mix((.42, .02, .05), (.86, .24, .22), h); c = mix(c, (.95, .90, .66), np.clip(sp * 1.8, 0, 1)); c = mix(c, (.36, .0, .10), veins(53, 4, 30) * .7); return wet(c, h, 4.6)
@functools.lru_cache(None)
def nasal():  # the nose's: pink going to skin, pores, a green slick
    a, b, _ = cells(61, 90); po = np.clip(a * 30, .25, 1); h = fbm(62, 6, 5) * .4 + po * .2; c = mix((.56, .25, .22), (.95, .66, .52), h + .15); s = np.clip(fbm(63, 3, 4) * 3.2 - 1.75, 0, 1); c = mix(c * po[..., None] ** .5, (.62, .74, .22), s * .75); c = mix(c, (.66, .16, .18), veins(64, 5, 34) * .5); return wet(c, h, 4)
@functools.lru_cache(None)
def light():  # the day outside
    c = mix((.45, .75, 1.0), (1, 1, 1), np.clip(fbm(71, 3, 4) * 2.4 - .7, 0, 1)); return Image.fromarray(np.uint8(np.clip(c, 0, 1) * 255))
@functools.lru_cache(None)
def grain():
    h = fbm(81, 8, 5) * .6 + fbm(82, 32, 3) * .2; s = shade(h, 1.1); return out(np.repeat((.72 + .3 * h)[..., None], 3, -1) * s[..., None] + np.clip(s - 1, 0, 1)[..., None] * .5, 1.0)
ALL = dict(mucosa=mucosa, muscle=muscle, sac=sac, tissue=tissue, lining=lining, sore=sore, nasal=nasal, light=light, grain=grain)
if __name__ == '__main__':
    W = Image.new('RGB', (1280, 512))
    for i, f in enumerate(ALL.values()): W.paste(f(), (i % 5 * 256, i // 5 * 256))
    W.save('/tmp/body/tex.png')
