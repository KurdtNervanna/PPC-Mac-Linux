# PPC-Mac-Linux

**A modern Linux for Power PC Macs with a G4 or a G5: one disc that reads which processor the Mac has and starts the right system by itself.**

Working name: **project0G**. The final name is still open.

<p align="center">
  <img src="shots/start-g3.png" width="32%" alt="Start-up picture on a G3">
  <img src="shots/start-g4.png" width="32%" alt="Start-up picture on a G4">
  <img src="shots/start-g5.png" width="32%" alt="Start-up picture on a G5">
</p>

![The alpha disc on an emulated G5 (left) and G4 (right), in the Linux, Mac and Windows 11 styles](shots/alpha-qemu.png)

The programs come from Debian's PowerPC edition, and tens of thousands more can be installed with `apt`. The desktop is XFCE, a light one, in three styles: Linux, Mac and Windows 11, each light and dark. Underneath is Linux 7.3.9, with a 32-bit kernel for the G4 and a 64-bit one for the G5.

## Download

**[PPC-Mac-Linux 0.6.7 alpha](https://github.com/KurdtNervanna/PPC-Mac-Linux/releases/tag/v0.6.7-alpha)**, 708 MB, for a DVD or a CD-R of "700 MB" (it holds 737). New on the disc since the 0.6.0 alpha: the installer can [make Mac OS X's part of the disk smaller](installer/README.md#making-room), [Bluetooth](docs/bluetooth.md) keyboards and mice, [Benchmark](bench/README.md), films with AltiVec, [NTFS](docs/disks.md), a black screen instead of a white one while it starts, and all the other updates until now.

**Installed already?** You don't need the disc. *Update This Mac* in the menu brings all of it, but for the installer. From the 0.4.0 alpha or older it takes [three commands](updates/README.md#a-mac-that-was-installed-from-a-disc-before-050) first.

**On a G5, don't use *Sleep* with 0.3.0 or older:** it stops the fan control while the Mac stays on.

> **This is an alpha: a version to try out. Everything here was tested in an emulator (QEMU).** It runs from the disc and leaves the Mac's disks alone unless you install it. Before you do, copy everything you want to keep to another disk. Without installing, what you save is gone when you switch the Mac off, unless you save it to a USB stick.

## Project status

As of 30 December 2026.

| | G4 | G5 | G3 |
|---|---|---|---|
| Start from the disc to the desktop | works in QEMU | works in QEMU | only a message |
| Start-up picture, login window, menu and *About This Mac* with the Mac's own letters | "G4" | "G5" | "G3", in the message |
| Three styles, light and dark, and the window *Appearance* | works in QEMU | works in QEMU | - |
| [Web browser](web/README.md) with a modern engine, with films, and mail | works in QEMU | works in QEMU | - |
| Installing more programs, in the window [*Get Programs*](programs/README.md) or with `apt` | works in QEMU | works in QEMU | - |
| [Install on the Mac's disk](#installing-it), alone or beside Mac OS X | works in QEMU | works in QEMU | - |
| [Updating it](#updating-it), once installed | works in QEMU | works in QEMU | - |
| [Disks from Windows and older Macs](docs/disks.md), since the update 0.6.6 | works in QEMU | works in QEMU | - |
| [Bluetooth keyboards and mice](docs/bluetooth.md), since the update 0.6.7 | works in QEMU, with a make-believe chip | works in QEMU, with a make-believe chip | - |
| [Keeping cool](docs/cooling.md): fans, speed that follows the work, a guard that slows the Mac down in time | works with simulated sensors, **not tried on a real Mac yet** | works with simulated sensors and fans, **not tried on a real Mac yet** | - |
| Real fans, sound, Wi-Fi, Bluetooth, network and graphics chips | **not tried yet: an emulator doesn't have them** | **not tried yet** | - |
| [Graphics driver](graphics/README.md) chosen by itself, with 3D | GeForce2 MX: works in an emulator. Other chips: driver on the disc, **not tried yet** | driver on the disc, **not tried yet** | - |

| Next steps | State |
|---|---|
| Try the disc on a real G4 and G5 | next, [reports are welcome](#reports) |
| The same three looks for LibreOffice and Qt programs | planned |
| Missing programs (GIMP first), the browser's upkeep, the G3 | planned, see [PLAN.md](PLAN.md) |

## Starting it

1. Burn the `.iso` file to a CD-R or DVD-R. A DVD is faster.
2. Put it in the Mac and hold **C** while it starts.
3. Choose in the menu:
   - *install* opens [the installer](#installing-it). It starts by itself after 15 seconds, changes nothing before its last page, and *Look around first* leads to the desktop.
   - *try/install*, one down, starts the desktop from the disc. *Install Linux* is there too.

The desktop comes up without a password. The first start takes some minutes, as everything is read from the disc.

If the screen stays dark or looks wrong, start again and pick *safe graphics*, the third entry. If the arrow keys don't move the mark, `v` goes down and `^` up. Esc while the picture is there shows the messages.

If the menu doesn't come up, hold Command-Option-O-F at start-up and type the line for your Mac:

| Mac | Type |
|---|---|
| G4 | `boot cd:,\startg4` |
| G5 | `boot cd:,\startg5` |

At least 512 MB of memory is needed, and 1 GB is better.

### Before trying it on a real Mac

- **Watch the fans and the temperature the first time.** *Energy* in the menu shows both. The Mac slows down by itself well below its limit ([how](docs/cooling.md)), but that was never tried on a real one. If a G5's fans race for more than a few minutes, or stay silent while the Mac gets hot, switch it off.
- **The internal disks are left alone** until you confirm an installation on its last page. On a G5, their driver doesn't even load before the installer is opened.
- **AirPort Extreme needs a file that isn't free** and so isn't on the disc. Since the update 0.6.5, *Update This Mac* offers it: over a network cable, or from a USB stick. [How](docs/wifi.md). Many USB adapters work without.
- **The first AirPort cards don't work.** Linux itself no longer has a driver for those with 802.11b, which G4s had up to about 2003. The very first AirPort Extreme cards need another driver, `b43legacy`, that isn't in our kernels yet.
- **The graphics driver is chosen by itself, with 3D,** and [only one chip was tried](graphics/README.md), in an emulator. If the screen stays dark, switch the Mac off, start again and pick *safe graphics*.

### Reports

Open *Test This Mac* in the menu, or run `sudo ppc-selftest` in the terminal. Put what it says in an [issue](https://github.com/KurdtNervanna/PPC-Mac-Linux/issues), with the Mac's model. If the Mac doesn't get to the desktop, start the entry *showing boot messages* and send a photo of the screen. Fans, sound, Wi-Fi and graphics are what no emulator can answer.

## Using it

![The menus on an emulated G5, and About This Mac on a G5 and a G4](shots/styles-menus-qemu.png)

![Linux, Mac and Windows 11 style, light and dark, on an emulated G5](shots/styles-g5-qemu.png)

- **Change the look:** *Appearance* in the menu. It changes at once, also with programs open, and can switch to dark in the evening by itself. Each style has three wallpapers, each for light and for dark.
- **Screen saver:** green signs rain down the screen, as in *The Matrix*, after ten minutes without keyboard and mouse. *Appearance* sets the time or turns it off. It doesn't lock the screen.

![The window Appearance on an emulated G5 and G4](shots/styles-appearance-qemu.png)

![The screen saver on an emulated G4](shots/screen-saver-qemu.png)

- **Get more programs:** *Get Programs* in the menu has 1,783 programs that install on a G4 and a G5, with descriptions, pictures and a search. Every other package is in *Synaptic*, or comes with `sudo apt update` and `sudo apt install NAME` in the terminal. On the disc, programs go into memory and are gone after a restart.

![Get Programs on an emulated G4](shots/programs-qemu.png)

- **Films with less work for the processor,** since the update 0.6.4: the film player and the browser use AltiVec, the part of a G4 or G5 that works on 16 bytes at once. In the emulator a picture takes 1.4 to 2.7 times fewer instructions. How much that gives on a real Mac isn't known yet. [More](video/README.md)

- **See how fast the Mac is:** *Benchmark* in the menu, since the update 0.6.3, tests the processor, the memory, the windows and the 3D graphics in two to three minutes, and gives points that can be compared from Mac to Mac. Since 0.6.10 *Send Scores* can put them into [the table of all Macs](https://ppcbench.duckdns.org/), without a name or an account. [What it measures, and what is sent](bench/README.md)

- **Open disks from other computers,** since the update 0.6.6 also Windows' NTFS: to read and to write. HFS+ of a Mac with a "journal" can only be read. [All kinds of disks](docs/disks.md)

- **Keyboards and mice without a cable:** *Bluetooth* in the menu, since the update 0.6.7. It is off at first. If a Bluetooth keyboard already works with this Mac, [read this before you switch it on](docs/bluetooth.md#if-your-keyboard-already-works-without-this).

- **Go straight to the desktop,** without a password, whichever look it has: *Starting Up* in the menu, since the update 0.6.6. It is off at first, because whoever switches the Mac on can then use it.

- **3D after all:** if you had to start the disc without it, the installed Mac starts without it as well. From the update 0.6.8 on, *Starting Up* in the menu can change that. A Mac that was started with 3D from the start-up menu asks once whether to do so from then on.

- **See what draws the screen:** *About This Mac* names the graphics chip, and says whether the chip or the processor draws 3D.

![Starting Up and About This Mac](shots/starting-qemu.png)

- **On the disc already:** web browser (*Web*, and the small NetSurf), mail (Claws Mail), word processor (AbiWord), spreadsheet (Gnumeric), film and music player (mpv), files, pictures, text editor, calculator and terminal.
- **The packages stay at one date,** 23 December 2026, because Debian's PowerPC edition changes every day and is sometimes broken for some days. [An update](#updating-it) can name a newer date once that one is tested. So security fixes come late: don't use this alpha for anything that matters.

### On the web

![The browser and a film from YouTube on an emulated G4, and mail on an emulated G5](shots/web-qemu.png)

<sub>Film: Big Buck Bunny, © Blender Foundation, [CC BY 3.0](https://peach.blender.org/about/). Article: Wikipedia, CC BY-SA 4.0.</sub>

*Web* has a modern engine, WebKit, that [G4 Linux](https://github.com/G4-Linux/G4-Linux) mended for the PowerPC. It leaves out most advertisements, shows articles alone in *Reader*, has private windows, and hands films to the film player with *Watch in mpv*.

**It is slower and less safe than a browser on a new computer.** Its engine gets security fixes late, and some are still missing: [how safe is it?](web/README.md#how-safe-is-it) Don't do your banking with it.

## Installing it

![The installer on an emulated G5 and G4](shots/installer-qemu.png)

**Copy what you want to keep first:** it was tested in an emulator. The installer puts the system on the Mac's own disk, on a G4 and a G5 alike. It asks for the place, the disk, a name and password, and the look. The Mac's letters fill with colour as it installs.

- **Beside Mac OS X,** in free space of at least 8.6 GB. If there is none, the installer can [make Mac OS X's part of the disk smaller](installer/README.md#making-room) and keep its files. A short menu lets you choose at each start.
- **On the whole disk,** which erases it.

Nothing is changed before the last page. What it can't do, and how it works: [installer](installer/README.md).

## Updating it

![Update This Mac on an emulated G4 and G5, in the middle of a test update](shots/update-qemu.png)

*Update This Mac* in the menu fetches newer versions of the system and its programs. It looks only when you ask it to. The Mac's letters fill with colour as it installs, as on the start-up picture. You can close the window meanwhile: a message says when it is done. A Mac installed from the 0.6.0 disc or an older one doesn't have this window yet: there a terminal opens the first time, and the update brings the window.

- **In a terminal,** `sudo ppc-update` does the same.
- **Signed:** a list or a package that isn't exactly the one that was signed is refused.
- **A new kernel stands beside the old one.** If it doesn't start, the start-up menu has *start with the kernel before the last update*.
- **The start-up menu hides,** since 0.6.6. Hold *Shift* as the Mac starts to see it, or switch it on in *Starting Up*. After a new kernel it shows itself for four seconds, until that kernel has brought the Mac to its desktop once. The same after you choose other graphics in *Starting Up*. [More](updates/README.md#the-start-up-menu)
- **If the power goes off in the middle,** start it again, and it finishes.

What was tried, all in QEMU: a G4 from the published 0.4.0 alpha to 0.5.0 over the internet, a G4 and a G5 from 0.5.0 to 0.6.0, a G5 from 0.6.0 to 0.6.1 and on to 0.6.2 over the internet, a G4 and a G5 from 0.6.0 to 0.6.3 and on to 0.6.4 over the internet, both from 0.6.3 to 0.6.5 and to 0.6.6 too, [three "power cuts" at the worst moments](updates/README.md#what-was-tried), a list signed by somebody else, damaged packages, and the step from Debian's programs of 23 December to those of 27 December.

**Installed from the 0.4.0 alpha or older?** Those discs don't know updates yet. [Three commands](updates/README.md#a-mac-that-was-installed-from-a-disc-before-050) bring them, and with them all that is new since. They also mend a fault of those discs: the system's language wasn't set, because of a wrong link.

How it works, and how updates are made: [updates](updates/README.md).

## Test results

In QEMU. The first two rows come from the 0.6.7 alpha, on 30 December 2026, with a twin of its file that has a serial console. The next two come from the 0.4.0 alpha and the others from the 0.3.0 alpha, both on 27 December. The graphics drivers are the same files in those two; the update 0.6.3 brought a newer one for GeForce.

| Mac | What it used | Desktop | Self-test |
|---|---|---|---|
| G4 with the emulator's own chip | the firmware's picture; the processor draws 3D | yes | all right |
| G5 with the emulator's own chip | the same | yes | all right |
| G5 as an iMac G5 with [simulated sensors and fans](docs/cooling.md#tests) | the kernel's fan control and the guard together | yes | all right |
| G5 that says it is an iMac G5, but has no sensors | says that it can't control the fans | yes | not run |
| G4 with a GeForce2 MX | the chip's own driver, with 3D | yes | all right but for the network, and [43 of 43 test scenes](graphics/README.md) |
| The same, with *without 3D* | the chip's own driver, no 3D | yes | all right but for the network |
| The same, with its driver taken away | on the second try the simplest driver | yes | not run |
| G4 with a Rage 128 Pro | the chip's own driver; the processor draws 3D | yes | all right |
| The same, with *safe graphics* | the firmware's picture | yes | all right |
| G5 on a screen with 256 colours, as a real Mac's firmware leaves it | the firmware's picture; the processor draws 3D | yes | all right |
| G5 whose firmware makes no picture | the chip's own driver, which makes one | yes | not run |
| G5 that says it is the iMac of 2005 | keeps the firmware's picture; since 0.6.3 [the Radeon's own driver](graphics/README.md) | yes | not run |

The emulated Mac with the GeForce2 MX has no network card. Five of the 0.3.0 alpha's rows come from the disc as it was one line earlier, a line that only counts for *safe graphics* and the second try: *without 3D*, the Rage 128 Pro's own driver, 256 colours, no picture, and the iMac of 2005. The choice was also tested without starting a Mac, against the numbers of all 245 Radeon and 326 GeForce chips that the drivers know.

The self-test checks clearing and copying memory at every size and place, encryption, compression and Python, that every service started, that the letters are the Mac's own, and that no program was killed by a bad instruction. [Its full output](shots/alpha-selftest-qemu.txt), from the first version. What else was tried with the [earlier versions](docs/earlier-tests.md) was not repeated.

### The installer

In QEMU, from 26 to 30 December 2026, the newest first. "Before 0.6.7" is a disc made on the way to that alpha.

| Disc | Mac | Disk before | Installed | Starts from its own disk | Self-test there |
|---|---|---|---|---|---|
| 0.6.7 | G4 | Mac OS X 10.5 on all of it, and many files at the far end | Mac OS X's part made smaller, and beside it | yes, and Mac OS X from its smaller part | all right |
| 0.6.7 | G5 | empty | whole disk | yes | all right |
| before 0.6.7 | G5 | Mac OS X 10.5 on all of it, 26 GB | Mac OS X's part made smaller, and beside it | yes | all right |
| before 0.6.7 | G4 | Mac OS X 10.5 on all of it, 26 GB | Mac OS X's part made smaller, and beside it | yes | all right |
| before 0.6.0 | G4 | empty | whole disk | yes | all right |
| before 0.6.0 | G5 | empty | whole disk | yes | not run; web pages and mail work |
| 0.5.0 | G5 | empty | whole disk | yes | all right |
| before 0.4.0 | G5 | empty | whole disk | yes | all right |
| before 0.4.0 | G4 | empty | whole disk | yes | all right |
| before 0.3.0 | G5 | empty | whole disk | yes | all right |
| before 0.3.0 | G4 | Mac OS X 10.5 and free space | beside it | yes | all right |
| 0.2.0 | G5 | empty | whole disk | yes | all right |
| 0.2.0 | G4 | Mac OS X 10.5 and free space | beside it | yes | all right |
| before 0.2.0 | G5 | Mac OS X 10.5 and free space | beside it | yes | all right |
| before 0.2.0 | G5 | Mac OS X 10.5 and Linux | whole disk, both deleted | yes | all right |
| before 0.2.0 | G5 | empty, and once more with that Linux on it | whole disk | yes | the first time, the windows had no frames; mended, and all right the second time |
| before 0.2.0 | G4 | Mac OS X 10.5 and free space | beside it | yes, and Mac OS X with X | all right |
| before 0.2.0 | G4 | empty, 200 GB: more than an older G4's firmware can read | whole disk, `/home` on a partition of its own | yes | all right |
| before 0.2.0 | G4 | empty | whole disk | yes | all right |

Beside Mac OS X, its partition was the same bit for bit after installing, each time, unless it was made smaller. Then every file in it was the same: 212,000 with the 0.6.7 alpha, and 158,000 with the two discs before it. With the first of these discs Mac OS X was started three times from the G4's menu: twice it came to its desktop, once it stood still while starting, and why isn't known.

The disc's own start-up menu led into the installer on both Macs.

Two things the emulator can't show, because its firmware isn't Apple's. It doesn't keep the new start-up disk, so the tests gave it that by hand. And it lacks a word that the short start-up menu needs, which the tests added.

The emulated Macs took four to seven minutes to the desktop, four or five at once on one PC. That says nothing about a real Mac.

## How it's put together

| File on the disc | What it is |
|---|---|
| `boot/grub/grub.cfg` | the first menu: loads `g5cpu.mod` and goes on to `g4.cfg` or `g5.cfg` |
| `boot/grub/powerpc-ieee1275/g5cpu.mod` | reads the processor's version register (`live/g5cpu.c`) |
| `boot/g4`, `boot/g5` | kernel and start-up archive for each |
| `startg4`, `startg5` | the same, for starting without the menu |
| `linux/system.sfs` | the system, one for both Macs, with the installer and what it puts on a disk |
| `SOURCES.md` | what is on the disc, and where its source code is |

- **One set of programs:** Debian's 32-bit PowerPC packages from one dated copy (`system/date`), unchanged but for the graphics drivers. They run on a G5 too.
- **Three screen drivers from G4 Linux,** for Radeon, GeForce and plain screens. Debian's stay black on a screen that the firmware left with 256 colours, as a real Mac's does. The one for GeForce has [four repairs of our own](graphics/README.md#films-windows-and-pictures).
- **3D drivers of its own:** Debian's Mesa has none for the older chips, and on a PowerPC it lacks repairs for the GeForce FX. The disc [chooses the right one](graphics/README.md) at every start.
- **Two kernels:** the G4's is G4 Linux's, a newer one (r17) than on its disc. The G5's is Linux 7.3.9 with those of G4 Linux's patches that make sense on a G5 and five of our own (`kernel/patches`): four for [the fan control](docs/cooling.md), one for a picture with safe graphics. A sixth is a newer one of G4 Linux's, for [pictures in a GeForce's memory](graphics/README.md#films-windows-and-pictures). More on the first two in [the earlier disc's page](docs/installer-disc.md#two-faults-fixed).
- **The start-up picture** is G4 Linux's (`splash/`), with the letters of the Mac it runs on. The *3* and the *5* are drawn with the strokes and corners of G4 Linux's *G*. The kernel tells the program the processor's family, and that picks the letters: 740 to 750GX give G3, 7400 to 7448 give G4, 970 to 970GX give G5. A G3 can't be started yet, so its picture comes from the menu.
- **The Mac's name stands under the letters** since the update 0.6.2, such as *PowerBook G4* and, smaller, *12-inch, Early 2003*. The firmware gives the model's number, and the installer's list of 46 G4s and G5s (`live/models.txt` and G4 Linux's) has its name. A model that isn't on it shows as *Mac G4* or *Mac G5* with its number. Tried in QEMU on a G4 and a G5, also with 256 colours; the names of all 46 were drawn on a PC. (`live/splash/names.h`)
- **The letters are the same everywhere:** `ppc-generation` picks them for the login window, the menu and *About This Mac* too.
- **Quicker answers** since the update 0.6.3:
  - The processor is at full speed as soon as somebody touches the mouse or the keyboard, and not a moment after the work has begun ([more](docs/cooling.md)).
  - Buttons and menus change at once, instead of fading for a fifth of a second.
  - Where no graphics driver runs, windows have no shadows and nothing is see-through, as the processor would have to draw that too (`usr/libexec/ppc/frames`).
  - On an installed Mac with a hard disk (not with an SSD, which is quick enough), the main programs' files are read into free memory soon after the login window appears, so that a program's first start doesn't wait for the disk (`usr/libexec/ppc/warm`). In QEMU, with the disk slowed down to the pace of an old one, the browser's window came after 25 seconds instead of 137.
- **From the first second to the desktop:** a small copy of the picture program starts before the system does, and leaves its last picture for the screen server, which would show black otherwise.

## Building it

Needs Linux (or WSL) and Docker, with an Ubuntu container named `project0G`, started with `~/project0G` mounted as `/w`, and a Debian one named `ppcsys`, with this folder as `/p` and `~/project0G/ppc/g5l` as `/g`. PowerPC programs run there through `qemu-user` 11.1 or newer; with 8.2, systemd's own tools break off.

| Step | What it does |
|---|---|
| `build/fetch.sh`, `tools.sh`, `unpack.sh`, `kernel.sh` | G4 Linux's disc, the tools and the G5's kernel, as for [the earlier disc](docs/installer-disc.md#building-it) |
| `build/g4-kernel.sh` | the G4's kernel: G4 Linux's newer one, checked against its key |
| `styles/build.sh` | the three styles and the installer's window, as `looks.tar` |
| `graphics/amber.sh`, `mesa.sh`, `firmware.sh`, `nouveau.sh` | the 3D drivers, and the screen driver for GeForce |
| `system/firmware.sh` | files for USB adapters that may be passed on, from linux-firmware |
| `video/get-debs.sh`, `video/ffmpeg.sh` | [FFmpeg's libraries with AltiVec](video/README.md), as `FOLDER/video` |
| `system/get.sh KEYRING FOLDER` | downloads the Debian packages and checks them against Debian's signed lists |
| `system/build.sh FOLDER` | plain Debian from them (15 minutes) |
| `system/disc.sh parts FOLDER` | start-up pictures, kernel modules and firmware |
| `updates/packages.sh FOLDER` | this system's own parts as Debian packages, for the disc and for [updates](updates/README.md#making-the-source) |
| `system/finish.sh FOLDER` | puts it all together as `system.sfs` |
| `system/disc.sh disc FOLDER` | the disc, and a second one for tests |
| `updates/source.sh`, `updates/test.sh` | the signed list of updates, and a test of updating without starting a Mac |
| `system/test-cooling.py`, `build/heat.sh` | tests of [the cooling](docs/cooling.md#tests) with simulated Macs |
| `system/boot.py SECONDS NAME...` | starts it in emulated Macs, for example `g5grub g4grub`, with pictures and a log of each |

## Credits and licences

- [Debian](https://www.debian.org/ports/) and the volunteers of its PowerPC edition: the programs.
- [G4 Linux](https://github.com/G4-Linux/G4-Linux): the G4's kernel, many of the G5's patches, three screen drivers, the web browser and the repairs of its engine, the start-up picture, the installer's disk part and the Mac style's theme; on the earlier disc also the programs, the desktop and the installer. Its code is GPL-2.0-or-later. Its artwork, seen in the screenshots, is [CC BY-SA 4.0](LICENSES/CC-BY-SA-4.0.txt).
- The wallpaper in the earlier disc's screenshots: Aoraki / Mount Cook at sunset, by Pseudopanax (English Wikipedia), CC BY 3.0, from G4 Linux.
- The typeface on the start-up pictures: Inter, SIL Open Font License 1.1.
- In the three styles: the Greybird theme and elementary Xfce icons from Debian, the WhiteSur icons, Fluent theme and Fluent icons by Vince Liuice, and the typefaces Inter and Open Sans. Their licences are in [styles](styles/README.md). The wallpapers there are this project's own.
- [Mesa](https://mesa3d.org/) 26.3.3 and 21.3.9 "Amber": the 3D drivers, with repairs by G4 Linux and this project.
- [FFmpeg](https://ffmpeg.org/), which plays films and sound, with the [AltiVec work](video/README.md) of [PowerPC Ports](https://codeberg.org/macos-powerpc/powerpc-ports) (Sergey Fedorov and contributors), G4 Linux and this project.
- [WebKitGTK](https://webkitgtk.org/), the browser's engine, and the lists of advertisements EasyList and EasyPrivacy.
- The Linux kernel, GRUB, XFCE and Gentoo.
- Firmware for Radeon chips and USB Wi-Fi adapters, from linux-firmware, under the licences in `system/firmware-licences`. It isn't free software for the most part, but may be passed on.
- Where the source code of everything on the disc is: [SOURCES.md](system/SOURCES.md).

The code here is GPL-2.0-or-later ([LICENSE](LICENSE)), except `kernel/`, which is GPL-2.0-only like Linux, `live/g5cpu.c` and `live/ppckeys.c`, which are GPL-3.0-or-later like GRUB ([text](LICENSES/GPL-3.0.txt)), `graphics/patches`, which are MIT like Mesa, and the pictures: `live/splash/g3.svg`, `g5.svg` and those in `styles/marks` are G4 Linux's mark, with another digit for the G3 and G5, and like it, and the screenshots, CC BY-SA 4.0.

Developed with Claude, an AI from Anthropic. An independent project, not affiliated with G4 Linux, Debian, Apple or Microsoft. Mac, Power Mac and iMac are trademarks of Apple.
