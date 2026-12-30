# G4 Linux's start-up and shut-down pictures (splash/), with the letters of the Mac that they run on: G3, G4 or G5. splash.py G4SRC OUT
# writes the changed sources to OUT. The letters are straight edges, made as G4 Linux makes its own (branding/art/make-mark.py), from its
# mark.svg and from splash/g3.svg and g5.svg here. Place, size, colours and timing are the same on every Mac. The name of G4 Linux's version, which it
# writes under the letters, is left out: words.h is empty (build/disc.sh), or has the Mac's own name (splash/names.h: ../system/disc.sh).
import importlib.util, os, re, sys
src, out = sys.argv[1:3]; here = os.path.dirname(os.path.abspath(__file__)); os.makedirs(out, exist_ok=True)
spec = importlib.util.spec_from_file_location("make_mark", src + "/branding/art/make-mark.py"); mm = importlib.util.module_from_spec(spec); spec.loader.exec_module(mm)
def paths(f): return re.findall(r' d="([^"]+)"', open(f, encoding="utf-8").read())
four = paths(src + "/branding/art/mark.svg"); g = four[0]; h = "/* SPDX-License-Identifier: GPL-2.0-or-later */\n/* Made by live/splash.py: each generation's letters, as G4 Linux's splash/mark.h has the G4's. */\n#define MARK_W 44.0\n#define MARK_H 24.0\n"
for n, p in ((3, paths(here + "/splash/g3.svg")), (4, four), (5, paths(here + "/splash/g5.svg"))):
    assert len(p) == 2 and p[0] == g, "the G is the same on every Mac"
    e = [ab for d in p for c in mm.contours(d) for ab in zip(c, c[1:] + c[:1])]
    x = [a[0] for a, b in e]; y = [a[1] for a, b in e]; assert min(x) == 0 and abs(max(x) - 44) < .01 and min(y) == 0 and max(y) == 24, (n, min(x), max(x), min(y), max(y))
    h += "static const float MARK_G%d[][4] = {\n%s};\n" % (n, "".join("\t{%.3ff, %.3ff, %.3ff, %.3ff},\n" % (*a, *b) for a, b in e))
h += """
/* Which Mac this is: the kernel tells every program the processor's family, "ppc750", "ppc7400", "ppc7450", "ppc970"... A name that isn't
 * known is a G4, whose picture this is. (G4LINUX_MARK=3, 4 or 5: for trying it out.) */
#include <sys/auxv.h>
static int mark_generation(const char *p)
{
	if (p && !strncmp(p, "ppc750", 6))
		return 3;
	return p && !strncmp(p, "ppc970", 6) ? 5 : 4;
}

static const float (*mark_edges(int *n))[4]
{
	const char *t = getenv("G4LINUX_MARK");
	int g = t && *t >= '3' && *t <= '5' ? *t - '0' : mark_generation((const char *)getauxval(AT_PLATFORM));
#define MARK_OF(m) (*n = sizeof m / sizeof m[0], m)
	return g == 3 ? MARK_OF(MARK_G3) : g == 5 ? MARK_OF(MARK_G5) : MARK_OF(MARK_G4);
}
"""
open(out + "/mark.h", "w").write(h)
s = open(src + "/splash/g4-splash.c", encoding="utf-8").read()
for a, b in (("	enum { SUB = 8, N = sizeof MARK_EDGES / sizeof MARK_EDGES[0], MAX = 16 };\n", "	enum { SUB = 8, MAX = 16 };\n	int N;\n	const float (*edges)[4] = mark_edges(&N);\n"),
             ("				const float *e = MARK_EDGES[i];\n", "				const float *e = edges[i];\n"),
             # a G5's firmware leaves the screen at 8 bits a pixel, and safe graphics can't change that: the same picture there (eight.h)
             ("/* Open the screen: NULL, or what's wrong with it. */\n", '#include "eight.h"\n\n/* Open the screen: NULL, or what\'s wrong with it. */\n'),
             ("	if ((bpp != 32 && bpp != 16) || fix.visual != FB_VISUAL_TRUECOLOR || W < 320 || H < 240) {\n",
              "	if (!(bpp == 8 ? eight_colours() : (bpp == 32 || bpp == 16) && fix.visual == FB_VISUAL_TRUECOLOR) || W < 320 || H < 240) {\n"),
             ("	uint32_t v = pack(r, g, b);\n	if (bpp == 32)\n", "	if (bpp == 8) {\n		*p = eight(x, y, r, g, b);\n		return;\n	}\n	uint32_t v = pack(r, g, b);\n	if (bpp == 32)\n")):
    assert s.count(a) == 1, a; s = s.replace(a, b)
assert "MARK_EDGES" not in s; open(out + "/g4-splash.c", "w", encoding="utf-8").write(s)
for f in (src + "/splash/g4-splash-down.c", src + "/splash/mkwords.c", here + "/splash/eight.h", here + "/splash/render.c", here + "/splash/names.h", here + "/splash/mkletters.c"):
    s = open(f, encoding="utf-8").read(); assert "MARK_EDGES" not in s; open(out + "/" + os.path.basename(f), "w", encoding="utf-8").write(s)
