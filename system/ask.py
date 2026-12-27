# ask.py NAME COMMAND [SECONDS]: runs a command in the root shell of a Mac that boot.py started with "ask" in its name, and prints what it says
import os, re, socket, sys, time
s = socket.socket(socket.AF_UNIX); s.connect("/tmp/n-%s.ser" % sys.argv[1]); s.settimeout(1); m = "%d" % (os.getpid() + time.time_ns() % 100000 * 100000); w = float(sys.argv[3]) if len(sys.argv) > 3 else 40
s.sendall(b"\n"); time.sleep(.3); s.sendall(("stty -echo cols 200 2>/dev/null; echo A''SK%s; { %s ; } 2>&1; echo A''SKED%s\n" % (m, sys.argv[2], m)).encode()); b = b""; t = time.time()
while time.time() - t < w and ("ASKED" + m).encode() not in b:
    try: b += s.recv(65536)
    except TimeoutError: pass
x = b.decode("utf-8", "replace").replace("\r", ""); r = re.search(r"\nASK%s\n(.*?)(ASKED%s|$)" % (m, m), "\n" + x, re.S); print(re.sub(r"\x1b\[[0-9;?]*[a-zA-Z]", "", r.group(1) if r else x))
