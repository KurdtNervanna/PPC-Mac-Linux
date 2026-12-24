# The styles' wallpapers, drawn from nothing: wallpapers.py OUT [WIDTH HEIGHT]. Three pictures, each for light and dark: ridges in the mist
# (linux), dunes at dusk (mac), ribbons of silk (windows). No photographs, and nothing copied. Same licence as the rest (GPL-2.0-or-later).
import sys
import numpy as np
from PIL import Image
out = sys.argv[1]; W, H = (int(sys.argv[2]), int(sys.argv[3])) if len(sys.argv) > 3 else (1920, 1200); S = 2
w, h = W * S, H * S; X, Y = np.meshgrid(np.linspace(0, W / H, w, dtype=np.float32), np.linspace(0, 1, h, dtype=np.float32))
def rgb(x): return np.array([int(x[i:i + 2], 16) for i in (0, 2, 4)], np.float32)
def ramp(t, *stops):	# colours along t: (place, colour)...
    p = [s[0] for s in stops]; c = np.array([rgb(s[1]) for s in stops]); return np.stack([np.interp(t, p, c[:, k]) for k in range(3)], -1).astype(np.float32)
def smooth(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def line(x, seed, rough, n=7):	# a ridge: sines whose heights fall as they get finer
    r = np.random.default_rng(seed); y = np.zeros_like(x)
    for i in range(n): f = 1.1 * 1.9 ** i; y += rough ** i * np.sin(x * f * 2.1 + r.uniform(0, 6.28)) * r.uniform(.6, 1)
    return y / sum(rough ** i for i in range(n))
def save(a, name):
    a = a.reshape(H, S, W, S, 3).mean((1, 3)); a += (np.random.default_rng(1).random((H, W, 1), np.float32) - .5) * 1.6	# (a little noise against bands)
    Image.fromarray(np.clip(a + .5, 0, 255).astype(np.uint8)).save("%s/%s.jpg" % (out, name), quality=92, subsampling=0); print(name)

def ridges(name, sky, far, near, sun, glow):
    a = ramp(Y, *sky); sx, sy = W / H * .68, .33; d = np.hypot(X - sx, Y - sy); a += np.exp(-(d / .34) ** 2)[..., None] * (rgb(glow) - a) * .6; a += smooth(.0655, .0635, d)[..., None] * (rgb(sun) - a)
    N = 7
    for i in range(N):
        t = i / (N - 1); y = .47 + .47 * t ** 1.15 + line(X[0], 11 + i, .56) * (.085 + .03 * t); m = smooth(-.0008, .0008, Y - y[None]); c = rgb(far) + (rgb(near) - rgb(far)) * t ** .85
        mist = np.exp(-np.clip(Y - y[None], 0, 1) / (.16 - .05 * t))[..., None]; low = c + (rgb(glow) - c) * (.34 * (1 - t) ** 1.2); a += m[..., None] * (c * mist + low * (1 - mist) - a)
    save(a, name)

def dunes(name, sky, lit, shade, star):
    a = ramp(Y, *sky)
    if star:
        r = np.random.default_rng(5)
        for x, y, b in zip(r.uniform(0, w, 420), r.beta(1, 1.7, 420) * h * .6, r.uniform(40, 170, 420)): x, y = int(x), int(y); a[y:y + S, x:x + S] += b
    base = X[0]
    for i in range(6):
        t = i / 5; r = np.random.default_rng(40 + i); y0 = .5 + .42 * t; amp = .05 + .10 * t; ph = r.uniform(0, 6.28); f = 1.9 - .8 * t
        u = base * f * 2 + ph; crest = y0 + amp * (np.sin(u) * .7 + .3 * np.sin(u * .53 + 1.3)); slope = np.cos(u + .45); depth = Y - crest[None]; m = smooth(-.0006, .0006, depth)
        side = smooth(-.55, .75, slope[None] - depth * (2.4 - t) * 1.5 + .35 * np.sin(base[None] * 2.2 + depth * 9 + ph)); c = ramp(np.full(1, t), *shade)[0] * (1 - side[..., None]) + ramp(np.full(1, t), *lit)[0] * side[..., None]
        rip = np.sin((depth * (150 - 60 * t) + line(base, 70 + i, .5)[None] * 5) * (1 + .15 * t)) * smooth(0, .12, depth) * smooth(.5, .1, depth) * 2.2 * (t > .35); a += m[..., None] * (c + rip[..., None] * t - a)
    save(a, name)

def ribbons(name, back, cols, edge, dark):	# wide bands of silk, one over the other, sweeping down to the right
    an = -.42; x = X * np.cos(an) - (Y - .5) * np.sin(an); y = X * np.sin(an) + (Y - .5) * np.cos(an) + .33; a = ramp(np.clip(.5 + .75 * (Y - .5) + .28 * (X - .8), 0, 1), *back); N = 7
    for i in range(N):
        t = i / (N - 1); mid = -.30 + .098 * i + .115 * np.sin(x * (1.55 + .10 * i) + .62 * i) + .03 * np.sin(x * 3.6 + 1.7 * i); wd = .125 + .055 * np.sin(x * 1.25 + 1.15 * i + .6)
        u = (y - mid) / wd; m = smooth(1.0, 1.0 - .0022 / .12, np.abs(u)); turn = np.sin(x * 2.1 + 1.4 * i); fold = .5 + .5 * np.sin(u * (1.35 + .35 * turn) + 1.1 * turn + .5)
        c = ramp(np.clip(.12 + .62 * fold + .24 * np.sin(x * 1.1 + i) * (1 - t) + .10 * t, 0, 1), *cols); c *= (1 - (.42 if dark else .30) * smooth(.15, 1.05, u) ** 2)[..., None]
        rim = np.exp(-((u + .982) / .016) ** 2) * m; c += (rgb(edge) - c) * (rim * .6)[..., None]
        sh = smooth(-1.9, -1.0, u) * smooth(2.0, .8, u) * (1 - m); a *= (1 - (.40 if dark else .20) * sh)[..., None]; a += m[..., None] * (c - a)
    save(a, name)

which = sys.argv[4:] or ["linux", "mac", "windows"]
if "linux" in which:
    ridges("linux-light", ((0, "8fc7e0"), (.32, "cfe6ea"), (.55, "f8ead2")), "a9c9d4", "1f5560", "fffaf0", "fff0d6")
    ridges("linux-dark", ((0, "0b1a2b"), (.35, "15304a"), (.6, "2a4c62")), "2b5068", "061019", "e6eef5", "4d7b90")
if "mac" in which:
    dunes("mac-light", ((0, "5f8fd0"), (.3, "a9c4e6"), (.52, "f6d9c4"), (.6, "f7e2cf")), ((0, "e9bfa6"), (.5, "e8a878"), (1, "d98a54")), ((0, "b58da2"), (.5, "a05f6a"), (1, "6b3a4e")), False)
    dunes("mac-dark", ((0, "070b1f"), (.3, "141c44"), (.52, "3a2f63"), (.6, "54406f")), ((0, "57487f"), (.5, "5b4a86"), (1, "4a3f78")), ((0, "2c2a55"), (.5, "1d1d42"), (1, "0c0e26")), True)
if "windows" in which:
    ribbons("windows-light", ((0, "d9ecfb"), (.55, "bcd9f1"), (1, "9cc3e6")), ((0, "0a4fc4"), (.35, "1f7bea"), (.7, "57aef6"), (1, "a9dcff")), "e9f7ff", False)
    ribbons("windows-dark", ((0, "10213f"), (.55, "0a1428"), (1, "050a16")), ((0, "05286e"), (.35, "0d4bb5"), (.7, "2b7fe0"), (1, "6cc0f5")), "a8dcff", True)
