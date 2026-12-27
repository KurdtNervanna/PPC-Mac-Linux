#!/bin/bash
# In the container, after kernel.sh: kout-heat/vmlinux, the G5's kernel with a simulated iMac G5 in it (kernel/test/fake-imac.c, fake-cpufreq.c), to try the
# fan control and system/cooling.c in QEMU on a Mac that calls itself PowerMac8,2. The sources are as before afterwards; the next kernel.sh links anew.
set -eo pipefail
G=/w/ppc/g5l; S=$G/linux-7.3.9; O=$G/kobj; export CCACHE_DIR=$G/ccache KBUILD_BUILD_USER=g5linux KBUILD_BUILD_HOST=project0G; cd $G; t=$(date +%s)
M="drivers/cpufreq/Makefile drivers/macintosh/Makefile"; for f in $M; do cp -p $S/$f $S/$f.heat; done
back() { for f in $M; do [ ! -e $S/$f.heat ] || mv $S/$f.heat $S/$f; done; rm -f $S/drivers/cpufreq/fake-cpufreq.c $S/drivers/macintosh/fake-imac.c; }; trap back EXIT
cp proj/kernel/test/fake-cpufreq.c $S/drivers/cpufreq/; cp proj/kernel/test/fake-imac.c $S/drivers/macintosh/
echo 'obj-y += fake-cpufreq.o' >> $S/drivers/cpufreq/Makefile; printf 'obj-y += fake-imac.o\nCFLAGS_windfarm_pm81.o += -Dsmu_get_sdb_partition=fake_sdb\n' >> $S/drivers/macintosh/Makefile
make -C $S O=$O ARCH=powerpc CROSS_COMPILE=powerpc-linux-gnu- CC="ccache powerpc-linux-gnu-gcc" -j${JOBS:-7} vmlinux 2>&1 | { grep -E 'error|warning: |\*\*\*|undefined' || true; } | head -20
mkdir -p kout-heat; powerpc-linux-gnu-strip -o kout-heat/vmlinux $O/vmlinux; grep -c "fake-imac" kout-heat/vmlinux; echo "HEAT_OK $(($(date +%s) - t)) s"
