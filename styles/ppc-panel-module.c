/* ppc-panel-module: a GTK 3 module for the panel. The Mac style's menu bar shows the programs' menus; GTK underlines each name's shortcut letter there all the time,
 * because the panel never gets the keyboard. This turns that off, as in every other window. GPL-2.0-or-later. */
#include <gtk/gtk.h>
#include <gmodule.h>
#include <string.h>
static gboolean mapped(GSignalInvocationHint *h, guint n, const GValue *v, gpointer d) { GObject *o = g_value_get_object(v); if (GTK_IS_WINDOW(o)) gtk_window_set_mnemonics_visible(GTK_WINDOW(o), FALSE); return TRUE; }
G_MODULE_EXPORT void gtk_module_init(gint *argc, gchar ***argv)
{
	const char *n = g_get_prgname();
	if (n && (strstr(n, "xfce4-panel") || strstr(n, "wrapper"))) { g_type_class_ref(GTK_TYPE_WINDOW); g_signal_add_emission_hook(g_signal_lookup("map", GTK_TYPE_WIDGET), 0, mapped, NULL, NULL); }
}
