"""Check the actual mesh samples and the out-of-range control."""
from pathlib import Path
import sys,re

s=(Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/ArenaMode.cpp').read_text(encoding='utf-8-sig')
assert 'FFallingWeapon::Attachment(Hero.Sword)' in s and 'Board.TransformPosition(Loc)' in s
assert 'TEXT("ArenaStepMiss")))Gap+=2.6f;' in s
for name in sys.argv[1:]:
    text=Path(name).read_text(encoding='utf-8-sig',errors='replace')
    data=[dict(cell.split('=',1) for cell in row.split()) for row in re.findall(r'\bARENA_STEP_EDGE ([^\r\n]+)',text)]
    assert len(data)==730 and 'ARENA_STEP_END actions=31' in text
    if '-ArenaStepMiss' in text:
        assert 'ARENA_STEP_HIT' not in text
    for case in range(4):
        rows=[row for row in data if int(row['c'])==case]
        assert len(rows)==146 and any(row['active']=='1' for row in rows)
        rim=min(float(r['rim']) for r in rows)
        tip=min(float(r['lower']) for r in rows)
        print(case,'rim cm',rim,'blade clearance m',tip)
        assert tip>=0 and rim>=0
print('PASS edge probe. Supplied replays',len(sys.argv)-1)
