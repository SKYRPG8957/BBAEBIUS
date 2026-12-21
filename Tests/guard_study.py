"""Guard probes use player input, rendered components and the game's contact trace."""
import re,sys
from pathlib import Path

def check(root,surfaces=False):
    log=(root/'Guard.log').read_text(encoding='utf-8',errors='replace')
    if any(s in log for s in (': Error:', 'Fatal error:', 'Ensure condition failed:')):
        raise ValueError("UE failure")
    for marker in ('ARENA_GUARD_END','LogExit: Exiting.','PORTRAIT_AIR linked=1','CAST_GAZE outfit=-1 ready=1'):
        if marker not in log:raise ValueError(marker)
    cases=re.split(r'GUARD_BEGIN id=\d+',log)[1:]
    if len(cases)!=10:raise ValueError("Incomplete run")
    prev=0
    for i,case in enumerate(cases):
        def values(marker):
            lines=re.findall(marker+r' .+',case)
            if len(lines)!=1:raise ValueError((i,marker,len(lines)))
            return {k:float(v) for k,v in re.findall(r'(\w+)=(-?[\d.]+)',lines[0])}
        result=values('GUARD_RESULT')
        hit=values('BLADE_TOUCH')
        guard=i not in (0,4,7)
        if result['id']!=i or hit['fighter']!=1 or result['touched']!=1:raise ValueError((i,result))
        if hit['guard']!=int(guard) or (hit['bone']==-2)!=guard or (result['hp']==0)!=guard:
            raise ValueError(('guard',i,result,hit))
        if (i==2)!=(result['parries']>prev) or (guard and i!=2)!=(result['reserve']<100):
            raise ValueError(('timing',i,result))
        if surfaces:
            if ('GUARD_MATERIAL ' in case)!=guard:raise ValueError(('material',i))
            if guard:
                mat=values('GUARD_MATERIAL')
                if abs(mat['speed']-hit['speed'])>.011 or mat['slide']>mat['speed']+.01:
                    raise ValueError(('velocity',i,mat,hit))
                if not 0<=mat['radius']<=37.5 or mat['wood'] not in (0,1):
                    raise ValueError(('radius',i,mat))
                if (mat['radius']<12.79 or mat['radius']>31.11) and mat['wood']:
                    raise ValueError(('metal',i,mat))
                print('  surface','wood' if mat['wood'] else 'steel',mat['radius'],'cm')
        prev=result['parries']
        for frame in (41,44,47,54):
            if not (root/f'Test/Saved/Guard{i}_{frame}.png').is_file():raise ValueError(('shot',i,frame))
        print(i,'shield' if guard else 'uncovered',result['hp'],result['reserve'],hit['at'])
if __name__=='__main__':check(Path(sys.argv[1]))
