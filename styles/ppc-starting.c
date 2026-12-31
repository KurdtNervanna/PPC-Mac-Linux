/* ppc-starting: the window "Starting Up": whether the Mac goes straight to the desktop, with which graphics it starts, and whether the start-up menu shows itself.
 * What is set comes from /usr/libexec/ppc/starting, which also sets it, as an administrator (pkexec). A switch goes back if that didn't happen.
 * ppc-starting --ask, from ppc-starting-ask.desktop at each login: a Mac that was installed without 3D has started with it, from the menu. Should it do so by itself
 * from now on? That is asked once; ~/.config/ppc-starting-asked is the note of it. GPL-2.0-or-later. */
#include <gtk/gtk.h>
#include <stdlib.h>
#include <string.h>

#define DATA "/usr/share/ppc-styles"
#define TOOL "/usr/libexec/ppc/starting"
static const char *MODES[] = { "auto", "2d", "safe" };
static GApplication *app; static GtkWidget *win, *straight, *menu, *note, *who, *how, *drawn, *with; static gboolean filling, running;

static GtkWidget *label(const char *text, const char *class) { GtkWidget *l = gtk_label_new(text); gtk_label_set_xalign(GTK_LABEL(l), 0); gtk_label_set_line_wrap(GTK_LABEL(l), TRUE); gtk_label_set_max_width_chars(GTK_LABEL(l), 52); if (class) gtk_style_context_add_class(gtk_widget_get_style_context(l), class); return l; }
static const char *tool(void) { const char *t = g_getenv("PPC_STARTING"); return t ? t : TOOL; }	/* (for tests) */
static void fill(const char *say)	/* what is set, into the window */
{
	const char *cmd[] = { tool(), "show", NULL }; char *o = NULL, *l, *m = NULL, *t; char name[80] = "off", state[16] = "none", first[8] = "", now[8] = ""; gboolean own, none; guint i; int at = -1;
	if (!win) return;
	g_spawn_sync(NULL, (char **)cmd, NULL, G_SPAWN_STDERR_TO_DEV_NULL, NULL, NULL, &o, NULL, NULL, NULL);
	if (o && (l = strstr(o, "login "))) sscanf(l, "login %79s", name);
	if (o && (l = strstr(o, "menu "))) sscanf(l, "menu %15s", state);
	if (o && (l = strstr(o, "graphics "))) sscanf(l, "graphics %7s", first);
	if (o && (l = strstr(o, "now "))) sscanf(l, "now %7s", now);
	for (i = 0; i < G_N_ELEMENTS(MODES); i++) if (!strcmp(first, MODES[i])) at = i;
	own = !strcmp(state, "own"); none = !strcmp(state, "none"); filling = TRUE;
	gtk_switch_set_active(GTK_SWITCH(straight), strcmp(name, "off") != 0); gtk_switch_set_active(GTK_SWITCH(menu), !strcmp(state, "shown") || own); gtk_combo_box_set_active(GTK_COMBO_BOX(drawn), at); filling = FALSE;
	gtk_widget_set_sensitive(straight, !running && !none); gtk_widget_set_sensitive(menu, !running && !own && !none); gtk_widget_set_sensitive(drawn, !running && !own && !none && at >= 0);
	t = strcmp(name, "off") && strcmp(name, g_get_user_name()) ? g_strdup_printf("At the moment it goes to the desktop of \"%s\".", name) : g_strdup("Without asking for the password. Whoever switches this Mac on can use it and see your files. Changes to the system still ask for it."); gtk_label_set_text(GTK_LABEL(who), t); g_free(t);
	gtk_label_set_text(GTK_LABEL(how), own ? "The menu was changed by hand, so this window leaves it alone." : "To choose another graphics mode, or the kernel before the last update. Without it, hold Shift as the Mac starts, and the menu comes.");
	gtk_label_set_text(GTK_LABEL(with), own ? "The menu was changed by hand, so this window leaves it alone." : at < 0 || !strcmp(first, now) ? "With 3D is right for nearly every Mac. The others are for a screen that stays dark or looks wrong." :
		!strcmp(first, "auto") ? "From the next start on. If the screen stays dark then, switch the Mac off and on again: the start-up menu comes by itself, with the other choices." : "From the next start on.");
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
	running = TRUE; gtk_widget_set_sensitive(straight, FALSE); gtk_widget_set_sensitive(menu, FALSE); gtk_widget_set_sensitive(drawn, FALSE); gtk_label_set_text(GTK_LABEL(note), "Waiting for the password…"); g_application_hold(app); g_subprocess_communicate_utf8_async(p, NULL, NULL, done, NULL); g_object_unref(p);
}
static void switched(GtkWidget *s, GParamSpec *p, gpointer d)
{
	gboolean on; int at; if (filling) return;
	if (s == drawn) { if ((at = gtk_combo_box_get_active(GTK_COMBO_BOX(s))) >= 0) change("graphics", MODES[at]); return; }
	on = gtk_switch_get_active(GTK_SWITCH(s)); if (s == straight) change("login", on ? g_get_user_name() : "off"); else change("menu", on ? "shown" : "hidden");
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
	straight = gtk_switch_new(); menu = gtk_switch_new(); who = label("", "dim"); how = label("", "dim"); with = label("", "dim"); filling = TRUE;
	drawn = gtk_combo_box_text_new(); gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(drawn), "With 3D"); gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(drawn), "Without 3D"); gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(drawn), "Safe graphics");
	gtk_box_pack_start(GTK_BOX(b), line("Go straight to my desktop", who, straight), FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(b), line("Graphics", with, drawn), FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(b), line("Show the start-up menu each time", how, menu), FALSE, FALSE, 0);
	note = label("", "note"); gtk_box_pack_start(GTK_BOX(v), note, FALSE, FALSE, 0); filling = FALSE; fill(NULL); gtk_widget_show_all(win); gtk_window_present(GTK_WINDOW(win));
}
static void answered(GObject *p, GAsyncResult *r, gpointer loop) { *(gboolean *)g_object_get_data(p, "well") = g_subprocess_wait_check_finish(G_SUBPROCESS(p), r, NULL); g_main_loop_quit(loop); }
static gboolean waited(gpointer loop) { g_main_loop_quit(loop); return FALSE; }
static int ask(int argc, char **argv)
{
	const char *cmd[] = { tool(), "offer", NULL }, *w = g_getenv("PPC_STARTING_WAIT"); char *asked = g_build_filename(g_get_user_config_dir(), "ppc-starting-asked", NULL); GMainLoop *loop; GtkWidget *q; GSubprocess *p; int code = 0, yes; gboolean well = FALSE;
	if (g_file_test(asked, G_FILE_TEST_EXISTS) || !g_spawn_sync(NULL, (char **)cmd, NULL, G_SPAWN_STDOUT_TO_DEV_NULL | G_SPAWN_STDERR_TO_DEV_NULL, NULL, NULL, NULL, NULL, &code, NULL) || code) return 0;
	if (!gtk_init_check(&argc, &argv)) return 0;
	loop = g_main_loop_new(NULL, FALSE); g_timeout_add_seconds(w ? atoi(w) : 40, waited, loop); g_main_loop_run(loop);	/* (until the desktop is there, and has stood for a while) */
	q = gtk_message_dialog_new(NULL, 0, GTK_MESSAGE_QUESTION, GTK_BUTTONS_NONE, "Start like this from now on?");
	gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(q), "This time the Mac started with 3D graphics, and it reached the desktop. By itself it still starts without them, as it did when Linux was installed.\n\nYou can change this at any time in Starting Up.");
	gtk_dialog_add_buttons(GTK_DIALOG(q), "Leave it", GTK_RESPONSE_NO, "Start like this", GTK_RESPONSE_YES, NULL); gtk_dialog_set_default_response(GTK_DIALOG(q), GTK_RESPONSE_YES);
	gtk_window_set_title(GTK_WINDOW(q), "Starting Up"); gtk_window_set_icon_name(GTK_WINDOW(q), "session-properties"); gtk_window_set_position(GTK_WINDOW(q), GTK_WIN_POS_CENTER);
	yes = gtk_dialog_run(GTK_DIALOG(q)); gtk_widget_destroy(q); while (gtk_events_pending()) gtk_main_iteration();
	if (yes == GTK_RESPONSE_YES && (p = g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_SILENCE, NULL, "pkexec", tool(), "graphics", "auto", NULL))) { g_object_set_data(G_OBJECT(p), "well", &well); g_subprocess_wait_check_async(p, NULL, answered, loop); g_main_loop_run(loop); g_object_unref(p); }
	/* closed without an answer, or no password: it comes again at the next such start */
	if (yes == GTK_RESPONSE_NO || well) { g_mkdir_with_parents(g_get_user_config_dir(), 0700); g_file_set_contents(asked, "", 0, NULL); }
	g_main_loop_unref(loop); g_free(asked); return 0;
}
int main(int argc, char **argv)
{
	GtkApplication *a; if (argc == 2 && !strcmp(argv[1], "--ask")) { g_set_prgname("ppc-starting"); return ask(argc, argv); }
	g_set_prgname("ppc-starting"); a = gtk_application_new("org.ppcmaclinux.Starting", 0); g_signal_connect(a, "activate", G_CALLBACK(activate), NULL); return g_application_run(G_APPLICATION(a), argc, argv);
}
