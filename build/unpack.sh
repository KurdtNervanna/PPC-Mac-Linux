#!/bin/bash
# In the container: G4 Linux's disc unpacked (iso/) its system image (sys/) and its start-up image (ird/), for reading only: the G5 disc keeps the image as it is.
set -euo pipefail
cd /w/ppc/g5l; [ -d iso ] || { xorriso -osirrox on -indev dl/g4linux-2027.iso -extract / iso.new > /dev/null 2>&1; chmod -R u+w iso.new; mv iso.new iso; }
[ -d sys ] || { unsquashfs -q -n -no-xattrs -d sys.new iso/g4linux/root.sfs > unsquash.log 2>&1 || tail -3 unsquash.log; mv sys.new sys; }
[ -d ird ] || { mkdir ird.new; (cd ird.new && xz -dc ../iso/boot/initramfs.xz | cpio -idm --quiet); mv ird.new ird; }	# and its start-up image
ls iso sys ird; du -sh sys; echo UNPACK_OK
