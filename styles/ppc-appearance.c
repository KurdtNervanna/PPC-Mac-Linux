/* ppc-appearance: the window "Appearance". A picture for each style (Linux, Mac, Windows 11), a switch for dark, and "dark in the evening".
 * The work is done by ppc-style; the hours are kept in ~/.config/ppc-evening for ppc-evening. Whatever is chosen while a change is under way comes next, once. GPL-2.0-or-later. */
#include <gtk/gtk.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#define DATA "/usr/share/ppc-styles"
#define PW 172	/* the pictures' size */
#define PH 108
static const char *ids[3] = { "linux", "mac", "windows" }, *names[3] = { "Linux", "Mac", "Windows 11" };
static GApplication *app;
static GtkWidget *win, *card[3], *picture[3], *night, *evening, *from, *to, *note;
static int style, dark;		/* what is chosen */
static gboolean filling, running, again;

static char *setting(const char *name) { return g_build_filename(g_get_user_config_dir(), name, NULL); }
static char **words(const char *name)	/* a settings file's words, or NULL */
{
	char *p = setting(name), *t = NULL, **w = NULL;
	if (g_file_get_contents(p, &t, NULL, NULL)) w = g_strsplit(g_strstrip(t), " ", -1);
	g_free(t); g_free(p); return w;
}

/* the pictures: the style's wallpaper, a window with its buttons, and its bars; drawn here, so there are no more files */
static void colour(cairo_t *c, guint rgb) { cairo_set_source_rgb(c, (rgb >> 16) / 255., (rgb >> 8 & 255) / 255., (rgb & 255) / 255.); }
static void box(cairo_t *c, double x, double y, double w, double h, double r, guint rgb)
{
	cairo_new_sub_path(c); cairo_arc(c, x + w - r, y + r, r, -G_PI_2, 0); cairo_arc(c, x + w - r, y + h - r, r, 0, G_PI_2); cairo_arc(c, x + r, y + h - r, r, G_PI_2, G_PI); cairo_arc(c, x + r, y + r, r, G_PI, 3 * G_PI_2); cairo_close_path(c);
	colour(c, rgb); cairo_fill(c);
}
static gboolean draw(GtkWidget *w, cairo_t *c, gpointer d)
{
	static GdkPixbuf *wall[3][2]; static const guint apps[7] = { 0x2f8fe0, 0x35b36a, 0xf0a030, 0x8a63d2, 0xe25555, 0x20b2c4, 0x8a8f98 };
	int s = GPOINTER_TO_INT(d), i; guint bar = dark ? 0x37383c : s == 0 ? 0xdedede : 0xececee, body = dark ? 0x222326 : 0xffffff, side = dark ? 0x2c2d31 : 0xf3f3f5, folder = s == 0 ? 0xe3bd84 : s == 1 ? 0x58b0f2 : 0x3a96e4; double x = 26, y = 20, ww = 92, h = 56;
	if (!wall[s][dark]) { char *f = g_strdup_printf(DATA "/wallpapers/%s-%s.jpg", ids[s], dark ? "dark" : "light"); wall[s][dark] = gdk_pixbuf_new_from_file_at_scale(f, PW, PH, FALSE, NULL); g_free(f); }
	cairo_translate(c, (gtk_widget_get_allocated_width(w) - PW) / 2, (gtk_widget_get_allocated_height(w) - PH) / 2);
	cairo_arc(c, PW - 6, 6, 6, -G_PI_2, 0); cairo_arc(c, PW - 6, PH - 6, 6, 0, G_PI_2); cairo_arc(c, 6, PH - 6, 6, G_PI_2, G_PI); cairo_arc(c, 6, 6, 6, G_PI, 3 * G_PI_2); cairo_close_path(c); cairo_clip(c);
	colour(c, dark ? 0x203040 : 0x9fc4d8); cairo_paint(c); if (wall[s][dark]) { gdk_cairo_set_source_pixbuf(c, wall[s][dark], 0, 0); cairo_paint(c); }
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
	return FALSE;
}

