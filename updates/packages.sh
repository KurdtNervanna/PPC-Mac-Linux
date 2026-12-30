#!/bin/bash
# In the container of build/: this system's own parts as Debian packages, so that they come with the disc and later, newer, with an update.
#	packages.sh FOLDER [PUBLISHED]	after "disc.sh parts FOLDER"; FOLDER/root is plain Debian (system/build.sh), FOLDER/looks.tar the styles, FOLDER/web what
#			web/webkit.sh and browser.sh made (out/ and browser/), FOLDER/video what video/ffmpeg.sh made (out/ and version), FOLDER/programs what
#			programs/build.sh made. Leaves
#			FOLDER/own/*.deb, and FOLDER/own/live.tar with what is only for the disc. PUBLISHED: the source that Macs use now (source.sh's folder);
#			a package that says the same as there is taken from there and keeps its version, so nobody fetches it again
# KEY and ADDRESS: another key and address than updates/key.pgp and updates/address, for tests
set -euo pipefail; shopt -s nullglob; umask 022
wrong() { echo "WRONG: $*" >&2; exit 1; }
G=/w/ppc/g5l; H=$G/proj/updates; Y=$G/proj/system; F=$(realpath "${1:?}"); [ -d "$F/parts/root" ] || wrong "no $F/parts/root"; P=$F/parts/root; O=$F/own; W=$F/own.tmp; PUB=${2:+$(realpath "$2")}
V=$(cat $H/version); D=$(cat $Y/date); KEY=${KEY:-$H/key.pgp} ADDRESS=${ADDRESS:-$(cat $H/address)}; t0=$(date +%s); say() { echo "[$(($(date +%s) - t0)) s] $*"; }
[ -s "$KEY" ] || wrong "no key ($KEY): a system without one could never be updated"; export SOURCE_DATE_EPOCH=$(date -d "${D:0:4}-${D:4:2}-${D:6:2}" +%s)
rm -rf "${F:?}/own.tmp" "${F:?}/own"; mkdir -p $W/looks $O; tar -x -C $W/looks -f $F/looks.tar; R=$Y/root
put() { local n=${1:?} t=${2:?}; shift 2; mkdir -p "$W/$n"; tar -C "$t" -cf - "$@" | tar -C "$W/$n" -xf -; }
take() { local n=${1:?} f; while IFS= read -r f; do [ ! -f "$W/$n/$f" ] || unlink "$W/$n/$f"; done; }	# (these belong to another package)

