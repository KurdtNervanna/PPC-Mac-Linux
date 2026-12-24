/* ppc-set [-r] FILE...: hands XFCE's settings keeper (xfconfd) what is in these settings files (its own format), in one go; -r: what isn't in them goes.
 * So nothing has to be restarted, and the open programs load their look once. xfconf-query would be a new program for every setting, and the programs
 * would load their look again after each: too much for a G4. GPL-2.0-or-later. */
#include <gio/gio.h>
#include <stdlib.h>
#include <string.h>

static GDBusConnection *bus;
static gboolean reset;
static char *channel;
static GString *path;	/* the property we are in: /panels/panel-1/size */
static GVariantBuilder *list;	/* its values, when it's a list */

static void call(const char *method, GVariant *args) { g_dbus_connection_call(bus, "org.xfce.Xfconf", "/org/xfce/Xfconf", "org.xfce.Xfconf", method, args, NULL, G_DBUS_CALL_FLAGS_NONE, -1, NULL, NULL, NULL); }
static GVariant *value(const char *type, const char *v)
{
	if (!strcmp(type, "bool")) return g_variant_new_boolean(!strcmp(v, "true"));
	if (!strcmp(type, "int")) return g_variant_new_int32(atoi(v));
	if (!strcmp(type, "uint")) return g_variant_new_uint32(strtoul(v, NULL, 10));
	if (!strcmp(type, "double")) return g_variant_new_double(g_ascii_strtod(v, NULL));
	return g_variant_new_string(v);
}
static void finish(void)	/* the list is complete: its values come before its own properties */
{
	if (list) { call("SetProperty", g_variant_new("(ssv)", channel, path->str, g_variant_builder_end(list))); g_variant_builder_unref(list); list = NULL; }
}
static void start(GMarkupParseContext *c, const char *element, const char **names, const char **values, gpointer d, GError **e)
{
	const char *name = "", *type = "", *v = NULL; int i;
	for (i = 0; names[i]; i++) if (!strcmp(names[i], "name")) name = values[i]; else if (!strcmp(names[i], "type")) type = values[i]; else if (!strcmp(names[i], "value")) v = values[i];
	if (!strcmp(element, "channel")) { g_free(channel); channel = g_strdup(name); g_string_truncate(path, 0); if (reset) call("ResetProperty", g_variant_new("(ssb)", channel, "/", TRUE)); }
	else if (!strcmp(element, "property")) { finish(); g_string_append_printf(path, "/%s", name); if (!strcmp(type, "array")) list = g_variant_builder_new(G_VARIANT_TYPE("av")); else if (v) call("SetProperty", g_variant_new("(ssv)", channel, path->str, value(type, v))); }
	else if (!strcmp(element, "value") && list && v) g_variant_builder_add(list, "v", value(type, v));
}
static void end(GMarkupParseContext *c, const char *element, gpointer d, GError **e)
{
	if (strcmp(element, "property")) return;
	finish();
	g_string_truncate(path, strrchr(path->str, '/') - path->str);
}
int main(int argc, char **argv)
{
	GMarkupParser p = { start, end, NULL, NULL, NULL }; GMarkupParseContext *c; GError *e = NULL; char *t; gsize n; int i, bad = 0;
	if (!(bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &e))) { g_printerr("ppc-set: %s\n", e->message); return 1; }
	path = g_string_new(NULL);
	for (i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "-r")) { reset = TRUE; continue; }
		c = g_markup_parse_context_new(&p, 0, NULL, NULL);
		if (!g_file_get_contents(argv[i], &t, &n, &e) || !g_markup_parse_context_parse(c, t, n, &e)) { g_printerr("ppc-set: %s: %s\n", argv[i], e->message); g_clear_error(&e); bad = 1; }
		g_markup_parse_context_free(c);
	}
	if (!g_dbus_connection_call_sync(bus, "org.xfce.Xfconf", "/org/xfce/Xfconf", "org.xfce.Xfconf", "ListChannels", NULL, NULL, G_DBUS_CALL_FLAGS_NONE, 60000, NULL, &e)) { g_printerr("ppc-set: %s\n", e->message); return 1; }	/* (answered after all the others) */
	return bad;
}
