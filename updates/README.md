# Updates for an installed Mac

An installed Mac gets newer versions with *Update This Mac* in the menu, or with `sudo ppc-update` in a terminal. It looks for new versions, says what they are, asks, and installs them. Nothing is looked for or installed by itself.

## The window

*Update This Mac* opens a window with the start-up picture in small. The Mac's own letters, G4 or G5, fill with colour as the update goes on: two fifths for fetching, the rest for installing.

- **Looking** needs no password. Installing asks for an administrator's.
- **You can close the window** while it installs. The update goes on, and a message says when it is done. If the Mac should be restarted, the window comes back.
- **Restarting or switching off from the menu** is held back until the update is done.
- **In the terminal,** `sudo ppc-update` works as before.

On a Mac with 0.5.0 or 0.6.0, *Update This Mac* still opens the terminal one last time. The window comes with that update.

## Where updates come from

| Source | What | Changes |
|---|---|---|
| This project's own | kernels, graphics drivers, cooling, start-up pictures, styles, and the two lists of sources themselves | whenever there is a new version |
| A dated copy of Debian's PowerPC edition | all other programs | only when an update of ours names a newer date, after a test |

Both are signed. The disc has the keys, and `apt` refuses a list that isn't signed with them, or a package that isn't exactly the one on the list.

If Debian's server doesn't answer, this project's own updates still come through.

## The packages

