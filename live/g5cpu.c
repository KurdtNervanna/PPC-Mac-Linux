/* g5cpu.mod, for GRUB 2 on Macs: "insmod" sets the variable mac_cpu to g3, g4 or g5 (or other), from the processor's own version register.
 * SPDX-License-Identifier: GPL-3.0-or-later (as GRUB is) */
extern int grub_env_set(const char *name, const char *value);
static const char license[] __attribute__((used, section(".module_license"))) = "LICENSE=GPLv3+";
__asm__(".section .modname,\"\",@progbits\n\t.string \"g5cpu\"\n\t.previous");
static void __attribute__((used)) grub_mod_init(void *mod)
{
	unsigned int v;
	const char *c = "other";
	(void) mod;
	__asm__ volatile("mfpvr %0" : "=r" (v));
	switch (v >> 16) {
	case 0x0039: case 0x003c: case 0x0044: case 0x0045:	/* 970, 970FX, 970MP, 970GX */
		c = "g5"; break;
	case 0x000c: case 0x800c:				/* 7400, 7410 */
	case 0x8000: case 0x8001: case 0x8002: case 0x8003: case 0x8004:	/* 7450, 7455, 7447, 7447A, 7448 */
		c = "g4"; break;
	case 0x0008: case 0x7000: case 0x7002:			/* 740/750 and its like, 750FX, 750GX */
		c = "g3"; break;
	}
	grub_env_set("mac_cpu", c);
}
static void __attribute__((used)) grub_mod_fini(void) { }
