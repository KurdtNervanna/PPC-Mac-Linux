/* letters.h: this Mac's big letters, G3, G4 or G5, as the start-up picture has them: grey on a dark ground, they fill with colour from the left. The installer and
 * the window Update This Mac draw them with it. DATA is where marks/ lies (pictures.h).   GPL-2.0-or-later. */
#include <math.h>

static const double paua[3][3] = { { 31, 193, 160 }, { 30, 143, 232 }, { 124, 92, 232 } };	/* G4 Linux's start-up picture (splash/g4-splash.c) */
static void colour_at(double t, double c[3]) { int i = (t = CLAMP(t, 0, 1) * 2) >= 1, k; for (k = 0; k < 3; k++) c[k] = (paua[i][k] + (paua[i + 1][k] - paua[i][k]) * (t - i)) / 255; }
static cairo_pattern_t *ramp(double x0, double x1, double alpha) { cairo_pattern_t *p = cairo_pattern_create_linear(x0, 0, x1, 0); int k; for (k = 0; k < 3; k++) cairo_pattern_add_color_stop_rgba(p, k / 2., paua[k][0] / 255, paua[k][1] / 255, paua[k][2] / 255, alpha); return p; }
static cairo_surface_t *on_server(GdkWindow *w, cairo_surface_t *s, cairo_content_t c)	/* a copy that the X server keeps: drawn from there, nothing goes over to it each time */
{
	cairo_surface_t *n = gdk_window_create_similar_surface(w, c, cairo_image_surface_get_width(s), cairo_image_surface_get_height(s)); cairo_t *r = cairo_create(n);
	cairo_set_operator(r, CAIRO_OPERATOR_SOURCE); cairo_set_source_surface(r, s, 0, 0); cairo_paint(r); cairo_destroy(r); cairo_surface_destroy(s); return n;
}
static cairo_surface_t *make_ground(int W, int H, double shape)	/* the picture behind everything: the start-up picture's dark, with a little of its colours rising from the line at the bottom. SHAPE: how wide the lights are, W / H for round ones */
{
	enum { G = 16 }; int gw = W / G + 2, gh = H / G + 2, x, y, k; float *g = g_new(float, gw * gh * 3), *row = g_new(float, gw * 3); guint32 seed = 1;
	static const double light[3][4] = { { .10, 1.16, .52, .30 }, { .52, 1.30, .60, .34 }, { .93, 1.12, .55, .30 } };	/* where, how wide, how strong */
	cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_RGB24, W, H); guchar *d = cairo_image_surface_get_data(s); int stride = cairo_image_surface_get_stride(s);
	for (y = 0; y < gh; y++) for (x = 0; x < gw; x++) {
		double t = (double)y * G / H, c[3] = { 26 - 17 * t, 29 - 19 * t, 36 - 23 * t };
		for (k = 0; k < 3; k++) { double dx = ((double)x * G / W - light[k][0]) * shape, dy = t - light[k][1], a = light[k][3] * exp(-(dx * dx + dy * dy * 1.6) / (light[k][2] * light[k][2])); int i; for (i = 0; i < 3; i++) c[i] += (paua[k][i] - c[i]) * a; }
		for (k = 0; k < 3; k++) g[(y * gw + x) * 3 + k] = c[k];
	}
	for (y = 0; y < H; y++) {
		guint32 *o = (guint32 *)(d + y * stride); float f = (float)(y % G) / G, *a = g + y / G * gw * 3, *b = a + gw * 3; for (x = 0; x < gw * 3; x++) row[x] = a[x] + (b[x] - a[x]) * f;
		for (x = 0; x < W; x++) { float q = (float)(x % G) / G, *c = row + x / G * 3, n; seed = seed * 1664525 + 1013904223; n = (seed >> 24) / 256.f; o[x] = (guint32)(c[0] + (c[3] - c[0]) * q + n) << 16 | (guint32)(c[1] + (c[4] - c[1]) * q + n) << 8 | (guint32)(c[2] + (c[5] - c[2]) * q + n); }	/* (a grain of noise, or the dark shows its steps) */
	}
	cairo_surface_mark_dirty(s); g_free(g); g_free(row); return s;
}
static cairo_surface_t *mark(const char *gen, double h)	/* the letters, H high, as a stencil */
{
	char *f = g_strdup_printf(DATA "/marks/%s-light.svg", gen); GdkPixbuf *p = gdk_pixbuf_new_from_file_at_scale(f, (int)(h * 44 / 24 + .5), (int)(h + .5), FALSE, NULL); cairo_surface_t *s; g_free(f);
	if (!p) return cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 1, 1);
	s = gdk_cairo_surface_create_from_pixbuf(p, 1, NULL); g_object_unref(p); return s;
}
static cairo_user_data_key_t halo_size;
static cairo_surface_t *make_halo(GdkWindow *win, cairo_surface_t *m, double BW, double BH, int k)	/* the light that the letters throw: they themselves in colour, small (one point for K), and blurred three times */
{
	int e = BH * .3 / k, w = BW / k + 2 * e, h = BH / k + 2 * e, r = e / 3, x, y, i, n, c, st; cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h), *halo; cairo_t *q = cairo_create(s); cairo_pattern_t *p = ramp(0, BW, 1); guchar *d, *t;
	cairo_scale(q, 1. / k, 1. / k); cairo_translate(q, e * k, e * k); cairo_set_source(q, p); cairo_mask_surface(q, m, 0, 0); cairo_destroy(q); cairo_pattern_destroy(p); cairo_surface_flush(s); d = cairo_image_surface_get_data(s); st = cairo_image_surface_get_stride(s); t = g_malloc(MAX(w, h) * 4);
	for (n = 0; n < 6; n++) {
		int len = n % 2 ? h : w, lines = n % 2 ? w : h, step = n % 2 ? st : 4, over = n % 2 ? 4 : st;
		for (y = 0; y < lines; y++) for (c = 0; c < 4; c++) { guchar *l = d + y * over + c; int sum = 0; for (x = 0; x < len; x++) t[x] = l[x * step]; for (i = 0; i < r; i++) sum += t[i]; for (x = 0; x < len; x++) { if (x + r < len) sum += t[x + r]; if (x - r - 1 >= 0) sum -= t[x - r - 1]; l[x * step] = sum / (2 * r + 1); } }
	}
	g_free(t); cairo_surface_mark_dirty(s); halo = on_server(win, s, CAIRO_CONTENT_COLOR_ALPHA); cairo_surface_set_user_data(halo, &halo_size, GINT_TO_POINTER(k * 1000 + e), NULL); return halo;
}
/* The letters M, K wide and BH high, at 0, 0; FULL of them (0 to 1) in colour. HALO, or NULL: their light, so strong. SHINE: where a gleam is that passes over them, 0 to 1, or
 * below 0 for none; it stays on the colour, or passes over all of them with EVERYWHERE. S: how much bigger than usual everything is */
