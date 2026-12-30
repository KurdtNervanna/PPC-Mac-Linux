#!/bin/bash
# fate.sh BUILD OUT CPUFLAGS [JOBS]: FFmpeg's own tests, those that need no downloaded films, against its own reference results; in a container with Debian, on an emulated G4
B=$1; O=/g/video/fate/$2; f=$3; J=${4:-5}; mkdir -p $O; cd $B; l=$(for x in avcodec avdevice avfilter avformat avutil swscale swresample; do printf '%s/lib%s:' $B $x; done)
make -s fate-list > $O/list 2> /dev/null; grep -v "^fate-source$" $O/list > $O/run
T="qemu-ppc -cpu 7447a -L /g/nsys -E LD_LIBRARY_PATH=$l/usr/lib/powerpc-linux-gnu"
make -k -j $J $(cat $O/run) TARGET_EXEC="$T" CPUFLAGS="$f" THREADS=1 > $O/log 2>&1; echo "exit $?" >> $O/log
echo "$(grep -c '^TEST' $O/log) tests run, $(grep -c 'Error [0-9]* *$\|Error 1$' $O/log) wrong"; grep "^make.*\*\*\*.*fate-" $O/log | sed 's/.*fate-/fate-/; s/\].*//' | sort > $O/wrong; wc -l < $O/wrong
