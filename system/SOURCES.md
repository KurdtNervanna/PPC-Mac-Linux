# What is on this disc, and where its source code is

This system is free software. It is put together from the parts below; each keeps its own licence. The licence of every Debian package is on the disc, in `/usr/share/doc/PACKAGE/copyright`.

| Part | On the disc | Source code |
|---|---|---|
| Programs and libraries: Debian's PowerPC edition, dated copy 20261223T123046Z, unchanged but for Mesa and the screen drivers below | `linux/system.sfs` | https://snapshot.debian.org/archive/debian/20261223T123046Z/ and, for the few made only for this edition, https://snapshot.debian.org/archive/debian-ports/20261223T123046Z/ |
| Kernel for a G5: Linux 7.3.9 with patches | `boot/g5` | https://cdn.kernel.org/pub/linux/kernel/v7.x/linux-7.3.9.tar.xz, with the patches and settings in `kernel/` of this project and those of G4 Linux |
| Kernel for a G4, GRUB, busybox: from G4 Linux 27, unchanged | `boot/g4`, `boot/grub` | https://github.com/G4-Linux/G4-Linux |
| Screen drivers for Radeon, GeForce and plain screens (xf86-video-ati, -nouveau, -fbdev, MIT licence): from G4 Linux 27, unchanged | in `linux/system.sfs` | https://github.com/G4-Linux/G4-Linux, folder `forge/portage` |
| 3D drivers for the GeForce FX to 7 and the Radeon 9500 on (MIT licence): Mesa 26.3.3 with patches by G4 Linux, in the place of Debian's files | in `linux/system.sfs`: `libgallium-26.3.3-1.so`, `libGLX_mesa.so.0`, `libEGL_mesa.so.0`, `libgbm.so.1`, `dri_gbm.so` | https://archive.mesa3d.org/mesa-26.3.3.tar.xz, https://github.com/G4-Linux/G4-Linux, folder `forge/portage`, and `graphics/mesa.sh` of this project |
| 3D drivers for the GeForce2 to GeForce4 and the Radeon 7000 to 9200 (MIT licence): Mesa 21.3.9 "Amber" with patches by Gentoo, G4 Linux and this project | in `linux/system.sfs`: `nouveau_vieux_dri.so`, `radeon_dri.so`, `r200_dri.so`, `libGLX_amber.so.0`, `libglapi_amber.so.0` | https://archive.mesa3d.org/older-versions/21.x/mesa-21.3.9.tar.xz, https://github.com/G4-Linux/G4-Linux, folder `forge/portage`, https://gitweb.gentoo.org/repo/gentoo.git/tree/media-libs/mesa-amber/files, and `graphics/` of this project |
| Start-up pictures, desktop styles, Appearance, installer, self-test and the scripts that build the disc | in `linux/system.sfs` | https://github.com/KurdtNervanna/PPC-Mac-Linux |
| Mac style's theme | in `linux/system.sfs` | https://github.com/G4-Linux/G4-Linux |
| Icons and theme by Vince Liuice (GPL-3.0) | in `linux/system.sfs` | https://github.com/vinceliuice/WhiteSur-icon-theme, https://github.com/vinceliuice/Fluent-icon-theme, https://github.com/vinceliuice/Fluent-gtk-theme |
| Firmware for ATI Radeon chips and USB Wi-Fi adapters | in `linux/system.sfs` | programs for those chips, not free software for the most part, passed on under the licences in `/usr/share/doc/ppc-mac-linux/firmware-licences`. Two are free, with source code: https://github.com/chunkeey/carl9170fw (GPL-2.0) and https://github.com/qca/open-ath9k-htc-firmware |

If one of these places no longer has a source, ask in an issue at https://github.com/KurdtNervanna/PPC-Mac-Linux, and it will be provided, for three years after the disc's release.

No program comes from Apple. Broadcom's firmware for AirPort Extreme cards is not on the disc, because it isn't free: `sudo apt install firmware-b43-installer` fetches it, over a network cable.
