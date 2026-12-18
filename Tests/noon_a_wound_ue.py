"""Check resolved world contact to socket-local orientation, mesh order and optional UE evidence."""
from pathlib import Path
from argparse import ArgumentParser
import re

root=Path(__file__).resolve().parents[1]
src=(root/'Source/BBAEBIUS/ArenaMode.cpp').read_text('utf-8-sig')
tick=src.split('void AArenaHUD::Tick(',1)[1].split('void AArenaHUD::DrawHUD(',1)[0]
steps=['Trace.reset(Game.boutId)','PreHero=Game.a','Runtime->Blade.sample(',
       'Runtime->EdgeB.Check(', 'Runtime->Trace.record(', 'RecordContact(Hero,PreHero,Game.a)',
       'RecordContact(Rival,PreRival,Game.b)', 'Runtime->Trace.align(',
       'Runtime->Flow.step(', 'Runtime->Drops.draw(', 'Runtime->Flow.draw(',
       'Hero.VisitCuts(', 'Member.VisitCuts(', 'Rival.VisitCuts(', 'Runtime->Upload(Geometry,0,']
assert [tick.index(s) for s in steps]==sorted(tick.index(s) for s in steps)
assert 'InverseTransformPositionNoScale(WorldPoint(Local.point))' in tick
assert 'TransformPositionNoScale(WorldPoint(Mark.point))' in tick
for kind in ('normal','relative'):
    assert f'InverseTransformVectorNoScale(WorldPoint(Local.{kind}))' in tick
assert 'if(!Actor.Skin->IsBoneHiddenByName(Bone))' in tick
assert 'Runtime->Drops.align(' not in tick
print("Arm, leg, head and torso use socket space and one upload")
parser=ArgumentParser()
parser.add_argument('--log',type=Path)
args=parser.parse_args()
if args.log:
    log=args.log.read_text('utf-8',errors='replace')
    rows=[tuple(map(int,m)) for m in re.findall(
        r'ARENA_MARK hero=(\d+) serial=(\d+) bone=(-?\d+) shield=(\d+) type=(\d+) exposed=(\d+)',log)]
    assert 'ARENA_DIRECTION_END swings=5 hits=3 failures=0' in log
    assert len(set((a,s) for a,s,*_ in rows))==len(rows)
    assert all(not shield or kind==0 for _,_,_,shield,kind,_ in rows)
    hits=[b for a,_,b,shield,kind,_ in rows if not a and not shield and kind>0]
    assert len(hits)==3 and 4 in hits and any(6<=i<=8 or 13<=i<=15 for i in hits)
    assert any(9<=i<=11 or 16<=i<=18 for i in hits)
    print('Three unique physical contacts and wound types at bones',hits)
