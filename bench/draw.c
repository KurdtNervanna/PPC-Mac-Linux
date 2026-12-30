/* draw.c: what windows are made of, drawn by the X server and this Mac's screen driver: areas, moved areas, letters and see-through pictures.   GPL-2.0-or-later. */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/Xrender.h>
#include <cairo-xlib.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "run.h"
enum { W = 640, H = 480, P = 256 };
static Display *x; static Window win; static GC gc; static Visual *vis; static Pixmap page, glass; static Picture onto, over; static cairo_t *c; static cairo_surface_t *cs; static unsigned long red, blue, white, black; static int count;

static unsigned long shade(int r, int g, int b) { XColor k = { 0, r * 257, g * 257, b * 257, DoRed | DoGreen | DoBlue, 0 }; XAllocColor(x, DefaultColormap(x, DefaultScreen(x)), &k); return k.pixel; }
static int part(unsigned long pixel, unsigned long mask) { int s = 0; if (!mask) return 0; while (!(mask >> s & 1)) s++; return (int)((pixel & mask) >> s) * 255 / (int)(mask >> s); }
static int is(int px, int py, int r, int g, int b, int off)	/* has this place that colour, give or take OFF? (Asking for it also waits until everything is drawn) */
{
	XImage *i = XGetImage(x, page, px, py, 1, 1, AllPlanes, ZPixmap); unsigned long p; int ok; if (!i) return 0; p = XGetPixel(i, 0, 0); XDestroyImage(i);
	ok = abs(part(p, vis->red_mask) - r) <= off && abs(part(p, vis->green_mask) - g) <= off && abs(part(p, vis->blue_mask) - b) <= off; if (!ok) fprintf(stderr, "at %d,%d: %d %d %d, not %d %d %d\n", px, py, part(p, vis->red_mask), part(p, vis->green_mask), part(p, vis->blue_mask), r, g, b);
	return ok;
}
static void finish(void) { XImage *i = XGetImage(x, page, 0, 0, 1, 1, AllPlanes, ZPixmap); if (i) XDestroyImage(i); }
static void look(void) { XCopyArea(x, page, win, gc, 0, 0, W, H, 0, 0); }	/* (everything is drawn on a page that isn't on the screen, so nothing can lie over it, and then shown) */

static void areas(void *d, int n) { while (n--) { int i = count++; XSetForeground(x, gc, i & 1 ? red : blue); XFillRectangle(x, page, gc, i * 37 % 141, i * 23 % 81, 500, 400); if (i % 64 == 0) look(); } finish(); }
static void moved(void *d, int n) { while (n--) { XCopyArea(x, page, page, gc, 0, 8, W, H - 8, 0, 0); if (count++ % 64 == 0) look(); } finish(); }
static void letters(void *d, int n)
{
	static const char *const line = "The quick brown fox jumps over the lazy dog and packs my box with five dozen jugs 0123"; int k;
	while (n--) { int i = count++; k = i % 29; if (!k) { cairo_set_source_rgb(c, 1, 1, 1); cairo_paint(c); cairo_set_source_rgb(c, .1, .1, .3 + i / 29 % 5 * .1); } cairo_move_to(c, 6 + i % 3, 16 + k * 16); cairo_show_text(c, line); if (k == 28) { cairo_surface_flush(cs); look(); } }
	cairo_surface_flush(cs); finish();
}
static void layers(void *d, int n) { while (n--) { int i = count++; XRenderComposite(x, PictOpOver, over, None, onto, 0, 0, 0, 0, i * 53 % (W - P), i * 31 % (H - P), P, P); if (i % 64 == 0) look(); } finish(); }