# ---- What belongs where ----
put live $R etc/lightdm/lightdm.conf.d/60-live.conf etc/polkit-1/rules.d/90-live.rules etc/sudoers.d/90-live etc/systemd/journald.conf.d/50-live.conf etc/modprobe.d/ppc-no-disks.conf usr/libexec/ppc/install usr/share/applications/ppc-installer.desktop usr/share/icons/hicolor/scalable/apps/ppc-installer.svg
put live $W/looks ./usr/bin/ppc-installer ./usr/bin/ppc-shrink; put live $P usr/lib/ppc/boot/grub usr/lib/ppc/boot/grub.elf; unlink $W/looks/usr/bin/ppc-installer; unlink $W/looks/usr/bin/ppc-shrink
put ppc-update $R usr/bin/ppc-update usr/share/applications/ppc-update.desktop usr/share/polkit-1/actions/org.ppcmaclinux.update.policy; mkdir -p $W/ppc-update/{usr/share/keyrings,etc/apt/sources.list.d}; cp "$KEY" $W/ppc-update/usr/share/keyrings/ppc-updates.pgp
cat > $W/ppc-update/etc/apt/sources.list.d/debian.sources <<A
# One dated copy of Debian's PowerPC edition: the programs that were tested together. Updates of this system name a newer date when that one is tested.
Types: deb
URIs: https://snapshot.debian.org/archive/debian-ports/$D
Suites: sid unreleased
Components: main
Architectures: powerpc
Signed-By: /usr/share/keyrings/debian-ports-archive-keyring.pgp
Check-Valid-Until: no
A
cat > $W/ppc-update/etc/apt/sources.list.d/ppc.sources <<A
# This system's own parts: kernels, graphics drivers, cooling, styles
Types: deb
URIs: $ADDRESS
Suites: ./
Architectures: powerpc
Signed-By: /usr/share/keyrings/ppc-updates.pgp
A
put ppc-base $R .; (cd $W/live && find . -type f) | take ppc-base; (cd $W/ppc-update && find . -type f) | take ppc-base; put ppc-base $P usr/bin usr/libexec usr/share/ppc
mkdir -p $W/ppc-base/usr/share/doc/ppc-base; cp $Y/SOURCES.md $W/ppc-base/usr/share/doc/ppc-base/; grep -v '^#' $Y/packages | tr -s ' \t' '\n' | sort -u > $W/ppc-base/usr/share/ppc/programs
mkdir -p $W/ppc-icons/usr/share; mv $W/looks/usr/share/icons $W/ppc-icons/usr/share/; mv $W/looks $W/ppc-styles; put ppc-graphics $P usr/lib/powerpc-linux-gnu usr/lib/xorg
E=usr/lib/powerpc-linux-gnu; put ppc-webkit $F/web/out $(cd $F/web/out && ls -d $E/lib*-4.1.so.0* $E/webkit2gtk-4.1 usr/share/locale); put ppc-web $F/web/browser usr; put ppc-programs $F/programs usr; put ppc-benchmark $F/bench usr
# FFmpeg with AltiVec. Its seven libraries fit only beside Debian's of the same version: the links to them, and what they need, come from there
put ppc-video $F/video/out $(cd $F/video/out && ls $E/lib{avcodec,avdevice,avfilter,avformat,avutil,swresample,swscale}.so.*.*.*); [ $(ls $W/ppc-video/$E | wc -l) = 7 ] || wrong "not FFmpeg's seven libraries"; ffmpeg=; f=$(cat $F/video/version)
for p in libavcodec63 libavdevice63 libavfilter12 libavformat63 libavutil61 libswresample7 libswscale10; do v=$(awk -v p=$p 'BEGIN {RS = ""; FS = "\n"} $1 == "Package: " p {for (i = 2; i <= NF; i++) if ($i ~ /^Version: /) print substr($i, 10)}' $F/root/var/lib/dpkg/status)
	[ "${v%+b*}" = "$f" ] || wrong "FFmpeg with AltiVec is $f, but Debian's $p is ${v:-not there}: build video/ anew"; ffmpeg+="${ffmpeg:+, }$p (>= $f), $p (<< $f.0~)"; done
