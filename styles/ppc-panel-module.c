/* ppc-panel-module: a GTK 3 module for the panel. The Mac style's menu bar shows the programs' menus; GTK underlines each name's shortcut letter there all the time,
 * because the panel never gets the keyboard. This turns that off, as in every other window. And where windows can't be see-through (no window effects, as on a Mac
 * without its graphics driver: root/usr/libexec/ppc/frames), it cuts the round corners out of the Dock, which would be black otherwise. GPL-2.0-or-later. */
#include <gtk/gtk.h>
#include <gmodule.h>
#include <string.h>
static void corners(GtkWidget *w)
{
	int r = 0, W = gtk_widget_get_allocated_width(w), H = gtk_widget_get_allocated_height(w), x, y; GtkStyleContext *c = gtk_widget_get_style_context(w); cairo_region_t *all;
	gtk_style_context_get(c, gtk_style_context_get_state(c), "border-radius", &r, NULL);
	if (r < 1 || W < 2 * r || H < 2 * r || gdk_screen_is_composited(gtk_widget_get_screen(w))) { gtk_widget_shape_combine_region(w, NULL); return; }
	for (all = cairo_region_create(), y = 0; y < H; y++) {
		double d = y < r ? r - y - .5 : y >= H - r ? y - (H - r) + .5 : 0;
		for (x = 0; d > 0 && x < r && (r - x - .5) * (r - x - .5) + d * d > (double)r * r; x++) ;
		cairo_region_union_rectangle(all, &(cairo_rectangle_int_t){x, y, W - 2 * x, 1});
	}
	gtk_widget_shape_combine_region(w, all); cairo_region_destroy(all);
}
static void sized(GtkWidget *w, GdkRectangle *a, gpointer d) { corners(w); }
static void changed(GtkWidget *w, gpointer d) { if (gtk_widget_get_realized(w)) corners(w); }
static gboolean mapped(GSignalInvocationHint *h, guint n, const GValue *v, gpointer d)
{
	GObject *o = g_value_get_object(v);
	if (GTK_IS_WINDOW(o)) gtk_window_set_mnemonics_visible(GTK_WINDOW(o), FALSE);
	if (GTK_IS_WINDOW(o) && strstr(G_OBJECT_TYPE_NAME(o), "PanelWindow") && !g_object_get_data(o, "ppc-corners")) {
		g_object_set_data(o, "ppc-corners", o); g_signal_connect_after(o, "size-allocate", G_CALLBACK(sized), NULL);
		g_signal_connect_after(o, "style-updated", G_CALLBACK(changed), NULL); g_signal_connect_after(o, "composited-changed", G_CALLBACK(changed), NULL); corners(GTK_WIDGET(o));
	}
	return TRUE;
}
G_MODULE_EXPORT void gtk_module_init(gint *argc, gchar ***argv)
{
	const char *n = g_get_prgname();
	if (n && (strstr(n, "xfce4-panel") || strstr(n, "wrapper"))) { g_type_class_ref(GTK_TYPE_WINDOW); g_signal_add_emission_hook(g_signal_lookup("map", GTK_TYPE_WIDGET), 0, mapped, NULL, NULL); }
}
