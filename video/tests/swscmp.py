# swscmp.py A B: how far apart the two sets of pictures are, worst first (channels of 8 bits; 565 by its own channels)
import sys,os
import numpy as np
A,B=sys.argv[1:3]; r=[]
for n in sorted(os.listdir(A)):
    if n.startswith('err'): continue
    try: a=np.fromfile(f'{A}/{n}',np.uint8); b=np.fromfile(f'{B}/{n}',np.uint8)
    except FileNotFoundError: r.append((999,0,n)); continue
    if a.size!=b.size or not a.size: r.append((998,0,n+f' {a.size} {b.size}')); continue
    if '565' in n:
        a=a.view('>u2'); b=b.view('>u2'); d=np.maximum.reduce([abs((a>>11).astype(int)-(b>>11)),abs((a>>5&63).astype(int)-(b>>5&63)),abs((a&31).astype(int)-(b&31))])
    else: d=abs(a.astype(int)-b)
    r.append((int(d.max()),float(d.mean()),n))
from collections import Counter
print(f'{A} against {B}: {len(r)} pictures, greatest difference -> how many:',dict(sorted(Counter(x[0] for x in r).items())))
for x in sorted(r,reverse=True)[:int(os.environ.get("TOP","25"))]: print('  max %3d  mean %.3f  %s'%x)
