#!/bin/bash
# In the container: the disc for G4 and G5 from kout/ (kernel.sh) and G4 Linux 27's disc (iso/): out/g4g5linux-test.iso, and out/t.iso, the same
# with a serial console and the G5's self-test switched on, for boot.py. Every file of G4 Linux's disc goes on unchanged, its menu as g4.cfg; the
# G5's part is beside it: boot/g5/, g4linux/g5.sfs, startg5.
set -eo pipefail
G=/w/ppc/g5l; L=$G/proj/live; X=powerpc-linux-gnu-; cd $G; K=kout
if [ "${1:-}" = early ]; then	# before the modules are there: with the kernel alone
  K=kout-early; rm -rf $K; mkdir -p $K; r=$(ls sys/usr/lib/modules | head -1); r=${r%%-*}-g5linux; ${X}strip -o $K/vmlinux kobj/vmlinux; echo $r > $K/release; mkdir -p $K/modules/lib/modules/$r; cp kobj/modules.builtin* kobj/modules.order $K/modules/lib/modules/$r/ 2>/dev/null || true; fi
r=$(cat $K/release); mkdir -p out; rm -rf tmp; mkdir tmp; t0=$(date +%s)
say() { echo "[$(($(date +%s) - t0)) s] $*"; }
# --- the G5's part
R=tmp/g5; mkdir -p $R/usr/lib/modules $R/usr/share/g4linux $R/boot $R/etc/init.d $R/etc/runlevels/default
cp -r $L/root/. $R/; cp -r $K/modules/lib/modules/$r $R/usr/lib/modules/
(cd tmp && mkdir -p dep/lib && ln -s ../../g5/usr/lib/modules dep/lib/modules && depmod -b dep $r); [ $K != kout ] || [ -s $R/usr/lib/modules/$r/modules.dep ]
{ cat sys/usr/share/g4linux/models.txt; cat $L/models.txt; } > $R/usr/share/g4linux/models.txt
python3 -I $L/installer.py sys $R; bash -n $R/usr/bin/g4-install; bash -n $R/usr/libexec/g5linux/install.sh; sh -n $R/etc/grub.d/45_g4linux_update
# Safe graphics on a screen that the chip's own driver made (usr/libexec/g5linux/screen): X's fbdev takes only the firmware's, so modesetting, without 3D
python3 -I - sys/usr/libexec/g4linux/g4-graphics $R/usr/libexec/g4linux/g4-graphics <<'P'
import os, sys
s = open(sys.argv[1]).read(); a = 'if [ "$mode" = safe ]; then\n\tconf='; b = 'Driver \\"fbdev\\"\n\tOption \\"fbdev\\" \\"/dev/fb0\\"\nEndSection$noglx"'
assert s.count(a) == 1 and s.count(b) == 1
s = s.replace(a, """if [ "$mode" = safe ]; then
	x='Driver "fbdev"
	Option "fbdev" "/dev/fb0"'
	case "$(readlink -f "$SYS/class/graphics/fb0")" in */pci*) x='Driver "modesetting"
	Option "AccelMethod" "none"' ;; esac
	conf=""").replace(b, '$x\nEndSection$noglx"')
