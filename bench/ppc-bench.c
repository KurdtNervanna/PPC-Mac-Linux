/* ppc-bench: the window "Benchmark": how fast is this Mac? It starts ppc-bench-run, which measures, makes points from its numbers (100 is what stands in "reference"), and sends
 * them to the table of all Macs, if the person there wants it: only what the window shows, and only when "Send" is pressed. The file "address" says where to; without it, there
 * is no sending.
 *	ppc-bench		the window
 *	ppc-bench --text	the same in the terminal	--result	only what would be sent
 * PPC_BENCH=PROGRAM uses another one in ppc-bench-run's place, and PPC_BENCH_DATA=FOLDER other lists, for trying the window.   GPL-2.0-or-later. */
#include <gtk/gtk.h>
#include <gio/gio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/utsname.h>
#include <unistd.h>
#define DATA "/usr/share/ppc-styles"
#include "../styles/letters.h"
#define EDITION 1	/* goes up when the tests change: scores of different editions aren't compared */

enum { NAME, GROUP, TITLE, UNIT, ABOUT, FIELDS };
typedef struct { char **f; double value, base; char *skipped, *wrong; } Test;
enum { CPU, ALL, MEMORY, TWO, THREE, GROUPS };
static const char *const group_id[GROUPS] = { "cpu", "all", "memory", "2d", "3d" }, *const group_name[GROUPS] = { "Processor", "All processors", "Memory", "Windows and letters", "3D graphics" };
static GPtrArray *tests; static char *share, *address, *base_mac = NULL, *mac_id, *mac_name, *cpu, *card, *renderer, *screen_size, *result; static int processors = 1, mhz, megabytes; static gboolean emulated, slowed; static GString *troubles; static double points[GROUPS], total;

/* ---- The tests, and the Mac with 100 points ---- */
static Test *find(const char *name) { guint i; for (i = 0; i < tests->len; i++) { Test *t = tests->pdata[i]; if (!strcmp(t->f[NAME], name)) return t; } return NULL; }
static char *contents(const char *path) { char *t = NULL; g_file_get_contents(path, &t, NULL, NULL); return t; }
static char *tidy(char *s) { char *p; if (s) { for (p = s; *p; p++) if ((guchar)*p < 32 || *p == 127) *p = ' '; g_strstrip(s); } return s; }
static gboolean load(void)
{
	char *p = g_build_filename(share, "tests", NULL), *t = contents(p), **l, **i; g_free(p); tests = g_ptr_array_new(); troubles = g_string_new(""); if (!t) return FALSE;
	for (i = l = g_strsplit(t, "\n", -1); *i; i++) { char **f = g_strsplit(*i, "\t", FIELDS); if (**i != '#' && g_strv_length(f) == FIELDS) { Test *n = g_new0(Test, 1); n->f = f; g_ptr_array_add(tests, n); } else g_strfreev(f); } g_strfreev(l); g_free(t);
	p = g_build_filename(share, "reference", NULL); t = contents(p); g_free(p); for (i = l = g_strsplit(t ? t : "", "\n", -1); *i; i++) { char *v = strchr(*i, ' '); Test *n; if (**i == '#' || !v) continue; *v++ = 0; if (!strcmp(*i, "mac")) base_mac = g_strdup(v); else if ((n = find(*i))) n->base = g_ascii_strtod(v, NULL); } g_strfreev(l); g_free(t);
	p = g_build_filename(share, "address", NULL); address = tidy(contents(p)); g_free(p); if (address && !g_str_has_prefix(address, "https://") && !g_getenv("PPC_BENCH_DATA")) g_clear_pointer(&address, g_free);
	return tests->len > 0 && base_mac;
}
static double score(Test *t)	/* (nothing for a wrong result, however fast it came) */
{ return t->value > 0 && t->base > 0 && !t->wrong ? 100 * t->value / t->base : 0; }
static void add_up(void)	/* geometric means: twice as fast counts the same in each of them */
{
	int g, n = 0; double all = 0; for (g = 0; g < GROUPS; g++) { double sum = 0; int k = 0; guint i; for (i = 0; i < tests->len; i++) { Test *t = tests->pdata[i]; if (!strcmp(t->f[GROUP], group_id[g]) && score(t) > 0) { sum += log(score(t)); k++; } } points[g] = k ? exp(sum / k) : 0; if (k) { all += log(points[g]); n++; } }
	total = n == GROUPS ? exp(all / n) : 0;	/* (without 3D, say, a total would mean something else) */
}

