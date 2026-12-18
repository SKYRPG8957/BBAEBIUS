"""Compare world-space foot drift for identical held-guard input in UE."""
import re,sys,math,statistics,hashlib
from pathlib import Path

def visible(root):
    """Fixed 16:9 footwork camera. The dark shorts pass above both knees.
    A late character render proxy leaves uniformly bright sand in this region
    even when animated boots, sword, cloak and all joint positions are valid.
    """
    import numpy as np
    from PIL import Image
    missed=[]
    for n in (45,74,79,84,89,94,99,104,166,188,211,232):
        path=root/'Test/Saved'/f'Plant{n}.png'
        with Image.open(path) as frame:
            if frame.width*9!=frame.height*16:raise ValueError('Unexpected camera ratio')
            pixels=np.asarray(frame.convert('RGB').resize((480,270)))
        region=pixels[165:182,208:295].mean(axis=-1)
        if (region<42).mean()<.17 or region.std()<16:missed.append(n)
    if missed:raise ValueError(f'Body silhouette missing at {missed}')
    print('Body present in all 12 footwork views')

def read(root):
    log=(root/'Feet.log').read_text(encoding='utf8',errors='replace')
    if not all(x in log for x in ('ARENA_FEET_END','LogExit: Exiting.','CLOSE_FOLEY ready=1')):
        raise ValueError('incomplete run')
    if any(x in log for x in (': Error:','Fatal error:','Ensure condition failed:')):
        raise ValueError('engine errors')
    visible(root)
    rows=[]
    for line in log.splitlines():
        if 'PLANT n=' in line:
            rows.append({k:float(v) for k,v in re.findall(r'(\w+)=(-?[\d.]+)',line)})
    if len(rows)<264:raise ValueError(len(rows))
    if not all((root/'Test/Saved'/f'Plant{i}.png').is_file() for i in (74,84,89,94,99,166,188,211)):
        raise ValueError('missing footwork screenshots')
    return rows

def check(root,reference):
    binary='Windows/BBAEBIUS/Binaries/Win64/BBAEBIUS.exe'
    def sha(p):
        with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
    if sha(root/binary)!=sha(reference/binary):raise ValueError('different builds')
    rows,base=read(root),read(reference)
    if any(x['w']!=0 for x in base):raise ValueError('reference has IK')
    ref={int(r['n']):r for r in base}
    for foot,phase in (('r',.5),('l',0)):
        new=[];old=[];high=[]
        for a,b in zip(rows,rows[1:]):
            n=int(b['n'])
            if not (74<=n<130 or 166<=n<218):continue
            if b['w']<.99:raise ValueError('stride weight')
            if abs(ref[n]['base']-b['base'])>.1:raise ValueError('different input')
            u=(b['phase']/math.tau+phase)%1
            if not .055<u<.32:continue
            def dist(x,y):return math.hypot(x[foot+'x']-y[foot+'x'],x[foot+'y']-y[foot+'y'])
            new.append(dist(a,b));old.append(dist(ref[n-1],ref[n]))
            high.append(b[foot+'z'])
        if len(new)<16:raise ValueError(len(new))
        avg,was=statistics.mean(new),statistics.mean(old)
        print(foot,len(new),'stance movement cm per frame',round(was,3),'->',round(avg,3),'ankle height',min(high),max(high))
        if avg>=was*.6 or min(high)<8 or max(high)>16:raise ValueError('foot contact out of tolerance')

if __name__=='__main__':check(*map(Path,sys.argv[1:]))
