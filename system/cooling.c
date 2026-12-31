// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * cooling (ppc-cooling.service): keeps a Mac's temperatures well below their limits, and its processor no faster than it has to be.
 *
 * The fans aren't its business (but for one thing, see cooler()): a G5's are run by windfarm in the kernel, in Apple's way and with the numbers Apple put into each Mac; an aluminium
 * PowerBook's, an iBook's and a Drive Doors Power Mac's by their own drivers; the other G4s' by the Mac itself. This program looks after the rest:
 *
 *   speed   automatic: slow while there is little to do, full speed at once when there is work (Linux's "ondemand"; where the G4's speed driver
 *           refuses that, because each change stops the processor for a moment, done here and seldom). A hand on the mouse or the keyboard is
 *           enough for full speed: what a click starts is mostly over before the load would show. Or "highest", or "reduced".
 *   warm    a sensor is a few degrees over what the fans aim at: the processor goes to its lowest speed until it has been cool for a minute; if it
 *           then gets warm again within ten, for two minutes the next time, then four, up to half an hour.
 *   warmer  that wasn't enough, or this Mac's speed can't be changed: the programs of the desktop also pause for a part of each second, half of it to
 *           begin with, up to nine tenths.
 *   hot     all that for ten seconds in vain, five degrees under the limit (or for three, if it's two under): shuts down in an orderly way, long before the kernel or the Mac cuts the power.
 *   blind   a G5 whose fan control doesn't run, or a processor whose sensor can't be read: lowest speed, and a word on the screen.
 *
 * What it sees is in /run/ppc-cooling/state, for ppc-energy and ppc-selftest. The speed is chosen by writing a word into /run/ppc-cooling/speed.
 * "cooling thaw" lets paused programs go on. For tests: COOLING_ROOT is put before each path, COOLING_SECOND is a second's length in milliseconds.
 */
#include <ctype.h>
#include <fcntl.h>
#include <glob.h>
#include <linux/i2c.h>
#include <linux/i2c-dev.h>
#include <linux/input.h>
#include <math.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define RUN "/run/ppc-cooling"
#define FREEZE "/sys/fs/cgroup/user.slice/cgroup.freeze"
#define TUNE "/sys/devices/system/cpu/cpufreq/ondemand"
#define SETTLE 150	/* seconds after the start until every sensor and fan must have turned up */

struct sensor { char name[48], path[256]; double now, top, calm, warm, hot; bool cpu; int bad; } s[32];
struct fan { char name[48], path[256], now[24]; } f[24];
static int ns, nf;
static const char *root = "";
static long second = 1000;
static double limit, target;	/* a G5's own: what its fan control aims at, and what its processors may have at most */
static char model[48], word[400], mode[16] = "automatic";
static bool g5, stepping, slowed;
static volatile sig_atomic_t over;

static const char *at(const char *path) { static char b[4][512]; static int i; i = (i + 1) % 4; snprintf(b[i], sizeof b[i], "%s%s", root, path); return b[i]; }
static bool get(const char *path, char *b, size_t n)
{
	int d = open(at(path), O_RDONLY | O_CLOEXEC); ssize_t r = d < 0 ? -1 : read(d, b, n - 1);
	if (d >= 0) close(d);
	b[r > 0 ? r : 0] = 0; b[strcspn(b, "\n")] = 0; return r > 0;
}
static double number(const char *path) { char b[64], *e; double v; if (!get(path, b, sizeof b)) return NAN; v = strtod(b, &e); return e == b ? NAN : v; }
static bool put(const char *path, const char *fmt, ...)
{
	char b[96]; va_list a; int d, n; bool ok;
	va_start(a, fmt); n = vsnprintf(b, sizeof b, fmt, a); va_end(a);
	if ((d = open(at(path), O_WRONLY | O_TRUNC | O_CLOEXEC)) < 0) return false;
	ok = write(d, b, n) == n; return close(d) == 0 && ok;
}
static void run(const char *const v[]) { pid_t p = fork(); if (!p) { execvp(v[0], (char *const *)v); _exit(127); } if (p > 0) waitpid(p, NULL, 0); }
static void say(const char *fmt, ...) { va_list a; va_start(a, fmt); vprintf(fmt, a); va_end(a); putchar('\n'); fflush(stdout); }
static void notice(double now, int kind)	/* the word, on the desktop too: not more often than twice an hour, unless it is about something worse */
{
	static int last; static double when = -1e9; const char *v[] = { at("/usr/libexec/ppc/cooling-notice"), word, NULL };
	if (!*word || (kind <= last && now - when < 1800)) return;
	last = kind; when = now; say("%s", word); run(v);
}

/* ---- sensors and fans */

static struct sensor *sensor(const char *name, const char *path, double calm, double warm, double hot, bool cpu)
{
	struct sensor *x; int i;
	for (i = 0; i < ns && strcmp(s[i].path, path); i++) ;
	if (i == (int)(sizeof s / sizeof *s)) return NULL;
	x = &s[i]; if (i == ns) { ns++; memset(x, 0, sizeof *x); snprintf(x->path, sizeof x->path, "%s", path); x->now = NAN; }
	snprintf(x->name, sizeof x->name, "%s", name); x->calm = calm; x->warm = warm; x->hot = hot; x->cpu = cpu; return x;
}
static void fan(const char *name, const char *path)
{
	int i; for (i = 0; i < nf && strcmp(f[i].path, path); i++) ;
	if (i == (int)(sizeof f / sizeof *f)) return;
	if (i == nf) nf++;
	snprintf(f[i].name, sizeof f[i].name, "%s", name); snprintf(f[i].path, sizeof f[i].path, "%s", path);
}
static void title(char *out, size_t n, const char *file)	/* "cpu-front-fan-1" -> "Processor front fan 2" */
{
	static const char *const w[][2] = { { "cpu", "Processor" }, { "hd", "Disk" }, { "hard-drive", "Disk" }, { "drive-bay", "Disk" }, { "optical-drive", "CD drive" }, { "north-bridge", "System controller" },
		{ "backside", "System controller" }, { "gpu", "Graphics chip" }, { "slots", "Card slots" }, { "dimms", "Memory" }, { "incoming-air", "Incoming air" }, { "system", "Case" } };
	char b[64]; size_t i, l; int k = -1; const char *rest = file;
	for (i = 0; i < sizeof w / sizeof *w; i++) if (!strncmp(file, w[i][0], l = strlen(w[i][0])) && file[l] == '-') { k = i; rest = file + l; break; }
	snprintf(b, sizeof b, "%s", rest); for (i = 0; b[i]; i++) if (b[i] == '-') b[i] = ' ';
	l = strlen(b); if (l > 2 && b[l - 2] == ' ' && isdigit(b[l - 1])) b[l - 1]++;	/* (the kernel counts from nought) */
	{ char *t = strstr(b, " diode"); if (t) memmove(t, t + 6, strlen(t + 6) + 1); t = strstr(b, " temp"); if (t) memmove(t, t + 5, strlen(t + 5) + 1); }
	snprintf(out, n, "%s%s", k < 0 ? "" : w[k][1], b); if (k < 0) out[0] = toupper(out[0]);
}
static int chip(int d, int reg, int v)	/* one of the fan chip's registers: reads it, or with v >= 0 writes it. -1: that failed */
{
	union i2c_smbus_data b = { .byte = v < 0 ? 0 : v }; struct i2c_smbus_ioctl_data a = { v < 0 ? I2C_SMBUS_READ : I2C_SMBUS_WRITE, reg, I2C_SMBUS_BYTE_DATA, &b };
	return ioctl(d, I2C_SMBUS, &a) < 0 ? -1 : b.byte;
}
/* Aluminium PowerBooks and the iBook G4: their driver lets the fan start at 50 degrees (graphics chip: 70). These Macs are old, and cooler is better
 * for them: here it starts EARLIER degrees before that. But the driver's own switch for this also lowers the limits in the chip itself, at which it may cut the power: those are put
 * back to where they were at once. Only if the chip is surely the right one, and cool; and if anything is not as expected, all stays as the driver has it */
#define EARLIER 8
static void cooler(void)
{
	static const char adjust[] = "/sys/devices/platform/temperatures/limit_adjust"; static const int is[3][2] = { { 0x6b, 80 }, { 0x6a, 65 }, { 0x6c, 80 } };	/* (therm_adt746x.c) */
	static bool done; glob_t g; size_t i; int d = -1, bus = -1, address, k; char p[96], b[32]; bool well = true;
	if (done || number(adjust) != 0 || !(number("/sys/devices/platform/temperatures/sensor1_temperature") < 65 - EARLIER - 3) || !(number("/sys/devices/platform/temperatures/sensor2_temperature") < 80 - EARLIER - 3)) return;
	if (glob(at("/sys/bus/i2c/devices/*-*/name"), 0, NULL, &g)) return;
	for (i = 0; i < g.gl_pathc && bus < 0; i++) if (get(g.gl_pathv[i] + strlen(root), b, sizeof b) && !strncmp(b, "MAC,adt746", 10) && sscanf(g.gl_pathv[i] + strlen(root), "/sys/bus/i2c/devices/%d-%x/", &bus, &address) != 2) bus = -1;
	globfree(&g); if (bus < 0) return;
	snprintf(p, sizeof p, "/dev/i2c-%d", bus); if ((d = open(at(p), O_RDWR | O_CLOEXEC)) < 0) return;	/* (i2c-dev isn't there yet) */
	done = true; if (ioctl(d, I2C_SLAVE_FORCE, (long)address) < 0) well = false;
	for (k = 0; k < 3 && well; k++) well = chip(d, is[k][0], -1) == is[k][1];
	if (!well) { say("fan: starts where its driver has it (the chip's limits aren't the known ones)"); close(d); return; }
	well = put(adjust, "%d", -EARLIER); for (k = 0; k < 3; k++) if (chip(d, is[k][0], is[k][1]) < 0) well = false;
	for (k = 0; k < 3; k++) if (chip(d, is[k][0], -1) != is[k][1]) well = false;
	if (!well) put(adjust, "0");
	say(well ? "fan: starts %d degrees earlier" : "fan: starts where its driver has it (%d degrees earlier didn't work)", EARLIER); close(d);
}
static void scan(void)	/* again now and then: some drivers turn up late */
{
	glob_t g; size_t i; char p[256], b[96], t[64]; const char *n; size_t r = strlen(root); double v, shift;
	limit = target = 0;
	if (!glob(at("/sys/devices/platform/windfarm*/*-*"), 0, NULL, &g)) {
		for (i = 0; i < g.gl_pathc; i++) { n = strrchr(g.gl_pathv[i], '/') + 1; if (!strcmp(n, "cpu-temp-limit")) limit = number(g.gl_pathv[i] + r); if (!strcmp(n, "cpu-temp-target")) target = number(g.gl_pathv[i] + r); }
		if (!(limit > 40 && limit < 120)) limit = 85;	/* (not known yet: rather too low) */
		if (!(target > 30 && target < limit)) target = limit - 12;
		for (i = 0; i < g.gl_pathc; i++) {
			snprintf(p, sizeof p, "%s", g.gl_pathv[i] + r); n = strrchr(p, '/') + 1;
			if (!strcmp(n, "cpu-temp-limit") || !strcmp(n, "cpu-temp-target") || !strcmp(n, "control-loop") || !strcmp(n, "cpufreq-clamp")) continue;
			title(t, sizeof t, n);
			if (strstr(n, "temp")) {
				/* the fans hold a processor at the target. Four degrees over it something is wrong, or the room is hot */
				double warm = fmin(target + 4, limit - 6), calm = fmax(warm - 3, fmin(target + 1, warm - 1));
				if (!strncmp(n, "cpu-", 4)) sensor(t, p, calm, warm, limit - 5, true);
				else if (!strncmp(n, "backside", 8) || !strncmp(n, "north-", 6)) sensor(t, p, 74, 80, 0, false);
				else sensor(t, p, 0, 0, 0, false);	/* (disks and the rest: windfarm has their limits) */
			} else if ((strstr(n, "fan") || strstr(n, "pump")) && get(p, b, sizeof b)) fan(t, p);
		}
		globfree(&g);
	}
	/* aluminium PowerBooks and the iBook G4: the fans start at the driver's limit and are at full speed 8 degrees over it. What is too warm counts from the driver's usual limit */
	cooler(); shift = number("/sys/devices/platform/temperatures/limit_adjust"); if (isnan(shift)) shift = 0;
	for (i = 1; i < 3; i++) {
		snprintf(p, sizeof p, "/sys/devices/platform/temperatures/sensor%zu_limit", i); if (isnan(v = number(p) - shift)) continue;
		snprintf(p, sizeof p, "/sys/devices/platform/temperatures/sensor%zu_location", i); if (!get(p, b, sizeof b) || b[0] == '?') snprintf(b, sizeof b, i == 1 ? "Processor" : "Graphics chip");
		else { size_t j; for (j = 1; b[j]; j++) b[j] = tolower(b[j]); if (!strncmp(b, "Cpu", 3) || !strncmp(b, "Gpu", 3)) b[1] = toupper(b[1]), b[2] = toupper(b[2]); }
		snprintf(p, sizeof p, "/sys/devices/platform/temperatures/sensor%zu_temperature", i); sensor(b, p, v + 7, v + 12, i == 1 ? 78 : 100, i == 1);
		snprintf(p, sizeof p, "/sys/devices/platform/temperatures/sensor%zu_fan_speed", i); if (get(p, b, sizeof b)) fan(i == 1 ? "Fan" : "Second fan", p);
	}
	/* Power Mac G4 (Mirrored Drive Doors): full speed at 60 degrees, and at 75 the sensor itself turns the fan up */
	if (!isnan(number("/sys/bus/platform/devices/temperature/cpu_temperature"))) sensor("Processor", "/sys/bus/platform/devices/temperature/cpu_temperature", 63, 68, 85, true);
	if (!isnan(number("/sys/bus/platform/devices/temperature/case_temperature"))) sensor("Case", "/sys/bus/platform/devices/temperature/case_temperature", 0, 0, 0, false);
	/* graphics chips whose drivers tell */
	if (!glob(at("/sys/class/hwmon/hwmon*/temp1_input"), 0, NULL, &g)) {
		for (i = 0; i < g.gl_pathc; i++) { snprintf(p, sizeof p, "%.*sname", (int)(strrchr(g.gl_pathv[i], '/') + 1 - g.gl_pathv[i] - r), g.gl_pathv[i] + r); if (get(p, b, sizeof b) && (!strcmp(b, "nouveau") || !strcmp(b, "radeon"))) sensor("Graphics chip", g.gl_pathv[i] + r, 0, 0, 0, false); }
		globfree(&g);
	}
}
static void read_all(void)
{
	int i; char b[64];
	for (i = 0; i < ns; i++) {
		double v = number(s[i].path); if (v > 1000) v /= 1000;	/* (hwmon counts in thousandths) */
		if (isnan(v) || v <= 0 || v >= 150) { s[i].bad++; continue; }
		s[i].bad = 0; s[i].now = v; if (v > s[i].top) s[i].top = v;
	}
	for (i = 0; i < nf; i++) { if (!get(f[i].path, b, sizeof b)) strcpy(b, "?"); snprintf(f[i].now, sizeof f[i].now, "%.*s%s", 12, b, isdigit(b[0]) && !strchr(b, ' ') ? " RPM" : ""); }
}
static int nc;	/* the processors whose speed Linux can change */
static const char *stays(void) { return nc ? "The processor stays at its lowest speed." : "Linux can't slow it down either."; }
static bool blind(double up)	/* a G5 whose fans nobody looks after, or a processor that can't be felt */
{
	glob_t g; int i, cpus = 0; double age = 0; char b[32]; bool never = false;
	for (i = 0; i < ns; i++) if (s[i].cpu) { cpus++; if (s[i].bad >= 20) { snprintf(word, sizeof word, "The sensor \"%s\" can't be read. %s", s[i].name, stays()); return true; } }
	if (!g5 || up < SETTLE) return false;
	if (!glob(at("/sys/devices/platform/windfarm*/control-loop"), 0, NULL, &g)) { const char *p = g.gl_pathv[0] + strlen(root); if (get(p, b, sizeof b)) { never = !isdigit(b[0]); age = never ? 0 : atof(b); } globfree(&g); }
	if (cpus && nf && !never && age < 60) return false;
	snprintf(word, sizeof word, "Linux has no control over this Mac's fans (%s). %s Please don't leave the Mac alone, and report this with the self-test's text.", !cpus ? "no processor sensor" : !nf ? "no fans found" : "a sensor or a fan is missing", stays()); return true;
}

/* ---- the processor's speed */

static struct { char dir[96]; long min, max; } c[8];
static void each(const char *file, const char *value) { char p[160]; int i; for (i = 0; i < nc; i++) { snprintf(p, sizeof p, "%s/%s", c[i].dir, file); put(p, "%s", value); } }
static void find_speeds(void)
{
	glob_t g; size_t i; char p[160]; nc = 0;
	if (glob(at("/sys/devices/system/cpu/cpufreq/policy*"), 0, NULL, &g)) return;
	for (i = 0; i < g.gl_pathc && nc < 8; i++) {
		snprintf(c[nc].dir, sizeof c[nc].dir, "%s", g.gl_pathv[i] + strlen(root));
		snprintf(p, sizeof p, "%s/cpuinfo_min_freq", c[nc].dir); c[nc].min = number(p); snprintf(p, sizeof p, "%s/cpuinfo_max_freq", c[nc].dir); c[nc].max = number(p);
		if (c[nc].min > 0 && c[nc].max > c[nc].min) nc++;
	}
	globfree(&g);
}
static void set_mode(void)
{
	char p[160], b[32]; stepping = false; if (!nc) return;
	if (!strcmp(mode, "highest")) { each("scaling_governor", "performance"); return; }
	if (!strcmp(mode, "reduced")) { each("scaling_governor", "powersave"); return; }
	each("scaling_governor", "ondemand"); snprintf(p, sizeof p, "%s/scaling_governor", c[0].dir); get(p, b, sizeof b);
	if (strcmp(b, "ondemand")) { stepping = true; return; }
	/* a look at the load ten times a second; from half of it on, full speed, and that for two seconds at least (a G5's change goes through its power chip) */
	put(TUNE "/sampling_rate", "100000"); put(TUNE "/up_threshold", "50"); put(TUNE "/sampling_down_factor", "20");
}
static bool quick, high = true;
static void step(void)	/* once a second, on Macs where Linux may not change the speed by itself */
{
	static unsigned long long was, idle; static int quiet; unsigned long long v[8] = { 0 }, all = 0, rest; char b[256]; int i; double busy;
	if (!get("/proc/stat", b, sizeof b) || sscanf(b, "cpu %llu %llu %llu %llu %llu %llu %llu %llu", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7) < 5) return;
	for (i = 0; i < 8; i++) all += v[i];
	rest = v[3] + v[4]; busy = all > was ? 1 - (double)(rest - idle) / (all - was) : 0; was = all; idle = rest;
	quiet = busy < .2 && !quick ? quiet + 1 : 0;
	if (busy >= .5 && !high) { high = true; each("scaling_governor", "performance"); } else if (quiet >= 8 && high) { high = false; each("scaling_governor", "powersave"); }
}
static void hurry(bool on)	/* full speed for a hand at the Mac */
{
	char p[160]; int i; if (on == quick) return;
	quick = on; if (stepping) { if (on && !high) { high = true; each("scaling_governor", "performance"); } return; }	/* (step() takes it back) */
	for (i = 0; i < nc; i++) { snprintf(p, sizeof p, "%s/scaling_min_freq", c[i].dir); put(p, "%ld", on ? c[i].max : c[i].min); }
}
static void slow(bool on)
{
	char p[160]; int i; if (on == slowed) return;
	if (on) hurry(false);
	slowed = on; for (i = 0; i < nc; i++) { snprintf(p, sizeof p, "%s/scaling_max_freq", c[i].dir); put(p, "%ld", on ? c[i].min : c[i].max); }
}

/* ---- the keyboard and the mouse: only that something came from them. What it was is thrown away unread */

static int hand[16], hands, dir = -1;
static void find_hands(void)
{
	glob_t g; size_t i; unsigned long kinds; char b[4096];
	while (hands) close(hand[--hands]);
	if (dir < 0) dir = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
	inotify_add_watch(dir, at("/dev/input"), IN_CREATE | IN_DELETE | IN_ATTRIB); while (read(dir, b, sizeof b) > 0) ;
	if (glob(at("/dev/input/event*"), 0, NULL, &g)) return;
	for (i = 0; i < g.gl_pathc && hands < 16; i++) {
		int d = open(g.gl_pathv[i], O_RDONLY | O_NONBLOCK | O_CLOEXEC); if (d < 0) continue;
		kinds = 0; if (ioctl(d, EVIOCGBIT(0, sizeof kinds), &kinds) < 0 ? !*root : !(kinds & (1UL << EV_REL | 1UL << EV_KEY | 1UL << EV_ABS))) close(d); else hand[hands++] = d;
	}
	globfree(&g);
}
static bool touched(double seconds)	/* waits so long at most, and says whether there was something */
{
	struct pollfd p[17]; char b[4096]; int i; bool some = false;
	for (i = 0; i < hands; i++) p[i] = (struct pollfd){ hand[i], POLLIN, 0 };
	p[hands] = (struct pollfd){ dir, POLLIN, 0 }; if (poll(p, hands + 1, (int)(seconds * second)) <= 0) return false;
	for (i = 0; i < hands; i++) if (p[i].revents & POLLIN) { some = true; while (read(hand[i], b, sizeof b) > 0) ; }
	for (i = 0; i <= hands; i++) if (p[i].revents & (i < hands ? POLLERR | POLLHUP | POLLNVAL : POLLIN)) { struct timespec t = { 0, 20000000 }; nanosleep(&t, NULL); find_hands(); break; }	/* (one was plugged in or out) */
	return some;
}
static void rest(double seconds) { struct timespec t = { (time_t)(seconds * second / 1000), 0 }; t.tv_nsec = (long)((seconds * second / 1000 - t.tv_sec) * 1e9); nanosleep(&t, NULL); }
static void wish(void)	/* what ppc-energy has asked for: kept for the next start */
{
	char b[16]; if (!get(RUN "/speed", b, sizeof b) || !strcmp(b, mode)) return;
	if (strcmp(b, "automatic") && strcmp(b, "highest") && strcmp(b, "reduced")) { put(RUN "/speed", "%s\n", mode); return; }
	strcpy(mode, b); set_mode(); say("speed: %s", mode); { FILE *o = fopen(at("/etc/ppc-speed"), "w"); if (o) { fprintf(o, "%s\n", mode); fclose(o); } }
}

static void tell(int level)	/* the state, in one piece */
{
	FILE *o = fopen(at(RUN "/state.new"), "w"); int i; char p[160]; if (!o) return;
	fprintf(o, "model %s\nspeed %s\nlevel %d\n", model, mode, level);
	if (nc) { snprintf(p, sizeof p, "%s/scaling_cur_freq", c[0].dir); fprintf(o, "mhz %.0f %ld %ld\n", number(p) / 1000, c[0].min / 1000, c[0].max / 1000); }
	for (i = 0; i < ns; i++) if (s[i].top) fprintf(o, "temp %s|%.1f|%.1f|%.0f|%.0f\n", s[i].name, s[i].now, s[i].top, s[i].warm, s[i].hot);
	for (i = 0; i < nf; i++) fprintf(o, "fan %s|%s\n", f[i].name, f[i].now);
	if (*word) fprintf(o, "word %s\n", word);
	fclose(o); chmod(at(RUN "/state.new"), 0644); { char a[512]; snprintf(a, sizeof a, "%s", at(RUN "/state.new")); rename(a, at(RUN "/state")); }
}
static void stop(int sig) { over = 1; }

int main(int argc, char **argv)
{
	static const char *const known[] = { "PowerMac7,2", "PowerMac7,3", "PowerMac8,1", "PowerMac8,2", "PowerMac9,1", "PowerMac11,2", "PowerMac12,1", "RackMac3,1" };
	struct timespec t0, t1; double now = 0, up0 = 0, cool = 0, since = 0, hot = 0, burning = 0, down = -1, next = 0, look = 0, wait = 60, eased = -1e9; double pause = .5; int level = 0, lately = 0, i; char b[96];
	if (getenv("COOLING_ROOT")) root = getenv("COOLING_ROOT");
	if (getenv("COOLING_SECOND")) second = atol(getenv("COOLING_SECOND"));
	put(FREEZE, "0"); if (argc > 1) return strcmp(argv[1], "thaw") != 0;
	signal(SIGTERM, stop); signal(SIGINT, stop); mkdir(at(RUN), 0755);
	get("/proc/device-tree/model", model, sizeof model); for (i = 0; i < 8; i++) g5 |= !strcmp(model, known[i]);
	if (get("/etc/ppc-speed", b, sizeof b) && (!strcmp(b, "highest") || !strcmp(b, "reduced"))) snprintf(mode, sizeof mode, "%.15s", b);
	{ int d = open(at(RUN "/speed"), O_WRONLY | O_CREAT | O_TRUNC, 0666); if (d >= 0) { fchmod(d, 0666); dprintf(d, "%s\n", mode); close(d); } }
	up0 = number("/proc/uptime"); if (isnan(up0)) up0 = 0;
	find_speeds(); set_mode(); quick = true; hurry(false); slowed = true; slow(false); find_hands();
	if (nc) say("%s: %ld to %ld MHz, %s%s", model, c[0].min / 1000, c[0].max / 1000, mode, stepping ? " (changed here)" : ""); else say("%s: Linux can't change this Mac's speed", model);
	clock_gettime(CLOCK_MONOTONIC, &t0);
	while (!over) {
		if (now >= next) {	/* every two seconds; each one while something is warm: a processor heats up fast */
			const struct sensor *worst = NULL; bool dark, near = false, is_warm = false, is_mid = false, is_hot = false, is_calm = true, burns = false;
			if (now >= look) { int had = ns; scan(); if (!hands) find_hands(); look = now + (ns ? 60 : 10); if (!nc) { find_speeds(); if (nc) set_mode(); } if (ns != had) say("%d sensors, %d fans", ns, nf); }
			read_all(); *word = 0; dark = blind(up0 + now);
			for (i = 0; i < ns; i++) {
				const struct sensor *x = &s[i]; if (!x->warm || x->bad || isnan(x->now)) continue;
				if (x->now >= x->warm - 6) near = true;
				if (x->now > x->calm) is_calm = false;
				if (x->now >= x->warm) { is_warm = true; if (!worst || x->now - x->warm > worst->now - worst->warm) worst = x; }
				if (x->now >= (x->hot ? (x->warm + x->hot) / 2 : x->warm + 8)) is_mid = true;
				if (x->hot && x->now >= x->hot) is_hot = true;
				if (x->hot && x->now >= x->hot + 3) burns = true;
			}
			if (!is_calm || dark) cool = now;
			if (!is_hot) hot = now;
			if (!burns) burning = now;
			i = level;
			if (level == 0 && (is_warm || dark)) { level = 1; since = now; wait = now - eased < 600 ? fmin(wait * 2, 1800) : 60; }
			if (level == 1 && is_warm && (!nc || is_hot || (is_mid && now - since >= 6))) { level = 2; since = now; pause = .5; }
			else if (level == 2) pause = is_hot ? .9 : is_warm ? fmin(.9, pause + .1) : fmax(.3, pause - .1);
			if (level == 2 && !is_warm && now - since >= 10) { level = 1; since = now; }
			if (level == 1 && now - cool >= wait) { level = 0; since = eased = now; }
			if (level == 3) snprintf(word, sizeof word, "Too hot: the Mac shuts down.");
			else if (worst && level) snprintf(word, sizeof word, "%s: %.0f \302\260C. The Mac %s until it has cooled down. If this comes back, is there dust in the vents, and does air get to them?", worst->name, worst->now, level > 1 ? nc ? "is at its lowest speed and keeps pausing its programs" : "keeps pausing its programs" : "is at its lowest speed");
			if (down < 0 && (now - hot >= 10 || now - burning >= 3)) {
				snprintf(word, sizeof word, "%s: %.0f \302\260C, and it doesn't cool down. The Mac shuts down now, to protect itself.", worst ? worst->name : "A sensor", worst ? worst->now : 0);
				level = 3; put(FREEZE, "0"); slow(true); tell(level); notice(now, 9); sync(); down = now; { const char *v[] = { "systemctl", "--no-block", "poweroff", NULL }; run(v); }
			} else if (is_hot && down >= 0 && now - down > 90) { const char *v[] = { "systemctl", "poweroff", "--force", NULL }; say("still hot: the power goes off without waiting"); down = now; run(v); }
			if (i != level) { if (worst) say("level %d: %s %.1f C (warm from %.0f)", level, worst->name, worst->now, worst->warm); else say("level %d%s", level, dark ? ": no view of the fans or the processor's temperature" : level ? "" : ": cool again"); }
			slow(level > 0); if (level != 3 && (dark || level > 1 || (level == 1 && now - since > 60))) notice(now, dark ? 5 : level);
			tell(level); next = now + (near || level ? 1 : 2) - .1;
		}
		wish(); if (stepping && !slowed && !strcmp(mode, "automatic")) step();
		if (level == 2) { put(FREEZE, "1"); rest(pause); put(FREEZE, "0"); rest(1 - pause); } else if (!nc || slowed || strcmp(mode, "automatic")) { hurry(false); rest(1); }
		else if (quick) { rest(1); if (touched(0)) lately = 0; else if (++lately >= 4) hurry(false); }	/* (not a look at each move of the mouse) */
		else if (touched(1)) { hurry(true); lately = 0; }
		clock_gettime(CLOCK_MONOTONIC, &t1); now = ((t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9) * 1000 / second;
	}
	put(FREEZE, "0"); return 0;	/* (the lowest speed stays, if it was needed: the Mac is on its way down, or this program starts again) */
}