/* ---- This Mac ---- */
static char *after(const char *text, const char *key) { const char *p = text ? strstr(text, key) : NULL, *e; if (!p) return NULL; p += strlen(key); while (*p == ' ' || *p == '\t' || *p == ':') p++; e = strchrnul(p, '\n'); return tidy(g_strndup(p, e - p)); }
static char *line_of(const char *path) { return tidy(contents(path)); }
static void look_at_mac(void)
{
	char *t, *s, **l, **i; GDir *d; const char *n; mac_id = line_of("/proc/device-tree/model"); if (!mac_id) mac_id = g_strdup("unknown");
	s = g_getenv("PPC_BENCH_DATA") ? g_build_filename(share, "models.txt", NULL) : g_strdup("/usr/share/ppc/models.txt"); t = contents(s); g_free(s); for (i = l = g_strsplit(t ? t : "", "\n", -1); *i; i++) { char **f = g_strsplit(*i, "|", 4); if (g_strv_length(f) == 4 && !strcmp(f[0], mac_id) && !mac_name) mac_name = *f[3] ? g_strdup_printf("%s (%s)", f[2], f[3]) : g_strdup(f[2]); g_strfreev(f); } g_strfreev(l); g_free(t); if (!mac_name) mac_name = g_strdup(mac_id);
	t = contents("/proc/cpuinfo"); cpu = after(t, "cpu\t"); if (!cpu) cpu = g_strdup("unknown"); if ((s = strstr(cpu, ", altivec"))) *s = 0; s = after(t, "clock"); mhz = s ? g_ascii_strtod(s, NULL) + .5 : 0; g_free(s); g_free(t); processors = sysconf(_SC_NPROCESSORS_ONLN);
	if ((s = line_of("/sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_max_freq"))) { mhz = (atoi(s) + 500) / 1000; g_free(s); }	/* (in kHz) */
	t = contents("/proc/meminfo"); s = after(t, "MemTotal"); megabytes = s ? atoi(s) / 1024 : 0; g_free(s); g_free(t); t = contents("/run/ppc-cooling/state"); s = after(t, "speed "); slowed = s && !g_str_has_prefix(s, "automatic") && !g_str_has_prefix(s, "full"); g_free(s); g_free(t);
	if ((d = g_dir_open("/sys/bus/pci/devices", 0, NULL))) { while ((n = g_dir_read_name(d))) { char *f[4], *w[4] = { "class", "vendor", "device", "subsystem_vendor" }; int k; for (k = 0; k < 4; k++) { char *p = g_build_filename("/sys/bus/pci/devices", n, w[k], NULL); f[k] = line_of(p); g_free(p); if (!f[k]) f[k] = g_strdup(""); }
		if (!strcmp(f[1], "0x1234") || !strcmp(f[3], "0x1af4")) emulated = TRUE; if (g_str_has_prefix(f[0], "0x03") && !card && strlen(f[1]) == 6 && strlen(f[2]) == 6) card = g_strdup_printf("%s:%s", f[1] + 2, f[2] + 2); for (k = 0; k < 4; k++) g_free(f[k]); } g_dir_close(d); }
	if (!card) card = g_strdup("unknown");
}
static char *system_version(void) { char *t = contents("/var/lib/dpkg/status"), *p = t ? strstr(t, "Package: ppc-base\n") : NULL, *e = p ? strstr(p, "\n\n") : NULL, *v; if (e) *e = 0; v = after(p, "\nVersion"); g_free(t); return v ? v : g_strdup("unknown"); }

/* ---- What is sent: these lines and nothing else ---- */
static void write_result(void)
{
	GString *s = g_string_new(NULL); struct utsname u; char *v = system_version(), *c, n[G_ASCII_DTOSTR_BUF_SIZE]; guint i; uname(&u);
	g_string_append_printf(s, "PPC-Mac-Linux benchmark %d\nmac %s\ncpu %s\nprocessors %d\nmhz %d\nram %d\ngraphics %s\nrenderer %s\nscreen %s\nsystem %s\nkernel %s\n", EDITION, mac_id, cpu, processors, mhz, megabytes, card, renderer ? renderer : "none", screen_size ? screen_size : "none", v, u.release); if (emulated) g_string_append(s, "emulator yes\n"); if (slowed) g_string_append(s, "slowed yes\n");
	for (i = 0; i < tests->len; i++) { Test *t = tests->pdata[i]; if (t->value > 0) g_string_append_printf(s, "%s %s%s\n", t->f[NAME], g_ascii_formatd(n, sizeof n, t->value < 1 ? "%.5f" : t->value < 100 ? "%.3f" : "%.1f", t->value), t->wrong ? " wrong" : ""); }
	c = g_compute_checksum_for_string(G_CHECKSUM_SHA256, s->str, s->len); g_string_append_printf(s, "check %.8s", c); g_free(c); g_free(v); g_free(result); result = g_string_free(s, FALSE);	/* (against a slip while copying; it can't keep anybody from cheating) */
}

