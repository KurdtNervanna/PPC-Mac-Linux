#!/bin/bash
# In the container of build/: files for USB adapters that both kernels have a driver for and that G4 Linux's disc lacks. All of them may be passed on: from linux-firmware,
# unchanged, under the licences in firmware-licences (WHENCE there says which is whose). What may not be passed on, Broadcom's program for AirPort Extreme, isn't here:
# root/usr/libexec/ppc/files fetches it on the Mac itself, if its owner wants it. Leaves firmware/ for system/disc.sh
#	rtlwifi/	Wi-Fi: Realtek 8192CU, 8192FU, 8710BU, 8723AU
#	rtl_bt/		Bluetooth: Realtek. Newer adapters don't even start without theirs
#	keyspan*/	serial ports: Keyspan, which many Macs had after Apple left the serial port out
#	kaweth/		network: adapters with the KL5KUSB101
set -euo pipefail; T=20261224; G=/w/ppc/g5l; C=$G/linux-firmware; O=$G/firmware; D="rtlwifi rtl_bt keyspan keyspan_pda kaweth"
[ -d $C/.git ] || { rm -rf "${C:?}"; git clone -q --depth 1 --filter=blob:none --sparse -b $T https://gitlab.com/kernel-firmware/linux-firmware.git $C; }; cd $C; [ "$(git describe --tags)" = $T ]; git sparse-checkout set $D
want() { for k in $G/k4/modules $G/kout/modules; do find $k -name '*.ko' \( -path '*/wireless/*' -o -path '*/bluetooth/*' -o -path '*/usb/*' \) -exec strings -a {} + | sed -n 's/^firmware=//p'; done | sort -u | grep -E "^(${D// /|})/"; }
n=0; for f in $(want); do [ ! -e $G/sys/usr/lib/firmware/$f ] || continue
	s=$f; [ -e $s ] || s=$(sed -n "s|^Link: $f -> ||p" WHENCE); [ -n "$s" ] || { echo "not in linux-firmware: $f"; continue; }; [ -e "$s" ] || s=$(dirname $f)/$s
	install -D -m 644 "$s" $O/$f; n=$((n + 1)); done
[ $n -ge 60 ]; for f in $(cd $O && ls -d ${D}); do grep -q "^File: $f/" $G/proj/system/firmware-licences/WHENCE || { echo "WRONG: firmware-licences/WHENCE says nothing about $f"; exit 1; }; done
echo "$n files, $(cd $O && du -ch $D | tail -n 1 | cut -f1)"; echo FIRMWARE_OK
