# In the container of build/: starts the disc in emulated Macs, several at once. boot.py SECONDS NAME[@IMAGE][=STEPS]...: pictures and logs in boot/n-NAME/.
# NAME says which Mac and how: g4... or g5... or g3..., and in it "grub" (the disc's own menu), "file" (startg4, startg5), "usb" (the image as a USB stick),
# "eight" (256 colours, as a real Mac's firmware leaves the screen), "nofb" (the firmware makes no picture), "final" (the disc as it is given out, no serial console),
# "install" (the menu's entry that starts the installer), "own" (no disc: the Mac starts from its disk, by the words in boot/IMAGE.boot), "ask" (a root shell on the serial console, for ask.py), else the kernel directly, with the words of the menu's "try/install". IMAGE: the Mac's own disk, a file in boot/. STEPS: what to try once the desktop is up (root/usr/libexec/ppc/test).
import os, re, socket, subprocess, sys, threading, time
G = "/w/ppc/g5l"; T = G + "/deb3/tmp"
def word(f):    # The menu beside Mac OS X starts everything with $boot. A Mac's firmware has that word, the emulator's hasn't: so it's put into the menu, over the lines about the menu itself
    with open(f, "r+b") as d:
        for i in range(1, 64):
            d.seek(i * 512); m = d.read(512)
            if m[:2] == b"PM" and m[16:48].rstrip(b"\0") == b"bootstrap":
                d.seek(int.from_bytes(m[8:12], "big") * 512); a = d.tell(); b = d.read(8 << 20); o = b.find(b"<COMPATIBLE>"); e = b.find(b"<BOOT-SCRIPT>", o) + 14; n = b"<BOOT-SCRIPT>\n: $boot $load go ;"
                if 0 < o < e: d.seek(a + o); d.write(n.ljust(e - o - 1) + b"\n")
def one(a, secs):
    n, _, steps = a.partition("="); n, _, disk = n.partition("@"); g = n[:2]; own = "own" in n; d = "%s/boot/n-%s" % (G, n); os.makedirs(d, exist_ok=True); [os.remove(d + "/" + f) for f in os.listdir(d)]
    q, cpu, mem = {"g3": ("ppc", "750", "512"), "g4": ("ppc", "7450", "1024"), "g5": ("ppc64", "970fx", "1536")}[g]; m = re.search(r"m(\d+)", n); mem = m.group(1) if m else mem
    iso = G + "/out/" + ("ppc-mac-linux-test.iso" if "final" in n else "p.iso"); mon = "/tmp/n-%s.mon" % n; off = "nofb" in n
    q = ["qemu-system-" + q, "-cpu", cpu, "-M", "mac99,via=pmu" + (",graphics=off" if off else ""), "-m", mem, "-g", "1024x768x8" if "eight" in n else "1440x900x32" if "wide" in n else "1024x768x32", "-display", "none", "-nic", "user,model=sungem", "-chardev", "socket,id=s0,path=/tmp/n-%s.ser,server=on,wait=off,logfile=%s/log" % (n, d), "-serial", "chardev:s0", "-monitor", "unix:%s,server,nowait" % mon]
    if off: q += ["-vga", "none", "-device", "bochs-display"]
    if "stay" not in n: q += ["-no-reboot"]
    if disk: q += ["-drive", "file=%s/boot/%s,if=ide,index=0,format=raw,cache=unsafe" % (G, disk)]
    if own:
        w = open("%s/boot/%s.boot" % (G, disk)).read().strip(); q += ["-prom-env", "auto-boot?=true", "-prom-env", "boot-device=" + w]
        if w.endswith("BootX"): word("%s/boot/%s" % (G, disk))
    else: q += ["-drive", "if=none,id=s,file=%s,readonly=on,format=raw" % iso, "-device", "usb-storage,drive=s"] if "usb" in n else ["-drive", "file=%s,media=cdrom,readonly=on,format=raw" % iso]
    if own: pass
    elif "file" in n: q += ["-prom-env", "auto-boot?=true", "-prom-env", "boot-device=cd:,\\start" + g]
    elif g == "g3" or "ask" not in n and re.search("grub|final|eight|nofb", n): q += ["-boot", "d"]
    else:
        arg = [a for a in re.findall(r"linux \S+ (.*)", open("%s/proj/system/%s.cfg" % (G, g)).read()) if "ppc.install" not in a][0] + " console=ttyS0 console=tty0" + ("" if "ask" in n else " ppc.test=/dev/ttyS0") + " modprobe.blacklist=bochs" + (" systemd.debug_shell=ttyS0 systemd.mask=serial-getty@ttyS0.service" if "ask" in n else "") + (" ppc.install" if "install" in n else "") + (" ppc.steps=" + steps if steps else "")
        q += ["-kernel", G + ("/iso/boot/vmlinux" if g == "g4" else "/kout/vmlinux"), "-initrd", "%s/%s.xz" % (T, g), "-append", arg]
    p = subprocess.Popen(q, stdout=open(d + "/qemu.out", "w"), stderr=subprocess.STDOUT); t0 = time.time(); done = 0; seen = 0; end = "time is up"
    def hmp(c):
        s = socket.socket(socket.AF_UNIX); s.connect(mon); s.settimeout(5); s.recv(4096); s.sendall((c + "\n").encode()); time.sleep(.5); s.close()
    def shot(f):
        try: hmp("screendump %s/%s.png -f png" % (d, f))
        except OSError: pass
    while time.time() - t0 < secs:
        time.sleep(.5); t = time.time() - t0
        if p.poll() is not None: end = "the Mac went off or restarted"; break
        x = open(d + "/log", "rb").read().decode("latin1").replace("\r", "") if os.path.exists(d + "/log") else ""; l = re.findall(r"^TEST .*", x, re.M)
        for y in l[done:]:
            print("%-14s %s" % (n, y), flush=True); m = re.search(r"SHOT (\S+)", y)
            if m: time.sleep(1); shot(m.group(1))
        done = len(l)
        if l and l[-1].endswith("END") and "ask" not in n: end = "tests done"; break
        if "Kernel panic" in x or "rescue shell" in x: end = "PANIC or rescue shell"; time.sleep(2); break
        if t >= seen: shot("t%03d" % int(t)); seen = t + (4 if t < 120 and "every" in n else 3 if l and re.search("restarting|shutting down", l[-1]) else 20)
        if g == "g3" and t > 45: end = "as long as it takes"; break
    shot("end"); time.sleep(.5)
    if p.poll() is None: p.terminate(); p.wait()
    print("=== %s: %s after %d s" % (n, end, time.time() - t0), flush=True)
    if end != "tests done" and "ask" not in n and g != "g3" and "final" not in n: print("\n".join((open(d + "/log", "rb").read().decode("latin1").replace("\r", "") if os.path.exists(d + "/log") else "").split("\n")[-12:]))
Th = [threading.Thread(target=one, args=(a, int(sys.argv[1]))) for a in sys.argv[2:]]; [t.start() for t in Th]; [t.join() for t in Th]; print("BOOT_DONE")