/* ---- What ppc-bench-run says. Returns the test that begins ---- */
static Test *heard(char *l, gboolean *finished)
{
	char *n, *v; Test *t; if (!strcmp(g_strchomp(l), "end")) *finished = TRUE; if (!(n = strchr(l, ' '))) return NULL; *n++ = 0; v = strchr(n, ' '); if (v) *v++ = 0; else v = n + strlen(n); tidy(v);
	if (!strcmp(l, "info")) { if (!strcmp(n, "renderer")) { g_free(renderer); renderer = g_strdup(v); } else if (!strcmp(n, "screen")) { g_free(screen_size); screen_size = g_strdup(v); } return NULL; }
	if (!strcmp(l, "broke")) { g_string_append_printf(troubles, "%s%s: %s.", troubles->len ? " " : "", !strcmp(n, "cpu") ? "The processor's tests" : !strcmp(n, "draw") ? "The tests of windows and letters" : "The 3D tests", v); return NULL; }
	if (!(t = find(n))) return NULL;
	if (!strcmp(l, "got")) t->value = g_ascii_strtod(v, NULL); else if (!strcmp(l, "skip")) { g_free(t->skipped); t->skipped = g_strdup(v); } else if (!strcmp(l, "wrong")) { g_free(t->wrong); t->wrong = g_strdup(v); }
	return !strcmp(l, "at") ? t : NULL;
}
static const char *tool(void) { const char *t = g_getenv("PPC_BENCH"); return t ? t : "/usr/libexec/ppc/bench-run"; }
static char *amount(double v, const char *unit) { return v < 1 ? g_strdup_printf("%.3g %s", v, unit) : v < 100 ? g_strdup_printf("%.1f %s", v, unit) : g_strdup_printf("%.0f %s", v, unit); }

static int in_terminal(gboolean only_result)
{
	char line[400]; const char *a[] = { tool(), NULL }; int out; gboolean ended = FALSE; FILE *f; guint i; int g; GError *e = NULL;
	if (!g_spawn_async_with_pipes(NULL, (char **)a, NULL, G_SPAWN_DEFAULT, NULL, NULL, NULL, NULL, &out, NULL, &e)) { fprintf(stderr, "ppc-bench: %s\n", e->message); return 1; }
	if (!only_result) printf("%s, %d x %s, %d MHz, %d MB\n", mac_name, processors, cpu, mhz, megabytes);
	f = fdopen(out, "r"); while (fgets(line, sizeof line, f)) { Test *t; line[strcspn(line, "\n")] = 0; t = heard(line, &ended); if (t && !only_result) { printf("  %s ...\n", t->f[TITLE]); fflush(stdout); } } fclose(f); add_up(); write_result(); if (only_result) { puts(result); return !ended; }
	for (g = 0; g < GROUPS; g++) { printf("\n%-34s %6.0f\n", group_name[g], points[g]); for (i = 0; i < tests->len; i++) { Test *t = tests->pdata[i]; char *m; if (strcmp(t->f[GROUP], group_id[g])) continue; m = t->value > 0 ? amount(t->value, t->f[UNIT]) : g_strdup(t->skipped ? t->skipped : "not measured"); if (t->value > 0) printf("  %-32s %6.0f   %s a second%s%s\n", t->f[TITLE], score(t), m, t->wrong ? "   WRONG: " : "", t->wrong ? t->wrong : ""); else printf("  %-32s      -   %s\n", t->f[TITLE], m); g_free(m); } }
	if (total) printf("\n%-34s %6.0f   (100: about %s)\n", "TOTAL", total, base_mac); else printf("\nNo total: not every group could be measured.\n"); if (troubles->len) printf("%s\n", troubles->str); return !ended;
}

