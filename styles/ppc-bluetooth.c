/* ppc-bluetooth: the window "Bluetooth": switches this Mac's chip on or off, shows the keyboards and mice that are paired or near, and pairs them. BlueZ (org.bluez on the
 * system's D-Bus) does the work; /usr/libexec/ppc/bluetooth switches, as an administrator (pkexec). GPL-2.0-or-later. */
#include <gtk/gtk.h>
#include <string.h>

#define DATA "/usr/share/ppc-styles"
#define TOOL "/usr/libexec/ppc/bluetooth"
#define AGENT "/org/ppcmaclinux/bluetooth"
#define SEARCH 60	/* seconds */
static GApplication *app; static GtkWidget *win, *sw, *state, *lists, *mine, *near_box, *near_head, *spin, *again, *others, *note, *ask, *ask_text, *ask_code, *ask_yes, *ask_no;
static GDBusConnection *bus; static GDBusObjectManager *om; static gboolean filling, running, searching, wanted, refused; static guint later, search_end, poller; static int codes; static char *busy, *shown, chip[16] = "none";
static GDBusMethodInvocation *question; static GCancellable *stop;
static void fill(void); static void search(gboolean on);

static GtkWidget *label(const char *text, const char *class) { GtkWidget *l = gtk_label_new(text); gtk_label_set_xalign(GTK_LABEL(l), 0); gtk_label_set_line_wrap(GTK_LABEL(l), TRUE); gtk_label_set_max_width_chars(GTK_LABEL(l), 52); if (class) gtk_style_context_add_class(gtk_widget_get_style_context(l), class); return l; }
static const char *tool(void) { const char *t = g_getenv("PPC_BLUETOOTH_TOOL"); return t ? t : TOOL; }	/* (for tests) */
static void say(const char *t) { if (note) { gtk_label_set_text(GTK_LABEL(note), t ? t : ""); gtk_widget_set_visible(note, t && *t); } }
static void show_now(GtkWidget *w, gboolean on) { gtk_widget_set_no_show_all(w, TRUE); gtk_widget_set_visible(w, on); }

/* what BlueZ knows about a thing: its properties, "" or 0 if it doesn't say */
static GVariant *prop(GDBusProxy *p, const char *n, const char *type) { GVariant *v = p ? g_dbus_proxy_get_cached_property(p, n) : NULL; if (v && !g_variant_is_of_type(v, G_VARIANT_TYPE(type))) { g_variant_unref(v); v = NULL; } return v; }
static char *text(GDBusProxy *p, const char *n) { GVariant *v = prop(p, n, "s"); char *t = v ? g_variant_dup_string(v, NULL) : NULL; if (!v && (v = prop(p, n, "o"))) t = g_variant_dup_string(v, NULL); if (v) g_variant_unref(v); return t; }
static gboolean yes(GDBusProxy *p, const char *n) { GVariant *v = prop(p, n, "b"); gboolean b = v && g_variant_get_boolean(v); if (v) g_variant_unref(v); return b; }
static int number(GDBusProxy *p, const char *n) { GVariant *v = p ? g_dbus_proxy_get_cached_property(p, n) : NULL; int i = 0; if (v) { if (g_variant_is_of_type(v, G_VARIANT_TYPE_BYTE)) i = g_variant_get_byte(v); else if (g_variant_is_of_type(v, G_VARIANT_TYPE_UINT16)) i = g_variant_get_uint16(v); else if (g_variant_is_of_type(v, G_VARIANT_TYPE_UINT32)) i = g_variant_get_uint32(v); g_variant_unref(v); } return i; }
static GDBusProxy *adapter(void)	/* the newest of this Mac's chips, or NULL */
{
	GList *l, *o; GDBusProxy *best = NULL; if (!om) return NULL;
	l = g_dbus_object_manager_get_objects(om);
	for (o = l; o; o = o->next) { GDBusInterface *i = g_dbus_object_get_interface(o->data, "org.bluez.Adapter1"); if (!i) continue; if (!best || number(G_DBUS_PROXY(i), "Version") > number(best, "Version")) { g_clear_object(&best); best = G_DBUS_PROXY(i); } else g_object_unref(i); }
	g_list_free_full(l, g_object_unref); return best;
}
static int kind(GDBusProxy *d)	/* 1 a keyboard, 2 a mouse or the like, 3 another thing to put in with, 0 something else */
{
	int c = number(d, "Class"), a = number(d, "Appearance"), k = 0; char *i = text(d, "Icon"); GVariant *u;
	if ((c & 0x1f00) == 0x500) k = c & 0x40 ? 1 : c & 0x80 ? 2 : 3; else if (a == 0x3c1) k = 1; else if (a == 0x3c2) k = 2; else if (a >= 0x3c0 && a <= 0x3cf) k = 3;
	if (!k && i && g_str_has_prefix(i, "input-")) k = !strcmp(i, "input-keyboard") ? 1 : !strcmp(i, "input-mouse") ? 2 : 3;
	if (!k && (u = prop(d, "UUIDs", "as"))) { const char **s = g_variant_get_strv(u, NULL); int n; for (n = 0; s[n]; n++) if (g_str_has_prefix(s[n], "00001124-") || g_str_has_prefix(s[n], "00001812-")) k = 3; g_free(s); g_variant_unref(u); }
	g_free(i); return k;
}
static GDBusProxy *device(const char *path) { GDBusInterface *i = om && path ? g_dbus_object_manager_get_interface(om, path, "org.bluez.Device1") : NULL; return i ? G_DBUS_PROXY(i) : NULL; }
static char *called(const char *path) { GDBusProxy *d = device(path); char *n = d ? text(d, "Alias") : NULL; g_clear_object(&d); return n ? n : g_strdup("the device"); }

