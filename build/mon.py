# In the container: one line to a running test machine's monitor: mon.py NAME COMMAND...
import socket, sys, time
s = socket.socket(socket.AF_UNIX); s.connect("/tmp/g5l-%s.mon" % sys.argv[1]); s.settimeout(2); s.recv(4096); s.sendall((" ".join(sys.argv[2:]) + "\n").encode()); time.sleep(1.5)
print(s.recv(65536).decode("latin1")[-600:])
