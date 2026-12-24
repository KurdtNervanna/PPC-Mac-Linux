# What G4 Linux's installer does differently on a G5. Its script (g4-install, changed by live/installer.py) reads this file and calls these.
G5_CD=/mnt/live/cdrom/boot/g5/vmlinux; G5_R=$(uname -r)	# the disc's kernel, which is running
G5_OWN="/usr/bin/g4-install /usr/bin/g4-installer /usr/libexec/g4linux/g4-kernel-flavour /usr/libexec/g4linux/g4-graphics /usr/bin/g4-splash /usr/bin/g4-splash-down /usr/share/g4linux/models.txt /etc/grub.d/41_g4linux /etc/grub.d/45_g4linux_update /etc/cron.daily/g4-auto-update"

# The system to install: G4 Linux with the G5's part over it, as built, without what this session changed. And the G5's own disks, whose
# driver the disc leaves alone until somebody starts the installer.
g5_start() {
	modprobe sata_svw 2>/dev/null
	LIVE=/run/g5linux/system; mkdir -p "$LIVE"
	mountpoint -q "$LIVE" || mount -t overlay -o ro,lowerdir=/mnt/live/g5:/mnt/live/lower g5system "$LIVE"
}

g5_check_disc() {
	cat "$G5_CD" /mnt/live/cdrom/g4linux/g5.sfs 2>&3 > /dev/null ||
		fail "Part of the disc can't be read, so nothing was changed. Burn it again at a low speed (4x), or start from a USB stick."
}

# The 64-bit kernel, its modules, and the start-up archive that finds the disk (live/disk-init.sh)
g5_kernel() {
	install -m 644 "$G5_CD" "$T/boot/vmlinux-$G5_R" 2>&3 || fail "Copying the G5's kernel failed."
	[ -s "$T/boot/initramfs-$G5_R.img" ] && [ -s "$T/usr/lib/modules/$G5_R/modules.dep" ] || fail "The disc has no modules for its kernel ($G5_R)."
	note "G5: kernel $G5_R"
}

# Not for the disc only any more: the disks' driver. And G4 Linux's updates bring no G4 kernel, and leave the files alone that are different
# on a G5: Portage must not know them as its packages' (it would remove them with the old version), nor install them again.
g5_configure() {
	local f c
	rm -f "$T/etc/modprobe.d/g5-no-disks.conf"
	mkdir -p "$T/etc/portage/package.mask"
	printf '%s\n' "# A G5 has a kernel of its own (/boot/vmlinux-$G5_R): these are for a G4." sys-kernel/g4linux-kernel sys-kernel/g4linux-kernel-smp > "$T/etc/portage/package.mask/g5linux"
	printf '\n# %s\nINSTALL_MASK="%s"\n' "Files that are different on a G5: updates leave them as they are." "$G5_OWN" >> "$T/etc/portage/make.conf"
	for f in $G5_OWN; do
		for c in $(grep -lF "obj $f " "$T"/var/db/pkg/*/*/CONTENTS 2>/dev/null); do
			awk -v f="$f" '!($1 == "obj" && $2 == f)' "$c" > "$c.g5" && cat "$c.g5" > "$c"; rm -f "$c.g5"
		done
	done
}

# The start-up menu: the graphics that this session was started with, in every entry; "Graphics" in the menu has the others (41_g4linux).
g5_grub_default() {
	local a g=""
	for a in $(cat /proc/cmdline); do
		case "$a" in g4linux.graphics=*|nouveau.modeset=*|radeon.modeset=*|maxcpus=*) g="$g $a" ;; esac
	done
	# (tests in QEMU: the self-test, on the serial port)
	if grep -q ' g5\.test=' /proc/cmdline; then for a in $(cat /proc/cmdline); do case "$a" in g5.test=*|console=*|modprobe.blacklist=*) g="$g $a" ;; esac; done; fi
	sed -i "s|^GRUB_CMDLINE_LINUX=\"\(.*\)\"\$|# How the graphics are used: as when this was installed. (The menu's \"Graphics\" has the other ways.)\nexport G5LINUX_GRAPHICS=\"${g# }\"\nGRUB_CMDLINE_LINUX=\"\1 \$G5LINUX_GRAPHICS\"|" "$T/etc/default/grub"
	grep -q '^export G5LINUX_GRAPHICS=' "$T/etc/default/grub" || fail "Could not write the start-up menu's settings."
}

# The firmware's name for a disk on a G5's Serial ATA, which G4 Linux's installer (and ofpathname) doesn't know: the controller, k2-sata@PORT,
# disk@0. "hd" if that is what the firmware's own name for the first disk stands for; its names leave out the addresses (/ht/pci@3/... for
# /ht@0,f2000000/pci@3/...). Nothing, and G4 Linux's way is used, for a disk that isn't on it.
g5_node() {	# g5_node NAME: the device tree's node for a firmware's name
	local n p d="${G4_DT:-/proc/device-tree}" f
	while IFS= read -r -d / p; do
		[ -n "$p" ] || continue
		n=""
		for f in "$d/$p" "$d/$p"@*; do [ -d "$f" ] && { n=$f; break; }; done
		[ -n "$n" ] || return 1; d=$n
	done <<< "$1/"
	echo "$d"
}
g5_boot_device() {
	local d m port ctl dev hd s=${G4_SYS:-/sys}
	d=$(readlink -f "$s/block/${DISK#/dev/}/device" 2>/dev/null) || return 1
	case "$d" in */ata[0-9]*/*) ;; *) return 1 ;; esac
	m=${d%%/ata[0-9]*}; port=${d#"$m"/}; port=${port%%/*}
	[ "$(basename "$(readlink -f "$m/driver")")" = sata_svw ] || return 1
	ctl=$(tr -d '\0' < "$m/devspec" 2>/dev/null) && [ -n "$ctl" ] || return 1
	port=$(cat "$m/$port/ata_port/$port/port_no" 2>/dev/null) && [ "${port:-0}" -ge 1 ] || return 1	# (counted from 1)
	dev="$ctl/k2-sata@$((port - 1))/disk@0"
	hd=$(tr -d '\0' < "${G4_DT:-/proc/device-tree}/aliases/hd" 2>/dev/null)
	note "firmware (G5): $dev, hd ${hd:-?}"
	[ -n "$hd" ] && [ "$(g5_node "$hd")" = "$(g5_node "$dev")" ] && [ -n "$(g5_node "$dev")" ] && dev=hd
	printf '%s:%s,\\System\\Library\\CoreServices\\grub.elf\n' "$dev" "${BOOTPART##*[!0-9]}"
}
