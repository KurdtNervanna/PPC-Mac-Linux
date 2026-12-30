# snd.py: how far the sound (as numbers from -1 to 1) and the pictures in the ordinary mode are from Debian's
import subprocess,sys,numpy as np,os
from concurrent.futures import ThreadPoolExecutor
V='/w/ppc/g5l/video'; N='/w/ppc/g5l/nsys'; l='/usr/lib/powerpc-linux-gnu'
def run(w,c,a):
    L=l if w=='deb' else f'{V}/out{l}:{l}'
    return subprocess.run(['qemu-ppc-static','-cpu','7447a','-L',N,'-E','LD_LIBRARY_PATH='+L,V+'/out/usr/bin/ffmpeg','-hide_banner','-loglevel','error','-nostdin','-threads','1','-i',f'{V}/clips/{c}',*a,'-'],stdout=subprocess.PIPE).stdout
def snd(c):
    a,b=[np.frombuffer(run(w,c,['-f','f32le']),'<f4').astype(float) for w in ('deb','new')]; n=min(a.size,b.size); d=abs(a[:n]-b[:n]); e=np.sqrt((d**2).mean()); s=np.sqrt((a**2).mean())
    return f'{c}: {a.size} {b.size} samples, greatest difference {d.max():.2e} ({d.max()*32768:.3f} steps of 16-bit sound), {20*np.log10(s/e) if e else 999:.0f} dB below the sound'
def pic(c):
    a,b=[np.frombuffer(run(w,c,['-f','rawvideo']),np.uint8).astype(int) for w in ('deb','new')]; d=abs(a-b) if a.size==b.size else None
    return f'{c}: '+('SIZE '+str((a.size,b.size)) if d is None else f'{(d>0).mean()*100:.1f} % of the values differ, greatest {d.max()}, mean {d.mean():.4f}')
f={'snd':snd,'pic':pic}[sys.argv[1]]
with ThreadPoolExecutor(3) as t:
    for r in t.map(f,sys.argv[2:]): print(r,flush=True)
