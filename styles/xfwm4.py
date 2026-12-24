# Window frames for the window manager (xfwm4), drawn from nothing: xfwm4.py OUT (or: round DIR...). Makes OUT/PPC-Mac/xfwm4 and OUT/PPC-Mac-dark/xfwm4: a flat title bar with
# round corners and three round buttons at the left, in the colours of the Mac style's programs. Same licence as the rest (GPL-2.0-or-later).
import os, sys
import numpy as np
from PIL import Image
S = 8; H = 28; R = 10; BW = 20	# (drawn S times larger; title bar's height, corners, a button's width)
def rgb(h): return np.array([int(h[i:i + 2], 16) for i in (1, 3, 5)], np.float32)
LOOK = {"PPC-Mac": dict(bar="#e9e9eb", back="#f1f1f3", top="#f7f7f8", edge="#a3a3a9", edgeb="#bdbdc2", off="#d6d6d8", offr="#c4c4c7", text="#3a3a3d", textb="#a0a0a5"),
        "PPC-Mac-dark": dict(bar="#353538", back="#2d2e30", top="#515155", edge="#0e0e10", edgeb="#1c1c1e", off="#4e4e51", offr="#434346", text="#dcdcdf", textb="#7c7c80")}
LIGHT = {"close": ("#ff5f57", "#e14942", "#7d1712"), "hide": ("#febc2e", "#dfa023", "#8f5a08"), "maximize": ("#28c840", "#1fab33", "#0b5f18")}
def grid(w, h): return np.meshgrid((np.arange(w * S) + .5) / S, (np.arange(h * S) + .5) / S)
def put(path, a, w, h):	# (colours weighted by alpha while making it smaller)
    a = a.reshape(h, S, w, S, 4); al = a[..., 3:].mean((1, 3)); c = (a[..., :3] * a[..., 3:]).mean((1, 3)) / np.maximum(al, 1e-6)
    al = (al >= .5).astype(np.float32)	# (xfwm4 cuts windows out along whole pixels)
    Image.fromarray(np.clip(np.concatenate([c, al * 255], -1) + .5, 0, 255).astype(np.uint8), "RGBA").save(path)
def bar(w, look, back, left=False, right=False):	# a piece of the title bar, with a round corner at one side
    X, Y = grid(w, H); L = LOOK[look]; a = np.zeros(X.shape + (4,), np.float32); a[..., :3] = rgb(L["back" if back else "bar"]); a[..., 3] = 1
    d = Y.copy()	# how far inside the outline
    if left: d = np.minimum(d, X); k = (X < R) & (Y < R); d[k] = (R - np.hypot(X - R, Y - R))[k]
    if right: d = np.minimum(d, w - X); k = (X > w - R) & (Y < R); d[k] = (R - np.hypot(X - w + R, Y - R))[k]
    k = (d < 2) & (d >= 1) & (Y < R); a[k, :3] = rgb(L["back" if back else "top"]); a[d < 1, :3] = rgb(L["edgeb" if back else "edge"]); a[d < 0, 3] = 0; return a
def button(name, look, state):
    a = bar(BW, look, state == "inactive"); X, Y = grid(BW, H); x, y = X - BW / 2, Y - H / 2 - .5; d = np.hypot(x, y); L = LOOK[look]; fill, rim, ink = LIGHT[name.replace("-toggled", "")]
    if state == "inactive": fill, rim = L["off"], L["offr"]
    a[d < 6, :3] = rgb(rim); a[d < 5.4, :3] = rgb(fill) * (.82 if state == "pressed" else 1)
    if state in ("prelight", "pressed"):
        u, v = (x + y) / 2 ** .5, (x - y) / 2 ** .5; n = name.split("-")[0]
        m = ((np.abs(u) < .62) | (np.abs(v) < .62)) & (d < 3.5) if n == "close" else (np.abs(y) < .65) & (np.abs(x) < 3.2) if n == "hide" else (np.maximum(np.abs(x), np.abs(y)) < 2.5) & (np.abs(x + y) > 1.1)
        a[m, :3] = rgb(ink)
    return a
def corner(path, x0, right, r):	# takes the round corner out of a finished picture (a button lies on top of it); x0: its first column's distance from the window's edge
    a = np.array(Image.open(path).convert("RGBA")); h, w = a.shape[:2]; x = x0 + (np.arange(w)[::-1] if right else np.arange(w)) + .5; X, Y = np.meshgrid(x, np.arange(h) + .5)
    a[(X < r) & (Y < r) & (np.hypot(X - r, Y - r) > r - (0 if right else 2)), 3] = 0; Image.fromarray(a, "RGBA").save(path)
if len(sys.argv) > 2:	# xfwm4.py round DIR...: rounds the upper corners of Fluent's window frames, as Windows 11 has them
    for o in sys.argv[2:]:
        for st in ("active", "inactive", "prelight", "pressed"):
            corner("%s/close-%s.png" % (o, st), 1, True, 8)
            if "active" in st: corner("%s/top-right-%s.png" % (o, st), 0, True, 8); a = Image.open("%s/top-left-%s.png" % (o, st)).transpose(Image.FLIP_LEFT_RIGHT); f = "%s/top-left-%s.png" % (o, st); a.save(f); corner(f, 0, True, 8); Image.open(f).transpose(Image.FLIP_LEFT_RIGHT).save(f)
    sys.exit()
def side(w, h, colour, edge):	# a plain border
    a = np.ones((h * S, w * S, 4), np.float32); a[..., :3] = rgb(colour); return a
for look, L in LOOK.items():
    o = "%s/%s/xfwm4" % (sys.argv[1], look); os.makedirs(o, exist_ok=True)
    for st in ("active", "inactive"):
        b = st == "inactive"; e = L["edgeb" if b else "edge"]
        put("%s/top-left-%s.png" % (o, st), bar(R + 2, look, b, left=True), R + 2, H); put("%s/top-right-%s.png" % (o, st), bar(R + 2, look, b, right=True), R + 2, H)
        for i in range(1, 6): put("%s/title-%d-%s.png" % (o, i, st), bar(4, look, b), 4, H)
        for n in ("left", "right"): put("%s/%s-%s.png" % (o, n, st), side(1, 4, e, e), 1, 4)
        put("%s/bottom-%s.png" % (o, st), side(4, 1, e, e), 4, 1)
        for n in ("bottom-left", "bottom-right"): put("%s/%s-%s.png" % (o, n, st), side(1, 1, e, e), 1, 1)
    for n in ("close", "hide", "maximize", "maximize-toggled"):
        for st in ("active", "inactive", "prelight", "pressed"): put("%s/%s-%s.png" % (o, n, st), button(n, look, st), BW, H); n == "close" and corner("%s/%s-%s.png" % (o, n, st), 3, False, R)
    open(o + "/themerc", "w").write("button_offset=2\nbutton_spacing=0\nbutton_layout=CHM|\nfull_width_title=true\ntitle_alignment=center\ntitle_vertical_offset_active=0\ntitle_vertical_offset_inactive=0\ntitle_shadow_active=false\ntitle_shadow_inactive=false\nshow_app_icon=false\n"
        "active_text_color=%s\ninactive_text_color=%s\nshadow_delta_height=2\nshadow_delta_width=0\nshadow_delta_x=0\nshadow_delta_y=-6\nshadow_opacity=45\n" % (L["text"], L["textb"]))
    print(o)
