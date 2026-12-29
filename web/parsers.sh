#!/bin/bash
# GStreamer's video parsers (h264parse and others), which WebKit needs for films that a site sends in pieces. They are part of gst-plugins-bad, and Debian's package of it
# couldn't be installed on the system's date. So only this one plugin, in a folder of the browser's (it sets GST_PLUGIN_PATH). In the same container as webkit.sh.
#	parsers.sh FOLDER	FOLDER as webkit.sh's. Fetches the source; leaves FOLDER/browser/usr/lib/ppc-web/gstreamer-1.0/libgstvideoparsersbad.so
set -euo pipefail; F=$(realpath "$1"); cd "$F"; R=$F/root; T=powerpc-linux-gnu; L=usr/lib/$T
V=$(PKG_CONFIG_LIBDIR=$R/$L/pkgconfig pkg-config --modversion gstreamer-1.0); N=gst-plugins-bad-$V; U=https://gstreamer.freedesktop.org/src/gst-plugins-bad/$N.tar.xz
[ -s $N.tar.xz ] || { curl -fsSL -m 100 -o $N.part "$U"; mv $N.part $N.tar.xz; }; curl -fsSL -m 30 -o $N.sum "$U.sha256sum"; echo "$(grep -oE '^[0-9a-f]{64}' $N.sum)  $N.tar.xz" | sha256sum -c -
rm -rf "$N" parsers; tar -xf $N.tar.xz
cat > cross.ini <<C
[binaries]
c = '$T-gcc'
cpp = '$T-g++'
ar = '$T-ar'
strip = '$T-strip'
pkg-config = 'pkg-config'
[properties]
sys_root = '$R'
pkg_config_libdir = '$R/$L/pkgconfig:$R/usr/share/pkgconfig'
[built-in options]
c_args = ['--sysroot=$R', '-mcpu=powerpc', '-mtune=7450']
c_link_args = ['--sysroot=$R', '-Wl,-rpath-link,$R/$L']
cpp_args = ['--sysroot=$R', '-mcpu=powerpc']
cpp_link_args = ['--sysroot=$R', '-Wl,-rpath-link,$R/$L']
[host_machine]
system = 'linux'
cpu_family = 'ppc'
cpu = 'ppc'
endian = 'big'
C
meson setup parsers "$N" --cross-file cross.ini --buildtype=release -Dauto_features=disabled -Dvideoparsers=enabled -Dintrospection=disabled -Dtests=disabled -Dexamples=disabled -Dtools=disabled -Dnls=disabled -Ddoc=disabled -Dorc=disabled > parsers.log 2>&1 || { tail -n 15 parsers.log; exit 1; }
O=$(ninja -C parsers -t targets all | sed -n 's/^\(.*libgstvideoparsersbad\.so\): .*/\1/p' | head -n 1); ninja -C parsers "$O" >> parsers.log 2>&1 || { grep -m 5 error: parsers.log; exit 1; }
# in one piece: the parsers' library (codecparsers) goes into the plugin itself
D=$F/browser/usr/lib/ppc-web/gstreamer-1.0; mkdir -p "$D"; export PKG_CONFIG_LIBDIR=$R/$L/pkgconfig:$R/usr/share/pkgconfig PKG_CONFIG_SYSROOT_DIR=$R
$T-gcc --sysroot="$R" -s -shared -o "$D/libgstvideoparsersbad.so" $(find parsers/gst/videoparsers parsers/gst-libs/gst/codecparsers -name '*.o') -Wl,-rpath-link,"$R/$L" -Wl,--as-needed -Wl,-z,defs $(pkg-config --libs gstreamer-video-1.0 gstreamer-pbutils-1.0 gstreamer-audio-1.0 gstreamer-base-1.0 gstreamer-1.0) -lm
ls -la "$D"; $T-readelf -d "$D/libgstvideoparsersbad.so" | grep NEEDED | sed 's/.*\[//; s/\]//' | tr '\n' ' '; echo
