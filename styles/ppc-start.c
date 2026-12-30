/* ppc-start: the desktop styles' own small windows, in one GTK 3 program.
 *   ppc-start           a centred start menu above the taskbar: search, pinned programs, recent files, power (Windows 11 style)
 *   ppc-start --grid    every program in a grid over the whole screen (Mac style)
 *   ppc-start --about   About This Mac: the Mac's own letters, its processor, memory, graphics and system
 * Pinned programs: ~/.config/ppc-pinned or /usr/share/ppc-styles/pinned, one .desktop name a line. GPL-2.0-or-later. */
#include <gtk/gtk.h>
#include <gio/gdesktopappinfo.h>
#include <string.h>
#include <stdlib.h>
#include <sys/utsname.h>

#define DATA "/usr/share/ppc-styles"
static gboolean grid, about;
static GKeyFile *known;	/* DATA/programs: short names for the desktop's own programs, and which ones to leave out */
static GtkWidget *win, *search, *stack, *list, *flow;

static void leave(void) { if (win) { GtkWidget *w = win; win = NULL; gtk_widget_destroy(w); } }
static void run(const char *cmd) { g_spawn_command_line_async(cmd, NULL); leave(); }
static void launch(GAppInfo *app)
{
	GdkAppLaunchContext *c = gdk_display_get_app_launch_context(gdk_display_get_default());
	g_app_info_launch(app, NULL, G_APP_LAUNCH_CONTEXT(c), NULL); g_object_unref(c); leave();
}
static char *called(GAppInfo *app)	/* its name here; NULL: leave it out */
{
	const char *id = g_app_info_get_id(app), *c = G_IS_DESKTOP_APP_INFO(app) ? g_desktop_app_info_get_categories(G_DESKTOP_APP_INFO(app)) : NULL; char *n = id ? g_key_file_get_value(known, "Programs", id, NULL) : NULL;
	if (n && !strcmp(n, "-")) return NULL;
	return n ? n : c && strstr(c, "X-XFCE-SettingsDialog") ? NULL : g_strdup(g_app_info_get_display_name(app));	/* (single settings pages: they're all in Settings) */
}
static GtkWidget *label(const char *text, const char *class, float x)
{
	GtkWidget *l = gtk_label_new(text); gtk_label_set_xalign(GTK_LABEL(l), x); gtk_label_set_ellipsize(GTK_LABEL(l), PANGO_ELLIPSIZE_END);
	if (class) gtk_style_context_add_class(gtk_widget_get_style_context(l), class);
	return l;
}
static void clicked(GtkWidget *b, gpointer app) { launch(app); }
static GtkWidget *tile(GAppInfo *app, int size, int width)	/* a program: its icon over its name */
{
	GtkWidget *b = gtk_button_new(), *v = gtk_box_new(GTK_ORIENTATION_VERTICAL, grid ? 8 : 6), *i, *l; GIcon *g = g_app_info_get_icon(app);
	i = g ? gtk_image_new_from_gicon(g, GTK_ICON_SIZE_DIALOG) : gtk_image_new_from_icon_name("application-x-executable", GTK_ICON_SIZE_DIALOG);
	gtk_image_set_pixel_size(GTK_IMAGE(i), size); l = label(called(app), "name", .5); gtk_label_set_max_width_chars(GTK_LABEL(l), 1); gtk_widget_set_size_request(l, width - 8, -1);
	gtk_box_pack_start(GTK_BOX(v), i, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(v), l, FALSE, FALSE, 0); gtk_container_add(GTK_CONTAINER(b), v);
	gtk_style_context_add_class(gtk_widget_get_style_context(b), "tile"); gtk_widget_set_size_request(b, width, -1); gtk_widget_set_tooltip_text(b, g_app_info_get_description(app));
	g_signal_connect(b, "clicked", G_CALLBACK(clicked), app); g_object_set_data(G_OBJECT(b), "app", app); return b;
}
static int by_name(gconstpointer a, gconstpointer b) { char *x = called(*(GAppInfo **)a), *y = called(*(GAppInfo **)b); int r = g_utf8_collate(x, y); g_free(x); g_free(y); return r; }
static GPtrArray *programs(void)
{
	GPtrArray *a = g_ptr_array_new(); GList *l = g_app_info_get_all(), *i;
	for (i = l; i; i = i->next) if (g_app_info_should_show(i->data) && called(i->data)) g_ptr_array_add(a, i->data);
	g_list_free(l); g_ptr_array_sort(a, by_name); return a;
}
static gboolean fits(GAppInfo *app, const char *words)
{
	char *w = g_utf8_casefold(words, -1), *n; const char *t[4] = { called(app), g_app_info_get_name(app), g_app_info_get_description(app), g_app_info_get_executable(app) }; gboolean ok = !*w; int i;
	for (i = 0; i < 4 && !ok; i++) if (t[i]) { n = g_utf8_casefold(t[i], -1); ok = strstr(n, w) != NULL; g_free(n); }
	g_free(w); return ok;
}
static const char *words(void) { return search ? gtk_entry_get_text(GTK_ENTRY(search)) : ""; }
static gboolean flow_filter(GtkFlowBoxChild *c, gpointer d) { return fits(g_object_get_data(G_OBJECT(gtk_bin_get_child(GTK_BIN(c))), "app"), words()); }
static gboolean list_filter(GtkListBoxRow *r, gpointer d) { return fits(g_object_get_data(G_OBJECT(r), "app"), words()); }
static void changed(GtkWidget *w, gpointer d)
{
	if (grid) gtk_flow_box_invalidate_filter(GTK_FLOW_BOX(flow));
	else { gtk_list_box_invalidate_filter(GTK_LIST_BOX(list)); if (*words()) gtk_stack_set_visible_child_name(GTK_STACK(stack), "all"); }
}
static void enter(GtkWidget *w, gpointer d)	/* Enter starts the first that fits */
{
	GPtrArray *a = programs(); guint i;
	if (*words()) for (i = 0; i < a->len; i++) if (fits(a->pdata[i], words())) { launch(a->pdata[i]); return; }
}
static void row(GtkListBox *l, GtkListBoxRow *r, gpointer d) { launch(g_object_get_data(G_OBJECT(r), "app")); }
static void to_all(GtkWidget *w, gpointer d) { gtk_stack_set_visible_child_name(GTK_STACK(stack), "all"); }
static void to_pinned(GtkWidget *w, gpointer d) { gtk_entry_set_text(GTK_ENTRY(search), ""); gtk_stack_set_visible_child_name(GTK_STACK(stack), "pinned"); }
static gboolean key(GtkWidget *w, GdkEventKey *e, gpointer d) 
{
	if (e->keyval == GDK_KEY_Escape) { leave(); return TRUE; }
	return search && !gtk_widget_has_focus(search) && gtk_search_entry_handle_event(GTK_SEARCH_ENTRY(search), (GdkEvent *)e);	/* (typing searches, without a click) */
}
static gboolean away(GtkWidget *w, GdkEvent *e, gpointer d) { if (!g_getenv("PPC_START_STAY")) leave(); return FALSE; }
static gboolean pressed(GtkWidget *w, GdkEvent *e, gpointer d) { leave(); return TRUE; }
static void power(GtkWidget *w, gpointer cmd) { run(cmd); }
static GtkWidget *finder(const char *hint)
{
	search = gtk_search_entry_new(); gtk_entry_set_placeholder_text(GTK_ENTRY(search), hint);
	g_signal_connect(search, "changed", G_CALLBACK(changed), NULL); g_signal_connect(search, "activate", G_CALLBACK(enter), NULL); return search;
}
static GtkWidget *heading(const char *text, const char *button, GCallback f)
{
	GtkWidget *h = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0), *b;
	gtk_box_pack_start(GTK_BOX(h), label(text, "heading", 0), TRUE, TRUE, 0);
	if (button) { b = gtk_button_new_with_label(button); gtk_style_context_add_class(gtk_widget_get_style_context(b), "small"); g_signal_connect(b, "clicked", f, NULL); gtk_box_pack_end(GTK_BOX(h), b, FALSE, FALSE, 0); }
	return h;
}
static void open_recent(GtkWidget *b, gpointer uri) { gtk_show_uri_on_window(NULL, uri, GDK_CURRENT_TIME, NULL); leave(); }
static GtkWidget *recents(void)	/* up to six files used lately */
{
	GtkWidget *g = gtk_grid_new(); GList *l = gtk_recent_manager_get_items(gtk_recent_manager_get_default()), *i; int n = 0; gtk_grid_set_column_homogeneous(GTK_GRID(g), TRUE);
	for (i = l; i && n < 6; i = i->next) {
		GtkWidget *b, *h, *v, *im; GIcon *ic; char *when; GDateTime *t;
		if (!gtk_recent_info_is_local(i->data) || !gtk_recent_info_exists(i->data)) continue;
		b = gtk_button_new(); h = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12); v = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0); ic = gtk_recent_info_get_gicon(i->data);
		im = gtk_image_new_from_gicon(ic, GTK_ICON_SIZE_DND); gtk_image_set_pixel_size(GTK_IMAGE(im), 32); t = g_date_time_new_from_unix_local(gtk_recent_info_get_modified(i->data)); when = g_date_time_format(t, "%b %-d, %-I:%M %p");
		gtk_box_pack_start(GTK_BOX(v), label(gtk_recent_info_get_display_name(i->data), "name", 0), FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(v), label(when, "dim", 0), FALSE, FALSE, 0);
		gtk_box_pack_start(GTK_BOX(h), im, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(h), v, TRUE, TRUE, 0); gtk_container_add(GTK_CONTAINER(b), h); gtk_style_context_add_class(gtk_widget_get_style_context(b), "tile");
		g_signal_connect(b, "clicked", G_CALLBACK(open_recent), (gpointer)gtk_recent_info_get_uri(i->data)); gtk_grid_attach(GTK_GRID(g), b, n % 2, n / 2, 1, 1); n++;
	}
	if (!n) gtk_grid_attach(GTK_GRID(g), label("Files that you open show up here.", "dim", 0), 0, 0, 2, 1);
	return g;
}
/* only a Mac that really sleeps offers it (as in ppc-hardware): Linux's other "sleep" would leave the Mac on with its fan control stopped */
static gboolean can_sleep(void) { char *t = NULL; gboolean ok = g_file_get_contents("/sys/power/mem_sleep", &t, NULL, NULL) && strstr(t, "deep"); g_free(t); return ok; }
static GtkWidget *start_menu(void)
{
	GtkWidget *v = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0), *p = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0), *a = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0), *g = gtk_grid_new(), *f = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10), *s, *b, *m, *w;
	GPtrArray *all = programs(); char *path = g_build_filename(g_get_user_config_dir(), "ppc-pinned", NULL), *text = NULL, **names; guint i, n = 0; const char *who = g_get_real_name();
	static const char *cmds[4][3] = { { "Log out", "system-log-out-symbolic", "xfce4-session-logout --logout" }, { "Sleep", "weather-clear-night-symbolic", "xfce4-session-logout --suspend" }, { "Restart", "system-reboot-symbolic", "xfce4-session-logout --reboot" }, { "Shut down", "system-shutdown-symbolic", "xfce4-session-logout --halt" } };
	gtk_style_context_add_class(gtk_widget_get_style_context(v), "body"); w = finder("Search for programs"); gtk_box_pack_start(GTK_BOX(v), w, FALSE, FALSE, 0);
	stack = gtk_stack_new(); gtk_box_pack_start(GTK_BOX(v), stack, TRUE, TRUE, 0);
	/* the pinned programs, then the recent files */
	gtk_box_pack_start(GTK_BOX(p), heading("Pinned", "All programs  ›", G_CALLBACK(to_all)), FALSE, FALSE, 0); gtk_grid_set_column_homogeneous(GTK_GRID(g), TRUE); gtk_grid_set_row_spacing(GTK_GRID(g), 2); gtk_box_pack_start(GTK_BOX(p), g, FALSE, FALSE, 0);
	if (g_file_get_contents(path, &text, NULL, NULL) || g_file_get_contents(DATA "/pinned", &text, NULL, NULL)) {
		for (names = g_strsplit(text, "\n", -1); *names && n < 18; names++) { GDesktopAppInfo *d; if (**names && (d = g_desktop_app_info_new(g_strstrip(*names))) && called(G_APP_INFO(d))) { gtk_grid_attach(GTK_GRID(g), tile(G_APP_INFO(d), 32, 92), n % 6, n / 6, 1, 1); n++; } }
	}
	gtk_box_pack_start(GTK_BOX(p), heading("Recent", NULL, NULL), FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(p), recents(), FALSE, FALSE, 0); gtk_stack_add_named(GTK_STACK(stack), p, "pinned");
	/* every program, by name */
	gtk_box_pack_start(GTK_BOX(a), heading("All programs", "‹  Back", G_CALLBACK(to_pinned)), FALSE, FALSE, 0); s = gtk_scrolled_window_new(NULL, NULL); gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(s), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC); list = gtk_list_box_new();
	for (i = 0; i < all->len; i++) {
		GtkWidget *r = gtk_list_box_row_new(), *h = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 14), *im; GIcon *ic = g_app_info_get_icon(all->pdata[i]);
		im = ic ? gtk_image_new_from_gicon(ic, GTK_ICON_SIZE_LARGE_TOOLBAR) : gtk_image_new_from_icon_name("application-x-executable", GTK_ICON_SIZE_LARGE_TOOLBAR); gtk_image_set_pixel_size(GTK_IMAGE(im), 24);
		gtk_box_pack_start(GTK_BOX(h), im, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(h), label(called(all->pdata[i]), "name", 0), TRUE, TRUE, 0); gtk_container_add(GTK_CONTAINER(r), h); g_object_set_data(G_OBJECT(r), "app", all->pdata[i]); gtk_container_add(GTK_CONTAINER(list), r);
	}
	gtk_list_box_set_filter_func(GTK_LIST_BOX(list), list_filter, NULL, NULL); g_signal_connect(list, "row-activated", G_CALLBACK(row), NULL); gtk_container_add(GTK_CONTAINER(s), list); gtk_box_pack_start(GTK_BOX(a), s, TRUE, TRUE, 0); gtk_stack_add_named(GTK_STACK(stack), a, "all");
	/* who, and the power button */
	gtk_style_context_add_class(gtk_widget_get_style_context(f), "foot"); gtk_box_pack_start(GTK_BOX(f), gtk_image_new_from_icon_name("avatar-default-symbolic", GTK_ICON_SIZE_LARGE_TOOLBAR), FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(f), label(who && *who && strcmp(who, "Unknown") ? who : g_get_user_name(), "name", 0), TRUE, TRUE, 0);
	b = gtk_menu_button_new(); gtk_container_add(GTK_CONTAINER(b), gtk_image_new_from_icon_name("system-shutdown-symbolic", GTK_ICON_SIZE_MENU)); gtk_style_context_add_class(gtk_widget_get_style_context(b), "tile"); gtk_widget_set_tooltip_text(b, "Power"); m = gtk_popover_new(b);
	w = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2); for (i = 0; i < 4; i++) { GtkWidget *c, *h; if (i == 1 && !can_sleep()) continue; c = gtk_button_new(); h = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10); gtk_box_pack_start(GTK_BOX(h), gtk_image_new_from_icon_name(cmds[i][1], GTK_ICON_SIZE_MENU), FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(h), label(cmds[i][0], "name", 0), TRUE, TRUE, 0);
		gtk_container_add(GTK_CONTAINER(c), h); gtk_style_context_add_class(gtk_widget_get_style_context(c), "tile"); g_signal_connect(c, "clicked", G_CALLBACK(power), (gpointer)cmds[i][2]); gtk_box_pack_start(GTK_BOX(w), c, FALSE, FALSE, 0); }
	gtk_widget_show_all(w); gtk_container_add(GTK_CONTAINER(m), w); gtk_menu_button_set_popover(GTK_MENU_BUTTON(b), m); gtk_box_pack_end(GTK_BOX(f), b, FALSE, FALSE, 0); gtk_box_pack_end(GTK_BOX(v), f, FALSE, FALSE, 0);
	g_free(path); return v;
}
static char *config(const char *key)	/* a line KEY=... of ppc-style's desktop settings */
{
	char *p = g_build_filename(g_get_user_config_dir(), "pcmanfm/default/desktop-items-0.conf", NULL), *t = NULL, *r = NULL, **l, **i;
	if (g_file_get_contents(p, &t, NULL, NULL)) { l = g_strsplit(t, "\n", -1); for (i = l; *i; i++) if (g_str_has_prefix(*i, key) && (*i)[strlen(key)] == '=') r = g_strdup(*i + strlen(key) + 1); g_strfreev(l); g_free(t); }
	g_free(p); return r;
}
static gboolean backdrop(GtkWidget *w, cairo_t *c, gpointer pic) { if (pic) { gdk_cairo_set_source_pixbuf(c, pic, 0, 0); cairo_paint(c); cairo_set_source_rgba(c, 0, 0, 0, .38); } else cairo_set_source_rgb(c, .15, .16, .2); cairo_paint(c); return FALSE; }
static GtkWidget *program_grid(GdkRectangle *r)	/* (the wallpaper behind it is soft because it's made tiny and then large again: nearly free, even on a G4) */
{
	GtkWidget *v = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0), *s = gtk_scrolled_window_new(NULL, NULL), *f; GPtrArray *all = programs(); guint i; char *p = config("wallpaper"); GdkPixbuf *a = p ? gdk_pixbuf_new_from_file_at_scale(p, 36, 24, FALSE, NULL) : NULL, *b = a ? gdk_pixbuf_scale_simple(a, r->width, r->height, GDK_INTERP_BILINEAR) : NULL;
	int cols = CLAMP((r->width - 160) / 150, 4, 8), side = (r->width - cols * 150) / 2;
	gtk_widget_set_app_paintable(win, TRUE); g_signal_connect(win, "draw", G_CALLBACK(backdrop), b); gtk_style_context_add_class(gtk_widget_get_style_context(v), "body");
	f = finder("Search"); gtk_widget_set_halign(f, GTK_ALIGN_CENTER); gtk_widget_set_size_request(f, 240, -1); gtk_widget_set_margin_top(f, 44); gtk_widget_set_margin_bottom(f, 30); gtk_box_pack_start(GTK_BOX(v), f, FALSE, FALSE, 0);
	flow = gtk_flow_box_new(); gtk_flow_box_set_selection_mode(GTK_FLOW_BOX(flow), GTK_SELECTION_NONE); gtk_flow_box_set_homogeneous(GTK_FLOW_BOX(flow), TRUE); gtk_flow_box_set_min_children_per_line(GTK_FLOW_BOX(flow), cols); gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(flow), cols); gtk_flow_box_set_row_spacing(GTK_FLOW_BOX(flow), 16);
	gtk_widget_set_valign(flow, GTK_ALIGN_START); gtk_widget_set_margin_start(flow, side); gtk_widget_set_margin_end(flow, side); for (i = 0; i < all->len; i++) gtk_container_add(GTK_CONTAINER(flow), tile(all->pdata[i], 72, 140));
	gtk_flow_box_set_filter_func(GTK_FLOW_BOX(flow), flow_filter, NULL, NULL); gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(s), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC); gtk_container_add(GTK_CONTAINER(s), flow); gtk_box_pack_start(GTK_BOX(v), s, TRUE, TRUE, 0);
	gtk_widget_add_events(win, GDK_BUTTON_PRESS_MASK); g_signal_connect(win, "button-press-event", G_CALLBACK(pressed), NULL); g_free(p); return v;
}
static char *field(const char *file, const char *name)	/* NAME : value */
{
	char *t = NULL, *r = NULL, **l, **i, *c; if (!g_file_get_contents(file, &t, NULL, NULL)) return NULL;
	l = g_strsplit(t, "\n", -1); for (i = l; *i && !r; i++) if (g_str_has_prefix(*i, name) && (c = strpbrk(*i, ":="))) r = g_strstrip(g_strdup(c + 1)); g_strfreev(l); g_free(t); return r;
}
static char *output(const char *cmd) { char *o = NULL; if (!g_spawn_command_line_sync(cmd, &o, NULL, NULL, NULL) || !o) return g_strdup(""); return g_strstrip(o); }
/* The graphics chip's name as it stood in the shops. The chip database (lspci) has long ones, with every card that the chip was on: "RV350 [Radeon 9550/9600/X1050 Series]".
 * So the chips of these Macs that would come out wrong have their names here; for all others the brackets' words are taken, without what says little, and never more than 28 letters */
