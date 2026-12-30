# FFmpeg with AltiVec

Built and tested on 29 December 2026, in emulators only. No real Mac has played a film with it yet. Every system gets it with the update 0.6.4, as the package `ppc-video`.

This system has Debian's FFmpeg libraries. Its film player `mpv` and its web browser (through GStreamer) play films and sound with them. Debian builds them for PowerPC with `--disable-asm`: nothing in them uses
AltiVec, the part of a G4 or G5 that works on 16 bytes at once. Here are the same libraries with it.

## Result

Work for one picture, in million instructions, in emulated Macs with PPC-Mac-Linux 0.6.0 on their disks (start taken off, 30 pictures each):

| Film | G4: Debian's | G4: new | | G5: Debian's | G5: new | |
|---|---|---|---|---|---|---|
| MPEG-2, 720 x 480 (like a DVD) | 7.4 | 4.2 | 1.8 times less | 7.8 | 5.2 | 1.5 |
| MPEG-4, 640 x 480 | 5.8 | 3.1 | 1.9 | 5.9 | 3.9 | 1.5 |
| H.264, 640 x 360 | 15.3 | 7.0 | 2.2 | 14.1 | 7.4 | 1.9 |
| VP8, 640 x 360 | 15.6 | 10.4 | 1.5 | 15.2 | 10.6 | 1.4 |
| VP9, 640 x 360 | 26.3 | 12.2 | 2.2 | 26.0 | 12.4 | 2.1 |
| HEVC, 640 x 360 | 35.0 | 13.1 | 2.7 | 34.9 | 13.5 | 2.6 |
| H.264, 1280 x 720 | 51.2 | 27.1 | 1.9 | 50.7 | 29.2 | 1.7 |

Sound gains little. For one second of it on the G4: AAC 12.0 before, 9.6 now; MP3 14.1 and 11.9; Opus 26.0 and 22.7.

## Why Debian leaves it out, and what was done about it

Debian's build recipe says why: the PowerPC code is "currently not maintained and broken". Some of it is. So it wasn't just switched on:

