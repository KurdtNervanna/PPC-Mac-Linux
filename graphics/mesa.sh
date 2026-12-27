#!/bin/bash
# In the container of build/: today's Mesa for the chips that it still knows: GeForce FX to 7 (nv30), Radeon 9500 to X1900 (r300) and later Radeons (r600), and
# drawing by the processor (softpipe). It is Debian's version, 26.3.3, with G4 Linux's four repairs for the GeForce FX on a PowerPC, and without LLVM, whose code
# generator ends every 3D program on 32-bit PowerPC. It takes the place of Debian's files, which have the same names.
#	mesa.sh		needs sys/ and g4src/ (G4 Linux 27's disc and sources, build/fetch.sh) and what amber.sh has unpacked in py/; leaves mesa/root for system/disc.sh
set -eo pipefail; G=/w/ppc/g5l; S=$G/sys; A=$G/mesa; PY=${PY:-$G/amber/py}; X=powerpc-linux-gnu; V=26.3.3; mkdir -p $A; cd $A
[ -s mesa-$V.tar.xz ] || { curl -fsSL -m 300 -o mesa.part https://archive.mesa3d.org/mesa-$V.tar.xz && mv mesa.part mesa-$V.tar.xz; }
echo "36d5dd6f96244ceb3ab27e93cd20da63c8c57800151d032955d4d7adc81df025  mesa-$V.tar.xz" | sha256sum -c	# (as in Debian's mesa_26.3.3-1.dsc)
rm -rf src obj root shim; mkdir -p src shim/distutils; tar -C src --strip-components=1 -xf mesa-$V.tar.xz; echo $V-1 > src/VERSION	# (the library's name has Debian's number in it)
for p in $G/g4src/forge/portage/patches/media-libs/mesa/*.patch; do patch -d src -p1 -s -F0 --no-backup-if-mismatch < $p || { echo "doesn't fit: $p"; exit 1; }; done
sed -i '0,/^#include/s//#include <limits>\n&/' src/src/gallium/drivers/r600/sfn/sfn_valuefactory.cpp	# (newer compilers' libraries bring it along, this one's doesn't)
: > shim/distutils/__init__.py	# Python 3.12 dropped what Mesa asks Mako's version with
printf 'class StrictVersion(tuple):\n    def __new__(c, s): return tuple.__new__(c, (int(x) for x in s.split(".")))\nLooseVersion = StrictVersion\n' > shim/distutils/version.py
export PYTHONPATH=$PY/mako-1.3.10:$PY/markupsafe-3.0.3/src:$A/shim PYTHONDONTWRITEBYTECODE=1
F="'--sysroot=$S', '-mcpu=7400', '-mtune=7450', '-maltivec', '-mabi=altivec', '-D_FILE_OFFSET_BITS=64', '-D_TIME_BITS=64'"; L="'--sysroot=$S', '-Wl,--as-needed', '-Wl,--allow-shlib-undefined'"
cat > cross.txt <<C
[binaries]
c = '$X-gcc'
cpp = '$X-g++'
ar = '$X-ar'
strip = '$X-strip'
pkg-config = 'pkg-config'
[built-in options]
c_args = [$F]
cpp_args = [$F]
c_link_args = [$L]
cpp_link_args = [$L]
[properties]
sys_root = '$S'
pkg_config_libdir = '$S/usr/lib/pkgconfig:$S/usr/share/pkgconfig'
needs_exe_wrapper = true
[host_machine]
system = 'linux'
cpu_family = 'ppc'
cpu = 'ppc'
endian = 'big'
C
D=usr/lib/powerpc-linux-gnu
python3 $PY/meson-1.10.1/meson.py setup obj src --cross-file cross.txt --prefix=/usr --libdir=lib/powerpc-linux-gnu --buildtype=release -Dc_args=-O2 -Dcpp_args=-O2 -Db_ndebug=true -Dplatforms=x11 -Dglx=dri -Dglvnd=enabled -Degl=enabled -Dgbm=enabled \
  -Dgles1=disabled -Dgles2=enabled -Dllvm=disabled -Dzstd=enabled -Dvalgrind=disabled -Dlibunwind=disabled -Dlmsensors=disabled -Dspirv-tools=disabled -Dgallium-va=disabled -Dgallium-drivers=nouveau,r300,r600,softpipe -Dvulkan-drivers= -Dbuild-tests=false > setup.log 2>&1 || { tail -25 setup.log; exit 1; }
ninja -C obj -j${JOBS:-6} > build.log 2>&1 || { grep -m6 -A8 "error:\|FAILED\|rror " build.log; exit 1; }
DESTDIR=$A/all python3 $PY/meson-1.10.1/meson.py install -C obj --no-rebuild > install.log 2>&1 || { tail -5 install.log; exit 1; }
mkdir -p root/$D/gbm; for f in libgallium-$V-1.so libGLX_mesa.so.0.0.0 libEGL_mesa.so.0.0.0 libgbm.so.1.0.0 gbm/dri_gbm.so; do $X-strip -o root/$D/$f all/$D/$f; chmod 644 root/$D/$f; done; rm -rf all
for f in $(find root -type f); do echo "$f $(stat -c %s $f): $($X-readelf -d $f | sed -n 's/.*NEEDED.*\[\(.*\)\]/\1/p' | tr '\n' ' ')"; done; echo MESA_OK
