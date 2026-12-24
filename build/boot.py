# In the container: start the disc for G4 and G5 in QEMU, in several ways at once (names from g4... are G4s). boot.py SECONDS NAME...; pictures and logs in boot/NAME/.
import os, socket, subprocess, sys, threading, time
G = "/w/ppc/g5l"; K = next(k for k in (G + "/kout/vmlinux", G + "/kout-early/vmlinux") if os.path.exists(k)); base = ["qemu-system-ppc64", "-M", "mac99,via=pmu", "-cpu", "970fx", "-g", "1024x768x32", "-display", "none", "-no-reboot", "-net", "none"]
CD = ["-drive", "file=%s/out/t.iso,media=cdrom,readonly=on,format=raw" % G]
WAY = {	# name: (QEMU's arguments, what to type at GRUB's or the firmware's prompt)
  "grub": (["-m", "1536"] + CD + ["-boot", "d"], ""),
  "grub2g": (["-m", "2048", "-smp", "1"] + CD + ["-boot", "d"], "x"),	# a key without a meaning stops the menu's clock; then the second entry: with boot messages
  "start": (["-m", "1536"] + CD + ["-prom-env", "auto-boot?=true", "-prom-env", "boot-device=cd:,\\startg5"], ""),
  "usb": (["-m", "1536", "-drive", "if=none,id=s,file=%s/out/t.iso,readonly=on,format=raw" % G, "-device", "usb-storage,drive=s", "-kernel", K, "-initrd", G + "/tmp/initramfs.xz",
           "-append", "g4linux.live nouveau.modeset=0 radeon.modeset=0 g4linux.graphics=safe console=ttyS0 console=tty0 g5.test=/dev/ttyS0 modprobe.blacklist=bochs"], ""),
  "direct": (["-m", "1536"] + CD + ["-kernel", K, "-initrd", G + "/tmp/initramfs.xz",
           "-append", "g4linux.live nouveau.modeset=0 radeon.modeset=0 g4linux.graphics=safe console=ttyS0 console=tty0 g5.test=/dev/ttyS0"], "")}
A = "g4linux.live nouveau.modeset=0 radeon.modeset=0 g4linux.graphics=safe console=ttyS0 console=tty0 "
def direct(more): return (["-m", "1536"] + CD + ["-kernel", K, "-initrd", G + "/tmp/initramfs.xz", "-append", A + more], "")
WAY["ask"] = direct("sysrq_always_enabled ignore_loglevel g5.test=/dev/ttyS0")	# asks the kernel what it's doing, twice
WAY["shell"] = direct("init=/bin/bash")
WAY["smp2"] = (direct("modprobe.blacklist=bochs g5.test=/dev/ttyS0")[0] + ["-smp", "2"], "")	# two processors: xnulinux-ppc's changed QEMU (only used, not changed)
WAY["smp2i"] = WAY["smp2"]	# only the desktop, and the welcome window's Install button
V = CD + ["-boot", "d"]
WAY["silent"] = (["-m", "1536"] + V, "")	# the firmware writes to the serial port and names no boot display (kernel/patches/0102)
WAY["nofb"] = (["-m", "1536", "-vga", "none", "-device", "bochs-display"] + V, "")	# a card the firmware makes no picture on (live/root/usr/libexec/g5linux/screen)
WAY["eight"] = (["-m", "1536"] + V, "")	# a screen with 8 bits a pixel, as the firmware of a real Mac leaves it
WAY["manual"] = (["-m", "1536"] + V, "esc")	# Esc in the G5's menu: choose by hand
WAY["g3"] = (["-m", "512"] + V, "")	# must not start anything
WAY["g4grub"] = (["-m", "1280"] + V, "")
WAY["g4start"] = (["-m", "1280"] + CD + ["-prom-env", "auto-boot?=true", "-prom-env", "boot-device=cd:,\\start"], "")
# Installing (disks/NAME.img, made afresh): "inst" by G4 Linux's own way for tests, without questions; "gui" the graphical installer, by hand (mon.py);
# then "disk" and "guidisk" start from that disk, without the disc. NET: with a network, for g4 install
def hd(n): return ["-drive", "file=%s/disks/%s.img,if=ide,index=0,format=raw,cache=unsafe" % (G, n)]
CD2 = ["-drive", "file=%s/out/t.iso,if=ide,index=2,media=cdrom,readonly=on,format=raw" % G]; NET = ["-nic", "user,model=sungem"]
WAY["inst"] = (["-m", "1536"] + hd("inst") + CD2 + direct("modprobe.blacklist=bochs g5.test=/dev/ttyS0 g4linux.install=auto")[0][len(CD) + 2:], "")
WAY["gui"] = (["-m", "1536", "-device", "usb-tablet"] + hd("gui") + CD2 + ["-boot", "d"], "")
for a, b in (("disk", "inst"), ("guidisk", "gui")): WAY[a] = (["-m", "1536"] + hd(b) + NET + ["-boot", "c"], "")
WAY["g4gui"] = (["-m", "1280"] + hd("g4gui") + CD2 + ["-boot", "d"], "")	# a G4 with a disk: its own installer, unchanged
WAY["g4text"] = (["-m", "1280"] + V, "down")	# the second entry, with boot messages
STAY = ("inst", "gui", "guidisk", "disk")	# go on after the self-test
def machine(n, q):
    b = list(base)
    if n[:2] in ("g3", "g4"): b[0] = "qemu-system-ppc"; b[b.index("970fx")] = "750" if n[:2] == "g3" else "7450"
    if n in ("silent", "nofb"): b[2] += ",graphics=off"
    if n == "eight": b[b.index("1024x768x32")] = "1024x768x8"
    if "-smp" in q and q[q.index("-smp") + 1] != "1": b[0] = "/w/ppc/qemu/bin/qemu-system-ppc64"
    if "-nic" in q: i = b.index("-net"); del b[i:i + 2]
    return b
