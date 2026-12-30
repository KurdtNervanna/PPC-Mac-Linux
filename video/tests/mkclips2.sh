cd /w/ppc/g5l/video; mkdir -p clips; cd clips; F="ffmpeg -hide_banner -loglevel error -y -nostdin"; N=24
# moving, sharp and noisy at once: every block size, every fraction of a pixel; one size that is no multiple of 16
src() { echo "-f lavfi -i mandelbrot=size=${1}x$2:rate=24:start_scale=0.4:end_scale=0.02:end_pts=60 -f lavfi -i testsrc2=size=${1}x$2:rate=24 -filter_complex [1]rotate=a=t*2:fillcolor=black[r];[0][r]overlay=x='-w/2+t*190':y='h/3*sin(t*3)',noise=alls=6:allf=t,format=$3 -frames:v $N"; }
e() { local o=$1 w=$2 h=$3 p=$4; shift 4; [ -s $o ] || $F $(src $w $h $p) "$@" $o || echo "NO $o"; }
A=(352 288); O=(318 178)
A=(352 288); O=(318 178)
x() { e $1.mkv 352 288 $2 -c:v libx264 -crf 24 "${@:3}"; }
x h4-422i yuv422p -flags +ilme+ildct -x264-params tff=1 & x h4-422c yuv422p -coder 0 & x h4-422a yuv422p -g 1 & x h4-444c yuv444p -coder 0 -x264-params 8x8dct=0 & x h4-gray gray & x h4-lossless yuv420p -qp 0 & x h4-slices yuv420p -x264-params slices=5 & wait
x h4-422t yuv422p10le & x h4-444i yuv444p -flags +ilme+ildct -x264-params tff=1 & x h4-cavlc8 yuv420p -coder 0 -x264-params 8x8dct=1 & x h4-qpoff yuv420p -x264-params chroma-qp-offset=5 & x h4-sub yuv420p -x264-params partitions=all:me=umh:subme=9:ref=6 & wait
y() { e $1.mkv 352 288 $2 -c:v libx265 -crf 26 -x265-params log-level=error$3; }
(y h5-422 yuv422p; y h5-444 yuv444p) & (y h5-422t yuv422p10le; y h5-444t yuv444p10le) & (y h5-lossless yuv420p :lossless=1; y h5-wp yuv420p :weightp=1:weightb=1:rect=1:amp=1:bframes=8) & (y h5-ts yuv420p :tskip=1:sao=1:rd=6; y h5-gray gray) & wait
e v9-422.webm ${A[@]} yuv422p -c:v libvpx-vp9 -b:v 800k & e v9-440.webm ${A[@]} yuv440p -c:v libvpx-vp9 -b:v 800k & e v9-10.webm ${A[@]} yuv420p10le -c:v libvpx-vp9 -b:v 800k & e v9-tiny.webm 130 98 yuv420p -c:v libvpx-vp9 -b:v 200k & e v8-2.webm ${A[@]} yuv420p -c:v libvpx -profile:v 2 -b:v 600k & e v8-3.webm ${O[@]} yuv420p -c:v libvpx -profile:v 3 -b:v 300k & wait
ls | wc -l
