# Plan: a complete, modern Linux for G4 and G5 Macs

Written 2026-12-24. Steps 2 and 4 of the [order of work](#order-of-work) are built and tried in an emulator: they were the 0.1.0 alpha. Step 3 followed with the 0.2.0 alpha, and the choice of the graphics driver with the 0.3.0 alpha. The 0.4.0 alpha [keeps the Mac cool](docs/cooling.md), and the 0.5.0 alpha [can be updated](updates/README.md): that is step 5. The 0.6.0 alpha has the browser and *Get Programs*: that is step 6. The [0.6.7 alpha](README.md#download) can make room beside Mac OS X, and has Bluetooth.

## In short

- **Programs:** use Debian's PowerPC packages, installed with `apt`. They are far more, and more up to date, than what G4 Linux offers.
- **Desktop:** XFCE, a light one. One switch chooses the style (Linux, Mac or Windows 11), another light or dark.
- **Keep** what works now: the one disc for G4 and G5, the kernels, the start-up menu, the start-up pictures with each generation's letters, and the installer.
- **Freeze** Debian at a date that we have tested, because its PowerPC edition changes every day and is sometimes broken for some days.

## Why Debian's packages

| | G4 Linux's packages | Debian for PowerPC (32-bit) |
|---|---|---|
| Size of its list | 821 packages, with their libraries | about 91,000 names, with their libraries |
| How current | G4 Linux 27, December 2026 | 75.5% of a PC's compiled packages are there in the same version, 84% in some version |
| Installed with | `g4 install` | `apt install`, or a window |
| Made for | G4 | any 32-bit PowerPC, so the same programs run on G4 and G5 |

Debian also has a 64-bit edition (ppc64), for the G5 only. It is a little more complete: 82.8% in the same version.

Both are unofficial ports: volunteers keep them going, and Debian doesn't promise that everything works.

**This plan uses the 32-bit edition on both Macs.** That means one set of programs, one disc and one set of tests. A G5 keeps its 64-bit kernel, as now.

## The programs

Looked up on 2026-12-24: 185 well-known programs that Debian has for a PC. Today `apt` could install **130** of them on 32-bit PowerPC and **151** on a 64-bit G5. `apt` worked this out from the public lists. It doesn't show that each program runs well.

| | There today, for G4 and G5 | Only 64-bit, for a G5 | Not there |
|---|---|---|---|
| Web | our own *Web*, NetSurf, Dillo, Links | GNOME Web, Konqueror | Firefox, Chromium, Falkon |
| Mail and chat | Claws Mail, Pidgin, Dino, WeeChat | Gajim | Thunderbird, Evolution, Geary, Telegram |
| Office | LibreOffice, AbiWord, Gnumeric, Scribus, Calligra, HomeBank, LyX | GnuCash | |
| Pictures | Inkscape, RawTherapee, Shotwell, gThumb, MyPaint, Tux Paint, ImageMagick | GIMP, Krita, FreeCAD | Blender, darktable, digiKam |
| Sound | Audacious, Rhythmbox, Strawberry, Ardour, Hydrogen, MuseScore | | Audacity, LMMS, Mixxx |
| Video | VLC, mpv, SMPlayer, HandBrake, Shotcut, OBS Studio, FFmpeg | Kdenlive, Pitivi | |
| Internet and files | FileZilla, qBittorrent, Deluge, Samba, CUPS, TigerVNC, Nextcloud | Transmission, Remmina, Syncthing | |
| Writing programs | GCC, Rust, Java 25, Python, Ruby, PHP, Git, Geany, Kate, Vim, Qt Creator, Lazarus | Emacs, Mono | Go, Node.js, VS Code, Docker |
| Games | SuperTux, SuperTuxKart, Wesnoth, OpenTTD, Freeciv, ScummVM, DOSBox, Doom, Quake 3, OpenArena, mGBA, Mednafen | RetroArch, OpenMW | 0 A.D., Luanti, Warzone 2100 |
| Tools | GParted, Disks, Synaptic, KeePassXC, Timeshift, Flatpak, htop | QEMU | Wine for PC programs, Snap |

### How the missing ones could be added

1. **Older or newer version:** some are only broken this week. A better date for the freeze brings them back.
2. **Build it ourselves:** GIMP, Transmission, Remmina, Audacity, Emacs and LMMS come first. They are ordinary C or C++ programs. GIMP and Audacity have failed on Debian's machines, so they need repairs.
3. **G4 Linux's own:** its sources are free (GPL), so its small Mac programs, its browser and its faster video player can be packed for Debian.
4. **Not realistic:** Chromium, VS Code, Docker, Go, and anything that needs Node.js on a G4. Wine can't run PC programs on a PowerPC.

### The browser is the weak spot

**Built on 2026-12-28, in [`web/`](web/README.md):** WebKit 2.52.6 with G4 Linux's repairs, and its browser, changed for this system. What stays true:

- G4 Linux's browser and Debian's PowerPC packages both use WebKit 2.52.6, a modern engine.
- Debian's next one, 2.54.6, no longer accepts processors with the PowerPC's byte order (big-endian).
- Firefox on Debian PowerPC is stuck at version 52 from 2017, which isn't safe to use on the web.
- Somebody has to go on bringing security fixes back to 2.52.6. Today G4 Linux does. This is the part most likely to age badly.

## The desktop

**XFCE** is the best fit. It is light, all of its parts are there for 32-bit PowerPC, and its panels can be moved about freely. All three styles then share one set of settings and programs.

**Tried on 2026-12-24 in QEMU:** a small Debian system for 32-bit PowerPC (355 packages) under the two kernels. The same disk contents reached the XFCE desktop on a G4 and on a G5, and its menu opened. It looks the same on both: `shots/plan-debian-xfce-qemu.png`.

| | G4 | G5 |
|---|---|---|
| Memory in use, desktop open, no programs | 89 MB | 101 MB |
| Files kept in memory, partly given back when memory runs short | 328 MB | 331 MB |

That was a bare system: no wallpaper, sound, network manager or login window, so the finished one will need more. It also ran without XFCE's own file manager and desktop icons, because Debian's packages of those two don't install on PowerPC today. The alpha uses PCManFM for both.

G4 Linux's own desktop looks very good, but it can only be Mac-like. It stays on the [earlier disc](docs/installer-disc.md), and our Mac style uses its light and dark theme.

### Three styles, each light and dark

| | Linux | Mac | Windows 11 |
|---|---|---|---|
| Bar | one bar at the bottom: menu, windows, clock | menu bar at the top with the program's own menus, Dock at the bottom | taskbar at the bottom, icons in the middle, clock on the right |
| Start menu | list with search (Whisker) | program grid from the Dock | centred panel: search, pinned programs, power button |
| Window buttons | right | left, three round ones | right, flat, with rounded windows |
| Windows and icons | Greybird, elementary | G4 Linux's theme, WhiteSur icons | Fluent theme and icons |
| Parts needed | all in Debian | all in Debian but the theme | taskbar and menu in Debian; the menu has to be made to look and sit like that |

**Built on 2026-12-24, in `styles/`,** and pictured on emulated Macs: all six looks on a G5, and one of each style on a G4, changing from one to the next while the desktop runs, also with programs open. The window *Appearance* does it with a click, and can change to dark in the evening and back in the morning by itself. They are on the alpha disc, with the program finder (Synaptic). Still missing: the looks for LibreOffice and Qt programs. Round corners and shadows are drawn by the processor; how fast that is on a real Mac has to be seen, and they can be turned off.

- **One settings window, "Appearance":** three pictures for the style, one switch for light or dark, and "dark in the evening". It changes at once, without logging in again.
- **Only the letters while starting:** no version name under them, on a G4 either. For that, a G4 gets this project's start-up picture too, no longer G4 Linux's own.
- **The Mac's own letters everywhere:** the login window, the menu and "About This Mac" show G3, G4 or G5 like the start-up picture.
- **Every program follows:** GTK and Qt programs, LibreOffice and window frames all get the same colours.
- **Old graphics chips:** see-through and blurred parts are off by default, until real Macs have shown how fast their chips draw them.
- **No logos, icons or fonts of Apple's or Microsoft's.** The styles only look alike. The themes named here are free ones: Fluent and WhiteSur icons are GPL, and Microsoft's own Fluent symbols are published under the MIT licence.

## Keeping it working

Two things on Debian's PowerPC lists were broken on 2026-12-24: XFCE's file manager (Thunar) and its desktop background program. Their two halves had different versions. That is normal there and is repaired after some days.

1. **A tested date:** Debian keeps dated copies of its PowerPC packages, several a day. Our system uses one date, and moves to a newer one only after a test.
2. **Our own small package source**, signed with our own key: kernels for G4 and G5, the styles, repaired programs, the browser.
3. **Automatic test for each new date:** build the disc, start it on an emulated G4 and G5, install it, open the main programs.
4. **A copy of our own** if many people use it, since Debian's dated archive isn't meant for that.

## Order of work

| Step | What | Finished when |
|---|---|---|
| 1 | Try the alpha on a real G4 and a real G5 | the self-test's result is there: screen, fans, disks, network |
| 2 | Debian under our kernels, with XFCE, on the one disc | an emulated G4 and G5 both reach the desktop, and `apt install` works: **done** |
| 3 | Our [installer](installer/README.md) for that system | both start from their own disk, alone and beside Mac OS X: **done**, in QEMU |
| 4 | The three styles, light and dark, with the Appearance window | pictures of all six, on both: **done**, but for LibreOffice and Qt programs |
| 5 | Dated packages and our own [signed package source](updates/README.md) | an update from one date to the next works: **done**, in QEMU |
| 6 | [Browser](web/README.md), and a [window for finding programs](programs/README.md) | web pages, video and mail work on a G4 with 1 GB: **done**, in QEMU |
| 7 | The missing programs, GIMP first | each one is opened and used, not only installed |
| 8 | Sound, sleep, Wi-Fi, 3D and the G3 | later. 3D is [chosen by itself](graphics/README.md) now, but only the GeForce2 MX was tried, in an emulator; the G3 is left out for now |

Step 1 matters most, because nothing here has run on a real Mac yet.

## From alpha to beta

The installer, the updates, the programs and the styles are far enough. What a beta still needs is proof on real Macs, so it comes when these four are done:

| | What | Finished when |
|---|---|---|
| 1 | Graphics on a real G5 with a Radeon | its own driver runs by itself, with full colour and 3D from the graphics chip. *Since the update 0.6.3 the driver starts by itself on the iMac G5 of 2005 too* |
| 2 | A real G4 | the system is installed on it, and its self-test finds no fault |
| 3 | Sound and Wi-Fi on a real Mac | sound is heard, and a web page opens over Wi-Fi, or this page says what the Mac needs for it |
| 4 | A new disc | it has all updates up to then, a list of the known faults, and the names of the real Macs that it has run on |

Points 1 and 3 bring a part of step 8 forward. Sleep, the G3 and the missing programs can come after the beta.

Known faults so far, for the list in point 4:

- **The power button** of an iMac G5 does nothing while Linux runs, whatever the settings say: the chip that watches it (SMU) doesn't tell Linux, as the kernel's `drivers/macintosh/smu.c` notes too. Shut down from the menu instead. Whether the chip answers when it is asked is still to be tried.
- **AirPort Extreme** needs Broadcom's firmware, which isn't free and so isn't on the disc. *Update This Mac* offers it since 0.6.5 ([how](docs/wifi.md)); no real card has been tried yet. The installer doesn't offer it yet. The very first of these cards (802.11 core of revision 2 or 4) need the driver `b43legacy` and a file of its own. Neither kernel has that driver yet.
- **The first AirPort cards** (802.11b) have no driver in Linux 7.3.9 any more: `orinoco` was taken out.
- **The camera of the last iMac G5** needs `isight.fw`, a part of Apple's own driver, and a kernel module that ours don't have yet. The file may not be passed on, only taken from the Mac's own copy of Mac OS X.

## To decide later

- **A name for the system.** Its working name is *project0G*. The disc and this page are called PPC-Mac-Linux until the name is settled.
- **The smallest Mac:** for example 512 MB of memory as the least, and 1 GB as advised. LibreOffice and the browser need the 1 GB.

## Not certain

- How fast all this feels on a real G4. An emulator can't tell.
- Debian's packages are made for every PowerPC, so they use a G4's AltiVec only where a program looks for it by itself. Debian's FFmpeg doesn't: it is built without. [video/](video/README.md) has one that does.
- How long volunteers keep Debian's 32-bit PowerPC edition going.

## Sources

- Debian's package lists, read 2026-12-24: [powerpc and ppc64](https://deb.debian.org/debian-ports/dists/sid/main/), [PC](https://deb.debian.org/debian/dists/sid/main/)
- [Debian's build pages](https://buildd.debian.org/status/package.php?p=gimp&suite=sid), for why a program is missing
- [Debian's dated copies](https://snapshot.debian.org/archive/debian-ports/), the newest from 2026-12-24
- [Debian's list of ports](https://www.debian.org/ports/)
- Themes: [Fluent](https://github.com/vinceliuice/Fluent-gtk-theme), [Fluent icons](https://github.com/vinceliuice/Fluent-icon-theme), [WhiteSur icons](https://github.com/vinceliuice/WhiteSur-icon-theme), [Microsoft's Fluent symbols](https://github.com/microsoft/fluentui-system-icons)
