/* ppc-installer: puts Linux on this Mac's own disk. A full screen in the start-up picture's look: this Mac's big letters, G4 or G5, fill with colour as it installs.
 * It only asks and shows; the work is done by /usr/libexec/ppc/install (--probe, --answers). PPC_INSTALL=PROGRAM uses another one in its place, for trying the
 * window without a Mac; PPC_ANIMATE=0|1 stops or forces what moves, which is otherwise left out where drawing is slow.   GPL-2.0-or-later. */
#include <gtk/gtk.h>
#include <gio/gio.h>
#include <math.h>
#include <pwd.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "world.h"
#include "../styles/pictures.h"

#define BACKEND "/usr/libexec/ppc/install"
#define px(n) ((int)((n) * S + .5))
#define EDGE ((W - px(760)) / 2)	/* where the text begins, and with it everything else */
enum { WELCOME, PLACE, DISK, YOU, LOOK, READY, WORK, DONE, SORRY, PAGES };
static const char *pages[PAGES] = { "welcome", "place", "disk", "you", "look", "ready", "work", "done", "sorry" };

static GtkWidget *win, *stack, *header, *steps[5], *footer, *back, *next;
static int W, H, page; static double S = 1;	/* the screen, and how much bigger than 1024 x 768 everything is */
static gboolean slow; static char gen[3] = "g4"; static const char *backend;

static GtkWidget *label(const char *text, const char *class, double x)
{
	GtkWidget *l = gtk_label_new(text); gtk_label_set_xalign(GTK_LABEL(l), x); if (class) gtk_style_context_add_class(gtk_widget_get_style_context(l), class); return l;
}
static void class(GtkWidget *w, const char *c, gboolean on) { GtkStyleContext *s = gtk_widget_get_style_context(w); if (on) gtk_style_context_add_class(s, c); else gtk_style_context_remove_class(s, c); }
static void add(GtkWidget *b, GtkWidget *w, int space) { gtk_widget_set_margin_top(w, px(space)); gtk_box_pack_start(GTK_BOX(b), w, FALSE, FALSE, 0); }
static GtkWidget *vbox(void) { return gtk_box_new(GTK_ORIENTATION_VERTICAL, 0); }
static GtkWidget *hbox(int space) { return gtk_box_new(GTK_ORIENTATION_HORIZONTAL, px(space)); }
static void wrap(GtkWidget *l, int chars) { gtk_label_set_line_wrap(GTK_LABEL(l), TRUE); gtk_label_set_max_width_chars(GTK_LABEL(l), chars); }
static char *size(double bytes) { double g = bytes / 1e9; return g_strdup_printf(g < 10 ? "%.1f GB" : "%.0f GB", g); }

/* ---- What moves: a few numbers that glide to where they should be ---- */
enum { LX, LY, LH, FILL, GLOW, SHINE, LINE, MX, MY, GROW, MOVING };	/* the letters' place, height, filling, light and gleam; the line at the bottom; the map's light; the disk's new part */
static struct { double now, from, to; gint64 since; int ms; } v[MOVING];
static guint ticker; static GtkWidget *map, *bars[2]; static GdkRectangle drawn;	/* (where the letters were drawn last) */
static double BH, BW, BX, BY;	/* the big letters, where the start-up picture has them */
static GdkRectangle letters_area(void) { double m = v[LH].now > BH * .5 ? BH * .3 * v[LH].now / BH : 2; GdkRectangle r = { v[LX].now - m, v[LY].now - m, v[LH].now * 44 / 24 + 2 * m + 2, v[LH].now + 2 * m + 2 }; return r; }
static void changed(int what)	/* bits: only what has changed is drawn again */
{
	if (what & (1 << LX | 1 << LY | 1 << LH | 1 << FILL | 1 << GLOW | 1 << SHINE)) { GdkRectangle r = letters_area(), u; gdk_rectangle_union(&r, &drawn, &u); gtk_widget_queue_draw_area(win, u.x, u.y, u.width, u.height); drawn = r; }
	if (what & 1 << LINE) gtk_widget_queue_draw_area(win, 0, H - px(4), W, px(4));
	if (what & (1 << MX | 1 << MY)) gtk_widget_queue_draw(map);
	if (what & 1 << GROW) { gtk_widget_queue_draw(bars[0]); gtk_widget_queue_draw(bars[1]); }
}
static gboolean tick(gpointer d)
{
	gint64 t = g_get_monotonic_time(); int i, what = 0; gboolean more = FALSE;
	for (i = 0; i < MOVING; i++) if (v[i].ms) {
		double k = (t - v[i].since) / 1000. / v[i].ms; what |= 1 << i;
		if (k >= 1) { v[i].now = v[i].to; v[i].ms = 0; } else { if (i != SHINE) k = k < .5 ? 4 * k * k * k : 1 - pow(2 - 2 * k, 3) / 2; v[i].now = v[i].from + (v[i].to - v[i].from) * k; more = TRUE; }
	}
	if (what) changed(what);
	if (!more) ticker = 0;
	return more;
}
static void go(int i, double to, int ms)
{
	if (slow || !gtk_widget_get_mapped(win)) ms = 0;
	if (v[i].to == to && (ms || !v[i].ms) && v[i].now == to) return;
	v[i].from = v[i].now; v[i].to = to; v[i].since = g_get_monotonic_time(); v[i].ms = ms;
	if (!ms) { v[i].now = to; if (gtk_widget_get_mapped(win)) changed(1 << i); } else if (!ticker) ticker = g_timeout_add(33, tick, NULL);
}

