# The styles' wallpapers, drawn from nothing: wallpapers.py OUT [WIDTH HEIGHT [NAME...]]. Three pictures for each style, each for light and dark: ridges in the
# mist, a lake and a forest (linux), dunes at dusk, table mountains and the sea (mac), ribbons of silk, threads and discs of glass (windows). No photographs, and nothing copied. Same licence as the rest (GPL-2.0-or-later).
import sys
import numpy as np
from PIL import Image, ImageDraw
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

def stars(a, seed, n, to):
    r = np.random.default_rng(seed)
    for x, y, b in zip(r.uniform(0, w - S, n), r.beta(1, 1.6, n) * h * to, r.uniform(35, 170, n)): x, y = int(x), int(y); a[y:y + S, x:x + S] += b

def lake(name, sky, far, near, sun, glow, night):	# mountains, and the same upside down in still water
    a = ramp(Y / .6, *sky); shore = .60; sx, sy = W / H * .30, .30; d = np.hypot(X - sx, Y - sy); a += np.exp(-(d / .30) ** 2)[..., None] * (rgb(glow) - a) * .55
    if night: stars(a, 9, 380, .5)
    a += smooth(.0475, .0455, d)[..., None] * (rgb(sun) - a); N = 4
    for i in range(N):
        t = i / (N - 1); u = X[0] * (1.15 + .5 * t) + 3.1 * i; peak = np.abs(((u * .8) % 1) * 2 - 1) * .6 + np.abs(((u * 1.7 + .37) % 1) * 2 - 1) * .27 + np.abs(((u * 4.3 + .11) % 1) * 2 - 1) * .08
        y = shore - (.33 - .245 * t) * (.25 + .85 * peak) - .010 * line(X[0], 90 + i, .72, 9); m = smooth(-.0008, .0008, Y - y[None]); c = rgb(far) + (rgb(near) - rgb(far)) * t
        low = np.clip((Y - y[None]) / np.maximum(shore - y[None], .01), 0, 1)[..., None]; side = smooth(-.4, .4, np.gradient(np.convolve(np.pad(y, 40, "edge"), np.ones(81) / 81, "valid"), X[0]) * 1.2)[None, :, None]
        a += m[..., None] * ((c + (rgb(glow) - c) * (.30 * (1 - t) * low + .13 * side * (1 - low))) - a)
    k = int(shore * h); rows = np.arange(h - k); deep = rows / (h - k); src = np.clip(k - 1 - (rows * .93).astype(int), 0, h - 1); mirror = a[src].copy()
    for j in range(0, h - k):	# each line of the water is shifted a little, more towards the front
        q = deep[j]; mirror[j] = np.roll(mirror[j], int(round((np.sin(j * .055 / (.25 + q)) * 5 + np.sin(j * .021 / (.2 + q) + 1) * 4) * S * (.15 + q))), axis=0)
    water = ramp(deep, (0, "%02x%02x%02x" % tuple(int(v) for v in rgb(far) * .5 + rgb(near) * .5)), (1, "%02x%02x%02x" % tuple(int(v) for v in rgb(near) * .75)))[:, None]; a[k:] = mirror * (.84 - .42 * deep)[:, None, None] + water * (.16 + .42 * deep)[:, None, None]
    a += np.exp(-np.abs(Y - shore) / .0045)[..., None] * (rgb(glow) - a) * (.22 if night else .40); save(a, name)

def forest(name, sky, far, near, glow, night):	# firs, row behind row, with mist between them
    a = ramp(Y, *sky); a += np.exp(-((X - W / H * .55) ** 2 / .5 + (Y - .34) ** 2 / .06))[..., None] * (rgb(glow) - a) * .55; N = 6
    if night: stars(a, 21, 420, .55)
    for i in range(N):
        t = i / (N - 1); r = np.random.default_rng(300 + i); ground = .50 + .46 * t ** 1.1 + line(X[0], 60 + i, .5, 5) * (.05 + .015 * t); tall = .055 + .27 * t ** 1.35; im = Image.new("L", (w, h)); g = ImageDraw.Draw(im); x = -.05
        while x < W / H + .05:
            z = tall * r.uniform(.55, 1.12); foot = ground[int(np.clip(x * h, 0, w - 1))] + .012; tiers = int(8 + 7 * t); left, right = [], []
            for k in range(tiers): q = (k + 1) / tiers; wide = z * .20 * q ** .86; yy = foot - z * (1 - q * .93); left += [(x - wide * r.uniform(.82, 1.1), yy + z * .016), (x - wide * .50, yy - z * .012)]; right += [(x + wide * r.uniform(.82, 1.1), yy + z * .016), (x + wide * .50, yy - z * .012)]
            g.polygon([(px * h, py * h) for px, py in [(x, foot - z)] + left + [(x - z * .012, foot), (x + z * .012, foot)] + right[::-1]], fill=255); x += tall * r.uniform(.13, .42)
        g.polygon([(0, h)] + [(j, ground[j] * h) for j in range(0, w, 4)] + [(w, ground[-1] * h), (w, h)], fill=255); m = np.asarray(im, np.float32) / 255
        c = rgb(far) + (rgb(near) - rgb(far)) * t ** .8; mist = smooth(-tall * .75, .10, Y - ground[None])[..., None] * (.62 * (1 - t) + .05); a += m[..., None] * (c + (rgb(glow) - c) * mist - a)
    save(a, name)

