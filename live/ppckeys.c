/* ppckeys.mod, for GRUB 2 on Macs: "insmod" sets the variable shift_held to 1 or 0: whether Shift is down at this moment. If the firmware can't tell, it stays unset.
 * A Mac's firmware has the method "get-key-map" on its keyboard: 32 bytes, a bit for each key by its USB number, the highest bit first. Some give only the place of
 * these bytes, others the length too, as Apple's published BootX says (sl_words.c), so a word in the firmware's own language sorts that out and hands over byte 28.
 * SPDX-License-Identifier: GPL-3.0-or-later (as GRUB is) */
extern int grub_env_set(const char *name, const char *value);
extern int grub_ieee1275_get_integer_property(unsigned int node, const char *name, unsigned int *value, unsigned long size, int *actual);
extern unsigned int grub_ieee1275_chosen;
extern int (*grub_ieee1275_entry_fn)(void *);
extern void grub_millisleep(unsigned int ms);
static const char license[] __attribute__((used, section(".module_license"))) = "LICENSE=GPLv3+";
__asm__(".section .modname,\"\",@progbits\n\t.string \"ppckeys\"\n\t.previous");
static const char word[] = ": ppckeys >r \" get-key-map\" r@ ihandle>phandle find-method if drop -1 \" get-key-map\" r> $call-method"	/* ( keyboard -- byte 28, or -1 ) */
	" over -1 = if nip h# 20 else rot drop then h# 1d < if drop -1 else h# 1c + c@ then else r> drop -1 then ; ppckeys";
static int held(unsigned int keyboard)	/* 1, 0, or -1: it can't tell */
{
	static int known;
	int i;
	if (!keyboard || keyboard == ~0U)
		return -1;
	for (i = 0; i < 8; i++) {	/* a few times: a keyboard that was only just opened needs a moment */
		struct { const char *service; unsigned int given, returned; const char *line; unsigned int keyboard, failed; int keys; } a = { "interpret", 2, 2, known ? "ppckeys" : word, keyboard, 1, -1 };
		if (grub_ieee1275_entry_fn(&a) || a.failed)
			return -1;
		known = 1;
		if (a.keys < 0 || a.keys > 255)
			return -1;
		if (a.keys & 0x44)	/* the left Shift is key 225, the right one 229 */
			return 1;
		grub_millisleep(15);
	}
	return 0;
}
static unsigned int opened(const char *name)
{
	struct { const char *service; unsigned int given, returned; const char *name; unsigned int instance; } a = { "open", 1, 1, name, 0 };
	return grub_ieee1275_entry_fn(&a) ? 0 : a.instance;
}
static void __attribute__((used)) grub_mod_init(void *mod)
{
	unsigned int keyboard = 0;
	int size = 0, shift;
	(void) mod;
	if (grub_ieee1275_get_integer_property(grub_ieee1275_chosen, "stdin", &keyboard, sizeof keyboard, &size) || size != 4)
		keyboard = 0;
	shift = held(keyboard);
	if (shift < 0)
		shift = held(opened("keyboard"));
	if (shift < 0)
		shift = held(opened("kbd"));
	if (shift >= 0)
		grub_env_set("shift_held", shift ? "1" : "0");
}
static void __attribute__((used)) grub_mod_fini(void) { }