| Package | What is in it |
|---|---|
| `ppc-update` | the two addresses, the key, the program `ppc-update`, and who may use it. The window isn't in it, so that it works on any Mac, whatever is broken there |
| `ppc-base` | start-up pictures, cooling, choice of the graphics driver, self-test, how the Mac starts, disks from other systems, and `files`, which gets what the hardware needs and may not be passed on |
| `ppc-graphics` | Mesa, Mesa Amber and the screen drivers. Debian's files of the same names move to `/usr/lib/ppc/debian`, and come back if the package is removed |
| `ppc-video` | [FFmpeg's libraries with AltiVec](../video/README.md), for the film player and the browser. Debian's are kept in the same way |
| `ppc-firmware` | programs for Radeon chips and for USB adapters (Wi-Fi, Bluetooth, serial port, network), in the folder that the kernel searches first |
| `ppc-styles`, `ppc-icons` | the three looks, and this system's windows, *Update This Mac* among them. The 80,000 icons are apart, because they seldom change |
| `ppc-webkit`, `ppc-web` | [the browser](../web/README.md): its engine, and the window around it. The engine takes the place of Debian's |
| `ppc-programs` | [Get Programs](../programs/README.md), with its list |
| `ppc-benchmark` | [Benchmark](../bench/README.md), how fast this Mac is |
| `ppc-kernel-VERSION` | one kernel with its modules and start-up archive |
| `ppc-kernel-g4`, `ppc-kernel-g5` | empty: each needs the newest kernel for its kind of Mac |
| `ppc-system` | empty: needs all the others, so that a new part comes along by itself |

## A new kernel never replaces the old one

Each kernel has its own folder, `/boot/VERSION`. The start-up menu only knows two links: `/boot/now`, and `/boot/before` for the entry *start with the kernel before the last update*. An update puts the new kernel beside the old one and then changes the link in one step. So a power cut leaves the old kernel or the new one, never none.

If a new kernel doesn't start, choose that last entry (if the arrow keys do nothing in the menu, Control-E goes to the last entry, Control-N one down). Older kernels than these two are removed. The kernel that the Mac runs with during an update is always kept.

## The start-up menu

Since 0.6.6 an installed Mac starts without showing it.

- **Hold Shift** as the Mac starts, and the menu comes. GRUB has no way to see Shift alone, so a small part of our own, [`live/ppckeys.c`](../live/ppckeys.c), asks the Mac's firmware which keys are down, as Mac OS X's own start program does.
- **If the firmware can't tell,** the Mac waits three seconds without a menu. Press *Esc* then to see it.
- **After a new kernel** the menu shows itself for four seconds, until that kernel has brought the Mac to its desktop once.
- **To have it each time:** *Starting Up* in the menu, or `sudo /usr/libexec/ppc/starting menu shown` in the terminal.
- **A menu that you changed by hand** stays as it is, and shown.

**With which graphics?** The installer puts the entry first that has the graphics the disc was started with, because those are known to work. Who had to start the disc with *safe graphics* or *without 3D* therefore stayed without 3D, unless they held Shift at each start. Since 0.6.8:

- *Starting Up* has a choice: *With 3D*, *Without 3D*, *Safe graphics*. In the terminal: `sudo /usr/libexec/ppc/starting graphics auto` (or `2d`, `safe`). It moves that entry to the top of the menu, and the entry for the kernel before the last update starts like it.
- When such a Mac was started with 3D from the menu and its desktop has stood for 40 seconds, it asks once: *Start like this from now on?* It doesn't ask if X had to fall back on safe graphics.
- If the choice wasn't tried yet, the menu shows itself at the next start, for two or four seconds, until the Mac has reached its desktop. So if the screen stays dark, switch the Mac off and on, and choose another entry.
- An entry that this Mac needs, such as *Mac mini with a DVI screen that stays dark*, is kept if the Mac was started from it.

The choice between Linux and Mac OS X comes before that, and is as it was.

**The screen is black** while GRUB starts, since 0.6.7. Before that it stayed white or grey, because a Mac's firmware leaves it so, and GRUB clears it with the firmware's own colour. A second small part of our own, [`live/ppcblack.c`](../live/ppcblack.c), makes that colour black, in the words that Linux's old start program *yaboot* used on real Macs. What the Mac shows before it reads anything from the disk is its own. On an installed Mac that includes GRUB's first moments; the [disc](../README.md#download) is black from its first line on.

## Files that this Mac's hardware needs

Some parts of a Mac have a processor of their own, and its program isn't free software. What may be passed on is in `ppc-firmware`. What may not is offered by *Update This Mac*, each file with a line that says so and a tick. At the moment that is one: Broadcom's program for [AirPort Extreme](../docs/wifi.md).

- `/usr/libexec/ppc/files look` compares the cards in the Mac with the files that are there. `files get NAME` fetches one from three places in turn, or takes it from a USB stick, checks its SHA-512 sum, cuts out what the card needs, puts it in its place and starts the driver anew.
- `ppc-update` only speaks of files to a window that asks for them (`--files`), and only fetches them then. In the terminal, `ppc-update` asks about them separately.
- If the file can't be had, the update still goes through. If the update source can't be reached, a file on a stick is offered all the same.

## If something goes wrong

- **The power went off during an update:** start `ppc-update` again. It finishes what was begun, and puts a package that was cut off halfway in anew. If that fails, it first fetches a newer version of itself, which may bring the cure.
- **It would remove a program that came with the system:** then it stops and changes nothing.
- **You changed a list of sources** in `/etc/apt/sources.list.d`: then yours stays, and `ppc-update` says so each time.
- **Less than 600 MB are free** on the disk: then it doesn't begin.
- **HTML mail still looks plain** on a Mac that was installed before 0.6.0: `sudo apt install claws-mail-litehtml-viewer`, then load that plugin in Claws Mail, under *Configuration*, *Plugins*.
- **What happened** is in `/var/log/ppc-update.log`.

## What was tried

In QEMU.

**The window,** on 29 December 2026, with a key made for the test and a list on the same computer. A G4 in the Linux look and a G5 in the Mac look went from 0.6.0 to 0.6.1, which brings the window, and then through the window to a pretended 0.6.2 with a new kernel:

- Both filled their letters up to the end, restarted from the window's button and came up with the new kernel. Their self-tests were all right.
- With the password refused, nothing was changed, and the window said so.
- With the window closed in the middle, the update went on. The menu brought the same window back, at the right percentage. Closed again, it came back by itself at the end, because of the restart.
- After *Later* instead of *Restart*, the next look for updates still asked for the restart.
- A restart in the middle of the update was refused.

With a program that only pretended to update, the message at the end of a closed window came up too. The bench (step 4 below) ran with the packages of 0.6.1 and the pretended 0.6.2: all of its 69 checks were all right.

**0.6.2, the Mac's name on the start-up picture,** on 29 December 2026: a G4 and a G5 started with it, the G5 also with 256 colours. Their self-tests were all right, and so were the 69 checks of the bench.

**0.6.3, new kernels, the program Benchmark and a quicker desktop,** on 29 December 2026, with a key made for the test and a list on the same computer: a G4 and a G5 went from 0.6.0 straight to it, in 11 minutes each, and started with the new kernels. The bench was all right in all of its 69 checks, a Mac installed from 0.4.0 among them.

**0.6.4, films with AltiVec,** on 30 December 2026, with a key made for the test and a list on the same computer: a G4 and a G5 went from 0.6.0 straight to it, the G4 in three and a half minutes, the G5 in two. Films played with the new libraries. Both restarted from their own disks, and their self-tests were all right. The bench went from 0.6.3 to it: all of its 69 checks were all right, a Mac installed from 0.4.0 among them. [More tests](../video/README.md#tests)

**0.6.5, files for a Mac's hardware,** on 30 December 2026, with a key made for the test and a list on the same computer. A G4 and a G5 had a make-believe AirPort Extreme card, which starts Broadcom's program but can't send or receive:

- The G4 went from 0.6.4 to 0.6.5 (2 MB, under seven minutes), the G5 from 0.6.3 (25 MB, ten minutes). Then *Update This Mac* said on both that one more file is needed.
- The G4 fetched it from GitHub, the G5 took it from a USB stick, without a network. On both the driver started with it at once, without a restart, and Wi-Fi was there. After a restart it was there again on both, and both self-tests were all right.
- With one of the very first cards, the G4 said that there is no driver for it, and offered nothing.
- The G5 showed an older fault: on a slow start, the program that opens USB sticks gave up waiting for the one that says who may, and then opened none until the next start. Since 0.6.5 it starts after that one.

The bench has 28 new checks, 25 of them about these files: a damaged one, one from a stick, no network, a card without a driver. All of its 97 were all right, a Mac installed from 0.4.0 among them.

**0.6.6, disks from other systems and how the Mac starts,** on 30 December 2026, with a key made for the test and a list on the same computer. A G4 and two G5s went from 0.6.3 to it: 26 MB, four to nine minutes.

- **Disks:** both read and wrote NTFS, FAT32, exFAT, HFS and HFS+, and read what the other had written ([more](../docs/disks.md#what-was-tried)).
- **The start-up menu** stayed hidden on both. On the G4, a Shift key that was marked as held in the emulated firmware brought the menu, the left one and the right one. The G5's emulated firmware can't tell, and there the menu came with *Esc*. After a new kernel the menu showed itself. A real Shift key on a real Mac hasn't been tried.
- **Automatic login:** switched on in the window on one G5, with the password, and with the program behind it on the other two. All three then went straight to the desktop, one in each of the three looks.
- **About This Mac:** all 3,143 names of ATI's and NVIDIA's chips in the list of `lspci` fit now.

The bench has 18 new checks. All of its 115 were all right, a Mac installed from 0.4.0 among them. So were the self-tests of a G4 and a G5.

**0.6.7, Bluetooth and a black start,** on 30 December 2026, with a key made for the test and a list on the same computer:

- A G4 and a G5 went from 0.6.6 to it: 3 MB on the G4, under eight minutes; 15 MB on the G5 with its new kernel, six minutes.
- Another G4 and G5 went from 0.6.3 straight to it: 27 and 40 MB, 12 and 11 minutes with four Macs at once on one PC.
- On a G4 and a G5, keyboards and mice were paired, typed and moved, and logged in after a restart ([more](../docs/bluetooth.md#what-was-tried)).
- **The black start** was tried on screens with 256 colours, which the firmware had made light. It came on both, with the menu hidden and shown.

The bench has 25 new checks. All of its 140 were all right, a Mac installed from 0.4.0 among them. So were the self-tests of all four Macs.

**0.6.8, which graphics a Mac starts with,** on 30 December 2026, with a key made for the test and a list on the same computer:

- A G4 and a G5 went from 0.6.3 straight to it: 27 and 39 MB, under eight minutes on each. Both then got the start-up menu that the installer writes when the disc was started *without 3D*.
- The G4 was started with 3D from the menu. Its desktop asked whether to start like this from now on, and after *Start like this* and the password it did, with the menu hidden and no key held. It didn't ask again.
- The G5 started without 3D and asked nothing. *With 3D*, chosen in *Starting Up*, brought the menu at the next start by itself, once, and then the desktop with 3D.
- *Safe graphics* did the same on the G4.
- These were the choices in the menu, not a graphics chip: in the emulator the processor draws 3D.

The command was also tried on 1758 combinations of a menu, a way it was started and a choice. The bench has 20 new checks. All of its 157 were all right, a Mac installed from 0.4.0 among them. So were the self-tests of both Macs.

**0.6.9, wallpapers, a screen saver and a cooler PowerBook,** on 31 December 2026, with a key made for the test and a list on the same computer:

- A G4 and a G5 went from 0.6.8 to it: 3.8 MB.
- On both the green rain came after a minute without hands, and went at a key or a movement. While a program asked for the screen to stay on, as film players do, it stayed away. In the emulator it takes a third of a G5's processor and over half of a G4's, at the lowest priority.
- Debian's own build of the rain was red on both: the program mixes up the colours on a processor with this byte order. This system's is repaired.
- On the G5 all six looks hung their chosen wallpaper, changed while the desktop ran.
- The fan that starts earlier on PowerBooks and iBooks: tried with a simulated fan chip only, also with a wrong chip, one that doesn't answer and one that is warm. In each of these the driver's own values stayed. The 23 simulated Macs of `system/test-cooling.py` were all right.

The bench has 15 new checks. All of its 175 were all right, a Mac installed from 0.4.0 among them. So were the self-tests of both Macs. After it was published, a G4 went to it from 0.6.8 and a G5 from 0.6.7, both from GitHub: under five minutes, self-tests all right.

**0.6.10, sending Benchmark's scores,** on 31 December 2026, with a key made for the test and a list on the same computer:

- A G4 and a G5 went from 0.6.8 to it.
- The page of the table answered both under its public address. It refused the scores, as it should: they came from an emulated Mac.
- With another page in its place: one that woke up only after most of a minute got the scores once, not twice. With one that never answered, the program said so and kept the scores.

All 175 checks of the bench were all right, and so were the self-tests of both Macs.

**With the real key and the real address,** on 28 December 2026:

- A G4, installed from the published 0.4.0 alpha, went to 0.5.0 with the [three commands below](#a-mac-that-was-installed-from-a-disc-before-050), in under eight minutes. After the restart, its self-test was all right.
- A G5, installed from the 0.5.0 alpha, looked for updates and found that it is up to date. Its self-test was all right.
- The same G4 went on from 0.5.0 to 0.6.0: 75 MB, 17 minutes. After the restart, its self-test was all right, and it said that it is up to date.

And on 29 December:

- A G5 went from 0.6.0 to 0.6.1 with `ppc-update`. The new window, opened from the menu, then said that it is up to date. After a restart, its self-test was all right.
- For a system as it is on the 0.6.0 disc, `apt` wants to fetch the three new packages and no others: 1.2 MB.
- A G5 went on from 0.6.1 to 0.6.2. After the restart, the start-up picture had the name, and its self-test was all right.
- For a system from the 0.6.0 disc that has 0.6.1, `apt` wants to fetch one package: 0.4 MB.

And on 30 December: a G4 and a G5 went from 0.6.0 straight to 0.6.3, the G4 with 41 MB in nine minutes, the G5 with 30 MB in under eight. Both started with their new kernels, and their self-tests were all right. The same two then went on to 0.6.4: 23 MB, five minutes on the G4 and four on the G5. Films played with the new libraries, a second look found nothing more, and after a restart both self-tests were all right.

Then a G4 and a G5 went from 0.6.3 to 0.6.5: 25 MB, about five minutes on each. Both had the make-believe AirPort Extreme card and got its file from GitHub, the G4 in the window, the G5 in the terminal. The driver started with it at once. After a restart Wi-Fi was there again on both, and both self-tests were all right.

A G4 and a G5 also went from 0.6.3 straight to 0.6.6: 26 MB, seven minutes on the G4 and six on the G5. Afterwards both were up to date, and their self-tests were all right. After 0.6.7 was published, a G4 and a G5 went from 0.6.3 to that as well: 27 and 39 MB, about six minutes on each, and again both self-tests were all right. The same with 0.6.8: 27 and 39 MB, under eight minutes on each. A G4 that had 0.6.7 fetched 1.3 MB for it. All three self-tests were all right.

**From 0.5.0 to 0.6.0,** the same day, with the real key, but from a list on the same computer: a G4 and a G5 that were installed from 0.5.0 got the browser, *Get Programs* and about 40 packages of Debian's that these need. That was 64 MB on the G4 and 75 MB on the G5, which also got two fonts added in between, and took 12 minutes in the emulator. Both started again. The G5's self-test was all right, and so was that of a G4 installed anew from the 0.6.0 disc. Without a network, `ppc-update` said that the updates couldn't be reached, and changed nothing.

The bench (step 4 below) ran with the packages of 0.6.0 too, and a pretended 0.6.1 after them. There a system of the 0.4.0 alpha went straight to it as well.

**The rest** the day before, with a key made for the test and a list on the same computer:

| What | G4 | G5 |
|---|---|---|
| Installed from the disc, then new parts and a new kernel | yes, starts with the new one | the same |
| The menu's *kernel before the last update* | starts with the old one | the same |
| Debian's programs from 23 to 27 December (43 newer ones, the C library among them), with another new kernel | yes, with three "power cuts" on the way. After a repair, the self-test is all right | yes, also after the repair; the self-test is all right |
| *Update This Mac* from the menu | not tried | yes |

**The power cuts:** the emulated G4 was switched off dead while the C library was being replaced, while a kernel was being written, and while that kernel was being set up. Each time it started again and the next `ppc-update` went on. In the bench (step 4 below) the update was also broken off at twelve other moments.

**The repair:** every disc up to 0.4.0 has a link in the wrong place, `/etc/locale.conf`. So no language is set there, and Debian's package `locales` can't be updated. `ppc-update` puts that right on a Mac that has it. To find more faults of that kind, all 770 packages of the disc were installed over themselves: no other one failed, and nothing that this project changed was lost.

## A Mac that was installed from a disc before 0.5.0

In a terminal, on the installed Mac:

    curl -LO https://github.com/KurdtNervanna/PPC-Mac-Linux/releases/download/updates/ppc-update_0.5.0_all.deb
    sudo apt install ./ppc-update_0.5.0_all.deb
    sudo ppc-update

The kernel that the Mac had becomes the one "before the last update".

## How the window and the program work together

[`ppc-update-window.c`](ppc-update-window.c) only asks and shows. It starts `ppc-update --look --report`, then `ppc-update --yes --report`, both through `pkexec`, and reads one line at a time: `Installing 40`, `item ppc-web the web browser`, `done kernel`. The top of [`ppc-update`](../system/root/usr/bin/ppc-update) lists all of them. A window passes over words that it doesn't know, because it may be older than the program.

To try it on any Linux PC, set `PPC_UPDATE` to a program that says such lines.

## Making the source

In the build container, as for [the disc](../README.md#building-it):

1. Raise `version`. A package whose contents didn't change keeps its old number, so nobody fetches it again.
2. `system/disc.sh parts FOLDER`, then `updates/packages.sh FOLDER PUBLISHED`, where PUBLISHED is a copy of the source that Macs use now. It refuses a changed kernel under an old name: give the G5's a new `CONFIG_LOCALVERSION`. The G4's is named in `build/g4-kernel.sh`.
3. `updates/source.sh FOLDER/own NEW` makes and signs the list, with the secret key in the folder that `GNUPGHOME` names. It is not in this repository. `key.pgp` is its public half; the fingerprint is `A162 CDCE A3B3 1BAC B5AF 6988 168F 8842 9EB9 E475`.
4. `updates/test.sh` tries the update without starting a Mac: a wrong signature, a damaged package, an update broken off in the middle, Debian's files under ours, a Mac from an older disc.
5. Then the same update on an emulated G4 and G5 that were installed from the last disc.
6. Upload to the GitHub release `updates`: the packages first, then `Packages` and `Packages.xz`, and `InRelease` last. Leave the packages of the list before there, for Macs that are fetching just then, and `ppc-update_0.5.0_all.deb` for ever, for Macs from an older disc.

For a newer date of Debian's, change `system/date` as well. That takes a test of the whole system, because it changes programs that aren't ours.

The secret key must be kept safe and copied to a second place. If it is lost, installed Macs can't be sent any more updates. If somebody else gets it, they can send their own.
