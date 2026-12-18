"""Guard C12's presentation-only correction and the existing net pass."""
from pathlib import Path

SRC = Path(__file__).resolve().parents[1] / 'Source' / 'BBAEBIUS'
mode = (SRC/'ArenaMode.cpp').read_text('utf-8-sig')
armory = (SRC/'Armory.inl').read_text('utf-8-sig')
tick = mode.split('void AArenaHUD::Tick(', 1)[1].split('void AArenaHUD::DrawHUD(', 1)[0]
order = [tick.index(s) for s in (
    'Rival.Weapons(', 'Runtime->SlingDisplay.Draw(', 'Runtime->Snare.wrap(', 'Runtime->Upload(Geometry,6,')]
assert order == sorted(order)
assert tick.count('Runtime->SlingDisplay.Draw(') == 1 and 'Sand::flightGeometry(' not in tick
assert mode.count('FSlingFlight SlingDisplay;') == 1
flight = armory.split('struct FSlingFlight {', 1)[1].split('void FPerformer::Equip()', 1)[0]
assert 'const Sand::Game& Game' in flight and 'const FPerformer& Rival' in flight
assert flight.count('Sand::flightGeometry(Mesh,Game)') == 1
assert 'Arc.offset(Game,Pouch,Held)' in flight and 'Game.missile.time<=.05f' in flight
assert 'GetAttachParent()==Rival.Skin' in flight and 'ArenaSlingCord' in flight
print('Single sling pouch correction before net deformation and upload')
