#!/bin/bash
# In the container, once: the tools the G5 disc needs besides the PowerPC project's.
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq; apt-get install -y -qq --no-install-recommends squashfs-tools xorriso grub-common ccache cpio xz-utils gpgv file hfsprogs hfsutils mtools binutils-powerpc-linux-gnu qemu-user-static python3-pil gcc pkg-config libfreetype-dev > /dev/null
for t in unsquashfs mksquashfs xorriso grub-mkrescue ccache cpio powerpc-linux-gnu-objdump qemu-ppc64-static; do command -v $t; done; echo TOOLS_OK
