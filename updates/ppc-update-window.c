/* ppc-update-window: the window "Update This Mac". On top is the start-up picture in small: this Mac's letters, G3, G4 or G5, fill with colour as the update goes on.
 * It only asks and shows; the work is done by ppc-update (--look or --yes, with --report: its lines are described there), with an administrator's rights from pkexec
 * (org.ppcmaclinux.update.policy). Closing the window doesn't stop an update that has begun. PPC_UPDATE=PROGRAM uses another one in ppc-update's place, for trying the
 * window without a Mac; PPC_ANIMATE=0|1 stops or forces what moves, which is otherwise left out where drawing is slow.   GPL-2.0-or-later. */
#include <gtk/gtk.h>
#include <gio/gio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define DATA "/usr/share/ppc-styles"
#include "../styles/letters.h"

enum { LOOK, NEWS, WORK, DONE, SORRY, HALF, PAGES };	/* HALF: something was left half done. It looks like SORRY */
enum { WIDTH = 640, HEIGHT = 520, TALL = 268, LOW = 104, BH = 124, SMALL = 46 };	/* the window, the picture on top on most pages and on NEWS, its letters there */
#define WIDE(h) ((int)((h) * 44 / 24. + .999))
static const char *names[PAGES] = { "look", "news", "work", "done", "sorry", "sorry" };

static GtkWidget *win, *stage, *stack, *back, *next, *foot, *seeking, *news_title, *news_sub, *list, *percent, *doing, *tip, *done_title, *done_sub, *sorry_title, *sorry_text, *sorry_log;
static int page = -1, asked; static gboolean slow = TRUE; static char gen[3] = "g4"; static const char *tool;
static GSubprocess *running; static gboolean installing, fetched, lacks, offline; static char *last, *why, *fetch, *note, *version; static GPtrArray *items, *debian, *gone, *files; static GtkWidget *want;	/* files: what this Mac's hardware needs and isn't free software; it comes only if the tick beside it stays */
static const char *ended(void) { return lacks ? "One file is still missing" : offline ? "The file is installed" : "This Mac is up to date"; }	/* (without a network nobody knows whether it is up to date) */
static void show(int p); static void start(gboolean install);

static void class(GtkWidget *w, const char *c) { if (c) gtk_style_context_add_class(gtk_widget_get_style_context(w), c); }
static GtkWidget *box(GtkOrientation o, int gap, const char *c) { GtkWidget *b = gtk_box_new(o, gap); class(b, c); return b; }
static GtkWidget *label(const char *text, const char *c, double x, int chars)	/* CHARS: wrapped at about so many */
{
	GtkWidget *l = gtk_label_new(text); gtk_label_set_xalign(GTK_LABEL(l), x); class(l, c);
	if (chars) { gtk_label_set_line_wrap(GTK_LABEL(l), TRUE); gtk_label_set_max_width_chars(GTK_LABEL(l), chars); if (x == .5) gtk_label_set_justify(GTK_LABEL(l), GTK_JUSTIFY_CENTER); }
	return l;
}
static void put(GtkWidget *b, GtkWidget *w, int space) { gtk_widget_set_margin_top(w, space); gtk_box_pack_start(GTK_BOX(b), w, FALSE, FALSE, 0); }
static void say(GtkWidget *l, const char *text) { gtk_label_set_text(GTK_LABEL(l), text ? text : ""); }
static void set(char **s, const char *to) { char *n = g_strdup(to); g_free(*s); *s = n; }

