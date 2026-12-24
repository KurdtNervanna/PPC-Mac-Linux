#!/bin/bash
# Quick checks of the G5 disc's own files, without a kernel: seconds.
set -e; G=/w/ppc/g5l; L=$G/proj/live; cd $G; T=$(mktemp -d); trap 'rm -rf $T' EXIT
python3 -I $L/init.py ird/init $T/init; diff ird/init $T/init || true; qemu-ppc-static ird/bin/busybox sh -n $T/init && echo "init: syntax ok"
C="powerpc-linux-gnu-gcc -m32 -mcpu=powerpc -O2 -fno-builtin -Wall -pthread"; $C -o $T/mt $L/memtest.c
Q="qemu-ppc-static -cpu 7447a -L sys"
time $Q $T/mt; $Q $T/mt threads
# the test itself: a clear that is right on a G4 and wrong on a G5 must be caught, and so must a short copy
sed 's/= memset;/= bset;/; s/^static void \*(\*volatile vset)/static void *bset(void *p, int c, size_t n) { unsigned char *q = p; if (c || n < 256) return memset(p, c, n); while ((unsigned)q \& 31) *q++ = 0; size_t k = (unsigned char *)p + n - q; for (; k >= 32; k -= 32, q += 32) memset((void *)((unsigned)q \& ~127u), 0, 128); memset(q, 0, k); return p; }\n&/' $L/memtest.c > $T/bad.c
$C -o $T/bad $T/bad.c; $Q $T/bad && { echo "MISSED the G5's kind of mistake"; exit 1; } || echo "^ caught, as it should be"
for f in ffmpeg openssl qjs xdpyinfo zenity zstd python3 dmesg setsid; do [ -e sys/usr/bin/$f ] || [ -e sys/bin/$f ] || echo "not on the disc: $f"; done
ls -l sys/etc/runlevels/default/g4-help sys/lib | head -3; echo "start-up arguments:"; sed -n 1,25p g4src/kernel/start-arguments.c; echo PRE_OK
