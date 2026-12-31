# The three looks

Linux, Mac and Windows 11 style, each light and dark, for the XFCE desktop of the alpha disc (see [the front page](../README.md)).

![The six looks on an emulated G5](../shots/styles-g5-qemu.png)

Pictures from an emulated G5 (32-bit Debian for PowerPC under this project's kernel). `../shots/styles-menus-qemu.png` shows the menus, and the letters on a G5 and a G4; `../shots/styles-appearance-qemu.png` the window *Appearance*.

- `ppc-style linux|mac|windows light|dark` changes the look at once, also with programs open: panels, window frames, programs, icons, font, terminal and wallpaper.
- `ppc-set` hands XFCE's settings service everything that changes, in one go. So the open programs load their look once, not once for each setting, and only the panel is started again.
- `ppc-appearance` is the window *Appearance*, in Settings and in the menus: a picture for each style (drawn by `pictures.h`, which the [installer](../installer/README.md) uses too), a switch for dark, and *Dark in the evening* with its two hours. It calls `ppc-style`.
- `ppc-energy` is the window *Energy and Temperatures*: the processor's speed (automatic, highest, reduced), every temperature with the point where the Mac slows itself down, and the fans. It shows what the service `ppc-cooling` writes ([how it keeps the Mac cool](../docs/cooling.md)).
- `ppc-evening` runs from the login to the logout and looks at the clock once a minute, for *Dark in the evening*. Light or dark chosen by hand stays until the next of the two hours. The login runs `ppc-evening now` before the desktop starts (`../system/root/etc/X11/Xsession.d/60ppc-desktop`).
- `ppc-update-window`, the window *Update This Mac*, is built here too, from [`../updates`](../updates/README.md#the-window). It draws the letters with `letters.h`, as the installer does.
- `ppc-start` is the Windows 11 style's start menu, with `--grid` the Mac style's program grid, and with `--about` the window "About This Mac". It shows the Mac's own letters: G3, G4 or G5.
- `all.css` is what all six looks need. So far it makes Claws Mail readable in the dark ones: white paper under HTML mail, which it always writes in black, and dark rows in its lists.
- XFCE's own page *Appearance* is hidden (`/usr/local/share/applications`): it would be a second one of that name, and the next change of style would undo it. `xfce4-appearance-settings` still opens it.
- Each style has three wallpapers, each for light and for dark: `ppc-style picture 1|2|3`, or a click in *Appearance*. The choice is kept for each style.
- `ppc-saver` is the screen saver. It has no timer of its own: the X server says when nobody has touched keyboard and mouse for the time set, and lends a window over everything. `ppc-saver` starts `xmatrix` in it, from Jamie Zawinski's XScreenSaver, at the lowest priority and with 16 pictures a second, and ends it at the first key or movement. It needs no 3D. Films that ask for the screen to stay on aren't interrupted. The screen itself switches off after the saver (30 minutes, 15 on a battery; *Power Manager* changes that). It doesn't lock the screen.
- `build.sh` puts everything together from these files and the free themes below. `panels.py`, `xfwm4.py`, `wallpapers.py` and `icons.sh` make the panels, the window frames, the wallpapers and the icon sets.

| Part | From | Licence |
|---|---|---|
| Linux style: theme, icons | Debian's greybird-gtk-theme and elementary-xfce-icon-theme | GPL-2.0 or later with parts under CC BY-SA 3.0; GPL-3.0 or later, LGPL-2.0 or later and CC BY-SA 2.0 |
| Mac style: programs' theme, icons | G4 Linux, with WhiteSur icons by Vince Liuice | see G4 Linux's CREDITS; GPL-3.0 |
| Windows 11 style: theme, icons | Fluent GTK theme and Fluent icon theme by Vince Liuice | GPL-3.0 |
| The letters G3, G4 and G5 (`marks/`) | G4 Linux's mark, with another digit for the G3 and G5 | CC BY-SA 4.0 |
| The screen saver `xmatrix` | Jamie Zawinski, XScreenSaver 6.09, built by `saver/build.sh` with one repair: on a PowerPC its rain was red | a free licence of its own, `copyright.xscreensaver` |
| Everything else here, with the wallpapers | this project | GPL-2.0 or later |

No logos, icons or fonts of Apple's or Microsoft's are used: `icons.sh` also takes makers' logos out of the free icon sets.
