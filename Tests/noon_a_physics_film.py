from pathlib import Path
import sys
from array import array
from math import sqrt

src=Path(__file__).resolve().parents[1]/'Source/BBAEBIUS'
native=(src/'ArenaMode.cpp').read_text(encoding='utf-8')
assert 'GroundResult,Free,Dt,Man.Skin)' in native
assert 'ArenaStepFilm' in native and 'ArenaTripFilm' in native
assert 'Frame%05d.png' in native
assert 'constexpr int StepSpan=146' in native
assert 'Span=427;' in (src/'FootTripCheck.inl').read_text(encoding='utf-8')
for j in range(1,len(sys.argv)):
    path=Path(sys.argv[j])
    expected={'StepFilm':5*146,'TripFilm':2*427}[path.name]
    files=sorted(path.glob('Frame*.png'))
    assert len(files)==expected, (path,len(files),expected)
    for i,f in enumerate(files):
        with f.open('rb') as file:
            assert f.name=='Frame%05d.png'%i and file.read(8)==b'\x89PNG\r\n\x1a\n'
    audio=array("h",(path/'Mix48.pcm').read_bytes())
    assert len(audio)==expected*1600,(path,len(audio))
    peak=max(abs(x) for x in audio)
    rms=sqrt(sum(x*x for x in audio)/len(audio))
    assert peak>100 and rms>12
    print(path.name,expected,'frames, peak',peak,'RMS',round(rms))
print('real skeleton and continuous film checks OK')