/* ---- The picture behind everything: the start-up picture's dark, with a little of its colours rising from the line at the bottom ---- */
static const double paua[3][3] = { { 31, 193, 160 }, { 30, 143, 232 }, { 124, 92, 232 } };	/* G4 Linux's start-up picture (splash/g4-splash.c) */
static void colour_at(double t, double c[3]) { int i = (t = CLAMP(t, 0, 1) * 2) >= 1, k; for (k = 0; k < 3; k++) c[k] = (paua[i][k] + (paua[i + 1][k] - paua[i][k]) * (t - i)) / 255; }
static cairo_pattern_t *ramp(double x0, double x1, double alpha) { cairo_pattern_t *p = cairo_pattern_create_linear(x0, 0, x1, 0); int k; for (k = 0; k < 3; k++) cairo_pattern_add_color_stop_rgba(p, k / 2., paua[k][0] / 255, paua[k][1] / 255, paua[k][2] / 255, alpha); return p; }
static cairo_surface_t *backdrop, *big, *little, *halo, *dots;
static cairo_surface_t *on_server(cairo_surface_t *s, cairo_content_t c)	/* a copy that the X server keeps: drawn from there, nothing goes over to it each time */
{
	int w = cairo_image_surface_get_width(s), h = cairo_image_surface_get_height(s); cairo_surface_t *n = gdk_window_create_similar_surface(gtk_widget_get_window(win), c, w, h); cairo_t *r = cairo_create(n);
	cairo_set_operator(r, CAIRO_OPERATOR_SOURCE); cairo_set_source_surface(r, s, 0, 0); cairo_paint(r); cairo_destroy(r); cairo_surface_destroy(s); return n;
}
static void make_backdrop(void)
{
	enum { G = 16 }; int gw = W / G + 2, gh = H / G + 2, x, y, k; float *g = g_new(float, gw * gh * 3), *row = g_new(float, gw * 3); guint32 seed = 1;
	static const double light[3][4] = { { .10, 1.16, .52, .30 }, { .52, 1.30, .60, .34 }, { .93, 1.12, .55, .30 } };	/* where, how wide, how strong */
	cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_RGB24, W, H); guchar *d = cairo_image_surface_get_data(s); int stride = cairo_image_surface_get_stride(s);
	for (y = 0; y < gh; y++) for (x = 0; x < gw; x++) {
		double t = (double)y * G / H, c[3] = { 26 - 17 * t, 29 - 19 * t, 36 - 23 * t };
		for (k = 0; k < 3; k++) { double dx = ((double)x * G / W - light[k][0]) * W / H, dy = t - light[k][1], a = light[k][3] * exp(-(dx * dx + dy * dy * 1.6) / (light[k][2] * light[k][2])); int i; for (i = 0; i < 3; i++) c[i] += (paua[k][i] - c[i]) * a; }
		for (k = 0; k < 3; k++) g[(y * gw + x) * 3 + k] = c[k];
	}
	for (y = 0; y < H; y++) {
		guint32 *o = (guint32 *)(d + y * stride); float f = (float)(y % G) / G, *a = g + y / G * gw * 3, *b = a + gw * 3; for (x = 0; x < gw * 3; x++) row[x] = a[x] + (b[x] - a[x]) * f;
		for (x = 0; x < W; x++) { float q = (float)(x % G) / G, *c = row + x / G * 3, n; seed = seed * 1664525 + 1013904223; n = (seed >> 24) / 256.f; o[x] = (guint32)(c[0] + (c[3] - c[0]) * q + n) << 16 | (guint32)(c[1] + (c[4] - c[1]) * q + n) << 8 | (guint32)(c[2] + (c[5] - c[2]) * q + n); }	/* (a grain of noise, or the dark shows its steps) */
	}
	cairo_surface_mark_dirty(s); g_free(g); g_free(row); backdrop = on_server(s, CAIRO_CONTENT_COLOR);
}
static cairo_surface_t *mark(double h)	/* the letters, H high, as a stencil */
{
	char *f = g_strdup_printf(DATA "/marks/%s-light.svg", gen); GdkPixbuf *p = gdk_pixbuf_new_from_file_at_scale(f, (int)(h * 44 / 24 + .5), (int)(h + .5), FALSE, NULL); cairo_surface_t *s; g_free(f);
	if (!p) return cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 1, 1);
	s = gdk_cairo_surface_create_from_pixbuf(p, 1, NULL); g_object_unref(p); return s;
}
static void make_halo(cairo_surface_t *m)	/* the light that the letters throw: they themselves in colour, small, and blurred three times */
{
	int k = MAX(4, px(6)), e = BH * .3 / k, w = BW / k + 2 * e, h = BH / k + 2 * e, r = e / 3, x, y, i, n, c, st; cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h); cairo_t *q = cairo_create(s); cairo_pattern_t *p = ramp(0, BW, 1); guchar *d, *t;
	cairo_scale(q, 1. / k, 1. / k); cairo_translate(q, e * k, e * k); cairo_set_source(q, p); cairo_mask_surface(q, m, 0, 0); cairo_destroy(q); cairo_pattern_destroy(p); cairo_surface_flush(s); d = cairo_image_surface_get_data(s); st = cairo_image_surface_get_stride(s); t = g_malloc(MAX(w, h) * 4);
	for (n = 0; n < 6; n++) {
		int len = n % 2 ? h : w, lines = n % 2 ? w : h, step = n % 2 ? st : 4, over = n % 2 ? 4 : st;
		for (y = 0; y < lines; y++) for (c = 0; c < 4; c++) { guchar *l = d + y * over + c; int sum = 0; for (x = 0; x < len; x++) t[x] = l[x * step]; for (i = 0; i < r; i++) sum += t[i]; for (x = 0; x < len; x++) { if (x + r < len) sum += t[x + r]; if (x - r - 1 >= 0) sum -= t[x - r - 1]; l[x * step] = sum / (2 * r + 1); } }
	}
	g_free(t); cairo_surface_mark_dirty(s); halo = on_server(s, CAIRO_CONTENT_COLOR_ALPHA); cairo_surface_set_user_data(halo, (cairo_user_data_key_t *)&halo, GINT_TO_POINTER(k * 1000 + e), NULL);
}
static void draw_letters(cairo_t *c)
{
	double k = v[LH].now / BH, x0 = v[FILL].now, e = .03; gboolean small = v[LH].now <= px(26) + .5; cairo_surface_t *m = small ? little : big; cairo_pattern_t *p, *q; double a[3]; int i;
	cairo_save(c); cairo_translate(c, v[LX].now, v[LY].now); if (!small) cairo_scale(c, k, k); k = small ? little ? px(26) * 44 / 24. : 1 : BW;	/* (k: their width) */
	if (!small && v[GLOW].now > .01 && x0 > 0) { int z = GPOINTER_TO_INT(cairo_surface_get_user_data(halo, (cairo_user_data_key_t *)&halo)), n = z / 1000, g = z % 1000; cairo_save(c); cairo_translate(c, -g * n, -g * n); cairo_scale(c, n, n); cairo_set_source_surface(c, halo, 0, 0); if (x0 >= 1) cairo_paint_with_alpha(c, v[GLOW].now); else { double z = (x0 * (BW + g * n * 2) - g * n) / n + g; q = cairo_pattern_create_linear(z - g, 0, z, 0); cairo_pattern_add_color_stop_rgba(q, 0, 0, 0, 0, v[GLOW].now); cairo_pattern_add_color_stop_rgba(q, 1, 0, 0, 0, 0); cairo_mask(c, q); cairo_pattern_destroy(q); } cairo_restore(c); }
	if (x0 < 1) { cairo_set_source_rgb(c, 54 / 255., 58 / 255., 68 / 255.); cairo_mask_surface(c, m, 0, 0); }
	if (x0 > 0) {
		if (x0 >= 1) p = ramp(0, k, 1);
		else { double z = x0 * (1 + e) - e; p = cairo_pattern_create_linear(0, 0, k, 0); for (i = 0; i <= 2; i++) if (i / 2. < z) cairo_pattern_add_color_stop_rgba(p, i / 2., paua[i][0] / 255, paua[i][1] / 255, paua[i][2] / 255, 1); colour_at(MAX(z, 0), a); cairo_pattern_add_color_stop_rgba(p, MAX(z, 0), a[0], a[1], a[2], z < 0 ? 1 + z / e : 1); colour_at(z + e, a); cairo_pattern_add_color_stop_rgba(p, z + e, a[0], a[1], a[2], 0); }
		cairo_set_source(c, p); cairo_mask_surface(c, m, 0, 0); cairo_pattern_destroy(p);
	}
	if (v[SHINE].ms && !small) {	/* a gleam that passes over what is full */
		double at = v[SHINE].now * (k * x0 + 160 * S) - 80 * S; q = cairo_pattern_create_linear(at - 70 * S, 0, at + 70 * S, 40 * S); cairo_pattern_add_color_stop_rgba(q, 0, 1, 1, 1, 0); cairo_pattern_add_color_stop_rgba(q, .5, 1, 1, 1, .38); cairo_pattern_add_color_stop_rgba(q, 1, 1, 1, 1, 0);
		cairo_rectangle(c, 0, 0, k * x0, BH); cairo_clip(c); cairo_set_source(c, q); cairo_mask_surface(c, m, 0, 0); cairo_pattern_destroy(q);
	}
	cairo_restore(c);
}
static gboolean draw_window(GtkWidget *w, cairo_t *c, gpointer d)
{
	GdkRectangle clip, r = letters_area(); cairo_pattern_t *p; double y = H - px(4), x = v[LINE].now * W;
	if (!backdrop) return FALSE;
	cairo_set_source_surface(c, backdrop, 0, 0); cairo_paint(c); if (!gdk_cairo_get_clip_rectangle(c, &clip)) return FALSE;
	if (gdk_rectangle_intersect(&clip, &r, NULL)) draw_letters(c);
	if (clip.y + clip.height > y) { cairo_set_source_rgba(c, 1, 1, 1, .08); cairo_rectangle(c, x, y, W - x, px(4)); cairo_fill(c); p = ramp(0, W, 1); cairo_set_source(c, p); cairo_rectangle(c, 0, y, x, px(4)); cairo_fill(c); cairo_pattern_destroy(p); }
	return FALSE;
}
static void round_box(cairo_t *c, double x, double y, double w, double h, double r)
{
	r = MIN(r, MIN(w, h) / 2); cairo_new_sub_path(c); cairo_arc(c, x + w - r, y + r, r, -G_PI_2, 0); cairo_arc(c, x + w - r, y + h - r, r, 0, G_PI_2); cairo_arc(c, x + r, y + h - r, r, G_PI_2, G_PI); cairo_arc(c, x + r, y + r, r, G_PI, 3 * G_PI_2); cairo_close_path(c);
}
static int text(cairo_t *c, GtkWidget *w, double x, double y, double pt, gboolean bold, double grey, const char *s)	/* gives its width; with Y negative it only measures */
{
	PangoLayout *l = gtk_widget_create_pango_layout(w, s); PangoFontDescription *f = pango_font_description_from_string(bold ? "Inter Semi-Bold" : "Inter"); int tw, th; pango_font_description_set_absolute_size(f, pt * S * PANGO_SCALE); pango_layout_set_font_description(l, f); pango_layout_get_pixel_size(l, &tw, &th);
	if (y >= 0) { cairo_set_source_rgb(c, grey, grey, grey + .02 > 1 ? 1 : grey + .02); cairo_move_to(c, x, y - th / 2.); pango_cairo_show_layout(c, l); }
	pango_font_description_free(f); g_object_unref(l); return tw;
}

/* ---- Where the Mac is: keyboard and time ---- */
static const struct { const char *name, *layout, *zone; } keyboards[] = {	/* (the Mac's own arrangement where there is one) */
	{ "English (US)", "us:", "America/New_York" }, { "English (UK)", "gb:mac", "Europe/London" }, { "English (Ireland)", "ie:", "Europe/Dublin" }, { "English (US, with accents)", "us:intl", "America/New_York" }, { "English (Dvorak)", "us:dvorak-mac", "America/New_York" }, { "English (Colemak)", "us:colemak", "America/New_York" },
	{ "Belgian", "be:", "Europe/Brussels" }, { "Bulgarian", "us,bg:", "Europe/Sofia" }, { "Canadian (French)", "ca:", "America/Toronto" }, { "Croatian", "hr:", "Europe/Zagreb" }, { "Czech", "cz:", "Europe/Prague" }, { "Danish", "dk:mac", "Europe/Copenhagen" }, { "Dutch", "nl:mac", "Europe/Amsterdam" }, { "Estonian", "ee:", "Europe/Tallinn" }, { "Finnish", "fi:mac", "Europe/Helsinki" },
	{ "French", "fr:mac", "Europe/Paris" }, { "German", "de:mac", "Europe/Berlin" }, { "German (Austria)", "at:mac", "Europe/Vienna" }, { "Greek", "us,gr:", "Europe/Athens" }, { "Hebrew", "us,il:", "Asia/Jerusalem" }, { "Hungarian", "hu:", "Europe/Budapest" }, { "Icelandic", "is:mac", "Atlantic/Reykjavik" }, { "Italian", "it:mac", "Europe/Rome" }, { "Japanese", "jp:mac", "Asia/Tokyo" },
	{ "Latvian", "lv:", "Europe/Riga" }, { "Lithuanian", "lt:", "Europe/Vilnius" }, { "Norwegian", "no:mac", "Europe/Oslo" }, { "Polish", "pl:", "Europe/Warsaw" }, { "Portuguese", "pt:mac", "Europe/Lisbon" }, { "Portuguese (Brazil)", "br:", "America/Sao_Paulo" }, { "Romanian", "ro:", "Europe/Bucharest" }, { "Russian", "us,ru:", "Europe/Moscow" }, { "Serbian", "us,rs:", "Europe/Belgrade" },
	{ "Slovak", "sk:", "Europe/Bratislava" }, { "Slovenian", "si:", "Europe/Ljubljana" }, { "Spanish", "es:", "Europe/Madrid" }, { "Spanish (Latin America)", "latam:", "America/Mexico_City" }, { "Swedish", "se:mac", "Europe/Stockholm" }, { "Swiss (French)", "ch:fr_mac", "Europe/Zurich" }, { "Swiss (German)", "ch:de_mac", "Europe/Zurich" }, { "Turkish", "tr:", "Europe/Istanbul" }, { "Ukrainian", "us,ua:", "Europe/Kyiv" } };