/* the question or the code while something is being paired */
static void ask_close(void) { if (question) { g_dbus_method_invocation_return_dbus_error(question, "org.bluez.Error.Canceled", "closed"); question = NULL; } if (ask) gtk_widget_hide(ask); }
static void ask_open(const char *path, const char *what, const char *code, gboolean answer)
{
	char *n = called(path), *t; if (!win) return;
	t = g_strdup_printf(what, n); gtk_label_set_text(GTK_LABEL(ask_text), t); gtk_label_set_text(GTK_LABEL(ask_code), code); gtk_widget_set_visible(ask_yes, answer); gtk_button_set_label(GTK_BUTTON(ask_no), answer ? "No" : "Cancel"); gtk_widget_show(ask); gtk_window_present(GTK_WINDOW(win)); g_free(t); g_free(n);
	if (g_getenv("PPC_BLUETOOTH_TELL")) g_print("code %s\n", code);	/* (for tests) */
}
static void answered(GtkButton *b, gpointer d)
{
	GDBusMethodInvocation *q = question; question = NULL; refused = !d; gtk_widget_hide(ask);
	if (q) { if (d) g_dbus_method_invocation_return_value(q, NULL); else g_dbus_method_invocation_return_dbus_error(q, "org.bluez.Error.Rejected", "no"); }
	else if (busy) g_dbus_connection_call(bus, "org.bluez", busy, "org.bluez.Device1", "CancelPairing", NULL, NULL, G_DBUS_CALL_FLAGS_NO_AUTO_START, -1, NULL, NULL, NULL);
}
static void agent(GDBusConnection *c, const char *from, const char *path, const char *iface, const char *m, GVariant *p, GDBusMethodInvocation *i, gpointer d)	/* BlueZ asks */
{
	const char *o = "", *s; guint32 n; guint16 e; char t[32]; const char *type = codes ? "That wasn't it. Here is a new number for “%s”. Type it there, then press its Return key:" : "“%s” wants to be paired. Type this on it, then press its Return key:";
	if (!strcmp(m, "Cancel") || !strcmp(m, "Release")) { question = NULL; gtk_widget_hide(ask); g_dbus_method_invocation_return_value(i, NULL); return; }
	if (g_variant_n_children(p)) g_variant_get_child(p, 0, "&o", &o);
	if (g_strcmp0(o, busy)) { g_dbus_method_invocation_return_dbus_error(i, "org.bluez.Error.Rejected", "not asked for here"); return; }	/* only what was clicked here is ever paired */
	if (!strcmp(m, "DisplayPinCode")) { g_variant_get(p, "(&o&s)", &o, &s); ask_open(o, type, s, FALSE); codes++; g_dbus_method_invocation_return_value(i, NULL); }
	else if (!strcmp(m, "RequestPinCode")) { GDBusProxy *x = device(o); g_snprintf(t, sizeof t, "%04u", kind(x) == 1 ? 1000 + g_random_int_range(0, 9000) : 0); if (kind(x) == 1) { ask_open(o, type, t, FALSE); codes++; } g_clear_object(&x); g_dbus_method_invocation_return_value(i, g_variant_new("(s)", t)); }	/* (BlueZ thinks of one itself for most) */
	else if (!strcmp(m, "DisplayPasskey")) { g_variant_get(p, "(&ouq)", &o, &n, &e); g_snprintf(t, sizeof t, "%06u", n); if (!gtk_widget_get_visible(ask) || strcmp(gtk_label_get_text(GTK_LABEL(ask_code)), t)) ask_open(o, type, t, FALSE); g_dbus_method_invocation_return_value(i, NULL); }
	else if (!strcmp(m, "RequestConfirmation")) { g_variant_get(p, "(&ou)", &o, &n); g_snprintf(t, sizeof t, "%06u", n); question = i; ask_open(o, "Does “%s” show this number too?", t, TRUE); }
	else if (!strcmp(m, "RequestAuthorization") || !strcmp(m, "AuthorizeService")) g_dbus_method_invocation_return_value(i, NULL);
	else g_dbus_method_invocation_return_dbus_error(i, "org.bluez.Error.Rejected", "not possible here");
}
static const char xml[] = "<node><interface name='org.bluez.Agent1'><method name='Release'/><method name='Cancel'/><method name='RequestPinCode'><arg type='o' direction='in'/><arg type='s' direction='out'/></method>"
	"<method name='DisplayPinCode'><arg type='o' direction='in'/><arg type='s' direction='in'/></method><method name='RequestPasskey'><arg type='o' direction='in'/><arg type='u' direction='out'/></method>"
	"<method name='DisplayPasskey'><arg type='o' direction='in'/><arg type='u' direction='in'/><arg type='q' direction='in'/></method><method name='RequestConfirmation'><arg type='o' direction='in'/><arg type='u' direction='in'/></method>"
	"<method name='RequestAuthorization'><arg type='o' direction='in'/></method><method name='AuthorizeService'><arg type='o' direction='in'/><arg type='s' direction='in'/></method></interface></node>";