/* ---- The window ---- */
enum { START, WORK, RESULT, SEND, SENT, SORRY, PAGES }; enum { WIDTH = 680, HEIGHT = 620, TALL = 250, LOW = 104, BH = 116, SMALL = 46 };
static const char *const names[PAGES] = { "start", "work", "result", "send", "sent", "sorry" };
static GtkWidget *win, *stage, *stack, *foot, *back, *next, *again, *table, *none, *doing, *what, *left, *big, *big_sub, *list, *sent, *over_title, *over_text, *sorry; static int page = -1, done; static gboolean sending, delivered; static char gen[3] = "g4"; static double full; static GSubprocess *running; static gboolean ended; static cairo_surface_t *ground[2], *letters[2];
static void class(GtkWidget *w, const char *c) { if (c) gtk_style_context_add_class(gtk_widget_get_style_context(w), c); }
static GtkWidget *box(GtkOrientation o, int gap, const char *c) { GtkWidget *b = gtk_box_new(o, gap); class(b, c); return b; }
static GtkWidget *label(const char *text, const char *c, double x, int chars) { GtkWidget *l = gtk_label_new(text); gtk_label_set_xalign(GTK_LABEL(l), x); class(l, c); if (chars) { gtk_label_set_line_wrap(GTK_LABEL(l), TRUE); gtk_label_set_max_width_chars(GTK_LABEL(l), chars); if (x == .5) gtk_label_set_justify(GTK_LABEL(l), GTK_JUSTIFY_CENTER); } return l; }
static void put(GtkWidget *b, GtkWidget *w, int space) { gtk_widget_set_margin_top(w, space); gtk_box_pack_start(GTK_BOX(b), w, FALSE, FALSE, 0); }
static void say(GtkWidget *l, const char *text) { gtk_label_set_text(GTK_LABEL(l), text); }
static gboolean draw_stage(GtkWidget *w, cairo_t *c, gpointer d)	/* the start-up picture in small: this Mac's letters fill as the tests go on. Nothing moves by itself, as that would take time from the tests */
{
	int W = gtk_widget_get_allocated_width(w), H = gtk_widget_get_allocated_height(w), i = H < TALL, b = i ? SMALL : BH, k = b * 44 / 24. + .999; cairo_pattern_t *p; GdkWindow *g = gtk_widget_get_window(w);
	if (!ground[i]) { ground[i] = on_server(g, make_ground(W, H, 4 / 3.), CAIRO_CONTENT_COLOR); letters[i] = on_server(g, mark(gen, b), CAIRO_CONTENT_COLOR_ALPHA); }
	cairo_set_source_surface(c, ground[i], 0, 0); cairo_paint(c); cairo_save(c); cairo_translate(c, (W - k) / 2, (H - b) / 2 - 2); paint_letters(c, letters[i], k, b, full, NULL, 0, -1, FALSE, 1); cairo_restore(c);
	cairo_set_source_rgba(c, 1, 1, 1, .08); cairo_rectangle(c, 0, H - 4, W, 4); cairo_fill(c); p = ramp(0, W, 1); cairo_set_source(c, p); cairo_rectangle(c, 0, H - 4, W * full, 4); cairo_fill(c); cairo_pattern_destroy(p); return FALSE;
}
static gboolean draw_bar(GtkWidget *w, cairo_t *c, gpointer d)	/* a group's points; the line stands at 100 */
{
	int W = gtk_widget_get_allocated_width(w), H = gtk_widget_get_allocated_height(w), g; double most = 125, x = *(double *)d, r = H / 2.; cairo_pattern_t *p; GdkRGBA f; for (g = 0; g < GROUPS; g++) if (points[g] * 1.05 > most) most = points[g] * 1.05;
	gtk_style_context_get_color(gtk_widget_get_style_context(w), gtk_widget_get_state_flags(w), &f); cairo_new_path(c); cairo_arc(c, r, r, r, M_PI / 2, M_PI * 1.5); cairo_arc(c, W - r, r, r, -M_PI / 2, M_PI / 2); cairo_close_path(c); cairo_clip(c); cairo_set_source_rgba(c, f.red, f.green, f.blue, .10); cairo_paint(c);
	if (x > 0) { double e = MAX(W * x / most, H); p = ramp(0, W, 1); cairo_set_source(c, p); cairo_arc(c, r, r, r, M_PI / 2, M_PI * 1.5); cairo_arc(c, e - r, r, r, -M_PI / 2, M_PI / 2); cairo_close_path(c); cairo_fill(c); cairo_pattern_destroy(p); } cairo_set_source_rgba(c, f.red, f.green, f.blue, .55); cairo_rectangle(c, (int)(W * 100 / most), 0, 1.5, H); cairo_fill(c); return FALSE;
}
static void show(int p);
static void fill_result(void)
{
	GList *l = gtk_container_get_children(GTK_CONTAINER(list)), *k; int g; guint i; char *s; for (k = l; k; k = k->next) gtk_widget_destroy(k->data); g_list_free(l);
	for (g = 0; g < GROUPS; g++) {
		GtkWidget *h = box(GTK_ORIENTATION_HORIZONTAL, 14, "group"), *n = label(group_name[g], "head", 0, 0), *b = gtk_drawing_area_new(), *v; if (g) put(list, gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), 0);
		gtk_widget_set_size_request(n, 170, -1); gtk_widget_set_size_request(b, -1, 12); gtk_widget_set_valign(b, GTK_ALIGN_CENTER); g_signal_connect(b, "draw", G_CALLBACK(draw_bar), &points[g]); s = points[g] ? g_strdup_printf("%.0f", points[g]) : g_strdup("\342\200\223"); v = label(s, "head", 1, 0); g_free(s); gtk_widget_set_size_request(v, 52, -1); gtk_box_pack_start(GTK_BOX(h), n, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(h), b, TRUE, TRUE, 0); gtk_box_pack_start(GTK_BOX(h), v, FALSE, FALSE, 0); put(list, h, 0);
		for (i = 0; i < tests->len; i++) {
			Test *t = tests->pdata[i]; GtkWidget *r, *a; char *m; if (strcmp(t->f[GROUP], group_id[g])) continue; r = box(GTK_ORIENTATION_HORIZONTAL, 14, "test"); a = label(t->f[TITLE], NULL, 0, 0); gtk_widget_set_tooltip_text(a, t->f[ABOUT]); gtk_widget_set_size_request(a, 170, -1); gtk_box_pack_start(GTK_BOX(r), a, FALSE, FALSE, 0);
			m = t->value > 0 ? amount(t->value, t->f[UNIT]) : NULL; s = t->wrong ? g_strdup_printf("%s%s%s", m ? m : "", m ? " a second, but " : "", t->wrong) : m ? g_strdup_printf("%s a second", m) : g_strdup_printf("%s, so it doesn't count", t->skipped ? t->skipped : "not measured"); a = label(s, t->wrong ? "wrong" : "dim", 0, 0); gtk_label_set_ellipsize(GTK_LABEL(a), PANGO_ELLIPSIZE_END); gtk_widget_set_tooltip_text(a, t->wrong || !m ? s : t->f[ABOUT]); g_free(s); g_free(m); gtk_box_pack_start(GTK_BOX(r), a, TRUE, TRUE, 0);
			s = score(t) ? g_strdup_printf("%.0f", score(t)) : g_strdup("\342\200\223"); a = label(s, "dim", 1, 0); g_free(s); gtk_widget_set_size_request(a, 52, -1); gtk_box_pack_start(GTK_BOX(r), a, FALSE, FALSE, 0); put(list, r, 0);
		}
	}
	if (total) { s = g_strdup_printf("%.0f", total); say(big, s); g_free(s); s = g_strdup_printf("points. 100 is about what %s reaches.%s%s", base_mac, slowed ? " This Mac is slowed down at the moment, so it can do more than this." : "", troubles->len ? " " : ""); }
	else { say(big, "\342\200\223"); s = g_strdup_printf("There is no total, because not every group could be measured. 100 is about what %s reaches. ", base_mac); }
	{ char *w = g_strconcat(s, troubles->str, NULL); say(big_sub, w); g_free(w); } g_free(s); gtk_widget_show_all(list);
}
/* ---- Sending: curl brings the lines to the address, and what the page there answers is shown ---- */
#define TRIES 6	/* a page that doesn't answer gets this many, a few seconds apart: about a minute in all */
static int tried; static gint64 since; static void post(void);
static gboolean once_more(gpointer d) { post(); return G_SOURCE_REMOVE; }
static void answered(GObject *o, GAsyncResult *r, gpointer d)
{
	char *out = NULL, *err = NULL, *p; gboolean ok = g_subprocess_communicate_utf8_finish(G_SUBPROCESS(o), r, &out, &err, NULL) && g_subprocess_get_if_exited(G_SUBPROCESS(o)) && !g_subprocess_get_exit_status(G_SUBPROCESS(o)); int c = g_subprocess_get_if_exited(G_SUBPROCESS(o)) ? g_subprocess_get_exit_status(G_SUBPROCESS(o)) : -1;
	/* 7 and 28: no connection. After a longer time it was the answer that didn't come: the scores may have arrived, so they aren't sent twice */
	if ((c == 7 || c == 28) && g_get_monotonic_time() - since < 15 * G_USEC_PER_SEC && ++tried < TRIES) { g_free(out); g_free(err); g_timeout_add_seconds(4, once_more, NULL); return; }
	if (out && strlen(out) > 400) out[g_utf8_find_prev_char(out, out + 400) - out] = 0;
	tidy(out); if ((p = err ? strstr(err, ") ") : NULL)) p += 2; delivered = ok; sending = FALSE; say(over_title, ok ? "Sent. Thank you!" : "It couldn't be sent"); say(over_text, out && *out ? out : ok ? "This Mac will be in the table soon." : c == 7 || c == 28 ? "The page didn't answer. The scores stay here: please try again in a few minutes." : p && *p ? tidy(p) : "The page didn't answer. Is this Mac connected to the internet?"); g_free(out); g_free(err); show(SENT);
}
static void post(void)
{
	GError *e = NULL; GSubprocess *c; since = g_get_monotonic_time();
	c = g_subprocess_new(G_SUBPROCESS_FLAGS_STDIN_PIPE | G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_PIPE, &e, "curl", "-sS", "--fail-with-body", "--connect-timeout", "8", "--max-time", "45", "--max-filesize", "20000", "-A", "ppc-bench", "-H", "Content-Type: text/plain", "--data-binary", "@-", address, NULL);
	if (!c) { say(over_title, "It couldn't be sent"); say(over_text, e->message); g_clear_error(&e); sending = delivered = FALSE; show(SENT); return; }
	g_subprocess_communicate_utf8_async(c, result, NULL, answered, NULL); g_object_unref(c);
}
static void send_it(void) { if (sending) return; sending = TRUE; tried = 0; gtk_widget_set_sensitive(next, FALSE); gtk_button_set_label(GTK_BUTTON(next), "Sending\342\200\246"); say(over_title, "Sending\342\200\246"); say(over_text, "This can take a minute."); post(); }

