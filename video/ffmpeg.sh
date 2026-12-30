#!/bin/bash
# Debian's FFmpeg libraries for the G4 and the G5, with their AltiVec units: made on a PC with Debian's cross compiler, against the same dated copy of Debian as the system.
#	ffmpeg.sh FOLDER STEP...	FOLDER holds dl/ (Debian's source of ffmpeg 7:9.1-3) and dev/debs/ (get-debs.sh); steps: root source configure build install
# Why not Debian's own: it leaves out everything written for a PowerPC's processor (--disable-asm), because some of it was wrong and nobody mended it there.
# G4 Linux did, with the AltiVec work of PowerPC Ports (patches/README). Everything else is as Debian sets it, so that the libraries can take the place of Debian's.
# AltiVec has to be there: every G4 and G5 has it. What pays on only one of the two is chosen when a program runs.
set -euo pipefail; H=$(realpath "$(dirname "$0")"); F=$(realpath "$1"); shift; cd "$F"; R=$F/root; S=$F/source; B=${BUILD:-$F/build}; T=powerpc-linux-gnu; J=${JOBS:-$(nproc)}
say() { echo "[$(date +%H:%M:%S)] $*"; }
root() {	# the PowerPC libraries and headers to compile against
	rm -rf "${R:?}"; mkdir -p "$R/usr/lib" "$R/usr/bin" "$R/usr/sbin"; for l in bin sbin lib; do ln -s usr/$l "$R/$l"; done
	cut -d' ' -f2 dev/list | while read -r d; do dpkg-deb --fsys-tarfile "dev/debs/$d" | tar -x -C "$R" --keep-directory-symlink --exclude='./usr/share/doc/*' --exclude='./usr/share/locale/*' --exclude='./usr/share/icons/*' --exclude='./usr/share/man/*' --exclude='./dev/*'; done
	find "$R/usr" -type l | while read -r l; do t=$(readlink "$l"); [ "${t:0:1}" != / ] || ln -sfr "$R$t" "$l"; done; say "root: $(du -sh "$R" | cut -f1)"; }
source() {
	(cd dl; sha256sum -c --quiet) <<-C
		1a4d394ae63d190a526cd052eb4415c156b5c5e2df37efab41a7de0b8fde2433  ffmpeg_9.1.orig.tar.xz
		32a3414996133339b727067daecf90681fad0c8170f51454ddc07841fd73b119  ffmpeg_9.1-3.debian.tar.xz
	C
	rm -rf "$S"; mkdir "$S"; tar -xf dl/ffmpeg_9.1.orig.tar.xz -C "$S" --strip-components=1; tar -xf dl/ffmpeg_9.1-3.debian.tar.xz -C "$S"; [ ! -s "$S/debian/patches/series" ] || { echo "Debian has patches now"; exit 1; }
	cd "$S"; for p in "$H"/patches/*.patch; do patch -p1 -s -N --no-backup-if-mismatch < "$p" || { echo "WRONG: $p"; exit 1; }; done; cd "$F"; say "source: $(ls "$H"/patches/*.patch | wc -l) patches"; }
configure() {
	export PKG_CONFIG_LIBDIR=$R/usr/lib/$T/pkgconfig:$R/usr/share/pkgconfig PKG_CONFIG_SYSROOT_DIR=$R; rm -rf "${B:?}"; mkdir -p "$B"
	# Debian's settings, word for word, from the library itself (av_get_configuration), but for --disable-asm
	local set; mapfile -t set < <(grep -v '^#' "$H/debian-settings" | tr ' ' '\n' | grep -v '^$'); [ ${#set[@]} -gt 70 ]
	export CFLAGS="-g0 -O2 -pipe -mtune=7450 -fstack-protector-strong -fstack-clash-protection" CPPFLAGS="-Wdate-time -D_LARGEFILE_SOURCE -D_FILE_OFFSET_BITS=64 -D_TIME_BITS=64" CXXFLAGS="-g0 -O2 -pipe -mtune=7450 -fstack-protector-strong -fstack-clash-protection" LDFLAGS="-Wl,-z,relro"
	(cd "$B"; "$S/configure" "${set[@]}" --extra-version=3+altivec --cpu=7400 --enable-cross-compile --cross-prefix=$T- --target-os=linux --sysroot="$R" --pkg-config=pkg-config --host-cc=gcc --disable-doc ${MORE:-} > configure.log 2>&1) || { tail -5 "$B/configure.log" "$B/ffbuild/config.log"; exit 1; }
	grep -E '^(AltiVec|VSX|PPC|dcbzl|runtime)' "$B/configure.log"; say configured; }
build() { say "build with $J at once"; nice make -C "$B" -j "$J" ${GOAL:-all} > "$B/build.log" 2>&1 || { grep -m8 -E 'error|Error' "$B/build.log"; exit 1; }; say BUILD_OK; }
install() { rm -rf out; echo 7:9.1-3 > version; make -C "$B" DESTDIR="$F/out" install > "$B/install.log" 2>&1; find out \( -name '*.so.*.*' -o -path '*/bin/*' \) -type f | while read -r f; do $T-strip --strip-unneeded "$f"; done; say "installed: $(du -sh out | cut -f1)"; }
for s; do $s; done
