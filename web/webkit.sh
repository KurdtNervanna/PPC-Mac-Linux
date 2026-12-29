#!/bin/bash
# WebKitGTK 2.52.6 for the G4 and the G5, with G4 Linux's changes: made on a PC with Debian's cross compiler, against the same dated copy of Debian as the system.
#	webkit.sh FOLDER STEP...	FOLDER holds webkitgtk-2.52.6.tar.xz, patches/ (G4 Linux's forge/portage/patches/net-libs/webkit-gtk) and
#					debs/ (the packages of dev-packages with what they need); steps: root source configure build install
# Why not Debian's package: it has none of the repairs for the PowerPC's byte order, runs JavaScript far more slowly, gets no more security fixes (Debian has gone
# on to 2.54, which no longer runs on a 32-bit PowerPC), and on the system's date it couldn't even be installed. For any PowerPC, without AltiVec: G4 and G5 alike.
set -euo pipefail; H=$(realpath "$(dirname "$0")"); F=$(realpath "$1"); shift; cd "$F"; V=2.52.6; R=$F/root; T=powerpc-linux-gnu; L=usr/lib/$T; J=${JOBS:-$(nproc)}
say() { echo "[$(date +%H:%M:%S)] $*"; }
root() {	# the PowerPC libraries and headers to compile against
	rm -rf "${R:?}"; mkdir -p "$R/usr/lib" "$R/usr/bin" "$R/usr/sbin"; for l in bin sbin lib; do ln -s usr/$l "$R/$l"; done; for d in debs/*.deb; do dpkg-deb --fsys-tarfile "$d" | tar -x -C "$R" --keep-directory-symlink --exclude='./usr/share/doc/*' --exclude='./usr/share/locale/*' --exclude='./usr/share/icons/*' --exclude='./dev/*'; done
	find "$R/usr" -type l | while read -r l; do t=$(readlink "$l"); [ "${t:0:1}" != / ] || ln -sfr "$R$t" "$l"; done; say "root: $(du -sh "$R" | cut -f1)"; }
source() {
	echo "179a2ea3f8f6edd4be7f31fdc55afc57bd0729f1fba648c61d4181539ac116fc  webkitgtk-$V.tar.xz" | sha256sum -c --quiet; rm -rf "webkitgtk-$V"; tar -xf "webkitgtk-$V.tar.xz"
	cd "webkitgtk-$V"; for p in ../patches/*.patch "$H"/patches/*.patch; do patch -p1 -s -N --no-backup-if-mismatch < "$p" || { echo "WRONG: $p"; exit 1; }; done; cd ..; say "source: $(ls patches/*.patch | wc -l) patches"; }
configure() {
	cat > toolchain.cmake <<C
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR ppc)
set(CMAKE_SYSROOT $R)
set(CMAKE_C_COMPILER $T-gcc)
set(CMAKE_CXX_COMPILER $T-g++)
set(CMAKE_FIND_ROOT_PATH $R)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
set(CMAKE_LIBRARY_ARCHITECTURE $T)
C
	export PKG_CONFIG_LIBDIR=$R/$L/pkgconfig:$R/usr/share/pkgconfig PKG_CONFIG_SYSROOT_DIR=$R CCACHE_DIR=$F/ccache; rm -rf build; mkdir build
	local c="-O2 -g0 -pipe -mcpu=powerpc -mtune=7450 -fno-strict-aliasing -DNDEBUG"
	cmake -S "webkitgtk-$V" -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE="$F/toolchain.cmake" -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS_RELEASE= -DCMAKE_CXX_FLAGS_RELEASE= -DCMAKE_C_FLAGS="$c" -DCMAKE_CXX_FLAGS="$c" \
		-DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache -DCMAKE_SHARED_LINKER_FLAGS="-Wl,--no-keep-memory -Wl,--as-needed -latomic" -DCMAKE_EXE_LINKER_FLAGS="-Wl,--as-needed -latomic" \
		-DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_INSTALL_LIBDIR=lib/$T -DCMAKE_INSTALL_LIBEXECDIR=lib/$T -DPORT=GTK -DUSE_GTK4=OFF \
		-DGLIB_COMPILE_RESOURCES_EXECUTABLE="$(command -v glib-compile-resources)" -DBWRAP_EXECUTABLE=/usr/bin/bwrap -DDBUS_PROXY_EXECUTABLE=/usr/bin/xdg-dbus-proxy \
		-DENABLE_C_LOOP=OFF -DENABLE_JIT=ON -DENABLE_DFG_JIT=OFF -DENABLE_FTL_JIT=OFF -DENABLE_WEBASSEMBLY=OFF -DENABLE_SAMPLING_PROFILER=OFF -DENABLE_WEBGL=OFF \
		-DENABLE_BUBBLEWRAP_SANDBOX=ON -DENABLE_INTROSPECTION=OFF -DENABLE_DOCUMENTATION=OFF -DENABLE_API_TESTS=OFF -DENABLE_MINIBROWSER=OFF -DENABLE_WEBDRIVER=OFF -DENABLE_GAMEPAD=OFF -DENABLE_SPEECH_SYNTHESIS=OFF \
		-DENABLE_MEDIA_TELEMETRY=OFF -DUSE_GSTREAMER_WEBRTC=OFF -DENABLE_WAYLAND_TARGET=OFF -DENABLE_X11_TARGET=ON -DENABLE_JOURNALD_LOG=ON -DUSE_JPEGXL=OFF -DUSE_LIBBACKTRACE=OFF -DUSE_SYSPROF_CAPTURE=OFF -DUSE_AVIF=ON -DUSE_WOFF2=ON; }
build() { export CCACHE_DIR=$F/ccache; ccache -M 20G > /dev/null; say "build with $J at once"; ninja -C build -j "$J" "${GOAL:-all}"; say BUILD_OK; }
install() { rm -rf out; DESTDIR=$F/out ninja -C build install > install.log; find out -name '*.so*' -o -path '*webkit2gtk-4.1/*' -type f | while read -r f; do if file -b "$f" | grep -q ELF; then $T-strip --strip-unneeded "$f"; fi; done; say "installed: $(du -sh out | cut -f1)"; }
for s; do $s; done
