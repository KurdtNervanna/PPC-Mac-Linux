#!/bin/bash
# In the container of build/: the 3D drivers that today's Mesa no longer has, from Mesa 21.3.9 "Amber": nouveau_vieux for the GeForce2 to GeForce4 (NV10 to NV28),
# with G4 Linux's byte-order repair and the four in patches/; r100 and r200 for the Radeon 7000 to 9200, with G4 Linux's repair of their triangles. And Amber's own
# GLX library, which stands beside today's Mesa (mesa.sh) through libglvnd.
#	amber.sh	needs sys/ and g4src/ (G4 Linux 27's disc and sources, build/fetch.sh); leaves amber/root, which system/disc.sh puts into the disc's system
# Besides build/tools.sh: ninja, bison, flex, and in py/ Meson 1.10.1, Mako 1.3.10 and MarkupSafe 3.0.3, unpacked from PyPI.
set -eo pipefail; H=$(cd "$(dirname "$0")" && pwd); G=/w/ppc/g5l; S=$G/sys; A=$G/amber; PY=${PY:-$A/py}; X=powerpc-linux-gnu; V=21.3.9; mkdir -p $A; cd $A
[ -s mesa-$V.tar.xz ] || { curl -fsSL -m 300 -o mesa.part https://archive.mesa3d.org/older-versions/21.x/mesa-$V.tar.xz && mv mesa.part mesa-$V.tar.xz; }
echo "$(sed -n "s/^DIST mesa-$V.tar.xz .*SHA512 //p" $S/var/db/repos/gentoo/media-libs/mesa-amber/Manifest)  mesa-$V.tar.xz" | sha512sum -c
rm -rf src obj root shim; mkdir -p src shim/distutils; tar -C src --strip-components=1 -xf mesa-$V.tar.xz
E=$S/var/db/repos/gentoo/media-libs/mesa-amber/files; Q=$G/g4src/forge/portage	# Gentoo's patches for today's compiler and C library, G4 Linux's, ours
for p in $E/mesa-amber-i915c.patch $E/mesa-amber-$V-{gcc-15,libnames,glibc-2.43}.patch $Q/patches/media-libs/mesa-amber/*.patch $Q/to-test/media-libs/mesa-amber/{0001-nouveau-vieux-big-endian,0002-radeon-big-endian-indices}.patch $H/patches/*.patch; do
  patch -d src -p1 -s -F0 --no-backup-if-mismatch < $p || { echo "doesn't fit: $p"; exit 1; }; done
: > shim/distutils/__init__.py	# Python 3.12 dropped what Mesa 21 asks Mako's version with
printf 'class StrictVersion(tuple):\n    def __new__(c, s): return tuple.__new__(c, (int(x) for x in s.split(".")))\nLooseVersion = StrictVersion\n' > shim/distutils/version.py
export PYTHONPATH=$PY/mako-1.3.10:$PY/markupsafe-3.0.3/src:$A/shim PYTHONDONTWRITEBYTECODE=1
F="'--sysroot=$S', '-mcpu=7450', '-maltivec', '-mabi=altivec', '-D_FILE_OFFSET_BITS=64', '-D_TIME_BITS=64'"; L="'--sysroot=$S', '-Wl,--as-needed', '-Wl,--allow-shlib-undefined'"	# (what a 7450 can, every G4 and G5 can)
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
python3 $PY/meson-1.10.1/meson.py setup obj src --cross-file cross.txt --prefix=/usr --libdir=lib/powerpc-linux-gnu --buildtype=release -Dc_args=-O2 -Db_ndebug=true -Damber=true -Dplatforms=x11 -Dglx=dri -Dglvnd=true -Degl=disabled -Dgbm=disabled \
  -Dshared-glapi=enabled -Dgles1=disabled -Dgles2=disabled -Dosmesa=false -Dllvm=disabled -Dzstd=enabled -Dvalgrind=disabled -Dlibunwind=disabled -Ddri-drivers=nouveau,r100,r200 -Dgallium-drivers= -Dvulkan-drivers= > setup.log 2>&1 || { tail -25 setup.log; exit 1; }
ninja -C obj -j${JOBS:-6} > build.log 2>&1 || { grep -m6 -A8 "error:\|FAILED\|rror " build.log; exit 1; }
DESTDIR=$A/all python3 $PY/meson-1.10.1/meson.py install -C obj --no-rebuild > install.log 2>&1 || { tail -5 install.log; exit 1; }
mkdir -p root/$D/dri; for f in libGLX_amber.so.0 libglapi_amber.so.0 dri/{nouveau_vieux,radeon,r200}_dri.so; do $X-strip -o root/$D/$f all/$D/$f; chmod 644 root/$D/$f; done; rm -rf all
for f in $(find root -type f); do echo "$f $(stat -c %s $f): $($X-readelf -d $f | sed -n 's/.*NEEDED.*\[\(.*\)\]/\1/p' | tr '\n' ' ')"; done; echo AMBER_OK
