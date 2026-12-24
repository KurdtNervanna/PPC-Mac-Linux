/* SPDX-License-Identifier: GPL-2.0-or-later */
/* The start-up picture on a screen with 8 bits a pixel (256 colours), as the firmware of a Mac leaves it and "safe graphics" keeps it.
 * Colours 40 to 255 are a cube of 6 x 6 x 6 that G4 Linux's kernel loads through the firmware (its patch 0013), and a pattern of 4 x 4 pixels
 * mixes them for those between, as its X driver does (xf86-video-fbdev's dither8.h). Where Linux can set the screen's colours (a Radeon, not a
 * GeForce), 16 to 38 become the dark background's own shades, and 39 the unlit letters' grey, so that both are smooth. 0 to 15 are the console's. */
enum { SHADES = 23, SHADE = 16, GREY = 39, CUBE = 40 };
static int shades;	/* 16 to 39 are ours */

static void eight_table(unsigned short c[3][256])	/* what each colour is, from 16 on */
{
	for (int i = 0; i < SHADES; i++) {
		double t = (double)i / (SHADES - 1);
		c[0][SHADE + i] = 257 * (int)(26 + (9 - 26) * t + 0.5);
		c[1][SHADE + i] = 257 * (int)(29 + (10 - 29) * t + 0.5);
		c[2][SHADE + i] = 257 * (int)(36 + (13 - 36) * t + 0.5);
	}
	for (int k = 0; k < 3; k++)
		c[k][GREY] = 257 * UNLIT[k];
	for (int i = 0; i < 216; i++) {
		c[0][CUBE + i] = i / 36 * 0x3333;
		c[1][CUBE + i] = i / 6 % 6 * 0x3333;
		c[2][CUBE + i] = i % 6 * 0x3333;
	}
}

static int eight_colours(void)	/* 1: there is a palette, set here if Linux can */
{
	static unsigned short c[3][256];
	if (fix.visual != FB_VISUAL_PSEUDOCOLOR && fix.visual != FB_VISUAL_STATIC_PSEUDOCOLOR)
		return 0;
	eight_table(c);
	struct fb_cmap m = {.start = SHADE, .len = 256 - SHADE, .red = c[0] + SHADE, .green = c[1] + SHADE, .blue = c[2] + SHADE};
	/* (offb says yes to new colours on every chip, but only sets them where it calls the palette changeable) */
	shades = ioctl(screen, FBIOPUTCMAP, &m) == 0 && fix.visual == FB_VISUAL_PSEUDOCOLOR;
	return 1;
}

static unsigned char eight(int x, int y, int r, int g, int b)
{
	static const unsigned char bayer[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
	int at = (2 * bayer[(y & 3) << 2 | (x & 3)] + 1) * 255 / 2;
	if (shades && r <= 26 && g <= 29 && b <= 36)
		return SHADE + ((36 - b) * (SHADES - 1) * 2 + 23) / 46;
	if (shades && r <= UNLIT[0] && g <= UNLIT[1] && b <= UNLIT[2])	/* a grey letter's edge */
		return r > (UNLIT[0] + 17) / 2 ? GREY : SHADE + SHADES / 2;
#define STEP(v) (((v) * 5 * 16 + at) / (255 * 16))
	return CUBE + STEP(r) * 36 + STEP(g) * 6 + STEP(b);
}