static void fill(void)	/* what is set now, into the window */
{
	char **w; int i;
	if (!win || running) return;
	filling = TRUE; if ((w = words("ppc-style")) && w[0] && w[1]) { for (i = 0; i < 3; i++) if (!strcmp(w[0], ids[i])) style = i; dark = !strcmp(w[1], "dark"); }
	g_strfreev(w); gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(card[style]), TRUE); gtk_switch_set_active(GTK_SWITCH(night), dark);
	w = words("ppc-evening"); gtk_switch_set_active(GTK_SWITCH(evening), w && w[0] && w[1]);
	if (w && w[0] && w[1]) { gtk_combo_box_set_active_id(GTK_COMBO_BOX(from), w[0]); gtk_combo_box_set_active_id(GTK_COMBO_BOX(to), w[1]); }
	g_strfreev(w); for (i = 0; i < 3; i++) gtk_widget_queue_draw(picture[i]);
	filling = FALSE;
}
static void apply(void);
static void applied(GObject *p, GAsyncResult *r, gpointer d)
{
	gboolean ok = g_subprocess_wait_check_finish(G_SUBPROCESS(p), r, NULL);
	running = FALSE; if (again) { again = FALSE; apply(); } else { if (win) gtk_label_set_text(GTK_LABEL(note), ok ? "" : "The look couldn't be changed."); fill(); }
	g_application_release(app);	/* (a change is finished also when the window is closed meanwhile) */
}
static void apply(void)
{
	GSubprocess *p; int i;
	if (running) { again = TRUE; return; }
	gtk_label_set_text(GTK_LABEL(note), "Changing the look…"); for (i = 0; i < 3; i++) gtk_widget_queue_draw(picture[i]);
	p = g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_SILENCE | G_SUBPROCESS_FLAGS_STDERR_SILENCE, NULL, "ppc-style", ids[style], dark ? "dark" : "light", NULL);
	if (!p) { gtk_label_set_text(GTK_LABEL(note), "ppc-style isn't installed."); return; }
	running = TRUE; g_application_hold(app); g_subprocess_wait_check_async(p, NULL, applied, NULL); g_object_unref(p);
}
static void set_dark(int d) { gboolean f = filling; dark = d; filling = TRUE; gtk_switch_set_active(GTK_SWITCH(night), d); filling = f; }
static void chosen(GtkToggleButton *b, gpointer d) { if (filling || !gtk_toggle_button_get_active(b)) return; style = GPOINTER_TO_INT(d); apply(); }
static void switched(GtkSwitch *s, GParamSpec *p, gpointer d) { if (filling) return; dark = gtk_switch_get_active(s); apply(); }
static void hours(void)	/* "dark in the evening", or its hours: kept, and what the hour says is done at once */
{
	char *p = setting("ppc-evening"), *t; const char *a = gtk_combo_box_get_active_id(GTK_COMBO_BOX(from)), *b = gtk_combo_box_get_active_id(GTK_COMBO_BOX(to)); GDateTime *now; int h, f, u, d;
	if (filling) return;
	if (!gtk_switch_get_active(GTK_SWITCH(evening)) || !a || !b) { remove(p); g_free(p); return; }
	t = g_strdup_printf("%s %s\n", a, b); if (!g_file_set_contents(p, t, -1, NULL)) gtk_label_set_text(GTK_LABEL(note), "The hours couldn't be saved."); g_free(t); g_free(p);
	now = g_date_time_new_now_local(); h = g_date_time_get_hour(now); g_date_time_unref(now); f = atoi(a); u = atoi(b); d = f < u ? h >= f && h < u : h >= f || h < u;	/* (the same rule as in ppc-evening) */
	if (d != dark) { set_dark(d); apply(); }
}
static void outside(GFileMonitor *m, GFile *f, GFile *g, GFileMonitorEvent e, gpointer d) { if (e != G_FILE_MONITOR_EVENT_CHANGED) fill(); }	/* (ppc-style by hand, or the evening) */