os.makedirs(os.path.dirname(sys.argv[2]), exist_ok=True); open(sys.argv[2], "w").write(s); os.chmod(sys.argv[2], 0o755)
P
bash -n $R/usr/libexec/g4linux/g4-graphics
[ ! -e sys/etc/runlevels/default/g4-help ] && [ ! -L sys/etc/runlevels/default/g4-help ] || mknod $R/etc/runlevels/default/g4-help c 0 0	# overlayfs: gone. Its reports go to G4 Linux's team
${X}gcc -m32 -mcpu=powerpc -O2 -fno-builtin -Wall -pthread -o $R/usr/libexec/g5linux/memtest $L/memtest.c
# the start-up and shut-down pictures, with this Mac's letters (live/splash.py): G4 Linux's programs, and its small one for the start-up archives
S=tmp/splash; python3 -I $L/splash.py g4src $S; F=sys/usr/share/fonts/inter/Inter-Regular.ttf; words() { sed -n "s/^$1 ?= //p" g4src/splash/Makefile; }
gcc -std=gnu99 -O2 $(pkg-config --cflags freetype2) -o $S/mkwords $S/mkwords.c $(pkg-config --libs freetype2)
: > $S/words.h	# nothing under the letters: G4 Linux writes its version's name there
$S/mkwords sys/etc/os-release $F say "$(words SLOW)" "$(words STAYS_ON)" "$(words NO_RESTART)" > $S/down.h
C="${X}gcc -m32 -mcpu=powerpc -O2 -std=gnu99 -Wall -Wextra -Wno-unused-function -static -s"
$C -o $R/usr/bin/g4-splash $S/g4-splash.c -lm; $C -o $R/usr/bin/g4-splash-down $S/g4-splash-down.c -lm; $C -DNO_WORDS -o $S/g4-splash-first $S/g4-splash.c -lm
# a G3 can't be started yet: the same picture with its letters, shown by GRUB (live/grub.cfg)
gcc -std=gnu99 -O2 -DNO_WORDS -Wno-unused-function -o $S/render $S/render.c -lm; G4LINUX_MARK=3 $S/render 1024 768 32 100 $S/g3.ppm
python3 -I - $S/g3.ppm $F tmp/g3.png <<'P'
import sys; from PIL import Image, ImageDraw, ImageFont
i = Image.open(sys.argv[1]); d = ImageDraw.Draw(i)
for y, size, c, t in ((522, 28, (186, 191, 202), "This disc can't start a G3 yet"), (566, 20, (118, 124, 138), "It is for Macs with a G4 or a G5.  Esc: the menu")):
    f = ImageFont.truetype(sys.argv[2], size); d.text(((1024 - d.textlength(t, font=f)) / 2, y), t, font=f, fill=c)
