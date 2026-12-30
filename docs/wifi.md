# Wi-Fi

| This Mac has | What to do |
|---|---|
| **AirPort Extreme** (802.11g; most G4s from 2003 on, and the G5s) | open *Update This Mac* in the menu and let it fetch one file: [below](#airport-extreme) |
| **one of the very first AirPort Extreme cards** | nothing yet: they need the driver `b43legacy`, which our kernels don't have. *Update This Mac* says so |
| **AirPort** (802.11b; G4s up to about 2003) | nothing: Linux itself no longer has a driver for these. A USB adapter helps |
| **a USB adapter** with a chip of Realtek, Ralink, MediaTek or Atheros | plug it in. What it needs is on the Mac already, more of it since the update 0.6.5 |

## AirPort Extreme

The card has a small processor of its own, and its program belongs to Broadcom. Nobody may pass it on without their permission, so it isn't on the disc and not in our updates. *Update This Mac* can fetch it for you, since the update 0.6.5:

1. Connect the Mac to the network with a cable, just this once.
2. Open *Update This Mac* in the menu. It says *AirPort Extreme needs a program from Broadcom*, beside whatever else is new. The file is only fetched if you leave the tick there.
3. Choose *Update*, or *Get it*. After that the network symbol shows the Wi-Fi networks. If it doesn't, restart the Mac once.

In the terminal: `ppc-update --files`.

### Without a cable

1. On another computer, download `broadcom-wl-5.100.138.tar.bz2` (13.5 MB) from one of these places:
   - <https://github.com/minios-linux/b43-firmware/releases/download/b43-firmware/broadcom-wl-5.100.138.tar.bz2>
   - <https://downloads.openwrt.org/sources/broadcom-wl-5.100.138.tar.bz2>
   - <https://sources.buildroot.net/b43-firmware/broadcom-wl-5.100.138.tar.bz2>
2. Copy it to a USB stick as it is, without unpacking it. Put it at the top, not in a folder.
3. Plug the stick into the Mac. When it asks what to do, open the stick or cancel, both will do. Then open *Update This Mac*. It finds the file there, or in *Downloads* or on the desktop.

This works from version 0.6.5 on. A Mac with an older version needs a cable for that update first.

### What happens then

- **The file is checked before it is used.** Its SHA-512 sum is the one that Debian's `b43-fwcutter` names, so it doesn't matter who keeps the copy. A file that is damaged or was changed is thrown away.
- **Only the program for the card is taken out of it,** with `b43-fwcutter`, and put into `/usr/lib/firmware/b43`. The rest of the file, a driver for other systems, is never started.
- **Nothing is fetched unasked.** Without the tick, or without `--files`, the file is only named.
- **To take it away again:** `sudo rm -r /usr/lib/firmware/b43`, then restart.

Whether you may use Broadcom's program is between you and Broadcom. Its driver, which has it inside, was published for use with their cards.

## If it doesn't work

*Test This Mac* in the menu says which card is there and whether its file is. `sudo dmesg | grep -i b43` in the terminal shows what the driver says. Please put both in an [issue](https://github.com/KurdtNervanna/PPC-Mac-Linux/issues), with the Mac's model.

**Tried so far:** in the emulator, with a make-believe card that starts Broadcom's program but can't send or receive. There the file came over the network on a G4, and from a USB stick on a G5. No real AirPort Extreme card yet.
