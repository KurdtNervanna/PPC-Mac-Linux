#!/bin/bash
# dec.sh WHICH FLAGS OUT [CLIP...]: every clip's pictures and sound as checksums. WHICH deb|new (whose libraries; the program is the new build's); FLAGS "" or "-cpuflags 0" or "-flags bitexact"; in project0G
V=/w/ppc/g5l/video; N=/w/ppc/g5l/nsys; w=$1; f=$2; o=$V/dec/$3; n=$3; shift 3; mkdir -p $o; cd $V/clips; l=/usr/lib/powerpc-linux-gnu; [ $w = new ] && L=$V/out$l:$l || L=$l; g=
one() { local c=$1; timeout ${LIM:-100} qemu-ppc-static -cpu ${CPU:-7447a} -L $N -E LD_LIBRARY_PATH=$L $V/out/usr/bin/ffmpeg -hide_banner -loglevel error -nostdin -threads 1 $g $f -i $c -fps_mode passthrough -f framemd5 - 2> $o/$c.err | grep -v '^#' > $o/$c.md5; [ -s $o/$c.md5 ] || echo "NO $c: $(head -2 $o/$c.err)"; }
case "$f" in -cpuflags*) g=$f; f=;; esac; export g f o N V L; export -f one; { [ $# -gt 0 ] && printf '%s\n' "$@" || ls; } | xargs -P ${PAR:-4} -I{} bash -c 'one {}'; echo "$w $n: $(find $o -name '*.md5' -size +0 | wc -l) clips"
