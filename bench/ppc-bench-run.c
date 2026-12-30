/* ppc-bench-run: measures this Mac, and says so line by line. It knows nothing of scores: ppc-bench makes them from this. A program of its own, so that a graphics driver
 * that crashes takes only this with it.   ppc-bench-run [cpu] [draw] [gl]     without a word: all three
 *	info KEY VALUE		about the Mac
 *	at TEST			begins
 *	got TEST VALUE		so much a second, in the unit that the file "tests" names
 *	skip TEST WHY		this Mac can't do that
 *	wrong TEST WHAT		its result or its picture isn't what it must be
 *	broke PART WHY		cpu, draw or gl ended before it was done
 *	end			all done							GPL-2.0-or-later. */
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include "run.h"
double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static void say(const char *what, const char *a, const char *b) { char line[300]; int i; i = snprintf(line, sizeof line - 1, "%s %s %s", what, a, b); if (i > (int)sizeof line - 2) i = sizeof line - 2; for (char *p = line; *p; p++) if ((unsigned char)*p < 32) *p = ' '; line[i] = '\n'; if (write(1, line, i + 1) < 0) exit(1); }
void at(const char *test) { say("at", test, ""); usleep(500000); }	/* (a breath, in which the window shows it: later it would disturb) */
void got(const char *test, double value) { char v[40]; snprintf(v, sizeof v, value < 1 ? "%.5f" : value < 100 ? "%.3f" : "%.1f", value); say("got", test, v); }
void skip(const char *test, const char *why) { say("skip", test, why); }
void wrong(const char *test, const char *what) { say("wrong", test, what); }
void info(const char *key, const char *value) { say("info", key, value); }
double speed(void (*work)(void *, int), void *d)
{
	int n = 1, i; double t, best = 0; for (;;) { t = now(); work(d, n); t = now() - t; if (t > .3 || n > 100000000) break; n = t < .01 ? n * 8 : n * .4 / t + 1; }	/* (which also wakes a processor that was saving power) */
	n = n * .8 / t; if (n < 1) n = 1;
	for (i = 0; i < 3; i++) { t = now(); work(d, n); t = now() - t; if (n / t > best) best = n / t; }
	return best;
}
static void part(const char *name, void (*tests)(void), int most)	/* in a process of its own, and not longer than MOST seconds */
{
	int s = 0; pid_t p; char why[60]; fflush(NULL); if (!(p = fork())) { alarm(most); tests(); _exit(0); }
	if (p < 0) { say("broke", name, "it couldn't be started"); return; } waitpid(p, &s, 0);
	if (WIFSIGNALED(s)) { if (WTERMSIG(s) == SIGALRM) snprintf(why, sizeof why, "it took longer than %d seconds", most); else snprintf(why, sizeof why, "it crashed (signal %d)", WTERMSIG(s)); say("broke", name, why); } else if (WEXITSTATUS(s)) say("broke", name, "it stopped with a fault");
}
static int asked(int n, char **a, const char *w) { int i; for (i = 1; i < n; i++) if (!strcmp(a[i], w)) return 1; return n < 2; }
int main(int argc, char **argv)
{
	signal(SIGPIPE, SIG_DFL);
	if (asked(argc, argv, "cpu")) part("cpu", cpu_tests, 240);
	if (asked(argc, argv, "draw")) part("draw", draw_tests, 180);
	if (asked(argc, argv, "gl")) part("gl", gl_tests, 420);
	say("end", "", ""); return 0;
}
