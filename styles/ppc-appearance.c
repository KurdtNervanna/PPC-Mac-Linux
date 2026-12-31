/* ppc-appearance: the window "Appearance". A picture for each style (Linux, Mac, Windows 11), its three wallpapers, a switch for dark, "dark in the evening",
 * and the screen saver (ppc-saver).
 * The work is done by ppc-style; the hours are kept in ~/.config/ppc-evening for ppc-evening. Whatever is chosen while a change is under way comes next, once. GPL-2.0-or-later. */
#include <gtk/gtk.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "pictures.h"

static GApplication *app;
#define K .85	/* the styles' pictures, against the installer's: the whole window has to fit between the Mac style's bar and dock on 1024x768 */
#define WW 100	/* the wallpapers' small pictures */
#define WH 62
static GtkWidget *win, *card[3], *picture[3], *wall[3], *small[3], *night, *evening, *from, *to, *saver, *wait_, *note;
static int style, dark;		/* what is chosen */
static gboolean filling, running, again;

static char *setting(const char *name) { return g_build_filename(g_get_user_config_dir(), name, NULL); }
static char **words(const char *name)	/* a settings file's words, or NULL */
{
	char *p = setting(name), *t = NULL, **w = NULL;
	if (g_file_get_contents(p, &t, NULL, NULL)) w = g_strsplit(g_strstrip(t), " ", -1);
	g_free(t); g_free(p); return w;
}

static gboolean draw(GtkWidget *w, cairo_t *c, gpointer d)
{
	cairo_translate(c, (gtk_widget_get_allocated_width(w) - PW * K) / 2, (gtk_widget_get_allocated_height(w) - PH * K) / 2); style_picture(c, GPOINTER_TO_INT(d), dark, K); return FALSE;
}

