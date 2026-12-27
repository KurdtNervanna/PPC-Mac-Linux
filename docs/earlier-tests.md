# Test results of the earlier versions

All in QEMU, an emulator. Those of the present version are in the [readme](../README.md#test-results).

## 0.2.0 alpha

In QEMU, on 27 December 2026, with the very file of the 0.2.0 alpha or its twin with a serial console.

| Mac | How it was started | Desktop | Self-test |
|---|---|---|---|
| G5 | from the menu | yes | all right |
| G4 | from the menu | yes | all right |
| G4 with a GeForce2 MX | *with 3D* | yes | all right but for the network, and [43 of 43 test scenes](../graphics/README.md) |
| G4 with a GeForce2 MX | as in the menu's first entry | yes | all right but for the network |
| G4 with another chip | *with 3D* | yes | the processor draws |

The emulated Mac with the GeForce2 MX has no network card. The last test was made with a build that differs only in the keyboard shortcuts.

## 0.1.0 alpha

In QEMU, on 24 December 2026, with the 0.1.0 alpha. What isn't in the table above was not repeated with 0.2.0.

| Mac | How it was started | Desktop | Self-test |
|---|---|---|---|
| G5 | from the menu | yes | all right |
| G5 | without the menu (`startg5`) | yes | all right |
| G5 | on a screen with 256 colours, as a real Mac's firmware leaves it | yes | all right |
| G5 | the firmware makes no picture at all | yes | all right |
| G4 | from the menu | yes | all right |
| G4 | without the menu (`startg4`) | yes | all right |
| G4 | on a screen with 256 colours | yes | all right |
| G4 | with 512 MB of memory | yes | all right |
| G3 | from the menu | - | nothing starts; the picture says "This disc can't start a G3 yet" |

On both, these were tried too: the menu, *About This Mac*, files, text editor and *Appearance*; changing the style with programs open; logging out and the login window; *Synaptic*; installing a program with `apt`; restarting on the G5 and switching off on the G4. All six looks were seen, on one Mac or the other.

The self-test checks clearing and copying memory at every size and place, encryption, compression and Python, that every service started, that the letters are the Mac's own, and that no program was killed by a bad instruction. [Its full output](../shots/alpha-selftest-qemu.txt).