struct city { double x, y; char *zone, *name, *land, *key; };	/* x, y: on the map, 0 to 1 */
static GPtrArray *cities; static struct city *here; static GtkWidget *keyboard, *place, *clock_label; static int layout; static gboolean picked, setting;
static double up(double lat) { return 1.25 * log(tan(G_PI_4 + lat * G_PI / 180 * .4)); }	/* Miller's projection, as in world.py */
#define TALL ((up(TOP) - up(BOTTOM)) / (2 * G_PI))	/* the map's height, its width being 1 */
static double degrees(const char *s, int n)	/* +DDMM, +DDDMM, with seconds or not; N: the digits of the degrees */
{
	double d = 0, m = 0, k = 1; int i; for (i = 1; i <= n; i++) d = d * 10 + s[i] - '0'; for (; g_ascii_isdigit(s[i]) && g_ascii_isdigit(s[i + 1]); i += 2) m += ((s[i] - '0') * 10 + s[i + 1] - '0') * (k /= 60); return *s == '-' ? -d - m : d + m;
}
static int by_name(gconstpointer a, gconstpointer b) { return g_utf8_collate((*(struct city **)a)->name, (*(struct city **)b)->name); }
static void load_cities(void)
{
	GHashTable *lands = g_hash_table_new(g_str_hash, g_str_equal); char *t = NULL, **l; int i; cities = g_ptr_array_new();
	if (g_file_get_contents("/usr/share/zoneinfo/iso3166.tab", &t, NULL, NULL)) for (l = g_strsplit(t, "\n", -1), i = 0; l[i]; i++) if (l[i][0] && l[i][0] != '#' && l[i][2] == '\t') { l[i][2] = 0; g_hash_table_insert(lands, l[i], l[i] + 3); }
	if (g_file_get_contents("/usr/share/zoneinfo/zone.tab", &t, NULL, NULL)) for (l = g_strsplit(t, "\n", -1), i = 0; l[i]; i++) {
		char **f = g_strsplit(l[i], "\t", 4), *p, *file, *k; struct city *c; double lat; if (l[i][0] == '#' || g_strv_length(f) < 3) continue;
		g_strchomp(f[2]); file = g_build_filename("/usr/share/zoneinfo", f[2], NULL); if (!g_file_test(file, G_FILE_TEST_EXISTS)) { g_free(file); continue; } g_free(file);
		c = g_new0(struct city, 1); lat = degrees(f[1], 2); for (p = f[1] + 1; *p != '+' && *p != '-' && *p; p++); if (!*p) continue; c->x = (degrees(p, 3) + 180) / 360; c->y = (up(TOP) - up(CLAMP(lat, BOTTOM, TOP))) / (up(TOP) - up(BOTTOM));
		c->zone = f[2]; c->name = g_strdup(strrchr(f[2], '/') ? strrchr(f[2], '/') + 1 : f[2]); g_strdelimit(c->name, "_", ' '); c->land = g_hash_table_lookup(lands, f[0]); if (!c->land) c->land = ""; p = g_strdup_printf("%s %s", c->name, c->land); k = g_utf8_casefold(p, -1); g_free(p); c->key = k; g_ptr_array_add(cities, c);
		if (lat > BOTTOM && lat < TOP) { int r = c->y * ROWS, q = c->x * COLS; world[MIN(r, ROWS - 1)][MIN(q, COLS - 1) / 8] |= 128 >> MIN(q, COLS - 1) % 8; }	/* (islands too small to be drawn have at least their city) */
	}
	g_ptr_array_sort(cities, by_name);
}
static void tell_time(void)
{
	GTimeZone *z = here ? g_time_zone_new_identifier(here->zone) : NULL; GDateTime *t = z ? g_date_time_new_now(z) : NULL; char *s = NULL;
	if (t && g_date_time_get_year(t) >= 2024) { char *a = g_date_time_format(t, "%-I:%M %p"); s = g_strdup_printf("It is %s there now. Not right? The clock sets itself once this Mac is on the network.", a); g_free(a); }	/* (with an empty clock battery it's 1904) */
	gtk_label_set_text(GTK_LABEL(clock_label), s ? s : "This Mac's clock isn't set. It sets itself once this Mac is on the network."); g_free(s); if (t) g_date_time_unref(t); if (z) g_time_zone_unref(z);
}
static void choose_city(struct city *c, int ms)
{
	char *s; if (!c) return; here = c; go(MX, c->x, ms); go(MY, c->y, ms); s = g_strdup_printf("%s, %s", c->name, c->land); setting = TRUE; gtk_entry_set_text(GTK_ENTRY(place), s); gtk_editable_set_position(GTK_EDITABLE(place), -1); setting = FALSE; g_free(s); tell_time(); if (map) gtk_widget_queue_draw(map);
}
static struct city *zone(const char *z) { guint i; for (i = 0; i < cities->len; i++) if (!strcmp(((struct city *)cities->pdata[i])->zone, z)) return cities->pdata[i]; return NULL; }
static void keyboard_changed(GtkComboBox *b, gpointer d)
{
	const char *l, *variant; char *one; layout = MAX(gtk_combo_box_get_active(b), 0); l = keyboards[layout].layout; variant = strchr(l, ':') + 1; one = g_strndup(l, variant - l - 1);
	{ char *a[] = { "setxkbmap", "-layout", one, "-variant", (char *)variant, "-option", "", strchr(l, ',') ? "-option" : NULL, "grp:alt_shift_toggle", NULL }; g_spawn_async(NULL, a, NULL, G_SPAWN_SEARCH_PATH | G_SPAWN_STDERR_TO_DEV_NULL, NULL, NULL, NULL, NULL); }	/* (at once: the password is typed with it) */
	g_free(one); if (!picked) choose_city(zone(keyboards[layout].zone), 500);
}
static gboolean matches(GtkEntryCompletion *e, const char *key, GtkTreeIter *i, gpointer d) { int n; gtk_tree_model_get(gtk_entry_completion_get_model(e), i, 1, &n, -1); return strstr(((struct city *)cities->pdata[n])->key, key) != NULL; }
static gboolean suggested(GtkEntryCompletion *e, GtkTreeModel *m, GtkTreeIter *i, gpointer d) { int n; gtk_tree_model_get(m, i, 1, &n, -1); picked = TRUE; choose_city(cities->pdata[n], 500); return TRUE; }
static void city_entered(GtkEntry *e, gpointer d)
{
	char *k = g_utf8_casefold(gtk_entry_get_text(e), -1), *comma = strchr(k, ','); guint i; if (comma) *comma = 0; for (i = 0; *k && i < cities->len; i++) if (g_str_has_prefix(((struct city *)cities->pdata[i])->key, k)) break;
	if (*k && i == cities->len) for (i = 0; i < cities->len; i++) if (strstr(((struct city *)cities->pdata[i])->key, k)) break;
	g_free(k); if (i < cities->len) { picked = TRUE; choose_city(cities->pdata[i], 500); } else choose_city(here, 0);
}
static gboolean city_left(GtkWidget *w, GdkEvent *e, gpointer d) { if (here && !strstr(gtk_entry_get_text(GTK_ENTRY(w)), here->name)) city_entered(GTK_ENTRY(w), NULL); return FALSE; }
static gboolean map_clicked(GtkWidget *w, GdkEventButton *e, gpointer d)
{
	int mw = gtk_widget_get_allocated_width(w), mh = gtk_widget_get_allocated_height(w); guint i; double best = 1e9; struct city *c = NULL;
	for (i = 0; i < cities->len; i++) { struct city *t = cities->pdata[i]; double x = t->x * mw - e->x, y = t->y * mh - e->y; if (x * x + y * y < best) { best = x * x + y * y; c = t; } }
	picked = TRUE; choose_city(c, 500); return TRUE;
}
static gboolean draw_map(GtkWidget *w, cairo_t *c, gpointer d)
{
	int mw = gtk_widget_get_allocated_width(w), mh = gtk_widget_get_allocated_height(w), r, q; double x = v[MX].now * mw, y = v[MY].now * mh, s = (double)mw / COLS, col[3], light = mw * .16; cairo_pattern_t *p;
	if (!dots) { cairo_surface_t *m = cairo_image_surface_create(CAIRO_FORMAT_A8, mw, mh); cairo_t *t = cairo_create(m); for (r = 0; r < ROWS; r++) for (q = 0; q < COLS; q++) if (world[r][q / 8] & 128 >> q % 8) { cairo_arc(t, (q + .5) * s, (r + .5) * s, s * .36, 0, 2 * G_PI); cairo_close_path(t); } cairo_fill(t); cairo_destroy(t); dots = on_server(m, CAIRO_CONTENT_ALPHA); }
	colour_at(v[MX].now, col); p = cairo_pattern_create_radial(x, y, 0, x, y, light); cairo_pattern_add_color_stop_rgb(p, 0, .5 + col[0] / 2, .5 + col[1] / 2, .5 + col[2] / 2); cairo_pattern_add_color_stop_rgb(p, .22, col[0], col[1], col[2]); cairo_pattern_add_color_stop_rgb(p, 1, .29, .315, .37);
	cairo_set_source(c, p); cairo_mask_surface(c, dots, 0, 0); cairo_pattern_destroy(p);
	cairo_arc(c, x, y, 11 * S, 0, 2 * G_PI); cairo_set_source_rgba(c, col[0], col[1], col[2], .35); cairo_fill(c); cairo_arc(c, x, y, 5.5 * S, 0, 2 * G_PI); cairo_set_source_rgb(c, 1, 1, 1); cairo_fill(c);
	return FALSE;
}
static GtkWidget *place_page(void)
{
	GtkWidget *b = vbox(), *h = hbox(18), *f; guint i; GtkListStore *m = gtk_list_store_new(2, G_TYPE_STRING, G_TYPE_INT); GtkEntryCompletion *e = gtk_entry_completion_new();
	add(b, label("Where is this Mac?", "title", 0), 0); add(b, label("Its keyboard, and the city whose time it should keep.", "sub", 0), 8); gtk_box_set_homogeneous(GTK_BOX(h), TRUE);
	f = vbox(); add(f, label("Keyboard", "name", 0), 0); keyboard = gtk_combo_box_text_new(); for (i = 0; i < G_N_ELEMENTS(keyboards); i++) gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(keyboard), keyboards[i].name); gtk_combo_box_set_wrap_width(GTK_COMBO_BOX(keyboard), 3); add(f, keyboard, 7); gtk_box_pack_start(GTK_BOX(h), f, TRUE, TRUE, 0);
	f = vbox(); add(f, label("City", "name", 0), 0); place = gtk_entry_new(); add(f, place, 7); gtk_box_pack_start(GTK_BOX(h), f, TRUE, TRUE, 0); add(b, h, 22);
	for (i = 0; i < cities->len; i++) { struct city *c = cities->pdata[i]; char *s = g_strdup_printf("%s, %s", c->name, c->land); gtk_list_store_insert_with_values(m, NULL, -1, 0, s, 1, i, -1); g_free(s); }
	gtk_entry_completion_set_model(e, GTK_TREE_MODEL(m)); gtk_entry_completion_set_text_column(e, 0); gtk_entry_completion_set_match_func(e, matches, NULL, NULL); gtk_entry_completion_set_minimum_key_length(e, 2); g_signal_connect(e, "match-selected", G_CALLBACK(suggested), NULL); gtk_entry_set_completion(GTK_ENTRY(place), e);
	g_signal_connect(place, "activate", G_CALLBACK(city_entered), NULL); g_signal_connect(place, "focus-out-event", G_CALLBACK(city_left), NULL);
	map = gtk_drawing_area_new(); gtk_widget_set_size_request(map, px(760), px(760) * TALL); gtk_widget_set_halign(map, GTK_ALIGN_CENTER); gtk_widget_add_events(map, GDK_BUTTON_PRESS_MASK); g_signal_connect(map, "draw", G_CALLBACK(draw_map), NULL); g_signal_connect(map, "button-press-event", G_CALLBACK(map_clicked), NULL); add(b, map, 14);
	clock_label = label("", "sub", .5); add(b, clock_label, 2); g_signal_connect(keyboard, "changed", G_CALLBACK(keyboard_changed), NULL); return b;
}

