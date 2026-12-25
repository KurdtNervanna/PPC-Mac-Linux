# For build.sh and finish.sh: PowerPC programs run here through Linux's binfmt_misc and qemu-ppc, set up in a user namespace, so the computer itself doesn't
# change. Needs QEMU 11 or so: with 8.2, systemd's own tools stop ("stack smashing detected"); under the real kernels they don't. The container:
#	docker run --cap-add SYS_ADMIN --security-opt seccomp=unconfined --security-opt apparmor=unconfined --security-opt systempaths=unconfined ...	(Debian sid with qemu-user, squashfs-tools)
enter() { [ "$1" != --in ] || return 0; exec unshare --user --map-users=0:0:65536 --map-groups=0:0:65536 --setuid 0 --setgid 0 -m -p -f --kill-child bash "$0" --in "$@"; }
translator() { mkdir -p /tmp/bf; mount -t binfmt_misc none /tmp/bf; echo ':ppc:M::\x7fELF\x01\x02\x01\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x02\x00\x14:\xff\xff\xff\xff\xff\xff\xff\x00\xff\xff\xff\xff\xff\xff\xff\xff\xff\xfe\xff\xff:/usr/bin/qemu-ppc:F' > /tmp/bf/register; }
open_root() { local n; mount -t tmpfs -o mode=0755 dev "$1/dev"; for n in null zero full random urandom tty; do : > "$1/dev/$n"; mount --bind /dev/$n "$1/dev/$n"; done; ln -s /proc/self/fd "$1/dev/fd"; mkdir "$1/dev/shm"; mount -t proc proc "$1/proc"; mount -t tmpfs run "$1/run"; }
close_root() { umount "$1/run" "$1/proc"; umount -R "$1/dev"; }
t0=$(date +%s); say() { echo "[$(($(date +%s) - t0)) s] $*"; }