/* ---- The picture on top ---- */
enum { FILL, GLOW, SHINE, MOVING };	/* how much of the letters is full, their light, and a gleam that passes over them */
static struct { double now, from, to; gint64 since; int ms; } v[MOVING];
static guint ticker, pulse, preparing, hop; static cairo_surface_t *ground[2], *big, *little, *halo; static int wide[2];	/* ground: the tall one, the low one */
static GdkRectangle letters(int w, int h) { gboolean s = h < TALL; int b = s ? SMALL : BH; GdkRectangle r = { (w - WIDE(b)) / 2, (h - b) / 2 - (s ? 1 : 3), WIDE(b), b }; return r; }
static void changed(int i)	/* only what has changed is drawn again */
{
	int w = gtk_widget_get_allocated_width(stage), h = gtk_widget_get_allocated_height(stage), m = i == SHINE ? 1 : BH * .3 + 2; GdkRectangle r = letters(w, h);
	gtk_widget_queue_draw_area(stage, r.x - m, r.y - m, r.width + 2 * m, r.height + 2 * m); if (i == FILL) gtk_widget_queue_draw_area(stage, 0, h - 4, w, 4);
}
static gboolean tick(gpointer d)
{
	gint64 t = g_get_monotonic_time(); int i; gboolean more = FALSE;
	for (i = 0; i < MOVING; i++) if (v[i].ms) {
		double k = (t - v[i].since) / 1000. / v[i].ms; if (k >= 1) { v[i].now = v[i].to; v[i].ms = 0; } else { if (i != SHINE) k = k < .5 ? 4 * k * k * k : 1 - pow(2 - 2 * k, 3) / 2; v[i].now = v[i].from + (v[i].to - v[i].from) * k; more = TRUE; }
		changed(i);
	}
	if (!more) ticker = 0;
	return more;
}
static void go(int i, double to, int ms)
{
	if (slow || !gtk_widget_get_mapped(win)) ms = 0;
	v[i].from = v[i].now; v[i].to = to; v[i].since = g_get_monotonic_time(); v[i].ms = ms; if (!ms) { v[i].now = to; changed(i); } else if (!ticker) ticker = g_timeout_add(33, tick, NULL);
}
static void gleam(void) { if (!slow) { v[SHINE].now = 0; go(SHINE, 1, 1300); } }
static gboolean waits(void) { return page == LOOK || (page == WORK && v[FILL].to == 0); }	/* nothing to measure yet: the gleam passes over the grey letters */
static gboolean on_pulse(gpointer d)	/* on a slow Mac only a piece of the line at the bottom wanders */
{
	if (!waits()) { pulse = 0; return FALSE; }
	if (gtk_widget_get_mapped(win)) { hop++; if (slow) changed(FILL); else gleam(); }
	return TRUE;
}
static gboolean prepare(gpointer d)	/* the picture's lights, once the window is there: that takes an old Mac a moment */
{
	int W = gtk_widget_get_allocated_width(stage), i = gtk_widget_get_allocated_height(stage) < TALL, H; GdkWindow *g = gtk_widget_get_window(stage); const char *a = g_getenv("PPC_ANIMATE"); clock_t t = clock(); cairo_surface_t *m;
	if (ground[i] && wide[i] == W) i = !i;
	if (!g || (ground[i] && wide[i] == W)) { preparing = 0; return FALSE; }
	H = i ? LOW : TALL; if (ground[i]) cairo_surface_destroy(ground[i]); m = make_ground(W, H, 4 / 3.); t = clock() - t; ground[i] = on_server(g, m, CAIRO_CONTENT_COLOR); wide[i] = W;
	if (!big) { slow = a ? !atoi(a) : (gint64)t * 1000000 / CLOCKS_PER_SEC > 350000. * W * H / (1024 * 768); m = mark(gen, BH); halo = make_halo(g, m, WIDE(BH), BH, 4); big = on_server(g, m, CAIRO_CONTENT_COLOR_ALPHA); little = on_server(g, mark(gen, SMALL), CAIRO_CONTENT_COLOR_ALPHA); }	/* (slow: as the installer decides it) */
	gtk_widget_queue_draw(stage); return TRUE;
}
static gboolean draw(GtkWidget *w, cairo_t *c, gpointer d)
{
	int W = gtk_widget_get_allocated_width(w), H = gtk_widget_get_allocated_height(w), i = H < TALL; GdkRectangle r = letters(W, H); double x = v[FILL].now * W, from = 0; cairo_pattern_t *p;
	if (ground[i] && wide[i] == W) { cairo_set_source_surface(c, ground[i], 0, 0); cairo_paint(c); }
	else { p = cairo_pattern_create_linear(0, 0, 0, H); cairo_pattern_add_color_stop_rgb(p, 0, .102, .114, .141); cairo_pattern_add_color_stop_rgb(p, 1, .035, .039, .051); cairo_set_source(c, p); cairo_paint(c); cairo_pattern_destroy(p); if (!preparing) preparing = g_idle_add_full(G_PRIORITY_LOW, prepare, NULL, NULL); }
	if (big) { cairo_save(c); cairo_translate(c, r.x, r.y); paint_letters(c, i ? little : big, r.width, r.height, v[FILL].now, i ? NULL : halo, v[GLOW].now, v[SHINE].ms ? v[SHINE].now : -1, waits(), i ? .4 : .7); cairo_restore(c); }
	cairo_set_source_rgba(c, 1, 1, 1, .08); cairo_rectangle(c, x, H - 4, W - x, 4); cairo_fill(c); if (slow && waits()) { from = hop % 5 * W / 5.; x = W / 5.; }
	p = ramp(0, W, 1); cairo_set_source(c, p); cairo_rectangle(c, from, H - 4, x, 4); cairo_fill(c); cairo_pattern_destroy(p);
	return FALSE;
}

