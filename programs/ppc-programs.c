/* ppc-programs: the window "Get Programs": finds, installs, opens and removes programs. The list comes with the system (catalogue.py made it, for the very date of
 * Debian's packages that the system uses), so looking around works at once and without a network. What changes the system is done by ppc-programs-get. GPL-2.0-or-later. */
#include <gtk/gtk.h>
#include <gio/gdesktopappinfo.h>
#include <jxl/decode.h>
#include <string.h>
#include <stdlib.h>

#define STYLE "/usr/share/ppc-styles"
#define SHOWN 40	/* so many at a time: a thousand rows would keep a G4 busy for a while */
enum { PACKAGE, NAME, ABOUT, GROUP, FETCH, USE, START, ICON, SHOT, HOME, LICENCE, WORDS, TEXT, FIELDS };
typedef struct { char **f; char *seek_name, *seek_words, *seek_text; gboolean here, wanted; } Prog;	/* here: installed; wanted: chosen by the project */
typedef struct { Prog *p; gboolean remove; } Job;

static const struct { const char *id, *name, *icon; } groups[] = {
	{ "wanted", "Recommended", "starred-symbolic" }, { "all", "All programs", "view-app-grid-symbolic" }, { "internet", "Internet", "network-workgroup-symbolic" }, { "office", "Office", "x-office-document-symbolic" },
	{ "pictures", "Pictures", "image-x-generic-symbolic" }, { "sound", "Sound and film", "audio-x-generic-symbolic" }, { "games", "Games", "applications-games-symbolic" }, { "learning", "Learning and science", "accessories-dictionary-symbolic" },
	{ "making", "Programming", "utilities-terminal-symbolic" }, { "tools", "Tools", "applications-utilities-symbolic" }, { "here", "On this Mac", "computer-symbolic" } };
static GPtrArray *progs; static GHashTable *came; static char *media, *share; static const char *group = "wanted"; static int upto = SHOWN;
static GtkWidget *win, *search, *stack, *list, *many, *more, *detail, *where, *back, *side; static Prog *shown;
static GQueue jobs = G_QUEUE_INIT; static GSubprocess *running; static char *step, *trouble; static double part = -1; static Prog *trouble_with;
static GtkWidget *bar, *steps, *buttons, *note; static GCancellable *shot_stop;
static void fill(void); static void show_prog(Prog *p); static void refresh(void); static void next_job(void);

static void class(GtkWidget *w, const char *c) { if (c) gtk_style_context_add_class(gtk_widget_get_style_context(w), c); }
static GtkWidget *label(const char *text, const char *c) { GtkWidget *l = gtk_label_new(text); gtk_label_set_xalign(GTK_LABEL(l), 0); class(l, c); return l; }
static GtkWidget *box(GtkOrientation o, int gap, const char *c) { GtkWidget *b = gtk_box_new(o, gap); class(b, c); return b; }
static void put(GtkWidget *b, GtkWidget *w) { gtk_box_pack_start(GTK_BOX(b), w, FALSE, FALSE, 0); }
static void clear(GtkWidget *b) { GList *l = gtk_container_get_children(GTK_CONTAINER(b)), *i; for (i = l; i; i = i->next) gtk_widget_destroy(i->data); g_list_free(l); }