i.save(sys.argv[3], optimize=True)
P
# the module that tells GRUB the processor
${X}gcc -m32 -mcpu=powerpc -mno-altivec -msoft-float -Os -ffreestanding -fno-pic -fno-stack-protector -fno-asynchronous-unwind-tables -Wall -c -o tmp/g5cpu.mod $L/g5cpu.c
${X}strip --strip-unneeded -K grub_mod_init -K grub_mod_fini -R .comment -R .gnu.attributes -R .note.GNU-stack tmp/g5cpu.mod
[ "$(${X}nm -u tmp/g5cpu.mod | tr -d ' ')" = Ugrub_env_set ]
chmod 755 $R/usr/bin/* $R/etc/cron.daily/* $R/etc/local.d/*.start $R/etc/grub.d/* $R/usr/libexec/g4linux/* $R/usr/libexec/g5linux/*; find $R -type d -exec chmod 755 {} +
# an installed G5's start-up archive: busybox, G4 Linux's first picture, the driver of its disks (live/disk-init.sh)
D=tmp/dird; mkdir -p $D/bin $D/lib $D/dev $D/mnt/root; cp ird/bin/busybox $D/bin/; cp $S/g4-splash-first $D/bin/g4-splash; cp $L/disk-init.sh $D/init; chmod 755 $D/init; qemu-ppc-static $D/bin/busybox sh -n $D/init
m=$(find $K/modules -name sata_svw.ko); [ $K != kout ] || [ -n "$m" ]; [ -z "$m" ] || cp $m $D/lib/
(cd $D && find . -print0 | sort -z | cpio --null -o -H newc --quiet --owner 0:0) | xz --check=crc32 > $R/boot/initramfs-$r.img
# files and folders that G4 Linux has too keep its dates: else OpenRC works out its services' order afresh at every start (30 s in QEMU)
(cd $R && find . -depth -print0) | while IFS= read -r -d '' f; do [ ! -e "sys/$f" ] || touch -h -r "sys/$f" "$R/$f"; done; [ "$(stat -c %Y $R/etc/init.d)" = "$(stat -c %Y sys/etc/init.d)" ]
mksquashfs $R tmp/g5.sfs -all-root -comp xz -Xbcj powerpc -b 1M -no-xattrs -noappend -quiet -no-progress > /dev/null; say "g5.sfs: $(du -h tmp/g5.sfs | cut -f1), modules $r"
# --- the start-up archive
I=tmp/ird; mkdir $I; (cd $I; xz -dc ../../iso/boot/initramfs.xz | cpio -idm --quiet); mkdir -p $I/mnt/g5
cp $S/g4-splash-first $I/bin/g4-splash; python3 -I $L/init.py ird/init $I/init; chmod 755 $I/init; qemu-ppc-static $I/bin/busybox sh -n $I/init
for f in $I/lib/*.ko; do [ $K = kout ] || { rm $f; continue; }; m=$(find kout/modules -name "$(basename $f)"); [ -n "$m" ] || { echo "no module $(basename $f)"; exit 1; }; cp $m $f; done
cmp <(head -c 96 iso/g4linux/root.sfs) $I/system
(cd $I && find . -print0 | sort -z | cpio --null -o -H newc --quiet) | xz -T4 --check=crc32 --lzma2=preset=6,dict=1MiB > tmp/initramfs.xz; say "initramfs: $(du -h tmp/initramfs.xz | cut -f1)"
# --- "start", for a Mac that can't start GRUB: Linux's own wrapper, in G4 Linux's way (forge/start-file.sh)
B=kobj/arch/powerpc/boot; printf '%s\n' "include $G/linux-7.3.9/Makefile" 'g5-boot-parts:' $'\t$(Q)$(MAKE) $(build)=arch/powerpc/boot $(addprefix arch/powerpc/boot/,wrapper.a of.o epapr.o empty.o zImage.lds)' > kobj/g5-boot.mk
make -s --no-print-directory -C kobj -f $G/kobj/g5-boot.mk KBUILD_OUTPUT=$G/kobj ARCH=powerpc CROSS_COMPILE=$X -j6 g5-boot-parts 2>&1 | grep -vE "warning|^$" || true
${X}gcc -m32 -mcpu=powerpc -msoft-float -mno-altivec -std=gnu11 -O2 -ffreestanding -fno-stack-protector -fno-strict-aliasing -fno-pic -nostdinc -isystem "$(${X}gcc -print-file-name=include)" -Ilinux-7.3.9/arch/powerpc/boot -c -o tmp/start-arguments.o g4src/kernel/start-arguments.c
gzip -n -6 < $K/vmlinux > tmp/kernel.gz
start() { # OUT ARGUMENTS
  local F=contents,alloc,load,readonly,data n
  ${X}objcopy --add-section .kernel:vmlinux.strip=tmp/kernel.gz --set-section-flags .kernel:vmlinux.strip=$F --add-section .kernel:initrd=tmp/initramfs.xz --set-section-flags .kernel:initrd=$F $B/empty.o $1.inside.o
  ${X}ld -m elf32ppc -T $B/zImage.lds -Ttext 0x2000000 --wrap=platform_init --no-warn-rwx-segments -z noexecstack -o $1 $B/of.o $B/epapr.o tmp/start-arguments.o $1.inside.o $B/wrapper.a
  n=$((0x$(${X}objdump -h $1 | awk '$2 == "__builtin_cmdline" {print $3}'))); [ ${#2} -lt $n ]; { printf %s "$2"; head -c $((n - ${#2})) /dev/zero; } > $1.args; ${X}objcopy --update-section __builtin_cmdline=$1.args $1; }
# --- the discs
cmp iso/boot/grub/powerpc.elf iso/boot/grub/powerpc-ieee1275/core.elf	# all of GRUB is G4 Linux's own, not packed afresh
mkdir -p tmp/bin tmp/small/boot/grub; cp -r iso/System iso/ppc iso/mach_kernel tmp/small/; cp -r iso/boot/grub/{powerpc-ieee1275,fonts} tmp/small/boot/grub/
printf '#!/bin/sh\nfor a; do c="$a/boot/grub/powerpc-ieee1275/core.elf"; [ ! -f "$c" ] || cp -r %s/. "$a/" || exit 1; done\nexec /usr/bin/xorriso "$@"\n' $G/tmp/small > tmp/bin/xorriso; chmod 755 tmp/bin/xorriso
disc() { # NAME MORE-ARGUMENTS
  local s=tmp/cd-$1; mkdir -p $s/boot/grub/powerpc-ieee1275 $s/boot/g5 $s/g4linux; ln iso/start $s/; ln iso/boot/{vmlinux,initramfs.xz} $s/boot/; ln iso/g4linux/* tmp/g5.sfs $s/g4linux/
  ln $K/vmlinux tmp/initramfs.xz $s/boot/g5/; cp $L/grub.cfg $s/boot/grub/; cp tmp/g5cpu.mod $s/boot/grub/powerpc-ieee1275/; cp tmp/g3.png $s/boot/grub/; cp iso/boot/grub/grub.cfg $s/boot/grub/g4.cfg
  sed "s|^\(\s*linux /boot/g5/vmlinux .*\)\$|\1${2:+ $2}|" $L/g5.cfg > $s/boot/grub/g5.cfg
  [ -z "$2" ] || { sed -i 's/^set timeout=.*/set timeout=2/' $s/boot/grub/g?.cfg; sed -i 's|^\(\s*linux /boot/vmlinux .*\)$|\1 console=ttyS0 console=tty0|' $s/boot/grub/g4.cfg; }
  start tmp/start-$1 "$(sed -n 's|^\s*linux /boot/g5/vmlinux ||p' $s/boot/grub/g5.cfg | head -1)"; mv tmp/start-$1 $s/startg5
  grub-mkrescue -d sys/usr/lib/grub/powerpc-ieee1275 --compress=xz --xorriso=$G/tmp/bin/xorriso -o out/$1.part $s -- -volid G4LINUX -find /start -exec sort_weight 5 -- -find /startg5 -exec sort_weight 4 -- > tmp/$1.log 2>&1 || { tail -5 tmp/$1.log; return 1; }
  python3 -I g4src/forge/usb-map.py out/$1.part; mv out/$1.part out/$1; }
