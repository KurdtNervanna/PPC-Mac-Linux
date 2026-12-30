/* SPDX-License-Identifier: GPL-2.0-or-later */
/* This Mac's name for the start-up picture, under its letters: "iMac G5", and smaller "Ambient Light Sensor, 2005". It comes from the same list as the installer's
 * (models.txt: MODEL|picture|NAME|WHICH ONE), by the model that the firmware gives. A Mac that isn't in it is "Mac G5" with that model, "PowerMac9,2". G4 Linux's
 * program (g4-splash.c) takes it as the picture WORDS, and makes it the size that the screen wants. (PPC_MODEL: for trying it out.) */
#include "letters-for-names.h"
#ifndef MODELS_FILE
#define MODELS_FILE "/usr/share/ppc/models.txt"
#endif
enum { NAME_ROWS = 190, NAME_WIDEST = 6000 };
static unsigned char *words[NAME_ROWS];
static int words_w, words_h;
#define WORDS words
#define WORDS_FOR 1843
#define WORDS_W words_w
#define WORDS_H words_h
#define WORDS_COME_AT 0.0	/* as soon as the letters begin to fill: an installed Mac takes only seconds to the login window */

/* T in size S (0 or 1), its baseline at Y, from X on; where it ends. DRAW 0 only measures */
static double name_line(const char *t, int s, double x, int y, int draw)
{
	for (; *t; t++) {
		const struct letter *l = (s ? letter1 : letter0) + ((unsigned char)*t < 32 || (unsigned char)*t > 126 ? '?' - 32 : *t - 32);
		const unsigned char *ink = (s ? ink1 : ink0) + l->at;
		for (int j = 0; draw && j < l->h; j++)
			for (int i = 0; i < l->w; i++) {
				int X = (int)(x + 0.5) + l->left + i, Y = y - l->top + j, v = ink[j * l->w + i];
				if (v && X >= 0 && X < words_w && Y >= 0 && Y < NAME_ROWS && v > words[Y][X] >> 1)
					words[Y][X] = (unsigned char)(v << 1 | s);	/* (the last bit: the softer grey) */
			}
		x += l->next;
	}
	return x;
}

static void mac_name(char name[128], char which[128])
{
	char model[64] = "", line[256], other[3] = "G0", *t = getenv("PPC_MODEL");
	const char *m = getenv("G4LINUX_MARK");
	int g = m && *m >= '3' && *m <= '5' ? *m - '0' : mark_generation((const char *)getauxval(AT_PLATFORM));
	FILE *f = t ? NULL : fopen("/proc/device-tree/model", "r");
	if (t)
		snprintf(model, sizeof model, "%s", t);
	if (f) {
		model[fread(model, 1, sizeof model - 1, f)] = 0;
		fclose(f);
	}
	*name = *which = 0;
	f = *model ? fopen(MODELS_FILE, "r") : NULL;
	while (f && !*name && fgets(line, sizeof line, f)) {
		char *p = line, *part[4];
		int n = 0;
		line[strcspn(line, "\n")] = 0;
		while (n < 4 && (part[n] = strsep(&p, "|")))
			n++;
		if (n == 4 && !strcmp(part[0], model)) {
			snprintf(name, 128, "%s", part[2]);
			snprintf(which, 128, "%s", part[3]);
		}
	}
	if (f)
		fclose(f);
	for (other[1] = '3'; other[1] <= '5'; other[1]++)	/* an older Mac with a G4 card in it is a G4 here */
		if (other[1] != '0' + g && strstr(name, other))
			*name = 0;
	if (!*name) {
		snprintf(name, 128, "Mac G%d", g);
		snprintf(which, 128, "%s", model);
	}
}

static void compose_words(void)
{
	char name[128], which[128];
	if (words_w)
		return;
	mac_name(name, which);
	double a = name_line(name, 0, 0, 0, 0), b = name_line(which, 1, 0, 0, 0);
	int w = (int)(a > b ? a : b) + 8;
	unsigned char *all = w <= NAME_WIDEST ? calloc(NAME_ROWS, w) : NULL;
	if (!all)
		return;
	for (int y = 0; y < NAME_ROWS; y++)
		words[y] = all + y * w;
	words_w = w;
	words_h = NAME_ROWS;
	name_line(name, 0, (w - a) / 2, 70, 1);
	name_line(which, 1, (w - b) / 2, 152, 1);
}
#define WORDS_COMPOSE compose_words()