static void paint_letters(cairo_t *c, cairo_surface_t *m, double k, double BH, double full, cairo_surface_t *halo, double glow, double shine, gboolean everywhere, double S)
{
	double e = .03, a[3], over = everywhere ? 1 : full; cairo_pattern_t *p, *q; int i;
	if (halo && glow > .01 && full > 0) {
		int z = GPOINTER_TO_INT(cairo_surface_get_user_data(halo, &halo_size)), n = z / 1000, g = z % 1000; cairo_save(c); cairo_translate(c, -g * n, -g * n); cairo_scale(c, n, n); cairo_set_source_surface(c, halo, 0, 0);
		if (full >= 1) cairo_paint_with_alpha(c, glow); else { double z = (full * (k + g * n * 2) - g * n) / n + g; q = cairo_pattern_create_linear(z - g, 0, z, 0); cairo_pattern_add_color_stop_rgba(q, 0, 0, 0, 0, glow); cairo_pattern_add_color_stop_rgba(q, 1, 0, 0, 0, 0); cairo_mask(c, q); cairo_pattern_destroy(q); }
		cairo_restore(c);
	}
	if (full < 1) { cairo_set_source_rgb(c, 54 / 255., 58 / 255., 68 / 255.); cairo_mask_surface(c, m, 0, 0); }
	if (full > 0) {
		if (full >= 1) p = ramp(0, k, 1);
		else { double z = full * (1 + e) - e; p = cairo_pattern_create_linear(0, 0, k, 0); for (i = 0; i <= 2; i++) if (i / 2. < z) cairo_pattern_add_color_stop_rgba(p, i / 2., paua[i][0] / 255, paua[i][1] / 255, paua[i][2] / 255, 1); colour_at(MAX(z, 0), a); cairo_pattern_add_color_stop_rgba(p, MAX(z, 0), a[0], a[1], a[2], z < 0 ? 1 + z / e : 1); colour_at(z + e, a); cairo_pattern_add_color_stop_rgba(p, z + e, a[0], a[1], a[2], 0); }
		cairo_set_source(c, p); cairo_mask_surface(c, m, 0, 0); cairo_pattern_destroy(p);
	}
	if (shine >= 0) {
		double at = shine * (k * over + 160 * S) - 80 * S; q = cairo_pattern_create_linear(at - 70 * S, 0, at + 70 * S, 40 * S); cairo_pattern_add_color_stop_rgba(q, 0, 1, 1, 1, 0); cairo_pattern_add_color_stop_rgba(q, .5, 1, 1, 1, .38); cairo_pattern_add_color_stop_rgba(q, 1, 1, 1, 1, 0);
		cairo_rectangle(c, 0, 0, k * over, BH); cairo_clip(c); cairo_set_source(c, q); cairo_mask_surface(c, m, 0, 0); cairo_pattern_destroy(q);
	}
}
