/* ppcblack.mod, for GRUB 2 on Macs: "insmod" makes the screen black, in the words of the Mac's own firmware, as Linux's old start-up program yaboot did.
 * GRUB draws on the firmware's screen, which is a light one, and with a hidden menu nothing would clear it until Linux shows its picture.
 * root/usr/libexec/ppc/macos has the same words for the scripts that start GRUB. If the firmware can't do it, the screen stays as it is.
 * SPDX-License-Identifier: GPL-3.0-or-later (as GRUB is) */
extern int (*grub_ieee1275_entry_fn)(void *);
static const char license[] __attribute__((used, section(".module_license"))) = "LICENSE=GPLv3+";
__asm__(".section .modname,\"\",@progbits\n\t.string \"ppcblack\"\n\t.previous");
static const char words[] = ": ppc-black 0 0 0 0 \" color!\" stdout @ $call-method h# ff h# ff h# ff d# 15 \" color!\" stdout @ $call-method"
	" d# 15 to foreground-color 0 to background-color \" \"(0C)\" \" fb8-write\" $find if execute drop else 2drop type then ; ppc-black";
static void __attribute__((used)) grub_mod_init(void *mod)
{
	struct { const char *service; unsigned int given, returned; const char *words; unsigned int failed; } a = { "interpret", 1, 1, words, 0 };
	(void) mod;
	grub_ieee1275_entry_fn(&a);
}
static void __attribute__((used)) grub_mod_fini(void) { }
