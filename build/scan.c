/* Which programs hold instructions that behave differently on a G5 (PowerPC 970)? One line per file that does.
 * dcbz clears a whole cache line: 32 bytes on a G4, 128 on a G5, so code that counts on 32 destroys its neighbours' data.
 * dcba and mcrxr don't exist on a 970 (Linux emulates them); dcbzl is the one that is 128 bytes everywhere on a 970. */
#include <elf.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <arpa/inet.h>
#define N 4
static const char *nm[N] = { "dcbz", "dcbzl", "dcba", "mcrxr" };
static int op(unsigned w) {
	unsigned x = w >> 1 & 0x3ff, d = w >> 21 & 31;
	if (w >> 26 != 31 || w & 1) return -1;
	if (x == 1014) return d == 0 ? 0 : d == 1 ? 1 : -1;
	if (x == 758 && !d) return 2;
	return x == 512 && !(w & 0x007ff800) ? 3 : -1;
}
int main(int c, char **v) {
	for (int a = 1; a < c; a++) {
		int f = open(v[a], O_RDONLY); struct stat s; if (f < 0 || fstat(f, &s) || s.st_size < 52) { if (f >= 0) close(f); continue; }
		unsigned char *d = mmap(0, s.st_size, PROT_READ, MAP_PRIVATE, f, 0); close(f); if (d == MAP_FAILED) continue;
		if (!memcmp(d, "\177ELF\1\2", 6) && ntohs(((Elf32_Ehdr *)d)->e_machine) == EM_PPC) {
			Elf32_Ehdr *e = (void *)d; Elf32_Shdr *h = (void *)(d + ntohl(e->e_shoff)); int n = ntohs(e->e_shnum), k[N] = {0}; unsigned at[N][8];
			if (ntohl(e->e_shoff) + (off_t)n * sizeof *h <= s.st_size) for (int i = 0; i < n; i++) if (ntohl(h[i].sh_type) == SHT_PROGBITS && ntohl(h[i].sh_flags) & SHF_EXECINSTR) {
				unsigned o = ntohl(h[i].sh_offset), z = ntohl(h[i].sh_size), b = ntohl(h[i].sh_addr); if ((off_t)o + z > s.st_size) continue;
				for (unsigned j = 0; j + 4 <= z; j += 4) { int t = op(ntohl(*(unsigned *)(d + o + j))); if (t >= 0) { if (k[t] < 8) at[t][k[t]] = b + j; k[t]++; } } }
			int any = 0; for (int t = 0; t < N; t++) any |= k[t];
			printf("P\n"); if (any) { printf("%s", v[a]); for (int t = 0; t < N; t++) if (k[t]) { printf(" %s=%d", nm[t], k[t]); for (int j = 0; j < k[t] && j < 8; j++) printf(",%x", at[t][j]); } puts(""); }
		}
		munmap(d, s.st_size);
	}
	return 0;
}
