/* ppc-energy: the window "Energy and Temperatures": how fast the processor may run, how warm this Mac is, and its fans. All of it comes from the service
 * ppc-cooling (system/cooling.c), which writes /run/ppc-cooling/state and reads the wish in /run/ppc-cooling/speed. GPL-2.0-or-later. */
#include <gtk/gtk.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define DATA "/usr/share/ppc-styles"
static const char *const ids[3] = { "automatic", "highest", "reduced" }, *const names[3] = { "Automatic", "Highest", "Reduced" };
static const char *const about[3] = { "Slow while there is little to do, full speed as soon as there is work", "Always full speed: warmer, louder, and a battery is empty sooner", "Always the lowest speed: coolest and quietest" };
static GtkWidget *win, *way[3], *now, *note, *lists[2], *heads[2]; static const char *dir; static gboolean filling; static char *shown;

static GtkWidget *label(const char *text, const char *class, float x) { GtkWidget *l = gtk_label_new(text); gtk_label_set_xalign(GTK_LABEL(l), x); if (class) gtk_style_context_add_class(gtk_widget_get_style_context(l), class); return l; }
static GtkWidget *box(GtkOrientation o, int gap, const char *class) { GtkWidget *b = gtk_box_new(o, gap); if (class) gtk_style_context_add_class(gtk_widget_get_style_context(b), class); return b; }
static void clear(GtkWidget *b) { GList *l = gtk_container_get_children(GTK_CONTAINER(b)), *i; for (i = l; i; i = i->next) gtk_widget_destroy(i->data); g_list_free(l); }
static void put(GtkWidget *b, GtkWidget *w) { gtk_box_pack_start(GTK_BOX(b), w, FALSE, FALSE, 0); }

