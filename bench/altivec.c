/* altivec.c: the work for the processor's vector unit (AltiVec), four numbers or sixteen bytes at once. Compiled with -maltivec, and only called where the processor
 * has one.   GPL-2.0-or-later. */
#include <altivec.h>
#include "run.h"
void vec_transform(const float *m, const float *in, float *out, int n)	/* N points of 4 numbers by a matrix of 4 columns, as 3D programs do */
{
	const vector float a = vec_ld(0, m), b = vec_ld(16, m), c = vec_ld(32, m), d = vec_ld(48, m), zero = (vector float)vec_splat_u32(0); int i;
	for (i = 0; i + 4 <= n; i += 4) {	/* four points side by side, so that the unit's long pipeline stays full */
		vector float p = vec_ld(i * 16, in), q = vec_ld(i * 16 + 16, in), r = vec_ld(i * 16 + 32, in), s = vec_ld(i * 16 + 48, in), w, x, y, z;
		w = vec_madd(a, vec_splat(p, 0), zero); x = vec_madd(a, vec_splat(q, 0), zero); y = vec_madd(a, vec_splat(r, 0), zero); z = vec_madd(a, vec_splat(s, 0), zero);
		w = vec_madd(b, vec_splat(p, 1), w); x = vec_madd(b, vec_splat(q, 1), x); y = vec_madd(b, vec_splat(r, 1), y); z = vec_madd(b, vec_splat(s, 1), z);
		w = vec_madd(c, vec_splat(p, 2), w); x = vec_madd(c, vec_splat(q, 2), x); y = vec_madd(c, vec_splat(r, 2), y); z = vec_madd(c, vec_splat(s, 2), z);
		w = vec_madd(d, vec_splat(p, 3), w); x = vec_madd(d, vec_splat(q, 3), x); y = vec_madd(d, vec_splat(r, 3), y); z = vec_madd(d, vec_splat(s, 3), z);
		vec_st(w, i * 16, out); vec_st(x, i * 16 + 16, out); vec_st(y, i * 16 + 32, out); vec_st(z, i * 16 + 48, out);
	}
}
void vec_mix(const unsigned char *a, const unsigned char *b, unsigned char *out, int n)	/* two pictures of N bytes, half and half */
{
	int i; for (i = 0; i + 64 <= n; i += 64) {
		vec_st(vec_avg(vec_ld(i, a), vec_ld(i, b)), i, out); vec_st(vec_avg(vec_ld(i + 16, a), vec_ld(i + 16, b)), i + 16, out);
		vec_st(vec_avg(vec_ld(i + 32, a), vec_ld(i + 32, b)), i + 32, out); vec_st(vec_avg(vec_ld(i + 48, a), vec_ld(i + 48, b)), i + 48, out);
	}
}