/* ---- The disk ---- */
struct part { int num; double start, mib; char *kind, *name; };
struct disk { char *dev, *model, *map, *id, *fit; double bytes, room; gboolean home[2]; GPtrArray *parts; };	/* home: a partition of its own for everyone's files, when erased, beside */
static GPtrArray *disks; static struct disk *disk; static char *model, *power; static double need = 8192; static gboolean probing; static char *trouble;
static GtkWidget *disk_pick, *disk_name, *cards[2], *card_title[2], *card_text[2], *disk_note, *parts_note, *again; static int way = -1;	/* 0: beside, 1: erase */
static struct part *has(struct disk *d, const char *kind) { guint i; for (i = 0; d && i < d->parts->len; i++) if (g_str_has_prefix(((struct part *)d->parts->pdata[i])->kind, kind)) return d->parts->pdata[i]; return NULL; }
static struct part *largest(struct disk *d) { guint i; struct part *b = NULL; for (i = 0; d && i < d->parts->len; i++) { struct part *p = d->parts->pdata[i]; if (!strcmp(p->kind, "free") && (!b || p->mib > b->mib)) b = p; } return b; }
static gboolean can(struct disk *d, int w) { return d && !strcmp(d->fit, "ok") && (w || (!strcmp(d->map, "mac") && d->room >= need)); }
static void key_dot(cairo_t *c, GtkWidget *w, double *x, double y, const char *what, double bytes, int fill)	/* one entry under the bar: a dot, what it is, how big */
{
	char *s = size(bytes); cairo_pattern_t *p; static const double grey[3] = { .62, .42, .30 };
	if (fill == 3) { p = ramp(*x, *x + 11 * S, 1); cairo_set_source(c, p); cairo_pattern_destroy(p); } else cairo_set_source_rgb(c, grey[fill], grey[fill] + .02, grey[fill] + .06);
	round_box(c, *x, y - 5.5 * S, 11 * S, 11 * S, 3.5 * S); cairo_fill(c); *x += 18 * S; *x += text(c, w, *x, y, 14, TRUE, .9, what) + 7 * S; *x += text(c, w, *x, y, 14, FALSE, .62, s) + 26 * S; g_free(s);
}
static gboolean draw_disk(GtkWidget *w, cairo_t *c, gpointer d)	/* the disk as a bar, and the new Linux growing over its place */
{
	double aw = gtk_widget_get_allocated_width(w), bh = 58 * S, x = 0, total = disk ? disk->bytes / 1048576 : 1, lx = 0, lw = 0, kx = 0, ky = bh + 24 * S; guint i; struct part *room = way == 0 ? largest(disk) : NULL; cairo_pattern_t *p; int shown = 0;
	if (!disk) return FALSE;
	round_box(c, 0, 0, aw, bh, 13 * S); cairo_clip(c); cairo_set_source_rgba(c, 1, 1, 1, .055); cairo_paint(c);
	for (i = 0; i < disk->parts->len; i++) {
		struct part *q = disk->parts->pdata[i]; double pw = MAX(q->mib / total * aw, 5 * S); gboolean fr = !strcmp(q->kind, "free"), mac = g_str_has_prefix(q->kind, "mac"); x = q->start / total * aw; if (x + pw > aw) pw = aw - x;
		if (q == room) { lx = x; lw = pw; }
		if (fr) { double z; cairo_save(c); cairo_rectangle(c, x, 0, pw, bh); cairo_clip(c); cairo_set_source_rgba(c, 1, 1, 1, .05); cairo_set_line_width(c, 1.5 * S); for (z = x - bh; z < x + pw; z += 11 * S) { cairo_move_to(c, z, bh); cairo_line_to(c, z + bh, 0); } cairo_stroke(c); cairo_restore(c); }
		else { double g = mac ? .62 : .42; p = cairo_pattern_create_linear(0, 0, 0, bh); cairo_pattern_add_color_stop_rgb(p, 0, g + .08, g + .10, g + .14); cairo_pattern_add_color_stop_rgb(p, 1, g - .10, g - .08, g - .03); cairo_set_source(c, p); cairo_rectangle(c, x, 0, MAX(pw - 2 * S, 2), bh); cairo_fill(c); cairo_pattern_destroy(p); }
	}
	if (way == 1) { lx = 0; lw = aw; }
	if (way >= 0 && lw > 0) {
		double g = lw * v[GROW].now, tw; p = ramp(lx, lx + lw, 1); cairo_set_source(c, p); cairo_rectangle(c, lx, 0, g, bh); cairo_fill(c); cairo_pattern_destroy(p); p = cairo_pattern_create_linear(0, 0, 0, bh); cairo_pattern_add_color_stop_rgba(p, 0, 1, 1, 1, .16); cairo_pattern_add_color_stop_rgba(p, .5, 1, 1, 1, 0); cairo_pattern_add_color_stop_rgba(p, 1, 0, 0, 0, .14); cairo_set_source(c, p); cairo_rectangle(c, lx, 0, g, bh); cairo_fill(c); cairo_pattern_destroy(p);
		tw = text(c, w, 0, -1, 17, TRUE, 1, "Linux"); if (tw + 30 * S < lw && v[GROW].now > .6) text(c, w, lx + (lw - tw) / 2, bh / 2, 17, TRUE, 1, "Linux");
	}
	cairo_reset_clip(c);
	if (way == 1) { key_dot(c, w, &kx, ky, "Linux", disk->bytes, 3); return FALSE; }
	for (i = 0; i < disk->parts->len && shown < 4; i++) {
		struct part *q = disk->parts->pdata[i]; gboolean mac = g_str_has_prefix(q->kind, "mac"); const char *n = q == room ? "Linux" : !strcmp(q->kind, "free") ? "Free" : !strcmp(q->kind, "linux") ? "Another Linux" : *q->name ? q->name : mac ? "Mac disk" : "Other";
		if ((q == room || q->mib > total * .01) && kx < aw - 150 * S) { key_dot(c, w, &kx, ky, n, q->mib * 1048576, q == room ? 3 : !strcmp(q->kind, "free") ? 2 : mac ? 0 : 1); shown++; }
	}
	return FALSE;
}
static void show_way(void);
static void choose_way(GtkToggleButton *b, gpointer d) { if (setting) return; if (gtk_toggle_button_get_active(b)) { way = GPOINTER_TO_INT(d); v[GROW].now = v[GROW].to = 0; v[GROW].ms = 0; go(GROW, 1, 450); } show_way(); }
static void show_way(void)
{
	char *s = NULL; struct part *mac = has(disk, "macosx"); class(disk_note, "warn", way == 1 && disk && disk->parts->len);
	if (disk && way == 1 && mac) s = g_strdup_printf("%s and every file on this disk will be deleted.", mac->name); else if (disk && way == 1 && has(disk, "mac")) s = g_strdup("Every file on this disk will be deleted."); else if (disk && way == 1 && (has(disk, "linux") || has(disk, "other"))) s = g_strdup("Everything on this disk will be deleted.");
	else if (way == 0 && mac) s = g_strdup_printf("%s stays as it is. Each time the Mac starts, you can choose.", mac->name); else if (way == 0) s = g_strdup("What is on the disk stays as it is.");
	gtk_label_set_text(GTK_LABEL(parts_note), disk && way >= 0 && disk->home[way == 1] ? "Linux gets two parts here, one for the system and the rest for your files: this Mac can start only from a disk's first 128 GB." : "");
	gtk_label_set_text(GTK_LABEL(disk_note), s ? s : ""); g_free(s); gtk_widget_queue_draw(bars[0]); if (page == DISK) gtk_widget_set_sensitive(next, way >= 0);
}
static void choose_disk(struct disk *d)
{
	int i; char *s, *t; struct part *mac = has(d, "macosx"); disk = d; way = -1; setting = TRUE;
	t = d ? size(d->bytes) : NULL; s = d ? g_strdup_printf("%s, %s", d->model, t) : g_strdup(probing ? "Looking at the disks…" : trouble ? trouble : "No disk was found in this Mac."); gtk_label_set_text(GTK_LABEL(disk_name), s); g_free(s); g_free(t);
	gtk_label_set_text(GTK_LABEL(card_title[1]), !d || has(d, "mac") || has(d, "linux") || has(d, "other") ? "Erase the whole disk" : "Use the whole disk"); gtk_label_set_text(GTK_LABEL(card_title[0]), mac ? "Beside Mac OS X" : d && has(d, "mac") ? "Beside the Mac's files" : "In the free space");
	t = d ? size(d->room * 1048576) : NULL; gtk_label_set_text(GTK_LABEL(card_text[1]), !d ? "" : !strcmp(d->fit, "ok") ? "Linux gets all of it." : !strcmp(d->fit, "small") ? "This disk is too small." : !strcmp(d->fit, "big") ? "This disk is bigger than 2 TB, more than this Mac can start from." : "This Mac can't start Linux from a disk that is connected like this. One of its own disks is needed.");
	s = !d ? g_strdup("") : can(d, 0) ? g_strdup_printf("Linux gets the %s that are free.", t) : strcmp(d->fit, "ok") ? g_strdup("") : mac || has(d, "mac") ? g_strdup_printf("Not enough free space: make a Mac partition smaller first, by at least %.0f GB.", need * 1048576 / 1e9 + .5) : g_strdup(has(d, "linux") || has(d, "other") ? "There isn't enough free space on this disk." : "The disk is empty."); gtk_label_set_text(GTK_LABEL(card_text[0]), s); g_free(s); g_free(t);
	for (i = 0; i < 2; i++) { gtk_widget_set_sensitive(cards[i], can(d, i)); gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(cards[i]), FALSE); }
	setting = FALSE; v[GROW].now = v[GROW].to = 0; gtk_widget_set_visible(again, !probing);
	if (can(d, 0)) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(cards[0]), TRUE); else if (can(d, 1) && !has(d, "mac") && !has(d, "linux") && !has(d, "other")) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(cards[1]), TRUE);	/* (what deletes nothing is chosen already; erasing never is, unless there's nothing to erase) */
	show_way();
}
static void card_toggled(GtkToggleButton *b, gpointer d)	/* two buttons of which at most one is in: with neither chosen at first, which radio buttons can't have */
{
	int i = GPOINTER_TO_INT(d); if (setting) return;
	if (gtk_toggle_button_get_active(b)) { setting = TRUE; gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(cards[!i]), FALSE); setting = FALSE; choose_way(b, d); } else if (way == i) { setting = TRUE; gtk_toggle_button_set_active(b, TRUE); setting = FALSE; }
}
static void disk_picked(GtkToggleButton *b, gpointer d) { if (gtk_toggle_button_get_active(b)) choose_disk(d); }
static void probed(GObject *o, GAsyncResult *r, gpointer d)
{
	char *out = NULL, *err = NULL, **l; int i; guint n; GtkWidget *first = NULL; struct disk *best = NULL; GList *k, *c; gboolean ok = g_subprocess_communicate_utf8_finish(G_SUBPROCESS(o), r, &out, &err, NULL) && g_subprocess_get_successful(G_SUBPROCESS(o));
	probing = FALSE; g_free(trouble); trouble = ok ? NULL : g_strdup("The disks couldn't be looked at."); if (!ok && err && *err) g_printerr("%s", err);
	disks = g_ptr_array_new(); for (l = g_strsplit(ok ? out : "", "\n", -1), i = 0; l[i]; i++) {	/* (what was there before is small, and may still be shown: it stays) */
		char **f = g_strsplit(l[i], "\t", -1); int k = g_strv_length(f); struct disk *q = NULL; if (k > 1) for (n = 0; n < disks->len; n++) if (!strcmp(((struct disk *)disks->pdata[n])->dev, f[1])) q = disks->pdata[n];
		if (k >= 3 && !strcmp(f[0], "machine")) { g_free(model); model = g_strdup(f[2]); } else if (k >= 2 && !strcmp(f[0], "power")) { g_free(power); power = g_strdup(f[1]); } else if (k >= 2 && !strcmp(f[0], "need")) need = atof(f[1]);
		else if (k >= 8 && !strcmp(f[0], "disk")) { q = g_new0(struct disk, 1); q->dev = f[1]; q->bytes = g_ascii_strtod(f[2], NULL); q->model = f[3]; q->map = f[4]; q->room = g_ascii_strtod(f[5], NULL); q->id = f[6]; q->fit = f[7]; q->parts = g_ptr_array_new(); g_ptr_array_add(disks, q); }
		else if (k >= 3 && q && !strcmp(f[0], "home")) q->home[!strcmp(f[2], "erase")] = TRUE;
		else if (k >= 7 && q && !strcmp(f[0], "part")) { struct part *p = g_new0(struct part, 1); p->num = atoi(f[2]); p->start = g_ascii_strtod(f[3], NULL); p->mib = g_ascii_strtod(f[4], NULL); p->kind = f[5]; p->name = f[6]; g_ptr_array_add(q->parts, p); }
	}
	c = gtk_container_get_children(GTK_CONTAINER(disk_pick)); for (k = c; k; k = k->next) gtk_widget_destroy(k->data); g_list_free(c);
	for (n = 0; n < disks->len; n++) { struct disk *q = disks->pdata[n]; if (!best || (strcmp(best->fit, "ok") && !strcmp(q->fit, "ok"))) best = q; }
	if (disks->len > 1) for (n = 0; n < disks->len; n++) { struct disk *q = disks->pdata[n]; char *z = size(q->bytes), *s = g_strdup_printf("%s  %s", q->model, z); GtkWidget *b = gtk_radio_button_new_with_label_from_widget(first ? GTK_RADIO_BUTTON(first) : NULL, s); if (!first) first = b; gtk_toggle_button_set_mode(GTK_TOGGLE_BUTTON(b), FALSE); class(b, "seg", TRUE); if (q == best) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(b), TRUE); g_signal_connect(b, "toggled", G_CALLBACK(disk_picked), q); gtk_box_pack_start(GTK_BOX(disk_pick), b, FALSE, FALSE, 0); g_free(s); g_free(z); }
	gtk_widget_show_all(disk_pick); gtk_widget_set_visible(disk_pick, disks->len > 1); choose_disk(best); g_free(err);
}
static GSubprocess *run(GSubprocessFlags f, const char *arg)
{
	const char *a[16]; int n = 0; if (!g_getenv("PPC_INSTALL") && getuid()) { a[n++] = "sudo"; a[n++] = "-n"; }
	if (!strcmp(arg, "--answers") && !g_getenv("PPC_INSTALL") && g_file_test("/usr/bin/systemd-inhibit", G_FILE_TEST_IS_EXECUTABLE)) { a[n++] = "systemd-inhibit"; a[n++] = "--what=sleep:shutdown:idle:handle-lid-switch"; a[n++] = "--who=Installer"; a[n++] = "--why=Linux is being installed"; }	/* (a closed lid doesn't stop it) */
	a[n++] = backend; a[n++] = arg; a[n] = NULL; return g_subprocess_newv(a, f, NULL);
}
static void probe(void)
{
	GSubprocess *p; if (probing) return; probing = TRUE; gtk_widget_hide(disk_pick); choose_disk(NULL); p = run(G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_PIPE, "--probe");
	if (p) { g_subprocess_communicate_utf8_async(p, NULL, NULL, probed, NULL); g_object_unref(p); } else { probing = FALSE; trouble = g_strdup("The installer isn't complete: " BACKEND " can't be started."); choose_disk(NULL); }
}
static GtkWidget *disk_page(void)
{
	GtkWidget *b = vbox(), *h; int i; add(b, label("Where should Linux go?", "title", 0), 0); add(b, label("Nothing is changed until the last step.", "sub", 0), 8); disk_pick = hbox(8); add(b, disk_pick, 22); gtk_widget_set_no_show_all(disk_pick, TRUE);
	h = hbox(12); disk_name = label("", "name", 0); gtk_label_set_ellipsize(GTK_LABEL(disk_name), PANGO_ELLIPSIZE_END); gtk_box_pack_start(GTK_BOX(h), disk_name, TRUE, TRUE, 0); again = gtk_button_new_with_label("Look again"); class(again, "text", TRUE); g_signal_connect(again, "clicked", G_CALLBACK(probe), NULL); gtk_box_pack_end(GTK_BOX(h), again, FALSE, FALSE, 0); add(b, h, 18);
	bars[0] = gtk_drawing_area_new(); gtk_widget_set_size_request(bars[0], px(760), px(94)); g_signal_connect(bars[0], "draw", G_CALLBACK(draw_disk), NULL); add(b, bars[0], 8);
	h = hbox(18); gtk_box_set_homogeneous(GTK_BOX(h), TRUE); for (i = 0; i < 2; i++) {
		GtkWidget *t = vbox(); cards[i] = gtk_toggle_button_new(); class(cards[i], "card", TRUE); card_title[i] = label(i ? "Erase the whole disk" : "Beside Mac OS X", "head", 0); card_text[i] = label("", "sub", 0); wrap(card_text[i], 40); gtk_widget_set_valign(card_text[i], GTK_ALIGN_START);
		add(t, card_title[i], 0); add(t, card_text[i], 7); gtk_widget_set_valign(t, GTK_ALIGN_START); gtk_container_add(GTK_CONTAINER(cards[i]), t); gtk_widget_set_size_request(cards[i], -1, px(104)); g_signal_connect(cards[i], "toggled", G_CALLBACK(card_toggled), GINT_TO_POINTER(i)); gtk_box_pack_start(GTK_BOX(h), cards[i], TRUE, TRUE, 0); }
	add(b, h, 20); disk_note = label("", "note", 0); wrap(disk_note, 92); add(b, disk_note, 18); parts_note = label("", "note", 0); wrap(parts_note, 92); add(b, parts_note, 6); return b;
}

