#!/bin/bash
# In the container: test kernels that show two faults of a real G5 in QEMU, "before" without and "after" with our patches (kernel/patches):
# kout-before/vmlinux, kout-after/vmlinux. Both have a stand-in speed driver, as QEMU has no G5's. The next kernel.sh starts from clean sources.
set -eo pipefail
G=/w/ppc/g5l; S=$G/linux-7.3.9; O=$G/kobj; export CCACHE_DIR=$G/ccache KBUILD_BUILD_USER=g5linux KBUILD_BUILD_HOST=project0G; cd $G
echo test > $S/.patched	# whatever happens next, kernel.sh unpacks the sources again
cp proj/kernel/test/fake-cpufreq.c $S/drivers/cpufreq/; grep -q fake-cpufreq $S/drivers/cpufreq/Makefile || echo 'obj-y += fake-cpufreq.o' >> $S/drivers/cpufreq/Makefile
one() { t=$(date +%s); make -C $S O=$O ARCH=powerpc CROSS_COMPILE=powerpc-linux-gnu- CC="ccache powerpc-linux-gnu-gcc" -j${JOBS:-4} vmlinux 2>&1 | { grep -E 'error|warning: |\*\*\*' || true; } | head -20; mkdir -p kout-$1; powerpc-linux-gnu-strip -o kout-$1/vmlinux $O/vmlinux; echo "$1: $(($(date +%s) - t)) s"; }
w=${1:-both}
if [ $w != after ]; then grep -q late_initcall $S/drivers/macintosh/windfarm_cpufreq_clamp.c && { echo "already patched"; exit 1; }; one before; fi
if [ $w != before ]; then for p in proj/kernel/patches/*.patch; do patch -d $S -p1 -s --no-backup-if-mismatch < $p; echo "applied $(basename $p)"; done; one after; fi; echo FAULTS_OK
