"""Compare the blocked blade at impact to the subsequent 60 Hz recoil arc."""
from pathlib import Path
import re,math,sys
def check(folder,extended=False):
    log=(folder/('Range.log' if extended else 'Guard.log')).read_text(encoding='utf8',errors='replace')
    if 'ARENA_GUARD_END' not in log or 'LogExit: Exiting.' not in log:raise ValueError('incomplete')
    cases=re.split(r'GUARD_BEGIN id=\d+',log)[1:]
    if len(cases)!=10:raise ValueError('missing scenes')
    checks=wood=0
    for idx,s in enumerate(cases):
        material=re.findall('GUARD_MATERIAL wood=(\\d) radius=([\\d.]+)',s)
        samples=[tuple(map(float,a)) for a in re.findall(r'REBOUND t=([\d.]+) x=(-?[\d.]+) y=(-?[\d.]+) z=(-?[\d.]+)',s)]
        if not material:
            if samples:raise ValueError((idx,'false deflection'))
            continue
        if len(material)!=1 or len(samples)<10:raise ValueError(('missing rebound',idx,len(samples)))
        checks+=1
        wood+=int(material[0][0])
        if abs(samples[0][0]-.35)>.0001:raise ValueError('impact timing')
        steps=[]
        for a,b in zip(samples[:10],samples[1:11]):
            dot=sum(x*y for x,y in zip(a[1:],b[1:]))
            delta=math.degrees(math.acos(min(1,max(-1,dot))))
            steps.append(delta)
        print(idx,material[0],'degrees first/max',round(steps[0],1),round(max(steps),1))
        if max(steps)>24 or sum(steps)<4:raise ValueError(('edge discontinuity',idx))
    print('blocks',checks,'wood',wood)
    if extended:
        if checks<2:raise ValueError('no reachable shield')
    elif checks!=7:raise ValueError('guard count')
if __name__=='__main__':check(Path(sys.argv[1]),'--range' in sys.argv)
