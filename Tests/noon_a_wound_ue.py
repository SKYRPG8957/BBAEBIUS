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
       'Runtime->Flow.step(', 'Runtime->Steel[I].Step(', 'Runtime->Jets.step(',
       'Runtime->Drops.draw(', 'Runtime->Flow.draw(', 'Runtime->Jets.draw(',
       'Runtime->SkinImpact.Paint(', 'FCuirassContact::Append(',
       'Hero.VisitCuts(', 'Member.VisitCuts(', 'Rival.VisitCuts(', 'Runtime->Upload(Geometry,0,']
assert [tick.index(s) for s in steps]==sorted(tick.index(s) for s in steps)
assert 'InverseTransformPositionNoScale(WorldPoint(Local.point))' in tick
assert 'TransformPositionNoScale(WorldPoint(Mark.point))' in tick
for kind in ('normal','relative'):
    assert f'InverseTransformVectorNoScale(WorldPoint(Local.{kind}))' in tick
assert 'if(!Actor.Skin->IsBoneHiddenByName(Bone))' in tick
assert 'Runtime->Drops.align(' not in tick
assert 'HasFace(Actor,Local.zone,Before)' in tick and tick.count('HasFace(Actor,Mark.zone,Victim)')==2
assert 'Zone==Sand::Head&&!F.headLost&&Actor.CastHead&&Actor.CastHead->IsVisible()' in tick
armor = (root/'Source/BBAEBIUS/CuirassContact.inl').read_text('utf-8-sig')
assert 'Sand::WoundPaint::append(Mesh,Mark,P,N,Tangent,Covered)' in armor
assert 'Measured&(1u<<I)' in tick and 'Before.touchSerial==Now.touchSerial' in tick
assert 'if(!OutOfField&&!Game.trainingPell&&!Dressing)' in tick
print("Arm, leg, head and torso use socket space and one upload")
parser=ArgumentParser()
parser.add_argument('--log',type=Path)
args=parser.parse_args()
if args.log:
    log=args.log.read_text('utf-8',errors='replace')
    rows=[tuple(map(int,m)) for m in re.findall(
        r'ARENA_MARK hero=(\d+) serial=(\d+) bone=(-?\d+) shield=(\d+) type=(\d+) exposed=(\d+)',log)]
    recap=re.search(r'ARENA_DIRECTION_END swings=5 hits=([3-5]) failures=0',log)
    # The 5-swing drill resolves two guards and three skin contacts.
    # Blocks have touch serials but are never credited as hits.
    assert recap and len(rows)==5 and sum(not r[3] for r in rows)==int(recap[1])
    assert len(set((a,s) for a,s,*_ in rows))==len(rows)
    assert all(not shield or kind==0 for _,_,_,shield,kind,_ in rows)
    hits=[b for a,_,b,shield,kind,_ in rows if not a and not shield and kind>0]
    # The last arc crosses the shared pelvis/spine capsule boundary.
    # EdgeRig::Collect maps both sockets to Chest. Require the same order.
    assert len(hits)==3 and hits[:2]==[13,6] and hits[-1] in (1,2),hits
    assert [s for a,s,_,shield,_,_ in rows if not a and shield]==[1,2]
    if "-ArenaJetStats" in log:
        prints=re.findall(r'STEEL_PRINT owner=0 touch=(\d+) .*?prints=(\d+) vertices=(\d+)',log)
        assert [int(k) for k,_,_ in prints]==[3,4,5],prints
        assert [int(n) for _,n,_ in prints]==[1,2,3]
        assert all(0<int(size)<30000 for _,_,size in prints)
        assert re.search(r'ARENA_JET .*?opened=[1-9].*?links=[1-9]',log)
    counts=[int(m) for m in re.findall(r'ARENA_SURFACE frame=\d+ marks=(\d+)',log)]
    assert {1,2,3}<=set(counts) and counts==sorted(counts) and counts[-1]==len(set(hits)),counts
    print('Unique physical contacts and wound types at bones',hits)
