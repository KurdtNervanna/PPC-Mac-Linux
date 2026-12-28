#!/bin/bash
# In the container of build/: from the packages, the source that apt reads: all in one folder, as a GitHub release can hold it.
#	source.sh DEBS OUT	DEBS: packages.sh's FOLDER/own. OUT is a new folder. Signs with the only secret key in GNUPGHOME, and checks the signature with
#				OUT/key.pgp, the public half
# To publish: first the packages, then Packages.xz, InRelease last (README.md). Origin, Label and Codename stay as they are for ever: apt refuses a source
# that changes them, so they say nothing of the project's name.
set -euo pipefail; I=$(realpath "${1:?}"); [ -n "${GNUPGHOME:-}" ] || { echo "GNUPGHOME: where is the key?"; exit 1; }; [ ! -e "${2:?}/InRelease" ] || { echo "$2 has a source already: choose a new folder"; exit 1; }
mkdir -p "$2"; cd "$2"; K=$(gpg --batch --list-secret-keys --with-colons 2> /dev/null | awk -F: '$1 == "fpr" && !f {print $10; f = 1}'); [ -n "$K" ]; cp $I/*.deb .
for f in *.deb; do [[ $f =~ ^[a-z0-9._-]+$ ]] || { echo "GitHub would change this name: $f"; exit 1; }; dpkg-deb -f $f; echo "Filename: $f"; echo "Size: $(stat -c %s $f)"; echo "SHA256: $(sha256sum $f | cut -c1-64)"; echo; done > Packages; xz -k -9 --check=crc32 Packages
{ printf 'Origin: ppc\nLabel: ppc\nSuite: stable\nCodename: ppc\nArchitectures: powerpc\nDate: %s\nSHA256:\n' "$(LC_ALL=C date -u '+%a, %d %b %Y %H:%M:%S UTC')"; for f in Packages Packages.xz; do echo " $(sha256sum $f | cut -c1-64) $(stat -c %s $f) $f"; done; } > Release
gpg --batch --yes -q -u $K --digest-algo SHA512 --clearsign -o InRelease Release; unlink Release; gpg --batch --yes -q --export $K > key.pgp; gpgv -q --keyring $PWD/key.pgp InRelease 2>&1; echo "$(grep -c ^Package: Packages) packages, $(du -sh . | cut -f1), signed by ${K: -16}"; echo SOURCE_OK
