"""Check real sockets and screenshots on the unmodified player camera."""
from pathlib import Path
import re,sys,math
def check(folder,grip=False):
    log=(folder/'Hand.log').read_text(encoding='utf8',errors='replace')
    if any(t not in log for t in ('ARENA_HAND_END','LogExit: Exiting.')):raise ValueError('incomplete')
    shots={}
    for line in log.splitlines():
        if 'HAND frame=' not in line:continue
        row={k:float(v) for k,v in re.findall(r'(\w+)=(-?[\d.]+)',line)}
        frame=int(row['frame'])
        if frame in shots or not row['eyes'] or row['locked']:raise ValueError(line)
        if not 0<row['error']<11:raise ValueError(('hand to grip distance',line))
        shot=folder/f'Test/Saved/Hand{frame}.png'
        if shot.stat().st_size<80000:raise ValueError(shot)
        if row['yaw']!=(.31 if frame==322 else 0) or row['pitch']!=(.40 if frame==322 else 0):
            raise ValueError(('unexpected camera turn',line))
        shots[frame]=row
    if len(shots)!=18 or not shots[91]['guard'] or shots[135]['guard']:raise ValueError('guard')
    if max(r['swing'] for r in shots.values())<.35:raise ValueError('cut')
    if grip:
        entries=re.findall(r'GRIP frame=(\d+) dot=(-?[\d.]+) gap=([\d.]+)',log)
        if len(entries)!=len(shots) or {int(n) for n,_,_ in entries}!=set(shots):
            raise ValueError('missing grip trace')
        for n,axis,gap in entries:
            if float(gap)>.25 or (int(n) in (52,73,113,170,355) and float(axis)<.98):
                raise ValueError(('offset or grip angle',n,axis,gap))
        print('worst alignment',min(float(a) for _,a,_ in entries),'max gap cm',max(float(d) for _,_,d in entries))
    for frame in (52,73,170,355):
        r=shots[frame]
        width=r['depth']*math.tan(math.radians(91/2))
        if width<10:raise ValueError(('near clip',frame))
        x=.5+.5*r['side']/width
        y=.5-.5*r['up']*16/(width*9)
        print('hand center',frame,round(x,3),round(y,3),'grip cm',r['error'])
        if not .5<x<1 or not .45<y<1:raise ValueError(('off screen',frame))
if __name__=='__main__':check(Path(sys.argv[1]),'--grip' in sys.argv)
