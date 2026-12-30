/* SPDX-License-Identifier: GPL-2.0-or-later */
/* The letters for the Mac's name under the start-up picture, as pictures: the start-up itself needs no font library. (After G4 Linux's splash/mkwords.c, which
 * makes one name. Here it isn't known before the start which Mac it is: names.h puts the words together.)
 *   mkletters FONT > letters-for-names.h */
#include <ft2build.h>
#include FT_FREETYPE_H
#include <stdio.h>
#include <stdlib.h>
#define FIRST 32
#define LAST 126

static void die(const char *why) { fprintf(stderr, "mkletters: %s\n", why); exit(1); }
int main(int argc, char **argv)
{
	static const int size[2] = {74, 52};	/* the name, and what comes under it: for a screen of 1843 rows, 2.4 times 768 */
	FT_Library lib;
	FT_Face face;
	if (argc != 2 || FT_Init_FreeType(&lib) || FT_New_Face(lib, argv[1], 0, &face))
		die("usage: mkletters FONT");
	printf("/* Made by live/splash/mkletters.c. */\nstruct letter { int at; short w, h, left, top; float next; };\n");
	for (int s = 0; s < 2; s++) {
		int at = 0;
		FT_Set_Pixel_Sizes(face, 0, size[s]);
		printf("static const unsigned char ink%d[] = {\n", s);
		for (int pass = 0; pass < 2; pass++) {
			if (pass)
				printf("};\nstatic const struct letter letter%d[] = {\n", s);
			for (int c = FIRST; c <= LAST; c++) {
				FT_Bitmap *b = &face->glyph->bitmap;
				if (!FT_Get_Char_Index(face, c) || FT_Load_Char(face, c, FT_LOAD_NO_HINTING | FT_LOAD_RENDER))
					die("the font lacks a letter");
				for (unsigned y = 0; !pass && y < b->rows; y++, printf("\n"))
					for (unsigned x = 0; x < b->width; x++)
						printf("%d,", b->buffer[(int)y * b->pitch + (int)x] >> 1);
				if (!pass)
					continue;
				printf("\t{%d, %u, %u, %d, %d, %.3ff},\n", at, b->width, b->rows, face->glyph->bitmap_left, face->glyph->bitmap_top, face->glyph->linearHoriAdvance / 65536.0 + size[s] * 0.012);
				at += b->width * b->rows;
			}
		}
		printf("};\n");
	}
	return 0;
}