/* ---- Who ---- */
static GtkWidget *entry[5], *you_note, *face; static gboolean own_login, own_host; enum { NAME, LOGIN, HOST, PASS, PASS2 };
static const char *get(int i) { return gtk_entry_get_text(GTK_ENTRY(entry[i])); }
static gboolean plain(const char *s, const char *first, const char *rest, size_t n) { return *s && strchr(first, *s) && strspn(s, rest) == strlen(s) && strlen(s) <= n; }
#define LOWER "abcdefghijklmnopqrstuvwxyz"
#define UPPER "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
#define DIGITS "0123456789"
static const char *you_wrong(void)	/* what is still missing or can't be; "": nothing typed yet */
{
	if (!*get(NAME)) return "";
	if (!plain(get(LOGIN), LOWER "_", LOWER DIGITS "_-", 32)) return "The login name has only small letters and digits, and begins with a letter.";
	if (getpwnam(get(LOGIN)) || !strcmp(get(LOGIN), "live")) return "That login name is the system's own. Choose another one.";
	if (!plain(get(HOST), LOWER UPPER DIGITS, LOWER UPPER DIGITS "-", 63) || g_str_has_suffix(get(HOST), "-")) return "The computer's name has only letters, digits and hyphens.";
	if (!*get(PASS)) return "";
	if (strcmp(get(PASS), get(PASS2))) return *get(PASS2) ? "The two passwords aren't the same." : "";
	return NULL;
}
static void typed(GtkEditable *e, gpointer d)
{
	int i = GPOINTER_TO_INT(d); const char *s; if (setting) return; if (i == LOGIN) own_login = *get(LOGIN) != 0; if (i == HOST) own_host = *get(HOST) != 0;
	setting = TRUE; if (i == NAME && !own_login) { char *a = g_str_to_ascii(get(NAME), "C"), *l = g_ascii_strdown(a, -1), *p = l, *q = l; for (; *p && !(*p == ' ' && q != l); p++) if (strchr(LOWER DIGITS, *p) && (q != l || g_ascii_isalpha(*p))) *q++ = *p; *q = 0; gtk_entry_set_text(GTK_ENTRY(entry[LOGIN]), l); g_free(a); g_free(l); }
	if (i <= LOGIN && !own_host) { char *h = g_strdup_printf("%s-%s", get(LOGIN), gen); gtk_entry_set_text(GTK_ENTRY(entry[HOST]), *get(LOGIN) ? h : ""); g_free(h); } setting = FALSE;
	s = you_wrong(); gtk_label_set_text(GTK_LABEL(you_note), s && *s ? s : ""); if (page == YOU) gtk_widget_set_sensitive(next, !s); if (i == NAME) gtk_widget_queue_draw(face);
}
static gboolean deselect(GtkWidget *w, GdkEvent *e, gpointer d) { gtk_editable_select_region(GTK_EDITABLE(w), 0, 0); return FALSE; }
static gboolean draw_face(GtkWidget *w, cairo_t *c, gpointer d)	/* the first letters of the name, in this Mac's colours */
{
	double z = gtk_widget_get_allocated_width(w); char *n = g_strstrip(g_strdup(get(NAME))), *l = strrchr(n, ' '), i[16] = ""; cairo_pattern_t *p = ramp(0, z, 1); PangoLayout *y; PangoFontDescription *f; int tw, th;
	cairo_arc(c, z / 2, z / 2, z / 2, 0, 2 * G_PI); cairo_set_source(c, p); cairo_fill(c); cairo_pattern_destroy(p); if (*n) { int k = g_unichar_to_utf8(g_unichar_toupper(g_utf8_get_char(n)), i); if (l) k += g_unichar_to_utf8(g_unichar_toupper(g_utf8_get_char(l + 1)), i + k); i[k] = 0; }
	if (*i) { y = gtk_widget_create_pango_layout(w, i); f = pango_font_description_from_string("Inter Semi-Bold"); pango_font_description_set_absolute_size(f, z * .38 * PANGO_SCALE); pango_layout_set_font_description(y, f); pango_layout_get_pixel_size(y, &tw, &th); cairo_set_source_rgb(c, 1, 1, 1); cairo_move_to(c, (z - tw) / 2, (z - th) / 2); pango_cairo_show_layout(c, y); pango_font_description_free(f); g_object_unref(y); }
	else { cairo_set_source_rgb(c, 1, 1, 1); cairo_arc(c, z / 2, z * .40, z * .15, 0, 2 * G_PI); cairo_fill(c); cairo_save(c); cairo_arc(c, z / 2, z / 2, z / 2 * .98, 0, 2 * G_PI); cairo_clip(c); cairo_translate(c, z / 2, z * .92); cairo_scale(c, 1, 1); cairo_arc(c, 0, 0, z * .30, G_PI, 0); cairo_fill(c); cairo_restore(c); }
	g_free(n); return FALSE;
}
static GtkWidget *you_page(void)
{
	static const char *t[5] = { "Your name", "Login name", "This Mac's name", "Password", "Password again" }; GtkWidget *b = vbox(), *h = hbox(44), *g = gtk_grid_new(), *f; int i;
	add(b, label("Who will use it?", "title", 0), 0); add(b, label("With this name and password you log in, and allow changes to the system.", "sub", 0), 8);
	face = gtk_drawing_area_new(); gtk_widget_set_size_request(face, px(150), px(150)); gtk_widget_set_valign(face, GTK_ALIGN_START); gtk_widget_set_margin_top(face, px(26)); g_signal_connect(face, "draw", G_CALLBACK(draw_face), NULL); gtk_box_pack_start(GTK_BOX(h), face, FALSE, FALSE, 0);
	gtk_grid_set_column_homogeneous(GTK_GRID(g), TRUE); gtk_grid_set_column_spacing(GTK_GRID(g), px(18)); gtk_grid_set_row_spacing(GTK_GRID(g), px(20)); gtk_box_pack_start(GTK_BOX(h), g, TRUE, TRUE, 0);
	for (i = 0; i < 5; i++) { f = vbox(); entry[i] = gtk_entry_new(); gtk_entry_set_width_chars(GTK_ENTRY(entry[i]), 8); add(f, label(t[i], "name", 0), 0); add(f, entry[i], 7); if (i >= PASS) { gtk_entry_set_visibility(GTK_ENTRY(entry[i]), FALSE); gtk_entry_set_input_purpose(GTK_ENTRY(entry[i]), GTK_INPUT_PURPOSE_PASSWORD); } gtk_entry_set_activates_default(GTK_ENTRY(entry[i]), TRUE); g_signal_connect(entry[i], "changed", G_CALLBACK(typed), GINT_TO_POINTER(i)); g_signal_connect(entry[i], "focus-out-event", G_CALLBACK(deselect), NULL); gtk_grid_attach(GTK_GRID(g), f, i ? (i - 1) % 2 : 0, i ? 1 + (i - 1) / 2 : 0, i ? 1 : 2, 1); }
	add(b, h, 34); you_note = label("", "note", 0); class(you_note, "warn", TRUE); add(b, you_note, 22); return b;
}

