#!/bin/bash
# In the container of build/: the disc for G4 and G5 with this system. FOLDER as in finish.sh; needs iso/ and sys/ (G4 Linux 27's disc: GRUB
# and firmware files), k4/ (build/g4-kernel.sh: G4 Linux's newer kernel for a G4), kout/ (build/kernel.sh: ours for a G5), and mesa/root and amber/root (graphics/: the 3D drivers).
# And firmware/ (graphics/firmware.sh: what the Radeon X800 to X1900 need).
#	disc.sh parts FOLDER	before updates/packages.sh, which makes packages of it: what goes into the system, FOLDER/parts/root
#	disc.sh disc FOLDER	after it: out/ppc-mac-linux-test.iso, and out/p.iso, the same with a serial console and tests for boot.py
set -eo pipefail
G=/w/ppc/g5l; H=$G/proj/system; L=$G/proj/live; X=powerpc-linux-gnu-; F=$(realpath "$2"); cd $G; P=$F/parts; S=$P/splash; g4=$(cat k4/release); g5=$(cat kout/release); t0=$(date +%s)
say() { echo "[$(($(date +%s) - t0)) s] $*"; }
if [ "$1" = parts ]; then
  rm -rf $P; mkdir -p $P/root/usr/{bin,lib/modules,lib/firmware,libexec/ppc}
  cp -r k4/modules/lib/modules/$g4 kout/modules/lib/modules/$g5 $P/root/usr/lib/modules/; cp -r sys/usr/lib/firmware/. firmware/. $P/root/usr/lib/firmware/
  # G4 Linux's screen drivers, for the same X server (21.1.26) as Debian's: they draw on a screen that the firmware left with 256 colours, as a real Mac's
  # does (Debian's stays black there), and have repairs for old Radeons and GeForces (its forge/portage/patches/x11-drivers)
  D=usr/lib/xorg/modules/drivers; mkdir -p $P/root/$D; for d in fbdev ati radeon nouveau; do cp sys/$D/${d}_drv.so $P/root/$D/; chmod 644 $P/root/$D/${d}_drv.so; done
  cp nouveau/root/$D/nouveau_drv.so $P/root/$D/	# (built anew by graphics/nouveau.sh: right colours for films, and right drawing)
  cp -r mesa/root/. amber/root/. $P/root/	# 3D: today's Mesa in the place of Debian's, and Amber beside it for the older chips. root/usr/libexec/ppc/graphics chooses
  # Broadcom's firmware for AirPort Extreme isn't free, so it isn't on this disc: "Update This Mac" offers to fetch it (root/usr/libexec/ppc/files). The rest may be passed on
  rm -r $P/root/usr/lib/firmware/b43
  ${X}gcc -m32 -mcpu=powerpc -O2 -fno-builtin -Wall -pthread -o $P/root/usr/libexec/ppc/memtest $L/memtest.c
  ${X}gcc -m32 -mcpu=powerpc -std=gnu99 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-format-truncation -s -o $P/root/usr/libexec/ppc/cooling $H/cooling.c -lm
  # the pictures with this Mac's letters: G4 Linux's, with each generation's (live/splash.py), following this start system (splash.py)
  python3 -I $L/splash.py g4src $S; python3 -I $H/splash.py $S; i=sys/usr/share/fonts/inter/Inter-Regular.ttf; words() { sed -n "s/^$1 ?= //p" g4src/splash/Makefile; }
  gcc -std=gnu99 -O2 $(pkg-config --cflags freetype2) -o $S/mkwords $S/mkwords.c $(pkg-config --libs freetype2); 
  # this Mac's name under the letters: looked up at each start (live/splash/names.h). The first picture, in the kernels' archives, has none (NO_WORDS)
  gcc -std=gnu99 -O2 $(pkg-config --cflags freetype2) -o $S/mkletters $S/mkletters.c $(pkg-config --libs freetype2); $S/mkletters $i > $S/letters-for-names.h; echo '#include "names.h"' > $S/words.h
  $S/mkwords sys/etc/os-release $i say "$(words SLOW)" "$(words STAYS_ON)" "$(words NO_RESTART)" > $S/down.h
  C="${X}gcc -m32 -mcpu=powerpc -O2 -std=gnu99 -Wall -Wextra -Wno-unused-function -Wno-unused-parameter -static -s"
  $C -o $P/root/usr/bin/ppc-splash $S/g4-splash.c -lm; $C -o $P/root/usr/bin/ppc-splash-down $S/g4-splash-down.c -lm; $C -DNO_WORDS -o $S/first $S/g4-splash.c -lm
  # for the installer (root/usr/libexec/ppc/install): what an installed system starts with. GRUB with the modules that find it (its ID takes the zeros' place there),
  # and for each kernel a small archive: init-disk, the first picture, and the driver of a G5's own disks (all others are in the kernels)
  B=$P/root/usr/lib/ppc/boot; M=sys/usr/lib/grub/powerpc-ieee1275; mkdir -p $B/grub $P/root/usr/share/ppc; cp $M/*.mod $M/*.lst $B/grub/; printf 'clear\nsearch.fs_uuid 00000000-0000-4000-8000-000000000000 root\nset prefix=($root)/boot/grub\n' > $P/disk.cfg
  grub-mkimage -d $M -O powerpc-ieee1275 -c $P/disk.cfg -p /boot/grub -o $B/grub.elf part_apple ext2 search_fs_uuid normal configfile linux echo test sleep true boot; grep -qa 00000000-0000-4000 $B/grub.elf
  # and two parts of GRUB that talk to the firmware (root/usr/libexec/ppc/starting puts them in their place): is Shift held, and a black screen
  for m in "ppckeys Ugrub_env_set Ugrub_ieee1275_chosen Ugrub_ieee1275_entry_fn Ugrub_ieee1275_get_integer_property Ugrub_millisleep" "ppcblack Ugrub_ieee1275_entry_fn"; do o=$P/root/usr/share/ppc/${m%% *}.mod
    ${X}gcc -m32 -mcpu=powerpc -mno-altivec -msoft-float -O2 -ffreestanding -fno-pic -fno-stack-protector -fno-asynchronous-unwind-tables -Wall -c -o $o $L/${m%% *}.c
    ${X}strip --strip-unneeded -K grub_mod_init -K grub_mod_fini -R .comment -R .gnu.attributes -R .note.GNU-stack $o; [ "$(${X}nm -u $o | tr -d ' ' | sort | tr '\n' ' ')" = "${m#* } " ]; done
  for g in g4 g5; do I=$P/disk-$g; mkdir -p $I/{bin,dev,proc,sys,lib,mnt/root}; cp ird/bin/busybox $I/bin/; cp $S/first $I/bin/ppc-splash; cp $H/init-disk $I/init; chmod 755 $I/init; cp -a ird/dev/. $I/dev/ 2>/dev/null || true; [ $g = g4 ] || cp $(find $P/root/usr/lib/modules/$g5 -name sata_svw.ko) $I/lib/
    qemu-ppc-static $I/bin/busybox sh -n $I/init; b=" $(qemu-ppc-static $I/bin/busybox --list | tr "\n" " ")"; for c in cttyhack switch_root linux32 setsid insmod findfs chroot; do [[ $b == *" $c "* ]] || { echo "busybox has no $c"; exit 1; }; done
    find $I -exec touch -h -d @0 {} +; (cd $I && find . -print0 | sort -z | cpio --null -o -H newc --quiet --owner 0:0 --reproducible) | xz --check=crc32 --lzma2=preset=6,dict=1MiB > $B/$g.xz; done
  cat $L/models.txt sys/usr/share/g4linux/models.txt > $P/root/usr/share/ppc/models.txt
  # a G3 can't be started yet: the same picture with its letters, shown by GRUB (grub.cfg)
  gcc -std=gnu99 -O2 -DNO_WORDS -Wno-unused-function -o $S/render $S/render.c -lm; G4LINUX_MARK=3 $S/render 1024 768 32 100 $S/g3.ppm; python3 -I $L/g3.py $S/g3.ppm $i $P/g3.png
  say "parts: modules $g4 and $g5"; exit; fi
rm -rf $F/tmp; mkdir -p $F/tmp out; T=$F/tmp
${X}gcc -m32 -mcpu=powerpc -mno-altivec -msoft-float -Os -ffreestanding -fno-pic -fno-stack-protector -fno-asynchronous-unwind-tables -Wall -c -o $T/g5cpu.mod $L/g5cpu.c
${X}strip --strip-unneeded -K grub_mod_init -K grub_mod_fini -R .comment -R .gnu.attributes -R .note.GNU-stack $T/g5cpu.mod; [ "$(${X}nm -u $T/g5cpu.mod | tr -d ' ')" = Ugrub_env_set ]
# a start-up archive for each kernel: busybox (G4 Linux's), the first picture, and the few drivers that finding the disc may need
for g in g4 g5; do I=$T/ird-$g; mkdir -p $I/{bin,lib,dev,proc,sys,run,mnt/root,mnt/cdrom}; cp ird/bin/busybox $I/bin/; cp $S/first $I/bin/ppc-splash; cp $H/init $I/init; chmod 755 $I/init; cp -a ird/dev/. $I/dev/ 2>/dev/null || true
  for m in ird/lib/*.ko; do ! grep -q "/$(basename $m)\$" $P/root/usr/lib/modules/${!g}/modules.builtin || continue	# (FireWire's are in the G4's kernel)
    n=$(find $P/root/usr/lib/modules/${!g} -name "$(basename $m)"); [ -n "$n" ] || { echo "no module $(basename $m) for the $g"; exit 1; }; cp $n $I/lib/; done
  head -c 96 $F/system.sfs > $I/system; qemu-ppc-static $I/bin/busybox sh -n $I/init; b=" $(qemu-ppc-static $I/bin/busybox --list | tr "\n" " ")"; for c in cttyhack switch_root linux32 setsid insmod cmp chroot; do [[ $b == *" $c "* ]] || { echo "busybox has no $c"; exit 1; }; done
  (cd $I && find . -print0 | sort -z | cpio --null -o -H newc --quiet --owner 0:0) | xz --check=crc32 --lzma2=preset=6,dict=1MiB > $T/$g.xz; done
# "startg4" and "startg5", for a Mac that can't start GRUB: Linux's own wrapper, in G4 Linux's way (forge/start-file.sh). In 32-bit code for both
B=kobj/arch/powerpc/boot; ${X}gcc -m32 -mcpu=powerpc -msoft-float -mno-altivec -std=gnu11 -O2 -ffreestanding -fno-stack-protector -fno-strict-aliasing -fno-pic -nostdinc -isystem "$(${X}gcc -print-file-name=include)" -Ilinux-7.3.9/arch/powerpc/boot -c -o $T/start-arguments.o g4src/kernel/start-arguments.c
gzip -n -6 < k4/vmlinux > $T/g4.gz & gzip -n -6 < kout/vmlinux > $T/g5.gz; wait
start() { local f=contents,alloc,load,readonly,data n	# start g4|g5 OUT ARGUMENTS
  ${X}objcopy --add-section .kernel:vmlinux.strip=$T/$1.gz --set-section-flags .kernel:vmlinux.strip=$f --add-section .kernel:initrd=$T/$1.xz --set-section-flags .kernel:initrd=$f $B/empty.o $2.o
  ${X}ld -m elf32ppc -T $B/zImage.lds -Ttext 0x2000000 --wrap=platform_init --no-warn-rwx-segments -z noexecstack -o $2 $B/of.o $B/epapr.o $T/start-arguments.o $2.o $B/wrapper.a
  n=$((0x$(${X}objdump -h $2 | awk '$2 == "__builtin_cmdline" {print $3}'))); [ ${#3} -lt $n ]; { printf %s "$3"; head -c $((n - ${#3})) /dev/zero; } > $2.args; ${X}objcopy --update-section __builtin_cmdline=$2.args $2; rm $2.o $2.args; }
mkdir -p $T/bin $T/small/boot/grub; cp -r iso/System iso/ppc iso/mach_kernel $T/small/; cp -r iso/boot/grub/{powerpc-ieee1275,fonts} $T/small/boot/grub/; cp iso/boot/grub/powerpc.elf $T/small/boot/grub/ 2>/dev/null || true
# a black screen as soon as the Mac's firmware reads the disc (root/usr/libexec/ppc/macos has the words), not only when GRUB shows its menu
bash $H/root/usr/libexec/ppc/macos --black > $T/black; python3 -I - $T/black $T/small/System/Library/CoreServices/BootX $T/small/ppc/bootinfo.txt <<'P'
import sys
w = open(sys.argv[1], "rb").read(); assert b"<" not in w
for f in sys.argv[2:]:
	b = open(f, "rb").read(); assert b.count(b"boot &device;") == 1, f; open(f, "wb").write(b.replace(b"boot &device;", b"\n" + w + b"boot &device;"))
P
printf '#!/bin/sh\nfor a; do c="$a/boot/grub/powerpc-ieee1275/core.elf"; [ ! -f "$c" ] || cp -r %s/. "$a/" || exit 1; done\nexec /usr/bin/xorriso "$@"\n' $T/small > $T/bin/xorriso; chmod 755 $T/bin/xorriso
disc() { # NAME MORE-ARGUMENTS
  local s=$T/cd-$1 g; mkdir -p $s/boot/grub/powerpc-ieee1275 $s/boot/g4 $s/boot/g5 $s/linux; ln $F/system.sfs $s/linux/; cp $H/SOURCES.md $s/; ln k4/vmlinux $s/boot/g4/; ln kout/vmlinux $s/boot/g5/; for g in g4 g5; do ln $T/$g.xz $s/boot/$g/initramfs.xz; sed "s|^\(\s*linux .*\)\$|\1${2:+ $2}|" $H/$g.cfg > $s/boot/grub/$g.cfg; done
  cp $H/grub.cfg $s/boot/grub/; cp $T/g5cpu.mod $s/boot/grub/powerpc-ieee1275/; cp $P/g3.png $s/boot/grub/; [ -z "$2" ] || sed -i 's/^set timeout=.*/set timeout=2/; s/^set default=.*/set default=1/' $s/boot/grub/g?.cfg
  for g in g4 g5; do start $g $s/start$g "$(sed -n '/ppc.install/d; s|^\s*linux /boot/g./vmlinux ||p' $s/boot/grub/$g.cfg | head -1)"; done
  grub-mkrescue -d sys/usr/lib/grub/powerpc-ieee1275 --compress=xz --xorriso=$T/bin/xorriso -o out/$1.part $s -- -volid PPCMACLINUX -find /startg4 -exec sort_weight 5 -- -find /startg5 -exec sort_weight 4 -- > $T/$1.log 2>&1 || { tail -5 $T/$1.log; return 1; }
  python3 -I g4src/forge/usb-map.py out/$1.part; mv out/$1.part out/$1; }
disc ppc-mac-linux-test.iso "" & a=$!; disc p.iso "console=ttyS0 console=tty0 ppc.test=/dev/ttyS0 modprobe.blacklist=bochs ${TESTARGS:-}" & b=$!; wait $a; wait $b; say "discs written"
c=$T/chk; mkdir $c; xorriso -osirrox on -indev out/ppc-mac-linux-test.iso -extract / $c > /dev/null 2>&1; cmp $c/linux/system.sfs $F/system.sfs; cmp $c/boot/g4/vmlinux k4/vmlinux; cmp $c/boot/g5/vmlinux kout/vmlinux; for g in g4 g5; do cmp $c/boot/$g/initramfs.xz $T/$g.xz; cmp $c/boot/grub/$g.cfg $H/$g.cfg; done; cmp $c/boot/grub/grub.cfg $H/grub.cfg; cmp $c/boot/grub/g3.png $P/g3.png
s=$(stat -c %s out/ppc-mac-linux-test.iso); [ $s -le $((700 * 1048576)) ] || echo "NOTE: too big for a CD-R"; ls -l out/p.iso out/ppc-mac-linux-test.iso; rm -rf $T/chk $T/cd-*; echo DISC_OK
