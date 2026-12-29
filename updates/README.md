# Updates for an installed Mac

An installed Mac gets newer versions with *Update This Mac* in the menu, or with `sudo ppc-update` in a terminal. It looks for new versions, says what they are, asks, and installs them. Nothing is looked for or installed by itself.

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
| `ppc-update` | the two addresses, the key, and the program `ppc-update` |
| `ppc-base` | start-up pictures, cooling, choice of the graphics driver, self-test |
| `ppc-graphics` | Mesa, Mesa Amber and the screen drivers. Debian's files of the same names move to `/usr/lib/ppc/debian`, and come back if the package is removed |
| `ppc-firmware` | programs for Radeon chips and USB Wi-Fi adapters, in the folder that the kernel searches first |
| `ppc-styles`, `ppc-icons` | the three looks. The 80,000 icons are apart, because they seldom change |
| `ppc-webkit`, `ppc-web` | [the browser](../web/README.md): its engine, and the window around it. The engine takes the place of Debian's |
| `ppc-programs` | [Get Programs](../programs/README.md), with its list |
| `ppc-kernel-VERSION` | one kernel with its modules and start-up archive |
| `ppc-kernel-g4`, `ppc-kernel-g5` | empty: each needs the newest kernel for its kind of Mac |
| `ppc-system` | empty: needs all the others, so that a new part comes along by itself |

## A new kernel never replaces the old one

Each kernel has its own folder, `/boot/VERSION`. The start-up menu only knows two links: `/boot/now`, and `/boot/before` for the entry *start with the kernel before the last update*. An update puts the new kernel beside the old one and then changes the link in one step. So a power cut leaves the old kernel or the new one, never none.

If a new kernel doesn't start, choose that last entry (if the arrow keys do nothing in the menu, Control-E goes to the last entry, Control-N one down). Older kernels than these two are removed. The kernel that the Mac runs with during an update is always kept.

## If something goes wrong

- **The power went off during an update:** start `ppc-update` again. It finishes what was begun. If that fails, it first fetches a newer version of itself, which may bring the cure.
- **It would remove a program that came with the system:** then it stops and changes nothing.
- **You changed a list of sources** in `/etc/apt/sources.list.d`: then yours stays, and `ppc-update` says so each time.
- **Less than 600 MB are free** on the disk: then it doesn't begin.
- **HTML mail still looks plain** on a Mac that was installed before 0.6.0: `sudo apt install claws-mail-litehtml-viewer`, then load that plugin in Claws Mail, under *Configuration*, *Plugins*.
- **What happened** is in `/var/log/ppc-update.log`.

## What was tried

In QEMU. No real Mac has been updated yet.

**With the real key and the real address,** on 28 December 2026:

- A G4, installed from the published 0.4.0 alpha, went to 0.5.0 with the [three commands below](#a-mac-that-was-installed-from-a-disc-before-050), in under eight minutes. After the restart, its self-test was all right.
- A G5, installed from the 0.5.0 alpha, looked for updates and found that it is up to date. Its self-test was all right.
- The same G4 went on from 0.5.0 to 0.6.0: 75 MB, 17 minutes. After the restart, its self-test was all right, and it said that it is up to date.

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

## Making the source

In the build container, as for [the disc](../README.md#building-it):

1. Raise `version`. A package whose contents didn't change keeps its old number, so nobody fetches it again.
2. `system/disc.sh parts FOLDER`, then `updates/packages.sh FOLDER PUBLISHED`, where PUBLISHED is a copy of the source that Macs use now. It refuses a changed kernel under an old name: give it a new `CONFIG_LOCALVERSION`.
3. `updates/source.sh FOLDER/own NEW` makes and signs the list, with the secret key in the folder that `GNUPGHOME` names. It is not in this repository. `key.pgp` is its public half; the fingerprint is `A162 CDCE A3B3 1BAC B5AF 6988 168F 8842 9EB9 E475`.
4. `updates/test.sh` tries the update without starting a Mac: a wrong signature, a damaged package, an update broken off in the middle, Debian's files under ours, a Mac from an older disc.
5. Then the same update on an emulated G4 and G5 that were installed from the last disc.
6. Upload to the GitHub release `updates`: the packages first, then `Packages` and `Packages.xz`, and `InRelease` last. Leave the packages of the list before there, for Macs that are fetching just then, and `ppc-update_0.5.0_all.deb` for ever, for Macs from an older disc.

For a newer date of Debian's, change `system/date` as well. That takes a test of the whole system, because it changes programs that aren't ours.

The secret key must be kept safe and copied to a second place. If it is lost, installed Macs can't be sent any more updates. If somebody else gets it, they can send their own.
