#!/bin/bash
# Debian's catalogue of programs (AppStream: names, descriptions, pictures) for the system's date, checked against Debian's signature.
#	get.sh FOLDER	leaves FOLDER/Components-amd64.yml.xz and icons-64x64.tar.gz. The PowerPC edition has no catalogue of its own, so it is the PC's; catalogue.py takes
#			from it what PowerPC has. Needs Debian's keyring (debian-archive-keyring).
set -euo pipefail; D=$(cat "$(dirname "$0")/../system/date"); mkdir -p "$1"; cd "$1"; U=https://snapshot.debian.org/archive/debian/$D/dists/sid
curl -fsSL -m 100 -o InRelease $U/InRelease; gpgv --keyring /usr/share/keyrings/debian-archive-keyring.gpg --output Release InRelease 2> gpgv.log || { cat gpgv.log; exit 1; }
for f in Components-amd64.yml.xz icons-64x64.tar.gz; do [ -s $f ] || curl -fsSL -m 100 -o $f $U/main/dep11/$f
	h=$(sed -n '/^SHA256:/,/^[A-Z]/p' Release | awk -v n=main/dep11/$f '$3 == n {print $1}'); [ -n "$h" ] && echo "$h  $f" | sha256sum -c - || { rm -f $f; exit 1; }; done