/* ---- How it looks ---- */
static GtkWidget *look[3], *pictures[3], *shade[2]; static int style, dark;
static gboolean draw_look(GtkWidget *w, cairo_t *c, gpointer d) { double k = 1.27 * S; cairo_translate(c, (gtk_widget_get_allocated_width(w) - PW * k) / 2, 0); style_picture(c, GPOINTER_TO_INT(d), dark, k); return FALSE; }
static void look_chosen(GtkToggleButton *b, gpointer d) { if (gtk_toggle_button_get_active(b)) style = GPOINTER_TO_INT(d); }
static void shade_chosen(GtkToggleButton *b, gpointer d) { int i; if (gtk_toggle_button_get_active(b)) { dark = GPOINTER_TO_INT(d); for (i = 0; i < 3; i++) gtk_widget_queue_draw(pictures[i]); } }
static GtkWidget *look_page(void)
{
	GtkWidget *b = vbox(), *h = hbox(14), *f; int i; static const char *say[3] = { "A menu and a bar at the bottom", "A menu bar and a dock", "Everything in one bar" };
	add(b, label("How should it look?", "title", 0), 0); add(b, label("It can be changed at any time, in Appearance.", "sub", 0), 8); gtk_box_set_homogeneous(GTK_BOX(h), TRUE);
	for (i = 0; i < 3; i++) { look[i] = gtk_radio_button_new_from_widget(i ? GTK_RADIO_BUTTON(look[0]) : NULL); gtk_toggle_button_set_mode(GTK_TOGGLE_BUTTON(look[i]), FALSE); class(look[i], "card", TRUE); class(look[i], "picture", TRUE); f = vbox(); pictures[i] = gtk_drawing_area_new(); gtk_widget_set_size_request(pictures[i], px(PW * 1.27), px(PH * 1.27)); g_signal_connect(pictures[i], "draw", G_CALLBACK(draw_look), GINT_TO_POINTER(i)); add(f, pictures[i], 0); add(f, label(names[i], "head", .5), 12); add(f, label(say[i], "small", .5), 4); gtk_container_add(GTK_CONTAINER(look[i]), f); g_signal_connect(look[i], "toggled", G_CALLBACK(look_chosen), GINT_TO_POINTER(i)); gtk_box_pack_start(GTK_BOX(h), look[i], TRUE, TRUE, 0); }
	add(b, h, 30); h = hbox(0); class(h, "segs", TRUE); gtk_widget_set_halign(h, GTK_ALIGN_CENTER); for (i = 0; i < 2; i++) { shade[i] = gtk_radio_button_new_with_label_from_widget(i ? GTK_RADIO_BUTTON(shade[0]) : NULL, i ? "Dark" : "Light"); gtk_toggle_button_set_mode(GTK_TOGGLE_BUTTON(shade[i]), FALSE); class(shade[i], "seg", TRUE); g_signal_connect(shade[i], "toggled", G_CALLBACK(shade_chosen), GINT_TO_POINTER(i)); gtk_box_pack_start(GTK_BOX(h), shade[i], FALSE, FALSE, 0); }
	add(b, h, 26); return b;
}

/* ---- Ready ---- */
static GtkWidget *sum[4], *sure, *ready_note;
static void agreed(GtkToggleButton *b, gpointer d) { if (page == READY) gtk_widget_set_sensitive(next, way != 1 || !gtk_widget_get_visible(sure) || gtk_toggle_button_get_active(b)); }
static void fill_ready(void)
{
	char *s, *z = size(disk->bytes); gboolean lose = way == 1 && disk->parts->len && (has(disk, "mac") || has(disk, "linux") || has(disk, "other")); struct part *mac = has(disk, "macosx");
	s = g_strdup_printf("%s, %s%s", disk->model, z, way ? ", all of it" : mac ? ", beside Mac OS X" : ", in its free space"); gtk_label_set_text(GTK_LABEL(sum[0]), s); g_free(s); s = g_strdup_printf("%s (%s), on %s", get(NAME), get(LOGIN), get(HOST)); gtk_label_set_text(GTK_LABEL(sum[1]), s); g_free(s);
	s = g_strdup_printf("%s, %s", names[style], dark ? "dark" : "light"); gtk_label_set_text(GTK_LABEL(sum[2]), s); g_free(s); s = g_strdup_printf("%s, time of %s", keyboards[layout].name, here ? here->name : "UTC"); gtk_label_set_text(GTK_LABEL(sum[3]), s); g_free(s);
	gtk_label_set_text(GTK_LABEL(ready_note), power && !strcmp(power, "no") ? "This Mac runs on its battery. Plug in the power adapter before you go on." : "This takes a while, and can't be stopped halfway."); class(ready_note, "warn", power && !strcmp(power, "no"));
	s = mac ? g_strdup_printf("Yes, delete %s and every file on this disk", mac->name) : g_strdup("Yes, delete everything on this disk"); gtk_button_set_label(GTK_BUTTON(sure), s); g_free(s); g_free(z); gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(sure), FALSE); gtk_widget_set_visible(sure, lose); class(next, "red", lose);
}
static GtkWidget *ready_page(void)
{
	static const char *t[4] = { "Disk", "You", "Look", "Place" }; GtkWidget *b = vbox(), *g = gtk_grid_new(); int i; add(b, label("Ready to install", "title", 0), 0); add(b, label("Look it over: from here on, the disk is changed.", "sub", 0), 8);
	bars[1] = gtk_drawing_area_new(); gtk_widget_set_size_request(bars[1], px(760), px(94)); g_signal_connect(bars[1], "draw", G_CALLBACK(draw_disk), NULL); add(b, bars[1], 30); class(g, "sheet", TRUE);
	for (i = 0; i < 4; i++) { GtkWidget *n = label(t[i], "sub", 0); gtk_widget_set_size_request(n, px(110), -1); sum[i] = label("", "fact", 0); gtk_label_set_ellipsize(GTK_LABEL(sum[i]), PANGO_ELLIPSIZE_END); gtk_widget_set_hexpand(sum[i], TRUE); gtk_grid_attach(GTK_GRID(g), n, 0, i, 1, 1); gtk_grid_attach(GTK_GRID(g), sum[i], 1, i, 1, 1); } gtk_grid_set_row_spacing(GTK_GRID(g), px(14));
	add(b, g, 18); sure = gtk_check_button_new_with_label(""); gtk_widget_set_no_show_all(sure, TRUE); g_signal_connect(sure, "toggled", G_CALLBACK(agreed), NULL); add(b, sure, 24); ready_note = label("", "note", 0); add(b, ready_note, 14); return b;
}