mkdir -p $W/ppc-video/usr/share/doc/ppc-video; install -m 644 $Y/../video/NOTICE $W/ppc-video/usr/share/doc/ppc-video/copyright
# what our web engine needs of Debian's: the package of every library that its files ask for
own=$(cd $W/ppc-webkit/$E && ls lib*.so.*); webkit=$(find $W/ppc-webkit $W/ppc-web/usr/bin -type f -exec sh -c 'powerpc-linux-gnu-readelf -d "$1" 2> /dev/null' - {} \; | sed -n 's/.*(NEEDED).*\[\(.*\)\]/\1/p' | sort -u | grep -vxF "$own" | while read -r l; do
	p=$(grep -lE "/$(sed 's/[.+]/\\&/g' <<< "$l")\$" $F/root/var/lib/dpkg/info/*.list | head -n 1); [ -n "$p" ] || { echo "WRONG: no package of the system has $l" >&2; echo MISSING; break; }; basename "$p" .list | sed 's/:.*//'; done | sort -u | paste -sd, | sed 's/,/, /g'); [[ $webkit != *MISSING* ]] || exit 1
mkdir -p $W/ppc-firmware/usr/{lib/firmware/updates,share/doc/ppc-firmware} $W/ppc-system; cp -r $P/usr/lib/firmware/. $W/ppc-firmware/usr/lib/firmware/updates/; cp -r $Y/firmware-licences $W/ppc-firmware/usr/share/doc/ppc-firmware/licences
g4=$(ls $P/usr/lib/modules | grep -- -g4) g5=$(cat $G/kout/release); for g in g4 g5; do k=${!g}; n=ppc-kernel-$k; m=$W/$n/usr/lib/modules/$k; put $n $P usr/lib/modules/$k; mkdir -p $W/$n/boot/$k $W/ppc-kernel-$g
	cp $([ $g = g4 ] && echo $G/k4/vmlinux || echo $G/kout/vmlinux) $W/$n/boot/$k/vmlinux; cp $P/usr/lib/ppc/boot/$g.xz $W/$n/boot/$k/initramfs.xz; grep -qaF "$k" $W/$n/boot/$k/vmlinux || wrong "the kernel isn't $k"
	depmod -b $W/$n/usr $k 2> /dev/null; [ -s $m/modules.dep.bin ] && [ $m/modules.dep.bin -nt $W/$n/boot/$k/vmlinux ] || wrong "no new list of modules for $k"; [ ! -e $W/$n/lib ] || wrong "depmod made /lib in $n"; done
chmod -R u=rwX,go=rX $W; find $W -mindepth 2 -type f \( -path '*/usr/share/applications/*' -o -path '*/usr/share/polkit-1/*' -o -path '*/etc/*' -o -path '*/boot/*/*' -o -name '*.ko' -o -name '*.so*' \) -exec chmod 644 {} +
chmod 755 $W/*/usr/bin/* $W/*/usr/libexec/ppc/* $W/*/usr/sbin/* $W/*/usr/lib/systemd/system-shutdown/*; chmod 440 $W/live/etc/sudoers.d/90-live
tar -C $W/live --owner=0 --group=0 --sort=name -cf $O/live.tar .; mv $W/live $F/own.live.$$; rm -rf "${F:?}/own.live.$$"

# ---- No file of Debian's is taken by accident: only the graphics drivers' and FFmpeg's, and those are moved aside (pkg/ppc-graphics, pkg/ppc-video) ----
sed 's|^/\(lib\|bin\|sbin\)/|/usr/\1/|' $F/root/var/lib/dpkg/info/*.list | sort -u > $W/debian; declare -A files
for t in $W/ppc-*/; do n=$(basename $t); x=$(cd $t && find . \( -type f -o -type l \) | cut -c2- | sort | comm -12 - $W/debian); if [ $n = ppc-graphics ] || [ $n = ppc-video ]; then files[$n]=$(echo $x); elif [ -n "$x" ]; then wrong "$n has files of Debian's: $(head -n 3 <<< "$x")"; fi; done; [ -n "${files[ppc-graphics]:-}" ] && [ "$(wc -w <<< "${files[ppc-video]:-}")" = 7 ]
twice=$(for t in $W/ppc-*/; do (cd $t && find . \( -type f -o -type l \)); done | sort | uniq -d | sed 3q); [ -z "$twice" ] || wrong "in two packages: $twice"

# ---- Packing ----
dirs=$(cd $W/ppc-icons/usr/share/icons && echo * .[!.]*); old=39a4c52dd9ce2acb65583f0c95e1ad4f
published() {	# NAME: version, contents and file of what Macs can fetch now
	[ -n "$PUB" ] && [ -s $PUB/Packages ] || return 0
	awk -v n=$1 'BEGIN {RS = ""; FS = "\n"} {split("", x); for (i = 1; i <= NF; i++) {j = index($i, ": "); x[substr($i, 1, j - 1)] = substr($i, j + 2)}; if (x["Package"] == n) print x["Version"], x["Ppc-Content"], x["Filename"]}' $PUB/Packages
}
pack() { # NAME ARCHITECTURE: from its folder and pkg/
	local n=$1 a=$2 p=$H/pkg/$1 t=$W/$1 k= g= c s= v= f
	case $n in ppc-kernel-g[45]) g=${n##*-}; k=${!g}; p= ;; ppc-kernel-*) k=${n#ppc-kernel-}; g=$(grep -o 'g[45]' <<< "$k" | sed 1q); p=$H/pkg/ppc-kernel ;; esac
	mkdir $t/DEBIAN; printf 'Package: %s\nArchitecture: %s\nMaintainer: The project <https://github.com/KurdtNervanna/PPC-Mac-Linux/issues>\nSection: misc\nPriority: optional\nInstalled-Size: %s\n' $n $a $(du -sk --apparent-size --exclude=DEBIAN $t | cut -f1) > $t/DEBIAN/control
	if [ -z "$p" ]; then printf 'Depends: ppc-kernel-%s\nDescription: the newest kernel for a Mac with a %s\n An empty package that needs the kernel that is current.\n' "$k" "${g^^}" >> $t/DEBIAN/control
	else for f in $p/*; do s=$(cat "$f"); s=${s//@KERNEL@/$k}; s=${s//@GEN@/${g^^}}; s=${s//@FILES@/${files[$n]:-}}; s=${s//@FFMPEG_DEPENDS@/$ffmpeg}; s=${s//@WEBKIT_DEPENDS@/$webkit}; s=${s//@DIRS@/$dirs}; s=${s//@OLDLIST@/$old}; s=${s//@KNOWN@/$(cat $H/known)}; if [ "${f##*/}" = control ]; then echo "$s" >> $t/DEBIAN/control; else echo "$s" > $t/DEBIAN/${f##*/}; chmod 755 $t/DEBIAN/${f##*/}; sh -n $t/DEBIAN/${f##*/}; fi; done; fi
	[ ! -d $t/etc ] || (cd $t && find etc -type f | sort | sed 's|^|/|') > $t/DEBIAN/conffiles; (cd $t && find . -path ./DEBIAN -prune -o -type f -printf '%P\0' | sort -z | xargs -0r md5sum) > $t/DEBIAN/md5sums
	# what it says: names, rights, links, contents, scripts; not the times
	c=$(cd $t && { find . -mindepth 1 -printf '%y %m %P %l\n' | sort; find . -type f -print0 | sort -z | xargs -0 sha256sum; } | sha256sum | cut -c1-32); s=
	read -r v s f <<< "$(published $n)" || true
	if [ -n "$v" ] && [ "$s" = "$c" ]; then cp $PUB/$f $O/; echo "$n: as published ($v)"; return; fi
	if [ -n "$v" ]; then dpkg --compare-versions "$V" gt "$v" || { echo "WRONG: $n has changed, but $v is published already: raise updates/version" >&2; return 1; }
		case $n in ppc-kernel-[1-9]*) s=$(mktemp -d /tmp/kernel.XXXXXX); dpkg-deb -x $PUB/$f $s; cmp -s $s/boot/$k/vmlinux $t/boot/$k/vmlinux && diff -rq $s/usr/lib/modules $t/usr/lib/modules > /dev/null || { echo "WRONG: $k is another kernel than the published one of the same name. The old one has to stay beside it: give this one a new CONFIG_LOCALVERSION" >&2; return 1; }; rm -rf "${s:?}" ;; esac; fi
	printf 'Version: %s\nPpc-Content: %s\n' $V $c | sed -i '1r /dev/stdin' $t/DEBIAN/control
	dpkg-deb --root-owner-group -Zxz -z6 --build $t $O/${n}_${V}_$a.deb > /dev/null; echo "$n: $V, $(du -h $O/${n}_${V}_$a.deb | cut -f1)"; }
j=() bad=; for t in $W/ppc-*/; do n=$(basename $t); case $n in ppc-icons|ppc-system|ppc-update|ppc-firmware) a=all ;; *) a=powerpc ;; esac; pack $n $a & j+=($!); done; for x in "${j[@]}"; do wait $x || bad=1; done; [ -z "$bad" ] || wrong "not every package could be made"
rm -rf "${F:?}/own.tmp"; say "$(ls $O/*.deb | wc -l) packages, $(du -ch $O/*.deb | tail -n 1 | cut -f1)"; echo PACKAGES_OK
