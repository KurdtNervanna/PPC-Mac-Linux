#!/bin/bash
# casm.sh CPU SEED...: every AltiVec routine against the C one, with random data; the seeds side by side. In project0G
V=/w/ppc/g5l/video; N=/w/ppc/g5l/nsys; c=$1; shift; mkdir -p $V/casm; j=()
for s; do timeout ${LIM:-95} qemu-ppc-static -cpu $c -L $N $V/build/tests/checkasm/checkasm $s > $V/casm/$c-$s 2>&1 & j+=($!); done; for p in "${j[@]}"; do wait $p; r="$r $?"; done; echo "$c exits:$r"
for s; do echo "$c seed $s: $(tail -1 $V/casm/$c-$s)"; grep -E "FAILED|failed|Illegal|fault" $V/casm/$c-$s | grep -v "of [0-9]* tests" | sed 's/ \[.*//' | sort | uniq -c | head -20; done
