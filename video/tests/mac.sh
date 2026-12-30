#!/bin/bash
# mac.sh g4|g5 WHAT [SECONDS]: runs mac/t/run.sh in an emulated Mac with PPC-Mac-Linux 0.6.0 from its disk, as a snapshot. QX: more options for QEMU; ENV: words for run.sh. In project0G
G=/w/ppc/g5l; V=$G/video; g=$1; w=$2; T=${3:-90}; D=$V/mac/$g-$w; mkdir -p $D; IMG=${T_IMG:-$V/mac/t.img}
case $g in g4) q="qemu-system-ppc -cpu 7450"; k=${K4:-$G/iso/boot/vmlinux}; i=n4.img; m=768;; g5) q="qemu-system-ppc64 -cpu 970fx"; k=$G/kout/vmlinux; i=n5.img; m=1024;; esac
timeout $T $q -M mac99,via=pmu -m $m -display none -g 1024x768x32 -no-reboot -nic none -monitor none -serial file:$D/log -drive file=$G/boot/$i,format=raw,if=ide,index=0,snapshot=on -drive file=$IMG,format=raw,if=ide,index=1,readonly=off,snapshot=on ${QX:-} -kernel $k \
	-append "root=/dev/sda3 rw console=ttyS0 console=tty0 modprobe.blacklist=bochs,nouveau,radeon panic=5 WHAT=$w ${ENV:-} init=/bin/sh -- -c \"mkdir -p /t; mount -t devtmpfs d /dev; mount /dev/sdb /t; exec /bin/bash /t/run.sh\"" > $D/qemu.out 2>&1; echo "$g $w: exit $?"; grep -aE '^(START|M|C|F|END|T) ' $D/log | tr -d '\r'; grep -aq "^END" $D/log || tail -c 1500 $D/log