static const struct { const char *id, *name; } chips[] = {
	{ "1002:4144", "Radeon 9700" }, { "1002:4148", "Radeon 9800" }, { "1002:4150", "Radeon 9600" }, { "1002:4151", "Radeon 9600" }, { "1002:4152", "Radeon 9600 XT" }, { "1002:4749", "Rage Pro" }, { "1002:4750", "Rage Pro" }, { "1002:4742", "Rage Pro" },
	{ "1002:4c46", "Rage Mobility 128" }, { "1002:4d46", "Rage Mobility 128" }, { "1002:4c49", "Rage LT Pro" }, { "1002:4c50", "Rage LT Pro" }, { "1002:4c4d", "Rage Mobility" }, { "1002:4c59", "Mobility Radeon" }, { "1002:4c66", "Mobility Radeon 9000" }, { "1002:4e44", "Radeon 9700 Pro" },
	{ "1002:4e48", "Radeon 9800 Pro" }, { "1002:4e4a", "Radeon 9800 XT" }, { "1002:4e50", "Mobility Radeon 9600/9700" }, { "1002:4e51", "Radeon 9600" }, { "1002:5046", "Rage 128 Pro" }, { "1002:5052", "Rage 128 Pro" }, { "1002:5144", "Radeon 7200" }, { "1002:5159", "Radeon 7000" }, { "1002:5245", "Rage 128" },
	{ "1002:5246", "Rage 128" }, { "1002:524c", "Rage 128" }, { "1002:5446", "Rage 128 Ultra" }, { "1002:514c", "Radeon 8500" }, { "1002:5157", "Radeon 7500" }, { "1002:5960", "Radeon 9200" }, { "1002:5b62", "Radeon X600" }, { "10de:0110", "GeForce2 MX" }, { "10de:0176", "GeForce4 420 Go" },
	{ "10de:0179", "GeForce4 440 Go" }, { "10de:0181", "GeForce4 MX" }, { "10de:0189", "GeForce4 MX" }, { "10de:0324", "GeForce FX Go5200" } };
