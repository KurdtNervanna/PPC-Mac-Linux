# The browser

*Web*, the browser of this system, is a small window around **WebKitGTK 2.52.6**, a modern engine. Both come from [G4 Linux](https://github.com/G4-Linux/G4-Linux), which mended the engine for the PowerPC and made the browser for a G4. This project builds the engine for both Macs, packs both for Debian, and changed the browser where it says so in its source.

- Tabs, bookmarks, an address box that also searches, find in page, zoom, printing.
- **Reader** shows an article alone, and *Request lighter version* asks a site for the page that phones get. Both help an old Mac a lot.
- **Advertisements and trackers** are left out, with the lists EasyList and EasyPrivacy. One click allows them for a site.
- **Private window:** it forgets pages, cookies and searches when it is closed.
- ***Watch in mpv*** plays a site's film in the film player, which is much lighter than playing it in the page.
- Every page runs shut in (bubblewrap), away from your files.

## Why not Debian's

| | |
|---|---|
| Firefox, Chromium | not there for 32-bit PowerPC, or years old |
| Debian's own WebKitGTK 2.52.6 | couldn't be installed on this system's date, lacks the repairs for the PowerPC's byte order, runs JavaScript in its slowest way, and gets no more security fixes |
| Debian's next one, 2.54 | no longer runs on a 32-bit PowerPC |

Our package takes the place of Debian's under its name, so other programs that show web pages can use it.

## How safe is it?

Less than a browser on a new computer. WebKit 2.52 gets no more fixes from its makers, so G4 Linux brings them back from newer versions by hand. In December 2026 it had looked at 449 known faults: the build has none of the code for most of them, 34 were repaired by hand, 1 was open, and for 27 the makers hadn't yet said what was wrong. **So don't do your banking with it,** and don't open pages you distrust.

## What was tried

In QEMU only, on 28 December 2026. No emulator tells how fast this is on a real Mac.

| | G4 with 1 GB | G5 |
|---|---|---|
| `ppc-web --test`, 21 checks of the engine | all right | all right |
| Pages | Wikipedia, GitHub, YouTube, a search with DuckDuckGo | a test page with film, article and PDF |
| *Reader* | not tried | works |
| A film in the page | plays | plays |
| *Watch in mpv*, with a film from YouTube | plays, 480 lines high | the same |
| Private window | leaves nothing in the home folder | not tried |
| Tabs, Chinese letters, emoji | right | right |
| Mail with Claws Mail, on a test server: plain, with HTML, writing one | works | works, also with an attached picture, and in the dark look |

With an article of Wikipedia and the mail program open, the G4 used 322 MB of its memory in all; with GitHub's page, 344 MB.

**Films from YouTube:** some of the addresses it gives out stop after two megabytes. `ppc-watch` notices that and asks for another one, up to four times. YouTube changes often, so one day this will need a newer `yt-dlp`, which an [update](../updates/README.md) can bring.

**Wrong colours in mpv,** red as green, came from its converter zimg, which puts the colours in a PC's order. `/etc/mpv/mpv.conf` turns that one off.

## Building it

In a container with Debian and its cross compiler (`g++-powerpc-linux-gnu`), FOLDER on a Linux disk with 30 GB free:

1. `webkit.sh FOLDER root source configure build install` makes the engine. It takes some hours on a PC, and about 900 of its 7,300 files need 2 to 3 GB of memory each: with 16 GB, set `JOBS=5`. The comment at its top says what has to be in FOLDER.
2. `parsers.sh FOLDER` makes one part of GStreamer that films on many sites need.
3. `browser.sh FOLDER LISTS check program lists` makes the browser, and turns the lists of advertisements into WebKit's form. That runs the PowerPC program on the PC, because the form depends on the processor's byte order.

`ppc-web --test` says whether the engine is all right on a Mac. *Test This Mac* runs it too.
