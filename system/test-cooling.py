# test-cooling.py: tries cooling.c on made-up Macs: folders that look like a Mac's /sys and /proc, with simulated heat, dust, dead sensors and missing fan
# control. 50 times faster than life, all Macs at once; about 30 seconds (on a busy computer PACE=.045, a minute). python3 -I test-cooling.py   (needs gcc; runs on any Linux)
import os, shutil, signal, subprocess, sys, tempfile, threading, time
H = os.path.dirname(os.path.abspath(__file__)); D = tempfile.mkdtemp(prefix="cooling-"); S = float(os.environ.get("PACE", ".02")); bad = []
subprocess.run(["gcc", "-std=gnu99", "-O2", "-Wall", "-Wextra", "-Wno-unused-parameter", "-Wno-format-truncation", "-o", D + "/cooling", H + "/cooling.c", "-lm"], check=True)
open(D + "/no.c", "w").write("""#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
ssize_t write(int d, const void *b, size_t n) { static ssize_t (*real)(int, const void *, size_t); if (!real) real = dlsym(RTLD_NEXT, "write"); if (n == 8 && !memcmp(b, "ondemand", 8)) { errno = EINVAL; return -1; } return real(d, b, n); }
"""); subprocess.run(["gcc", "-shared", "-fPIC", "-o", D + "/no.so", D + "/no.c", "-ldl"], check=True)	# a speed driver that refuses "ondemand"
W = "/sys/devices/platform/windfarm.0/"; A = "/sys/devices/platform/temperatures/"; P = "/sys/devices/system/cpu/cpufreq/policy0/"; T = "/sys/bus/platform/devices/temperature/"; F = "/sys/fs/cgroup/user.slice/cgroup.freeze"

