#!/bin/bash
# The packages of dev-packages and everything they need, for the PowerPC, from the system's dated copy of Debian; as system/get.sh does it for the system itself.
# get-debs.sh KEYRING FOLDER DATE: the lists' signature is checked with Debian's key, and each package against the signed list. Leaves FOLDER/debs and FOLDER/list.
set -eo pipefail
here=$(cd "$(dirname "$0")" && pwd); key=$(realpath "$1"); mkdir -p "$2"; cd "$2"; D=$3; A=$PWD/apt; W=$(grep -v '^#' "$here/dev-packages" | tr '\n' ' ')
mkdir -p debs $A/{state/lists/partial,cache/archives/partial,etc/{apt.conf.d,preferences.d,sources.list.d,trusted.gpg.d}}; : > $A/status
for s in sid unreleased; do echo "deb [arch=powerpc signed-by=$key check-valid-until=no] https://snapshot.debian.org/archive/debian-ports/$D $s main"; done > $A/etc/sources.list
cat > $A/conf <<C
APT::Architecture "powerpc"; APT::Architectures { "powerpc"; }; APT::Sandbox::User ""; APT::Install-Recommends "false"; Acquire::Languages "none"; Dir::State "$A/state"; Dir::State::status "$A/status"; Dir::Cache "$A/cache"; Dir::Etc "$A/etc";
#clear DPkg::Post-Invoke; #clear APT::Update::Post-Invoke; #clear APT::Update::Post-Invoke-Success;
C
export APT_CONFIG=$A/conf; apt-get update -q | tail -n 2
apt-get install -y --print-uris -o Acquire::ForceHash=SHA256 $W > uris 2> err || { tail -20 uris err; exit 1; }; grep -E '^[0-9]+ upgraded' uris
sed -n "s/^'\([^']*\)' \([^ ]*\) \([0-9]*\) SHA256:\([0-9a-f]*\).*/\4 \2 \1/p" uris > list; [ "$(grep -c "^'" uris)" = "$(wc -l < list)" ]
export -n APT_CONFIG; one() { [ -s "debs/$2" ] || { curl -fsSL --retry 3 -m 300 -o "debs/$2.part" "$3" && mv "debs/$2.part" "debs/$2"; }; [ "$(sha256sum < "debs/$2" | cut -c1-64)" = "$1" ] || { echo "WRONG: $2"; rm -f "debs/$2"; return 1; }; }; export -f one
xargs -P 6 -L 1 bash -c 'one "$0" "$1" "$2"' < list
echo "$(ls debs | wc -l) packages, $(du -sh debs | cut -f1), all as signed"