static const GDBusInterfaceVTable vtable = { agent, NULL, NULL, { 0 } };

/* pairing, connecting, taking away */
static const char *why(GError *e, gboolean pairing)
{
	char *n = g_dbus_error_get_remote_error(e); const char *t = pairing ? "That didn't work. Make sure that it can be found, and try once more." : "It doesn't answer. Is it switched on, and near?";
	if (g_error_matches(e, G_IO_ERROR, G_IO_ERROR_CANCELLED) || (n && strstr(n, "Canceled"))) t = NULL;
	else if (n && strstr(n, "AuthenticationFailed")) t = "The code wasn't the right one, or it didn't come. Try once more.";
	else if (n && strstr(n, "AuthenticationRejected")) t = "The device refused. If it was paired with another computer, let it forget that one first.";
	else if (n && strstr(n, "AuthenticationTimeout")) t = "The code didn't come in time. Try once more.";
	else if (n && strstr(n, "ConnectionAttemptFailed")) t = "It doesn't answer. Hold its button until its light blinks, and try once more.";
	g_free(n); return t;
}
static void over(const char *t) { g_clear_pointer(&busy, g_free); ask_close(); if (!win) return; say(t); if (wanted) search(TRUE); fill(); }
static gboolean stayed(gpointer x)	/* one that has another computer's key by now connects for a moment only */
{
	GDBusProxy *d; char *c, *t = NULL; if (!busy) return FALSE;
	d = device(busy); if (!d || !yes(d, "Connected")) { c = called(busy); t = g_strdup_printf("“%s” didn't stay connected. If another computer has used it since, remove it here and pair it again.", c); g_free(c); }
	over(t); g_free(t); g_clear_object(&d); return FALSE;
}
static void connected(GObject *s, GAsyncResult *r, gpointer first)
{
	GError *e = NULL; GVariant *v = g_dbus_connection_call_finish(G_DBUS_CONNECTION(s), r, &e); char *n = e ? g_dbus_error_get_remote_error(e) : NULL, *c, *t = NULL; GDBusProxy *d = device(busy);
	if (v) g_variant_unref(v);
	if (!first && d && (!e || yes(d, "Connected"))) g_timeout_add(2500, stayed, NULL);
	else if (d && (!e || yes(d, "Connected") || (n && (strstr(n, "AlreadyConnected") || strstr(n, "InProgress"))))) { c = called(busy); if (first) t = g_strdup_printf("“%s” is paired. From now on it connects by itself.", c); g_free(c); over(t); }
	else over(first ? "It is paired, but didn't connect. Press one of its keys or buttons." : why(e, FALSE));
	g_clear_object(&d); g_free(n); g_free(t); g_clear_error(&e);
}
static void connect_it(gboolean first) { g_dbus_connection_call(bus, "org.bluez", busy, "org.bluez.Device1", "Connect", NULL, NULL, G_DBUS_CALL_FLAGS_NO_AUTO_START, 40000, stop, connected, GINT_TO_POINTER(first)); }
static void paired(GObject *s, GAsyncResult *r, gpointer x)
{
	GError *e = NULL; GVariant *v = g_dbus_connection_call_finish(G_DBUS_CONNECTION(s), r, &e); char *n = e ? g_dbus_error_get_remote_error(e) : NULL; if (v) g_variant_unref(v);
	if (e && !(n && strstr(n, "AlreadyExists"))) { over(refused ? NULL : why(e, TRUE)); g_free(n); g_error_free(e); return; }
	g_free(n); g_clear_error(&e); question = NULL; if (ask) gtk_widget_hide(ask);	/* trusted: it may come back by itself, also at the login window */
	g_dbus_connection_call(bus, "org.bluez", busy, "org.freedesktop.DBus.Properties", "Set", g_variant_new("(ssv)", "org.bluez.Device1", "Trusted", g_variant_new_boolean(TRUE)), NULL, G_DBUS_CALL_FLAGS_NO_AUTO_START, -1, NULL, NULL, NULL); connect_it(TRUE);
}
static void begin(const char *path) { refused = FALSE; codes = 0; g_free(busy); busy = g_strdup(path); say(NULL); search(FALSE); fill(); }
static void pair(GtkButton *b, gpointer path) { if (busy) return; begin(path); g_dbus_connection_call(bus, "org.bluez", busy, "org.bluez.Device1", "Pair", NULL, NULL, G_DBUS_CALL_FLAGS_NO_AUTO_START, 120000, stop, paired, NULL); }
static void left(GObject *s, GAsyncResult *r, gpointer x) { GError *e = NULL; GVariant *v = g_dbus_connection_call_finish(G_DBUS_CONNECTION(s), r, &e); if (v) g_variant_unref(v); over(e ? "That didn't work." : NULL); g_clear_error(&e); }
static void turn(GtkButton *b, gpointer path) { GDBusProxy *d; if (busy) return; d = device(path); begin(path); if (d && yes(d, "Connected")) g_dbus_connection_call(bus, "org.bluez", busy, "org.bluez.Device1", "Disconnect", NULL, NULL, G_DBUS_CALL_FLAGS_NO_AUTO_START, 20000, stop, left, NULL); else connect_it(FALSE); g_clear_object(&d); }
static void away(GtkButton *b, gpointer path)
{
	GtkWidget *q; char *n, *of, *p; GDBusProxy *d; if (busy) return;
	p = g_strdup(path); n = called(p); q = gtk_message_dialog_new(GTK_WINDOW(win), GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT, GTK_MESSAGE_QUESTION, GTK_BUTTONS_NONE, "Remove “%s”?", n); gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(q), "It stops working with this Mac, until it is paired again.");
	gtk_dialog_add_buttons(GTK_DIALOG(q), "Cancel", GTK_RESPONSE_CANCEL, "Remove", GTK_RESPONSE_YES, NULL); gtk_dialog_set_default_response(GTK_DIALOG(q), GTK_RESPONSE_CANCEL);
	if (gtk_dialog_run(GTK_DIALOG(q)) == GTK_RESPONSE_YES && win && (d = device(p))) { of = text(d, "Adapter"); g_object_unref(d); begin(p); g_dbus_connection_call(bus, "org.bluez", of, "org.bluez.Adapter1", "RemoveDevice", g_variant_new("(o)", p), NULL, G_DBUS_CALL_FLAGS_NO_AUTO_START, 20000, stop, left, NULL); g_free(of); }
	gtk_widget_destroy(q); g_free(n); g_free(p);
}

