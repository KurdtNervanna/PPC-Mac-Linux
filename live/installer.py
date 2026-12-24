# G4 Linux's installer, for a G5 (usr/libexec/g5linux/install.sh has what is new): installer.py SYS OUT. Each change must fit exactly once.
import os, sys
S, R = sys.argv[1:3]
def change(f, *subs):
    s = open(S + f, "rb").read()
    for a, b in subs:
        a, b = a.encode(), b.encode(); assert s.count(a) == 1, (f, s.count(a), a)
        s = s.replace(a, b)
    os.makedirs(os.path.dirname(R + f), exist_ok=True); open(R + f, "wb").write(s); os.chmod(R + f, 0o755)
change("/usr/bin/g4-install",
    ('[ -d "$LIVE/etc" ] || die', '. /usr/libexec/g5linux/install.sh; g5_start\n[ -d "$LIVE/etc" ] || die'),
    # a G5's own disks: the start-up archive has that driver
    ('[ -e "$m/initstate" ] && {', '[ -e "$m/initstate" ] && [ "${m##*/}" != sata_svw ] && {'),
    ('''		at=$((at + 8 * 1048576))
	done
}''', '''		at=$((at + 8 * 1048576))
	done
	g5_check_disc
}'''),
    # neither of the G4's kernels
    ('KERNEL_SKIP+=(--exclude="/var/db/pkg/sys-kernel/g4linux-kernel-smp-*")', 'KERNEL_SKIP+=(--exclude="/var/db/pkg/sys-kernel/g4linux-kernel-*")'),
    ('''Copying the system failed."
	set_capabilities
''', '''Copying the system failed."
	set_capabilities
	g5_kernel
'''),
    ('	rm -f "$T/etc/runlevels/boot/g4-live"\n', '	rm -f "$T/etc/runlevels/boot/g4-live"\n	g5_configure\n'),
    ('	# The disk\'s name in the Mac\'s startup picker (hold Option at the chime):\n', '	g5_grub_default\n	# The disk\'s name in the Mac\'s startup picker (hold Option at the chime):\n'),
    ('	local n="${BOOTPART##*[!0-9]}" ctl hd dev="" unit\n', '	g5_boot_device && return\n	local n="${BOOTPART##*[!0-9]}" ctl hd dev="" unit\n'))
# The graphical installer is a program: two sentences in it are about a G4. The new ones are no longer.
def text(a, b): a += "\0"; assert len(b) < len(a); return a, b + "\0" * (len(a) - len(b))
rest = " Installing takes a while from a CD: you'll choose a disk, then the installer does the rest. Nothing is changed until you agree to it."
change("/usr/bin/g4-installer",
    text("G4 Linux is made for G4 Macs alone, from the kernel to the Dock." + rest, "This is G4 Linux 27 with a 64-bit kernel, for a G5." + rest),
    (" is too big: a G4 can only start from", " is too big: a G5 can only start from"))
# While a yearly update is on trial, the menu's extra entries need the start-up archive too
change("/etc/grub.d/45_g4linux_update", ('	echo "	linux $(make_system_path_relative_to_its_root "$boot/vmlinux-$3") $args $4"\n',
    '	echo "	linux $(make_system_path_relative_to_its_root "$boot/vmlinux-$3") $args $4"\n	[ ! -f "$boot/initramfs-$3.img" ] || echo "	initrd $(make_system_path_relative_to_its_root "$boot/initramfs-$3.img")"\n'))