/* ---- What is new ---- */
static const struct { const char *name, *icon; } icons[] = {
	{ "ppc-update", "system-software-update" }, { "ppc-base", "preferences-system" }, { "ppc-graphics", "video-display" }, { "ppc-firmware", "network-wireless" }, { "ppc-styles", "org.xfce.settings.appearance" }, { "ppc-icons", "image-x-generic" },
	{ "ppc-webkit", "applications-internet" }, { "ppc-web", "ppc-web" }, { "ppc-programs", "ppc-programs" }, { "ppc-benchmark", "ppc-bench" }, { "ppc-kernel-", "computer" } };
static gboolean on_seen(gpointer l) { GtkWidget *r = gtk_widget_get_ancestor(l, GTK_TYPE_SCROLLED_WINDOW), *h = gtk_widget_get_parent(gtk_widget_get_parent(l)); GtkAllocation a; if (r) { gtk_widget_get_allocation(h, &a); gtk_adjustment_set_value(gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(r)), a.y); } g_object_unref(l); return FALSE; }
static void on_all(GtkToggleButton *b, gpointer l) { gboolean on = gtk_toggle_button_get_active(b); gtk_label_set_lines(GTK_LABEL(l), on ? -1 : 1); gtk_label_set_ellipsize(GTK_LABEL(l), on ? PANGO_ELLIPSIZE_NONE : PANGO_ELLIPSIZE_END); gtk_button_set_label(GTK_BUTTON(b), on ? "Fewer" : "Show all"); if (on) g_timeout_add(60, on_seen, g_object_ref(l)); }
static GtkWidget *row(const char *icon, const char *text, const char *more, GPtrArray *names)	/* MORE: a second line; NAMES: one that can be opened */
{
	GtkWidget *h = box(GTK_ORIENTATION_HORIZONTAL, 13, "line"), *t = box(GTK_ORIENTATION_VERTICAL, 1, NULL), *i, *l; const char *n[] = { icon, "package-x-generic", NULL }; char *s = g_strdup(text); GIcon *g = g_themed_icon_new_from_names((char **)n, -1); GList *k;
	if ((k = gtk_container_get_children(GTK_CONTAINER(list)))) gtk_box_pack_start(GTK_BOX(list), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 0);
	g_list_free(k);
	i = gtk_image_new_from_gicon(g, GTK_ICON_SIZE_DND); gtk_image_set_pixel_size(GTK_IMAGE(i), 32); g_object_unref(g); gtk_box_pack_start(GTK_BOX(h), i, FALSE, FALSE, 0); *s = g_ascii_toupper(*s); put(t, label(s, NULL, 0, 60), 0); g_free(s); gtk_widget_set_valign(t, GTK_ALIGN_CENTER); gtk_box_pack_start(GTK_BOX(h), t, TRUE, TRUE, 0);
	if (more) { l = label(more, "dim", 0, 60); gtk_label_set_selectable(GTK_LABEL(l), FALSE); put(t, l, 0); }
	if (names) {
		g_ptr_array_add(names, NULL); s = g_strjoinv(", ", (char **)names->pdata); g_ptr_array_remove_index(names, names->len - 1); l = label(s, "dim", 0, 60); gtk_label_set_line_wrap_mode(GTK_LABEL(l), PANGO_WRAP_WORD_CHAR); gtk_label_set_lines(GTK_LABEL(l), 1); gtk_label_set_ellipsize(GTK_LABEL(l), PANGO_ELLIPSIZE_END); put(t, l, 0);
		if (strlen(s) > 60) { i = gtk_toggle_button_new_with_label("Show all"); class(i, "small"); gtk_widget_set_valign(i, GTK_ALIGN_CENTER); g_signal_connect(i, "toggled", G_CALLBACK(on_all), l); gtk_box_pack_end(GTK_BOX(h), i, FALSE, FALSE, 0); } g_free(s);
	}
	gtk_box_pack_start(GTK_BOX(list), h, FALSE, FALSE, 0); return h;
}
static gboolean alone(void) { return files->len && !items->len && !debian->len && !gone->len; }	/* nothing is new, but a file is missing */
static void fill_news(void)
{
	GList *l = gtk_container_get_children(GTK_CONTAINER(list)), *k; guint i, j; char *s; GtkWidget *h; want = NULL; for (k = l; k; k = k->next) gtk_widget_destroy(k->data); g_list_free(l);
	for (i = 0; i < items->len; i += 2) { const char *n = items->pdata[i], *icon = NULL; for (j = 0; j < G_N_ELEMENTS(icons); j++) if (g_str_has_suffix(icons[j].name, "-") ? g_str_has_prefix(n, icons[j].name) : !strcmp(n, icons[j].name)) icon = icons[j].icon; row(icon ? icon : "package-x-generic", items->pdata[i + 1], NULL, NULL); }
	for (i = 0; i < files->len; i += 2) {	/* first the tick, then what it is about: one for all of them, as a Mac hardly needs two */
		h = row("network-wireless", files->pdata[i], files->pdata[i + 1], NULL); if (alone() || want) continue;
		want = gtk_check_button_new_with_label("Get it too"); gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(want), TRUE); gtk_widget_set_valign(want, GTK_ALIGN_CENTER); gtk_box_pack_end(GTK_BOX(h), want, FALSE, FALSE, 0);
	}
	say(news_title, alone() ? "This Mac needs one more file" : "There is something new for this Mac");
	if (debian->len) { s = debian->len == 1 ? g_strdup("a program from Debian") : g_strdup_printf("%u programs from Debian", debian->len); row("system-software-install", s, NULL, debian); g_free(s); }
	if (gone->len) { s = gone->len == 1 ? g_strdup("not needed any more, and removed") : g_strdup_printf("%u that aren't needed any more, and are removed", gone->len); row("user-trash", s, NULL, gone); g_free(s); }
	s = fetch ? g_strdup_printf("To fetch: %s.%s%s", fetch, note ? " " : "", note ? note : "") : g_strdup(note ? note : ""); say(news_sub, s); g_free(s); gtk_widget_show_all(list);
}

