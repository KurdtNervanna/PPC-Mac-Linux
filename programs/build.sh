#!/bin/bash
# The window Get Programs for the PowerPC, with its catalogue: in the same container as ../web/webkit.sh, whose PowerPC headers and libraries it uses.
#	build.sh FOLDER CATALOGUE OUT	FOLDER: webkit.sh's (its root/). CATALOGUE: what catalogue.py left. OUT: laid out as on the finished system
set -euo pipefail; H=$(realpath "$(dirname "$0")"); R=$(realpath "$1")/root; C=$(realpath "$2"); mkdir -p "$3"; O=$(realpath "$3"); T=powerpc-linux-gnu; L=usr/lib/$T; [ -s "$C/programs" ]
rm -rf "${O:?}/usr"; mkdir -p "$O"/usr/{bin,libexec/ppc} "$O"/usr/share/{applications,ppc-programs,polkit-1/actions,icons/hicolor/scalable/apps}; export PKG_CONFIG_LIBDIR=$R/$L/pkgconfig:$R/usr/share/pkgconfig PKG_CONFIG_SYSROOT_DIR=$R
$T-gcc --sysroot="$R" -s -O2 -mcpu=powerpc -mtune=7450 -Wall -Wno-unused-parameter $(pkg-config --cflags gtk+-3.0 gio-unix-2.0 libjxl) -o "$O/usr/bin/ppc-programs" "$H/ppc-programs.c" -Wl,-rpath-link,"$R/$L" -Wl,--as-needed $(pkg-config --libs gtk+-3.0 gio-unix-2.0 libjxl)
bash -n "$H/ppc-programs-get"; install -m755 "$H/ppc-programs-get" "$O/usr/libexec/ppc/programs-get"; install -m644 "$H/ppc-programs.desktop" "$O/usr/share/applications/"; install -m644 "$H/org.ppcmaclinux.programs.policy" "$O/usr/share/polkit-1/actions/"
install -m644 "$H/../styles/icons/windows-store.svg" "$O/usr/share/icons/hicolor/scalable/apps/ppc-programs.svg"; cp "$C/programs" "$H/recommended" "$O/usr/share/ppc-programs/"; mkdir "$O/usr/share/ppc-programs/icons"
cut -f8 "$C/programs" | grep . | grep -v '^#' | sort -u | while read -r i; do cp "$C/icons/$i" "$O/usr/share/ppc-programs/icons/"; done
names=$(cut -f1 "$C/programs"); for p in $(grep -v "^#" "$H/recommended"); do grep -qxF -- "$p" <<< "$names" || { echo "recommended, but not in the catalogue: $p"; exit 1; }; done; chmod -R u=rwX,go=rX "$O"; echo "programs: $(grep -vc '^#' "$O/usr/share/ppc-programs/programs") in the list, $(grep -vc '^#' "$H/recommended") recommended, $(du -sh --apparent-size "$O" | cut -f1)"
