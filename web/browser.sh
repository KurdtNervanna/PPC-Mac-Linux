#!/bin/bash
# The browser (browser/) and its block lists, for the PowerPC. In the same container as webkit.sh, after its step "install".
#	browser.sh FOLDER LISTS STEP...	FOLDER as webkit.sh's; LISTS: G4 Linux's browser/blocklist (EasyList and EasyPrivacy as WebKit's rules). Steps: check program lists
# The result goes to FOLDER/browser. "lists" runs the PowerPC program on the PC (qemu-user): WebKit's compiled lists are in the byte order of the Mac they are for.
set -euo pipefail; H=$(realpath "$(dirname "$0")"); F=$(realpath "$1"); N=$(realpath "$2"); shift 2; T=powerpc-linux-gnu; R=$F/root; W=$F/dev; O=$F/browser; L=usr/lib/$T
export PKG_CONFIG_LIBDIR=$W/$L/pkgconfig:$R/$L/pkgconfig:$R/usr/share/pkgconfig PKG_CONFIG_SYSROOT_DIR=$W; P="webkit2gtk-4.1 gtk+-3.0 libsoup-3.0 libxml-2.0"
dev() {	# the sysroot with our WebKit's headers and libraries over it
	mkdir -p "$W"; cp -rsf "$R/." "$W/" 2> /dev/null || true; cp -rsf "$F/out/." "$W/"
	{ grep -lIs "GNU ld script" "$R/$L"/*.so || true; } | while read -r f; do cp --remove-destination "$f" "$W/$L/"; done; }	# (the linker looks where such a script really is, and then takes its paths for the PC's)
cc() { $T-gcc --sysroot="$W" -std=gnu11 -O2 -mcpu=powerpc -mtune=7450 -Wall -Wextra -Wno-unused-parameter $(pkg-config --cflags $P) "$@" -Wl,-rpath-link,"$W/$L" -Wl,--as-needed $(pkg-config --libs $P) -lm; }
check() { dev; cc -fsyntax-only "$H/browser/ppc-web.c" "$H/browser/reader.c" "$H/browser/compile-blocklists.c"; echo "check: fine"; }
program() {
	dev; mkdir -p "$O/usr/bin" "$O/usr/share/ppc-web" "$O/usr/share/applications"; cc -s -o "$O/usr/bin/ppc-web" "$H/browser/ppc-web.c" "$H/browser/reader.c"; cc -s -o "$F/compile-blocklists" "$H/browser/compile-blocklists.c"
	install -m755 "$H/browser/ppc-watch" "$O/usr/bin/"; install -m644 "$H/browser/test.html" "$O/usr/share/ppc-web/"; install -m644 "$H/browser/ppc-web.desktop" "$O/usr/share/applications/"; mkdir -p "$O/usr/share/xfce4/helpers"; install -m644 "$H/browser/ppc-web-helper.desktop" "$O/usr/share/xfce4/helpers/ppc-web.desktop"
	mkdir -p "$O/usr/share/icons/hicolor/scalable/apps"; install -m644 "$H/../styles/icons/windows-web.svg" "$O/usr/share/icons/hicolor/scalable/apps/ppc-web.svg"
	for g in g3 g4 g5; do p=$(grep -o ' d="[^"]*"' "$H/../styles/marks/$g-dark.svg" | sed 's/^ d="//; s/"$//' | tr '\n' ' '); [ -n "$p" ]; sed "s|@NAME@|${g^^}|; s|@PATHS@|$p|" "$H/browser/start.html" > "$O/usr/share/ppc-web/start-$g.html"; done; echo "program: $(stat -c %s "$O/usr/bin/ppc-web") bytes"; }
lists() {	# as many at once as there are lists
	rm -rf "$F/filters.tmp"; mkdir -p "$F/filters.tmp"; "$(command -v qemu-ppc-static || command -v qemu-ppc)" -L "$W" -E LD_LIBRARY_PATH="/$L" "$F/compile-blocklists" "$F/filters.tmp" "$N"/g4-*.json; for l in "$N"/g4-*.json; do basename "$l" .json; done > "$F/filters.tmp/lists"
	cp "$N/SOURCES" "$N/LICENSE" "$F/filters.tmp/"; rm -rf "$O/usr/share/ppc-web/filters"; mkdir -p "$O/usr/share/ppc-web"; mv "$F/filters.tmp" "$O/usr/share/ppc-web/filters"; chmod 644 "$O/usr/share/ppc-web/filters"/*; du -sh "$O/usr/share/ppc-web/filters"; }
for s; do $s; done