/* ---- The tips: those of the installer (its file "tips" says how they are marked) that fit an installed Mac, in a new order each time ---- */
static GPtrArray *tips; static guint tip_at, tipper;
static gboolean next_tip(gpointer d)
{
	if (page != WORK) { tipper = 0; return FALSE; }
	if (!tips) {
		char *t = NULL, **l, **i; guint n; tips = g_ptr_array_new();
		if (g_file_get_contents(DATA "/tips", &t, NULL, NULL)) for (i = l = g_strsplit(t, "\n", -1); *i; i++) { char *w = g_strstrip(*i); if (!*w || *w == '#' || g_str_has_prefix(w, "first:") || g_str_has_prefix(w, "beside:")) continue; if (w[0] == 'G' && g_ascii_isdigit(w[1]) && w[2] == ':') { if (w[1] != gen[1]) continue; w = g_strchug(w + 3); } g_ptr_array_add(tips, g_strdup(w)); }
		g_free(t); for (n = tips->len; n > 1; n--) { guint o = g_random_int_range(0, n); gpointer x = tips->pdata[n - 1]; tips->pdata[n - 1] = tips->pdata[o]; tips->pdata[o] = x; }
	}
	if (tips->len) { say(tip, tips->pdata[tip_at++ % tips->len]); if (d) gleam(); }
	return TRUE;
}