/* ---- The list ---- */
static void look_installed(void)	/* what dpkg says is there */
{
	char *t = NULL, *p, *e; GHashTable *in = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL); guint i;
	if (g_file_get_contents("/var/lib/dpkg/status", &t, NULL, NULL)) for (p = t; p && *p; p = e ? e + 2 : NULL) {
		e = strstr(p, "\n\n"); if (e) *e = 0;
		if (g_str_has_prefix(p, "Package: ")) { char *n = strchr(p, '\n'), *s = n ? strstr(p, "\nStatus: ") : NULL; if (s && g_str_has_prefix(s + 9, "install ok installed")) g_hash_table_add(in, g_strndup(p + 9, n - p - 9)); }
	}
	g_free(t); for (i = 0; i < progs->len; i++) { Prog *q = progs->pdata[i]; q->here = g_hash_table_contains(in, q->f[PACKAGE]); }
	g_hash_table_unref(in);
}
static GHashTable *lines(const char *path) { char *t = NULL, **l, **i; GHashTable *h = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL); if (g_file_get_contents(path, &t, NULL, NULL)) { for (i = l = g_strsplit(t, "\n", -1); *i; i++) { g_strstrip(*i); if (**i && **i != '#') g_hash_table_add(h, g_strdup(*i)); } g_strfreev(l); } g_free(t); return h; }
static gboolean load(void)
{
	char *path = g_build_filename(share, "programs", NULL), *t = NULL, **l, **i; GHashTable *w; gboolean ok = g_file_get_contents(path, &t, NULL, NULL); g_free(path); progs = g_ptr_array_new(); if (!ok) return FALSE;
	path = g_build_filename(share, "recommended", NULL); w = lines(path); g_free(path); came = lines("/usr/share/ppc/programs");
	for (i = l = g_strsplit(t, "\n", -1); *i; i++) {
		char **f; Prog *p; if (g_str_has_prefix(*i, "# media ")) { media = g_strdup(*i + 8); continue; }
		f = g_strsplit(*i, "\t", FIELDS); if (g_strv_length(f) != FIELDS) { g_strfreev(f); continue; }
		p = g_new0(Prog, 1); p->f = f; p->wanted = g_hash_table_contains(w, f[PACKAGE]); p->seek_name = g_utf8_casefold(f[NAME], -1);
		{ char *a = g_strjoin(" ", f[PACKAGE], f[ABOUT], f[WORDS], NULL); p->seek_words = g_utf8_casefold(a, -1); g_free(a); } p->seek_text = g_utf8_casefold(f[TEXT], -1); g_ptr_array_add(progs, p);
	}
	g_strfreev(l); g_free(t); g_hash_table_unref(w); look_installed(); return progs->len > 0;
}
static gboolean starts_word(const char *text, const char *w) { const char *p = text; while ((p = strstr(p, w))) { if (p == text || !g_ascii_isalnum(p[-1])) return TRUE; p++; } return FALSE; }
static int rank(Prog *p, char **words)	/* 0: not found; the more, the better. Every word has to be somewhere */
{
	int all = 0; for (; *words; words++) if (**words) { int n = !strcmp(p->seek_name, *words) ? 60 : g_str_has_prefix(p->seek_name, *words) ? 40 : starts_word(p->seek_name, *words) ? 30 : strstr(p->seek_name, *words) ? 20 : starts_word(p->seek_words, *words) ? 12 : strstr(p->seek_words, *words) ? 6 : starts_word(p->seek_text, *words) ? 3 : 0; if (!n) return 0; all += n; }
	return all + (p->wanted ? 2 : 0);
}
static cairo_surface_t *jxl(const char *file)	/* JPEG XL: the pictures on Debian's server are that, whatever their names end in. NULL if it isn't one */
{
	char *d = NULL; gsize n = 0; cairo_surface_t *a = NULL; JxlDecoder *k; JxlDecoderStatus s; JxlBasicInfo i; JxlPixelFormat f = { 4, JXL_TYPE_UINT8, JXL_NATIVE_ENDIAN, 0 }; gboolean ok = FALSE;
	if (!g_file_get_contents(file, &d, &n, NULL)) return NULL;
	if (JxlSignatureCheck((guint8 *)d, n) < JXL_SIG_CODESTREAM || !(k = JxlDecoderCreate(NULL))) { g_free(d); return NULL; }
	JxlDecoderSubscribeEvents(k, JXL_DEC_BASIC_INFO | JXL_DEC_FULL_IMAGE); JxlDecoderSetInput(k, (guint8 *)d, n); JxlDecoderCloseInput(k);
	while (!ok && ((s = JxlDecoderProcessInput(k)) == JXL_DEC_BASIC_INFO || s == JXL_DEC_NEED_IMAGE_OUT_BUFFER || s == JXL_DEC_FULL_IMAGE)) {
		if (s == JXL_DEC_FULL_IMAGE) ok = TRUE;
		else if (s == JXL_DEC_BASIC_INFO) { if (JxlDecoderGetBasicInfo(k, &i) || !i.xsize || !i.ysize || i.xsize > 4096 || i.ysize > 4096) break; a = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, i.xsize, i.ysize); if (cairo_surface_status(a)) break; }
		else if (!a || JxlDecoderSetImageOutBuffer(k, &f, cairo_image_surface_get_data(a), (gsize)i.ysize * i.xsize * 4)) break;
	}
	JxlDecoderDestroy(k); g_free(d); if (!ok) { if (a) cairo_surface_destroy(a); return NULL; }
	{ guint8 *p = cairo_image_surface_get_data(a), *e = p + (gsize)i.ysize * i.xsize * 4; for (; p < e; p += 4) { guint t = p[3], v = t << 24 | (p[0] * t / 255) << 16 | (p[1] * t / 255) << 8 | p[2] * t / 255; *(guint32 *)p = v; } }
	cairo_surface_mark_dirty(a); return a;
}
static cairo_surface_t *png(const char *file, int w, int h, gboolean grow)	/* scaled to fit. With cairo itself: newer GTK libraries start a helper program for each picture */
{
	cairo_surface_t *a = cairo_image_surface_create_from_png(file), *b; if (cairo_surface_status(a) && (b = jxl(file))) { cairo_surface_destroy(a); a = b; }
	int x, y; double z; cairo_t *c; if (cairo_surface_status(a) || !(x = cairo_image_surface_get_width(a)) || !(y = cairo_image_surface_get_height(a))) { cairo_surface_destroy(a); return NULL; }
	z = MIN((double)w / x, (double)h / y); if (z == 1 || (z > 1 && !grow)) return a;
	b = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, MAX(x * z, 1), MAX(y * z, 1)); c = cairo_create(b); cairo_scale(c, z, z); cairo_set_source_surface(c, a, 0, 0); cairo_pattern_set_filter(cairo_get_source(c), CAIRO_FILTER_GOOD); cairo_paint(c); cairo_destroy(c); cairo_surface_destroy(a); return b;
}
static GtkWidget *picture(Prog *p, int size)
{
	GtkWidget *i = NULL; if (*p->f[ICON]) { char *f = g_build_filename(share, "icons", p->f[ICON], NULL); cairo_surface_t *b = png(f, size, size, TRUE); g_free(f); if (b) { i = gtk_image_new_from_surface(b); cairo_surface_destroy(b); } }
	if (!i) { i = gtk_image_new_from_icon_name("application-x-executable", GTK_ICON_SIZE_DIALOG); gtk_image_set_pixel_size(GTK_IMAGE(i), size); }
	gtk_widget_set_size_request(i, size, size); return i;
}
static const char *state(Prog *p)
{
	GList *l; for (l = jobs.head; l; l = l->next) if (((Job *)l->data)->p == p) return l == jobs.head ? (((Job *)l->data)->remove ? "Removing" : "Installing") : "Waiting";
	return p->here ? "Installed" : NULL;
}
static void on_card(GtkButton *b, gpointer p) { show_prog(p); }
static GtkWidget *card(Prog *p)
{
	GtkWidget *b = gtk_button_new(), *h = box(GTK_ORIENTATION_HORIZONTAL, 12, NULL), *v = box(GTK_ORIENTATION_VERTICAL, 2, NULL), *n = label(p->f[NAME], "name"), *a = label(p->f[ABOUT], "dim"); const char *s = state(p);
	class(b, "card"); gtk_label_set_ellipsize(GTK_LABEL(n), PANGO_ELLIPSIZE_END); gtk_label_set_line_wrap(GTK_LABEL(a), TRUE); gtk_label_set_lines(GTK_LABEL(a), 2); gtk_label_set_ellipsize(GTK_LABEL(a), PANGO_ELLIPSIZE_END); gtk_label_set_width_chars(GTK_LABEL(a), 24); gtk_label_set_max_width_chars(GTK_LABEL(a), 34);
	put(v, n); put(v, a); if (s) { GtkWidget *l = label(s, "state"); put(v, l); } gtk_widget_set_valign(v, GTK_ALIGN_CENTER); put(h, picture(p, 48)); gtk_box_pack_start(GTK_BOX(h), v, TRUE, TRUE, 0);
	gtk_container_add(GTK_CONTAINER(b), h); g_signal_connect(b, "clicked", G_CALLBACK(on_card), p); return b;
}
typedef struct { Prog *p; int n; } Hit;
static int by_rank(gconstpointer a, gconstpointer b) { return ((const Hit *)b)->n - ((const Hit *)a)->n; }
static void fill(void)
{
	const char *q = gtk_entry_get_text(GTK_ENTRY(search)); char *c = g_utf8_casefold(q, -1), **w = g_strsplit_set(g_strstrip(c), " ", -1); gboolean seek = *c; GArray *hits = g_array_new(FALSE, FALSE, sizeof(Hit)); guint i; char *t;
	for (i = 0; i < progs->len; i++) {
		Prog *p = progs->pdata[i]; Hit h = { p, seek ? rank(p, w) : 1 };	/* a search looks through all groups */
		if (h.n && (seek || !strcmp(group, "all") || (!strcmp(group, "wanted") && p->wanted) || (!strcmp(group, "here") && p->here) || !strcmp(group, p->f[GROUP]))) g_array_append_val(hits, h);
	}
	if (seek) g_array_sort(hits, by_rank);
	clear(list); for (i = 0; i < hits->len && (int)i < upto; i++) gtk_container_add(GTK_CONTAINER(list), card(g_array_index(hits, Hit, i).p));
	t = seek ? g_strdup_printf(hits->len == 1 ? "%u program found" : "%u programs found", hits->len) : g_strdup_printf(hits->len == 1 ? "%u program" : "%u programs", hits->len); gtk_label_set_text(GTK_LABEL(many), t); g_free(t);
	gtk_widget_show_all(list); gtk_widget_set_visible(more, (int)hits->len > upto); g_array_unref(hits); g_strfreev(w); g_free(c);
}
static void to_top(GtkWidget *w) { GtkWidget *s = gtk_widget_get_ancestor(w, GTK_TYPE_SCROLLED_WINDOW); if (s) gtk_adjustment_set_value(gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(s)), 0); }
static void to_list(void) { if (shot_stop) { g_cancellable_cancel(shot_stop); g_clear_object(&shot_stop); } shown = NULL; bar = steps = buttons = note = NULL; clear(detail); gtk_widget_hide(back); gtk_stack_set_visible_child_name(GTK_STACK(stack), "list"); }
static void on_more(GtkButton *b, gpointer d) { upto += SHOWN; fill(); }
static void on_search(GtkSearchEntry *e, gpointer d) { upto = SHOWN; to_list(); fill(); to_top(list); }
static void on_group(GtkListBox *l, GtkListBoxRow *r, gpointer d)
{
	if (!r) return;
	group = groups[gtk_list_box_row_get_index(r)].id; upto = SHOWN;
	if (*gtk_entry_get_text(GTK_ENTRY(search))) gtk_entry_set_text(GTK_ENTRY(search), "");
	to_list(); fill(); to_top(list);
}
static void on_back(GtkButton *b, gpointer d) { to_list(); fill(); }

