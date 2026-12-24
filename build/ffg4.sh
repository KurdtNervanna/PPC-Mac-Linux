#!/bin/bash
# The self-test's FFmpeg checks on an emulated G4, with one thread like the emulated G5: the results g5-selftest compares with
set -e; mkdir -p /w/ppc/g5l/ffg4; cd /w/ppc/g5l/ffg4; S=/w/ppc/g5l/sys; F="qemu-ppc-static -cpu 7447a -L $S $S/usr/bin/ffmpeg -nostdin -v error"
one() { c=$1; p=yuv420p; [ $c != mjpeg ] || p=yuvj420p
  $F -y -f lavfi -i testsrc=d=1:s=320x240:r=12 -c:v $c -pix_fmt $p -threads 1 -flags +bitexact -strict -2 $c.mkv 2> $c.err || { echo "$c: $(tail -1 $c.err)"; return; }
  echo "$c $($F -i $c.mkv -f md5 - 2>&1 | tail -1) $($F -cpuflags 0 -i $c.mkv -f md5 - 2>&1 | tail -1)"; }
for c in mpeg4 mpeg2video mjpeg; do one $c & done; wait; echo FFG4_DONE