def one(n, secs):
    d = "%s/boot/%s" % (G, n); os.makedirs(d, exist_ok=True); [os.remove(d + "/" + f) for f in os.listdir(d)]; q, keys = WAY[n]; q = list(q)
    if n in ("inst", "gui", "g4gui"): os.makedirs(G + "/disks", exist_ok=True); open("%s/disks/%s.img" % (G, n), "wb").truncate(12 << 30)
    secs = min(secs, {"g3": 40, "ma": 40}.get(n[:2], secs)); mon = "/tmp/g5l-%s.mon" % n
    if os.path.exists(mon): os.remove(mon)
    p = subprocess.Popen(machine(n, q) + q + ["-serial", "file:%s/log" % d, "-monitor", "unix:%s,server,nowait" % mon], stdout=open(d + "/qemu.out", "w"), stderr=subprocess.STDOUT); t0 = time.time(); shots = 0; end = "time is up"
    def hmp(c):
        s = socket.socket(socket.AF_UNIX); s.connect(mon); s.settimeout(3); s.recv(4096); s.sendall((c + "\n").encode()); time.sleep(0.4); s.close()
    def shot(name):
        try:	# the changed QEMU has no PNG
            if "smp" not in n: hmp("screendump %s/%s.png -f png" % (d, name)); return
            hmp("screendump %s/x.ppm" % d); time.sleep(0.6); from PIL import Image; Image.open(d + "/x.ppm").save("%s/%s.png" % (d, name))
        except OSError: pass
    def bar(f):	# is the desktop's menu bar there: a light strip along the top, over something darker (the firmware's and GRUB's pictures are light all over)
        from PIL import Image
        try: i = Image.open("%s/%s.png" % (d, f)).convert("L"); w, h = i.size; m = lambda b: sum(b.histogram()[215:]) / (b.size[0] * b.size[1]); return m(i.crop((0, 2, w, 18))) > .85 and m(i.crop((0, h // 2, w, h))) < .5
        except OSError: return False
    typed = not keys; seen = asked = up = 0
    while time.time() - t0 < secs:
        time.sleep(1); t = time.time() - t0
        if p.poll() is not None: end = "QEMU ended (%s)" % p.returncode; break
        if not typed and 3 < t: 	# GRUB comes up within some seconds: press until its menu has gone
            try: hmp("sendkey " + keys)
            except OSError: pass
            if n in ("g4text", "grub2g") and t > 9:	# a key stops the menu's clock
                if n == "grub2g": hmp("sendkey v"); time.sleep(1)	# (down: with QEMU's firmware the arrow keys go to the last entry)
                hmp("sendkey ret"); typed = True
            if t > 14 or os.path.exists(d + "/log") and b"Linux version" in open(d + "/log", "rb").read(): typed = True
        if n == "ask" and asked < 2 and t > secs * (asked + 1) / 3:
            asked += 1
            for k in "plwtm" if asked == 2 else "plw":
                hmp("sendkey alt-sysrq-" + k); time.sleep(2)
        if t >= seen:
            shot("t%03d" % int(t)); seen = t + 20
            if n[:2] == "g4":	# a G4 has G4 Linux's own system, without our self-test: the desktop is there when the picture says so
                if not up and t > 60 and bar("t%03d" % int(t)): up = t; print("%s: the desktop's menu bar after %d s" % (n, t), flush=True)
                if up and t > up + 80: shot("desktop"); hmp("sendkey ret"); time.sleep(150); shot("install"); end = "desktop"; break	# Return: the welcome window's Install button
        x = open(d + "/log", "rb").read().decode("latin1") if os.path.exists(d + "/log") else ""
        if "G5TEST finished" in x and n not in STAY: end = "self-test finished"; time.sleep(3); shot("desktop"); hmp("sendkey ret"); time.sleep(20); shot("install"); break	# Return: the welcome window's Install button
        if n == "smp2i" and "G5TEST desktop" in x:
            time.sleep(60); shot("desktop"); hmp("sendkey ret"); time.sleep(25); shot("install"); end = "Install button pressed"; break
        if "Kernel panic" in x: end = "kernel panic"; time.sleep(2); break
    shot("end"); time.sleep(1); 
    if p.poll() is None: p.terminate(); p.wait()
    x = open(d + "/log", "rb").read().decode("latin1").replace("\r", "") if os.path.exists(d + "/log") else ""; r[n] = (end, int(time.time() - t0), x)
for n in sys.argv[2:]:	# a second machine of the same name would lose its monitor when the first one ends
    if subprocess.run(["pgrep", "-f", "%s/boot/%s/log" % (G, n)], stdout=subprocess.DEVNULL).returncode == 0: sys.exit(n + " is still running")
r = {}; T = [threading.Thread(target=one, args=(n, int(sys.argv[1]))) for n in sys.argv[2:]]; [t.start() for t in T]; [t.join() for t in T]
for n, (end, s, x) in r.items():
    print("=== %s: %s after %d s" % (n, end, s)); l = [y for y in x.split("\n") if "G5TEST" in y]; print("\n".join(l) if l else "\n".join(x.split("\n")[-14:]))
print("BOOT_DONE")
