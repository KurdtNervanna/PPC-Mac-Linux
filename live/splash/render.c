/* SPDX-License-Identifier: GPL-2.0-or-later */
/* The start-up picture into a file instead of onto a screen, to look at it anywhere (from G4 Linux's splash/test-render.c):
 *   render WIDTH HEIGHT BITS PERCENT FILE.ppm		BITS: 32; 8; or 7, 8 bits where Linux can't set the colours. G4LINUX_MARK=3, 4 or 5 */
#define SPLASH_TEST
#include "g4-splash.c"

int main(int argc, char **argv)
{
	static unsigned short c[3][256];
	if (argc != 6)
		return 2;
	W = atoi(argv[1]); H = atoi(argv[2]); bpp = atoi(argv[3]) == 32 ? 32 : 8; shades = atoi(argv[3]) == 8;
	double shown = atoi(argv[4]) / 100.0;
	var.red = (struct fb_bitfield){16, 8, 0};
	var.green = (struct fb_bitfield){8, 8, 0};
	var.blue = (struct fb_bitfield){0, 8, 0};
	fix.line_length = W * bpp / 8;
	fb = calloc((size_t)W * H, 4);
	eight_table(c);
	choose_colours("/nonexistent");
	words_at = shown > .4 ? 256 : 0;
	draw_afresh(shown + (shown == 1 ? .1 : 0));
	FILE *f = fopen(argv[5], "wb");
	if (!f)
		return 1;
	fprintf(f, "P6\n%d %d\n255\n", W, H);
	for (int i = 0; i < W * H; i++) {
		uint32_t v = bpp == 32 ? ((uint32_t *)fb)[i] : (uint32_t)(c[0][fb[i]] >> 8) << 16 | (uint32_t)(c[1][fb[i]] >> 8) << 8 | c[2][fb[i]] >> 8;
		fputc(v >> 16 & 255, f); fputc(v >> 8 & 255, f); fputc(v & 255, f);
	}
	return fclose(f) != 0;
}
