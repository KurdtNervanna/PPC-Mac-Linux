#!/bin/bash
# In the container: an installed test disk (disks/NAME.img), read without starting it: is what the G5 needs there, and nothing of a G4's kernels? chkdisk.sh NAME
G=/w/ppc/g5l; d=$G/disks/$1.img; bad=0; t=$(mktemp -d); trap 'rm -rf $t' EXIT; r=$(cat $G/kout/release)
parted -sm $d unit B print | tail -n +3 | cut -d: -f1,2,4,5,6,7; o=$(parted -sm $d unit B print | awk -F: '$6 == "g4linux" {sub("B","",$2); print $2}'); D="$d?offset=$o"
q() { debugfs -R "$1" "$D" 2>/dev/null; }; ok() { local n=$1; shift; if "$@" > $t/o 2>&1; then echo "ok    $n"; else echo "FAIL  $n: $(head -c 300 $t/o)"; bad=$((bad + 1)); fi; }
for f in /boot/vmlinux-$r /boot/initramfs-$r.img /boot/grub/grub.cfg /etc/fstab /etc/default/grub /etc/portage/make.conf /etc/portage/package.mask/g5linux /var/lib/portage/world /usr/bin/g4-install /var/log/g4-install.log; do mkdir -p $t$(dirname $f); q "dump $f $t$f"; done
q "ls -p /boot" | cut -d/ -f6 | grep . > $t/l.boot; q "ls -p /usr/lib/modules" | cut -d/ -f6 | grep -v '^\.*$' > $t/l.mods; q "ls -p /var/db/pkg/sys-kernel" | cut -d/ -f6 > $t/l.kpkg
ok "the kernel is the disc's" cmp $t/boot/vmlinux-$r $G/kout/vmlinux
ok "only this kernel, in /boot and its modules" sh -c "! grep g4linux $t/l.boot $t/l.mods && grep -qx $r $t/l.mods && grep -qx vmlinux-$r $t/l.boot"
ok "no G4 kernel's package" sh -c "! grep g4linux-kernel $t/l.kpkg $t/var/lib/portage/world"
ok "the menu's first entry: this kernel, with its start-up archive" sh -c "awk '/^menuentry/ {m = 1} m; m && /^}/ {exit}' $t/boot/grub/grub.cfg | grep -q 'vmlinux-$r .*g4linux.root=[0-9a-f-]' && grep -m1 initrd $t/boot/grub/grub.cfg | grep initramfs-$r.img"
ok "every entry has the start-up archive" sh -c "[ \$(grep -c '^\s*linux\s' $t/boot/grub/grub.cfg) = \$(grep -c '^\s*initrd\s' $t/boot/grub/grub.cfg) ] && grep -c '^\s*linux\s' $t/boot/grub/grub.cfg"
ok "the menu's words are complete" grub-script-check $t/boot/grub/grub.cfg
ok "the disks' driver may load" sh -c "! debugfs -R 'stat /etc/modprobe.d/g5-no-disks.conf' '$D' 2>/dev/null | grep Inode"
ok "updates leave the G5's files alone" sh -c "grep '^INSTALL_MASK=.*/usr/bin/g4-install' $t/etc/portage/make.conf && grep g4linux-kernel $t/etc/portage/package.mask/g5linux"
ok "the disk's files are sound" e2fsck -fn "$D"
echo "== the menu"; grep -E "^\s*(menuentry|submenu|linux|initrd)" $t/boot/grub/grub.cfg | sed "s/ --class.*{/ {/;s/ \$menuentry_id_option.*{/ {/" | cut -c1-260; echo "== fstab"; grep -v '^#' $t/etc/fstab; echo "== world"; cat $t/var/lib/portage/world; echo "== installer's log"; grep -vE "Copying|Checking" $t/var/log/g4-install.log | grep -E "G5|firmware|boot-device|blessed|FAIL|could not|error|kernel|disk " | cut -c1-200 | head -30
[ $bad = 0 ] && echo CHKDISK_OK || echo "$bad failed"