/* ---- One program ---- */
typedef struct { Prog *p; char *file; GtkWidget *to; } Shot;
static void draw_shot(Shot *s) { cairo_surface_t *b = png(s->file, 560, 420, FALSE); if (b) { gtk_image_set_from_surface(GTK_IMAGE(s->to), b); class(s->to, "shot"); gtk_widget_show(s->to); cairo_surface_destroy(b); } }
static void on_shot(GObject *o, GAsyncResult *r, gpointer d)
{
	Shot *s = d; GError *e = NULL; gboolean ok = g_subprocess_wait_check_finish(G_SUBPROCESS(o), r, &e);
	if (ok && shown == s->p) { char *part_file = g_strconcat(s->file, ".part", NULL); if (!rename(part_file, s->file)) draw_shot(s); g_free(part_file); }
	else if (!ok && g_error_matches(e, G_IO_ERROR, G_IO_ERROR_CANCELLED)) g_subprocess_force_exit(G_SUBPROCESS(o));
	g_clear_error(&e); g_free(s->file); g_object_unref(s->to); g_free(s);
}
static void get_shot(Prog *p, GtkWidget *to)	/* its picture, from Debian's server, once; without a network there is just none */
{
	char *sum, *dir, *url, *part_file; Shot *s; GSubprocess *c; if (!*p->f[SHOT] || !media) return;
	sum = g_compute_checksum_for_string(G_CHECKSUM_SHA1, p->f[SHOT], -1); dir = g_build_filename(g_get_user_cache_dir(), "ppc-programs", NULL); g_mkdir_with_parents(dir, 0700);
	s = g_new0(Shot, 1); s->p = p; s->file = g_strconcat(dir, "/", sum, NULL); s->to = g_object_ref(to); g_free(sum); g_free(dir);
	if (g_file_test(s->file, G_FILE_TEST_EXISTS)) { draw_shot(s); g_free(s->file); g_object_unref(s->to); g_free(s); return; }
	url = g_strconcat(media, "/", p->f[SHOT], NULL); part_file = g_strconcat(s->file, ".part", NULL); shot_stop = g_cancellable_new();
	c = g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_SILENCE | G_SUBPROCESS_FLAGS_STDERR_SILENCE, NULL, "curl", "-fsSL", "--proto", "=https", "-m", "40", "--max-filesize", "4000000", "-o", part_file, url, NULL);
	if (c) { g_subprocess_wait_check_async(c, shot_stop, on_shot, s); g_object_unref(c); } else { g_free(s->file); g_object_unref(s->to); g_free(s); } g_free(url); g_free(part_file);
}
static void open_prog(GtkButton *b, gpointer d)
{
	Prog *p = d; GDesktopAppInfo *a = g_desktop_app_info_new(p->f[START]); GError *e = NULL; GdkAppLaunchContext *c = gdk_display_get_app_launch_context(gtk_widget_get_display(win));
	if (!a || !g_app_info_launch(G_APP_INFO(a), NULL, G_APP_LAUNCH_CONTEXT(c), &e)) { g_free(trouble); trouble = g_strdup_printf("It couldn't be opened: %s", e ? e->message : "it has no entry in the menu."); trouble_with = p; g_clear_error(&e); refresh(); }
	g_clear_object(&a); g_object_unref(c);
}
static void change(Prog *p, gboolean remove) { Job *j = g_new0(Job, 1); j->p = p; j->remove = remove; if (trouble_with == p) { g_clear_pointer(&trouble, g_free); trouble_with = NULL; } g_queue_push_tail(&jobs, j); if (jobs.length == 1) next_job(); refresh(); }
static void on_install(GtkButton *b, gpointer p) { change(p, FALSE); }
static void on_remove(GtkButton *b, gpointer p) { change(p, TRUE); }
static void refresh(void)	/* the buttons, the bar and the note of the program that is shown */
{
	Prog *p = shown; const char *s; if (!p || !buttons) return; s = state(p); clear(buttons);
	if (p->here && (!s || !strcmp(s, "Installed"))) {
		GtkWidget *o = gtk_button_new_with_label("Open"); class(o, "suggested-action"); g_signal_connect(o, "clicked", G_CALLBACK(open_prog), p); put(buttons, o);
		if (!g_hash_table_contains(came, p->f[PACKAGE]) && !g_str_has_prefix(p->f[PACKAGE], "ppc-")) { GtkWidget *r = gtk_button_new_with_label("Remove"); g_signal_connect(r, "clicked", G_CALLBACK(on_remove), p); put(buttons, r); }
		else { GtkWidget *l = label("Came with the system", "dim"); put(buttons, l); }
	} else if (!s) { GtkWidget *i = gtk_button_new_with_label("Install"); class(i, "suggested-action"); g_signal_connect(i, "clicked", G_CALLBACK(on_install), p); put(buttons, i); }
	gtk_widget_show_all(buttons);
	{ gboolean first = jobs.head && ((Job *)jobs.head->data)->p == p, busy = s && strcmp(s, "Installed"); gtk_widget_set_visible(bar, busy); gtk_widget_set_visible(steps, busy); if (busy) { gtk_label_set_text(GTK_LABEL(steps), first ? step ? step : "One moment" : "Waits until the one before is done"); if (first && part >= 0) gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(bar), part); else gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(bar), 0); } }
	gtk_label_set_text(GTK_LABEL(note), trouble && trouble_with == p ? trouble : ""); gtk_widget_set_visible(note, trouble && trouble_with == p);
}
static GtkWidget *link_to(const char *uri, const char *text) { GtkWidget *l = gtk_label_new(NULL); char *m = g_markup_printf_escaped("<a href=\"%s\">%s</a>", uri, text); gtk_label_set_markup(GTK_LABEL(l), m); g_free(m); gtk_label_set_xalign(GTK_LABEL(l), 0); return l; }
static void show_prog(Prog *p)
{
	GtkWidget *h = box(GTK_ORIENTATION_HORIZONTAL, 16, NULL), *v = box(GTK_ORIENTATION_VERTICAL, 3, NULL), *l, *i; char **t, **q, *s; const char *home = p->f[HOME]; double size = g_ascii_strtod(p->f[FETCH], NULL);
	to_list(); shown = p; put(h, picture(p, 64)); l = label(p->f[NAME], "title"); gtk_label_set_line_wrap(GTK_LABEL(l), TRUE); put(v, l); l = label(p->f[ABOUT], NULL); gtk_label_set_line_wrap(GTK_LABEL(l), TRUE); put(v, l); gtk_widget_set_valign(v, GTK_ALIGN_CENTER); gtk_box_pack_start(GTK_BOX(h), v, TRUE, TRUE, 0); put(detail, h);
	buttons = box(GTK_ORIENTATION_HORIZONTAL, 8, "buttons"); put(detail, buttons); steps = label("", "dim"); put(detail, steps); bar = gtk_progress_bar_new(); put(detail, bar); note = label("", "trouble"); gtk_label_set_line_wrap(GTK_LABEL(note), TRUE); gtk_label_set_selectable(GTK_LABEL(note), TRUE); put(detail, note);
	i = gtk_image_new(); gtk_widget_set_no_show_all(i, TRUE); gtk_widget_set_halign(i, GTK_ALIGN_START); gtk_widget_set_margin_top(i, 10); put(detail, i);
	v = box(GTK_ORIENTATION_VERTICAL, 9, "text"); for (q = t = g_strsplit(p->f[TEXT], "\\n", -1); *q; q++) if (**q) { l = label(*q, NULL); gtk_label_set_line_wrap(GTK_LABEL(l), TRUE); gtk_label_set_max_width_chars(GTK_LABEL(l), 70); if (g_str_has_prefix(*q, "\342\200\242")) gtk_widget_set_margin_start(l, 12); put(v, l); } g_strfreev(t); put(detail, v);
	v = box(GTK_ORIENTATION_VERTICAL, 3, "facts");
	if (p->here && size == 0) s = g_strdup("On this Mac"); else if (size < 1) s = g_strdup_printf("To fetch: less than 1 MB. On the disk: about %s MB", p->f[USE]); else s = g_strdup_printf("To fetch: %.0f MB. On the disk: about %s MB", size, p->f[USE]); put(v, label(s, "dim")); g_free(s);
	if (*p->f[LICENCE] && strlen(p->f[LICENCE]) < 60) { s = g_strdup_printf("Licence: %s", p->f[LICENCE]); put(v, label(s, "dim")); g_free(s); } s = g_strdup_printf("Debian's package: %s", p->f[PACKAGE]); put(v, label(s, "dim")); g_free(s);
	if (g_str_has_prefix(home, "http")) put(v, link_to(home, "Its web page"));
	put(detail, v);
	gtk_widget_show_all(detail); refresh(); gtk_widget_show(back); gtk_stack_set_visible_child_name(GTK_STACK(stack), "one"); to_top(detail); get_shot(p, i);
}