class Mac:
    def __init__(m, name, model, kind, speeds=None, refuse=False, conf=None, load=1.0, air=1.0, room=24.0, power=None, hook=None, seconds=400):
        m.name, m.kind, m.speeds, m.load, m.air, m.room, m.hook, m.seconds = name, kind, speeds, load, air, room, hook, seconds
        m.R = "%s/%s" % (D, name.replace(" ", "-")); m.t = room + 15; m.fan = 0.2; m.top = 0; m.frozen = 0; m.ticks = 0; m.minutes = []; m.dead = m.noloop = False; m.off = None; m.stat = [0, 0]; m.power = power or 60
        m.w("/proc/device-tree/model", model + "\0"); m.w("/proc/uptime", "200.0 1.0"); m.w(F, "0"); m.w("/usr/libexec/ppc/cooling-notice", '#!/bin/sh\necho "$1" >> %s/notices\n' % m.R); os.chmod(m.R + "/usr/libexec/ppc/cooling-notice", 0o755); os.makedirs(m.R + "/run"); m.w("/etc/x", ""); os.makedirs(m.R + "/dev/input"); m.keys = m.plug("event0")
        if conf: m.w("/etc/ppc-speed", conf + "\n")
        m.w("/bin/systemctl", '#!/bin/sh\necho "$@" >> %s/systemctl.log\n' % m.R); os.chmod(m.R + "/bin/systemctl", 0o755)
        if speeds:
            for f, v in (("cpuinfo_min_freq", speeds[0]), ("cpuinfo_max_freq", speeds[1]), ("scaling_max_freq", speeds[1]), ("scaling_min_freq", speeds[0]), ("scaling_cur_freq", speeds[1]), ("scaling_governor", "performance")): m.w(P + f, str(v) + "\n")
            if not refuse: [m.w("/sys/devices/system/cpu/cpufreq/ondemand/" + f, "1\n") for f in ("sampling_rate", "up_threshold", "sampling_down_factor")]
        m.write(); e = dict(os.environ, COOLING_ROOT=m.R, COOLING_SECOND=str(int(S * 1000)), PATH=m.R + "/bin:" + os.environ["PATH"])
        if refuse: e["LD_PRELOAD"] = D + "/no.so"
        m.log = open(m.R + "/log", "w"); m.p = subprocess.Popen([D + "/cooling"], env=e, stdout=m.log, stderr=m.log)
    def plug(m, name): os.mkfifo(m.R + "/dev/input/" + name); return os.open(m.R + "/dev/input/" + name, os.O_RDWR | os.O_NONBLOCK)	# stands for a keyboard
    def touch(m, d=None): os.write(d or m.keys, b"x" * 16)
    def low(m): return int(m.r(P + "scaling_min_freq"))
    def w(m, f, v):	# in one piece, as sysfs gives it
        p, q = m.R + f, m.R + "/part"; os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(q, "w") as o: o.write(v)
        os.rename(q, p)
    def r(m, f):
        try: return open(m.R + f).read().strip()
        except OSError: return ""
    def write(m):
        t = "%.3f\n" % m.t
        if m.kind in ("imac", "noclue"):
            m.w(W + "cpu-temp", "<HW FAULT>\n" if m.dead else t); m.w(W + "hd-temp", "44.000\n"); m.w(W + "cpu-power", "30.000\n"); m.w(W + "cpu-fan", "%d RPM\n" % (1000 + 2800 * m.fan)); m.w(W + "system-fan", "1200 RPM\n"); m.w(W + "cpufreq-clamp", "0\n")
            if m.kind == "imac": m.w(W + "cpu-temp-limit", "90.000\n"); m.w(W + "cpu-temp-target", "72.000\n"); m.w(W + "control-loop", "never\n" if m.noloop else "1\n")
        if m.kind == "quad":
            for i in range(4): m.w(W + "cpu-temp-%d" % i, "%.3f\n" % (m.t - i))
            for f in ("cpu-rear-fan-0", "cpu-front-fan-0", "cpu-pump-0", "backside-fan"): m.w(W + f, "%d RPM\n" % (1000 + 2800 * m.fan))
            m.w(W + "backside-temp", "61.000\n"); m.w(W + "cpu-temp-limit", "95.000\n"); m.w(W + "cpu-temp-target", "82.000\n"); m.w(W + "control-loop", "0\n")
        if m.kind == "book":
            for i, v in ((1, m.t), (2, m.t + 5)): m.w(A + "sensor%d_temperature" % i, "%d\n" % v)
            m.w(A + "sensor1_limit", "50\n"); m.w(A + "sensor2_limit", "70\n"); m.w(A + "sensor1_location", "CPU BOTTOMSIDE\n"); m.w(A + "sensor2_location", "GPU ON DIE\n"); m.w(A + "sensor1_fan_speed", "%d\n" % (3000 * m.fan))
        if m.kind == "doors": m.w(T + "cpu_temperature", "%.1f\n" % m.t); m.w(T + "case_temperature", "33.0\n")
        m.w("/proc/stat", "cpu  %d 0 0 %d 0 0 0 0\ncpu0 1 1 1\n" % tuple(m.stat))
    def live(m):	# one second of this Mac's life, in S seconds
        aim, wide = {"imac": (72, 6), "noclue": (72, 6), "quad": (82, 6), "book": (50, 8), "doors": (56, 4), "none": (60, 9)}[m.kind]
        gov, frz = m.r(P + "scaling_governor"), m.r(F) == "1"; speed = 1.0
        if m.speeds:
            top = int(m.r(P + "scaling_max_freq") or m.speeds[1]); cur = m.speeds[0] if gov == "powersave" or (gov == "ondemand" and m.load < .5) else m.speeds[1]; cur = min(max(cur, m.low()), top); m.cur = cur; speed = cur / m.speeds[1]; m.w(P + "scaling_cur_freq", "%d\n" % cur)
        m.frozen += frz; m.ticks += 1; busy = 0 if frz else m.load; m.stat[0] += int(100 * busy); m.stat[1] += int(100 * (1 - busy))
        if m.ticks % 5 == 0 and m.r("/systemctl.log"): m.power = 0	# it has shut down
        heat = m.power * (.25 + .75 * busy) * speed ** 1.6; want = max(.15, min(1, (m.t - aim) / wide + .4)); m.fan += max(-.05, min(.2, want - m.fan)); m.t += (heat - (m.t - m.room) * (.35 + 1.3 * m.fan * m.air)) / 25; m.top = max(m.top, m.t); m.write()
    def whole(m):
        t = time.time()
        for n in range(m.seconds):
            if m.hook: m.hook(m, n)
            m.live(); t += S; time.sleep(max(0, t - time.time()))
        m.state = m.r("/run/ppc-cooling/state"); m.p.send_signal(signal.SIGTERM); m.p.wait(5); m.log.close(); m.text = open(m.R + "/log").read(); m.notes = m.r("/notices"); m.calls = m.r("/systemctl.log")

def at(second, **kw):
    def h(m, n):
        if n == second: [setattr(m, k, v) for k, v in kw.items()]
    return h
def words(m, n):
    if n in (50, 100, 150): m.w("/run/ppc-cooling/speed", {50: "reduced", 100: "warp", 150: "highest"}[n] + "\n")
    if n in (90, 140, 190): m.minutes.append((m.r(P + "scaling_governor"), m.r("/run/ppc-cooling/speed"), m.r("/etc/ppc-speed")))