static void stop(void) { if (running) g_subprocess_send_signal(running, 15); }
static void over(GObject *o, GAsyncResult *r, gpointer d) { g_subprocess_wait_finish(G_SUBPROCESS(o), r, NULL); g_clear_object(&running); if (!ended) { say(sorry, "The tests stopped before they were done. Is a driver at fault? \342\200\234Test This Mac\342\200\235 may know more."); show(SORRY); return; } add_up(); write_result(); show(RESULT); gtk_window_present(GTK_WINDOW(win)); }
static void on_line(GObject *o, GAsyncResult *r, gpointer d)
{
	char *l = g_data_input_stream_read_line_finish_utf8(G_DATA_INPUT_STREAM(o), r, NULL, NULL); Test *t; if (!l) { g_object_unref(o); g_subprocess_wait_async(running, NULL, over, NULL); return; }
	if ((t = heard(l, &ended))) { char *s; full = (double)done++ / tests->len; gtk_widget_queue_draw(stage); say(doing, t->f[TITLE]); say(what, t->f[ABOUT]); s = g_strdup_printf("%d of %u", done, tests->len); say(left, s); g_free(s); } g_free(l); g_data_input_stream_read_line_async(G_DATA_INPUT_STREAM(o), 0, NULL, on_line, NULL);
}
static void begin(void)
{
	GError *e = NULL; guint i; if (running) return; for (i = 0; i < tests->len; i++) { Test *t = tests->pdata[i]; t->value = 0; g_clear_pointer(&t->skipped, g_free); g_clear_pointer(&t->wrong, g_free); } g_string_truncate(troubles, 0); done = 0; ended = FALSE;
	running = g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_PIPE, &e, tool(), NULL); if (!running) { say(sorry, e->message); g_clear_error(&e); show(SORRY); return; }
	say(doing, "Getting ready"); say(what, ""); say(left, ""); show(WORK); g_data_input_stream_read_line_async(g_data_input_stream_new(g_subprocess_get_stdout_pipe(running)), 0, NULL, on_line, NULL);
}
static void show(int p)
{
	static const char *const b[PAGES] = { "Close", "Stop", "Close", "Back", "Back", "Close" }, *const n[PAGES] = { "Start", NULL, "Send Scores\342\200\246", "Send", "Try again", "Try again" }; const char *go = p == RESULT && !address ? NULL : p == SENT && delivered ? "See the Table" : n[p]; page = p; full = p == RESULT || p == SEND || p == SENT ? 1 : 0; if (p == RESULT) fill_result(); if (p == SEND) say(sent, result);
	gtk_widget_set_size_request(stage, WIDTH, p == RESULT || p == SEND ? LOW : TALL); gtk_widget_queue_draw(stage); gtk_button_set_label(GTK_BUTTON(back), b[p]); gtk_widget_set_visible(next, go != NULL); if (go) gtk_button_set_label(GTK_BUTTON(next), go); gtk_widget_set_visible(again, p == RESULT || p == SEND); gtk_button_set_label(GTK_BUTTON(again), p == SEND ? "Copy" : "Again"); gtk_widget_set_visible(table, address && (p == START || p == RESULT)); gtk_widget_set_visible(none, !address && p == RESULT);
	if (p == RESULT) gtk_widget_set_sensitive(next, !emulated || g_getenv("PPC_BENCH")); else gtk_widget_set_sensitive(next, TRUE); gtk_widget_set_tooltip_text(next, p == RESULT && emulated ? "This Mac is an emulated one. Its scores say more about the computer that emulates it." : NULL); gtk_stack_set_visible_child_name(GTK_STACK(stack), names[p]); if (go) { gtk_widget_grab_default(next); gtk_widget_grab_focus(next); }
}
static void copy(void) { gtk_clipboard_set_text(gtk_clipboard_get(GDK_SELECTION_CLIPBOARD), result, -1); }
static void on_next(GtkButton *b, gpointer d) { if (page == RESULT) show(SEND); else if (page == SEND || (page == SENT && !delivered)) send_it(); else if (page == SENT) gtk_show_uri_on_window(GTK_WINDOW(win), address, GDK_CURRENT_TIME, NULL); else begin(); }
static void on_back(GtkButton *b, gpointer d) { if (page == SEND || page == SENT) show(RESULT); else { stop(); g_application_quit(g_application_get_default()); } }
static void on_again(GtkButton *b, gpointer d) { if (page == SEND) copy(); else begin(); }
static gboolean closing(GtkWidget *w, GdkEvent *e, gpointer d) { stop(); g_application_quit(g_application_get_default()); return TRUE; }
static gboolean key(GtkWidget *w, GdkEventKey *e, gpointer d) { if (e->keyval == GDK_KEY_Escape) { on_back(NULL, NULL); return TRUE; } return FALSE; }
static GtkWidget *middle(GtkWidget *b) { gtk_widget_set_valign(b, GTK_ALIGN_CENTER); return b; }
static GtkWidget *rolled(GtkWidget *w) { GtkWidget *s = gtk_scrolled_window_new(NULL, NULL); gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(s), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC); class(s, "lines"); gtk_container_add(GTK_CONTAINER(s), w); return s; }
static void activate(GtkApplication *a, gpointer d)
{
	GtkWidget *all, *h, *b, *p[PAGES]; GtkCssProvider *css; char *out = NULL, *s; int i; if (win) { gtk_window_present(GTK_WINDOW(win)); return; }
	if (g_spawn_command_line_sync("ppc-generation", &out, NULL, NULL, NULL) && out && strlen(out) >= 2) { gen[0] = out[0]; gen[1] = out[1]; } g_free(out);
	win = gtk_application_window_new(a); gtk_widget_set_name(win, "ppc-appearance"); class(win, "bench"); gtk_window_set_title(GTK_WINDOW(win), "Benchmark"); gtk_window_set_icon_name(GTK_WINDOW(win), "ppc-bench"); gtk_window_set_position(GTK_WINDOW(win), GTK_WIN_POS_CENTER); gtk_window_set_resizable(GTK_WINDOW(win), FALSE); g_signal_connect(win, "delete-event", G_CALLBACK(closing), NULL); g_signal_connect(win, "key-press-event", G_CALLBACK(key), NULL);
	css = gtk_css_provider_new(); gtk_css_provider_load_from_path(css, DATA "/ppc-start.css", NULL); gtk_style_context_add_provider_for_screen(gtk_widget_get_screen(win), GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION); css = gtk_css_provider_new();
	gtk_css_provider_load_from_data(css, ".bench .title { font-weight: bold; font-size: 150%; } .bench .big { font-weight: 300; font-size: 380%; } .bench .head { font-weight: bold; } .bench .page { padding: 10px 40px; } .bench .wide { padding: 10px 22px 0 22px; } .bench .group { padding: 11px 16px 5px 14px; } .bench .test { padding: 2px 16px 3px 14px; } .bench .list { padding-bottom: 8px; }"
		" .bench .foot { padding: 12px 22px 18px 22px; } .bench .foot button { min-width: 78px; } .bench .wrong { color: #e0483e; } .bench .sent { font-family: monospace; font-size: 88%; padding: 10px 14px; }", -1, NULL); gtk_style_context_add_provider_for_screen(gtk_widget_get_screen(win), GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
	all = box(GTK_ORIENTATION_VERTICAL, 0, NULL); gtk_widget_set_size_request(all, WIDTH, HEIGHT); gtk_container_add(GTK_CONTAINER(win), all); stage = gtk_drawing_area_new(); g_signal_connect(stage, "draw", G_CALLBACK(draw_stage), NULL); gtk_box_pack_start(GTK_BOX(all), stage, FALSE, FALSE, 0);
	stack = gtk_stack_new(); gtk_stack_set_vhomogeneous(GTK_STACK(stack), FALSE); gtk_box_pack_start(GTK_BOX(all), stack, TRUE, TRUE, 0); for (i = 0; i < PAGES; i++) { p[i] = box(GTK_ORIENTATION_VERTICAL, 0, i == RESULT || i == SEND ? "wide" : "page"); gtk_stack_add_named(GTK_STACK(stack), p[i], names[i]); }
	put(p[START], label("How fast is this Mac?", "title", .5, 0), 0); s = processors > 1 ? g_strdup_printf("%s, %d processors %s with %d MHz, %d MB", mac_name, processors, cpu, mhz, megabytes) : g_strdup_printf("%s, %s with %d MHz, %d MB", mac_name, cpu, mhz, megabytes); put(p[START], label(s, NULL, .5, 64), 10); g_free(s);
	put(p[START], label("The processor, the memory, the windows and the 3D graphics are tested one after the other. It takes two to three minutes, and for a while pictures appear in the middle of the screen. Close the other programs first, and leave the Mac alone while it runs.", "dim", .5, 66), 14); middle(p[START]);
	put(p[WORK], doing = label("", "title", .5, 0), 0); put(p[WORK], what = label("", NULL, .5, 64), 8); put(p[WORK], left = label("", "dim", .5, 0), 16); put(p[WORK], label("Please leave the mouse and the keyboard alone until it is done.", "dim", .5, 0), 6); middle(p[WORK]);
	h = box(GTK_ORIENTATION_HORIZONTAL, 18, NULL); gtk_box_pack_start(GTK_BOX(h), big = label("", "big", 0, 0), FALSE, FALSE, 0); b = box(GTK_ORIENTATION_VERTICAL, 2, NULL); put(b, label(mac_name, "head", 0, 0), 0); put(b, big_sub = label("", "dim", 0, 60), 0); gtk_box_pack_start(GTK_BOX(h), middle(b), TRUE, TRUE, 0); put(p[RESULT], h, 0); list = box(GTK_ORIENTATION_VERTICAL, 0, "list"); b = rolled(list); gtk_widget_set_margin_top(b, 8); gtk_box_pack_start(GTK_BOX(p[RESULT]), b, TRUE, TRUE, 0);
	put(p[SEND], label("Add this Mac to the table", "title", 0, 0), 0); put(p[SEND], label("Your result is shown to everybody in the table of all Macs, without a name. It needs no account. These lines are all that is sent, and only when you press Send:", NULL, 0, 84), 6);
	sent = label("", "sent", 0, 0); gtk_label_set_yalign(GTK_LABEL(sent), 0); gtk_label_set_selectable(GTK_LABEL(sent), TRUE); gtk_label_set_ellipsize(GTK_LABEL(sent), PANGO_ELLIPSIZE_END); gtk_widget_set_can_focus(sent, FALSE); b = rolled(sent); gtk_widget_set_margin_top(b, 10); gtk_box_pack_start(GTK_BOX(p[SEND]), b, TRUE, TRUE, 0);
	put(p[SENT], over_title = label("", "title", .5, 0), 0); put(p[SENT], over_text = label("", NULL, .5, 60), 10); middle(p[SENT]);
	put(p[SORRY], label("That didn't work", "title", .5, 0), 0); put(p[SORRY], sorry = label("", NULL, .5, 60), 10); middle(p[SORRY]);
	foot = box(GTK_ORIENTATION_HORIZONTAL, 10, "foot"); gtk_box_pack_end(GTK_BOX(all), foot, FALSE, FALSE, 0); table = gtk_link_button_new_with_label(address ? address : "", "Scores of other Macs"); gtk_box_pack_start(GTK_BOX(foot), table, FALSE, FALSE, 0); none = label("The table of all Macs isn't open yet, so there is nowhere to send this to.", "dim", 0, 44); gtk_box_pack_start(GTK_BOX(foot), none, FALSE, FALSE, 0); next = gtk_button_new_with_label(""); class(next, "suggested-action"); gtk_widget_set_can_default(next, TRUE); g_signal_connect(next, "clicked", G_CALLBACK(on_next), NULL); gtk_box_pack_end(GTK_BOX(foot), next, FALSE, FALSE, 0); again = gtk_button_new_with_label(""); g_signal_connect(again, "clicked", G_CALLBACK(on_again), NULL); gtk_box_pack_end(GTK_BOX(foot), again, FALSE, FALSE, 0); back = gtk_button_new_with_label(""); g_signal_connect(back, "clicked", G_CALLBACK(on_back), NULL); gtk_box_pack_end(GTK_BOX(foot), back, FALSE, FALSE, 0);
	gtk_widget_show_all(all); show(START);
	{ GdkRectangle r; int left, w; gtk_widget_get_preferred_width(all, NULL, &w); gdk_monitor_get_workarea(gdk_display_get_monitor(gdk_display_get_default(), 0), &r); left = r.height - HEIGHT - 32; if (left < 160) gtk_window_move(GTK_WINDOW(win), r.x + (r.width - w) / 2, r.y + MAX(left, 0) / 8); }	/* on a low screen higher up than the middle, so that the Mac look's Dock doesn't cover the buttons */
	gtk_window_present(GTK_WINDOW(win));
}
int main(int argc, char **argv)
{
	GtkApplication *a; share = g_getenv("PPC_BENCH_DATA") ? g_strdup(g_getenv("PPC_BENCH_DATA")) : g_strdup("/usr/share/ppc-bench"); if (!load()) { fprintf(stderr, "ppc-bench: the list of tests in %s can't be read\n", share); return 1; } look_at_mac();
	if (argc > 1 && (!strcmp(argv[1], "--text") || !strcmp(argv[1], "--result"))) return in_terminal(!strcmp(argv[1], "--result"));
	g_set_prgname("ppc-bench"); a = gtk_application_new("org.ppcmaclinux.Benchmark", G_APPLICATION_DEFAULT_FLAGS); g_signal_connect(a, "activate", G_CALLBACK(activate), NULL); return g_application_run(G_APPLICATION(a), argc, argv);
}
