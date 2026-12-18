"""Integration order and optional evidence for the shipped field callbacks."""
from pathlib import Path
from argparse import ArgumentParser
import re

code=(Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/ArenaMode.cpp').read_text('utf-8-sig')
assert code.count('Tool.strike(Guard,GearHit)')==1
assert code.count('Runtime->ResolveGear(')==2
assert 'if(Accepted&1u)' in code and 'if(Accepted&2u)' in code
start=code.index('void ResolveGear(')
steps=['Edge.Live.takeGear(', 'Tool.strike(Guard,GearHit)', 'if(!Result.accepted)return;',
       'Wielder.applyGearDamage();','Victim.applyGearDamage();','OwnerCast.WeaponView.Contact(',
       'Edge.Live.gearWorldVelocity,Edge.Live.gearWorldNormal','TargetCast.ShieldView.Contact(',
       'Impacts.panels.set(', 'Edge.Live.cut();']
assert [code.index(i,start) for i in steps]==sorted(code.index(i,start) for i in steps)
assert 'Man.CollectGear(Free);' in code
assert 'if(InArmory())Leaving=Visit.advance(' in code
assert 'Duel.wait>VictorySpan()' in code
assert 'G.wait>R.VictorySpan()-.28f' in code
assert code.index('Impacts.trigger(Mixer')<code.index('MixVoices(Samples')
assert code.count('Cadence.step(')==code.count('Cadence.place(')==1
parser=ArgumentParser()
parser.add_argument('--log',type=Path)
args=parser.parse_args()
if args.log:
    text=args.log.read_text('utf8',errors='replace')
    assert 'forced_break=0' in text
    hits=re.findall(r'ARENA_FRACTURE_CONTACT tick=(\d+) case=(\d+) swing=(\d+)',text)
    assert len(hits)>0 and len(set((case,swing) for _,case,swing in hits))==len(hits)
    print('Unique contacts per fixture',len(hits))
    for row in text.splitlines():
        if 'ARENA_FRACTURE_END' in row:print(row)
print('Hit ordering, non-duplicated dispatch, camera and result gates verified')