def work(m, n):	# idle, busy from 60 to 90, idle again
    m.load = 1.0 if 60 <= n < 90 else .03
    if n in (50, 64, 88, 110): m.minutes.append(m.cur)
def hand(m, n):	# idle; a key at 60; the mouse from 80 to 100; a second keyboard, plugged in at 120, at 130
    if n == 60 or 80 <= n < 100: m.touch()
    if n == 120: m.other = m.plug("event1")
    if n == 130: m.touch(m.other)
    if n in (55, 62, 75, 98, 115, 132, 145): m.minutes.append(m.cur)
def typing(m, n):	# without a pause, on a Mac that gets too warm
    m.touch(); clean(m, n)
    if "level" in m.r("/run/ppc-cooling/state") and "level 0" not in m.r("/run/ppc-cooling/state"): m.both = max(getattr(m, "both", 0), m.low())
def clean(m, n):
    if n == 250: m.air = 1.0
    if n in (240, 890): m.minutes.append(m.r(P + "scaling_max_freq"))
I, Q = (1050000, 2100000), (1250000, 2500000)
macs = dict(well=Mac("iMac G5 at full work", "PowerMac8,2", "imac", I), dust=Mac("iMac G5 with dust", "PowerMac8,2", "imac", I, air=.12, room=27, hook=clean, seconds=900), stuck=Mac("iMac G5 fan stands still", "PowerMac8,2", "imac", I, air=.0, room=34, power=120), fire=Mac("iMac G5 nothing helps", "PowerMac8,2", "imac", I, air=.0, room=45, power=420), sensor=Mac("iMac G5 sensor dies", "PowerMac8,2", "imac", I, hook=at(100, dead=True)),
    noloop=Mac("iMac G5 no fan control", "PowerMac8,2", "imac", I, load=.1, hook=lambda m, n: setattr(m, "noloop", True)), old=Mac("G5 kernel that tells no limits", "PowerMac8,1", "noclue", I), empty=Mac("G5 without windfarm", "PowerMac12,1", "none", I, load=.1), bare=Mac("G5 without windfarm and speed driver", "PowerMac8,2", "none", load=.1), quad=Mac("Quad at full work", "PowerMac11,2", "quad", Q, power=110, air=1.5),
    quadwarm=Mac("Quad in a hot room with dust", "PowerMac11,2", "quad", Q, power=110, room=36, air=.6), book=Mac("PowerBook 15 inch", "PowerBook5,6", "book", (833000, 1667000), power=36), bookwarm=Mac("PowerBook on a blanket", "PowerBook6,8", "book", (750000, 1499000), refuse=True, power=36, air=.1, room=28),
    steps=Mac("PowerBook changes speed here", "PowerBook6,2", "book", (612000, 1224000), refuse=True, power=25, hook=work, seconds=130), doors=Mac("Drive Doors at full work", "PowerMac3,6", "doors", power=52), doorswarm=Mac("Drive Doors with dust", "PowerMac3,6", "doors", power=52, air=.15, room=28), saw=Mac("Power Mac G4 without sensors", "PowerMac3,1", "none"),
    mode=Mac("speed chosen by hand", "PowerMac8,2", "imac", I, load=.1, hook=words, seconds=200), kept=Mac("speed kept from last time", "PowerMac8,2", "imac", I, conf="reduced", load=.1, seconds=60), qemu=Mac("emulated G5", "PowerMac3,1", "none"),
    typing=Mac("iMac G5 with dust and somebody typing", "PowerMac8,2", "imac", I, air=.12, room=27, hook=typing, seconds=900))
def run(some):
    th = [threading.Thread(target=m.whole) for m in some]; [t.start() for t in th]; [t.join() for t in th]
run(macs.values())
late = dict(hand=Mac("iMac G5 with a hand on it", "PowerMac8,2", "imac", I, load=.05, hook=hand, seconds=150), handstep=Mac("PowerBook with a hand on it", "PowerBook6,2", "book", (612000, 1224000), refuse=True, power=25, load=.05, hook=hand, seconds=150))	# by themselves, as moments count here
run(late.values()); macs.update(late)
def check(k, what, ok):
    m = macs[k]; print("%s  %s: %s (highest %.0f C)" % ("ok  " if ok else "FAIL", m.name, what, m.top))
    if not ok: bad.append(k)