/* looking around: a minute at a time, because a connected mouse stutters meanwhile */
static gboolean search_over(gpointer d) { search_end = 0; search(FALSE); wanted = FALSE; fill(); return G_SOURCE_REMOVE; }
static void search(gboolean on)
{
	GDBusProxy *a = adapter(); if (search_end) { g_source_remove(search_end); search_end = 0; }
	if (a && on != searching) g_dbus_connection_call(bus, "org.bluez", g_dbus_proxy_get_object_path(a), "org.bluez.Adapter1", on ? "StartDiscovery" : "StopDiscovery", NULL, NULL, G_DBUS_CALL_FLAGS_NO_AUTO_START, -1, NULL, NULL, NULL);
	searching = a && on; if (on) wanted = TRUE; if (searching) search_end = g_timeout_add_seconds(SEARCH, search_over, NULL); g_clear_object(&a);
}
static void search_again(GtkButton *b, gpointer d) { say(NULL); if (!busy) search(TRUE); fill(); }

/* the lists */
static GtkWidget *row(GDBusProxy *d, gboolean own)
{
	const char *path = g_dbus_proxy_get_object_path(d); GtkWidget *h = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12), *v = gtk_box_new(GTK_ORIENTATION_VERTICAL, 1), *b; int k = kind(d), p; char *n = text(d, "Alias"), *t; gboolean on = yes(d, "Connected"), mine_now = busy && !strcmp(busy, path); GDBusInterface *bat = g_dbus_object_manager_get_interface(om, path, "org.bluez.Battery1");
	gtk_style_context_add_class(gtk_widget_get_style_context(h), "line"); gtk_box_pack_start(GTK_BOX(h), gtk_image_new_from_icon_name(k == 1 ? "input-keyboard" : k == 2 ? "input-mouse" : "ppc-bluetooth", GTK_ICON_SIZE_DND), FALSE, FALSE, 0); gtk_widget_set_valign(v, GTK_ALIGN_CENTER);
	b = label(n ? n : "Without a name", NULL); gtk_label_set_line_wrap(GTK_LABEL(b), FALSE); gtk_label_set_ellipsize(GTK_LABEL(b), PANGO_ELLIPSIZE_END); gtk_label_set_max_width_chars(GTK_LABEL(b), 26); gtk_box_pack_start(GTK_BOX(v), b, FALSE, FALSE, 0);
	p = bat ? number(G_DBUS_PROXY(bat), "Percentage") : 0; t = mine_now ? g_strdup(own ? "One moment…" : "Pairing…") : !own ? g_strdup(k == 1 ? "Keyboard" : k == 2 ? "Mouse" : "Input device") : on && p ? g_strdup_printf("Connected, battery %d%%", p) : g_strdup(on ? "Connected" : "Not connected");
	b = label(t, "dim"); gtk_label_set_max_width_chars(GTK_LABEL(b), 26); gtk_box_pack_start(GTK_BOX(v), b, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(h), v, TRUE, TRUE, 0); g_free(t); g_free(n); if (bat) g_object_unref(bat);
	if (own) { b = gtk_button_new_with_label("Remove"); gtk_widget_set_valign(b, GTK_ALIGN_CENTER); g_signal_connect_data(b, "clicked", G_CALLBACK(away), g_strdup(path), (GClosureNotify)(void (*)(void))g_free, 0); gtk_widget_set_sensitive(b, !busy); gtk_box_pack_end(GTK_BOX(h), b, FALSE, FALSE, 0); }
	b = gtk_button_new_with_label(!own ? "Pair" : on ? "Disconnect" : "Connect"); gtk_widget_set_valign(b, GTK_ALIGN_CENTER); g_signal_connect_data(b, "clicked", G_CALLBACK(own ? turn : pair), g_strdup(path), (GClosureNotify)(void (*)(void))g_free, 0); gtk_widget_set_sensitive(b, !busy); gtk_box_pack_end(GTK_BOX(h), b, FALSE, FALSE, 0); return h;
}
static int order(gconstpointer a, gconstpointer b) { return g_strcmp0(g_dbus_proxy_get_object_path((gpointer)a), g_dbus_proxy_get_object_path((gpointer)b)); }
static void empty(GtkWidget *box) { GList *l = gtk_container_get_children(GTK_CONTAINER(box)), *o; for (o = l; o; o = o->next) gtk_widget_destroy(o->data); g_list_free(l); }
static void put(GtkWidget *box, GtkWidget *w) { GList *l = gtk_container_get_children(GTK_CONTAINER(box)); if (l) gtk_box_pack_start(GTK_BOX(box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 0); g_list_free(l); gtk_box_pack_start(GTK_BOX(box), w, FALSE, FALSE, 0); }
static const char *version(int v) { static const char *n[] = { "1.0", "1.1", "1.2", "2.0", "2.1", "3.0", "4.0", "4.1", "4.2", "5.0", "5.1", "5.2", "5.3", "5.4" }; return v < (int)G_N_ELEMENTS(n) ? n[v] : "5.4 or newer"; }
static gboolean fill_now(gpointer x)	/* everything that is known, into the window; the lists only if something in them is new */
{
	GDBusProxy *a; GList *l = NULL, *o, *own = NULL, *around = NULL; GString *s; int more = 0; char *t, *h; gboolean up; later = 0; if (!win) return G_SOURCE_REMOVE;
	a = adapter(); up = a && yes(a, "Powered"); filling = TRUE; if (!running) gtk_switch_set_active(GTK_SWITCH(sw), a != NULL); filling = FALSE; gtk_widget_set_sensitive(sw, !running && !busy && (a || strcmp(chip, "none")));
	if (a) t = g_strdup_printf("On. This Mac's chip speaks Bluetooth %s.%s", version(number(a, "Version")), number(a, "Version") < 6 ? " Some newer keyboards and mice need 4.0 (\"Low Energy\"): they work with a newer USB adapter." : "");
	else t = g_strdup(running ? "One moment…" : !strcmp(chip, "none") ? "No Bluetooth chip was found in this Mac. A USB adapter adds one." : !strcmp(chip, "posing") ? "Off. A Bluetooth keyboard or mouse that Mac OS X knows on this Mac may work without it: the chip then passes itself off as a USB keyboard." : "Off.");
	gtk_label_set_text(GTK_LABEL(state), t); g_free(t); gtk_widget_set_visible(lists, up);
	s = g_string_new(NULL); if (om && up) l = g_dbus_object_manager_get_objects(om);
	for (o = l; o; o = o->next) {
		GDBusInterface *i = g_dbus_object_get_interface(o->data, "org.bluez.Device1"); GDBusProxy *d; char *of; int k; if (!i) continue; d = G_DBUS_PROXY(i); k = kind(d); of = text(d, "Adapter"); h = text(d, "Name");
		if (yes(d, "Paired") && !(busy && !strcmp(busy, g_dbus_proxy_get_object_path(d)) && ask && gtk_widget_get_visible(ask))) own = g_list_insert_sorted(own, g_object_ref(d), order); else if (!g_strcmp0(of, g_dbus_proxy_get_object_path(a)) && h) { if (k) around = g_list_insert_sorted(around, g_object_ref(d), order); else more++; }
		g_free(h); g_free(of); g_object_unref(i);
	}
	g_list_free_full(l, g_object_unref);
	for (o = own; o; o = o->next) { GDBusInterface *b = g_dbus_object_manager_get_interface(om, g_dbus_proxy_get_object_path(o->data), "org.bluez.Battery1"); h = text(o->data, "Alias"); g_string_append_printf(s, "own %s %s %d %d %d\n", g_dbus_proxy_get_object_path(o->data), h, yes(o->data, "Connected"), kind(o->data), b ? number(G_DBUS_PROXY(b), "Percentage") : -1); g_free(h); if (b) g_object_unref(b); }
	for (o = around; o; o = o->next) { h = text(o->data, "Alias"); g_string_append_printf(s, "near %s %s %d\n", g_dbus_proxy_get_object_path(o->data), h, kind(o->data)); g_free(h); }
	g_string_append_printf(s, "busy %s, %d more, looking %d", busy ? busy : "-", more, searching);
	if (g_strcmp0(s->str, shown)) {
		g_free(shown); shown = g_strdup(s->str); empty(mine); empty(near_box); for (o = own; o; o = o->next) put(mine, row(o->data, TRUE)); for (o = around; o; o = o->next) put(near_box, row(o->data, FALSE));
		if (!own) put(mine, g_object_new(GTK_TYPE_LABEL, "label", "Nothing is paired yet.", "margin", 12, "xalign", 0.0, NULL));
		if (!around) put(near_box, g_object_new(GTK_TYPE_LABEL, "label", searching ? "Hold the button of the keyboard or mouse until its light blinks. Then it shows up here." : "No keyboard or mouse was found.", "margin", 12, "xalign", 0.0, "wrap", TRUE, "max-width-chars", 52, NULL));
		t = more ? g_strdup_printf(more == 1 ? "One other device is near. It is no keyboard or mouse." : "%d other devices are near. They are no keyboards or mice.", more) : g_strdup(""); gtk_label_set_text(GTK_LABEL(others), t); g_free(t); gtk_widget_show_all(mine); gtk_widget_show_all(near_box); gtk_widget_set_visible(others, more > 0); gtk_widget_set_visible(again, !searching && !busy); gtk_widget_set_visible(spin, searching); if (searching) gtk_spinner_start(GTK_SPINNER(spin)); else gtk_spinner_stop(GTK_SPINNER(spin));
		if (g_getenv("PPC_BLUETOOTH_TELL")) g_print("%s\n", s->str);	/* (for tests) */
	}
	g_string_free(s, TRUE); g_list_free_full(own, g_object_unref); g_list_free_full(around, g_object_unref);
	if (up && !searching && !busy && !wanted && !search_end && !g_object_get_data(G_OBJECT(win), "looked")) { g_object_set_data(G_OBJECT(win), "looked", win); g_dbus_connection_call(bus, "org.bluez", "/org/bluez", "org.bluez.AgentManager1", "RegisterAgent", g_variant_new("(os)", AGENT, "KeyboardDisplay"), NULL, G_DBUS_CALL_FLAGS_NO_AUTO_START, -1, NULL, NULL, NULL); g_dbus_connection_call(bus, "org.bluez", "/org/bluez", "org.bluez.AgentManager1", "RequestDefaultAgent", g_variant_new("(o)", AGENT), NULL, G_DBUS_CALL_FLAGS_NO_AUTO_START, -1, NULL, NULL, NULL); search(TRUE); fill(); }
	if (!a) { g_object_set_data(G_OBJECT(win), "looked", NULL); searching = wanted = FALSE; if (search_end) { g_source_remove(search_end); search_end = 0; } }
	g_clear_object(&a); return G_SOURCE_REMOVE;
}
static void fill(void) { if (win && !later) later = g_timeout_add(120, fill_now, NULL); }
static void read_chip(void) { const char *cmd[] = { tool(), "show", NULL }; char *o = NULL, *l; g_spawn_sync(NULL, (char **)cmd, NULL, G_SPAWN_STDERR_TO_DEV_NULL, NULL, NULL, &o, NULL, NULL, NULL); if (o && (l = strstr(o, "chip "))) sscanf(l, "chip %15s", chip); g_free(o); }
static gboolean look(gpointer d) { char was[16]; GDBusProxy *a = adapter(); if (!a && !running) { strcpy(was, chip); read_chip(); if (strcmp(was, chip)) fill(); } g_clear_object(&a); return G_SOURCE_CONTINUE; }	/* (a USB adapter may be put in) */

/* the switch */
static void switched_over(GObject *p, GAsyncResult *r, gpointer d)
{
	GError *e = NULL; int code; char *err = NULL; g_subprocess_communicate_utf8_finish(G_SUBPROCESS(p), r, NULL, &err, &e); code = e ? -1 : g_subprocess_get_if_exited(G_SUBPROCESS(p)) ? g_subprocess_get_exit_status(G_SUBPROCESS(p)) : -1; running = FALSE; read_chip();
	say(code == 126 || code == 127 ? "Nothing was changed." : code && err && strstr(err, "stays a USB") ? "This chip can't be switched over: it stays a USB keyboard and mouse. A USB adapter works instead." : code ? "It couldn't be switched." : NULL); if (code > 0 && code < 126 && err) g_printerr("%s", err);
	fill(); g_clear_error(&e); g_free(err); g_application_release(app);
}
static void switched(GtkSwitch *s, GParamSpec *x, gpointer d)
{
	gboolean on = gtk_switch_get_active(s); GSubprocess *p; GtkWidget *q; int r; if (filling || running) return;
	if (on && !strcmp(chip, "posing")) {
		q = gtk_message_dialog_new(GTK_WINDOW(win), GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT, GTK_MESSAGE_QUESTION, GTK_BUTTONS_NONE, "Is a USB keyboard or mouse at hand?"); gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(q), "A Bluetooth keyboard or mouse that works at this moment stops, and has to be paired here anew. Until then only one with a cable works.");
		gtk_dialog_add_buttons(GTK_DIALOG(q), "Cancel", GTK_RESPONSE_CANCEL, "Switch On", GTK_RESPONSE_YES, NULL); gtk_dialog_set_default_response(GTK_DIALOG(q), GTK_RESPONSE_YES); r = gtk_dialog_run(GTK_DIALOG(q)); gtk_widget_destroy(q); if (!win) return; if (r != GTK_RESPONSE_YES) { fill(); return; } }
	p = g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_SILENCE | G_SUBPROCESS_FLAGS_STDERR_PIPE, NULL, "pkexec", tool(), on ? "on" : "off", NULL); if (!p) { say("It couldn't be switched: pkexec is missing."); fill(); return; }
	running = TRUE; say("Waiting for the password…"); gtk_widget_set_sensitive(sw, FALSE); g_application_hold(app); g_subprocess_communicate_utf8_async(p, NULL, NULL, switched_over, NULL); g_object_unref(p);
}

