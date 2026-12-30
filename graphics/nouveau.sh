#!/bin/bash
# In the container of build/: nouveau's screen driver (nouveau_drv.so, for the GeForces) from the source and with the patches that G4 Linux 27 has, and the four in patches-x/:
# without them, video through the card has wrong colours on a big-endian Mac, and scaled, turned and small 16-bit pictures are drawn wrong (graphics/README.md)
#	nouveau.sh	needs sys/ and g4src/ (build/fetch.sh); leaves nouveau/root, which system/disc.sh puts into the disc's system
set -eo pipefail; H=$(cd "$(dirname "$0")" && pwd); G=/w/ppc/g5l; S=$G/sys; A=$G/nouveau; X=powerpc-linux-gnu; V=1.0.18; mkdir -p $A; cd $A; n=xf86-video-nouveau
[ -s $n-$V.tar.xz ] || { curl -fsSL -m 120 -o n.part https://www.x.org/releases/individual/driver/$n-$V.tar.xz && mv n.part $n-$V.tar.xz; }
echo "$(sed -n "s/^DIST $n-$V.tar.xz .*SHA512 //p" $G/g4src/overlay/x11-drivers/$n/Manifest)  $n-$V.tar.xz" | sha512sum -c
rm -rf src root; mkdir src; tar -C src --strip-components=1 -xf $n-$V.tar.xz; cd src; export PKG_CONFIG_SYSROOT_DIR=$S PKG_CONFIG_LIBDIR=$S/usr/lib/pkgconfig:$S/usr/share/pkgconfig
for p in $G/g4src/forge/portage/patches/x11-drivers/$n/*.patch $H/patches-x/*.patch; do patch -p1 -s -F0 --no-backup-if-mismatch < $p || { echo "doesn't fit: $p"; exit 1; }; done
./configure --host=$X --prefix=/usr --disable-static CC="$X-gcc --sysroot=$S" CFLAGS="-O2 -mcpu=7450 -maltivec -mabi=altivec -D_FILE_OFFSET_BITS=64 -D_TIME_BITS=64" LDFLAGS="-Wl,--as-needed -Wl,-z,lazy -Wl,--allow-shlib-undefined" > ../setup.log 2>&1 || { tail -5 ../setup.log; exit 1; }
make -j${JOBS:-6} > ../build.log 2>&1 || { grep -m5 -i "error" ../build.log; exit 1; }
D=root/usr/lib/xorg/modules/drivers; mkdir -p ../$D; $X-strip -o ../$D/nouveau_drv.so src/.libs/nouveau_drv.so; chmod 644 ../$D/nouveau_drv.so; ls -l ../$D/nouveau_drv.so; echo NOUVEAU_OK
