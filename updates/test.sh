#!/bin/bash
# The packages, ppc-update and usr/libexec/ppc/kernel, tried in the system's own folder without starting a Mac (a minute or two): in the container of system/build.sh,
# as root, after system/finish.sh. For what only a whole Mac shows (GRUB, restarting, power cuts), system/boot.py starts one.
#	test.sh FOLDER V1 V2 OTHERKEY [OLD]	V1: the source with the packages of FOLDER/own, V2 a newer one (both from source.sh, for http://10.0.2.2:8099/), OTHERKEY:
#					V2's InRelease signed with another key. OLD: the unpacked system of a disc before 0.5.0
set -eo pipefail; H=$(cd "$(dirname "$0")" && pwd); . "$H/../system/in-root.sh"
if [ "$1" != --in ] && [ -z "$PART" ]; then	# the parts side by side, each with its own folders, network and processes
	t=$(date +%s); T=$(mktemp -d); j=(); for p in trust update broken ${5:+old}; do PART=$p bash "$0" "$@" > $T/$p 2>&1 & j+=($!); done; b=0; for x in "${j[@]}"; do wait $x || b=1; done; cat $T/*; rm -rf "${T:?}"; echo "$(($(date +%s) - t)) s"; [ $b = 0 ] && echo UPDATE_TEST_OK || { echo UPDATE_TEST_WRONG; exit 1; }; exit; fi
if [ "$1" != --in ]; then exec unshare --user --map-users=0:0:65536 --map-groups=0:0:65536 --setuid 0 --setgid 0 -m -n -p -f --kill-child bash "$0" --in "$@"; fi
mount -t proc proc /proc	# (this space's own processes, not the whole container's)
F=$(realpath "$2") V1=$(realpath "$3") V2=$(realpath "$4") OTHER=$(realpath "$5") OLD=${6:+$(realpath "$6")}; translator; bad=0; k=7.3.9-g4linux-r6 n=7.3.9-g4linux-r7 other="ppc-kernel-g5 ppc-kernel-7.3.9-g5linux" VM=$F/../iso/boot/vmlinux	# (QEMU_CPU makes the translator a G4; it is a G3 by itself)
 W=/tmp/bench; mkdir -p $W; mount -t tmpfs -o size=3G bench $W; mkdir $W/{web,l}; R=$W/r
ok() { echo "ok    $*"; }; no() { echo "WRONG $*"; bad=$((bad + 1)); }; is() { local n=$1; shift; if "$@" > /dev/null 2>&1; then ok "$n"; else no "$n"; fi; }; says() { if grep -q -- "$2" <<< "$OUT"; then ok "$1"; else no "$1: $(tail -n 4 <<< "$OUT")"; fi; }
in_root() { chroot $R /usr/bin/env -i PATH=/usr/sbin:/usr/bin:/sbin:/bin HOME=/root QEMU_CPU=7450 PPC_RUNNING=${RUN:-$k} PPC_SPACE=${SPACE:-100} "$@"; }
system() { # LOWER...: a fresh copy, as the installer leaves it on a disk
	[ ! -d $R ] || umount -lR $R; mkdir -p $R; mount -t tmpfs -o size=1G,mode=755 up$RANDOM $W/l; mkdir $W/l/{u,w}; mount -t overlay overlay -o "lowerdir=$1,upperdir=$W/l/u,workdir=$W/l/w,userxattr" $R; open_root $R; mkdir -p $R/boot/grub; [ "$1" != $F/up:$F/root ] || { mkdir $R/d; cp $V1/ppc-update_* $V1/ppc-base_* $R/d/; in_root sh -c 'dpkg -i /d/*.deb' > /dev/null 2>&1; rm $R/d/*; rmdir $R/d; cp $VM $R/boot/$k/; ln -s $k $R/boot/now; printf 'set default=0\nmenuentry "G4: start" {\n\tlinux /boot/now/vmlinux root=UUID=1 ro quiet\n\tinitrd /boot/now/initramfs.xz\n}\n' > $R/boot/grub/grub.cfg; in_root dpkg --purge $other > /dev/null 2>&1; }
	printf 'Enabled: no\n' >> $R/etc/apt/sources.list.d/debian.sources; }
cut_power() { local p i; for i in 1 2 3; do for p in /proc/[0-9]*; do [ "$(readlink $p/root)" != $R ] || kill -9 ${p##*/} 2> /dev/null || true; done; done; sleep .3; }	# (everything in the system's folder at once)
serve() { umount $W/web 2> /dev/null || true; mount --bind "$1" $W/web; }; state() { (cd $R && cat var/lib/dpkg/status; readlink boot/now boot/before; cat boot/grub/grub.cfg) | sha256sum; }; rest() { (cd $R && in_root dpkg-query -W | grep -v ^ppc-update; readlink boot/now boot/before; ls boot usr/lib/modules; cat boot/grub/grub.cfg) | sha256sum; }
update() { OUT=$(in_root ppc-update "$@" 2>&1 < /dev/null) && rc=0 || rc=$?; }
in_root_net() { chroot $F/root /usr/sbin/ip "$@"; }; in_root_net link set lo up; in_root_net addr add 10.0.2.2/32 dev lo; serve $V1; (cd $W && exec python3 -I -c 'import http.server, functools
class H(http.server.SimpleHTTPRequestHandler):
    def log_message(s, *a): pass
http.server.ThreadingHTTPServer(("10.0.2.2", 8099), functools.partial(H, directory="/tmp/bench/web")).serve_forever()') & sleep 1

if [ $PART != old ]; then system $F/up:$F/root; fi
if [ $PART = trust ]; then echo "== a new system"; is "the other generation's kernel can be left out" test ! -e $R/usr/lib/modules/7.3.9-g5linux; is "nothing is half done" test -z "$(in_root dpkg --audit)"; is "every own part is whole" test -z "$(in_root dpkg -V | grep ' */.*ppc\|firmware/updates\|modules\|mesa' | grep -v ' c ')"
update --look; says "a system from the disc is up to date" "is up to date"; a=$(state)
mv $R/usr/bin/sudo $R/usr/bin/sudo.real; printf '#!/bin/sh\necho "asked: $# $*"\n' > $R/usr/bin/sudo; chmod 755 $R/usr/bin/sudo; OUT=$(in_root setpriv --reuid 65534 --clear-groups ppc-update --window 2>&1 < /dev/null) || true; says "from the menu it asks for the password, then updates" "^asked: 1 /usr/bin/ppc-update$"; mv $R/usr/bin/sudo.real $R/usr/bin/sudo
echo "== what must not be believed"; mkdir $W/x; cp $V2/* $W/x/; serve $W/x
cp $OTHER $W/x/InRelease; update --yes; says "a list signed by somebody else is refused" "isn't signed as it has to be"; is "and nothing changed" test "$a" = "$(state)"
sed 's/ [0-9]* Packages/ 1 Packages/' $V2/InRelease > $W/x/InRelease; update --yes; says "a list changed after signing is refused" "isn't signed as it has to be"; cp $V2/InRelease $W/x/
printf 'x' | dd of=$W/x/Packages.xz bs=1 seek=900 conv=notrunc status=none; update --yes; is "damaged lists are refused" test $rc != 0; is "and nothing changed" test "$a" = "$(state)"; cp $V2/Packages.xz $W/x/
c=$(rest); b=$(cd $W/x; ls ppc-base_*.deb); printf 'xxxx' | dd of=$W/x/$b bs=1 seek=90000 conv=notrunc status=none; update --yes; is "a damaged package is refused" test $rc != 0; is "and nothing changed, but for ppc-update itself, which comes first" test "$c" = "$(rest)"
head -c 9000 $V2/$b > $W/x/$b; update --yes; is "half a package is refused" test $rc != 0; is "and nothing changed" test "$c" = "$(rest)"
serve $V2; SPACE=99999999; update --yes; says "a full disk: it says so before it starts" "MB free on this Mac's disk"; is "and nothing changed" test "$c" = "$(rest)"; SPACE=
touch $R/etc/apt/sources.list.d/debian.sources.dpkg-dist; update --look; says "a list of sources that somebody changed is named" "was changed on this Mac, so it was left alone"; unlink $R/etc/apt/sources.list.d/debian.sources.dpkg-dist
umount $W/web; update --yes; says "no source: it says so" "couldn't be reached"
fi
if [ $PART = update ]; then echo "== an update"; serve $V2; a=$(state); update --look; says "it names what is new" "Linux $n, beside the one that runs now"; is "looking changes nothing" test "$a" = "$(state)"; m=$(md5sum < $R/boot/grub/grub.cfg)
update --yes; is "it goes through" test $rc = 0; says "it asks for a restart" "Restart this Mac to use its new kernel"; is "the change is there" test -s $R/usr/share/ppc/changed
is "the new kernel is next, the old one stays" test "$(readlink $R/boot/now) $(readlink $R/boot/before)" = "$n $k"; is "both are whole" test -s $R/boot/before/vmlinux -a -s $R/boot/now/initramfs.xz -a -s $R/usr/lib/modules/$k/modules.dep; is "the menu wasn't touched" test "$m" = "$(md5sum < $R/boot/grub/grub.cfg)"
is "apt won't clear the old kernel away" sh -c "! chroot $R apt-get -s autoremove 2> /dev/null | grep '^Remv ppc-kernel'"; is "the running one can't be the only one to go" sh -c "chroot $R env QEMU_CPU=7450 PPC_RUNNING=$k dpkg --purge --force-depends ppc-kernel-g4 ppc-kernel-$n && [ \$(readlink $R/boot/now) = $k ] && ! chroot $R env QEMU_CPU=7450 PPC_RUNNING=$k dpkg --purge ppc-kernel-$k"
RUN=$n; update --yes; is "a kernel that was taken away comes back" test "$(readlink $R/boot/now)" = $n; update --yes; says "then it's up to date" "is up to date"; RUN=
echo "== Debian's files under ours"; g=usr/lib/powerpc-linux-gnu/libgbm.so.1.0.0; c=$(md5sum < $R/$g); mkdir $R/d; cp $F/debs/libgbm1_*.deb $R/d/; in_root sh -c 'dpkg -i /d/*.deb' > /dev/null 2>&1; is "a new one of Debian's doesn't replace ours" test "$c" = "$(md5sum < $R/$g)"; is "but is kept" test -s $R/usr/lib/ppc/debian/libgbm.so.1.0.0
in_root dpkg --remove --force-depends ppc-graphics > /dev/null 2>&1; is "without our graphics, Debian's are back" sh -c "cmp $R/$g $F/root/$g && [ ! -e $R/usr/lib/ppc/debian ]"; is "and all of them" test -z "$(in_root dpkg -V libgl1-mesa-dri libglx-mesa0 libegl-mesa0 libgbm1 xserver-xorg-video-radeon xserver-xorg-video-nouveau xserver-xorg-video-fbdev)"
update --yes; is "ppc-update puts ours back" test "$c" = "$(md5sum < $R/$g)"
fi
if [ $PART = broken ]; then echo "== something can't be finished, and only a newer ppc-update has the cure"; serve $V2; ln -sf ../default/locale $R/etc/locale.conf; mkdir $R/d; cp $F/debs/locales_*.deb $R/d/; in_root sh -c 'dpkg -i /d/*.deb' > /dev/null 2>&1 || true; is "it is broken" test -n "$(in_root dpkg --audit)"
update --yes; [ $rc = 0 ] && ok "it is cured, and the update goes through" || no "$OUT $(tail -n 20 $R/var/log/ppc-update.log)"; is "the language is set" test "$(in_root sh -c '. /etc/default/locale; echo $LANG; dpkg --audit')" = en_US.UTF-8
echo "== broken off in the middle"; for s in ${AFTER:-0.3 1.5 4 9}; do system $F/up:$F/root
	(in_root ppc-update --yes > /dev/null 2>&1 < /dev/null &) ; for i in $(seq 400); do pgrep -f 'dpkg.*--unpack\|dpkg.*--configure\|dpkg.*-unpack' > /dev/null && break; sleep .1; done; sleep $s; cut_power; is "after ${s} s it can still start" test -s $R/boot/now/vmlinux -a -s $R/boot/now/initramfs.xz
	update --yes; is "and the next update finishes it" sh -c "[ $rc = 0 ] && [ -z \"\$(chroot $R dpkg --audit)\" ] && [ \$(readlink $R/boot/now) = $n ] && [ -s $R/usr/share/ppc/changed ]"; [ $rc = 0 ] || { echo "$OUT"; tail -n 25 $R/var/log/ppc-update.log; }; done; fi
if [ $PART = old ]; then serve $V2; echo "== a Mac that was installed from 0.4.0"; system $OLD; cp $VM $R/boot/vmlinux-$k; cp $OLD/usr/lib/ppc/boot/g4.xz $R/boot/initramfs-$k.xz; mkdir $R/d; cp $V2/ppc-update_*.deb $R/d/; rm $R/etc/lightdm/lightdm.conf.d/60-live.conf
	printf 'set timeout=4\nset default=0\nmenuentry "G4: start" {\n\tlinux /boot/vmlinux-%s root=UUID=1 ro quiet\n\tinitrd /boot/initramfs-%s.xz\n}\nmenuentry "G4: safe graphics" {\n\tlinux /boot/vmlinux-%s root=UUID=1 ro ppc.graphics=safe\n\tinitrd /boot/initramfs-%s.xz\n}\n' $k $k $k $k > $R/boot/grub/grub.cfg
	sed -i '$d' $R/etc/apt/sources.list.d/debian.sources; in_root sh -c 'dpkg -i /d/ppc-update_*.deb' > $W/old.log 2>&1 && ok "ppc-update alone can be put in" || no "$(tail -n 3 $W/old.log)"; is "with the new list of Debian's packages" grep -q "Updates of this system name" $R/etc/apt/sources.list.d/debian.sources; printf 'Enabled: no\n' >> $R/etc/apt/sources.list.d/debian.sources
	update --yes; [ $rc = 0 ] && ok "and fetches the rest" || no "$OUT $(tail -n 20 $R/var/log/ppc-update.log)"; is "all parts are whole" test -z "$(in_root dpkg -V ppc-base ppc-styles ppc-graphics ppc-firmware ppc-kernel-$n)"; is "the menu knows the links" sh -c "[ \$(grep -c '/boot/now/' $R/boot/grub/grub.cfg) = 4 ] && [ \$(grep -c '/boot/before/' $R/boot/grub/grub.cfg) = 3 ] && ! grep -q vmlinux- $R/boot/grub/grub.cfg"
	is "old and new kernel are there" test -s $R/boot/now/vmlinux -a -s $R/boot/before/vmlinux -a -s $R/boot/before/initramfs.xz; cat $R/boot/grub/grub.cfg | sed 's/^/      /'; is "the language is set, which it wasn't" test "$(in_root sh -c '. /etc/default/locale; echo $LANG')" = en_US.UTF-8; is "nobody is asked about changed files" test -z "$(find $R/etc -name '*.dpkg-*')"; fi
[ $bad = 0 ]
