#!/bin/bash
# sws.sh OUT FLAGS SWSFLAGS: turns one film's pictures into every form a screen takes, at the same size, larger and smaller. As raw pictures in sws/OUT; in project0G
V=/w/ppc/g5l/video; N=/w/ppc/g5l/nsys; o=$V/sws/$1; mkdir -p $o; f=$2; s=$3; l=/usr/lib/powerpc-linux-gnu; D=${D:-bgr0 0rgb rgb24 rgb565be bgra uyvy422 yuyv422 yuv420p gbrp}
one() { set -f; m=; IFS=: read -r src w h <<< "$1"; g="[0:v]scale=flags=neighbor,format=$src,split=9"; for d in $D; do g+="[a$d]"; m+=" -map [z$d] -frames:v 2 -f rawvideo $o/$src-$d-$w-$h"; done; for d in $D; do g+=";[a$d]scale=$w:$h:flags=$s,format=$d[z$d]"; done
	timeout 80 qemu-ppc-static -cpu ${CPU:-7447a} -L $N -E LD_LIBRARY_PATH=$V/out$l:$l $V/out/usr/bin/ffmpeg -hide_banner -loglevel error -nostdin -y $f -threads 1 -filter_complex_threads 1 -i $V/clips/${CLIP:-m2.mpg} -filter_complex "$g" $m 2> $o/err.$src-$w-$h || echo "NO $1 $(head -1 $o/err.$src-$w-$h)"; }
export V N o f s l D; export -f one
for src in yuv420p yuv422p nv12 uyvy422 yuyv422 yuv420p10be yuv420p10le; do for z in 352:288 640:480 1024:768 318:178 200:120; do echo $src:$z; done; done | xargs -P ${PAR:-4} -I{} bash -c 'one {}'
