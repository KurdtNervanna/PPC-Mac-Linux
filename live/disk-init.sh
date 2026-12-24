#!/bin/busybox sh
# An installed G5's start-up program, from the archive beside its kernel (/boot/initramfs-*.img): it loads the driver of a G5's own disks, finds
# the system by its ID (g4linux.root=, which g4-install wrote) and starts it, as 32-bit ("uname -m" says ppc: all its programs are).
/bin/busybox --install -s /bin
export PATH=/bin
mkdir -p /etc /proc /sys /mnt/root && ln -sf /proc/mounts /etc/mtab
mount -t proc proc /proc; mount -t sysfs sysfs /sys; mount -t devtmpfs devtmpfs /dev 2>/dev/null
rescue() {
	echo; echo "g5linux: $*"; echo "g5linux: starting a rescue shell (type 'exit' to try again)"
	setsid cttyhack sh
}
[ ! -x /bin/g4-splash ] || g4-splash --still 2>/dev/null &
uuid=; dev=; init=/sbin/init; mode=ro
for a in $(cat /proc/cmdline); do
	case "$a" in g4linux.root=*) uuid=${a#*=} ;; root=/dev/*) dev=${a#*=} ;; init=*) init=${a#*=} ;; rw) mode=rw ;; esac
done
insmod /lib/sata_svw.ko || echo "g5linux: the driver of the Serial ATA disks didn't load"
while :; do
	d=; i=0
	while [ $i -lt 120 ]; do	# (a disk can take a while to turn)
		if [ -n "$uuid" ]; then d=$(findfs "UUID=$uuid" 2>/dev/null) && break; elif [ -b "$dev" ]; then d=$dev; break; fi
		i=$((i + 1)); sleep 0.5
	done
	if [ -z "$d" ]; then rescue "no disk with this system came up (${uuid:-${dev:-no g4linux.root= was given}})"; continue; fi
	mount -t ext4 -o "$mode" "$d" /mnt/root || { rescue "could not mount $d"; continue; }
	[ ! -x "/mnt/root$init" ] && [ ! -L "/mnt/root$init" ] || break
	umount /mnt/root; rescue "the system on $d has no $init"
done
# Safe graphics without a screen from the firmware: this Mac's own driver makes one
if [ ! -e /dev/fb0 ] && grep -q g4linux.graphics=safe /proc/cmdline; then
	for x in proc sys dev; do mount --bind /$x /mnt/root/$x; done
	chroot /mnt/root /usr/libexec/g5linux/screen
	for x in proc sys dev; do umount -n /mnt/root/$x; done
fi
umount -n /sys /proc
mount --move /dev /mnt/root/dev 2>/dev/null || umount /dev
exec linux32 switch_root /mnt/root "$init" "$@"
