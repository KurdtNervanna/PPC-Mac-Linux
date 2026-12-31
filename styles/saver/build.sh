#!/bin/bash
# build.sh SOURCES OUT: the screen saver's xmatrix (Jamie Zawinski, XScreenSaver) as OUT, alone and without the rest of XScreenSaver. SOURCES: the unpacked
# xscreensaver_6.09+dfsg1.orig.tar.xz from https://deb.debian.org/debian/pool/main/x/xscreensaver/ (its .dsc file has the sum). CC, CFLAGS and LIBS for a PowerPC build.
# Why not Debian's: on a processor with the other byte order, as in these Macs, its rain is red. ximage-loader.c puts red into the lowest byte of each number and
# then takes it from the highest one there; it is the lowest on every computer.
set -euo pipefail; S=$(realpath "$1") O=$(realpath -m "$2"); T=$(mktemp -d); trap 'rm -rf "${T:?}"' EXIT; cp -r "$S/hacks" "$S/utils" $T/; cd $T/hacks
[ "$(grep -c '^  if (bigendian())$' ximage-loader.c)" = 1 ]; sed -i 's/^  if (bigendian())$/  if (0)	\/* PPC-Mac-Linux: also on a PowerPC *\//' ximage-loader.c
cat > ../config.h <<'C'
#define HAVE_UNISTD_H 1
#define HAVE_FCNTL_H 1
#define HAVE_SYS_WAIT_H 1
#define HAVE_SELECT 1
#define HAVE_GDK_PIXBUF 1
#define GETTIMEOFDAY_TWO_ARGS 1
#define HAVE_PUTENV 1
#define HAVE_UNAME 1
#define HAVE_INTTYPES_H 1
#define DEFAULT_TEXT_FILE ""
#define DEFAULT_IMAGE_DIRECTORY ""
#define HAVE_XPOINTER 1
#define USE_XFT 1
#define RETSIGTYPE void
#define GETTEXT_PACKAGE "xscreensaver"
#define LOCALEDIR "/usr/share/locale"
C
mkdir -p images/gen; for i in matrix1 matrix1b matrix2 matrix2b; do { echo "static const unsigned char ${i}_png[] = {"; od -An -v -tu1 images/$i.png | sed 's/  */,/g; s/^,//; s/$/,/'; echo '};'; } > images/gen/${i}_png.h; done
U="resources visual usleep yarandom hsv colors logo minixpm font-retry xft textclient grabclient utf8wc xmu erase aligned_malloc thread_util pow2 xshm xftwrap"; o=(); for u in $U; do [ ! -e ../utils/$u.c ] || o+=(../utils/$u.c); done
${CC:-cc} -std=gnu99 -O2 -s -ffunction-sections -fdata-sections -Wl,--gc-sections -DHAVE_CONFIG_H -DSTANDALONE -I.. -I. -I../utils ${CFLAGS:-$(pkg-config --cflags gdk-pixbuf-2.0 gio-2.0)} -o "$O" xmatrix.c screenhack.c fps.c ximage-loader.c "${o[@]}" ${LIBS:-$(pkg-config --libs gdk-pixbuf-2.0 gio-2.0)} -lXt -lX11 -lXext -lm
echo "xmatrix: $(stat -c %s "$O") bytes"