/* ---- Installing and removing, one after the other ---- */
static void job_over(GObject *o, GAsyncResult *r, gpointer d)
{
	Job *j = g_queue_pop_head(&jobs); int status; g_subprocess_wait_finish(G_SUBPROCESS(o), r, NULL); status = g_subprocess_get_if_exited(G_SUBPROCESS(o)) ? g_subprocess_get_exit_status(G_SUBPROCESS(o)) : -1;
	if (status == 126 || status == 127) { g_free(trouble); trouble = g_strdup("Nothing was changed: it needs an administrator's password."); trouble_with = j->p; }
	else if (status && trouble_with != j->p) { g_free(trouble); trouble = g_strdup("Something went wrong. /var/log/ppc-programs.log says more."); trouble_with = j->p; }
	g_clear_object(&running); g_clear_pointer(&step, g_free); part = -1; look_installed();
	if (!status) { GNotification *n = g_notification_new(j->remove ? "Removed" : "Installed"); g_notification_set_body(n, j->p->f[NAME]); if (!win || !gtk_window_is_active(GTK_WINDOW(win))) g_application_send_notification(g_application_get_default(), NULL, n); g_object_unref(n); }
	g_free(j); if (jobs.length) next_job(); else g_application_release(g_application_get_default()); if (win) { if (shown) refresh(); else fill(); }
}
static void on_line(GObject *o, GAsyncResult *r, gpointer d)
{
	char *l = g_data_input_stream_read_line_finish(G_DATA_INPUT_STREAM(o), r, NULL, NULL), *n; if (!l) { g_object_unref(o); return; }
	if (g_str_has_prefix(l, "sorry ")) { g_free(trouble); trouble = g_strdup(l + 6); trouble_with = jobs.head ? ((Job *)jobs.head->data)->p : NULL; }
	else if ((n = strchr(l, ' '))) { double x = atoi(n + 1) / 100.0; *n = 0; g_free(step); step = !strcmp(l, "Lists") ? g_strdup("Fetching the list of packages. The first time, this takes some minutes") : !strcmp(l, "Looking") ? g_strdup("Checking what it needs") : g_strdup_printf("%s, %.0f %%", l, x * 100); part = !strcmp(l, "Fetching") ? x / 2 : !strcmp(l, "Installing") ? .5 + x / 2 : x; }
	g_free(l); if (win) refresh(); g_data_input_stream_read_line_async(G_DATA_INPUT_STREAM(o), 0, NULL, on_line, NULL);
}
static void next_job(void)
{
	Job *j = jobs.head->data; const char *tool = g_getenv("PPC_PROGRAMS_GET"); GError *e = NULL; if (jobs.length == 1 && !running) g_application_hold(g_application_get_default());	/* (goes on when the window is closed) */
	g_free(step); step = g_strdup("Waits for the password"); part = 0;
	running = tool ? g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_PIPE, &e, tool, j->remove ? "remove" : "install", j->p->f[PACKAGE], NULL) : g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_PIPE, &e, "pkexec", "/usr/libexec/ppc/programs-get", j->remove ? "remove" : "install", j->p->f[PACKAGE], NULL);
	if (!running) { g_free(trouble); trouble = g_strdup(e->message); trouble_with = j->p; g_clear_error(&e); while ((j = g_queue_pop_head(&jobs))) g_free(j); g_application_release(g_application_get_default()); refresh(); return; }
	g_data_input_stream_read_line_async(g_data_input_stream_new(g_subprocess_get_stdout_pipe(running)), 0, NULL, on_line, NULL); g_subprocess_wait_async(running, NULL, job_over, NULL);
}

