/* ppc-starting: the window "Starting Up": whether the Mac goes straight to the desktop, and whether the start-up menu shows itself. What is set comes from
 * /usr/libexec/ppc/starting, which also sets it, as an administrator (pkexec). A switch goes back if that didn't happen. GPL-2.0-or-later. */
#include <gtk/gtk.h>
#include <string.h>

#define DATA "/usr/share/ppc-styles"
#define TOOL "/usr/libexec/ppc/starting"
static GApplication *app; static GtkWidget *win, *straight, *menu, *note, *who, *how; static gboolean filling, running;

static GtkWidget *label(const char *text, const char *class) { GtkWidget *l = gtk_label_new(text); gtk_label_set_xalign(GTK_LABEL(l), 0); gtk_label_set_line_wrap(GTK_LABEL(l), TRUE); gtk_label_set_max_width_chars(GTK_LABEL(l), 52); if (class) gtk_style_context_add_class(gtk_widget_get_style_context(l), class); return l; }
static const char *tool(void) { const char *t = g_getenv("PPC_STARTING"); return t ? t : TOOL; }	/* (for tests) */
static void fill(const char *say)	/* what is set, into the window */
{
	const char *cmd[] = { tool(), "show", NULL }; char *o = NULL, *l, *m = NULL, *t; char name[80] = "off", state[16] = "none"; gboolean own, none;
	if (!win) return;
	g_spawn_sync(NULL, (char **)cmd, NULL, G_SPAWN_STDERR_TO_DEV_NULL, NULL, NULL, &o, NULL, NULL, NULL);
	if (o && (l = strstr(o, "login "))) sscanf(l, "login %79s", name);
	if (o && (l = strstr(o, "menu "))) sscanf(l, "menu %15s", state);
	own = !strcmp(state, "own"); none = !strcmp(state, "none"); filling = TRUE;
	gtk_switch_set_active(GTK_SWITCH(straight), strcmp(name, "off") != 0); gtk_switch_set_active(GTK_SWITCH(menu), !strcmp(state, "shown") || own); filling = FALSE;
	gtk_widget_set_sensitive(straight, !running && !none); gtk_widget_set_sensitive(menu, !running && !own && !none);
	t = strcmp(name, "off") && strcmp(name, g_get_user_name()) ? g_strdup_printf("At the moment it goes to the desktop of \"%s\".", name) : g_strdup("Without asking for the password. Whoever switches this Mac on can use it and see your files. Changes to the system still ask for it."); gtk_label_set_text(GTK_LABEL(who), t); g_free(t);
	gtk_label_set_text(GTK_LABEL(how), own ? "The menu was changed by hand, so this window leaves it alone." : "To choose another graphics mode, or the kernel before the last update. Without it, hold Shift as the Mac starts, and the menu comes.");
	if (none) m = g_strdup("This works on a Mac that Linux is installed on, not from the disc.");
	gtk_label_set_text(GTK_LABEL(note), say ? say : m ? m : ""); g_free(m); g_free(o);
}
static void done(GObject *p, GAsyncResult *r, gpointer d)
{
	GError *e = NULL; int code; char *err = NULL; const char *say = NULL; g_subprocess_communicate_utf8_finish(G_SUBPROCESS(p), r, NULL, &err, &e); code = e ? -1 : g_subprocess_get_if_exited(G_SUBPROCESS(p)) ? g_subprocess_get_exit_status(G_SUBPROCESS(p)) : -1;
	running = FALSE; if (code == 126 || code == 127) say = "Nothing was changed."; else if (code) say = "It couldn't be changed."; if (code > 0 && code < 126 && err) g_printerr("%s", err);
	fill(say); g_clear_error(&e); g_free(err); g_application_release(app);	/* (it is finished also when the window is closed meanwhile) */
}
static void change(const char *what, const char *to)
{
	GSubprocess *p; if (running) return;
	p = g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_SILENCE | G_SUBPROCESS_FLAGS_STDERR_PIPE, NULL, "pkexec", tool(), what, to, NULL);
	if (!p) { fill("It couldn't be changed: pkexec is missing."); return; }
	running = TRUE; gtk_widget_set_sensitive(straight, FALSE); gtk_widget_set_sensitive(menu, FALSE); gtk_label_set_text(GTK_LABEL(note), "Waiting for the password…"); g_application_hold(app); g_subprocess_communicate_utf8_async(p, NULL, NULL, done, NULL); g_object_unref(p);
}
static void switched(GtkSwitch *s, GParamSpec *p, gpointer d)
{
	gboolean on = gtk_switch_get_active(s); if (filling) return;
	if (GTK_WIDGET(s) == straight) change("login", on ? g_get_user_name() : "off"); else change("menu", on ? "shown" : "hidden");
}
static GtkWidget *line(const char *title, GtkWidget *below, GtkWidget *control)
{
	GtkWidget *h = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 18), *v = gtk_box_new(GTK_ORIENTATION_VERTICAL, 3), *l = label(title, NULL);
	gtk_style_context_add_class(gtk_widget_get_style_context(h), "line"); gtk_label_set_mnemonic_widget(GTK_LABEL(l), control); gtk_widget_set_valign(control, GTK_ALIGN_CENTER); gtk_widget_set_valign(v, GTK_ALIGN_CENTER); g_signal_connect(control, "notify::active", G_CALLBACK(switched), NULL);
	gtk_box_pack_start(GTK_BOX(v), l, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(v), below, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(h), v, TRUE, TRUE, 0); gtk_box_pack_end(GTK_BOX(h), control, FALSE, FALSE, 0); return h;
}
static gboolean key(GtkWidget *w, GdkEventKey *e, gpointer d) { if (e->keyval != GDK_KEY_Escape) return FALSE; gtk_window_close(GTK_WINDOW(w)); return TRUE; }
static void activate(GApplication *a, gpointer d)
{
	GtkWidget *v, *b, *l; GtkCssProvider *css;
	if (win) { gtk_window_present(GTK_WINDOW(win)); return; }
	app = a; win = gtk_application_window_new(GTK_APPLICATION(a)); g_signal_connect(win, "destroy", G_CALLBACK(gtk_widget_destroyed), &win); g_signal_connect(win, "key-press-event", G_CALLBACK(key), NULL); gtk_widget_set_name(win, "ppc-appearance");
	gtk_window_set_title(GTK_WINDOW(win), "Starting Up"); gtk_window_set_icon_name(GTK_WINDOW(win), "session-properties"); gtk_window_set_position(GTK_WINDOW(win), GTK_WIN_POS_CENTER); gtk_window_set_resizable(GTK_WINDOW(win), FALSE);
	css = gtk_css_provider_new(); gtk_css_provider_load_from_path(css, DATA "/ppc-start.css", NULL); gtk_style_context_add_provider_for_screen(gtk_widget_get_screen(win), GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
	v = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0); gtk_style_context_add_class(gtk_widget_get_style_context(v), "body"); gtk_container_add(GTK_CONTAINER(win), v); gtk_widget_set_size_request(v, 500, -1);
	l = label("When this Mac is switched on", "heading"); gtk_box_pack_start(GTK_BOX(v), l, FALSE, FALSE, 0); b = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0); gtk_style_context_add_class(gtk_widget_get_style_context(b), "lines"); gtk_box_pack_start(GTK_BOX(v), b, FALSE, FALSE, 0);
	straight = gtk_switch_new(); menu = gtk_switch_new(); who = label("", "dim"); how = label("", "dim"); filling = TRUE;
	gtk_box_pack_start(GTK_BOX(b), line("Go straight to my desktop", who, straight), FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(b), line("Show the start-up menu each time", how, menu), FALSE, FALSE, 0);
	note = label("", "note"); gtk_box_pack_start(GTK_BOX(v), note, FALSE, FALSE, 0); filling = FALSE; fill(NULL); gtk_widget_show_all(win); gtk_window_present(GTK_WINDOW(win));
}
int main(int argc, char **argv)
{
	GtkApplication *a; g_set_prgname("ppc-starting"); a = gtk_application_new("org.ppcmaclinux.Starting", 0); g_signal_connect(a, "activate", G_CALLBACK(activate), NULL); return g_application_run(G_APPLICATION(a), argc, argv);
}
