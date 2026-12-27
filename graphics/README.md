# 3D for the GeForce2 MX

The GeForce2 MX is in the first iMac G4, the first eMac and many Power Mac G4s. Mesa, which draws 3D under Linux, dropped the driver for these cards in 2022. The last version that has it, Mesa 21.3.9 "Amber", draws wrong colours and textures on a PowerPC Mac. Here is what puts that right, and the script that builds it for the disc.

**Tried only on an emulated GeForce2 MX, never on a real Mac.** So it is not used by itself: pick *with 3D* in the G4's start-up menu. Every other entry leaves 3D off, as before.

## Result

![glxgears on an emulated G4 with a GeForce2 MX](../shots/geforce2-qemu.png)

43 test scenes, each compared with the same scene drawn by the processor. A scene counts as wrong if more than 1 % of its points differ visibly.

| Driver | Wrong scenes | `glxinfo` |
|---|---|---|
| Mesa Amber, as in G4 Linux 27 | 17 | crashes at its end |
| with G4 Linux's byte-order repair, which its own disc doesn't have yet | 11 | crashes at its end |
| with that and the four patches here, as on this disc | 0 | fine |

## The patches

| | What was wrong | Which computers |
|---|---|---|
| G4 Linux's `0001-nouveau-vieux-big-endian.patch` | colours given as bytes came out reversed | PowerPC |
| `patches/0001` | a changed material was missed: everything kept the first colour | probably all |
| `patches/0002` | a crash as a program ends; a later fix of Mesa's own | all |
| `patches/0003` | red, green, blue and alpha mixed up in ordinary textures; a fix of Mesa's own from 2023, which Amber never got | PowerPC |
| `patches/0004` | coordinates given as whole numbers shrank to nothing | probably all |

## What only a real Mac can tell

- Whether the picture is right there too, and how fast it is.
- Whether the kernel complains there as well. On the emulated card it wrote 64 lines with `CACHE_ERROR` when one 3D program ended while another was running. The picture stayed right, and why it happens isn't known.
- The other cards of this driver: GeForce 256, GeForce3, GeForce4 MX and GeForce4 Ti, also the GeForce4 Go in PowerBooks. *With 3D* uses the same driver for them, but none was tried, not even in the emulator.

To try it, start with *with 3D* and run `glxinfo -B` and `glxgears` in the terminal. The first should name `NV11`. Please put the result in an [issue](https://github.com/KurdtNervanna/PPC-Mac-Linux/issues), good or bad. If the screen goes wrong, start again with the first entry.

If you install Linux from a session that was started *with 3D* (with *Install Linux* on the desktop), the installed system starts that way too.

## Building it

`amber.sh`, in the container of [build/](../README.md#building-it), makes `amber/root` with three files: the driver, and Mesa Amber's own GLX library and what that needs. They stand beside Debian's Mesa, and `/usr/libexec/ppc/graphics` tells the screen server to use them on these cards only.

The patches are under Mesa's licence (MIT), like the files they change.
