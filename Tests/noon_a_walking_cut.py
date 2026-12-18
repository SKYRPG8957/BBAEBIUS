"""The walking cut must change support as the fighter travels, without a sliding left plant."""
from pathlib import Path
import re,sys
s=(Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/ArenaMode.cpp').read_text('utf-8-sig')
assert 'Sand::closest(Edge,Shin)' in s
assert '5*StepSpan' in s
if len(sys.argv)>1:
    log=Path(sys.argv[1]).read_text('utf-8-sig',errors='replace')
    rows={}
    for n,body in re.findall(r'ARENA_STEP c=4 f=(\d+) ([^\r\n]+)',log):
        values=dict(token.split('=',1) for token in body.split() if '=' in token)
        rows[int(n)]=tuple(float(x) for x in (values['x'],values['swing'],*values['legs'].split(','),*values['loads'].split(',')))
    assert len(rows)==146
    first,last=rows[57],rows[69]
    assert all(rows[n][1]>0 for n in range(57,70)) and last[0]-first[0]>.30
    assert first[6]<.3 and first[7]>.8 and last[6]>.8 and last[7]<.3
    planted=[rows[n][0]*100+rows[n][2] for n in range(61,70)]
    assert max(planted)-min(planted)<2.5,planted
    print('left plant spread cm',round(max(planted)-min(planted),2))
    samples=[(int(c),int(f),min(float(l),float(r))) for c,f,l,r in
             re.findall(r'ARENA_SELF_EDGE c=(\d+) f=(\d+) left_cm=([\d.-]+) right_cm=([\d.-]+)',log)]
    assert len(samples)==165
    for case in range(3):
        gap,frame=min((g,f) for c,f,g in samples if c==case)
        print('case',case,'min blade/shin clearance cm',gap,'at',frame)
        assert gap>=0
print('self contact measurements and attack step checks present')
