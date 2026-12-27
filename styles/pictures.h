/* A small picture of each style: its wallpaper, a window with its buttons, and its bars; drawn, so that there are no more files. For ppc-appearance and
 * the installer. GPL-2.0-or-later. */
#define DATA "/usr/share/ppc-styles"
#define PW 172	/* the pictures' size */
#define PH 108
static const char *ids[3] = { "linux", "mac", "windows" }, *names[3] = { "Linux", "Mac", "Windows 11" };
static void colour(cairo_t *c, guint rgb) { cairo_set_source_rgb(c, (rgb >> 16) / 255., (rgb >> 8 & 255) / 255., (rgb & 255) / 255.); }
static void box(cairo_t *c, double x, double y, double w, double h, double r, guint rgb)
{
	cairo_new_sub_path(c); cairo_arc(c, x + w - r, y + r, r, -G_PI_2, 0); cairo_arc(c, x + w - r, y + h - r, r, 0, G_PI_2); cairo_arc(c, x + r, y + h - r, r, G_PI_2, G_PI); cairo_arc(c, x + r, y + r, r, G_PI, 3 * G_PI_2); cairo_close_path(c);
	colour(c, rgb); cairo_fill(c);
}
static void style_picture(cairo_t *c, int s, int dark, double k)	/* style S, light or dark, K times PW x PH */
{
	static GdkPixbuf *wall[3][2]; static const guint apps[7] = { 0x2f8fe0, 0x35b36a, 0xf0a030, 0x8a63d2, 0xe25555, 0x20b2c4, 0x8a8f98 };
	int i; guint bar = dark ? 0x37383c : s == 0 ? 0xdedede : 0xececee, body = dark ? 0x222326 : 0xffffff, side = dark ? 0x2c2d31 : 0xf3f3f5, folder = s == 0 ? 0xe3bd84 : s == 1 ? 0x58b0f2 : 0x3a96e4; double x = 26, y = 20, ww = 92, h = 56;
	if (!wall[s][dark]) { char *f = g_strdup_printf(DATA "/wallpapers/%s-%s.jpg", ids[s], dark ? "dark" : "light"); wall[s][dark] = gdk_pixbuf_new_from_file_at_scale(f, PW * k, PH * k, FALSE, NULL); g_free(f); }
	cairo_scale(c, k, k);
	cairo_arc(c, PW - 6, 6, 6, -G_PI_2, 0); cairo_arc(c, PW - 6, PH - 6, 6, 0, G_PI_2); cairo_arc(c, 6, PH - 6, 6, G_PI_2, G_PI); cairo_arc(c, 6, 6, 6, G_PI, 3 * G_PI_2); cairo_close_path(c); cairo_clip(c);
	colour(c, dark ? 0x203040 : 0x9fc4d8); cairo_paint(c); if (wall[s][dark]) { cairo_save(c); cairo_scale(c, 1 / k, 1 / k); gdk_cairo_set_source_pixbuf(c, wall[s][dark], 0, 0); cairo_paint(c); cairo_restore(c); }
	box(c, x - .5, y - .5, ww + 1, h + 1, 4, dark ? 0x101114 : 0xb4b6ba); box(c, x, y, ww, h, 3.5, bar); box(c, x, y + 11, ww, h - 11, 3, body); colour(c, body); cairo_rectangle(c, x, y + 11, ww, 5); cairo_fill(c); colour(c, side); cairo_rectangle(c, x + (s == 2 ? 0 : 1), y + 11, 22, h - 14); cairo_fill(c);
	for (i = 0; i < 3; i++) {
		static const guint lights[3] = { 0xff5f57, 0xfebc2e, 0x28c840 };
		if (s == 1) box(c, x + 4 + i * 6, y + 3.5, 4, 4, 2, lights[i]); else box(c, x + ww - 7 - i * (s ? 8 : 6), y + (s ? 5 : 4), s ? 4 : 3.5, s ? 1.5 : 3.5, .7, dark ? 0xc8c9cc : 0x6d6f74);
		box(c, x + 4, y + 16 + i * 7, 14, 3, 1.5, i ? dark ? 0x4a4b50 : 0xd4d5d9 : 0x3a8be0);
	}
	for (i = 0; i < 6; i++) { box(c, x + 29 + i % 3 * 20, y + 16 + i / 3 * 18, 6, 4, 1, folder); box(c, x + 29 + i % 3 * 20, y + 18 + i / 3 * 18, 13, 9, 1.5, folder); }
	if (s == 0) { box(c, 0, PH - 10, PW, 10, 0, dark ? 0x2b2b2b : 0xe4e4e4); box(c, 3, PH - 8, 16, 6, 1.5, 0x3a8be0); box(c, 23, PH - 8, 30, 6, 1.5, dark ? 0x4a4b50 : 0xc6c8cc); box(c, PW - 26, PH - 6, 22, 2, 1, dark ? 0xc8c9cc : 0x5d5f64); }
	if (s == 1) { box(c, 0, 0, PW, 7, 0, dark ? 0x29292c : 0xf4f4f6); box(c, 6, 2, 7, 3, 1, 0x3a8be0); for (i = 0; i < 3; i++) box(c, 18 + i * 13, 2.5, 9, 2, 1, dark ? 0xc8c9cc : 0x5d5f64); box(c, PW / 2 - 47, PH - 18, 94, 15, 5, dark ? 0x37373b : 0xf0f0f3); }
	if (s == 2) { box(c, 0, PH - 13, PW, 13, 0, dark ? 0x1c2026 : 0xeff3f8); box(c, PW - 20, PH - 9, 15, 2, 1, dark ? 0xc8c9cc : 0x5d5f64); box(c, PW - 20, PH - 6, 15, 2, 1, dark ? 0xc8c9cc : 0x5d5f64); }
	if (s) for (i = 0; i < 7; i++) box(c, s == 1 ? PW / 2 - 43 + i * 12.5 : PW / 2 - 38 + i * 11, s == 1 ? PH - 15.5 : PH - 10, s == 1 ? 10 : 7, s == 1 ? 10 : 7, s == 1 ? 2.5 : 1.5, apps[i]);
}