m = macs
check("well", "the fans are enough, never slowed down, 'ondemand' is on", "level" not in m["well"].text and m["well"].r(P + "scaling_governor") == "ondemand" and m["well"].top < 76 and m["well"].r("/sys/devices/system/cpu/cpufreq/ondemand/up_threshold") == "50")
check("dust", "slowed down 4 over the target, stays under 80 of 90; full speed again once clean", "level 1" in m["dust"].text and m["dust"].top < 80 and m["dust"].minutes == [str(I[0]), str(I[1])] and not m["dust"].calls and "cool again" in m["dust"].text)
check("stuck", "slowed and paused: stays under the limit of 90 without a fan, one word on the screen", "level 2" in m["stuck"].text and m["stuck"].frozen > 5 and m["stuck"].top < 88 and not m["stuck"].calls and m["stuck"].notes.count("\n") == 0 and m["stuck"].notes)
check("fire", "an orderly shutdown", m["fire"].calls.startswith("--no-block poweroff") and "shuts down now" in m["fire"].notes and m["fire"].r(F) == "0")
check("sensor", "lowest speed and a word", "can't be read" in m["sensor"].notes and m["sensor"].r(P + "scaling_max_freq") == str(I[0]) and not m["sensor"].calls)
check("noloop", "lowest speed and a word", "no control over this Mac's fans" in m["noloop"].notes and m["noloop"].r(P + "scaling_max_freq") == str(I[0]) and not m["noloop"].calls)
check("old", "works without the kernel's limits", "level" not in m["old"].text and m["old"].top < 77)
check("empty", "lowest speed and a word", "no processor sensor" in m["empty"].notes and m["empty"].r(P + "scaling_max_freq") == str(I[0]))
check("bare", "a word that is true", "can't slow it down either" in m["bare"].notes and "lowest speed" not in m["bare"].notes and not m["bare"].frozen)
check("quad", "the fans are enough, never slowed down", "level" not in m["quad"].text and m["quad"].top < 86)
check("quadwarm", "slowed down, stays under 90 of 95", "level 1" in m["quadwarm"].text and m["quadwarm"].top < 90 and not m["quadwarm"].calls)
check("book", "the fan is enough, never slowed down", "level" not in m["book"].text and "CPU bottomside" in m["book"].state and "GPU on die" in m["book"].state)
check("bookwarm", "slowed down at 62, stays under 70", "level 1" in m["bookwarm"].text and m["bookwarm"].top < 70 and not m["bookwarm"].calls)
check("steps", "slow, fast within seconds of work, slow again: %s" % m["steps"].minutes, m["steps"].minutes == [612000, 1224000, 1224000, 612000])
check("doors", "the fan is enough, no pauses", "level" not in m["doors"].text and m["doors"].frozen == 0)
check("doorswarm", "pauses its programs, stays under 80 with the sensor's own alarm at 75, and none stays paused", "level 2" in m["doorswarm"].text and m["doorswarm"].frozen > 5 and m["doorswarm"].top < 80 and m["doorswarm"].r(F) == "0" and not m["doorswarm"].calls)
check("saw", "nothing to do, nothing done", "level" not in m["saw"].text and not m["saw"].notes and not m["saw"].calls)
check("mode", "reduced, nonsense refused, highest", m["mode"].minutes == [("powersave", "reduced", "reduced"), ("powersave", "reduced", "reduced"), ("performance", "highest", "highest")])
check("kept", "still reduced", m["kept"].r(P + "scaling_governor") == "powersave")
check("qemu", "nothing to do, nothing done", "level" not in m["qemu"].text and not m["qemu"].notes)
lo, hi = I; check("hand", "full speed at a key or the mouse, slow again after, a new keyboard too: %s" % m["hand"].minutes, m["hand"].minutes == [lo, hi, lo, hi, lo, hi, lo])
check("handstep", "the same where the speed is changed here: %s" % m["handstep"].minutes, m["handstep"].minutes == [612000, 1224000, 612000, 1224000, 612000, 1224000, 612000])
check("typing", "typing doesn't keep a warm Mac fast", "level 1" in m["typing"].text and m["typing"].top < 80 and getattr(m["typing"], "both", 0) == lo and not m["typing"].calls)
for k in bad or sys.argv[1:]: print("=== %s\n%s\n--- notices\n%s\n--- calls\n%s\n--- state\n%s" % (m[k].name, m[k].text, m[k].notes, m[k].calls, m[k].state))
shutil.rmtree(D); print("COOLING_TEST_%s" % ("FAILED" if bad else "OK")); sys.exit(bool(bad))
