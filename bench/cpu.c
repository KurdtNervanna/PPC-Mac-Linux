/* cpu.c: the processor and the memory. All of it is our own code, compiled the same way for every Mac, so that the numbers compare the Macs and not the libraries. Each
 * work has a result that is known beforehand or can be checked.   GPL-2.0-or-later. */
#include <math.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/auxv.h>
#include <unistd.h>
#include "run.h"

static uint32_t next(uint32_t *s) { *s ^= *s << 13; *s ^= *s >> 17; *s ^= *s << 5; return *s; }	/* (Marsaglia's xorshift: the same numbers each time) */
static void *room(size_t n) { void *p = NULL; if (posix_memalign(&p, 128, n)) { fprintf(stderr, "no memory\n"); exit(1); } memset(p, 0, n); return p; }

/* ---- Packing: finds what came before, as zip does, and unpacks it again ---- */
enum { TEXT = 256 << 10 };
typedef struct { unsigned char *text, *small, *back; int *seen, size, bad; } Pack;
static int pack(const unsigned char *in, int n, unsigned char *out, int *seen)	/* a byte 0-127: so many plus one plain bytes follow; 128-255: so many minus 124 bytes from as far back as the next two say */
{
	int i = 0, o = 0, plain = 0, k; memset(seen, 255, 8192 * sizeof *seen);
	while (i < n) {
		int len = 0, from = -1;
		if (i + 4 <= n) { uint32_t w = (uint32_t)in[i] << 24 | in[i + 1] << 16 | in[i + 2] << 8 | in[i + 3], h = w * 2654435761u >> 19; from = seen[h]; seen[h] = i; if (from >= 0 && i - from < 65536) while (len < 131 && i + len < n && in[from + len] == in[i + len]) len++; }
		if (len >= 4) { if (plain) { out[o++] = plain - 1; for (k = plain; k; k--) out[o++] = in[i - k]; plain = 0; } out[o++] = 124 + len; out[o++] = (i - from) >> 8; out[o++] = i - from; i += len; }
		else { i++; if (++plain == 128) { out[o++] = 127; for (k = 128; k; k--) out[o++] = in[i - k]; plain = 0; } }
	}
	if (plain) { out[o++] = plain - 1; for (k = plain; k; k--) out[o++] = in[n - k]; }
	return o;
}
static int unpack(const unsigned char *in, int n, unsigned char *out)
{
	int i = 0, o = 0; while (i < n) { int c = in[i++], k; if (c < 128) for (k = 0; k <= c; k++) out[o++] = in[i++]; else { int far = in[i] << 8 | in[i + 1]; i += 2; for (k = c - 124; k; k--, o++) out[o] = out[o - far]; } }
	return o;
}
static void *make_pack(void)
{
	static const char *const words[] = { "the ", "Mac ", "and ", "a ", "of ", "processor ", "memory ", "with ", "screen ", "in ", "to ", "that ", "Linux ", "graphics ", "is ", "disk ", "for ", "colour ", "it ", "window ", "\n", "program ", "picture ", "fast ", "slow ", "every ", "new ", "old ", "on ", "PowerPC ", "from ", "file " };
	Pack *p = room(sizeof *p); uint32_t s = 2005; int n = 0; p->text = room(TEXT + 16); p->small = room(TEXT * 2); p->back = room(TEXT * 2); p->seen = room(8192 * sizeof(int));
	while (n < TEXT) { uint32_t r = next(&s); const char *w = words[(r & r >> 5) & 31]; if ((r >> 10 & 15) == 0) p->text[n++] = '0' + (r >> 14) % 10; else while (*w && n < TEXT) p->text[n++] = *w++; }
	return p;
}
static void do_pack(void *d, int n) { Pack *p = d; while (n--) { p->size = pack(p->text, TEXT, p->small, p->seen); if (unpack(p->small, p->size, p->back) != TEXT || memcmp(p->text, p->back, TEXT)) p->bad = 1; } }