/* ---- The work ---- */
static GtkWidget *percent, *doing, *tip, *done_text, *sorry_text; static gboolean finished; static char *wrong, *firmware, *macos, *task; static int left; static guint tipper; static void show(int p);
/* The tips are lines of the file "tips" (it says how they are marked): those with "first:" in their order, all others in a new one each time. None comes back before all were shown. */
static GPtrArray *tips; static guint tip_at, tip_first;
static void read_tips(void)
{
	const char *f = g_getenv("PPC_TIPS"); char *t = NULL, **l, **i; GPtrArray *rest = g_ptr_array_new(); guint n; tips = g_ptr_array_new(); tip_at = 0;
	if (g_file_get_contents(f ? f : "/usr/share/ppc-styles/tips", &t, NULL, NULL)) {
		for (i = l = g_strsplit(t, "\n", -1); *i; i++) {
			char *w = g_strstrip(*i); gboolean first = FALSE, here = *w && *w != '#';
			for (;;) {
				if (g_str_has_prefix(w, "first:")) { first = TRUE; w += 6; } else if (g_str_has_prefix(w, "beside:")) { here = here && !way && has(disk, "macosx"); w += 7; }
				else if (w[0] == 'G' && g_ascii_isdigit(w[1]) && w[2] == ':') { here = here && w[1] == gen[1]; w += 3; } else break;
				w = g_strchug(w);
			}
			if (here && *w) g_ptr_array_add(first ? tips : rest, g_strdup(w));
		}
		g_strfreev(l); g_free(t);
	}
	for (tip_first = tips->len, n = 0; n < rest->len; n++) g_ptr_array_add(tips, rest->pdata[n]);
	g_ptr_array_free(rest, TRUE); if (!tips->len) g_ptr_array_add(tips, g_strdup("Hold the Option key as the Mac chimes to choose what it starts from."));
}
static void mix_tips(guint from) { guint n; for (n = tips->len; n > from + 1; n--) { guint o = from + g_random_int_range(0, n - from); gpointer t = tips->pdata[n - 1]; tips->pdata[n - 1] = tips->pdata[o]; tips->pdata[o] = t; } }
static gboolean next_tip(gpointer d)
{
	if (page != WORK) { tipper = 0; return FALSE; }
	if (!tips) { read_tips(); mix_tips(tip_first); } else if (tip_at == tips->len) { mix_tips(0); tip_at = 0; }
	gtk_label_set_text(GTK_LABEL(tip), tips->pdata[tip_at++]); if (d || tip_at > 1) { v[SHINE].now = v[SHINE].to = 0; go(SHINE, 1, 1300); } return TRUE;
}
static void say_doing(void) { char *s = left <= 0 ? g_strdup(task ? task : "") : left < 90 ? g_strdup_printf("%s, about a minute left", task) : g_strdup_printf("%s, about %d minutes left", task, (left + 30) / 60); gtk_label_set_text(GTK_LABEL(doing), s); g_free(s); }
static void line_read(GObject *o, GAsyncResult *r, gpointer p)
{
	char *l = g_data_input_stream_read_line_finish_utf8(G_DATA_INPUT_STREAM(o), r, NULL, NULL), *e, *s;
	if (!l) {	/* it has ended */
		g_object_unref(p); g_object_unref(o); if (finished) { show(DONE); return; } gtk_label_set_text(GTK_LABEL(sorry_text), wrong ? wrong : "The installer stopped before it had finished."); show(SORRY); return; }
	if (g_str_has_prefix(l, "PROGRESS ")) { int n = strtol(l + 9, &e, 10); g_free(task); task = g_strdup(g_strstrip(e)); if (!g_str_has_prefix(task, "Copying")) left = 0; s = g_strdup_printf("%d%%", n); gtk_label_set_text(GTK_LABEL(percent), s); g_free(s); go(FILL, n / 100., 700); say_doing(); }
	else if (g_str_has_prefix(l, "ETA ")) left = atoi(l + 4); else if (g_str_has_prefix(l, "ERROR ")) { g_free(wrong); wrong = g_strdup(l + 6); } else if (g_str_has_prefix(l, "MACOS ")) macos = g_strdup(l + 6); else if (g_str_has_prefix(l, "FIRMWARE ")) firmware = g_strdup(l + 9); else if (!strcmp(l, "DONE")) finished = TRUE;
	g_free(l); g_data_input_stream_read_line_async(G_DATA_INPUT_STREAM(o), G_PRIORITY_DEFAULT, NULL, line_read, p);
}
static void start(void)
{
	GString *a = g_string_new(NULL); const char *l = way ? "erase" : "free"; GSubprocess *p; GOutputStream *in; gboolean ok; finished = FALSE; g_clear_pointer(&wrong, g_free); left = 0; v[FILL].now = v[FILL].to = 0; v[FILL].ms = 0;
	gtk_label_set_text(GTK_LABEL(percent), "0%"); gtk_label_set_text(GTK_LABEL(doing), "Getting ready"); show(WORK); if (!tipper) { next_tip(NULL); tipper = g_timeout_add_seconds(11, next_tip, NULL); }
	g_string_printf(a, "DISK=%s\nLAYOUT=%s\nCONFIRM=%s %s %s\nFULLNAME=%s\nUSERNAME=%s\nPASSWORD=%s\nHOST=%s\nKEYBOARD=%s\nTIMEZONE=%s\nSTYLE=%s\nMODE=%s\n", disk->dev, l, l, disk->dev, disk->id, get(NAME), get(LOGIN), get(PASS), get(HOST), keyboards[layout].layout, here ? here->zone : "Etc/UTC", ids[style], dark ? "dark" : "light");
	p = run(G_SUBPROCESS_FLAGS_STDIN_PIPE | G_SUBPROCESS_FLAGS_STDOUT_PIPE, "--answers"); if (!p) { gtk_label_set_text(GTK_LABEL(sorry_text), "The installer couldn't be started."); show(SORRY); g_string_free(a, TRUE); return; }
	in = g_subprocess_get_stdin_pipe(p); ok = g_output_stream_write_all(in, a->str, a->len, NULL, NULL, NULL); g_output_stream_close(in, NULL, NULL); if (!ok) g_printerr("the answers couldn't be handed over\n"); memset(a->str, 0, a->len); g_string_free(a, TRUE);	/* (never on a command line, where everyone could read the password) */
	{ GDataInputStream *d = g_data_input_stream_new(g_subprocess_get_stdout_pipe(p)); g_data_input_stream_read_line_async(d, G_PRIORITY_DEFAULT, NULL, line_read, p); }
}
static GtkWidget *big_page(int p)	/* those with the big letters: their text begins under them */
{
	GtkWidget *b = vbox(), *l;
	if (p == WELCOME) { add(b, label("Linux for this Mac", "huge", .5), 0); l = label("", "sub", .5); g_object_set_data(G_OBJECT(b), "model", l); add(b, l, 10); }
	if (p == WORK) { percent = label("", "count", .5); add(b, percent, 0); doing = label("", "head", .5); add(b, doing, 4); tip = label("", "sub", .5); wrap(tip, 74); gtk_label_set_justify(GTK_LABEL(tip), GTK_JUSTIFY_CENTER); add(b, tip, 40); }
	if (p == DONE) { add(b, label("Linux is on this Mac", "huge", .5), 0); done_text = label("", "sub", .5); wrap(done_text, 70); gtk_label_set_justify(GTK_LABEL(done_text), GTK_JUSTIFY_CENTER); add(b, done_text, 12); }
	return b;
}
static GtkWidget *sorry_page(void) { GtkWidget *b = vbox(); add(b, label("That didn't work", "title", 0), 0); sorry_text = label("", "fact", 0); wrap(sorry_text, 74); gtk_label_set_selectable(GTK_LABEL(sorry_text), TRUE); gtk_widget_set_can_focus(sorry_text, FALSE); add(b, sorry_text, 22); add(b, label("All of what was done is written in /var/log/ppc-install.log.", "sub", 0), 18); return b; }

/* ---- From page to page ---- */
static void show(int p)
{
	static const char *n[PAGES] = { "Continue", "Continue", "Continue", "Continue", "Continue", "Install", "", "Restart", "Try again" }, *b[PAGES] = { "Look around first", "Back", "Back", "Back", "Back", "Back", "", "Not yet", "Close" }; gboolean large = p == WELCOME || p == WORK || p == DONE; int i, ms = page == p ? 0 : 520; GtkStyleContext *s;
	page = p; if (p == READY) fill_ready(); else class(next, "red", FALSE);
	if (p == DONE) { char *t, *a = firmware ? g_strdup("This Mac didn't take the new start-up disk by itself: hold the Option key as it chimes, and choose Linux.") : g_strdup("From now on it starts from its own disk. The disc can come out."); t = macos ? g_strdup_printf("%s For %s, press X in the first three seconds.", a, macos) : g_strdup(a); gtk_label_set_text(GTK_LABEL(done_text), t); g_free(a); g_free(t); }
	go(LX, large ? BX : EDGE, ms); go(LY, large ? BY : px(40), ms); go(LH, large ? BH : px(26), ms); go(GLOW, large ? p == DONE ? .85 : .5 : 0, ms); if (p != WORK) go(FILL, 1, p == WELCOME ? 1500 : 300); go(LINE, p == WELCOME ? 0 : p >= READY ? 1 : (double)p / READY, 600);
	gtk_stack_set_visible_child_name(GTK_STACK(stack), pages[p]); gtk_widget_set_visible(header, !large && p != SORRY); for (i = 0; i < 5; i++) { s = gtk_widget_get_style_context(steps[i]); if (i + 1 == p) gtk_style_context_add_class(s, "now"); else gtk_style_context_remove_class(s, "now"); if (i + 1 < p) gtk_style_context_add_class(s, "past"); else gtk_style_context_remove_class(s, "past"); }
	gtk_widget_set_visible(footer, p != WORK); gtk_widget_set_halign(footer, large ? GTK_ALIGN_CENTER : GTK_ALIGN_FILL); gtk_widget_set_margin_start(footer, large ? 0 : EDGE - px(26) - px(5)); gtk_widget_set_margin_end(footer, large ? 0 : EDGE - px(5)); gtk_button_set_label(GTK_BUTTON(next), p == READY && way == 1 && gtk_widget_get_visible(sure) ? "Erase and install" : n[p]); gtk_button_set_label(GTK_BUTTON(back), b[p]);
	gtk_widget_set_sensitive(next, p == DISK ? way >= 0 : p == YOU ? !you_wrong() : p == READY ? !gtk_widget_get_visible(sure) : TRUE); gtk_widget_grab_default(next); if (p == PLACE) tell_time();
	gtk_widget_grab_focus(p == YOU ? entry[*get(NAME) ? PASS : NAME] : p == PLACE ? keyboard : p == DISK && way >= 0 ? cards[way] : p == LOOK ? look[style] : p == READY && gtk_widget_get_visible(sure) ? sure : next); if (p == DONE) { v[SHINE].now = v[SHINE].to = 0; go(SHINE, 1, 1500); }
}
static void forward(GtkWidget *w, gpointer d)
{
	if (page < READY) show(page + 1); else if (page == READY) start(); else if (page == SORRY) { probe(); show(DISK); }
	else if (page == DONE) { if (g_getenv("PPC_INSTALL")) gtk_main_quit(); else { gtk_widget_set_sensitive(footer, FALSE); g_spawn_command_line_async("systemctl reboot", NULL); } }
}
static void backward(GtkWidget *w, gpointer d) { if (page == WELCOME || page == DONE || page == SORRY) gtk_main_quit(); else if (page != WORK) show(page - 1); }
static gboolean closing(GtkWidget *w, GdkEvent *e, gpointer d) { if (page != WORK) gtk_main_quit(); return TRUE; }	/* (never in the middle of the work) */
static gboolean key(GtkWidget *w, GdkEventKey *e, gpointer d) { if (e->keyval == GDK_KEY_Escape && page > WELCOME && page < WORK) { show(page - 1); return TRUE; } return FALSE; }

static gboolean claim(gpointer d) { static int n; if (gtk_window_is_active(GTK_WINDOW(win)) || ++n > 40) return FALSE; gtk_window_present(GTK_WINDOW(win)); return TRUE; }	/* (a window that was there before the window manager gets no keyboard by itself) */