def mesas(name, sky, far, near, sun, glow, sand, night):	# table mountains of layered rock in the last light
    a = ramp(Y / .72, *sky); sx, sy = W / H * .74, .47; d = np.hypot(X - sx, Y - sy)
    if night: stars(a, 77, 460, .6)
    a += np.exp(-((X - sx) ** 2 / .30 + (Y - sy) ** 2 / .055))[..., None] * (rgb(glow) - a) * .62; a += smooth(.0555, .0535, d)[..., None] * (rgb(sun) - a); x = X[0]; N = 4
    for i in range(N):
        t = i / (N - 1); r = np.random.default_rng((812, 830, 845, 871)[i]); foot = .60 + .15 * t; y = foot + .012 * line(x, 700 + i, .5, 5); at = -.15 + .2 * r.uniform()
        while at < W / H + .1:	# each: a flat top, a steep wall, and a slope of rubble below it
            wide = r.uniform(.05, .17) * (.8 + .5 * t); tall = r.uniform(.10, .21) * (.62 + .75 * t); c = at + wide; rough = .006 * line(x * 3, int(r.integers(9999)), .72, 7); e = np.abs(x - c) + rough * 1.2
            top = foot - tall + rough * .5; wall = smooth(wide * .80, wide * .80 + .016, e) * .46; rubble = np.clip((e - wide * .80 - .012) / (wide * .85), 0, 1) ** .72 * .54; y = np.minimum(y, top + tall * np.clip(wall + rubble, 0, 1.02)); at = c + wide * r.uniform(1.0, 1.5) + r.uniform(.05, .32) * (1.1 - .4 * t)
        m = smooth(-.0008, .0008, Y - y[None]); c = rgb(far) + (rgb(near) - rgb(far)) * t ** .9; layer = Y + .0035 * np.sin(X * 9 + i) + .002 * np.sin(X * 31); rock = np.sin(layer * 150) * .5 + np.sin(layer * 331 + 1) * .35 + np.sin(layer * 67 + 2) * .5
        sl = np.gradient(np.convolve(np.pad(y, 12, "edge"), np.ones(25) / 25, "valid"), x); lit = smooth(-.3, 1.6, sl * np.sign(sx - x + 1e-6) * -1)[None]; low = smooth(.0, .20, Y - y[None]); k = c + rock[..., None] * (5.2 if not night else 3.0) * (1 - low * .8)[..., None]
        k += (rgb(glow) - k) * (.30 * (1 - t) * low + .16 * (1 - lit) * (1 - low) * (1 - .4 * t))[..., None]; a += m[..., None] * (k - a)
    y = .80 + .030 * np.sin(x * 1.9 + .6) + .010 * line(x, 5, .55, 6); u = Y - y[None]; g = ramp(np.clip(u / .2, 0, 1), *sand); g += (np.sin(u * (300 - 520 * np.clip(u, 0, .2)) + 5 * line(x, 6, .5)[None]) * smooth(0, .05, u) * 2.0)[..., None]; a += smooth(-.0008, .0008, u)[..., None] * (g - a); save(a, name)

