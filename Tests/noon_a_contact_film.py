from pathlib import Path
from array import array
import re,sys

src=(Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/ArenaMode.cpp').read_text('utf-8-sig')
assert 'ArenaContactFilm' in src and 'PoleCheck!=SurfaceCheck' in src
assert src.index('Runtime->PoleView(')<src.index('Runtime->FilmContact(')
assert 'ProofAudio.Num()==(ContactFrame-1)*3200' in src
for folder in sys.argv[1:]:
    p=Path(folder)
    assert p.name in ('PoleFilm','SurfaceFilm')
    data=p.with_suffix('.log').read_text('utf-8-sig',errors='ignore')
    end=re.findall(r'ARENA_CONTACT_FILM frames=(\d+) bytes=(\d+)',data)
    assert len(end)==1
    count,size=map(int,end[0])
    assert 0<count<4800 and size==count*3200
    assert re.search(r'ARENA_(?:POLE|SURFACE)_END [^\r\n]*failures=0',data)
    keys=re.findall(r'ARENA_CONTACT_KEY index=(\d+) case=(\d+) age=(\d+) name=(\S+)',data)
    assert len(keys)==len({int(x[0]) for x in keys})
    assert all(0<=int(x[0])<count for x in keys)
    assert len(keys)>=8
    if ' -ArenaHideCheck' in data: assert len(keys)>=12
    if ' -ArenaPoleGround' in data: assert any(x[1]=='8' and 'caught' in x[3] for x in keys)
    files=sorted(p.glob('Frame*.png'))
    assert len(files)==count,(len(files),count)
    for i,f in enumerate(files):
        with f.open('rb') as stream:
            assert f.name=='Frame%05d.png'%i and stream.read(8)==b'\x89PNG\r\n\x1a\n'
    buf=array('h',(p/'Mix48.pcm').read_bytes())
    assert len(buf)==count*1600 and max(buf)>100 and min(buf)<-100
    print(p.name,len(keys),'checked key frames',count,'total, peak',max(max(buf),-min(buf)))
print('rendered contact capture and game sound checks passed')