static void walls(void)	/* the three wallpapers of what is chosen, and which one it is */
{
	static int s = -1, k; int i, at = 0; char *p, *t = NULL, **l; GdkPixbuf *b; gboolean f = filling;
	if (s != style || k != dark) for (s = style, k = dark, i = 0; i < 3; i++) { p = i ? g_strdup_printf(DATA "/wallpapers/%s-%s-%d.jpg", ids[s], k ? "dark" : "light", i + 1) : g_strdup_printf(DATA "/wallpapers/%s-%s.jpg", ids[s], k ? "dark" : "light"); if ((b = gdk_pixbuf_new_from_file_at_scale(p, WW, WH, FALSE, NULL))) { gtk_image_set_from_pixbuf(GTK_IMAGE(small[i]), b); g_object_unref(b); } g_free(p); }
	p = setting("ppc-wallpaper"); if (g_file_get_contents(p, &t, NULL, NULL)) { l = g_strsplit(t, "\n", -1); for (i = 0; l[i]; i++) if (g_str_has_prefix(l[i], ids[style]) && l[i][strlen(ids[style])] == ' ') at = CLAMP(atoi(l[i] + strlen(ids[style])) - 1, 0, 2); g_strfreev(l); }
	g_free(t); g_free(p); filling = TRUE; gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(wall[at]), TRUE); filling = f;
}
static void run(const char *a, const char *b, const char *c)
{
	const char *v[] = { a, b, c, NULL }; if (!g_spawn_async(NULL, (char **)v, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL, NULL)) gtk_label_set_text(GTK_LABEL(note), "This couldn't be changed.");
}
static void hung(GtkToggleButton *b, gpointer d) { char n[2] = { '1' + GPOINTER_TO_INT(d), 0 }; if (!filling && gtk_toggle_button_get_active(b)) run("ppc-style", "picture", n); }
static void rest(void) { const char *m = gtk_combo_box_get_active_id(GTK_COMBO_BOX(wait_)); if (!filling && m) run("ppc-saver", gtk_switch_get_active(GTK_SWITCH(saver)) ? "matrix" : "off", m); }
static void look(void) { run("ppc-saver", "try", NULL); }
static void fill(void)	/* what is set now, into the window */
{
	char **w; int i;
	if (!win || running) return;
	filling = TRUE; if ((w = words("ppc-style")) && w[0] && w[1]) { for (i = 0; i < 3; i++) if (!strcmp(w[0], ids[i])) style = i; dark = !strcmp(w[1], "dark"); }
	g_strfreev(w); gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(card[style]), TRUE); gtk_switch_set_active(GTK_SWITCH(night), dark);
	w = words("ppc-evening"); gtk_switch_set_active(GTK_SWITCH(evening), w && w[0] && w[1]);
	if (w && w[0] && w[1]) { gtk_combo_box_set_active_id(GTK_COMBO_BOX(from), w[0]); gtk_combo_box_set_active_id(GTK_COMBO_BOX(to), w[1]); }
	g_strfreev(w); for (i = 0; i < 3; i++) gtk_widget_queue_draw(picture[i]);
	w = words("ppc-saver"); gtk_switch_set_active(GTK_SWITCH(saver), !w || !w[0] || strcmp(w[0], "off")); if (!w || !w[0] || !w[1] || !gtk_combo_box_set_active_id(GTK_COMBO_BOX(wait_), w[1])) gtk_combo_box_set_active_id(GTK_COMBO_BOX(wait_), "10"); g_strfreev(w); walls();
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
	gtk_label_set_text(GTK_LABEL(note), "Changing the look…"); walls(); for (i = 0; i < 3; i++) gtk_widget_queue_draw(picture[i]);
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
	gtk_window_set_title(GTK_WINDOW(win), "Appearance"); gtk_window_set_icon_name(GTK_WINDOW(win), "org.xfce.settings.appearance"); gtk_window_set_resizable(GTK_WINDOW(win), FALSE);
	g_object_set(gtk_settings_get_default(), "gtk-enable-animations", FALSE, NULL);	/* (else a switch counts only when it has finished sliding, and a change that ends meanwhile would undo the click; and it's lighter) */
	css = gtk_css_provider_new(); gtk_css_provider_load_from_path(css, DATA "/ppc-start.css", NULL); gtk_style_context_add_provider_for_screen(gtk_widget_get_screen(win), GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
	v = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0); gtk_style_context_add_class(gtk_widget_get_style_context(v), "body"); gtk_container_add(GTK_CONTAINER(win), v); gtk_box_pack_start(GTK_BOX(v), label("Style", "heading"), FALSE, FALSE, 0);
	h = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6); gtk_box_set_homogeneous(GTK_BOX(h), TRUE); gtk_box_pack_start(GTK_BOX(v), h, FALSE, FALSE, 0); filling = TRUE;
	for (i = 0; i < 3; i++) {
		card[i] = i ? gtk_radio_button_new_from_widget(GTK_RADIO_BUTTON(card[0])) : gtk_radio_button_new(NULL); gtk_toggle_button_set_mode(GTK_TOGGLE_BUTTON(card[i]), FALSE); gtk_style_context_add_class(gtk_widget_get_style_context(card[i]), "card");
		b = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6); picture[i] = gtk_drawing_area_new(); gtk_widget_set_size_request(picture[i], PW * K, PH * K); g_signal_connect(picture[i], "draw", G_CALLBACK(draw), GINT_TO_POINTER(i));
		gtk_box_pack_start(GTK_BOX(b), picture[i], FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(b), gtk_label_new(names[i]), FALSE, FALSE, 0); gtk_container_add(GTK_CONTAINER(card[i]), b);
		g_signal_connect(card[i], "toggled", G_CALLBACK(chosen), GINT_TO_POINTER(i)); gtk_box_pack_start(GTK_BOX(h), card[i], TRUE, TRUE, 0);
	}
	gtk_box_pack_start(GTK_BOX(v), label("Wallpaper", "heading"), FALSE, FALSE, 0); h = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6); gtk_box_set_homogeneous(GTK_BOX(h), TRUE); gtk_box_pack_start(GTK_BOX(v), h, FALSE, FALSE, 0);
	for (i = 0; i < 3; i++) {
		char *t = g_strdup_printf("Wallpaper %d", i + 1); wall[i] = i ? gtk_radio_button_new_from_widget(GTK_RADIO_BUTTON(wall[0])) : gtk_radio_button_new(NULL); gtk_toggle_button_set_mode(GTK_TOGGLE_BUTTON(wall[i]), FALSE); gtk_style_context_add_class(gtk_widget_get_style_context(wall[i]), "card");
		small[i] = gtk_image_new(); gtk_widget_set_size_request(small[i], WW, WH); gtk_container_add(GTK_CONTAINER(wall[i]), small[i]); g_object_set(gtk_widget_get_accessible(wall[i]), "accessible-name", t, NULL); g_free(t); g_signal_connect(wall[i], "toggled", G_CALLBACK(hung), GINT_TO_POINTER(i)); gtk_widget_set_halign(wall[i], GTK_ALIGN_CENTER); gtk_box_pack_start(GTK_BOX(h), wall[i], TRUE, TRUE, 0);
	}
	gtk_box_pack_start(GTK_BOX(v), label("Light or dark", "heading"), FALSE, FALSE, 0); b = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0); gtk_style_context_add_class(gtk_widget_get_style_context(b), "lines"); gtk_box_pack_start(GTK_BOX(v), b, FALSE, FALSE, 0);
	night = gtk_switch_new(); g_signal_connect(night, "notify::active", G_CALLBACK(switched), NULL); gtk_box_pack_start(GTK_BOX(b), line("Dark", label("Windows, menus, programs and wallpaper", "dim"), night), FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(b), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 0);
	evening = gtk_switch_new(); from = clock_hours(16, 23, 19); to = clock_hours(4, 11, 7); g_signal_connect(evening, "notify::active", G_CALLBACK(hours), NULL); h = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
	gtk_box_pack_start(GTK_BOX(h), label("From", "dim"), FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(h), from, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(h), label("to", "dim"), FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(h), to, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(b), line("Dark in the evening", h, evening), FALSE, FALSE, 0); g_object_bind_property(evening, "active", from, "sensitive", G_BINDING_SYNC_CREATE); g_object_bind_property(evening, "active", to, "sensitive", G_BINDING_SYNC_CREATE);
	gtk_box_pack_start(GTK_BOX(v), label("When nobody uses the Mac", "heading"), FALSE, FALSE, 0); b = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0); gtk_style_context_add_class(gtk_widget_get_style_context(b), "lines"); gtk_box_pack_start(GTK_BOX(v), b, FALSE, FALSE, 0);
	saver = gtk_switch_new(); g_signal_connect(saver, "notify::active", G_CALLBACK(rest), NULL); wait_ = gtk_combo_box_text_new(); for (i = 0; i < 5; i++) { static const char *const m[5] = { "2", "5", "10", "15", "20" }; char *t = g_strdup_printf("%s minutes", m[i]); gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(wait_), m[i], t); g_free(t); } g_signal_connect(wait_, "changed", G_CALLBACK(rest), NULL);
	h = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8); { GtkWidget *t = gtk_button_new_with_label("Try"); g_signal_connect(t, "clicked", G_CALLBACK(look), NULL); gtk_box_pack_start(GTK_BOX(h), label("After", "dim"), FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(h), wait_, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(h), t, FALSE, FALSE, 0); }
	gtk_box_pack_start(GTK_BOX(b), line("Matrix screen saver", h, saver), FALSE, FALSE, 0);
	note = label("", "note"); gtk_box_pack_start(GTK_BOX(v), note, FALSE, FALSE, 0); filling = FALSE; fill();
	for (i = 0; i < 2; i++) if (!m[i]) { p = setting(i ? "ppc-evening" : "ppc-style"); f = g_file_new_for_path(p); if ((m[i] = g_file_monitor_file(f, G_FILE_MONITOR_NONE, NULL, NULL))) g_signal_connect(m[i], "changed", G_CALLBACK(outside), NULL); g_object_unref(f); g_free(p); }
	gtk_widget_show_all(v); { GdkRectangle r; GtkRequisition q; GdkDisplay *d = gdk_display_get_default(); GdkMonitor *o = gdk_display_get_primary_monitor(d); gdk_monitor_get_workarea(o ? o : gdk_display_get_monitor(d, 0), &r); gtk_widget_get_preferred_size(v, NULL, &q); if (style == 1) r.height -= 72;	/* (the dock, which the window manager doesn't count: ppc-style's margin) */
	gtk_window_move(GTK_WINDOW(win), r.x + MAX(0, (r.width - q.width) / 2), r.y + MAX(0, (r.height - q.height - 30) / 2)); }
	gtk_widget_show_all(win); gtk_widget_grab_focus(card[style]); gtk_window_present(GTK_WINDOW(win));
}
int main(int argc, char **argv)
{
	g_set_prgname("ppc-appearance"); app = G_APPLICATION(gtk_application_new("org.ppcmaclinux.Appearance", 0)); g_signal_connect(app, "activate", G_CALLBACK(activate), NULL); return g_application_run(app, 1, argv);
}