def sea(name, sky, water, sun, glow, foam, night):	# the sun on the horizon, and long waves towards the shore
    hz = .46; a = ramp(Y / hz, *sky); sx = W / H * .36; d = np.hypot(X - sx, Y - (.30 if night else .385))
    if night: stars(a, 33, 420, .42)
    for i in range(9): r = np.random.default_rng(500 + i); cy = .10 + .034 * i; k = np.exp(-((Y - cy - .010 * np.sin(X * r.uniform(1, 3) + i)) / (.005 + .003 * r.uniform())) ** 2) * smooth(.1, .9, .5 + .5 * np.sin(X * r.uniform(1.6, 3.4) + r.uniform(0, 6))); a += k[..., None] * (rgb(glow) - a) * (.16 if night else .42)
    a += np.exp(-(d / .27) ** 2)[..., None] * (rgb(glow) - a) * .6; a += smooth(.0515, .0495, d)[..., None] * (rgb(sun) - a); z = np.clip((Y - hz) / (1 - hz), 0, 1); b = ramp(z, *water); far = 1 / (z + .045)
    sw = np.sin(far * 7.5 + 1.1 * np.sin(X * 1.4 + far * .22)) * .5 + np.sin(far * 17 + 1.6 * np.sin(X * 2.3 + 1 + far * .3)) * .3 + np.sin(far * 31 + X * 5 * (1 + z)) * .2; b += (sw * 11 * (.35 + z))[..., None]
    path = np.exp(-((X - sx) / (.045 + .23 * z)) ** 2) * smooth(-.15, .75, sw + .35 * np.sin(X * 60 / (.4 + z) + far * 9)) * (1 - z) ** 1.3; b += path[..., None] * (rgb(sun) - b) * .75
    for i, y0 in enumerate((.70, .80, .915)): y = y0 + .016 * np.sin(X * (1.7 + .3 * i) + i * 2) + .006 * np.sin(X * 6.3 + i); u = Y - y; k = np.exp(-(u / (.0022 + .0016 * i)) ** 2) * (.5 + .4 * np.sin(X * 4.1 + i * 2.2) ** 2) + .22 * np.exp(-np.clip(u, 0, 9) / .022) * (u > 0) * (.6 + .4 * np.sin(X * 23 + 5 * np.sin(Y * 90))); b *= (1 - .20 * np.exp(-np.clip(-u, 0, 9) / .02) * (u < 0))[..., None]; b += np.clip(k, 0, 1)[..., None] * (rgb(foam) - b) * .75
    a += smooth(-.0007, .0007, Y - hz)[..., None] * (b - a); a += np.exp(-np.abs(Y - hz) / .010)[..., None] * (rgb(glow) - a) * .30; save(a, name)

def threads(name, back, one, two, dark):	# a hundred fine threads that swing together
    a = ramp(np.clip(.15 + .62 * Y + .20 * (X - .8), 0, 1), *back); N = 96; q = np.arange(w); g = np.zeros((h, w), np.float32); col = np.zeros((h, w, 3), np.float32); x = X[0]; rows = np.arange(h, dtype=np.float32)
    for i in range(N):
        t = i / (N - 1); y = .56 + (t - .5) * (.10 + .50 * (.5 + .5 * np.sin(x * 1.7 + .6)) ** 1.4) + .165 * np.sin(x * 2.05 + 1.5 * t + .3) + .05 * np.sin(x * 4.2 - 2.2 * t); c = rgb(one) + (rgb(two) - rgb(one)) * t; s = (.40 + .6 * np.sin(np.pi * t) ** .6) * (.55 + .45 * np.sin(x * 1.3 + 3 * t)); yy = y * h; lo = np.floor(yy).astype(int)
        for o in range(-5, 7): j = np.clip(lo + o, 0, h - 1); v = np.exp(-((j - yy) / (1.15 * S)) ** 2) * s; g[j, q] += v; col[j, q] += v[:, None] * c
    body = np.zeros((h, w), np.float32); env = .10 + .50 * (.5 + .5 * np.sin(x * 1.7 + .6)) ** 1.4; mid = .56 + .165 * np.sin(x * 2.05 + 1.05) + .05 * np.sin(x * 4.2 - 1.1); body = np.exp(-((Y - mid[None]) / (.35 * env[None] + .06)) ** 2)
    a += body[..., None] * ((rgb(one) + rgb(two)) / 2 - a) * (.24 if dark else .20); k = np.clip(g, 0, 1)[..., None]; a += k * (col / np.maximum(g, 1e-4)[..., None] - a) * (.78 if dark else .70); save(a, name)

def discs(name, back, cols, rim, dark):	# large discs of coloured glass, one before the other
    a = ramp(np.clip(.5 + .62 * (Y - .5) + .24 * (X - .8), 0, 1), *back)
    for i, (cx, cy, r) in enumerate(((1.28, .30, .40), (.40, .86, .36), (.93, .62, .33), (1.36, .83, .20), (.60, .36, .17), (1.03, .22, .085), (.20, .44, .06))):
        d = np.hypot(X - cx, Y - cy); s = np.hypot(X - cx + .02, Y - cy - .045); a *= (1 - (.42 if dark else .20) * smooth(r * 1.28, r * .78, s) * smooth(r - .001, r + .001, d))[..., None]; m = smooth(r + .0007, r - .0007, d); t = np.clip(.5 + ((X - cx) * .45 + (Y - cy) * .85) / (2 * r), 0, 1)
        c = ramp(np.clip(t * .8 + .07 * i % .3, 0, 1), *cols); glass = .80 - .05 * i; shine = np.exp(-(((X - cx) + r * .33) ** 2 + ((Y - cy) + r * .45) ** 2) / (r * .52) ** 2) * (.22 if dark else .34); c += (rgb(rim) - c) * shine[..., None]
        a += m[..., None] * (c - a) * glass; e = np.exp(-((d - r + .0022) / .0017) ** 2) * (.25 + .75 * smooth(.75, .05, t)); a += e[..., None] * (rgb(rim) - a) * .75
    save(a, name)