static GtkWidget *row(const char *name, const char *more, double part, const char *value)	/* a sensor or a fan; part: how much of the way from cool to its limit */
{
	GtkWidget *h = box(GTK_ORIENTATION_HORIZONTAL, 14, "line"), *v = box(GTK_ORIENTATION_VERTICAL, 3, NULL), *l = label(value, NULL, 1);
	put(v, label(name, NULL, 0)); if (more) put(v, label(more, "dim", 0));
	if (part >= 0) { GtkWidget *b = gtk_level_bar_new_for_interval(0, 1); gtk_level_bar_set_value(GTK_LEVEL_BAR(b), CLAMP(part, 0, 1)); gtk_level_bar_remove_offset_value(GTK_LEVEL_BAR(b), NULL); gtk_level_bar_add_offset_value(GTK_LEVEL_BAR(b), "cool", .88); gtk_level_bar_add_offset_value(GTK_LEVEL_BAR(b), "warm", .999); gtk_level_bar_add_offset_value(GTK_LEVEL_BAR(b), "hot", 1); gtk_widget_set_size_request(b, 130, 6); gtk_widget_set_valign(b, GTK_ALIGN_CENTER); gtk_box_pack_end(GTK_BOX(h), l, FALSE, FALSE, 0); gtk_box_pack_end(GTK_BOX(h), b, FALSE, FALSE, 0); }
	else gtk_box_pack_end(GTK_BOX(h), l, FALSE, FALSE, 0);
	gtk_label_set_width_chars(GTK_LABEL(l), 9); gtk_widget_set_valign(v, GTK_ALIGN_CENTER); gtk_box_pack_start(GTK_BOX(h), v, TRUE, TRUE, 0); return h;
}
static gboolean fill(gpointer d)
{
	char *p = g_build_filename(dir, "state", NULL), *t = NULL, **l, **i, *s; int n, temps = 0, fans = 0, level = 0; gboolean speeds = FALSE;
	if (!win) return FALSE;
	if (!g_file_get_contents(p, &t, NULL, NULL)) t = g_strdup("word The service ppc-cooling isn't running, so there is nothing to show.\n");
	g_free(p); if (shown && !strcmp(shown, t)) { g_free(t); return TRUE; }
	g_free(shown); shown = t; clear(lists[0]); clear(lists[1]); gtk_label_set_text(GTK_LABEL(note), "");
	for (i = l = g_strsplit(t, "\n", -1); *i; i++) {
		if (g_str_has_prefix(*i, "speed ")) { filling = TRUE; for (n = 0; n < 3; n++) if (!strcmp(*i + 6, ids[n])) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(way[n]), TRUE); filling = FALSE; }
		else if (g_str_has_prefix(*i, "level ")) level = atoi(*i + 6);
		else if (g_str_has_prefix(*i, "mhz ")) { char **w = g_strsplit(*i + 4, " ", -1); if (g_strv_length(w) == 3) { speeds = TRUE; s = g_strdup_printf(level ? "Now at %s MHz, to cool down. It can do %s." : "Now at %s of %s MHz", w[0], w[2]); gtk_label_set_text(GTK_LABEL(now), s); g_free(s); } g_strfreev(w); }
		else if (g_str_has_prefix(*i, "temp ")) {
			char **w = g_strsplit(*i + 5, "|", -1);
			if (g_strv_length(w) == 5) {
				double t = g_ascii_strtod(w[1], NULL), warm = g_ascii_strtod(w[3], NULL); char *v = g_strdup_printf("%.0f \302\260C", t), *m = warm ? g_strdup_printf("highest %.0f, slows down at %.0f", g_ascii_strtod(w[2], NULL), warm) : g_strdup_printf("highest %.0f", g_ascii_strtod(w[2], NULL));
				put(lists[0], row(w[0], m, warm ? (t - 20) / (warm - 20) : -1, v)); g_free(v); g_free(m); temps++;
			}
			g_strfreev(w);
		} else if (g_str_has_prefix(*i, "fan ")) { char **w = g_strsplit(*i + 4, "|", -1); if (g_strv_length(w) == 2) { put(lists[1], row(w[0], NULL, -1, w[1])); fans++; } g_strfreev(w); }
		else if (g_str_has_prefix(*i, "word ")) gtk_label_set_text(GTK_LABEL(note), *i + 5);
	}
	g_strfreev(l); if (!speeds) gtk_label_set_text(GTK_LABEL(now), "Linux can't change this Mac's speed."); for (n = 0; n < 3; n++) gtk_widget_set_sensitive(way[n], speeds);
	if (!temps) put(lists[0], row("This Mac has no sensor that Linux can read", *gtk_label_get_text(GTK_LABEL(note)) ? NULL : "It looks after its fans itself", -1, ""));
	gtk_widget_show_all(lists[0]); gtk_widget_show_all(lists[1]); gtk_widget_set_visible(heads[1], fans); gtk_widget_set_visible(lists[1], fans); gtk_widget_set_visible(note, *gtk_label_get_text(GTK_LABEL(note))); return TRUE;
}
static void chosen(GtkToggleButton *b, gpointer d)
{
	char *p; FILE *f; if (filling || !gtk_toggle_button_get_active(b)) return;
	p = g_build_filename(dir, "speed", NULL); if ((f = fopen(p, "r+"))) { if (ftruncate(fileno(f), 0)) { } fprintf(f, "%s\n", ids[GPOINTER_TO_INT(d)]); fclose(f); } g_free(p);
}
static gboolean key(GtkWidget *w, GdkEventKey *e, gpointer d) { if (e->keyval != GDK_KEY_Escape) return FALSE; gtk_window_close(GTK_WINDOW(w)); return TRUE; }
static void activate(GApplication *a, gpointer d)
{
	GtkWidget *v, *b, *s; GtkCssProvider *css; int i; static const char *const titles[2] = { "Temperatures", "Fans" };
	if (win) { gtk_window_present(GTK_WINDOW(win)); return; }
	win = gtk_application_window_new(GTK_APPLICATION(a)); g_signal_connect(win, "destroy", G_CALLBACK(gtk_widget_destroyed), &win); g_signal_connect(win, "key-press-event", G_CALLBACK(key), NULL); gtk_widget_set_name(win, "ppc-appearance");
	gtk_window_set_title(GTK_WINDOW(win), "Energy and Temperatures"); gtk_window_set_icon_name(GTK_WINDOW(win), "org.xfce.powermanager"); gtk_window_set_position(GTK_WINDOW(win), GTK_WIN_POS_CENTER); gtk_window_set_default_size(GTK_WINDOW(win), 520, 600);
	css = gtk_css_provider_new(); gtk_css_provider_load_from_path(css, DATA "/ppc-start.css", NULL); gtk_style_context_add_provider_for_screen(gtk_widget_get_screen(win), GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
	css = gtk_css_provider_new(); gtk_css_provider_load_from_data(css, "levelbar block.filled.cool { background: #3584e4; border-color: #3584e4; } levelbar block.filled.warm { background: #e8912d; border-color: #e8912d; } levelbar block.filled.hot { background: #d8352a; border-color: #d8352a; }", -1, NULL);
	gtk_style_context_add_provider_for_screen(gtk_widget_get_screen(win), GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
	s = gtk_scrolled_window_new(NULL, NULL); gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(s), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC); gtk_container_add(GTK_CONTAINER(win), s); v = box(GTK_ORIENTATION_VERTICAL, 0, "body"); gtk_container_add(GTK_CONTAINER(s), v);
	note = label("", "note", 0); gtk_label_set_line_wrap(GTK_LABEL(note), TRUE); gtk_label_set_max_width_chars(GTK_LABEL(note), 60); put(v, note);
	put(v, label("Speed of the processor", "heading", 0)); b = box(GTK_ORIENTATION_VERTICAL, 0, "lines"); put(v, b); filling = TRUE;
	for (i = 0; i < 3; i++) {
		GtkWidget *h = box(GTK_ORIENTATION_VERTICAL, 3, NULL), *l = box(GTK_ORIENTATION_HORIZONTAL, 0, "line"); put(h, label(names[i], NULL, 0)); put(h, label(about[i], "dim", 0));
		way[i] = i ? gtk_radio_button_new_from_widget(GTK_RADIO_BUTTON(way[0])) : gtk_radio_button_new(NULL); gtk_container_add(GTK_CONTAINER(way[i]), h); g_signal_connect(way[i], "toggled", G_CALLBACK(chosen), GINT_TO_POINTER(i)); put(l, way[i]); put(b, l);
	}
	filling = FALSE; now = label("", "dim", 0); gtk_widget_set_margin_top(now, 6); put(v, now);
	for (i = 0; i < 2; i++) { heads[i] = label(titles[i], "heading", 0); put(v, heads[i]); lists[i] = box(GTK_ORIENTATION_VERTICAL, 0, "lines"); put(v, lists[i]); }
	gtk_widget_show_all(win); fill(NULL); g_timeout_add_seconds(2, fill, NULL); gtk_window_present(GTK_WINDOW(win));
}
int main(int argc, char **argv)
{
	GtkApplication *app; if (!(dir = g_getenv("PPC_COOLING"))) dir = "/run/ppc-cooling";
	g_set_prgname("ppc-energy"); app = gtk_application_new("org.ppcmaclinux.Energy", 0); g_signal_connect(app, "activate", G_CALLBACK(activate), NULL); return g_application_run(G_APPLICATION(app), argc, argv);
}
