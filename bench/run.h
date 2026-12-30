/* run.h: what the parts of ppc-bench-run share.   GPL-2.0-or-later. */
double now(void);					/* seconds */
void at(const char *test);				/* says that TEST begins */
void got(const char *test, double value);		/* what it measured */
void skip(const char *test, const char *why);
void wrong(const char *test, const char *what);		/* it ran, but its result or its picture isn't what it must be */
void info(const char *key, const char *value);
double speed(void (*work)(void *, int), void *d);	/* how often a second WORK can be done: the best of three rounds of 0.8 seconds */

void cpu_tests(void); void draw_tests(void); void gl_tests(void);
/* altivec.c, the only file with a G4's and G5's own instructions */
void vec_transform(const float *m, const float *in, float *out, int n); void vec_mix(const unsigned char *a, const unsigned char *b, unsigned char *out, int n);
