#!/bin/bash
# In WSL: fetch G4 Linux 27's disc and sources, and the kernel's, into ~/project0G/ppc/g5l/dl, and check each one:
# the disc against G4 Linux's signed list, the kernel against kernel.org's. Safe to run again: whole files are kept.
set -euo pipefail
W=~/project0G/ppc/g5l; mkdir -p $W/dl; cd $W/dl
B=https://github.com/G4-Linux/G4-Linux/releases/download/v2027; K=https://cdn.kernel.org/pub/linux/kernel/v7.x; V=7.3.9
FPR=791FFE9BCB8C8890542AA3528A4FBFA962F6DEBC	# from G4 Linux's README
get() { [ -s "$2" ] || { curl -fsSL --retry 3 --max-time 1000 -o "$2.part" "$1" && mv "$2.part" "$2"; }; }
get $B/SHA256SUMS SHA256SUMS & get $B/SHA256SUMS.sig SHA256SUMS.sig & get $B/g4linux-2027.iso g4linux-2027.iso &
get https://codeload.github.com/G4-Linux/G4-Linux/tar.gz/refs/tags/v2027 g4src.tar.gz &
get $K/linux-$V.tar.xz linux-$V.tar.xz & get $K/sha256sums.asc kernel-sums.asc &
for j in $(jobs -p); do wait $j; done
rm -rf $W/g4src.new; mkdir $W/g4src.new; tar -C $W/g4src.new --strip-components=1 -xzf g4src.tar.gz; rm -rf $W/g4src; mv $W/g4src.new $W/g4src
G=$(mktemp -d); trap 'rm -rf $G' EXIT; chmod 700 $G
gpg --homedir $G -q --import $W/g4src/branding/system/g4linux-release.asc
gpg --homedir $G --with-colons --fingerprint | grep -q "^fpr:.*:$FPR:" || { echo "the key isn't the one the README names"; exit 1; }
gpg --homedir $G --status-fd 1 --verify SHA256SUMS.sig SHA256SUMS 2>/dev/null | grep VALIDSIG
sha256sum -c --ignore-missing SHA256SUMS
grep " linux-$V.tar.xz\$" kernel-sums.asc | sha256sum -c
ls -l; echo FETCH_OK
