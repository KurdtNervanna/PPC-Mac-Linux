# PPC-Mac-Linux

**A modern Linux for Power PC Macs with a G4 or a G5: one disc that reads which processor the Mac has and starts the right system by itself.**

<p align="center">
  <img src="shots/start-g3.png" width="32%" alt="Start-up picture on a G3">
  <img src="shots/start-g4.png" width="32%" alt="Start-up picture on a G4">
  <img src="shots/start-g5.png" width="32%" alt="Start-up picture on a G5">
</p>

![The installed system on an emulated G5](shots/g5-installed-desktop.png)

The programs, the desktop and the installer are those of [G4 Linux 27](https://github.com/G4-Linux/G4-Linux), which is made for the G4. This project adds what a G5 needs: a 64-bit Linux 7.3.9 kernel, a start-up menu that recognises the processor, start-up pictures for each generation, and an installer for the G5. The next stage is many more programs, installed with `apt`, on a light desktop with three styles: see the [plan](PLAN.md).

## Project status

As of 24 December 2026: **an early test version. Everything below was tried in an emulator (QEMU), and nothing yet on a real Mac.**

| | G4 | G5 | G3 |
|---|---|---|---|
| Start from the disc to the desktop | works in QEMU | works in QEMU | only a message |
| Install on the Mac's disk | G4 Linux's own installer, unchanged; it opens in QEMU | works in QEMU | - |
| Start from the installed disk | not tried here | works in QEMU, with Setup Assistant, desktop and installing more programs | - |
| Start-up picture with the Mac's own letters | "G4" | "G5", from the disc and from the installed system | "G3", with the message |
| Two processors | G4 Linux's kernel for two, not tried here | works in QEMU | - |
| Fans, sound, real network and graphics chips, Serial ATA disks | not tried here | **not tried yet: an emulator doesn't have them** | - |
| 3D graphics | as in G4 Linux | not worked on yet | - |

| Next steps | State |
|---|---|
| Try the disc on a real G4 and G5 | next |
| Debian's PowerPC packages with `apt`, and the XFCE desktop | first test done: it reaches the desktop on both, in QEMU |
| Three styles (Linux, Mac, Windows 11), each light and dark | first version made and seen in QEMU on a G4 and a G5, [pictures below](#the-next-desktop-three-styles); on no disc yet |
| Browser upkeep, missing programs, 3D on a G5, the G3 | planned, see [PLAN.md](PLAN.md) |

There is no ready-made disc to download yet. [Building it](#building-it) takes a Linux computer and Docker.

## The next desktop: three styles

XFCE from Debian's PowerPC packages, in three styles, each light and dark. The window *Appearance* changes from one to another, also with programs open, and can switch to dark in the evening by itself. These pictures are from emulated Macs; the styles aren't on the disc yet.

![Linux, Mac and Windows 11 style, light and dark, on an emulated G5](shots/styles-g5-qemu.png)

![The three menus on an emulated G5, and About This Mac on a G5 and a G4](shots/styles-menus-qemu.png)

![The window Appearance on an emulated G5 and G4](shots/styles-appearance-qemu.png)

The menu and *About This Mac* show the letters of the Mac they run on. Still missing are the same looks for LibreOffice and Qt programs, and a working *Get Programs*. More in [styles](styles/README.md) and the [plan](PLAN.md).

## Screenshots

All from emulated Macs, and of the present disc unless they say otherwise.

| | |
|---|---|
| ![](shots/g5-installer-done.png) | ![](shots/g5-setup-assistant.png) |
| **G5:** the installer has finished | **G5:** first start from its own disk |
| ![](shots/g5-choose-look.png) | ![](shots/g5-choose-look-dark.png) |
| **G5:** light... | **...or dark**, in the Setup Assistant |
| ![](shots/g5-files-settings.png) | ![](shots/g5-terminal.png) |
| **G5:** Files and System Settings | **G5:** the 64-bit kernel, the processor, the disk and the memory |
| ![](shots/g4-desktop-qemu.png) | ![](shots/g4-installer-qemu.png) |
| **G4:** the same disc starts G4 Linux | **G4:** G4 Linux's own installer |
| ![](shots/g5-desktop-qemu-2-processors.png) | ![](shots/plan-debian-xfce-qemu.png) |
| **G5 with two processors** | **Next stage:** XFCE from Debian's packages, still without any styling. It looks the same on the G4 and the G5 |

## Starting it

1. Burn the disc's file, `g4g5linux-test.iso`, to a CD-R or DVD-R (it fits on a 700 MB CD).
2. Put it in the Mac and hold **C** while it starts.
3. Leave the menu on its first entry. It starts by itself after 8 seconds on a G4 and 15 seconds on a G5.

Esc in the menu leads to a choice between G4 and G5 by hand. The G5's other entries show the start-up messages instead of the picture, use the graphics chip's own driver without 3D or with it, or use one processor only. If the arrow keys don't move the mark, `v` goes down and `^` up. Esc while the picture is there shows the messages too.

If the menu doesn't come up, hold Command-Option-O-F at start-up and type the line for your Mac:

| Mac | Type |
|---|---|
| G4 | `boot cd:,\start` |
| G5 | `boot cd:,\startg5` |

### Before trying it on a real G5

- **Watch the fans the first time.** If they race for more than a few minutes, or stay silent while the Mac gets hot, switch it off.
- **The G5's internal disks are left alone** until the installer is opened. Their driver doesn't load by itself before that.
- **No 3D work has been done.** The menu entry with 3D is there to see what happens, nothing more. There is no microcode for the Radeon X800, X850 and X1900 (`R420_cp.bin`, `R520_cp.bin`), so no acceleration with those.
- G4 Linux's automatic updates and problem reports are switched off on a G5, so this disc's faults don't end up with G4 Linux's team. On an installed system, the Setup Assistant still offers to share a report with them: leave that box unticked. The APFS driver is left out.

**Reports are welcome.** If the Mac doesn't get to the desktop, start the entry *showing boot messages* and send a photo of the screen in an issue. If it does, open Terminal, run `sudo g5-selftest`, then `dmesg`, and send what they say. The lines *fans and sensors*, *the fans are under control* and *screen* are the ones no emulator can answer.

## Installing on a G5

Try the disc first: if the screen, the keyboard and the fans are all right, open *Install G4 Linux*, first in the Dock.

- **"Erase" means the whole disk, with Mac OS X and everything on it.** Unplug the disks that must not be touched, or use a spare one.
- Beside Mac OS X, it needs free space on the disk that belongs to no partition, 8 GB at least.
- It goes on the Mac's own Serial ATA disks, not on FireWire or SCSI ones. The disk can have up to 2 TB.
- The installed system uses the graphics that the disc was started with. The start-up menu has the other ways, under *Graphics*.
- If the Mac shows a flashing folder afterwards, hold Command-Option-O-F at start-up and type `boot hd:2,\\:tbxi` (after "Erase"; beside Mac OS X the number is another).

How it differs from G4 Linux's own installer, which a G4 still gets unchanged:

- It puts only the G5's kernel on the disk, with a small start-up archive that loads the driver of the disks (`live/disk-init.sh`).
- It tells the firmware where to start in the way a G5 names its disks. Tested against the firmware's own lists from an iMac G5 and a Quad.
- More programs come from G4 Linux's packages, for example `sudo g4 install vim` in Terminal. That one was tried.
- G4 Linux's updates can't bring a G4 kernel, and leave the G5's changed files alone. The automatic ones are off.

## Test results

In QEMU, on 24 December 2026.

| Mac | How it was started | Desktop | Self-test |
|---|---|---|---|
| G5 | from the disc, through the menu | yes | all right |
| G5 | from the disc, on a screen with 256 colours | yes | all right |
| G5 | from the disc, the firmware names no screen | yes | all right |
| G5 | from the disc, the firmware makes no picture at all | yes | all right |
| G5 | from the disc, without the menu (`startg5`) | yes | all right |
| G5 | as a USB disk, kernel started by QEMU | yes | all right |
| G5 | two processors, kernel started by QEMU | yes | all right |
| G5 | from the disk that the graphical installer made | yes, after the Setup Assistant | all right |
| G5 | from the disk of an automatic install | yes | all right |
| G4 | from the disc, through the menu | yes | the self-test is only for the G5 |
| G4 | from the disc, without the menu (`start`) | yes | the same |
| G3 | from the disc, through the menu | - | nothing starts; the picture says "This disc can't start a G3 yet" |

The self-test checks clearing and copying memory at every size and place, also from several threads at once; encryption, compression, Python and JavaScript; FFmpeg's video results against those of an emulated G4; that every service started, and that no program was killed by a bad instruction. Full output: [from the disc](shots/g5-selftest-qemu.txt), [installed](shots/g5-selftest-installed-qemu.txt).

**Not testable in QEMU: that the Mac starts from its new disk by itself.** QEMU's settings memory (NVRAM) reads back every byte twice, so the installer can't store the disk there and ends with a note on doing it by hand, as in the screenshot. On a real Mac it should store it.

When QEMU starts the kernel itself, Linux says "irq 47: nobody cared" once.

Most of these were run again after the start-up pictures were added. The runs with two processors, as a USB disk and with the graphical installer are from the same day, before that.

### Two faults fixed

`build/faults.sh` and `build/faults-boot.py` show each with and without its fix.

- **No fan control on the iMac G5** (PowerMac8,1 and 8,2). Its driver waits for the part that limits the processor's speed (`windfarm_cpufreq_clamp`). Built into the kernel, that part started before the speed driver and gave up for good. It now starts after it (`kernel/patches/0101`). QEMU has no G5 speed control, so the test uses a stand-in for it, and no emulator has the fans.
- **No picture with safe graphics when the firmware names no screen**, as an iMac G5 does when it starts with the C key. Linux gave the screen a name that its driver doesn't answer to (`kernel/patches/0102`).

One case more, for a Mac whose firmware makes no picture at all: safe graphics then loads the graphics chip's own driver without acceleration (`live/root/usr/libexec/g5linux/screen`), and the desktop draws on that. Tried with QEMU's own graphics card, not with a real one.

## How it's put together

Every file of G4 Linux 27's disc is on this one, byte for byte the same; `build/disc.sh` checks that. Only the menu moved, from `grub.cfg` to `g4.cfg`.

| File on the disc | What it is |
|---|---|
| `boot/grub/grub.cfg` | our first menu: loads `g5cpu.mod` and goes on to `g4.cfg` or `g5.cfg` |
| `boot/grub/powerpc-ieee1275/g5cpu.mod` | reads the processor's version register (`live/g5cpu.c`) |
| `boot/g5/` | the G5's kernel and start-up archive |
| `g4linux/g5.sfs` | laid over G4 Linux's system on a G5: the kernel's modules, the G5's names, the self-test, the changed installer (`live/installer.py`) and a few scripts (`live/root`) |
| `startg5` | the G5's kernel for starting without the menu |

The G5's kernel is Linux 7.3.9 with those of G4 Linux's patches that make sense on a G5 and our two (`kernel/patches`), set up by `kernel/config/99-g5.config`.

### The start-up pictures

The picture that fills up while the Mac starts, and the ones for restarting and shutting down, are G4 Linux's (`splash/`). `live/splash.py` gives them the letters of the Mac they run on. The *3* and the *5* are drawn with the strokes and corners of G4 Linux's *G* (`live/splash/g3.svg`, `g5.svg`); place, size, colours and timing are the same on every Mac. G4 Linux writes its version's name under the letters; here that line is left out. The test disc of 2026-12-24 was made before that and still shows it.

- The kernel tells a program the processor's family, and that picks the letters. Checked against every processor in the kernel's own list: 740 to 750GX give G3, 7400 to 7448 give G4, 970 to 970GX give G5.
- A Mac's firmware leaves the screen with 256 colours, and G4 Linux's program waits for more. On a G5 the picture is drawn with those 256 as well (`live/splash/eight.h`).
- A G4 runs G4 Linux's own program from this disc, so it still shows the version's name there. The next system uses the changed program on every Mac (see [PLAN.md](PLAN.md)). Its letters are the same, pixel for pixel.
- No G3 can be started yet, so its picture comes from the start-up menu.

Seen in QEMU from the disc and from the installed disk, while starting and while restarting. The *G4* in the login window, the menu bar and the installer is G4 Linux's own mark, on every Mac.

### Programs on a G5

One thing differs for programs: a G5's cache lines are 128 bytes, a G4's 32. An instruction that clears one line (`dcbz`) then clears four times as much. Of the 3,745 programs and libraries in G4 Linux, only a handful contain it (`build/scan.sh`), and those look at the line's size first.

## Building it

Needs Linux (or WSL) and an Ubuntu container in Docker named `xnux86`, started with `~/xnux86` mounted as `/w`. Each step's log is in `~/xnux86/ppc/g5l/logs`.

| Step | What it does |
|---|---|
| `bash build/fetch.sh` | downloads G4 Linux and the kernel, and checks G4 Linux's signature and the checksums |
| `bash build/in.sh tools.sh` | the tools, in the container |
| `bash build/in.sh unpack.sh` | unpacks G4 Linux's disc |
| `bash build/in.sh kernel.sh` | the kernel. Never run two at once: they share a folder |
| `bash build/in.sh pre.sh` | quick checks without starting anything |
| `bash build/in.sh disc.sh` | the disc (25 seconds), in `~/xnux86/ppc/g5l/out` |
| `bash build/in.sh faults.sh`, then `faults-boot.py` | the two faults, with and without the fixes. Run `kernel.sh` again afterwards |
| `bash build/in.sh boot.py 900 grub usb` | starts the disc in QEMU as a G5, with pictures in `~/xnux86/ppc/g5l/boot`; `start` is without the menu |
| `bash build/in.sh boot.py 9000 inst` | installs on an emulated G5 by itself, 25 to 45 minutes. `gui` is for the graphical installer, by hand |
| `bash build/in.sh chkdisk.sh inst` | reads the installed disk without starting it, and checks what is on it |
| `bash build/in.sh boot.py 1500 disk` | starts an emulated G5 from that disk |
| `bash build/in.sh boot.py 1200 g3 eight` | the disc as a G3, and as a G5 whose screen has 256 colours |
| `bash build/in.sh boot.py 1200 g4grub g4start` | the disc as a G4, which takes about 10 minutes. No more than 3 or 4 machines at once |

QEMU as it comes has no G5 with several processors. The test with two (`smp2`) used a changed QEMU that isn't part of this repository.

## Credits and licences

- [G4 Linux](https://github.com/G4-Linux/G4-Linux): the programs, the desktop, the installer and many of the kernel patches. Its code is GPL-2.0-or-later. Its artwork, seen in the screenshots, is [CC BY-SA 4.0](LICENSES/CC-BY-SA-4.0.txt).
- The wallpaper in the screenshots: Aoraki / Mount Cook at sunset, by Pseudopanax (English Wikipedia), CC BY 3.0, from G4 Linux.
- The typeface on the start-up pictures: Inter, SIL Open Font License 1.1.
- In the pictures of the three styles: the Greybird theme and elementary Xfce icons from Debian, the WhiteSur icons, Fluent theme and Fluent icons by Vince Liuice, and the typefaces Inter and Open Sans. Their licences are in [styles](styles/README.md). The wallpapers there are this project's own.
- The Linux kernel, GRUB, Gentoo and Debian.

The code here is GPL-2.0-or-later ([LICENSE](LICENSE)), except `kernel/`, which is GPL-2.0-only like Linux, `live/g5cpu.c`, which is GPL-3.0-or-later like GRUB ([text](LICENSES/GPL-3.0.txt)), and the pictures: `live/splash/g3.svg`, `g5.svg` and those in `styles/marks` are G4 Linux's mark, with another digit for the G3 and G5, and like it, and the screenshots, CC BY-SA 4.0.

Developed with Claude, an AI from Anthropic. An independent project, not affiliated with G4 Linux, Debian, Apple or Microsoft. Mac, Power Mac and iMac are trademarks of Apple.
