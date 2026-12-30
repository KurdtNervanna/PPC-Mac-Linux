# The start-up and shut-down pictures for this system: splash.py FOLDER changes what ../live/splash.py made there. The picture stays as it is;
# it fills as Debian's start system (systemd) starts the services, and G4 Linux's follows OpenRC.
import re, sys
o = sys.argv[1]; s = open(o + "/g4-splash.c", encoding="utf-8").read(); n0 = s.count('RC_DIR "/started")')
def sub(a, b, n=1):
    global s
    assert s.count(a) == n, (s.count(a), a); s = s.replace(a, b)
sub('count_dir(RC_DIR "/started")', 'count_dir("/run/systemd/units")', 3)	# systemd has a link there for each unit that it has started
sub('*done = stat(RC_DIR "/started/display-manager", &st) == 0 ||', '*done = lstat("/run/systemd/units/invocation:lightdm.service", &st) == 0 ||')
sub('	planned = count_dir("/etc/runlevels/sysinit") + count_dir("/etc/runlevels/boot") +\n		  count_dir("/etc/runlevels/default");\n', '	planned = PLANNED;	/* units that have started when the login window comes */\n')
def body(name, new):
    global s
    s, n = re.subn(r"(static \w+ %s\([^)]*\)\n\{\n).*?\n\}\n" % name, lambda m: m.group(1) + new + "\n}\n", s, flags=re.S); assert n == 1, name
body("check_failed", '	struct stat st;\n	(void)t;\n	return lstat("/run/systemd/units/invocation:emergency.service", &st) == 0;	/* systemd says there itself what to do */')
body("say_check_failed", '	return;')
sub('"/run/openrc"', '"/run/ppc-start"'); assert "openrc" not in s.replace("/* ---- How far the boot has got: OpenRC's own records ---- */", "")
# Debian's X clears the screen, so the full picture also goes into a file, and X shows that first (system/root/usr/libexec/ppc/first-picture)
sub('static void put(int x, int y, int r, int g, int b)\n{\n', 'static unsigned char *file;	/* not NULL: draw there, three bytes a pixel */\nstatic void put(int x, int y, int r, int g, int b)\n{\n	if (file) {\n		unsigned char *f = file + 3 * ((size_t)y * W + x);\n		f[0] = r, f[1] = g, f[2] = b;\n		return;\n	}\n')
sub('/* Let whoever asked for the screen have it.', '''static void leave_picture(void)
{
	FILE *f;
	if (!(file = malloc((size_t)W * H * 3)))
		return;
	draw_all();
	draw_columns(0, LW, LW + 8);
	if ((f = fopen("/run/ppc-picture.new", "w"))) {
		int ok = fprintf(f, "P6\\n%d %d\\n255\\n", W, H) > 0 && fwrite(file, 3, (size_t)W * H, f) == (size_t)W * H;
		if (fclose(f) == 0 && ok)
			rename("/run/ppc-picture.new", "/run/ppc-picture.ppm");
	}
	free(file);
	file = NULL;
}

/* Let whoever asked for the screen have it.''')
sub('		draw_words(256);\n	}\n', '		draw_words(256);\n		leave_picture();\n	}\n')
# Debian's start system clears a console in text mode, and the first picture with it. So that console is in graphics mode until the filling picture has its own.
sub('static int draw_still(void)\n{\n	if (open_screen())\n		return 1;\n', """static int first_console(int mode)
{
	int c = open("/dev/tty1", O_RDWR | O_NONBLOCK | O_CLOEXEC | O_NOCTTY), r = c < 0 || ioctl(c, KDSETMODE, mode) < 0;
	if (c >= 0)
		close(c);
	return r;
}

static int draw_still(void)
{
	if (open_screen())
		return 1;
	first_console(KD_GRAPHICS);
""")
sub('		else if (!strcmp(argv[i], "--still")) still = 1;\n', '		else if (!strcmp(argv[i], "--still")) still = 1;\n		else if (!strcmp(argv[i], "--text")) return first_console(KD_TEXT);\n')
sub('	if (wrong) {\n', '	if (wrong) {\n		first_console(KD_TEXT);\n')
sub('		fprintf(stderr, "ppc-splash: no free console\\n");\n'.replace("ppc-splash", "g4-splash"), '		fprintf(stderr, "g4-splash: no free console\\n");\n		first_console(KD_TEXT);\n')
# (Linux doesn't switch away from a console in graphics mode by itself: whoever looks after it has to allow it, so that is us for a moment.)
sub('	ioctl(tty0, VT_ACTIVATE, vt);\n	ioctl(tty0, VT_WAITACTIVE, vt);\n', """	int c = open("/dev/tty1", O_RDWR | O_NONBLOCK | O_CLOEXEC | O_NOCTTY), mode = KD_TEXT;
	if (c >= 0 && active_vt() == 1 && ioctl(c, KDGETMODE, &mode) == 0 && mode == KD_GRAPHICS) {
		vm.relsig = SIGUSR2;
		ioctl(c, VT_SETMODE, &vm);
		ioctl(tty0, VT_ACTIVATE, vt);
		for (int i = 0; i < 200 && active_vt() != vt; i++) {
			usleep(10000);
			ioctl(c, VT_RELDISP, 1);
		}
		vm.mode = VT_AUTO;
		ioctl(c, VT_SETMODE, &vm);
	}
	if (c >= 0) {
		ioctl(c, KDSETMODE, KD_TEXT);	/* (behind ours now) */
		close(c);
	}
	if (active_vt() != vt) {
		ioctl(tty0, VT_ACTIVATE, vt);
		ioctl(tty0, VT_WAITACTIVE, vt);
	}
""")
# This Mac's name under the letters, put together at the start (../live/splash/names.h; the first picture, without words, is as it was)
sub("	double s = (double)H / WORDS_FOR;", "#ifdef WORDS_COMPOSE\n	WORDS_COMPOSE;\n#endif\n	double s = (double)H / WORDS_FOR;")
sub("static int words_at;            /* of 256 */\n", "static int words_at;            /* of 256 */\n#ifndef WORDS_COME_AT\n#define WORDS_COME_AT (1 / 3.0)\n#endif\n")
sub("(!words_at && shown < 1 / 3.0)", "(!words_at && shown < WORDS_COME_AT)")
# (with 256 colours: greys that are among them, instead of a mixture, which makes small letters rough)
sub("			const unsigned char *c = v & 1 ? SOFT : NAME;\n", "			static const unsigned char name8[3] = {204, 204, 204}, soft8[3] = {153, 153, 153};\n			const unsigned char *c = bpp == 8 ? v & 1 ? soft8 : name8 : v & 1 ? SOFT : NAME;\n")
sub("	draw_columns(0, LW, LW + 8);\n	if ((f = fopen(", "	draw_columns(0, LW, LW + 8);\n	draw_words(256);\n	if ((f = fopen(")
s = '#define PLANNED 38\n' + s.replace("g4-splash: ", "ppc-splash: "); open(o + "/g4-splash.c", "w", encoding="utf-8").write(s)