static void managed(GObject *s, GAsyncResult *r, gpointer d)
{
	GError *e = NULL; om = g_dbus_object_manager_client_new_for_bus_finish(r, &e); if (!om) { say("The system's D-Bus doesn't answer."); g_clear_error(&e); return; }
	g_signal_connect(om, "object-added", G_CALLBACK(fill), NULL); g_signal_connect(om, "object-removed", G_CALLBACK(fill), NULL); g_signal_connect(om, "interface-added", G_CALLBACK(fill), NULL); g_signal_connect(om, "interface-removed", G_CALLBACK(fill), NULL); g_signal_connect(om, "interface-proxy-properties-changed", G_CALLBACK(fill), NULL); g_signal_connect(om, "notify::name-owner", G_CALLBACK(fill), NULL); fill();
}
static gboolean back(GtkWidget *w, GdkEventFocus *e, gpointer d) { if (running) say("One moment…"); return FALSE; }	/* (the password is given) */
static gboolean key(GtkWidget *w, GdkEventKey *e, gpointer d) { if (e->keyval != GDK_KEY_Escape) return FALSE; gtk_window_close(GTK_WINDOW(w)); return TRUE; }
static void gone(GtkWidget *w, gpointer d) { win = ask = note = NULL; if (busy && bus) g_dbus_connection_call_sync(bus, "org.bluez", busy, "org.bluez.Device1", "CancelPairing", NULL, NULL, G_DBUS_CALL_FLAGS_NO_AUTO_START, 2000, NULL, NULL); if (later) { g_source_remove(later); later = 0; } if (poller) { g_source_remove(poller); poller = 0; } }
#define DOCK 78	/* (the Mac look's Dock lies over windows, and says nothing of its place) */
static gboolean fit(gpointer d)	/* the window grows with its lists: it stays on the screen */
{
	GdkRectangle a, f; GdkWindow *w = win ? gtk_widget_get_window(win) : NULL; if (!w) return G_SOURCE_REMOVE;
	gdk_monitor_get_workarea(gdk_display_get_monitor_at_window(gdk_window_get_display(w), w), &a); a.height -= DOCK; gdk_window_get_frame_extents(w, &f); if (f.y + f.height > a.y + a.height) gtk_window_move(GTK_WINDOW(win), f.x, MAX(a.y, a.y + (a.height - f.height) / 2)); return G_SOURCE_REMOVE;
}
static void sized(GtkWidget *w, GdkRectangle *r, gpointer d) { static int was; if (r->height > was) g_timeout_add(60, fit, NULL); was = r->height; }
static GtkWidget *lines(GtkWidget *in) { GtkWidget *b = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0); gtk_style_context_add_class(gtk_widget_get_style_context(b), "lines"); gtk_box_pack_start(GTK_BOX(in), b, FALSE, FALSE, 0); return b; }
static void activate(GApplication *a, gpointer x)
{
	GtkWidget *v, *b, *h, *c, *l, *in; GtkCssProvider *css; GDBusNodeInfo *n; GdkMonitor *m; GdkRectangle screen = { 0, 0, 1024, 768 };
	if (win) { gtk_window_present(GTK_WINDOW(win)); return; }
	app = a; stop = g_cancellable_new(); win = gtk_application_window_new(GTK_APPLICATION(a)); g_signal_connect(win, "destroy", G_CALLBACK(gone), NULL); g_signal_connect(win, "focus-in-event", G_CALLBACK(back), NULL); g_signal_connect(win, "size-allocate", G_CALLBACK(sized), NULL); g_signal_connect(win, "key-press-event", G_CALLBACK(key), NULL); gtk_widget_set_name(win, "ppc-appearance");
	gtk_window_set_title(GTK_WINDOW(win), "Bluetooth"); gtk_window_set_icon_name(GTK_WINDOW(win), "ppc-bluetooth"); gtk_window_set_position(GTK_WINDOW(win), GTK_WIN_POS_CENTER); gtk_window_set_resizable(GTK_WINDOW(win), FALSE);
	css = gtk_css_provider_new(); gtk_css_provider_load_from_path(css, DATA "/ppc-start.css", NULL); gtk_style_context_add_provider_for_screen(gtk_widget_get_screen(win), GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
	v = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0); gtk_style_context_add_class(gtk_widget_get_style_context(v), "body"); gtk_container_add(GTK_CONTAINER(win), v); gtk_widget_set_size_request(v, 520, -1);
	b = lines(v); h = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 18); gtk_style_context_add_class(gtk_widget_get_style_context(h), "line"); c = gtk_box_new(GTK_ORIENTATION_VERTICAL, 3); l = label("Bluetooth", NULL); sw = gtk_switch_new(); gtk_label_set_mnemonic_widget(GTK_LABEL(l), sw); state = label("", "dim");
	gtk_box_pack_start(GTK_BOX(c), l, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(c), state, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(h), c, TRUE, TRUE, 0); gtk_widget_set_valign(sw, GTK_ALIGN_CENTER); gtk_box_pack_end(GTK_BOX(h), sw, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(b), h, FALSE, FALSE, 0); g_signal_connect(sw, "notify::active", G_CALLBACK(switched), NULL);
	ask = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6); gtk_style_context_add_class(gtk_widget_get_style_context(ask), "ask"); ask_text = label("", NULL); gtk_label_set_xalign(GTK_LABEL(ask_text), 0.5); gtk_label_set_justify(GTK_LABEL(ask_text), GTK_JUSTIFY_CENTER); ask_code = gtk_label_new(""); gtk_style_context_add_class(gtk_widget_get_style_context(ask_code), "code"); gtk_label_set_selectable(GTK_LABEL(ask_code), FALSE);
	h = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8); gtk_widget_set_halign(h, GTK_ALIGN_CENTER); ask_no = gtk_button_new_with_label("Cancel"); ask_yes = gtk_button_new_with_label("Yes"); gtk_widget_set_can_focus(ask_no, FALSE); gtk_widget_set_can_focus(ask_yes, FALSE); g_signal_connect(ask_no, "clicked", G_CALLBACK(answered), NULL); g_signal_connect(ask_yes, "clicked", G_CALLBACK(answered), sw); gtk_box_pack_start(GTK_BOX(h), ask_no, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(h), ask_yes, FALSE, FALSE, 0);	/* (no focus: the code's own Return must not press them) */
	gtk_box_pack_start(GTK_BOX(ask), ask_text, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(ask), ask_code, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(ask), h, FALSE, FALSE, 0); gtk_widget_show_all(ask); show_now(ask, FALSE); gtk_box_pack_start(GTK_BOX(v), ask, FALSE, FALSE, 0);
	note = label("", "note"); show_now(note, FALSE); gtk_box_pack_start(GTK_BOX(v), note, FALSE, FALSE, 0);
	m = gdk_display_get_primary_monitor(gtk_widget_get_display(win)); if (!m) m = gdk_display_get_monitor(gtk_widget_get_display(win), 0); if (m) gdk_monitor_get_workarea(m, &screen);
	lists = gtk_scrolled_window_new(NULL, NULL); gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(lists), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC); gtk_scrolled_window_set_propagate_natural_height(GTK_SCROLLED_WINDOW(lists), TRUE); gtk_scrolled_window_set_max_content_height(GTK_SCROLLED_WINDOW(lists), MAX(200, screen.height - 340));
	in = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0); gtk_container_add(GTK_CONTAINER(lists), in); l = label("Paired with this Mac", "heading"); gtk_box_pack_start(GTK_BOX(in), l, FALSE, FALSE, 0); mine = lines(in);
	near_head = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6); gtk_box_pack_start(GTK_BOX(near_head), label("Near", "heading"), FALSE, FALSE, 0); spin = gtk_spinner_new(); gtk_box_pack_start(GTK_BOX(near_head), spin, FALSE, FALSE, 0); again = gtk_button_new_with_label("Search Again"); gtk_widget_set_valign(again, GTK_ALIGN_CENTER); g_signal_connect(again, "clicked", G_CALLBACK(search_again), NULL); gtk_box_pack_end(GTK_BOX(near_head), again, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(in), near_head, FALSE, FALSE, 0); near_box = lines(in); others = label("", "note"); gtk_box_pack_start(GTK_BOX(in), others, FALSE, FALSE, 0); gtk_widget_show_all(lists); show_now(lists, FALSE); gtk_box_pack_start(GTK_BOX(v), lists, FALSE, FALSE, 0);
	read_chip(); bus = g_bus_get_sync(G_BUS_TYPE_SYSTEM, NULL, NULL); if (!bus) say("The system's D-Bus doesn't answer.");
	else { n = g_dbus_node_info_new_for_xml(xml, NULL); g_dbus_connection_register_object(bus, AGENT, n->interfaces[0], &vtable, NULL, NULL, NULL); g_dbus_node_info_unref(n); g_dbus_object_manager_client_new_for_bus(G_BUS_TYPE_SYSTEM, G_DBUS_OBJECT_MANAGER_CLIENT_FLAGS_DO_NOT_AUTO_START, "org.bluez", "/", NULL, NULL, NULL, NULL, managed, NULL); }
	poller = g_timeout_add_seconds(3, look, NULL); fill_now(NULL); gtk_widget_show_all(win); gtk_window_present(GTK_WINDOW(win));
}
int main(int argc, char **argv)
{
	GtkApplication *a; g_set_prgname("ppc-bluetooth"); setvbuf(stdout, NULL, _IOLBF, 0); a = gtk_application_new("org.ppcmaclinux.Bluetooth", 0); g_signal_connect(a, "activate", G_CALLBACK(activate), NULL); return g_application_run(G_APPLICATION(a), argc, argv);
}