/* ---- SHA-256: sums, shifts and turns, without any luck in it ---- */
enum { BLOCK = 64 << 10 };
static unsigned char hashed[BLOCK]; static uint32_t sha[8];
static void do_sha(void *d, int n)
{
	static const uint32_t k[64] = { 0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa,
		0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624,
		0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2 };
#define R(x, n) ((x) >> (n) | (x) << (32 - (n)))
	while (n--) {
		uint32_t h[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 }, w[64], v[8]; int b, i;
		for (b = 0; b <= BLOCK / 64; b++) {
			if (b < BLOCK / 64) for (i = 0; i < 16; i++) { const unsigned char *p = hashed + b * 64 + i * 4; w[i] = (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; } else { for (i = 1; i < 15; i++) w[i] = 0; w[0] = 0x80000000; w[15] = BLOCK * 8; }	/* (the last block is the length) */
			for (i = 16; i < 64; i++) w[i] = w[i - 16] + w[i - 7] + (R(w[i - 15], 7) ^ R(w[i - 15], 18) ^ w[i - 15] >> 3) + (R(w[i - 2], 17) ^ R(w[i - 2], 19) ^ w[i - 2] >> 10);
			memcpy(v, h, 32); for (i = 0; i < 64; i++) {
				uint32_t a = v[7] + (R(v[4], 6) ^ R(v[4], 11) ^ R(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + k[i] + w[i], e = (R(v[0], 2) ^ R(v[0], 13) ^ R(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
				v[7] = v[6]; v[6] = v[5]; v[5] = v[4]; v[4] = v[3] + a; v[3] = v[2]; v[2] = v[1]; v[1] = v[0]; v[0] = a + e;
			}
			for (i = 0; i < 8; i++) h[i] += v[i];
		}
		memcpy(sha, h, 32);
	}
}

/* ---- Sorting: decisions that no processor can guess ---- */
enum { MANY = 32768 };
static uint32_t given[MANY], sorted[MANY]; static int unsorted;
static void sort(uint32_t *a, int n)
{
	while (n > 12) {
		uint32_t p = a[n / 2], lo = a[0] < a[n - 1] ? a[0] : a[n - 1], hi = a[0] < a[n - 1] ? a[n - 1] : a[0], t; int i = -1, j = n; if (p < lo) p = lo; if (p > hi) p = hi;	/* (the middle one of three) */
		for (;;) { do i++; while (a[i] < p); do j--; while (a[j] > p); if (i >= j) break; t = a[i]; a[i] = a[j]; a[j] = t; }
		if (j + 1 < n - j - 1) { sort(a, j + 1); a += j + 1; n -= j + 1; } else { sort(a + j + 1, n - j - 1); n = j + 1; }
	}
	{ int i, j; for (i = 1; i < n; i++) { uint32_t x = a[i]; for (j = i; j && a[j - 1] > x; j--) a[j] = a[j - 1]; a[j] = x; } }
}
static void do_sort(void *d, int n) { int i; while (n--) { memcpy(sorted, given, sizeof given); sort(sorted, MANY); for (i = 1; i < MANY; i++) unsorted |= sorted[i - 1] > sorted[i]; } }

/* ---- Fractions: a Fourier transform there and back, in double precision ---- */
enum { POINTS = 1024, LOG = 10 };
typedef struct { double x[POINTS * 2], from[POINTS * 2], turn[POINTS]; } Wave;
static void *make_wave(void) { Wave *w = room(sizeof *w); uint32_t s = 1984; int i; for (i = 0; i < POINTS / 2; i++) { w->turn[i * 2] = cos(2 * M_PI * i / POINTS); w->turn[i * 2 + 1] = sin(2 * M_PI * i / POINTS); } for (i = 0; i < POINTS * 2; i++) w->x[i] = w->from[i] = (next(&s) >> 8) / 16777216. - .5; return w; }
static void fourier(double *x, const double *turn, double way)
{
	int i, j, k, half; for (i = 1, j = 0; i < POINTS; i++) { int b = POINTS / 2; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { double a = x[i * 2], c = x[i * 2 + 1]; x[i * 2] = x[j * 2]; x[i * 2 + 1] = x[j * 2 + 1]; x[j * 2] = a; x[j * 2 + 1] = c; } }
	for (half = 1; half < POINTS; half *= 2) { int step = POINTS / half; for (k = 0; k < half; k++) { double c = turn[k * step], s = turn[k * step + 1] * way; for (i = k; i < POINTS; i += half * 2) { double *p = x + i * 2, *q = p + half * 2, a = q[0] * c - q[1] * s, b = q[0] * s + q[1] * c; q[0] = p[0] - a; q[1] = p[1] - b; p[0] += a; p[1] += b; } } }
}
static void do_wave(void *d, int n) { Wave *w = d; int i; while (n--) { fourier(w->x, w->turn, 1); fourier(w->x, w->turn, -1); for (i = 0; i < POINTS * 2; i++) w->x[i] *= 1. / POINTS; } }
static int wave_bad(Wave *w) { int i; for (i = 0; i < POINTS * 2; i++) if (!(fabs(w->x[i] - w->from[i]) < 1e-6)) return 1; return 0; }

/* ---- AltiVec ---- */
enum { PTS = 512, BYTES = 8192 };
static float matrix[16] __attribute__((aligned(16))) = { .8, .36, -.48, 0, -.6, .48, -.64, 0, 0, .8, .6, 0, 1, 2, 3, 1 }; static float *pin, *pout; static unsigned char *ba, *bb, *bo;
static void do_vec(void *d, int n) { while (n--) { vec_transform(matrix, pin, pout, PTS); vec_mix(ba, bb, bo, BYTES); } }
static void altivec(void)
{
	uint32_t s = 1999; int i, j, k, bad = 0; if (!(getauxval(AT_HWCAP) & 0x10000000)) { skip("altivec", "this processor has no AltiVec"); return; }
	at("altivec"); pin = room(PTS * 16); pout = room(PTS * 16); ba = room(BYTES); bb = room(BYTES); bo = room(BYTES); for (i = 0; i < PTS * 4; i++) pin[i] = i % 4 == 3 ? 1 : (next(&s) >> 8) / 16777216.f; for (i = 0; i < BYTES; i++) { ba[i] = next(&s) >> 9; bb[i] = next(&s) >> 9; }
	got("altivec", speed(do_vec, NULL) * PTS * 28 / 1e6);	/* millions of sums and products a second (the bytes come on top) */
	for (i = 0; i < PTS; i++) for (j = 0; j < 4; j++) { float x = 0; for (k = 0; k < 4; k++) x += matrix[k * 4 + j] * pin[i * 4 + k]; bad |= !(fabsf(x - pout[i * 4 + j]) < 1e-5); }
	for (i = 0; i < BYTES; i++) bad |= bo[i] != (ba[i] + bb[i] + 1) / 2;
	if (bad) wrong("altivec", "the numbers aren't right");
}

/* ---- Memory: far more of it than any cache holds ---- */
enum { DOUBLES = 1 << 20, JUMPS = 1 << 18 };	/* 8 MB each; 256 K places, 64 bytes apart */
static double *ma, *mb, *mc; static uint32_t *ring, place; enum { APART = 16 };
static void do_triad(void *d, int n) { int i; while (n--) { double *restrict a = ma; const double *restrict b = mb, *restrict c = mc; for (i = 0; i < DOUBLES; i += 4) { a[i] = b[i] + 3 * c[i]; a[i + 1] = b[i + 1] + 3 * c[i + 1]; a[i + 2] = b[i + 2] + 3 * c[i + 2]; a[i + 3] = b[i + 3] + 3 * c[i + 3]; } } }
static void do_jump(void *d, int n) { uint32_t p = place; for (n *= 1000; n; n--) p = ring[p]; place = p; }
static void memory(void)
{
	uint32_t s = 1976, *way; int i, bad = 0;
	at("memory"); ma = room(DOUBLES * 8); mb = room(DOUBLES * 8); mc = room(DOUBLES * 8); for (i = 0; i < DOUBLES; i++) { mb[i] = i; mc[i] = 2; } got("memory", speed(do_triad, NULL) * DOUBLES * 24 / 1e6); for (i = 0; i < DOUBLES; i++) bad |= ma[i] != i + 6.; if (bad) wrong("memory", "the numbers aren't right"); free(ma); free(mb); free(mc);
	at("jumps"); ring = room(JUMPS * APART * 4); way = room(JUMPS * 4); for (i = 0; i < JUMPS; i++) way[i] = i; for (i = JUMPS - 1; i > 0; i--) { uint32_t j = next(&s) % i, t = way[i]; way[i] = way[j]; way[j] = t; } for (i = 0; i < JUMPS; i++) ring[i * APART] = way[i] * APART;	/* (Sattolo's way: one ring through all places) */
	got("jumps", speed(do_jump, NULL) / 1e3); for (s = i = 0; i < JUMPS; i++) { s = ring[s]; if (!s) break; } if (i != JUMPS - 1) wrong("jumps", "the ring is broken"); free(ring); free(way);
}

/* ---- All processors at once, each with its own packing and fractions ---- */
static volatile int stop, begin;
static void *busy(void *d) { Pack *p = make_pack(); Wave *w = make_wave(); long n = 0; while (!begin) usleep(1000); while (!stop) { do_pack(p, 1); do_wave(w, 40); n++; } if (p->bad || wave_bad(w)) n = -1; return (void *)n; }
static void all(void)
{
	int n = sysconf(_SC_NPROCESSORS_ONLN), i; long sum = 0; double t; pthread_t th[64]; void *r; if (n < 1) n = 1; if (n > 64) n = 64;
	at("all"); for (i = 0; i < n; i++) if (pthread_create(&th[i], NULL, busy, NULL)) { n = i; break; } if (!n) { skip("all", "no thread could be started"); return; } usleep(300000); begin = 1; t = now(); usleep(3500000); stop = 1;
	for (i = 0; i < n; i++) { pthread_join(th[i], &r); if ((long)r < 0) sum = -999999; sum += (long)r; } t = now() - t; if (sum < 0) wrong("all", "the results aren't right"); else got("all", sum / t);
}

void cpu_tests(void)
{
	static const uint32_t right[8] = { 0x5fce37f3, 0x129150ce, 0x7ec3939b, 0x54016d9c, 0x1fd01364, 0xe27b0a78, 0x8dc63406, 0x4aec76b1 }; uint32_t s = 1998; int i; Pack *p; Wave *w;
	at("pack"); p = make_pack(); got("pack", speed(do_pack, p) * TEXT / 1e6); if (p->bad) wrong("pack", "what was unpacked isn't what was packed");
	at("sha"); for (i = 0; i < BLOCK; i++) hashed[i] = i * 7 + (i >> 8); got("sha", speed(do_sha, NULL) * BLOCK / 1e6); if (memcmp(sha, right, 32)) wrong("sha", "the checksum isn't right");
	at("sort"); for (i = 0; i < MANY; i++) given[i] = next(&s); got("sort", speed(do_sort, NULL) * MANY / 1e6); if (unsorted) wrong("sort", "it isn't in order");
	at("float"); w = make_wave(); got("float", speed(do_wave, w) * (2 * 5. * POINTS * LOG + POINTS * 2) / 1e6); if (wave_bad(w)) wrong("float", "the numbers aren't right");
	altivec(); memory(); all();
}
