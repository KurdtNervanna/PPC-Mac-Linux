#!/bin/bash
# In the container: the G5's 64-bit kernel and modules, from the same Linux as G4 Linux 27, with those of its patches that aren't for
# 32-bit PowerPC or for the G4 laptops' sleep. Result: g5l/kout/{vmlinux,modules,config,release}. Safe to run again: only changes are built.
# ARGS=config: stop after the configuration
set -eo pipefail
G=/w/ppc/g5l; P=$G/proj/kernel; S=$G/linux-7.3.9; O=$G/kobj; H=$G/g4src/kernel; cd $G
SKIP="0001 0012 0030 0031 0032 0033 0034 0035 0040 0041 0042 0043 0050 0060 0062"
want=$( (cat $H/patches/linux/*.patch $P/patches/*.patch 2>/dev/null; echo $SKIP) | sha256sum)
if [ "$want" != "$(cat $S/.patched 2>/dev/null)" ]; then
  rm -rf $S; tar -xf dl/linux-7.3.9.tar.xz
  for p in $H/patches/linux/*.patch $P/patches/*.patch; do [ -f $p ] || continue; n=$(basename $p); case " $SKIP " in *" ${n%%-*} "*) echo "left out: $n"; continue;; esac
    patch -d $S -p1 -s --no-backup-if-mismatch < $p && echo "applied:  $n"; done
  echo "$want" > $S/.patched
fi
export CCACHE_DIR=$G/ccache CCACHE_MAXSIZE=6G KBUILD_BUILD_USER=g5linux KBUILD_BUILD_HOST=project0G
mkdir -p $O; M="make -C $S O=$O ARCH=powerpc CROSS_COMPILE=powerpc-linux-gnu-"
F=$(ls $H/config/*.config | grep -v 10-lowmem)
$M -s g5_defconfig; $S/scripts/kconfig/merge_config.sh -m -O $O $O/.config $F $P/config/*.config > $O/merge.log
$M -s olddefconfig
echo "== asked for by the G5 settings, but not there:"
while read -r l; do case $l in CONFIG_*=*) grep -qxF "$l" $O/.config || echo "  $l -> $(grep -E "^(# )?${l%%=*}[ =]" $O/.config)";; "# CONFIG_"*) n=${l#\# }; ! grep -q "^${n%% *}=" $O/.config || echo "  ${n%% *} still on";; esac; done < $P/config/99-g5.config
echo "== of G4 Linux's settings, not there:"; for f in $F; do grep -hE '^CONFIG_' $f; done | while read -r l; do n=${l%%=*}; grep -q "$n[ =]" $P/config/99-g5.config || grep -qxF "$l" $O/.config || echo "  $l"; done | tr '\n' ' '; echo
grep -c '=m$' $O/.config | sed 's/$/ modules/'; [ "$1" != config ] || exit 0
# the kernel first: it can be tried (boot.py direct) while the modules are still being compiled
for w in vmlinux modules; do t=$(date +%s); $M CC="ccache powerpc-linux-gnu-gcc" -j${JOBS:-7} $w 2>&1 | { grep -vE '^  [A-Z]|^make\[|^make: (Entering|Leaving)|^$' || true; } | tail -30; echo "$w built in $(($(date +%s) - t)) s"; done
r=$($M -s kernelrelease); rm -rf kout.new; mkdir kout.new; powerpc-linux-gnu-strip -o kout.new/vmlinux $O/vmlinux; cp $O/.config kout.new/config; cp $O/System.map kout.new/; echo $r > kout.new/release
$M -s modules_install INSTALL_MOD_PATH=$G/kout.new/modules INSTALL_MOD_STRIP=1; rm -f kout.new/modules/lib/modules/$r/{build,source}
rm -rf kout; mv kout.new kout; ls -l kout; du -sh kout/modules; echo KERNEL_OK
