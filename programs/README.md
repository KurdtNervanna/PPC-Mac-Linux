# Get Programs

A window for finding, installing, opening and removing programs. Debian has a program like it, GNOME Software, but it can't be installed on this system, and it is heavy for a G4.

- **It shows only what works out.** Debian's catalogue is made for PCs. `catalogue.py` keeps the programs that the PowerPC edition has, and asks `apt` about each one whether it can really be installed on this system's date without taking away a part of the system.
- **It works at once and without a network,** because the list is on the Mac. Only pictures of a program and the program itself are fetched.
- **It says how much** a program fetches and how much room it takes on the disk.
- **One password:** the window itself has no special rights. `programs-get` does the installing, only for programs of the list, and it refuses what would remove a part of the system.
- **From the disc,** programs go into memory and are gone when the Mac is switched off. The window says so, and refuses what doesn't fit.

*Synaptic* is still there for all other packages: programs for the terminal, fonts, and parts of others.

**What it doesn't tell:** whether a program runs well on a G4 or a G5. Nobody has tried them all.

## What was tried

In QEMU only, on 28 December 2026, on a G4 with 1 GB:

- searching, a program's page with its picture, installing, opening and removing a game (Aisleriot), and installing a paint program (mtPaint);
- the window needs 41 MB of memory, and 50 MB with a picture;
- it refuses to remove a program that came with the system, and to install one that isn't in the list.

On a G5, the same game was found, installed and opened, from the Mac look's program grid.

For the list, `apt` was asked about each of the 1,885 packages with programs of Debian's catalogue that the PowerPC edition has. 275 of them can't be installed on this date; the others hold 1,783 programs. That doesn't show that each one runs.

## Making the list

In the container of [web](../web/README.md), with `libjxl-tools`, `python3-yaml` and `python3-pil`:

1. `get.sh CATALOGUE` fetches Debian's catalogue for the system's date and checks its signature.
2. `catalogue.py CATALOGUE APT STATUS OUT` makes the list. It takes about ten minutes.
3. `build.sh FOLDER OUT RESULT` compiles the window and puts all of it together.

`recommended` names what the window shows first.
