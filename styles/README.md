# The three looks

Linux, Mac and Windows 11 style, each light and dark, for the planned XFCE desktop (see `../PLAN.md`). They are not on the present disc.

![The six looks on an emulated G5](../shots/styles-g5-qemu.png)

Pictures from an emulated G5 (32-bit Debian for PowerPC under this project's kernel). `../shots/styles-menus-qemu.png` shows the menus, and the letters on a G5 and a G4.

- `ppc-style linux|mac|windows light|dark` changes the look at once, also with programs open: panels, window frames, programs, icons, font, terminal and wallpaper.
- `ppc-start` is the Windows 11 style's start menu, with `--grid` the Mac style's program grid, and with `--about` the window "About This Mac". It shows the Mac's own letters: G3, G4 or G5.
- `build.sh` puts everything together from these files and the free themes below. `panels.py`, `xfwm4.py`, `wallpapers.py` and `icons.sh` make the panels, the window frames, the wallpapers and the icon sets.

| Part | From | Licence |
|---|---|---|
| Linux style: theme, icons | Debian's greybird-gtk-theme and elementary-xfce-icon-theme | GPL-2.0 or later with parts under CC BY-SA 3.0; GPL-3.0 or later, LGPL-2.0 or later and CC BY-SA 2.0 |
| Mac style: programs' theme, icons | G4 Linux, with WhiteSur icons by Vince Liuice | see G4 Linux's CREDITS; GPL-3.0 |
| Windows 11 style: theme, icons | Fluent GTK theme and Fluent icon theme by Vince Liuice | GPL-3.0 |
| The letters G3, G4 and G5 (`marks/`) | G4 Linux's mark, with another digit for the G3 and G5 | CC BY-SA 4.0 |
| Everything else here, with the wallpapers | this project | GPL-2.0 or later |

No logos, icons or fonts of Apple's or Microsoft's are used: `icons.sh` also takes makers' logos out of the free icon sets.