static const char css[] =
"* { font-family: Inter, 'Open Sans', sans-serif; font-size: 15px; color: #e9eaee; text-shadow: none; -gtk-icon-shadow: none; }"
"window, stack, overlay, box, grid { background: none; }"
".title { font-size: 30px; font-weight: 600; } .huge { font-size: 38px; font-weight: 600; } .count { font-size: 46px; font-weight: 300; } .head { font-size: 17px; font-weight: 600; } .fact { font-size: 16px; }"
".sub { color: #a4a9b6; } .small { font-size: 13px; color: #a4a9b6; } .name { font-size: 14px; font-weight: 600; color: #c6cad4; } .note { color: #a4a9b6; } .note.warn { color: #ff9d8c; }"
".step { font-size: 14px; font-weight: 500; color: #6d7381; } .step.past { color: #a4a9b6; } .step.now { color: #ffffff; font-weight: 600; }"
"button { background: none; border: none; box-shadow: none; outline-color: rgba(120,175,255,.85); outline-width: 2px; outline-style: solid; outline-offset: 2px; -gtk-outline-radius: 14px; }"
"button.next { background-color: #f4f4f6; border-radius: 24px; min-height: 48px; padding: 0 34px; -gtk-outline-radius: 26px; } button.next label { color: #14161b; font-size: 16px; font-weight: 600; } button.next:hover { background-color: #ffffff; } button.next:active { background-color: #d8dae0; }"
"button.next:disabled { background-color: rgba(255,255,255,.10); } button.next:disabled label { color: rgba(255,255,255,.34); } button.next.red:not(:disabled) { background-color: #e5484d; } button.next.red:not(:disabled) label { color: #ffffff; } button.next.red:not(:disabled):hover { background-color: #f0565b; }"
"button.back { border-radius: 24px; min-height: 48px; padding: 0 26px; -gtk-outline-radius: 26px; } button.back label { font-size: 16px; color: #c6cad4; } button.back:hover { background-color: rgba(255,255,255,.08); }"
"button.text { padding: 3px 10px; border-radius: 8px; } button.text label { font-size: 14px; color: #8fb8ff; } button.text:hover { background-color: rgba(255,255,255,.08); }"
"entry, combobox button.combo { background-color: rgba(255,255,255,.07); background-image: none; border: 1px solid rgba(255,255,255,.15); border-radius: 11px; min-height: 44px; padding: 0 14px; font-size: 16px; caret-color: #ffffff; box-shadow: none; }"
"entry:focus, combobox button.combo:focus { border-color: #1e8fe8; background-color: rgba(30,143,232,.12); outline-style: none; } combobox button.combo:hover { background-color: rgba(255,255,255,.11); } entry selection { background-color: #1e8fe8; color: #ffffff; } combobox cellview, combobox label { font-size: 16px; }"
"menu, window.popup > * { background-color: #23262f; border: 1px solid rgba(255,255,255,.14); } menuitem { padding: 6px 12px; border-radius: 6px; } menuitem:hover, treeview:selected { background-color: #1e8fe8; color: #ffffff; } menuitem label { font-size: 14px; } treeview { background-color: #23262f; padding: 5px; }"
"button.card { background-color: rgba(255,255,255,.055); border: 2px solid rgba(255,255,255,.09); border-radius: 15px; padding: 16px 18px; -gtk-outline-radius: 17px; } button.card.picture { padding: 13px 8px; } button.card:hover { background-color: rgba(255,255,255,.09); } button.card:disabled { background-color: rgba(255,255,255,.025); border-color: rgba(255,255,255,.05); } button.card:disabled .head { color: rgba(255,255,255,.38); } button.card:disabled .sub { color: rgba(255,255,255,.45); }"
"button.card:checked { border-color: transparent; background-image: linear-gradient(to bottom, #232834, #1c2029), linear-gradient(to right, #1fc1a0, #1e8fe8, #7c5ce8); background-clip: padding-box, border-box; background-origin: padding-box, border-box; }"
".segs { background-color: rgba(255,255,255,.055); border-radius: 21px; } button.seg { border-radius: 19px; min-height: 36px; padding: 0 24px; margin: 3px; background-color: rgba(255,255,255,.045); } button.seg label { color: #c6cad4; font-weight: 500; } button.seg:checked { background-color: #f4f4f6; } button.seg:checked label { color: #14161b; font-weight: 600; }"
".sheet { background-color: rgba(255,255,255,.055); border: 1px solid rgba(255,255,255,.09); border-radius: 15px; padding: 18px 20px; }"
"checkbutton { outline-style: none; } checkbutton:focus check { border-color: #8fb8ff; } checkbutton label { font-size: 16px; padding-left: 8px; } check { min-width: 20px; min-height: 20px; border-radius: 6px; border: 2px solid rgba(255,255,255,.45); background: none; box-shadow: none; } check:checked { background-color: #e5484d; border-color: #e5484d; color: #ffffff; }";
static char *scaled(const char *s)	/* the same with every "px" for this screen */
{
	GString *o = g_string_new(NULL); while (*s) { const char *e = s; double n; if (!g_ascii_isdigit(*s) || (o->len && g_ascii_isalnum(o->str[o->len - 1]))) { g_string_append_c(o, *s++); continue; } n = g_ascii_strtod(s, (char **)&e); if (g_str_has_prefix(e, "px") && n > 2) g_string_append_printf(o, "%d", px(n)); else g_string_append_len(o, s, e - s); s = e; } return g_string_free(o, FALSE);
}
static void prepare(void)	/* the pictures, once the window is there; and are they quick to draw? */
{
	clock_t t0 = clock(); gint64 t; const char *a = g_getenv("PPC_ANIMATE"); cairo_surface_t *m; make_backdrop(); t = (gint64) (clock() - t0) * 1000000 / CLOCKS_PER_SEC; /* its own processor time: the disc is still busy */ slow = a ? !atoi(a) : t > 350000 * S * S; m = mark(BH); make_halo(m); big = on_server(m, CAIRO_CONTENT_COLOR_ALPHA); little = on_server(mark(px(26)), CAIRO_CONTENT_COLOR_ALPHA); g_printerr("ppc-installer: %s, %d x %d, drawn in %d ms%s\n", gen, W, H, (int)(t / 1000), slow ? ", so nothing moves" : "");
}
static void name_model(void)	/* "Power Mac G4, 2002" under the title, before the disks have been looked at */
{
	char *m = NULL, *t = NULL, **l = NULL, *s = NULL; int i; GtkWidget *w = g_object_get_data(G_OBJECT(gtk_stack_get_child_by_name(GTK_STACK(stack), "welcome")), "model"); g_file_get_contents("/proc/device-tree/model", &m, NULL, NULL); if (!m && g_getenv("PPC_MODEL")) m = g_strdup(g_getenv("PPC_MODEL"));
	if (m && g_file_get_contents("/usr/share/ppc/models.txt", &t, NULL, NULL)) for (l = g_strsplit(t, "\n", -1), i = 0; l[i] && !s; i++) { char **f = g_strsplit(l[i], "|", -1); if (g_strv_length(f) >= 4 && !strcmp(f[0], m)) s = *f[3] ? g_strdup_printf("%s, %s", f[2], f[3]) : g_strdup(f[2]); g_strfreev(f); }
	for (i = '3'; s && i <= '5'; i++) { char g[3] = { 'G', i, 0 }; if (i != gen[1] && strstr(s, g)) { g_free(s); s = NULL; *m = 0; } }	/* a G3 with a G4 card in it is a G4 here */
	if (!s) { char *u = g_ascii_strup(gen, -1); s = m && *m ? g_strdup_printf("Mac %s, %s", u, m) : g_strdup_printf("Mac %s", u); g_free(u); } gtk_label_set_text(GTK_LABEL(w), s); g_free(s); g_free(m); g_free(t); if (l) g_strfreev(l);
}
int main(int argc, char **argv)
{
	GtkWidget *over, *b; GtkCssProvider *p; GdkRectangle r; char *t, *out = NULL; int i; static const char *names5[5] = { "Place", "Disk", "You", "Look", "Install" };
	g_set_prgname("ppc-installer"); gtk_init(&argc, &argv); backend = g_getenv("PPC_INSTALL") ? g_getenv("PPC_INSTALL") : BACKEND; gdk_monitor_get_geometry(gdk_display_get_monitor(gdk_display_get_default(), 0), &r); W = r.width; H = r.height; S = CLAMP(MIN(W / 1024., H / 768.), .6, 2.2);
	if (g_spawn_command_line_sync("ppc-generation", &out, NULL, NULL, NULL) && out && strlen(out) >= 2) { gen[0] = out[0]; gen[1] = out[1]; } g_free(out); BH = H * 232 / 768; BW = ceil(BH * 44 / 24); BX = (int)((W - BW) / 2); BY = (int)((H - BH) / 2) - H * 40 / 768;	/* (g4-splash.c: rasterise) */
	g_object_set(gtk_settings_get_default(), "gtk-theme-name", "Adwaita", "gtk-application-prefer-dark-theme", TRUE, "gtk-enable-animations", FALSE, "gtk-decoration-layout", "", NULL);
	p = gtk_css_provider_new(); t = scaled(css); gtk_css_provider_load_from_data(p, t, -1, NULL); g_free(t); gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(p), GTK_STYLE_PROVIDER_PRIORITY_USER + 1);	/* (over the desktop's own style, whichever it is) */
	win = gtk_window_new(GTK_WINDOW_TOPLEVEL); gtk_window_set_title(GTK_WINDOW(win), "Install Linux"); gtk_window_set_icon_name(GTK_WINDOW(win), "system-software-install"); gtk_widget_set_app_paintable(win, TRUE); gtk_window_set_default_size(GTK_WINDOW(win), W, H); gtk_window_set_decorated(GTK_WINDOW(win), FALSE); gtk_window_fullscreen(GTK_WINDOW(win));
	g_signal_connect(win, "draw", G_CALLBACK(draw_window), NULL); g_signal_connect(win, "delete-event", G_CALLBACK(closing), NULL); g_signal_connect(win, "key-press-event", G_CALLBACK(key), NULL); load_cities(); over = gtk_overlay_new(); gtk_container_add(GTK_CONTAINER(win), over); stack = gtk_stack_new(); gtk_container_add(GTK_CONTAINER(over), stack);
	for (i = 0; i < PAGES; i++) { gboolean large = i == WELCOME || i == WORK || i == DONE; b = large ? big_page(i) : i == PLACE ? place_page() : i == DISK ? disk_page() : i == YOU ? you_page() : i == LOOK ? look_page() : i == READY ? ready_page() : sorry_page(); gtk_widget_set_valign(b, GTK_ALIGN_START); gtk_widget_set_margin_start(b, EDGE); gtk_widget_set_margin_end(b, EDGE); gtk_widget_set_margin_top(b, large ? BY + BH + px(i == WORK ? 26 : 34) : px(100) + MAX((H - px(768)) / 3, 0)); gtk_stack_add_named(GTK_STACK(stack), b, pages[i]); }
	header = hbox(26); gtk_widget_set_halign(header, GTK_ALIGN_START); gtk_widget_set_valign(header, GTK_ALIGN_START); gtk_widget_set_margin_start(header, EDGE + px(26 * 44 / 24 + 30)); gtk_widget_set_margin_top(header, px(40)); gtk_widget_set_size_request(header, -1, px(26)); for (i = 0; i < 5; i++) { steps[i] = label(names5[i], "step", 0); gtk_box_pack_start(GTK_BOX(header), steps[i], FALSE, FALSE, 0); } gtk_overlay_add_overlay(GTK_OVERLAY(over), header);
	footer = hbox(14); gtk_widget_set_valign(footer, GTK_ALIGN_END); gtk_widget_set_margin_bottom(footer, px(38) - px(5)); back = gtk_button_new_with_label(""); next = gtk_button_new_with_label("");
	g_object_set(back, "margin-top", px(5), "margin-bottom", px(5), "margin-start", px(5), NULL); g_object_set(next, "margin-top", px(5), "margin-bottom", px(5), "margin-end", px(5), NULL);	// (room for the ring around the one with the keyboard: the row cuts off what is outside it)
	 class(back, "back", TRUE); class(next, "next", TRUE); gtk_widget_set_can_default(next, TRUE); g_signal_connect(back, "clicked", G_CALLBACK(backward), NULL); g_signal_connect(next, "clicked", G_CALLBACK(forward), NULL); gtk_box_pack_start(GTK_BOX(footer), back, FALSE, FALSE, 0); gtk_box_pack_end(GTK_BOX(footer), next, FALSE, FALSE, 0); gtk_overlay_add_overlay(GTK_OVERLAY(over), footer);
	gtk_widget_show_all(over); gtk_widget_realize(win); prepare(); name_model(); v[LX].now = v[LX].to = BX; v[LY].now = v[LY].to = BY; v[LH].now = v[LH].to = BH; drawn = letters_area(); gtk_combo_box_set_active(GTK_COMBO_BOX(keyboard), 0); page = WELCOME; gtk_widget_show(win); show(WELCOME); gtk_stack_set_transition_duration(GTK_STACK(stack), 260);
	if (!slow) { g_object_set(gtk_settings_get_default(), "gtk-enable-animations", TRUE, NULL); gtk_stack_set_transition_type(GTK_STACK(stack), GTK_STACK_TRANSITION_TYPE_CROSSFADE); }
	{ char *a[] = { "xset", "s", "off", "-dpms", NULL }; g_spawn_async(NULL, a, NULL, G_SPAWN_SEARCH_PATH | G_SPAWN_STDERR_TO_DEV_NULL | G_SPAWN_STDOUT_TO_DEV_NULL, NULL, NULL, NULL, NULL); }	/* (the screen stays on) */
	g_timeout_add(500, claim, NULL); probe(); gtk_main(); return 0;
}
