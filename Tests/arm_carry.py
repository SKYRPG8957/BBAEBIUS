"""Measure the two biggest discontinuities from the original fixed-rate fall tests."""
from pathlib import Path
import re,sys

def samples(path):
    log=path.read_text(encoding='utf8',errors='replace')
    if 'KINETICS_END frames=1485' not in log or 'LogExit: Exiting.' not in log:raise ValueError('study incomplete')
    if any(a in log for a in (': Error:','Ensure condition failed:','Fatal error:')):raise ValueError('UE error')
    rows=[]
    for r in log.splitlines():
        if 'MEASURE n=' not in r:continue
        pose={k:float(v) for k,v in re.findall(r'(\w+)=(-?[\d.]+)',r)}
        if pose['n']!=len(rows):raise ValueError('frame order')
        rows.append(pose)
    # On the tick that asks UE to exit the HUD may still read out n=1485.
    if len(rows) not in (1485,1486):raise ValueError(len(rows))
    return rows[:1485]

def check(before,after):
    a,b=map(samples,[before,after])
    for scene,start,end in [(n,19,34) for n in range(6)]+[(7,153,164)]:
        def window(rows):return rows[165*scene+start:165*scene+end+1]
        def peak(rows,member):
            section=window(rows)
            return round(max(abs(x[member]-y[member]) for x,y in zip(section,section[1:])),2)
        old,new=peak(a,'wrist'),peak(b,'wrist')
        print(scene,'right vertical cm/frame',old,new,'left',peak(a,'other'),peak(b,'other'))
        if new>=old*.75:raise ValueError(('right hand discontinuity',scene,new))
        if peak(b,'other')>max(13,peak(a,'other')+1):raise ValueError(('left hand discontinuity',scene))
        for key in ('wrist','other','elbow'):
            if min(r[key] for r in window(b))<2:raise ValueError(('floor',scene,key))
    for x,y in zip(a,b):
        if x['clip']!=y['clip'] or x['amount']!=y['amount']:raise ValueError('clip timing changed')
if __name__=='__main__':check(*map(Path,sys.argv[1:]))