/* ---- The window ---- */
static gboolean key(GtkWidget *w, GdkEventKey *e, gpointer d)
{
	if (e->keyval == GDK_KEY_Escape) { if (shown) on_back(NULL, NULL); else if (*gtk_entry_get_text(GTK_ENTRY(search))) gtk_entry_set_text(GTK_ENTRY(search), ""); else gtk_window_close(GTK_WINDOW(w)); return TRUE; }
	if ((e->state & GDK_CONTROL_MASK) && e->keyval == GDK_KEY_f) { gtk_widget_grab_focus(search); return TRUE; }
	if (!gtk_widget_has_focus(search) && gtk_search_entry_handle_event(GTK_SEARCH_ENTRY(search), (GdkEvent *)e)) { gtk_entry_grab_focus_without_selecting(GTK_ENTRY(search)); return TRUE; }	/* (typing anywhere is a search) */
	return FALSE;
}
static void on_synaptic(GtkButton *b, gpointer d) { GDesktopAppInfo *a = g_desktop_app_info_new("synaptic.desktop"); if (a) { g_app_info_launch(G_APP_INFO(a), NULL, NULL, NULL); g_object_unref(a); } }
static GtkWidget *scroll(GtkWidget *w) { GtkWidget *s = gtk_scrolled_window_new(NULL, NULL); gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(s), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC); gtk_container_add(GTK_CONTAINER(s), w); return s; }
static void make_window(GtkApplication *a)
{
	GtkWidget *h, *v, *top, *b; GtkCssProvider *css; guint i;
	win = gtk_application_window_new(a); g_signal_connect(win, "destroy", G_CALLBACK(gtk_widget_destroyed), &win); g_signal_connect(win, "key-press-event", G_CALLBACK(key), NULL); gtk_widget_set_name(win, "ppc-appearance"); class(win, "programs");
	gtk_window_set_title(GTK_WINDOW(win), "Get Programs"); gtk_window_set_icon_name(GTK_WINDOW(win), "ppc-programs"); gtk_window_set_position(GTK_WINDOW(win), GTK_WIN_POS_CENTER); { GdkRectangle r; gdk_monitor_get_workarea(gdk_display_get_monitor(gdk_display_get_default(), 0), &r); gtk_window_set_default_size(GTK_WINDOW(win), MIN(920, r.width - 40), MIN(640, r.height - 60)); }
	css = gtk_css_provider_new(); gtk_css_provider_load_from_path(css, STYLE "/ppc-start.css", NULL); gtk_style_context_add_provider_for_screen(gtk_widget_get_screen(win), GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
	css = gtk_css_provider_new(); gtk_css_provider_load_from_data(css, ".programs .side { background-color: alpha(@theme_fg_color, 0.04); border-right: 1px solid alpha(@theme_fg_color, 0.12); } .programs .side list { background: none; padding: 8px; } .programs .side row { padding: 7px 10px; border-radius: 6px; color: @theme_fg_color; } .programs .side row:selected { background-color: @theme_selected_bg_color; color: @theme_selected_fg_color; }"
		" .programs .name { font-weight: bold; } .programs .title { font-weight: bold; font-size: 165%; } .programs .state { color: #2a9d54; font-size: 92%; font-weight: bold; } .programs .trouble { color: #d8352a; } .programs flowboxchild { padding: 0; border-radius: 10px; } .programs flowboxchild:selected { background: none; } .programs .body { padding: 12px 16px; }"
		" .programs .buttons { margin-top: 8px; } .programs .buttons button { min-width: 84px; } .programs .shot { border: 1px solid alpha(@theme_fg_color, 0.2); } .programs .text { margin-top: 10px; } .programs .facts { margin-top: 12px; }", -1, NULL);
	gtk_style_context_add_provider_for_screen(gtk_widget_get_screen(win), GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
	h = box(GTK_ORIENTATION_HORIZONTAL, 0, NULL); gtk_container_add(GTK_CONTAINER(win), h); v = box(GTK_ORIENTATION_VERTICAL, 0, "side"); put(h, v); side = gtk_list_box_new(); gtk_widget_set_size_request(side, 200, -1); gtk_box_pack_start(GTK_BOX(v), scroll(side), TRUE, TRUE, 0);
	for (i = 0; i < G_N_ELEMENTS(groups); i++) { b = box(GTK_ORIENTATION_HORIZONTAL, 9, NULL); put(b, gtk_image_new_from_icon_name(groups[i].icon, GTK_ICON_SIZE_MENU)); put(b, label(groups[i].name, NULL)); gtk_container_add(GTK_CONTAINER(side), b); }
	b = gtk_button_new_with_label("Every package, with Synaptic"); gtk_button_set_relief(GTK_BUTTON(b), GTK_RELIEF_NONE); gtk_widget_set_tooltip_text(b, "Also what has no window of its own: programs for the terminal, fonts, parts of others"); g_object_set(b, "margin", 6, NULL); class(b, "dim"); g_signal_connect(b, "clicked", G_CALLBACK(on_synaptic), NULL); put(v, b);
	v = box(GTK_ORIENTATION_VERTICAL, 0, NULL); gtk_box_pack_start(GTK_BOX(h), v, TRUE, TRUE, 0); top = box(GTK_ORIENTATION_HORIZONTAL, 8, NULL); g_object_set(top, "margin", 10, NULL); put(v, top);
	back = gtk_button_new_from_icon_name("go-previous-symbolic", GTK_ICON_SIZE_BUTTON); gtk_widget_set_tooltip_text(back, "Back to the list"); gtk_widget_set_no_show_all(back, TRUE); gtk_widget_show(gtk_bin_get_child(GTK_BIN(back))); g_signal_connect(back, "clicked", G_CALLBACK(on_back), NULL); put(top, back);
	search = gtk_search_entry_new(); gtk_entry_set_placeholder_text(GTK_ENTRY(search), "Find a program: a name, or what it is for"); gtk_box_pack_start(GTK_BOX(top), search, TRUE, TRUE, 0);
	where = label("This system runs from the disc: what you install now is gone when the Mac is switched off.", "note"); gtk_label_set_line_wrap(GTK_LABEL(where), TRUE); g_object_set(where, "margin-start", 18, "margin-end", 18, NULL); put(v, where);
	stack = gtk_stack_new(); gtk_box_pack_start(GTK_BOX(v), stack, TRUE, TRUE, 0); b = box(GTK_ORIENTATION_VERTICAL, 6, "body"); many = label("", "dim"); put(b, many);
	list = gtk_flow_box_new(); gtk_flow_box_set_selection_mode(GTK_FLOW_BOX(list), GTK_SELECTION_NONE); gtk_flow_box_set_homogeneous(GTK_FLOW_BOX(list), TRUE); gtk_flow_box_set_min_children_per_line(GTK_FLOW_BOX(list), 1); gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(list), 3); gtk_flow_box_set_column_spacing(GTK_FLOW_BOX(list), 6); gtk_flow_box_set_row_spacing(GTK_FLOW_BOX(list), 4); gtk_widget_set_valign(list, GTK_ALIGN_START); put(b, list);
	more = gtk_button_new_with_label("Show more"); gtk_widget_set_halign(more, GTK_ALIGN_CENTER); g_signal_connect(more, "clicked", G_CALLBACK(on_more), NULL); put(b, more); gtk_stack_add_named(GTK_STACK(stack), scroll(b), "list");
	detail = box(GTK_ORIENTATION_VERTICAL, 6, "body"); gtk_stack_add_named(GTK_STACK(stack), scroll(detail), "one");
	gtk_widget_show_all(win); gtk_widget_set_visible(where, g_file_test("/run/live/lower", G_FILE_TEST_IS_DIR)); g_signal_connect(search, "search-changed", G_CALLBACK(on_search), NULL);
	{ GtkListBoxRow *first = gtk_list_box_get_row_at_index(GTK_LIST_BOX(side), 0); gtk_list_box_select_row(GTK_LIST_BOX(side), first); gtk_widget_grab_focus(GTK_WIDGET(first)); g_signal_connect(side, "row-selected", G_CALLBACK(on_group), NULL); on_group(GTK_LIST_BOX(side), first, NULL); }
}
static int command(GApplication *a, GApplicationCommandLine *c, gpointer d)	/* ppc-programs [PACKAGE] */
{
	int n; guint i; char **v = g_application_command_line_get_arguments(c, &n); if (!win) make_window(GTK_APPLICATION(a));
	if (!progs->len) gtk_label_set_text(GTK_LABEL(many), "The list of programs is missing (/usr/share/ppc-programs/programs).");
	if (n > 1) for (i = 0; i < progs->len; i++) if (!strcmp(((Prog *)progs->pdata[i])->f[PACKAGE], v[1])) { show_prog(progs->pdata[i]); break; }
	gtk_window_present(GTK_WINDOW(win)); g_strfreev(v); return 0;
}
static void startup(GApplication *a, gpointer d) { load(); }
int main(int argc, char **argv)
{
	GtkApplication *app; if (!(share = g_strdup(g_getenv("PPC_PROGRAMS")))) share = g_strdup("/usr/share/ppc-programs");
	g_set_prgname("ppc-programs"); app = gtk_application_new("org.ppcmaclinux.Programs", G_APPLICATION_HANDLES_COMMAND_LINE); g_signal_connect(app, "startup", G_CALLBACK(startup), NULL); g_signal_connect(app, "command-line", G_CALLBACK(command), NULL); return g_application_run(G_APPLICATION(app), argc, argv);
}
