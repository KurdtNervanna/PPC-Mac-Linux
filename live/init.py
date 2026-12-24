# G4 Linux's start-up program (live/initramfs/init), changed for the G5 disc: init.py IN OUT. Each change must fit exactly once.
import sys
s = open(sys.argv[1]).read()
def sub(a, b):
    global s
    assert s.count(a) == 1, (s.count(a), a); s = s.replace(a, b)
sub('mount -t tmpfs -o mode=0755,size=60% tmpfs /mnt/rw\n', '''# The G5's part, over G4 Linux's image, which is the released one, unchanged: the 64-bit kernel's modules and a few files.
mkdir -p /mnt/g5
mount -t squashfs -o loop,ro /mnt/cdrom/g4linux/g5.sfs /mnt/g5 || rescue "could not mount the G5's part"
mount -t tmpfs -o mode=0755,size=60% tmpfs /mnt/rw
''')
sub('lowerdir=/mnt/lower,', 'lowerdir=/mnt/g5:/mnt/lower,')
sub('mkdir -p /mnt/root/mnt/live/cdrom ', 'mkdir -p /mnt/root/mnt/live/g5 /mnt/root/mnt/live/cdrom ')
sub('mount --move /mnt/lower /mnt/root/mnt/live/lower\n', 'mount --move /mnt/lower /mnt/root/mnt/live/lower\nmount --move /mnt/g5 /mnt/root/mnt/live/g5\n')
sub('init=/sbin/init\n', '''# Safe graphics without a screen from the firmware: this Mac's own driver makes one.
if [ ! -e /dev/fb0 ] && grep -q g4linux.graphics=safe /proc/cmdline; then
	for d in proc sys dev; do mount --bind /$d /mnt/root/$d; done
	chroot /mnt/root /usr/libexec/g5linux/screen
	for d in proc sys dev; do umount -n /mnt/root/$d; done
fi

init=/sbin/init
''')
# "uname -m" says ppc, not ppc64, to every program from here on: they are 32-bit ones
sub('exec switch_root /mnt/root "$init"', 'exec linux32 switch_root /mnt/root "$init"')
open(sys.argv[2], "w").write(s)
