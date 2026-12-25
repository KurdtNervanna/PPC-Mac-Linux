# ask.py NAME COMMAND [SECONDS]: runs a command in the root shell of a Mac that boot.py started with "ask" in its name, and prints what it says
import re, socket, sys, time
s = socket.socket(socket.AF_UNIX); s.connect("/tmp/n-%s.ser" % sys.argv[1]); s.settimeout(1); w = float(sys.argv[3]) if len(sys.argv) > 3 else 40
s.sendall(b"\n"); time.sleep(.3); s.sendall(("stty -echo cols 200 2>/dev/null; echo A''SK; { %s ; } 2>&1; echo A''SKED\n" % sys.argv[2]).encode()); b = b""; t = time.time()
while time.time() - t < w and b"ASKED" not in b:
    try: b += s.recv(65536)
    except TimeoutError: pass
x = b.decode("utf-8", "replace").replace("\r", ""); m = re.search(r"\nASK\n(.*?)(ASKED|$)", "\n" + x, re.S); print(re.sub(r"\x1b\[[0-9;?]*[a-zA-Z]", "", m.group(1) if m else x))