- **54 patches of G4 Linux**, taken from PowerPC Ports (Sergey Fedorov and contributors; FFmpeg's own licence). They correct old AltiVec code and add new, measured on a real G4 and a real G5. They are for FFmpeg 8.1.3; with two
  small adaptations they fit 9.1. One of theirs, 0037, is left out: other prefetching, 1 % faster on one G4, but only for a library that never runs on a G5.
- **Five patches of ours:**

| | What | Why |
|---|---|---|
| 0056 | asks at run time whether this is a G4 or a G5 | Some functions win on the one and lose on the other, and the patches chose when compiling. PPC-Mac-Linux has one library for both |
| 0057 | packed film pictures of odd width: the last column was left unwritten | FFmpeg 9.1 changed this in its plain code, after the patches were made |
| 0058 | H.264 in 4:2:2: colours filtered at the wrong rows, every picture but the first wrong | A mistake in patch 0035. FFmpeg's own tests don't find it |
| 0059 | two colour conversions stay with the plain code | One made dark areas too light (black became 4 to 7 of 255), the other doubled lines of colour. `mpv` uses neither with its usual settings |
| 0060 | reads whole samples when comparing blocks (`me_cmp`) and in the AC-3 encoder | Both expected addresses that are a multiple of 16 and got others, so they added up the wrong samples. Only encoding and the `mcdeint` filter were wrong, not playing. The AC-3 part comes from patch 0009, the other is FFmpeg's own |

## The tests

| | Result |
|---|---|
| Names, symbols, needed libraries, lists of formats, codecs and filters | the same as Debian's |
| Every AltiVec function against the plain one (`checkasm`) | G4: 1,256 of 1,256 right, G5: 1,263 of 1,263, in the installed system |
| 64 films in many formats, exact mode | every picture the same as with Debian's |
| 14 kinds of sound | 6 the same, 8 differ by at most 0.006 of a step of 16-bit sound |
| The same films in the ordinary mode | 12 not the same, by rounding: at most 3 of 255 |
| 1,890 conversions of colour and size, with and without AltiVec | all the same |
| FFmpeg's own collection (2,968 tests that need no downloads) | before patch 0060: 7 failed. Three need `frei0r` plugins that aren't here; the other four (`ac3-phase`, `eac3-phase`, two of `mcdeint`) were real faults and pass since 0060 |

All of this was repeated on the final libraries, with 0060: every function on both Macs with two seeds, the 78 clips, and the 613 of FFmpeg's tests that encode or use `mcdeint`. Nothing failed. The conversions and the instruction counts are from the build before; 0060 doesn't touch them.

**In `mpv` itself**, on the emulated G4 with PPC-Mac-Linux 0.6.0 (10 pictures of each film, sounds to the end):

| | With the new libraries |
|---|---|
| H.264, VP9 | the same pictures as with Debian's |
| MPEG-2, like a DVD | 95.5 % of the colour values the same, the rest off by 1 to 5 of 255 (the rounding below) |
| AAC, MP3, Opus | play to the end, the same length |

- **"Not the same, by rounding":** FFmpeg allows a faster inverse transform for MPEG-like films, which rounds differently. With `-flags bitexact` they are the same too. Every kind of processor does this in its own way.
- **What the instruction count can't say:** time. Waiting for memory isn't in it, and a G4 waits a lot. G4 Linux measured 1.1 to 1.5 times the speed on a real PowerBook G4 with these patches (`patches/README`), but against FFmpeg 8.1.3 unpatched, which has the old AltiVec code, not against one without any.
- **Not tried:** a real Mac; formats for which there was no encoder here (VC-1, RealVideo, Monkey's Audio), only their single functions.

## Building it

In a container with Debian and its cross compiler (`gcc-powerpc-linux-gnu g++-powerpc-linux-gnu make pkgconf curl patch file perl python3 glslang-tools qemu-user`). FOLDER is on a Linux disk, with Debian's source of ffmpeg 7:9.1-3 in `FOLDER/dl` (two files; `ffmpeg.sh` has their checksums).

    get-debs.sh KEYRING FOLDER/dev DATE                              # the 528 packages it is compiled against; DATE is PPC-Mac-Linux's system/date
    ffmpeg.sh FOLDER root source configure build install             # some 20 minutes; leaves FOLDER/out and FOLDER/version
    tests/abi.sh                                                     # names, symbols and needed libraries against Debian's

`updates/packages.sh` wants `out` and `version` in the folder `video` of its own FOLDER. It stops if Debian's FFmpeg there is another version.

`debian-settings` has Debian's settings word for word, as the library itself gives them, without `--disable-asm`. The rest of `tests/`: `casm.sh` (every function against the plain one), `mkclips.sh`, `mkclips2.sh`, `dec.sh`, `cmp.sh`
(films), `snd.py` (how large differences are), `swsall.sh`, `sws.sh`, `swscmp.py` (colours and sizes), `mac.sh`, `run.sh` (in an emulated Mac with PPC-Mac-Linux on its disk, as a snapshot).

## The package

`ppc-video` (12 MB) puts the seven libraries in the place of Debian's. Debian's own move to `/usr/lib/ppc/debian`, and come back if the package is removed. It comes with an update because `ppc-system` needs it.

### Tests

On an emulated G4 and an emulated G5, which went from 0.6.0 to this version (30 December 2026) through `ppc-update` itself, with a list of updates signed by a key that is for tests only:

| | G4 | G5 |
|---|---|---|
| The update goes in, and every package is whole | yes | yes |
| Debian's seven files are kept | yes | yes |
| `mpv` plays H.264, VP9 and a DVD's MPEG-2 with the new libraries | yes | yes |
| GStreamer finds the new decoders | yes | yes |
| A second `ppc-update` finds nothing more to do | yes | yes |
| The package can be removed, and Debian's seven files are back | yes | yes |
| Started normally afterwards, the self-test | all right | all right |

And on an emulated G4 with an emulated GeForce2 MX, after that update, with the screen driver that 0.6.3 has:

| | |
|---|---|
| The way `mpv` takes by itself | XVideo: the card enlarges the film and converts its colours |
| Colours through the card, ten test pictures | 0 wrong; with the driver before 0.6.3, 10 |
| A film through the card and the same one by the processor | the same colours |
| The browser, with an H.264 film in a page | plays a light one (320 by 180, 10 pictures a second) with the new decoder. One of 640 by 360 with 30 pictures a second stops after a few seconds, with Debian's libraries too: the emulated Mac is too slow for it |

### A fault of the update program that came to light

Up to 0.6.3: if the power goes off while an update is putting in one of the packages, that package can stay half there, and the next `ppc-update` still says "This system is up to date". `apt` takes a package that was cut off at that moment for an installed one.

For a package that is new on a Mac and replaces Debian's files, as `ppc-video` does, it was worse: Debian's file was first moved away and only later replaced, so a file could be missing altogether. `ppc-graphics` works in the same way.

Now Debian's file stays in its place until the new one replaces it, and `ppc-update` puts such a package in anew.

- **The installer killed at different moments,** on both emulated Macs and with both packages: 16 of 16 were repaired by the next `ppc-update`. A first version of this repair had missed 1 of 20. That state is repaired now, too. With 0.6.4 itself, cut off at five moments on each Mac: 10 of 10.
- No file was missing at any moment. The very short moment in which the files are exchanged couldn't be hit; each of them is exchanged in one step.
- This is the installer being killed, not the Mac losing its power: what the disk had not written yet was not lost in these tests.
- **The project's own test of updates** (`updates/test.sh`: wrong signatures, damaged packages, a full disk, updates broken off): from 0.6.3 to this version, all 61 checks were right, and so were the 8 for a Mac that was installed from 0.4.0.

`ppc-update` also names a wrong clock now. Before, it said that the updates weren't signed.
