#!/bin/bash
# From plain Debian to the disc's system: finish.sh FOLDER [zstd level]. FOLDER/root is build.sh's and stays as it is; FOLDER/own holds this system's own
# packages and live.tar, what is only for the disc (updates/packages.sh). Leaves FOLDER/system.sfs. In the same container as build.sh.
set -eo pipefail; H=$(cd "$(dirname "$0")" && pwd); . "$H/in-root.sh"; enter "$@"; F=$(realpath "$2"); Z=${3:-19}; cd "$F"; R=/tmp/system; mkdir -p $R; translator
rm -rf up work; mkdir up work; mount -t overlay overlay -o "lowerdir=$F/root,upperdir=$F/up,workdir=$F/work,userxattr" $R
open_root $R
# this system's own parts, set up by dpkg as on an installed Mac when an update comes, and what is only for the disc
tar -x -C $R --keep-directory-symlink --same-permissions -f own/live.tar; mkdir $R/own; mount --bind own $R/own
chroot $R /usr/bin/env -i PATH=/usr/sbin:/usr/bin:/sbin:/bin LC_ALL=C.UTF-8 HOME=/root DEBIAN_FRONTEND=noninteractive sh -c 'dpkg --force-unsafe-io -i /own/*.deb' > own.log 2>&1 < /dev/null || { tail -n 20 own.log; exit 1; }; umount $R/own; rmdir $R/own
[ -z "$(chroot $R dpkg --audit)" ]; x=$(chroot $R dpkg -V $(cd own; ls *.deb | sed 's/_.*//')) && [ -z "$x" ] || { echo "not as packed: $x"; exit 1; }; say "own parts set up"
for k in $R/boot/*/vmlinux; do unlink $k; done	# (the disc has the kernels outside of this file, where GRUB finds them; the installer puts this Mac's in its place)
cat > $R/finish.sh <<'S'
set -e; export PATH=/usr/sbin:/usr/bin:/sbin:/bin LC_ALL=C.UTF-8 HOME=/root
echo mac > /etc/hostname; printf '127.0.0.1\tlocalhost\n127.0.1.1\tmac\n::1\tlocalhost ip6-localhost ip6-loopback\n' > /etc/hosts; printf '# On the disc: nothing to mount\n' > /etc/fstab
sed -i 's/^# *\(en_US.UTF-8 UTF-8\)/\1/' /etc/locale.gen; locale-gen > /dev/null; echo LANG=en_US.UTF-8 > /etc/locale.conf; [ "$(readlink /etc/default/locale)" = ../locale.conf ]
for g in sudo audio video input netdev plugdev cdrom render; do getent group $g > /dev/null && G=${G:+$G,}$g; done; useradd -m -c "Live" -s /bin/bash -G $G live; passwd -d live > /dev/null; install -d -o live -g live /home/live/Desktop; install -o live -g live -m 755 /usr/share/applications/ppc-installer.desktop /home/live/Desktop/; install -d -o live -g live /home/live/.config /home/live/.config/libfm; printf '[config]\nquick_exec=1\n' > /home/live/.config/libfm/libfm.conf; chown live:live /home/live/.config/libfm/libfm.conf;	# (it opens at once, without a question about running it)
passwd -l root > /dev/null
systemctl -q enable lightdm NetworkManager systemd-timesyncd; systemctl -q set-default graphical.target
systemctl -q mask proc-sys-fs-binfmt_misc.automount NetworkManager-wait-online.service e2scrub_reap.service	# (this kernel has no autofs; nothing here has to wait for the network; the disc has no LVM)
sed 's/ network.target//' /usr/lib/systemd/system/systemd-user-sessions.service > /etc/systemd/system/systemd-user-sessions.service	# the desktop doesn't wait for the network either
systemctl -q --global disable filter-chain.service 2> /dev/null || true
systemctl -q disable apt-daily.timer apt-daily-upgrade.timer man-db.timer dpkg-db-backup.timer e2scrub_all.timer fstrim.timer 2> /dev/null || true
for u in ppc-splash ppc-splash-poweroff ppc-splash-reboot ppc-hardware ppc-cooling ppc-graphics ppc-warm ppc-works ppc-test; do systemctl -q is-enabled $u; done	# (their package has done it)
if systemctl -q is-enabled bluetooth.service; then echo "Bluetooth is on"; exit 1; fi	# (its switch is in the window "Bluetooth")
for i in /usr/share/icons/*/; do [ ! -e $i/index.theme ] || gtk-update-icon-cache -q -f -t $i 2> /dev/null || true; done
# XFCE's keyboard shortcuts name some programs that aren't here: its own menu, search and file window. Ours instead, else a key only brings an error
K=/etc/xdg/xfce4/xfconf/xfce-perchannel-xml/xfce4-keyboard-shortcuts.xml; sed -i -E 's/value="(xfce4-popup-applicationsmenu|xfce4-appfinder[^"]*|xfdesktop --menu)"/value="xfce4-popup-whiskermenu"/; s/value="thunar"/value="pcmanfm"/; /value="orca"/d' $K
for c in $(grep -oE '&gt;[^"]*" type="string" value="[^" ]*|name="[A-Z][A-Za-z0-9]*" type="string" value="[^" ]*' $K | sed 's/.*value="//' | grep -v _key | sort -u); do command -v $c > /dev/null || { echo "a keyboard shortcut calls $c, which isn't here"; exit 1; }; done
glib-compile-schemas /usr/share/glib-2.0/schemas; update-desktop-database -q; fc-cache -f; ldconfig
L=/usr/lib/powerpc-linux-gnu; for f in libgallium-26.3.3-1.so libGLX_mesa.so.0 libEGL_mesa.so.0 libgbm.so.1 gbm/dri_gbm.so libGLX_amber.so.0 dri/nouveau_vieux_dri.so dri/radeon_dri.so dri/r200_dri.so; do [ -e $L/$f ] && ! ldd $L/$f | grep 'not found' || { echo "3D: $f lacks something"; exit 1; }; done	# (these aren't from Debian's packages: have they all they need?)
rm -rf /var/cache/apt/*.bin /var/lib/apt/lists/* /var/log/* /root/.cache /tmp/*; mkdir -p /var/lib/apt/lists/partial /var/log/lightdm; : > /etc/machine-id; rm -f /var/lib/dbus/machine-id /etc/resolv.conf /etc/ssh/ssh_host_*; ln -s /etc/machine-id /var/lib/dbus/machine-id; : > /etc/resolv.conf
visudo -cq; ls -l /etc/systemd/system/display-manager.service | sed 's/.* -> /login window: /'; ppc-start --help > /dev/null 2>&1 || true
S
chroot $R /bin/bash /finish.sh; rm $R/finish.sh; touch -d '+1 minute' $R/etc/.updated $R/var/.updated	# (all lists are up to date: systemd needn't make them anew at each start)
close_root $R; say "finished: $(du -sm $R | cut -f1) MB"
rm -f system.sfs; mksquashfs $R system.sfs -comp zstd -Xcompression-level $Z -b 256K -no-xattrs -noappend -quiet -no-progress > /dev/null; say "system.sfs: $(du -m system.sfs | cut -f1) MB"
