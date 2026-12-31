/* ppc-saver: the screen saver, green signs that rain down the screen (Jamie Zawinski's xmatrix, from XScreenSaver). There is no program that watches keyboard and
 * mouse: the X server knows how long nobody touched them, and lends a window over everything else for that time. This only starts xmatrix in it and stops it again.
 *	ppc-saver			runs from the login to the logout (ppc-saver.desktop)
 *	ppc-saver matrix|off MINUTES	what is wanted, kept in ~/.config/ppc-saver; off: the screen just goes black after that time
 *	ppc-saver show			what is set
 *	ppc-saver try			now
 * It doesn't lock the screen. GPL-2.0-or-later. */
#include <gio/gio.h>
#include <X11/Xlib.h>
#include <X11/extensions/scrnsaver.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

#define RAIN "/usr/libexec/ppc/ppc-matrix"
static Display *d; static Window root; static Atom changed; static char kind[8] = "matrix"; static int minutes = 10; static pid_t rain;

static char *file(void) { return g_build_filename(g_get_user_config_dir(), "ppc-saver", NULL); }
static void wish(void)
{
	char *p = file(), *t = NULL, k[8]; int m; strcpy(kind, "matrix"); minutes = 10;
	if (g_file_get_contents(p, &t, NULL, NULL) && sscanf(t, "%7s %d", k, &m) == 2 && (!strcmp(k, "matrix") || !strcmp(k, "off")) && m >= 1 && m <= 120) { strcpy(kind, k); minutes = m; }
	g_free(t); g_free(p);
}
static void stop(void) { if (rain > 0) { kill(rain, SIGTERM); waitpid(rain, NULL, 0); rain = 0; } }
static void end(int s) { if (rain > 0) kill(rain, SIGTERM); _exit(0); }
static int slip(Display *x, XErrorEvent *e) { return 0; }	/* (a window that is gone already) */
static void ready(void)	/* the window that the server is to show: black, as large as the screen, without a pointer */
{
	XSetWindowAttributes a; XWindowAttributes w; Pixmap p = XCreatePixmap(d, root, 1, 1, 1); XColor c = { 0 }; GC g = XCreateGC(d, p, 0, NULL);
	XFillRectangle(d, p, g, 0, 0, 1, 1); XGetWindowAttributes(d, root, &w); a.background_pixel = BlackPixel(d, DefaultScreen(d)); a.override_redirect = True; a.cursor = XCreatePixmapCursor(d, p, p, &c, &c, 0, 0);
	XScreenSaverSetAttributes(d, root, 0, 0, w.width, w.height, 0, CopyFromParent, InputOutput, CopyFromParent, CWBackPixel | CWOverrideRedirect | CWCursor, &a); XFreeCursor(d, a.cursor); XFreeGC(d, g); XFreePixmap(d, p);
	XSetScreenSaver(d, minutes * 60, 0, PreferBlanking, DefaultExposures); XFlush(d);
}
static gboolean busy(void)	/* a film in the browser asks the power manager to keep the screen on, not the X server */
{
	GDBusConnection *b = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL); GVariant *v; gboolean yes = FALSE; if (!b) return FALSE;
	v = g_dbus_connection_call_sync(b, "org.freedesktop.PowerManagement", "/org/freedesktop/PowerManagement/Inhibit", "org.freedesktop.PowerManagement.Inhibit", "HasInhibit", NULL, G_VARIANT_TYPE("(b)"), G_DBUS_CALL_FLAGS_NO_AUTO_START, 2000, NULL, NULL);
	if (v) { g_variant_get(v, "(b)", &yes); g_variant_unref(v); }
	g_object_unref(b); return yes;
}
static void start(Window w)
{
	char id[24]; const char *r = g_getenv("PPC_RAIN"); stop(); if (busy()) { XForceScreenSaver(d, ScreenSaverReset); XFlush(d); return; }
	if (strcmp(kind, "matrix")) return;
	XMapRaised(d, w); XFlush(d); snprintf(id, sizeof id, "0x%lx", w);
	/* 16 pictures a second are enough, and it takes only what nobody else needs: these Macs shall not get warm from it */
	if (!(rain = fork())) { close(ConnectionNumber(d)); signal(SIGTERM, SIG_DFL); if (setpriority(PRIO_PROCESS, 0, 19)) { } execl(r ? r : RAIN, "ppc-matrix", "--window-id", id, "--delay", "60000", "--no-trace", "--no-knock-knock", NULL); _exit(1); }
}
int main(int n, char **v)
{
	int event, error; XEvent e; XScreenSaverInfo *i; char *p, *t; wish();
	if (n == 2 && !strcmp(v[1], "show")) { printf("%s %d\n", kind, minutes); return 0; }
	if (n == 3 && (!strcmp(v[1], "matrix") || !strcmp(v[1], "off")) && atoi(v[2]) >= 1 && atoi(v[2]) <= 120) {
		p = file(); t = g_strdup_printf("%s %d\n", v[1], atoi(v[2])); g_mkdir_with_parents(g_get_user_config_dir(), 0700); if (!g_file_set_contents(p, t, -1, NULL)) { fprintf(stderr, "ppc-saver: %s couldn't be written\n", p); return 1; }
	} else if (n > 1 && strcmp(v[1], "try")) { fprintf(stderr, "usage: ppc-saver [matrix|off MINUTES | show | try]\n"); return 2; }
	if (!(d = XOpenDisplay(NULL))) return n > 2 ? 0 : 1;
	root = DefaultRootWindow(d); changed = XInternAtom(d, "_PPC_SAVER", False); XSetErrorHandler(slip);
	if (n == 3) { long one = 1; XChangeProperty(d, root, changed, changed, 32, PropModeReplace, (unsigned char *)&one, 1); XCloseDisplay(d); return 0; }
	if (n == 2) { sleep(1); XForceScreenSaver(d, ScreenSaverActive); XCloseDisplay(d); return 0; }	/* (the click has to be over) */
	if (!XScreenSaverQueryExtension(d, &event, &error)) return 1;
	p = g_strdup_printf("_PPC_SAVER_%d", (int)getuid()); { Atom one = XInternAtom(d, p, False); if (XGetSelectionOwner(d, one) != None) return 0; XSetSelectionOwner(d, one, XCreateSimpleWindow(d, root, -9, -9, 1, 1, 0, 0, 0), CurrentTime); }	/* (one is enough) */
	signal(SIGTERM, end); signal(SIGINT, end); signal(SIGHUP, end); XSelectInput(d, root, StructureNotifyMask | PropertyChangeMask); XScreenSaverSelectInput(d, root, ScreenSaverNotifyMask); i = XScreenSaverAllocInfo(); ready();
	for (;;) {
		XNextEvent(d, &e);
		if (e.type == event + ScreenSaverNotify) { XScreenSaverNotifyEvent *s = (void *)&e; if (s->state == ScreenSaverOn) { XScreenSaverQueryInfo(d, root, i); if (i->state == ScreenSaverOn) start(i->window); } else if (s->state == ScreenSaverOff) stop(); }
		else if (e.type == PropertyNotify && e.xproperty.atom == changed) { wish(); ready(); }
		else if (e.type == ConfigureNotify && e.xconfigure.window == root) { stop(); ready(); }	/* another resolution */
	}
}