disc g4g5linux-test.iso "" & a=$!; disc t.iso "console=ttyS0 console=tty0 ${TESTARGS:-g5.test=/dev/ttyS0 modprobe.blacklist=bochs}" & b=$!; wait $a; wait $b; say "discs written"
# --- what is on it is what was made
c=tmp/chk; mkdir $c; xorriso -osirrox on -indev out/g4g5linux-test.iso -extract / $c > /dev/null 2>&1
cmp $c/boot/g5/vmlinux $K/vmlinux; cmp $c/boot/g5/initramfs.xz tmp/initramfs.xz; cmp $c/g4linux/g5.sfs tmp/g5.sfs; cmp $c/boot/grub/powerpc-ieee1275/g5cpu.mod tmp/g5cpu.mod; cmp $c/boot/grub/g3.png tmp/g3.png; for f in grub g5; do cmp $c/boot/grub/$f.cfg $L/$f.cfg; done
cmp $c/boot/grub/g4.cfg iso/boot/grub/grub.cfg; n=0	# G4 Linux's disc: every file must be there with the same contents, but for the menu, which is g4.cfg now
while IFS= read -r f; do [ "$f" != ./boot/grub/grub.cfg ] || continue; cmp -s "iso/$f" "$c/$f" || { echo "NOT AS ON G4 LINUX'S DISC: $f"; bad=1; }; n=$((n+1)); done < <(cd iso && find . -type f); [ -z "$bad" ]; say "read back: right; all $n files of G4 Linux's disc and its menu are unchanged"
s=$(stat -c %s out/g4g5linux-test.iso); [ $s -le $((700 * 1048576)) ] || echo "NOTE: too big for a CD-R"; ls -l out; rm -rf tmp/chk tmp/cd-*; echo DISC_OK
