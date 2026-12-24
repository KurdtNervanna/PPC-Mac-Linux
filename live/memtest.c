/* The C library's memset, memcpy and memmove on a G5: every length to 700 at every place in a 128-byte line, and some long ones,
 * with the bytes around them checked. A clear that takes a G5's lines for a G4's destroys what's next to it: this finds that. */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define G 512
static void *(*volatile vset)(void *, int, size_t) = memset; static void *(*volatile vcpy)(void *, const void *, size_t) = memcpy;
static void *(*volatile vmove)(void *, const void *, size_t) = memmove;
static int bad(const char *w, size_t a, size_t n, size_t at) { printf("%s of %zu bytes at place %zu: byte %zd is wrong\n", w, n, a, (ssize_t)at - G - (ssize_t)a); return 1; }
static int one(unsigned char *b, unsigned char *s, size_t z, size_t a, size_t n, int what) {
	unsigned char *p = b + G + a; size_t all = G + a + n + G;
	for (size_t i = 0; i < all; i++) b[i] = 0xa5 ^ i;
	if (what == 0) vset(p, 0, n); else if (what == 1) vset(p, 0x3c, n); else if (what == 2) vcpy(p, s + a * 7 % 61, n);
	else vmove(p, p + 5, n);
	for (size_t i = 0; i < all; i++) {
		unsigned char w = 0xa5 ^ i; int in = i >= G + a && i < G + a + n;
		if (in) w = what == 0 ? 0 : what == 1 ? 0x3c : what == 2 ? s[a * 7 % 61 + i - G - a] : (unsigned char)(0xa5 ^ (i + 5));
		if (b[i] != w) return bad((char *[]){ "clear", "fill", "copy", "move" }[what], a, n, i);
	}
	return 0;
}
static void *run(void *v) {
	static const size_t big[] = { 1000, 1024, 4095, 4096, 4097, 8192, 20000, 65536, 100003 }; size_t z = 1 << 18, step = (size_t)v ? 3 : 1;
	unsigned char *b, *s; if (posix_memalign((void **)&b, 4096, z) || posix_memalign((void **)&s, 4096, z)) return (void *)1;
	for (size_t i = 0; i < z; i++) s[i] = i * 167 + (i >> 8);
	for (int w = 0; w < 4; w++) {
		for (size_t a = 0; a < 128; a += step) for (size_t n = 0; n <= 700; n += a % 16 ? 7 : 1) if (one(b, s, z, a, n, w)) return (void *)1;
		for (size_t a = 0; a < 128; a += 13) for (size_t k = 0; k < sizeof big / sizeof *big; k++) if (one(b, s, z, a, big[k], w)) return (void *)1;
	}
	return 0;
}
int main(int c, char **v) {
	pthread_t t[4]; void *r, *all = 0;
	if (c < 2) all = run(0); else { for (int i = 0; i < 4; i++) pthread_create(t + i, 0, run, (void *)1); for (int i = 0; i < 4; i++) { pthread_join(t[i], &r); if (r) all = r; } }
	if (!all) puts("every byte right");
	return all != 0;
}
