#!/bin/bash
# In the container of build/: the two files that the Radeon X800, X850 (R420_cp.bin) and X1900 (R520_cp.bin) need and that G4 Linux's disc hasn't, as no G4 came with
# such a card. From linux-firmware, unchanged, under its licence (system/firmware-licences/WHENCE: "Driver: radeon"). Leaves firmware/radeon for system/disc.sh
set -eo pipefail; G=/w/ppc/g5l; U=https://gitlab.com/kernel-firmware/linux-firmware/-/raw/main/radeon; mkdir -p $G/firmware/radeon; cd $G/firmware/radeon
for f in R420 R520; do [ -s ${f}_cp.bin ] || { curl -fsSL -m 60 -o part $U/${f}_cp.bin && mv part ${f}_cp.bin; }; done
[ "$(stat -c %s R420_cp.bin R520_cp.bin | tr '\n' ' ')" = "2048 2048 " ]; sha256sum *_cp.bin; echo FIRMWARE_OK
