"""Verify the order of the game-thread sample and (optionally) airborne loads."""
from pathlib import Path
import re, sys

source=(Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/GroundContact.inl').read_text('utf-8-sig')
order=['Frame={};','Frame.Active=','if(!Frame.Active)','Previous.Reset();','return;', 'Frame.Observe(F);','if(!Frame.InAir&&','Terrain.nearby(','Frame.Balance=Sway;']
assert [source.index(k) for k in order]==sorted(source.index(k) for k in order)
for key in ('!F.legLost','!F.bothLegsLost','!F.mounted','!F.prone()','!F.dodge','!F.trauma.falling()','Game.phase==Sand::Fight'):
    assert key in source
if len(sys.argv)>1:
    log=Path(sys.argv[1]).read_text(encoding='utf-8-sig',errors='replace')
    rows=re.findall(r'ARENA_STEP .*air=1 .*lift=([\d.]+).*loads=([\d.]+),([\d.]+)',log)
    airborne=[(float(l),float(r)) for h,l,r in rows if float(h)>.15]
    assert len(airborne)>=8 and max(max(row) for row in airborne)<.01
print('PASS ground sample gate, reset and order')
