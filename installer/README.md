# The installer

It puts the system of the disc on the Mac's own disk, on a G4 and a G5 alike. Like the start-up picture, it fills the whole screen, and the Mac's letters fill with colour as it installs.

![The installer on an emulated G5 and G4](../shots/installer-qemu.png)

**Tried only in QEMU so far, never on a real Mac.** Before you use it, make a copy of everything on the disk that you want to keep.

## What it asks

1. **Place:** the keyboard, and the city whose time the Mac keeps. Click the map, or type the city's name.
2. **Disk:** the bar shows what is on it now, and what becomes Linux.
   - *Beside Mac OS X* uses free space, at least 8.6 GB in one piece. What is there stays.
   - *Erase the whole disk* deletes everything. It has to be confirmed once more at the end.
3. **You:** name, login name, the Mac's name and a password. With the password you also allow changes to the system.
4. **Look:** Linux, Mac or Windows 11, light or dark.
5. **Install:** everything once more on one page. Only the button there changes the disk.

There are two ways to open it: *install Linux on this Mac's disk*, the first entry of the disc's start-up menu, or *Install Linux* on the desktop (*try/install*, the second entry). *Look around first* on its first page leads from there to the desktop.

### Beside Mac OS X

The free space has to be there already: the installer never makes a partition smaller. Some versions of Mac OS X can do that in Disk Utility. Otherwise the disk has to be divided anew, which erases it.

Afterwards the Mac shows a short menu at each start. Linux starts after three seconds; X starts Mac OS X, and 9 starts Mac OS 9 on the G4s that can. Holding Option at the chime shows every system as well.

Linux's own start-up menu, with other graphics modes and the kernel before the last update, comes at the first start and then hides. Hold Shift as the Mac starts to see it ([more](../updates/README.md#the-start-up-menu)).

### What it can't do

- Install on a disk on USB, FireWire or a SCSI card. The Mac's own disks only.
- Use a disk of more than 2 TB.
- On the older G4s, start from beyond the first 128 GB of a disk: their firmware can't read further. On a bigger disk the system goes below that line, and the rest becomes a partition of its own for everyone's files (`/home`).

## How it works

| File | What it does |
|---|---|
| `ppc-installer.c` | the window. It only asks and shows, and passes the answers on |
| `tips` | what the window tells while it installs, about a hundred lines: a few that always come first, then the others in a new order each time, one every 11 seconds. Some are only for a G4, a G5 or a Mac that keeps Mac OS X. New ones are welcome, one a line |
| `world.py` | the map, drawn by hand as coastlines, and turned into dots. `--check` compares it with the cities of the time zone list |
| `../system/root/usr/libexec/ppc/install` | does the work: `--probe` says what is there and changes nothing, `--answers` installs |
| `../system/root/usr/libexec/ppc/macos` | finds Mac OS X and Mac OS 9, and writes the start-up menu for them |
| `../system/init-disk` | the first program of an installed system: finds its disk and starts it |

- **On the disk:** an Apple partition map, a small HFS partition from which the firmware starts GRUB, and one ext4 partition with everything else. The first entry of GRUB's menu has the graphics that the installer itself was started with.
- **The disc is read to its end first.** If a spot can't be read, nothing has been changed yet.
- **Nothing is written unless it's still the disk that was chosen,** told by its serial number, size and the kernel's own count, not by its name.
- **The password** goes from the window to the installing program through a pipe, never on a command line.
- **From the running system** it takes the wireless networks that are known there, and AirPort Extreme's firmware if somebody fetched it.
- **On slow Macs nothing moves:** the window measures how long it takes to draw its background.
- What it did is in `/var/log/ppc-install.log`, also on the installed system.

`PPC_INSTALL=PROGRAM ppc-installer` uses another program in place of the one that does the work, to try the window without a Mac.

The disk part comes from G4 Linux's installer (`g4-install`, `g4-macos-boot`), GPL-2.0 or later, and so is everything here.
