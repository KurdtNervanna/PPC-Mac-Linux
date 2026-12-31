# Keeping the Mac cool

How the fans, the speed and the temperatures are looked after, on every G4 and G5. **All of it was tried with simulated Macs only, never on a real one:** an emulator has no fans and doesn't get warm. If you try it on a real Mac, *Energy* in the menu shows the temperatures, and a [report](../README.md#reports) helps everyone.

![The window Energy and Temperatures on a simulated iMac G5 with blocked vents, and the message](../shots/cooling-qemu.png)

*A simulated iMac G5 with blocked vents: the guard has slowed it down, says why, and the fan is at full speed.*

## Who does what

1. **The Mac's own protection** stays as it is. A chip that gets far too hot switches the Mac off, whatever runs on it.
2. **The fans** are controlled by the kernel, or by the Mac itself where the kernel has no driver:

| Mac | Fans | Goal |
|---|---|---|
| Power Mac G5, iMac G5, Xserve G5 | the kernel's `windfarm`, which works the way Mac OS X does | the temperature that Apple stored in each Mac for its own processor. The limit, stored there too, lies above it |
| iBook G4 and the aluminium PowerBook G4 | the kernel's `therm_adt746x` | since 0.6.9: processor from 42 °C, at full speed from 50 °C; graphics chip from 62 °C and 70 °C. Before it was 8 °C more. These Macs are old, so cooler comes before quieter: the fan runs slowly more often |
| Power Mac G4 "Mirrored Drive Doors" and FireWire 800 | the kernel's `therm_windtunnel` | full speed at 60 °C |
| all other G4s | the Mac's own electronics; Linux has no part in it | - |

3. **The speed** follows the work: slow while there is little to do, full speed within a tenth of a second when there is (a second on some laptops), and at once when somebody touches the mouse or the keyboard, for as long as they do and three seconds more. That is the largest difference in heat, noise and battery life. *Highest* and *Reduced* can be chosen in *Energy*. The G4 desktops, and some laptops, know only one speed.
4. **The guard,** a small service (`system/cooling.c`), reads every sensor every two seconds and steps in well below the limit, whatever the fans do:

| Step | When (processor) | What |
|---|---|---|
| Slow down | on a G5 at 4 °C over Apple's goal, and at least 6 °C below the limit; on a G4 at 62 to 68 °C | lowest speed, until it was cool again for a minute. If it comes back, longer each time |
| Pause | it still gets warmer, or the Mac has only one speed | the programs of whoever is logged in stand still for a part of each second |
| Shut down | 5 °C below the limit on a G5, 78 to 85 °C on a G4, for 10 seconds | an orderly shutdown, with everything on the disks written |

On a PowerBook or iBook the guard also makes the fan start earlier. The driver's own setting for that (`limit_adjust`) would lower the limits inside the fan chip as well, and the chip may cut the power there; the guard puts those back at once and checks them. If anything isn't as expected, the driver's own values stay.

It also shows a message on the desktop, with the reason. If it can't see a G5's temperature, or if a G5's fan control doesn't run, it stays at the lowest speed and says so.

## What changed in 0.4.0

| Until 0.3.0 | Since 0.4.0 |
|---|---|
| Always full speed | follows the work |
| Nothing watched the fan control. If one sensor or fan didn't turn up, a G5's fan control waited for it for good, and the fans stayed as the firmware had left them | after a minute without control all fans go to full speed (`kernel/patches/0104`), and the guard slows the Mac down |
| The iMac G5 and the Power Mac G5 of late 2004 had no fan control unless their speed driver worked | it runs without one too (`0103`) |
| The Quad's fans could go down to 750 turns a minute | 1000, as in Darwin (`0105`) |
| A G5 offered *Sleep*. Linux has none for a G5: it would have stopped the fan control, with the Mac still on | *Sleep* is offered only by Macs that really can |
| After ten seconds of overheating the kernel called for a shutdown program that wasn't there, and cut the power after thirty | the program is there |
| After a crash of the kernel, three minutes without fan control until the restart | half a minute |
| The 15- and 17-inch PowerBooks ran 5 °C warmer, for the quiet | the driver's own, cooler values |

## Compared with Mac OS X 10.5

| | Mac OS X 10.5.8 | here |
|---|---|---|
| Fans of a G5 | Apple's control | the same method, with the same goals from the Mac |
| Speed follows the work | *Automatic* | *Automatic* |
| Rest between two bits of work | G4 and G5 | G5, and G4s with one processor. G4s with two don't rest |
| Sleep | nearly all | no G5. Some G4s, not tried yet |
| Slows down when it gets warm | yes | yes |

## Tests

- `system/test-cooling.py` runs the guard against 23 simulated Macs, 50 times faster than life: full work, dust, a fan that stands still, a hot room, a dead sensor, no fan control, a laptop on a blanket.
- `build/heat.sh` builds a test kernel in which an emulated G5 believes it is an iMac G5, with simulated sensors and fans, and heat that follows the real work. There the kernel's own fan control and the guard run together.