static GtkWidget *label(const char *text, const char *class)
{
	GtkWidget *l = gtk_label_new(text); gtk_label_set_xalign(GTK_LABEL(l), 0); if (class) gtk_style_context_add_class(gtk_widget_get_style_context(l), class); return l;
}
static GtkWidget *clock_hours(int first, int last, int usual)
{
	GtkWidget *c = gtk_combo_box_text_new(); int h; char id[4], *t;
	for (h = first; h <= last; h++) { g_snprintf(id, sizeof id, "%d", h); t = g_strdup_printf("%d %s", (h + 11) % 12 + 1, h < 12 ? "AM" : "PM"); gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(c), id, t); g_free(t); if (h == usual) gtk_combo_box_set_active_id(GTK_COMBO_BOX(c), id); }
	g_signal_connect(c, "changed", G_CALLBACK(hours), NULL); return c;
}
static GtkWidget *line(const char *title, GtkWidget *below, GtkWidget *control)
{
	GtkWidget *h = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12), *v = gtk_box_new(GTK_ORIENTATION_VERTICAL, 3), *l = label(title, NULL);
	gtk_style_context_add_class(gtk_widget_get_style_context(h), "line"); gtk_label_set_mnemonic_widget(GTK_LABEL(l), control); gtk_widget_set_valign(control, GTK_ALIGN_CENTER); gtk_widget_set_valign(v, GTK_ALIGN_CENTER);
	gtk_box_pack_start(GTK_BOX(v), l, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(v), below, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(h), v, TRUE, TRUE, 0); gtk_box_pack_end(GTK_BOX(h), control, FALSE, FALSE, 0); return h;
}
static gboolean key(GtkWidget *w, GdkEventKey *e, gpointer d) { if (e->keyval != GDK_KEY_Escape) return FALSE; gtk_window_close(GTK_WINDOW(w)); return TRUE; }
static void activate(GApplication *a, gpointer d)
{
	GtkWidget *v, *h, *b; GtkCssProvider *css; int i; char *p; GFile *f; static GFileMonitor *m[2];
	if (win) { gtk_window_present(GTK_WINDOW(win)); return; }
	win = gtk_application_window_new(GTK_APPLICATION(a)); g_signal_connect(win, "destroy", G_CALLBACK(gtk_widget_destroyed), &win); g_signal_connect(win, "key-press-event", G_CALLBACK(key), NULL); gtk_widget_set_name(win, "ppc-appearance");
	gtk_window_set_title(GTK_WINDOW(win), "Appearance"); gtk_window_set_icon_name(GTK_WINDOW(win), "org.xfce.settings.appearance"); gtk_window_set_resizable(GTK_WINDOW(win), FALSE); gtk_window_set_position(GTK_WINDOW(win), GTK_WIN_POS_CENTER);
	g_object_set(gtk_settings_get_default(), "gtk-enable-animations", FALSE, NULL);	/* (else a switch counts only when it has finished sliding, and a change that ends meanwhile would undo the click; and it's lighter) */
	css = gtk_css_provider_new(); gtk_css_provider_load_from_path(css, DATA "/ppc-start.css", NULL); gtk_style_context_add_provider_for_screen(gtk_widget_get_screen(win), GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
	v = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0); gtk_style_context_add_class(gtk_widget_get_style_context(v), "body"); gtk_container_add(GTK_CONTAINER(win), v); gtk_box_pack_start(GTK_BOX(v), label("Style", "heading"), FALSE, FALSE, 0);
	h = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6); gtk_box_set_homogeneous(GTK_BOX(h), TRUE); gtk_box_pack_start(GTK_BOX(v), h, FALSE, FALSE, 0); filling = TRUE;
	for (i = 0; i < 3; i++) {
		card[i] = i ? gtk_radio_button_new_from_widget(GTK_RADIO_BUTTON(card[0])) : gtk_radio_button_new(NULL); gtk_toggle_button_set_mode(GTK_TOGGLE_BUTTON(card[i]), FALSE); gtk_style_context_add_class(gtk_widget_get_style_context(card[i]), "card");
		b = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6); picture[i] = gtk_drawing_area_new(); gtk_widget_set_size_request(picture[i], PW, PH); g_signal_connect(picture[i], "draw", G_CALLBACK(draw), GINT_TO_POINTER(i));
		gtk_box_pack_start(GTK_BOX(b), picture[i], FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(b), gtk_label_new(names[i]), FALSE, FALSE, 0); gtk_container_add(GTK_CONTAINER(card[i]), b);
		g_signal_connect(card[i], "toggled", G_CALLBACK(chosen), GINT_TO_POINTER(i)); gtk_box_pack_start(GTK_BOX(h), card[i], TRUE, TRUE, 0);
	}
	gtk_box_pack_start(GTK_BOX(v), label("Light or dark", "heading"), FALSE, FALSE, 0); b = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0); gtk_style_context_add_class(gtk_widget_get_style_context(b), "lines"); gtk_box_pack_start(GTK_BOX(v), b, FALSE, FALSE, 0);
	night = gtk_switch_new(); g_signal_connect(night, "notify::active", G_CALLBACK(switched), NULL); gtk_box_pack_start(GTK_BOX(b), line("Dark", label("Windows, menus, programs and wallpaper", "dim"), night), FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(b), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 0);
	evening = gtk_switch_new(); from = clock_hours(16, 23, 19); to = clock_hours(4, 11, 7); g_signal_connect(evening, "notify::active", G_CALLBACK(hours), NULL); h = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
	gtk_box_pack_start(GTK_BOX(h), label("From", "dim"), FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(h), from, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(h), label("to", "dim"), FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(h), to, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(b), line("Dark in the evening", h, evening), FALSE, FALSE, 0); g_object_bind_property(evening, "active", from, "sensitive", G_BINDING_SYNC_CREATE); g_object_bind_property(evening, "active", to, "sensitive", G_BINDING_SYNC_CREATE);
	note = label("", "note"); gtk_box_pack_start(GTK_BOX(v), note, FALSE, FALSE, 0); filling = FALSE; fill();
	for (i = 0; i < 2; i++) if (!m[i]) { p = setting(i ? "ppc-evening" : "ppc-style"); f = g_file_new_for_path(p); if ((m[i] = g_file_monitor_file(f, G_FILE_MONITOR_NONE, NULL, NULL))) g_signal_connect(m[i], "changed", G_CALLBACK(outside), NULL); g_object_unref(f); g_free(p); }
	gtk_widget_show_all(win); gtk_widget_grab_focus(card[style]); gtk_window_present(GTK_WINDOW(win));
}
int main(int argc, char **argv)
{
	g_set_prgname("ppc-appearance"); app = G_APPLICATION(gtk_application_new("org.ppcmaclinux.Appearance", 0)); g_signal_connect(app, "activate", G_CALLBACK(activate), NULL); return g_application_run(app, 1, argv);
}
