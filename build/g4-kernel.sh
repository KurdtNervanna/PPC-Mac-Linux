#!/bin/bash
# In the container: the G4's kernel and modules, ready-made by G4 Linux. Newer than the one on its disc 27 (r6), which let a GeForce damage pictures in its own memory.
# Checked against G4 Linux's key, as the disc is (build/fetch.sh). Result: g5l/k4/{vmlinux,modules,config,release}, like kout/ for a G5.
# For a newer one change R, U and SUM: R and U as in the "Packages" list of G4 Linux's newest release, SUM the file's SHA-256
set -euo pipefail; cd /w/ppc/g5l; mkdir -p dl
R=7.3.9-r17 U=packages-2027-u22 SUM=651b7fd6380940f3a1779832cac589d8cb3ebd4023d43772d72f611feb32ac9a
FPR=791FFE9BCB8C8890542AA3528A4FBFA962F6DEBC	# from G4 Linux's README
N=g4linux-kernel-$R-1; F=dl/sys-kernel--g4linux-kernel--$N.gpkg.tar
[ -s $F ] || { curl -fsSL --retry 3 --max-time 600 -o $F.part https://github.com/G4-Linux/G4-Linux/releases/download/$U/${F#dl/}; mv $F.part $F; }
echo "$SUM  $F" | sha256sum -c
T=$(mktemp -d); trap 'rm -rf "${T:?}"' EXIT; mkdir -m 700 $T/key; tar -C $T -xf $F; I=$T/$N
gpg --homedir $T/key -q --import g4src/branding/system/g4linux-release.asc 2> /dev/null
gpg --homedir $T/key --status-fd 1 --verify $I/image.tar.zst.sig $I/image.tar.zst 2> /dev/null | grep "VALIDSIG $FPR " || { echo "not signed with G4 Linux's key"; exit 1; }
mkdir $T/x; zstd -dc $I/image.tar.zst | tar -x --no-same-owner -C $T/x; X=$T/x/image; r=$(ls $X/usr/lib/modules); [ -s $X/boot/vmlinux-$r ]
rm -rf k4.new; mkdir -p k4.new/modules/lib/modules; cp $X/boot/vmlinux-$r k4.new/vmlinux; cp $X/boot/config-$r k4.new/config; cp -r $X/usr/lib/modules/$r k4.new/modules/lib/modules/; rm -f k4.new/modules/lib/modules/$r/{build,source}
echo $r > k4.new/release; rm -rf k4; mv k4.new k4; ls -l k4; echo "$r: $(find k4/modules -name '*.ko' | wc -l) modules"; echo G4_KERNEL_OK
