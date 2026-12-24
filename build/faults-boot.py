# In the container: the two test kernels of faults.sh in QEMU, side by side. "firmware" = as usual, the firmware writes to the screen; "silent" =
# it writes to the serial port, so that it names no boot display, as an iMac G5 started with the C key does. About a minute.
import os, socket, subprocess, sys, time
G = "/w/ppc/g5l"; D = G + "/boot/faults"; os.makedirs(D, exist_ok=True)
INIT = """#!/bin/busybox sh
/bin/busybox --install -s /bin; export PATH=/bin
mount -t proc proc /proc; mount -t sysfs sysfs /sys; mount -t devtmpfs dev /dev
{ echo; echo "T screens: $(ls /sys/bus/platform/devices | grep display | tr '\\n' ' ')"
echo "T fb0: $(cat /sys/class/graphics/fb0/name 2>/dev/null || echo none)"
echo "T fan parts: $(ls $(find /sys/devices/platform -name 'windfarm*') | grep -E 'clamp|-' | tr '\\n' ' ')"
echo "T speed: $(cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_driver 2>&1)"; } > /dev/ttyS0 2>&1
i=0; while [ $i -lt 12 ]; do echo "This line was written to the screen by Linux" > /dev/tty0; i=$((i+1)); done
echo "T end" > /dev/ttyS0; while :; do sleep 60; done
"""
t = D + "/ird"; subprocess.run("rm -rf ird; cp -r %s/ird ird" % G, shell=True, cwd=D, check=True); open(t + "/init", "w").write(INIT); os.chmod(t + "/init", 0o755)
subprocess.run("cd ird && find . | cpio -o -H newc --quiet > ../ird.cpio", shell=True, cwd=D, check=True)
run = {}
for k in ("before", "after"):
    for w in ("firmware", "silent"):
        n = k + "-" + w; mon = "/tmp/g5l-f-%s.mon" % n; log = "%s/%s.log" % (D, n)
        for f in (mon, log):
            if os.path.exists(f): os.remove(f)
        run[n] = (subprocess.Popen(["qemu-system-ppc64", "-M", "mac99,via=pmu" + (",graphics=off" if w == "silent" else ""), "-cpu", "970fx", "-m", "512", "-g", "1024x768x32", "-display", "none", "-no-reboot", "-net", "none", "-serial", "file:" + log,
            "-monitor", "unix:%s,server,nowait" % mon, "-kernel", "%s/kout-%s/vmlinux" % (G, k), "-initrd", D + "/ird.cpio", "-append", "console=ttyS0 console=tty0"], stdout=open(D + "/" + n + ".out", "w"), stderr=subprocess.STDOUT), mon, log)
t0 = time.time(); left = set(run)
while left and time.time() - t0 < 60:
    time.sleep(1)
    for n in list(left):
        p, mon, log = run[n]; x = open(log, errors="replace").read() if os.path.exists(log) else ""
        if "T end" in x or "Kernel panic" in x or p.poll() is not None: left.discard(n)
time.sleep(2)
for n, (p, mon, log) in run.items():
    x = open(log, errors="replace").read() if os.path.exists(log) else ""; print("=== %s%s" % (n, "" if "T end" in x else " (DID NOT FINISH)"))
    if p.poll() is None:
        s = socket.socket(socket.AF_UNIX); s.connect(mon); s.settimeout(3); s.recv(4096); s.sendall(("screendump %s/%s.png -f png\n" % (D, n)).encode()); time.sleep(1); s.close(); p.terminate(); p.wait()
    from PIL import Image
    try: im = Image.open("%s/%s.png" % (D, n)).convert("L"); print("picture %dx%d, %d bright dots" % (*im.size, sum(im.histogram()[100:])))
    except Exception as e: print("no picture:", e)
    print("\n".join(l.strip() for l in x.splitlines() if l.startswith("T ") or any(w in l for w in ("wf_cpufreq", "fake-g5", "boot display", "frame buffer", "offb", "windfarm: "))))
print("FAULTS_BOOT_DONE")
