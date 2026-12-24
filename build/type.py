# In the container: type lines on a running test machine's keyboard: type.py NAME LINE...
import socket, sys, time
K = {" ": "spc", "/": "slash", ".": "dot", "-": "minus", ">": "shift-dot", "|": "shift-backslash", "\\": "backslash", "=": "equal", "'": "apostrophe", "(": "shift-9", ")": "shift-0", "*": "shift-8", ";": "semicolon", "&": "shift-7", "$": "shift-4", "_": "shift-minus", ":": "shift-semicolon", ",": "comma"}
s = socket.socket(socket.AF_UNIX); s.connect("/tmp/g5l-%s.mon" % sys.argv[1]); s.settimeout(2); s.recv(4096)
for l in sys.argv[2:]:
    for c in l: s.sendall(("sendkey %s 40\n" % (K.get(c) or ("shift-" + c.lower() if c.isupper() else c))).encode()); time.sleep(0.12)
    s.sendall(b"sendkey ret\n"); time.sleep(6)