/* ---- ppc-update, and what it says ---- */
static void progress(double part) { char *s = g_strdup_printf("%.0f%%", part * 100); say(percent, s); g_free(s); go(FILL, part, 700); }
static void heard(char *l)
{
	char *n = strchr(l, ' '); if (n) *n++ = 0; else n = l + strlen(l);
	if (!strcmp(l, "step")) {
		if (installing) say(doing, !strcmp(n, "Finishing") ? "Finishing what was begun" : !strcmp(n, "Tidying") ? "Tidying up" : !strcmp(n, "Files") ? "Getting this Mac's file" : "Getting ready"); else say(seeking, !strcmp(n, "Checking") ? "Checking what is new" : "Looking for updates");
		if (installing && strcmp(n, "Tidying")) { fetched = FALSE; say(percent, ""); if (v[FILL].to > 0) go(FILL, 0, 300); if (!pulse) pulse = g_timeout_add(1500, on_pulse, NULL); }
	} else if (!strcmp(l, "Fetching")) { fetched = TRUE; say(doing, "Fetching"); progress(atoi(n) * .004); }	/* (installing takes longer than fetching) */
	else if (!strcmp(l, "Installing")) { say(doing, "Installing"); progress(fetched ? .4 + atoi(n) * .006 : atoi(n) * .01); }
	else if (!strcmp(l, "item")) { char *t = strchr(n, ' '); if (t) { *t++ = 0; g_ptr_array_add(items, g_strdup(n)); g_ptr_array_add(items, g_strdup(t)); } }
	else if (!strcmp(l, "debian")) g_ptr_array_add(debian, g_strdup(n)); else if (!strcmp(l, "gone")) g_ptr_array_add(gone, g_strdup(n)); else if (!strcmp(l, "fetch")) set(&fetch, n); else if (!strcmp(l, "note")) { char *t = note ? g_strconcat(note, " ", n, NULL) : g_strdup(n); g_free(note); note = t; }
	else if (!strcmp(l, "missing")) lacks = TRUE; else if (!strcmp(l, "offline")) offline = TRUE;
	else if (!strcmp(l, "file")) { char *t = strchr(n, ' '), *m = t ? strchr(t + 1, ' ') : NULL; if (m && (t = strchr(++m, '|'))) { *t++ = 0; g_ptr_array_add(files, g_strdup(m)); g_ptr_array_add(files, g_strdup(t)); } }	/* file airport fetch WHAT|MORE */
	else if (!strcmp(l, "version")) {	/* 0.6.1 20261223 */
		static const char *months[12] = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" }; char *d = strchr(n, ' '); int day = d ? atoi(d + 1) : 0, m = day / 100 % 100; if (d) *d = 0;
		g_free(version); version = !g_ascii_isdigit(*n) ? NULL : m >= 1 && m <= 12 ? g_strdup_printf("It has version %s, with Debian's programs of %d %s %d.", n, day % 100, months[m - 1], day / 10000) : g_strdup_printf("It has version %s.", n);
	} else if (!strcmp(l, "sorry")) { set(&why, n); set(&last, l); } else if (!strcmp(l, "done") || !strcmp(l, "current") || !strcmp(l, "new") || !strcmp(l, "half")) { if (*n) n[-1] = ' '; set(&last, l); }
}
static void tell(const char *title, const char *text) { GNotification *n = g_notification_new(title); g_notification_set_body(n, text); g_application_send_notification(g_application_get_default(), "update", n); g_object_unref(n); }
static void quit(void) { g_application_quit(g_application_get_default()); }
static void over(GObject *o, GAsyncResult *r, gpointer d)
{
	int s; gboolean hidden = !gtk_widget_get_visible(win); g_subprocess_wait_finish(G_SUBPROCESS(o), r, NULL); s = g_subprocess_get_if_exited(G_SUBPROCESS(o)) ? g_subprocess_get_exit_status(G_SUBPROCESS(o)) : -1; g_clear_object(&running);
	if (!last && (s == 126 || s == 127)) { if (hidden) { quit(); return; } if (installing) { set(&note, "Nothing was changed: it needs an administrator's password."); show(asked); return; } set(&why, "Looking for updates wasn't allowed. Is somebody else logged in at this Mac?"); }
	else if (!last) set(&why, installing ? "The update stopped before it had finished. Start it again to finish it." : "Looking for updates stopped before it had finished.");
	if (!last || !strcmp(last, "sorry")) { show(SORRY); if (hidden) tell("The update didn't work", why); }
	else if (!strcmp(last, "new") || !strcmp(last, "half")) { show(asked = *last == 'h' ? HALF : NEWS); return; }
	else { show(DONE); if (hidden) { tell(ended(), note ? note : strchr(last, ' ') ? "Restart it when it suits you." : "All of it is installed."); if (!strchr(last, ' ')) { quit(); return; } } }
	if (hidden) { gtk_window_set_focus_on_map(GTK_WINDOW(win), FALSE); gtk_widget_show(win); }	/* (there is something to read or to choose) */
}
static void on_line(GObject *o, GAsyncResult *r, gpointer d)
{
	char *l = g_data_input_stream_read_line_finish_utf8(G_DATA_INPUT_STREAM(o), r, NULL, NULL); if (!l) { g_object_unref(o); g_subprocess_wait_async(running, NULL, over, NULL); return; }	/* it has said everything */
	heard(l); g_free(l); g_data_input_stream_read_line_async(G_DATA_INPUT_STREAM(o), 0, NULL, on_line, NULL);
}
static void start(gboolean install)
{
	static gboolean with; const char *way = install ? "--yes" : "--look", *f; GError *e = NULL; if (running) return;
	if (page == NEWS) with = alone() || (want && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(want))); else if (page == HALF) with = FALSE;	/* (else it is tried again) */
	f = !install || with ? "--files" : NULL;
	installing = install; fetched = lacks = offline = FALSE; g_clear_pointer(&last, g_free); g_clear_pointer(&why, g_free); g_clear_pointer(&note, g_free); if (!install) { g_clear_pointer(&fetch, g_free); g_ptr_array_set_size(items, 0); g_ptr_array_set_size(debian, 0); g_ptr_array_set_size(gone, 0); g_ptr_array_set_size(files, 0); }
	running = tool ? g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_PIPE, &e, tool, way, "--report", f, NULL) : g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_PIPE, &e, "pkexec", "/usr/bin/ppc-update", way, "--report", f, NULL);
	if (!running) { set(&why, e->message); g_clear_error(&e); show(SORRY); return; }
	if (install) { say(percent, ""); say(doing, "Waiting for the password"); } else say(seeking, "Looking for updates");
	show(install ? WORK : LOOK); g_data_input_stream_read_line_async(g_data_input_stream_new(g_subprocess_get_stdout_pipe(running)), 0, NULL, on_line, NULL);
}

