#!/bin/bash
# run.sh: started in place of the system's own first program; what it says goes to the serial line. WHAT (from the kernel's line): meas, casm, films
export PATH=/usr/sbin:/usr/bin:/sbin:/bin HOME=/tmp; mount -t proc p /proc 2>/dev/null; mount -t sysfs s /sys 2>/dev/null; mount -t tmpfs t /tmp; mount -t devtmpfs d /dev 2>/dev/null; cd /t; L=/usr/lib/powerpc-linux-gnu
exec > /dev/ttyS0 2>&1; echo "START $WHAT $(uname -m) $(grep -m1 '^cpu' /proc/cpuinfo) $(cat /etc/ppc-version 2>/dev/null)"
u() { local TIMEFORMAT=%U; { time "$@" > /dev/null 2> /tmp/err; } 2>&1; }	# seconds of work; with -icount shift=0 thousands of millions of instructions
one() { local lib=$1 flags=$2 f=$3; LD_LIBRARY_PATH=$lib u ./ffmpeg -hide_banner -loglevel error $flags -threads 1 -i $f $4 -f null -; }
exec > /dev/ttyS0 2>&1
case $WHAT in
meas) for f in ${FILMS:-dvd.mpg mpeg4.avi h264.mkv vp8.webm vp9.webm hevc.mkv h264-720.mkv aac.m4a mp3.mp3 opus.opus}; do n=1; case $f in *.m4a|*.mp3|*.opus) s="-t 0.02";; *) s="-frames:v 1";; esac
	one $L "" $f "$s" > /dev/null; one /t/new "" $f "$s" > /dev/null	# (into memory first)
	echo "M $f start $(one $L "" $f "$s") $(one /t/new "" $f "$s") debian $(one $L "" $f) new $(one /t/new "" $f) new-without-AltiVec $(one /t/new "-cpuflags 0" $f)"; done;;
casm) for s in ${SEEDS:-1 42}; do ./checkasm $s > /tmp/c 2>&1; echo "C seed $s: $(tail -n 1 /tmp/c)"; grep -a FAIL /tmp/c | head -20; done;;
films) for f in clips/*; do for x in "-flags bitexact" ""; do a=$(LD_LIBRARY_PATH=$L ./ffmpeg -hide_banner -loglevel error -nostdin -threads 1 $x -i $f -f md5 - 2>&1); b=$(LD_LIBRARY_PATH=/t/new ./ffmpeg -hide_banner -loglevel error -nostdin -threads 1 $x -i $f -f md5 - 2>&1); [ "$a" = "$b" ] && r=same || r=OTHER; echo "F $r $f ${x:-ordinary}"; done; done;;
load) for l in $L /t/new; do echo "T $(LD_LIBRARY_PATH=$l mpv --no-config --version | grep -i "ffmpeg version") $(ls -L $l/libavcodec.so.63 -s | cut -d" " -f1) KB"; for f in h264.mkv vp9.webm dvd.mpg aac.m4a; do rm -rf /tmp/o; mkdir /tmp/o; LD_LIBRARY_PATH=$l mpv --really-quiet --no-config --vo=image --vo-image-format=png --vo-image-outdir=/tmp/o --ao=pcm --ao-pcm-file=/tmp/o/s.wav --sws-allow-zimg=no --frames=10 $f > /tmp/err 2>&1; echo "T $l $f exit $? $(ls /tmp/o | wc -l) files $(cat /tmp/o/*.png 2>/dev/null | md5sum | cut -c1-12) $(head -c 200 /tmp/err)"; done; done;;

play) n=0; for l in $L /t/new; do n=$((n+1)); for f in aac.m4a mp3.mp3 opus.opus h264.mkv; do rm -f /tmp/s.wav; LD_LIBRARY_PATH=$l mpv --no-config --no-video --ao=pcm --ao-pcm-file=/tmp/s.wav $f > /tmp/err 2>&1; echo "T $l $f exit $? $(stat -c %s /tmp/s.wav 2>/dev/null) bytes $(grep -i "error\|fail\|no video\|AO:" /tmp/err | head -2 | tr "\n" " ")"; done; mkdir -p /tmp/p$n; LD_LIBRARY_PATH=$l mpv --really-quiet --no-config --no-audio --vo=image --vo-image-format=png --vo-image-outdir=/tmp/p$n --sws-allow-zimg=no --frames=10 dvd.mpg > /dev/null 2>&1; done
echo "T dvd.mpg, differences that aren't 0, how many and how large, of 10368000: $(LD_LIBRARY_PATH=/t/new /t/ffmpeg -loglevel error -nostdin -i /tmp/p1/%08d.png -i /tmp/p2/%08d.png -lavfi "[0]format=gbrp[a];[1]format=gbrp[b];[a][b]blend=all_mode=difference" -f rawvideo - | tr -d "\000" | od -An -v -tu1 -w1 | sort -n | uniq -c | tr "\n" ";")";;

sound) mpv --no-config --no-video --ao=pcm --ao-pcm-file=/tmp/s.wav -v aac.m4a 2>&1 | grep -i "\[ao" | head -8 | sed "s/^/T /"; for l in $L /t/new; do for f in aac.m4a mp3.mp3 opus.opus; do LD_LIBRARY_PATH=$l mpv --no-config --no-video --ao=null --untimed $f > /tmp/err 2>&1; e=$?; rm -f /tmp/s.wav; LD_LIBRARY_PATH=$l mpv --no-config --no-video --o=/tmp/s.wav --oac=pcm_s16le $f > /tmp/err2 2>&1; echo "T $l $f null: exit $e $(grep "AO:\|Exiting" /tmp/err | tr "\n" " ") file: exit $? $(stat -c %s /tmp/s.wav 2>/dev/null) bytes $(md5sum < /tmp/s.wav | cut -c1-8) $(grep -i "error\|fail" /tmp/err2 | head -2 | tr "\n" " ")"; done; done;;
esac; echo "END $WHAT"; sync; echo o > /proc/sysrq-trigger; sleep 20
