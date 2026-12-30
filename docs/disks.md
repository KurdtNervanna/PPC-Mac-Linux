# Disks and sticks from other computers

Plug the disk in and click it in *Files*. Click the small button beside its name before you pull it out.

| The disk is from | Read | Write | |
|---|---|---|---|
| **Windows: NTFS** | yes | yes | since the update 0.6.6 |
| **Windows and cameras: FAT32, exFAT** | yes | yes | opens by itself |
| **Mac OS X: HFS+ without a journal** | yes | yes | |
| **Mac OS X: HFS+ with a journal**, as Macs make it | yes | **no** | [how to write on it](#a-mac-os-x-disk-that-cant-be-changed) |
| **Mac OS 9 and older: HFS** | yes | yes | writing since the update 0.6.6 |
| **new Macs: APFS** | no | no | use exFAT between a new Mac and this one |

**Which one for a stick that goes back and forth?** exFAT between this Mac and newer computers. If Mac OS X on an old Mac should read it too, FAT32: Mac OS X knows exFAT only from 10.6.5 on. FAT32 can't hold files over 4 GB.

## A disk from Windows

- **A disk that Windows left "asleep" can only be read.** Windows 8 and newer don't really shut down: they keep part of what they were doing on the disk. Writing there would damage it. In Windows, choose *Restart* instead of *Shut down* before you take the disk out, or switch off *Fast start-up*.
- **Large files are slow.** The program that reads NTFS, [NTFS-3G](https://github.com/tuxera/ntfs-3g), runs beside the kernel and needs the processor. USB of a G4 is slower still.
- **A disk that is locked with BitLocker** can't be opened.

## A Mac OS X disk that can't be changed

Mac OS X keeps a "journal" on its disks, a list of what it is about to change. Linux can't keep that list, so it only reads such a disk. That is on purpose: writing without the journal could damage it.

If you want to write there, switch the journal off on a Mac with Mac OS X:

- in *Disk Utility*, choose the disk, hold *Option* and open the menu *File*: *Disable Journaling*,
- or in the terminal: `sudo diskutil disableJournal "/Volumes/NAME"`

Without a journal, Mac OS X has to check the whole disk after a power cut. `enableJournal` brings it back. Don't do this with the disk that Mac OS X starts from: copy what you need from there, and leave the rest alone.

**The disk of Mac OS X on this same Mac** can be read in *Files* too, for example to fetch your documents.

## Old Mac disks don't open by themselves

FAT, exFAT and NTFS open as soon as they are plugged in. HFS and HFS+ wait for your click. Debian has it so because the kernel's drivers for them are old: a disk that was tampered with could do harm just by being plugged in. So only open those that you know.

## What was tried

All in the emulator, never on a real Mac yet: a G4 and a G5 with one disk of each kind.

- **Written, taken out, put back and read:** 5 MB, a file with an accent in its name and a renamed one, on NTFS, FAT32, exFAT, HFS and HFS+ without a journal. What came back was the same each time.
- **From one Mac to the other:** the G4 read what the G5 had written, and the other way round.
- **Looked at from outside:** the usual checking programs found the disks in order, and the files the same. On one HFS disk the checker complained about three files that another program had put there before the trial. On the HFS disk that only this system had written to, it found nothing.
- **Only read, as they should be:** an NTFS disk that a Windows had left asleep, made for the trial, and HFS+ with a journal.
- **The disk of a real Mac OS X 10.5.8,** installed in the emulator: every file under *Users* that a person may read could be read.
- **Before the update** NTFS didn't open at all, and HFS could only be read.
