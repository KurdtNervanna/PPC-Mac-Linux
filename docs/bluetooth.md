# Bluetooth keyboards and mice

Since the update 0.6.7: open *Bluetooth* in the menu, switch it on, and click *Pair* beside the keyboard or mouse.

![The window Bluetooth](../shots/bluetooth-qemu.png)

| This Mac has | What works |
|---|---|
| **a Bluetooth chip** (an option from 2003 on, built into many Macs from 2005 on) | keyboards and mice with "classic" Bluetooth, such as the Apple Wireless Keyboard and the wireless Mighty Mouse. The window says which version the chip speaks |
| **no chip** | nothing yet. A USB adapter adds one |
| **a USB adapter with Bluetooth 4.0 or newer** | the same, and keyboards and mice with "Bluetooth Low Energy" |

**Which kind is yours?** Many mice and keyboards from about 2014 on only speak Low Energy, and the chips in G4s and G5s are too old for that. The window doesn't find such a device with the Mac's own chip.

## Pairing

1. **Have a keyboard or mouse with a cable at hand.** You need it until the new one is paired.
2. Open *Bluetooth* in the menu, switch it on and give your password.
3. Hold the button of the keyboard or mouse until its light blinks. An Apple keyboard that was used with another Mac has to be switched off and on.
4. It shows up under *Near*. Click *Pair*.
5. For a keyboard, a number appears. Type it **on the new keyboard**, then its Return key. A mouse needs nothing.

From then on it connects by itself, also at the login window.

The window looks around for a minute at a time, because a mouse that is connected stutters meanwhile. *Search Again* starts anew.

## If your keyboard already works without this

Then **leave Bluetooth off**, or read this first. The chip of many Macs starts as a disguise: it passes itself off as a USB keyboard and mouse, and hands on what a keyboard sends that Mac OS X knows on this Mac. That needs nothing from Linux. It works in the start-up menu and with the *Option* key too.

When you switch Bluetooth on, the chip drops the disguise:

- the keyboard stops working until it is paired here,
- once it is paired here, Mac OS X on this Mac doesn't know it any more and has to pair it again: a keyboard remembers each Mac only once,
- before the login window it does nothing any more. For the start-up menu and the *Option* key you need one with a cable.

So Bluetooth is off at first, and the update to 0.6.7 changes nothing for such a keyboard. Debian's own rule would switch every such chip over at each start. We replace it with one that only does so if Bluetooth is switched on here *and* something is paired.

**Back again:** switch Bluetooth off and shut the Mac down. At the next start the chip is in disguise again. If the keyboard was paired here, pair it in Mac OS X once more.

## If something doesn't work

- **"This chip can't be switched over":** it didn't answer the usual request. A USB adapter works instead.
- **The keyboard isn't found:** it may still be connected to another computer or telephone nearby. Switch Bluetooth off there.
- **"That wasn't it":** the number on the new keyboard was mistyped. The window shows a new one straight away. Type that one, slowly.
- **"... didn't stay connected":** another computer has used the keyboard or mouse since. Remove it here, and pair it again.
- **Paired, but not connected:** press a key.
- **Headphones and loudspeakers** aren't in this window. Nobody has tried them yet.
- In the terminal: `bluetoothctl` does everything that the window does, and more. `sudo /usr/libexec/ppc/bluetooth show` tells what the chip is doing.

## A fault in Linux that this found

On a G5 a keyboard could be paired, but not a letter of it arrived. Linux' own kernel took each new Bluetooth keyboard for something else: it looked at one byte of a number instead of four. On a PC that happens to be the right byte. On a G5, where the bytes are the other way round and the programs are 32-bit, it is the wrong one. The G5's kernel in this update has [the one line that mends it](../kernel/patches/0106-uhid-a-32-bit-program-on-a-big-endian-kernel.patch). G4s never had the fault.

## What was tried

All of it in the emulator, never with a real chip or a real keyboard yet. The chip was make-believe, and so were the keyboards and mice.

| | G4, a chip like the Macs' own | G5, a newer USB adapter |
|---|---|---|
| Switched on in the window, with the password | yes | yes |
| A classic keyboard: paired, typed with | yes, also after a wrong number first | yes, with the mended kernel |
| A classic mouse: paired, moved the pointer | yes | yes |
| A Low Energy keyboard: paired, typed with, its battery shown | can't be found, as expected | yes |
| Comes back by itself after a lost connection | yes | yes |
| After a restart, the password typed with it at the login window | yes | yes, with both kinds |
| *Remove*, *Disconnect*, *Connect* | *Remove* | *Disconnect*, *Connect* |
| Switched off, and restarted: the chip is in disguise again | yes | no chip in disguise here |

It costs 8 MB of memory while it is switched on, and nothing while it is off.

Not tried: older keyboards that ask for the number on the Mac instead, headphones, and a chip that refuses to be switched over (its message was seen only on a PC).
