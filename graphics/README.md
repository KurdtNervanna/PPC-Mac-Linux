# Graphics: which driver a Mac gets, and 3D

The disc looks at the Mac's graphics chip and chooses by itself, on a G4 and on a G5: the kernel's driver, the screen server's, and the one that draws 3D. **None of it has run on a real Mac yet.** The GeForce2 MX and the Rage 128 were tried in an emulator, which has none of the other chips. For those, only the choice itself was tested.

| Chip | Some of the Macs | 3D driver | How sure is it? |
|---|---|---|---|
| GeForce2 MX | first iMac G4 and eMac, many Power Mac G4s | Mesa Amber, repaired here | 43 of 43 test scenes right, in an emulator |
| GeForce3, GeForce4 | iMac G4 17", first 12" and 17" PowerBooks, Power Mac G4 | the same | not tried |
| GeForce FX 5200 | later 12" PowerBooks, last iMac G4, first iMac G5, Power Mac G5 | today's Mesa with four repairs by G4 Linux | G4 Linux reports it right on a 12" PowerBook, with its own build |
| GeForce 6 and 7 | Power Mac G5 | the same, without repairs for these chips | not tried |
| Radeon 7000 to 9200 | Mac mini, most iBook G4s, some eMacs, PowerBooks and Power Mac G4s | Mesa Amber, with a repair by G4 Linux | not tried, and the repair neither |
| Radeon 9500 to 9800, X600 | later PowerBooks, iBooks and eMacs, iMac G5, Power Mac G5 | today's Mesa | not tried |
| Radeon X800, X850, X1900 | cards for the Power Mac G5 | today's Mesa; the two firmware files they need are on the disc | not tried |
| Rage 128 | first Power Mac G4s, the Cube, first Titanium | none exists any more: the processor draws, slowly | works in an emulator |

**If the screen stays dark or looks wrong,** start again with *safe graphics*, the third entry of the menu. If only windows or programs look wrong, take *without 3D*.

Two things the disc does by itself:

- **The iMac G5 with the light sensor (2005, PowerMac8,2) keeps the simple picture** that its firmware makes, because Linux's Radeon driver has no entry for its built-in screen. The last entry of the G5's menu uses the chip's own driver all the same. If that shows a picture, please [say so](https://github.com/KurdtNervanna/PPC-Mac-Linux/issues).
- **If the screen server can't start with the chosen driver,** it gets the simplest one on the second try. That can't help when a driver loads but shows nothing.

To see what a Mac got, run `sudo dmesg | grep "ppc: graphics"` and `glxinfo -B` in the terminal, or *Test This Mac*. Please put the result in an [issue](https://github.com/KurdtNervanna/PPC-Mac-Linux/issues), good or bad.

## The GeForce2 MX

Mesa, which draws 3D under Linux, dropped the driver for this card in 2022. The last version that has it, Mesa 21.3.9 "Amber", draws wrong colours and textures on a PowerPC Mac.

![glxgears on an emulated G4 with a GeForce2 MX](../shots/geforce2-qemu.png)

43 test scenes, each compared with the same scene drawn by the processor. A scene counts as wrong if more than 1 % of its points differ visibly.

| Driver | Wrong scenes | `glxinfo` |
|---|---|---|
| Mesa Amber, as in G4 Linux 27 | 17 | crashes at its end |
| with G4 Linux's byte-order repair, which its own disc doesn't have yet | 11 | crashes at its end |
| with that and the four patches here, as on this disc | 0 | fine |

| Patch | What was wrong | Which computers |
|---|---|---|
| G4 Linux's `0001-nouveau-vieux-big-endian.patch` | colours given as bytes came out reversed | PowerPC |
| `patches/0001` | a changed material was missed: everything kept the first colour | probably all |
| `patches/0002` | a crash as a program ends; a later fix of Mesa's own | all |
| `patches/0003` | red, green, blue and alpha mixed up in ordinary textures; a fix of Mesa's own from 2023, which Amber never got | PowerPC |
| `patches/0004` | coordinates given as whole numbers shrank to nothing | probably all |

On the emulated card the kernel once wrote 64 lines with `CACHE_ERROR`, when one 3D program ended while another was running. The picture stayed right, and why it happens isn't known.

## Building it

All in the container of [build/](../README.md#building-it):

| Script | What it makes |
|---|---|
| `amber.sh` | `amber/root`: the drivers for the GeForce2 to 4 and the Radeon 7000 to 9200, and Mesa Amber's own GLX library, which stands beside today's Mesa |
| `mesa.sh` | `mesa/root`: today's Mesa, 26.3.3 as in Debian, with G4 Linux's repairs for the GeForce FX and without LLVM, whose code makes every 3D program crash on a 32-bit PowerPC. It takes the place of Debian's files |
| `firmware.sh` | `firmware/`: what the Radeon X800, X850 and X1900 need, from linux-firmware |

`/usr/libexec/ppc/graphics` chooses among them at every start, and `/usr/libexec/ppc/screen` whether the firmware's picture stays.

The patches are under Mesa's licence (MIT), like the files they change.
