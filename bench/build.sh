#!/bin/bash
# The benchmark for the PowerPC: in the same container as ../web/webkit.sh, whose PowerPC headers and libraries it uses.
#	build.sh FOLDER OUT	FOLDER: webkit.sh's (its root/). OUT: laid out as on the finished system
# Every Mac gets the same program: it is compiled for any PowerPC, and only altivec.c for those with AltiVec. Other settings here would make scores that can't be compared
# with older ones. So with any change of the tests or of these settings, the number after "ppc-bench" in ppc-bench.c goes up.
set -euo pipefail; H=$(realpath "$(dirname "$0")"); R=$(realpath "$1")/root; mkdir -p "$2"; O=$(realpath "$2"); T=powerpc-linux-gnu; L=usr/lib/$T; N=$(mktemp -d); trap 'rm -rf "$N"' EXIT
rm -rf "${O:?}/usr"; mkdir -p "$O"/usr/{bin,libexec/ppc} "$O"/usr/share/{applications,ppc-bench,icons/hicolor/scalable/apps}; export PKG_CONFIG_LIBDIR=$R/$L/pkgconfig:$R/usr/share/pkgconfig PKG_CONFIG_SYSROOT_DIR=$R
C="$T-gcc --sysroot=$R -O2 -mcpu=powerpc -mtune=7450 -Wall -Wextra -Wno-unused-parameter -Wno-misleading-indentation"; W="-Wl,-rpath-link,$R/$L -Wl,--as-needed"
$C -maltivec -mabi=altivec -c -o "$N/altivec.o" "$H/altivec.c"; for f in ppc-bench-run cpu draw gl; do $C -mno-altivec $(pkg-config --cflags cairo-xlib xrender x11) -c -o "$N/$f.o" "$H/$f.c"; done
$C -s -o "$O/usr/libexec/ppc/bench-run" "$N"/{ppc-bench-run,cpu,altivec,draw,gl}.o $W -lpthread -lm $(pkg-config --libs cairo-xlib xrender x11) -lGL
[ ! -e "$H/ppc-bench.c" ] || $C -s $(pkg-config --cflags gtk+-3.0 gio-unix-2.0) -o "$O/usr/bin/ppc-bench" "$H/ppc-bench.c" $W $(pkg-config --libs gtk+-3.0 gio-unix-2.0) -lm
for f in tests reference address; do [ ! -e "$H/$f" ] || install -m644 "$H/$f" "$O/usr/share/ppc-bench/"; done
[ ! -e "$H/ppc-bench.desktop" ] || install -m644 "$H/ppc-bench.desktop" "$O/usr/share/applications/"; [ ! -e "$H/ppc-bench.svg" ] || install -m644 "$H/ppc-bench.svg" "$O/usr/share/icons/hicolor/scalable/apps/"
chmod -R u=rwX,go=rX "$O"; echo "bench: $(du -sh --apparent-size "$O" | cut -f1), $($T-readelf -d "$O/usr/libexec/ppc/bench-run" | sed -n 's/.*(NEEDED).*\[\(.*\)\]/\1/p' | tr '\n' ' ')"