void draw_tests(void)
{
	XSetWindowAttributes a; int s, sw, sh, ev, i, y, z; XRenderPictFormat *f; XImage *img; GC g; XRenderColor half = { 0x8000, 0x8000, 0x8000, 0x8000 }; static const char *const names[] = { "areas", "moved", "letters", "layers" };
	if (!(x = XOpenDisplay(NULL))) { for (i = 0; i < 4; i++) skip(names[i], "there is no screen"); return; }
	s = DefaultScreen(x); vis = DefaultVisual(x, s); sw = DisplayWidth(x, s); sh = DisplayHeight(x, s); { char t[40]; snprintf(t, sizeof t, "%dx%dx%d", sw, sh, DefaultDepth(x, s)); info("screen", t); }
	a.override_redirect = True; a.background_pixel = BlackPixel(x, s); a.event_mask = ExposureMask; win = XCreateWindow(x, RootWindow(x, s), (sw - W) / 2, (sh - H) / 2, W, H, 0, CopyFromParent, InputOutput, CopyFromParent, CWOverrideRedirect | CWBackPixel | CWEventMask, &a); XMapRaised(x, win); XSync(x, False);
	page = XCreatePixmap(x, win, W, H, DefaultDepth(x, s)); gc = XCreateGC(x, page, 0, NULL); XSetGraphicsExposures(x, gc, False); red = shade(255, 0, 0); blue = shade(0, 0, 255); white = shade(255, 255, 255); black = shade(0, 0, 0); XSetForeground(x, gc, black); XFillRectangle(x, page, gc, 0, 0, W, H);

	at("areas"); count = 0; got("areas", speed(areas, NULL) * 500 * 400 / 1e6); XSetForeground(x, gc, red); XFillRectangle(x, page, gc, 0, 0, W, H); XSetForeground(x, gc, blue); XFillRectangle(x, page, gc, 100, 100, 50, 50); if (!is(99, 120, 255, 0, 0, 9) || !is(100, 120, 0, 0, 255, 9) || !is(149, 149, 0, 0, 255, 9) || !is(150, 149, 255, 0, 0, 9)) wrong("areas", "areas have the wrong colour or place");
	at("moved"); for (i = 0; i < H / 16; i++) { XSetForeground(x, gc, i & 1 ? white : shade(40, 90, 160)); XFillRectangle(x, page, gc, i * 16, i * 16, 200, 16); } got("moved", speed(moved, NULL) * W * (H - 8) / 1e6);
	XSetForeground(x, gc, white); XFillRectangle(x, page, gc, 0, 0, W, H); XSetForeground(x, gc, red); XFillRectangle(x, page, gc, 300, 300, 40, 40); for (i = 0; i < 10; i++) XCopyArea(x, page, page, gc, 0, 8, W, H - 8, 0, 0); if (!is(320, 219, 255, 255, 255, 9) || !is(320, 221, 255, 0, 0, 9) || !is(320, 258, 255, 0, 0, 9) || !is(320, 261, 255, 255, 255, 9)) wrong("moved", "what was moved isn't where it belongs");
	at("letters"); cs = cairo_xlib_surface_create(x, page, vis, W, H); c = cairo_create(cs); cairo_select_font_face(c, "Open Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL); cairo_set_font_size(c, 13); count = 0; got("letters", speed(letters, NULL) * 86 / 1e3);
	{ XImage *t = XGetImage(x, page, 0, 0, W, H, AllPlanes, ZPixmap); long dark = 0; if (t) { for (y = 0; y < H; y += 3) for (z = 0; z < W; z += 3) dark += part(XGetPixel(t, z, y), vis->green_mask) < 128; XDestroyImage(t); } if (dark < 200 || dark > 15000) wrong("letters", "the letters can't be read"); } cairo_destroy(c); cairo_surface_destroy(cs);
	f = XRenderQueryExtension(x, &ev, &ev) ? XRenderFindStandardFormat(x, PictStandardARGB32) : NULL; if (!f || !XRenderFindVisualFormat(x, vis)) skip("layers", "this screen has no see-through pictures");
	else {
		at("layers"); onto = XRenderCreatePicture(x, page, XRenderFindVisualFormat(x, vis), 0, NULL); glass = XCreatePixmap(x, win, P, P, 32); over = XRenderCreatePicture(x, glass, f, 0, NULL); g = XCreateGC(x, glass, 0, NULL); img = XCreateImage(x, NULL, 32, ZPixmap, 0, malloc(P * P * 4), P, P, 32, 0);
		for (y = 0; y < P; y++) for (z = 0; z < P; z++) { double r = hypot(y - P / 2, z - P / 2) / (P / 2); int al = r < 1 ? 200 * (1 - r) : 0; XPutPixel(img, z, y, (unsigned long)al << 24 | (unsigned long)(al * z / P) << 16 | (al * y / P) << 8 | al); } XPutImage(x, glass, g, img, 0, 0, 0, 0, P, P);
		count = 0; got("layers", speed(layers, NULL) * P * P / 1e6); XSetForeground(x, gc, blue); XFillRectangle(x, page, gc, 0, 0, W, H); XRenderFillRectangle(x, PictOpSrc, over, &half, 0, 0, P, P); XRenderComposite(x, PictOpOver, over, None, onto, 0, 0, 0, 0, 50, 50, P, P); if (!is(100, 100, 128, 128, 255, 9) || !is(40, 40, 0, 0, 255, 9)) wrong("layers", "see-through pictures have the wrong colour"); XDestroyImage(img);
	}
	XDestroyWindow(x, win); XCloseDisplay(x);
}