which = sys.argv[4:]
def on(n): return not which or n in which
if on("linux"):
    ridges("linux-light", ((0, "8fc7e0"), (.32, "cfe6ea"), (.55, "f8ead2")), "a9c9d4", "1f5560", "fffaf0", "fff0d6")
    ridges("linux-dark", ((0, "0b1a2b"), (.35, "15304a"), (.6, "2a4c62")), "2b5068", "061019", "e6eef5", "4d7b90")
if on("mac"):
    dunes("mac-light", ((0, "5f8fd0"), (.3, "a9c4e6"), (.52, "f6d9c4"), (.6, "f7e2cf")), ((0, "e9bfa6"), (.5, "e8a878"), (1, "d98a54")), ((0, "b58da2"), (.5, "a05f6a"), (1, "6b3a4e")), False)
    dunes("mac-dark", ((0, "070b1f"), (.3, "141c44"), (.52, "3a2f63"), (.6, "54406f")), ((0, "57487f"), (.5, "5b4a86"), (1, "4a3f78")), ((0, "2c2a55"), (.5, "1d1d42"), (1, "0c0e26")), True)
if on("windows"):
    ribbons("windows-light", ((0, "d9ecfb"), (.55, "bcd9f1"), (1, "9cc3e6")), ((0, "0a4fc4"), (.35, "1f7bea"), (.7, "57aef6"), (1, "a9dcff")), "e9f7ff", False)
    ribbons("windows-dark", ((0, "10213f"), (.55, "0a1428"), (1, "050a16")), ((0, "05286e"), (.35, "0d4bb5"), (.7, "2b7fe0"), (1, "6cc0f5")), "a8dcff", True)
if on("lake"):
    lake("linux-light-2", ((0, "7fb4d9"), (.5, "c4dfe9"), (1, "fbe9d2")), "9cb9cb", "24505c", "fffdf6", "ffedd2", False)
    lake("linux-dark-2", ((0, "060e1c"), (.55, "13304a"), (1, "35607a")), "2c4d66", "07121b", "eef3f7", "6f9fb4", True)
if on("forest"):
    forest("linux-light-3", ((0, "a9cfd0"), (.4, "e3ecdd"), (.7, "f6eed8")), "a5c2b4", "173a30", "fdf6e2", False)
    forest("linux-dark-3", ((0, "071019"), (.4, "11303a"), (.75, "2a5a58")), "2f5a58", "040b0c", "5f9a8d", True)
if on("mesas"):
    mesas("mac-light-2", ((0, "5b9bd8"), (.45, "a9cdea"), (.75, "fbdcb8"), (1, "ffd09a")), "d59a86", "8f3d2c", "fffaf0", "ffe0b0", ((0, "d98a55"), (1, "a9552f")), False)
    mesas("mac-dark-2", ((0, "060a20"), (.45, "1c2456"), (.75, "5b3f78"), (1, "8a5580")), "4b3a6c", "150d26", "fbeef0", "b0749a", ((0, "2a1a3c"), (1, "0d0818")), True)
if on("sea"):
    sea("mac-light-3", ((0, "6fa3da"), (.55, "f3c9b4"), (1, "ffdf9f")), ((0, "e9b48f"), (.3, "7f9fb8"), (1, "2f6f8f")), "fff8e2", "ffd9a0", "fdf6ee", False)
    sea("mac-dark-3", ((0, "050818"), (.6, "1a2152"), (1, "4a3f78")), ((0, "3a3a6c"), (.35, "1a2350"), (1, "080c22")), "f1edff", "8f86c4", "8f98cf", True)
if on("threads"):
    threads("windows-light-2", ((0, "f4faff"), (.55, "d6e9fa"), (1, "b3d3f0")), "0f62d6", "23b0c9", False)
    threads("windows-dark-2", ((0, "0c1a36"), (.55, "081225"), (1, "040812")), "3d8bff", "3fe0d6", True)
if on("discs"):
    discs("windows-light-3", ((0, "e6f2fc"), (.55, "c7def3"), (1, "a5c8ea")), ((0, "8fd0ff"), (.45, "3f92ee"), (1, "1552bd")), "ffffff", False)
    discs("windows-dark-3", ((0, "101f3d"), (.55, "0a1326"), (1, "050912")), ((0, "4aa6f2"), (.45, "1a56b8"), (1, "0a2560")), "bfe4ff", True)
