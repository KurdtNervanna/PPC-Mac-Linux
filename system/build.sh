#!/bin/bash
# The disc's system, plain Debian: build.sh FOLDER (with FOLDER/debs from get.sh) makes FOLDER/root. In a container of its own, as root (in-root.sh).
# build.sh FOLDER more: only puts in what is new in FOLDER/debs or wasn't set up (quicker, for trying something out; the disc's is made from the start)
set -eo pipefail; . "$(dirname "$0")/in-root.sh"; enter "$@"; cd "$2"; R=$PWD/root; translator
if [ "$3" != more ]; then
rm -rf "$R"; mkdir -p "$R"/usr/{bin,sbin,lib} "$R"/{proc,sys,dev,tmp,run,var/lib/dpkg}; for d in bin sbin lib; do ln -s usr/$d "$R/$d"; done; : > "$R/var/lib/dpkg/status"; fi
mkdir -p "$R/debs"; open_root "$R"; mount --bind debs "$R/debs"
if [ "$3" != more ]; then
# the first ones only unpacked, so that dpkg and the shell are there; then dpkg does everything itself, these again
ess=$(cd debs; for f in *.deb; do dpkg-deb -f $f Essential Priority Package | tr '\n' ' ' | sed "s/\$/ $f\n/"; done | grep -E 'Essential: yes|Priority: required|Package: (libc6|libgcc-s1|libcrypt1|libselinux1|libpcre2-8-0|libacl1|libattr1|libtinfo6|libbz2-1.0|liblzma5|libzstd1|zlib1g|libmd0|libgmp10|libcap2|libssl3t64|libsystemd0|gcc-1[0-9]-base|libmount1|libblkid1|libuuid1|libsmartcols1|libaudit1|libaudit-common|libcap-ng0|libpam0g|libdb5.3t64|libdebconfclient0) ' | awk '{print $NF}')
for f in $ess; do dpkg-deb --fsys-tarfile debs/$f | tar -x -C "$R" --keep-directory-symlink; done; [ -e "$R/usr/bin/awk" ] || ln -s mawk "$R/usr/bin/awk"; say "$(echo $ess | wc -w) first packages"; fi
cat > "$R/set-up.sh" <<'S'
export PATH=/usr/sbin:/usr/bin:/sbin:/bin DEBIAN_FRONTEND=noninteractive DEBCONF_NONINTERACTIVE_SEEN=true HOME=/root LC_ALL=C.UTF-8; ldconfig; cd /debs
[ -n "$1" ] || { printf 'root:x:0:0:root:/root:/bin/bash\n' > /etc/passwd; printf 'root:x:0:\nmail:x:8:\n' > /etc/group; }; printf '#!/bin/sh\nexit 101\n' > /usr/sbin/policy-rc.d; chmod 755 /usr/sbin/policy-rc.d
O="--force-unsafe-io --force-confnew"; D="dpkg $O --force-depends"
if [ -z "$1" ]; then $D -i base-passwd_*.deb base-files_*.deb; $D -i libc6_*.deb libc-bin_*.deb perl-base_*.deb mawk_*.deb debconf_*.deb; $D --unpack *.deb
else [ ! -s /new-debs ] || $D --unpack $(cat /new-debs); fi; for i in 1 2 3; do dpkg $O --configure -a && break; done
rm /usr/sbin/policy-rc.d; echo "NOT SET UP: $(dpkg -l | awk '/^i[^i]/{print $2}' | tr '\n' ' ')"; dpkg --audit; echo "SET UP: $(dpkg -l | grep -c '^ii') packages"
S
[ "$3" != more ] || for f in debs/*.deb; do awk -v p="$(dpkg-deb -f $f Package)" '$1 == "Package:" && $2 == p {r = 1; exit} END {exit !r}' "$R/var/lib/dpkg/status" || echo ${f#debs/}; done > "$R/new-debs"
chroot "$R" /bin/bash /set-up.sh $3 > set-up.log 2>&1 < /dev/null || { tail -n 20 set-up.log; exit 1; }; rm -f "$R/set-up.sh" "$R/new-debs"; tail -n 4 set-up.log; say "packages set up"
grep -E '^NOT SET UP: $' set-up.log > /dev/null; [ "$(grep -c '^ii' <(chroot "$R" dpkg -l))" = "$(ls debs/*.deb | wc -l)" ]
umount "$R/debs"; close_root "$R"; rmdir "$R/debs"; rm -rf "$R"/tmp/* "$R"/var/cache/apt/archives/*.deb; say "$(du -sm "$R" | cut -f1) MB; done"