static char *chip_name(const char *line)	/* a line of "lspci -nn": "... [0300]: Maker, Inc. [AMD/ATI] RV350 [Radeon 9600 Series] [1002:4150] (rev 01)" */
{
	static const char *const empty[] = { " Series", " series", " Family", " AGP", " PCIe", " PCI-E", " PCI", " Graphics Adapter", " Edition" }, *const newer[] = { "HD 6", "HD 7", "HD 8", " R5", " R7", " R9", "RX ", "Radeon Pro", "Vega", "Instinct", "FirePro" }, *const ends[] = { "Corporation ", "Corp. ", "Inc. ", "Ltd. " };
	const char *c = strstr(line, "]: "), *maker; char *t = g_strdup(c ? c + 3 : line), id[10] = "", *e, *b, *r; guint i; int n;
	for (e = t; (e = strchr(e, '[')); e++) if (strlen(e) > 10 && e[5] == ':' && e[10] == ']' && strspn(e + 1, "0123456789abcdef") == 4 && strspn(e + 6, "0123456789abcdef") == 4) { g_strlcpy(id, e + 1, sizeof id); *e = 0; break; }
	g_strchomp(t); maker = g_str_has_prefix(id, "1002") ? "ATI" : g_str_has_prefix(id, "10de") ? "NVIDIA" : NULL;
	for (i = 0; maker && i < G_N_ELEMENTS(chips); i++) if (!strcmp(chips[i].id, id)) { g_free(t); return g_strdup_printf("%s %s", maker, chips[i].name); }
	if (!*t || g_str_has_suffix(t, " Device") || !strcmp(t, "Device")) { r = *id ? g_strdup_printf("%s%schip %s", maker ? maker : "", maker ? " " : "", id) : g_strdup("not known"); g_free(t); return r; }
	/* the words in the last brackets, or what follows the maker */
	n = strlen(t); if (n && t[n - 1] == ')' && (b = strrchr(t, '(')) && b > t) { *b = 0; g_strchomp(t); n = strlen(t); }
	if (n && t[n - 1] == ']' && (b = strrchr(t, '[')) && !g_str_has_prefix(b, "[AMD/ATI]")) { t[n - 1] = 0; b++; } else if (maker && (b = strstr(t, "[AMD/ATI] "))) b += 10; else for (b = t, i = 0; i < G_N_ELEMENTS(ends); i++) if ((e = strstr(t, ends[i]))) { b = e + strlen(ends[i]); break; }
	r = g_strdup(b); g_free(t); if ((b = strchr(r, '(')) && b > r) *b = 0;
	if (maker && *maker == 'A') for (i = 0; i < G_N_ELEMENTS(newer); i++) if (strstr(r, newer[i])) maker = "AMD";
	for (i = 0; i < G_N_ELEMENTS(empty); i++) while ((b = strstr(r, empty[i])) && strchr(" /", b[strlen(empty[i])])) memmove(b, b + strlen(empty[i]), strlen(b + strlen(empty[i])) + 1);
	while ((b = strstr(r, " / "))) memmove(b, b + 1, strlen(b)), memmove(b + 1, b + 2, strlen(b + 1));
	g_strstrip(r); while (g_utf8_strlen(r, -1) > 28 && ((b = strrchr(r, '/')) || (b = strrchr(r, ' '))) && b > r) *b = 0;	/* (a list of cards loses its last ones, a long name its last words) */
	if (g_utf8_strlen(r, -1) > 28) *g_utf8_offset_to_pointer(r, 28) = 0;
	g_strstrip(r); if (!*r) { g_free(r); r = g_strdup(id); } if (maker && !g_str_has_prefix(r, maker)) { t = g_strdup_printf("%s %s", maker, r); g_free(r); r = t; } return r;
}
static void drawn(GObject *p, GAsyncResult *res, gpointer d)	/* glxinfo's answer: who draws 3D, and how much memory the chip has. The window may be closed by now */
{
	GtkWidget **w = d; char *o = NULL, *m, *t; int mb = 0;
	if (g_subprocess_communicate_utf8_finish(G_SUBPROCESS(p), res, &o, NULL, NULL) && o && w[1] && (m = strstr(o, "OpenGL renderer string: "))) {
		gboolean by_hand = strstr(m, "llvmpipe") || strstr(m, "softpipe") || strstr(m, "swrast") || strstr(m, "Software Rasterizer") || strstr(o, "Accelerated: no");
		gtk_label_set_text(GTK_LABEL(w[1]), by_hand ? "drawn by the processor" : "drawn by the graphics chip");
		if (!by_hand && w[0] && (m = strstr(o, "Video memory: ")) && (mb = atoi(m + 14)) > 0) { t = g_strdup_printf("%s, %d MB", gtk_label_get_text(GTK_LABEL(w[0])), mb); gtk_label_set_text(GTK_LABEL(w[0]), t); g_free(t); }
	} else if (w[1]) gtk_label_set_text(GTK_LABEL(w[1]), "not known");
	g_free(o); if (w[0]) g_object_remove_weak_pointer(G_OBJECT(w[0]), (gpointer *)&w[0]); if (w[1]) g_object_remove_weak_pointer(G_OBJECT(w[1]), (gpointer *)&w[1]); g_free(w);
}
static GtkWidget *about_mac(void)
{
	GtkWidget *v = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0), *g = gtk_grid_new(), *i; char *gen = output("ppc-generation"), *model = NULL, *cpu = field("/proc/cpuinfo", "cpu"), *clock = field("/proc/cpuinfo", "clock"), *mem = field("/proc/meminfo", "MemTotal"), *os = field("/etc/os-release", "PRETTY_NAME"), *f, *t; struct utsname u; GdkRGBA c; int n = 0, k; char *comma;
	gtk_style_context_get_color(gtk_widget_get_style_context(win), GTK_STATE_FLAG_NORMAL, &c); f = g_strdup_printf(DATA "/marks/%s-%s.svg", *gen ? gen : "g5", c.red > .5 ? "light" : "dark"); i = gtk_image_new_from_pixbuf(gdk_pixbuf_new_from_file_at_scale(f, 154, 84, TRUE, NULL));
	gtk_style_context_add_class(gtk_widget_get_style_context(v), "body"); gtk_widget_set_margin_top(i, 26); gtk_widget_set_margin_bottom(i, 20); gtk_box_pack_start(GTK_BOX(v), i, FALSE, FALSE, 0);
	g_file_get_contents("/proc/device-tree/model", &model, NULL, NULL); gen[0] = g_ascii_toupper(gen[0]); t = g_strdup_printf("PowerPC %s", gen); gtk_box_pack_start(GTK_BOX(v), label(t, "title", .5), FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(v), label(model ? model : "", "dim", .5), FALSE, FALSE, 0);
	uname(&u); if (cpu && (comma = strchr(cpu, ','))) *comma = 0; k = g_get_num_processors(); t = clock ? g_strdup_printf("%s%.1f GHz %s", k > 1 ? g_strdup_printf("%d x ", k) : "", atof(clock) / 1000, cpu ? cpu : "") : g_strdup(cpu ? cpu : u.machine); if (os) g_strdelimit(os, "\"", ' ');
	{ char *lspci = output("sh -c \"lspci -nn 2>/dev/null | grep -m 1 '\\[03[0-9a-f][0-9a-f]\\]'\""), *m = g_strdup_printf("%.0f MB", mem ? atof(mem) / 1024 : 0), *kernel = g_strdup_printf("Linux %s", u.release); GtkWidget **w = g_new0(GtkWidget *, 2); GSubprocess *p; int j;
	  const char *rows[6][2] = { { "Processor", t }, { "Memory", m }, { "Graphics", *lspci ? chip_name(lspci) : NULL }, { "3D", "…" }, { "System", os ? g_strstrip(os) : u.sysname }, { "Kernel", kernel } };
	  for (j = 0; j < 6; j++) if (rows[j][1]) { GtkWidget *x = label(rows[j][1], "dim", 0), *y = label(rows[j][0], "name", 1); gtk_label_set_ellipsize(GTK_LABEL(x), PANGO_ELLIPSIZE_NONE); gtk_label_set_line_wrap(GTK_LABEL(x), TRUE); gtk_label_set_max_width_chars(GTK_LABEL(x), 34); gtk_label_set_selectable(GTK_LABEL(x), FALSE);
		gtk_widget_set_valign(y, GTK_ALIGN_START); gtk_grid_attach(GTK_GRID(g), y, 0, n, 1, 1); gtk_grid_attach(GTK_GRID(g), x, 1, n++, 1, 1); if (j == 2 || j == 3) w[j - 2] = x; }
	  for (j = 0; j < 2; j++) if (w[j]) g_object_add_weak_pointer(G_OBJECT(w[j]), (gpointer *)&w[j]);
	  if ((p = g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_SILENCE, NULL, "glxinfo", "-B", NULL))) { g_subprocess_communicate_utf8_async(p, NULL, NULL, drawn, w); g_object_unref(p); } else gtk_label_set_text(GTK_LABEL(w[1]), "not known"); }
	gtk_grid_set_column_spacing(GTK_GRID(g), 12); gtk_grid_set_row_spacing(GTK_GRID(g), 5); gtk_widget_set_halign(g, GTK_ALIGN_CENTER); gtk_widget_set_margin_top(g, 20); gtk_widget_set_margin_bottom(g, 28); gtk_box_pack_start(GTK_BOX(v), g, FALSE, FALSE, 0); return v;
}
static void activate(GtkApplication *app, gpointer d)
{
	GdkMonitor *m; GdkRectangle all, r; GtkCssProvider *css; GdkScreen *scr; GdkVisual *vis; GtkWidget *body; int w = 620, h = 610;
	if (win) { if (about) gtk_window_present(GTK_WINDOW(win)); else leave(); return; }	/* (a second click on the button closes it) */
	win = gtk_application_window_new(app); g_signal_connect(win, "destroy", G_CALLBACK(gtk_widget_destroyed), &win); gtk_widget_set_name(win, about ? "ppc-about" : grid ? "ppc-grid" : "ppc-start"); scr = gtk_widget_get_screen(win);
	css = gtk_css_provider_new(); gtk_css_provider_load_from_path(css, DATA "/ppc-start.css", NULL); gtk_style_context_add_provider_for_screen(scr, GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
	g_signal_connect(win, "key-press-event", G_CALLBACK(key), NULL); m = gdk_display_get_primary_monitor(gdk_display_get_default()); if (!m) m = gdk_display_get_monitor(gdk_display_get_default(), 0); gdk_monitor_get_geometry(m, &all); gdk_monitor_get_workarea(m, &r);
	if (about) { gtk_window_set_title(GTK_WINDOW(win), "About This Mac"); gtk_window_set_skip_taskbar_hint(GTK_WINDOW(win), TRUE); gtk_window_set_resizable(GTK_WINDOW(win), FALSE); gtk_window_set_default_size(GTK_WINDOW(win), 360, -1); gtk_window_set_position(GTK_WINDOW(win), GTK_WIN_POS_CENTER); gtk_container_add(GTK_CONTAINER(win), about_mac()); gtk_widget_show_all(win); return; }
	gtk_window_set_decorated(GTK_WINDOW(win), FALSE); gtk_window_set_skip_taskbar_hint(GTK_WINDOW(win), TRUE); gtk_window_set_skip_pager_hint(GTK_WINDOW(win), TRUE); gtk_window_set_keep_above(GTK_WINDOW(win), TRUE); g_signal_connect(win, "focus-out-event", G_CALLBACK(away), NULL);
	if (grid) { gtk_window_set_title(GTK_WINDOW(win), "Programs"); gtk_window_set_type_hint(GTK_WINDOW(win), GDK_WINDOW_TYPE_HINT_NORMAL); body = program_grid(&all); gtk_window_set_default_size(GTK_WINDOW(win), all.width, all.height); gtk_window_fullscreen(GTK_WINDOW(win)); }
	else {
		gtk_window_set_title(GTK_WINDOW(win), "Start"); gtk_window_set_type_hint(GTK_WINDOW(win), GDK_WINDOW_TYPE_HINT_DIALOG); if (gdk_screen_is_composited(scr) && (vis = gdk_screen_get_rgba_visual(scr))) gtk_widget_set_visual(win, vis); else gtk_style_context_add_class(gtk_widget_get_style_context(win), "square");
		body = start_menu(); h = MIN(h, r.height - 24); w = MIN(w, r.width - 24); gtk_widget_set_size_request(body, w, h); gtk_window_set_resizable(GTK_WINDOW(win), FALSE); gtk_window_move(GTK_WINDOW(win), r.x + (r.width - w) / 2, r.y + r.height - h - 12);
	}
	gtk_container_add(GTK_CONTAINER(win), body); gtk_widget_show_all(win); gtk_window_set_focus(GTK_WINDOW(win), NULL); gtk_window_present_with_time(GTK_WINDOW(win), GDK_CURRENT_TIME);
}
int main(int argc, char **argv)
{
	GtkApplication *app; int i; for (i = 1; i < argc; i++) { if (!strcmp(argv[i], "--grid")) grid = TRUE; else if (!strcmp(argv[i], "--about")) about = TRUE; else { g_printerr("usage: ppc-start [--grid | --about]\n"); return 2; } }
	g_setenv("XDG_CURRENT_DESKTOP", "XFCE", FALSE);	/* (else programs meant only for XFCE, like its Settings, are left out when the login doesn't say it) */
	known = g_key_file_new(); g_key_file_load_from_file(known, DATA "/programs", G_KEY_FILE_NONE, NULL); if (about) g_set_prgname("ppc-about");
	app = gtk_application_new(about ? "org.ppcmaclinux.About" : grid ? "org.ppcmaclinux.Grid" : "org.ppcmaclinux.Start", 0); g_signal_connect(app, "activate", G_CALLBACK(activate), NULL); return g_application_run(G_APPLICATION(app), 1, argv);
}