/* ---- From page to page ---- */
static void show(int p)
{
	gboolean was = page >= 0, restart = last && strchr(last, ' '), live = p == SORRY && !why; const char *b = NULL, *n = NULL; page = p; gtk_widget_set_size_request(stage, WIDTH, p == NEWS ? LOW : TALL);
	go(FILL, p == NEWS || p == DONE ? 1 : 0, p == DONE ? 700 : 0); go(GLOW, p == DONE ? .85 : .5, was ? 700 : 0);
	if (p == LOOK || p == WORK) { if (!pulse) { pulse = g_timeout_add(1500, on_pulse, NULL); if (was) gleam(); } }
	if (p == NEWS) { fill_news(); b = "Not now"; n = alone() ? "Get it" : "Update"; }
	if (p == HALF) { b = "Not now"; n = "Finish it"; say(sorry_title, "An update was interrupted"); say(sorry_text, "Something was left half done, by a power cut for example. Finishing it takes some minutes. Whatever else is new is installed with it."); say(sorry_log, note ? note : ""); gtk_widget_set_visible(sorry_log, note != NULL); }
	if (p == WORK && !tipper) { next_tip(NULL); tipper = g_timeout_add_seconds(11, next_tip, GINT_TO_POINTER(1)); }
	if (p == DONE) {
		gboolean now = !strcmp(last, "current") && !installing; char *s, *x; const char *t; say(done_title, ended()); gleam();
		x = g_str_has_suffix(last, " kernel") ? g_strdup("Restart it to use its new kernel. If it doesn't start, choose \342\200\234start with the kernel before the last update\342\200\235 in the start-up menu.") : restart ? g_strdup(alone() ? "" : "Restart it when it suits you: some of it is used from then on.") : g_strdup(now ? (version ? version : "There is nothing new at the moment.") : note ? "" : "All of it is installed.");
		t = note ? note : ""; s = g_strconcat(now ? x : t, *x && *t ? " " : "", now ? t : x, NULL); say(done_sub, s); g_free(s); g_free(x); if (restart) { b = "Later"; n = "Restart"; } else n = "Close";
	}
	if (p == SORRY) { say(sorry_title, live ? "Not on the disc" : "That didn't work"); say(sorry_text, live ? "This system runs from the disc, which can't be changed. Updates are for a Mac that it is installed on." : why); say(sorry_log, "All of what was done is written in /var/log/ppc-update.log."); gtk_widget_set_visible(sorry_log, !live && !strstr(why, "ppc-update.log")); if (live) n = "Close"; else { b = "Close"; n = "Try again"; } }
	gtk_widget_set_visible(back, b != NULL); gtk_widget_set_visible(next, n != NULL); if (b) gtk_button_set_label(GTK_BUTTON(back), b); if (n) { gtk_button_set_label(GTK_BUTTON(next), n); gtk_widget_grab_default(next); }
	gtk_widget_set_visible(news_sub, p == NEWS); gtk_widget_set_visible(foot, p != LOOK && p != WORK); gtk_stack_set_visible_child_name(GTK_STACK(stack), names[p]); if (n) gtk_widget_grab_focus(next);
}
static void on_next(GtkButton *b, gpointer d)
{
	if (page == NEWS || page == HALF) start(TRUE); else if (page == SORRY && why) start(installing);
	else if (page == DONE && last && strchr(last, ' ')) { if (tool || !g_spawn_command_line_async("xfce4-session-logout --reboot", NULL)) { if (!tool) g_spawn_command_line_async("systemctl reboot", NULL); } quit(); }	/* (so the open programs are asked first) */
	else quit();
}
static void on_back(GtkButton *b, gpointer d) { quit(); }
static gboolean closing(GtkWidget *w, GdkEvent *e, gpointer d) { if (page == WORK) gtk_widget_hide(win); else quit(); return TRUE; }	/* (an update goes on without it) */
static gboolean key(GtkWidget *w, GdkEventKey *e, gpointer d) { if (e->keyval == GDK_KEY_Escape) { closing(w, NULL, NULL); return TRUE; } return FALSE; }

static GtkWidget *middle(GtkWidget *b) { gtk_widget_set_valign(b, GTK_ALIGN_CENTER); return b; }
static void make_window(GtkApplication *a)
{
	GtkWidget *all, *b, *s, *p[PAGES]; GtkCssProvider *css; char *out = NULL; int i;
	if (g_spawn_command_line_sync("ppc-generation", &out, NULL, NULL, NULL) && out && strlen(out) >= 2) { gen[0] = out[0]; gen[1] = out[1]; } g_free(out); items = g_ptr_array_new_with_free_func(g_free); debian = g_ptr_array_new_with_free_func(g_free); gone = g_ptr_array_new_with_free_func(g_free); files = g_ptr_array_new_with_free_func(g_free);
	win = gtk_application_window_new(a); gtk_widget_set_name(win, "ppc-appearance"); class(win, "update"); gtk_window_set_title(GTK_WINDOW(win), "Update This Mac"); gtk_window_set_icon_name(GTK_WINDOW(win), "system-software-update"); gtk_window_set_position(GTK_WINDOW(win), GTK_WIN_POS_CENTER); gtk_window_set_resizable(GTK_WINDOW(win), FALSE);
	g_signal_connect(win, "delete-event", G_CALLBACK(closing), NULL); g_signal_connect(win, "key-press-event", G_CALLBACK(key), NULL);
	css = gtk_css_provider_new(); gtk_css_provider_load_from_path(css, DATA "/ppc-start.css", NULL); gtk_style_context_add_provider_for_screen(gtk_widget_get_screen(win), GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
	css = gtk_css_provider_new(); gtk_css_provider_load_from_data(css, ".update .title { font-weight: bold; font-size: 150%; } .update .count { font-weight: 300; font-size: 260%; } .update .head { font-weight: bold; font-size: 112%; } .update .page { padding: 12px 34px; } .update .news { padding: 14px 22px 0 22px; } .update .line { padding: 8px 14px; }"
		" .update .foot { padding: 12px 22px 18px 22px; } .update .foot button { min-width: 84px; } .update .tip { min-height: 42px; }", -1, NULL);
	gtk_style_context_add_provider_for_screen(gtk_widget_get_screen(win), GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
	all = box(GTK_ORIENTATION_VERTICAL, 0, NULL); gtk_widget_set_size_request(all, WIDTH, HEIGHT); gtk_container_add(GTK_CONTAINER(win), all); stage = gtk_drawing_area_new(); g_signal_connect(stage, "draw", G_CALLBACK(draw), NULL); gtk_box_pack_start(GTK_BOX(all), stage, FALSE, FALSE, 0);
	stack = gtk_stack_new(); gtk_stack_set_vhomogeneous(GTK_STACK(stack), FALSE); gtk_box_pack_start(GTK_BOX(all), stack, TRUE, TRUE, 0); for (i = 0; i < HALF; i++) p[i] = box(GTK_ORIENTATION_VERTICAL, 0, i == NEWS ? "news" : "page");
	put(p[LOOK], seeking = label("", "title", .5, 0), 0); put(p[LOOK], label("This takes a moment. Nothing is changed.", "dim", .5, 0), 8); middle(p[LOOK]);
	put(p[NEWS], news_title = label("", "title", 0, 0), 0); s = gtk_scrolled_window_new(NULL, NULL); gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(s), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC); class(s, "lines"); gtk_widget_set_margin_top(s, 12); list = box(GTK_ORIENTATION_VERTICAL, 0, NULL); gtk_container_add(GTK_CONTAINER(s), list); gtk_box_pack_start(GTK_BOX(p[NEWS]), s, TRUE, TRUE, 0);
	put(p[WORK], percent = label("", "count", .5, 0), 0); put(p[WORK], doing = label("", "head", .5, 0), 0); put(p[WORK], tip = label("", "tip", .5, 56), 16); put(p[WORK], label("You can go on working, and close this window. Please don't switch the Mac off.", "dim", .5, 0), 10); middle(p[WORK]);
	put(p[DONE], done_title = label("", "title", .5, 0), 0); put(p[DONE], done_sub = label("", NULL, .5, 56), 10); middle(p[DONE]);
	put(p[SORRY], sorry_title = label("", "title", .5, 0), 0); put(p[SORRY], sorry_text = label("", NULL, .5, 56), 10); gtk_label_set_selectable(GTK_LABEL(sorry_text), TRUE); gtk_widget_set_can_focus(sorry_text, FALSE); put(p[SORRY], sorry_log = label("", "dim", .5, 0), 10); middle(p[SORRY]);
	for (i = 0; i < HALF; i++) gtk_stack_add_named(GTK_STACK(stack), p[i], names[i]);
	foot = box(GTK_ORIENTATION_HORIZONTAL, 10, "foot"); gtk_box_pack_end(GTK_BOX(all), foot, FALSE, FALSE, 0); news_sub = label("", "dim", 0, 44); gtk_box_pack_start(GTK_BOX(foot), news_sub, TRUE, TRUE, 0);
	next = gtk_button_new_with_label(""); class(next, "suggested-action"); gtk_widget_set_can_default(next, TRUE); g_signal_connect(next, "clicked", G_CALLBACK(on_next), NULL); back = gtk_button_new_with_label(""); g_signal_connect(back, "clicked", G_CALLBACK(on_back), NULL); b = box(GTK_ORIENTATION_HORIZONTAL, 10, NULL); gtk_box_pack_start(GTK_BOX(b), back, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(b), next, FALSE, FALSE, 0); gtk_box_pack_end(GTK_BOX(foot), b, FALSE, FALSE, 0);
	gtk_widget_show_all(all);
}
static void activate(GtkApplication *a, gpointer d)	/* started, or started once more while it is there */
{
	if (!win) { make_window(a); if (!tool && g_file_test("/run/live/lower", G_FILE_TEST_IS_DIR)) show(SORRY); else start(FALSE); }
	gtk_window_set_focus_on_map(GTK_WINDOW(win), TRUE); gtk_window_present(GTK_WINDOW(win));
}
int main(int argc, char **argv)
{
	GtkApplication *a; tool = g_getenv("PPC_UPDATE"); g_set_prgname("ppc-update-window"); a = gtk_application_new("org.ppcmaclinux.Update", G_APPLICATION_DEFAULT_FLAGS); g_signal_connect(a, "activate", G_CALLBACK(activate), NULL); return g_application_run(G_APPLICATION(a), argc, argv);
}
