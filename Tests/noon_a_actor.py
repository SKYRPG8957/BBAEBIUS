"""Check actual Development scene transitions and production cue order."""
from pathlib import Path
import re
import sys

def verify(src):
    order = ['Hero.Update(', 'Rival.Update(', 'RefineContact(Hero,Game.a)',
             'RefineContact(Rival,Game.b)', 'Breathe(Hero,Game.a,0)',
             'Hero.Weapons(', 'Runtime->LastFall.release(', 'Runtime->Blade.sample(']
    start = src.index('void AArenaHUD::Tick')
    for marker in order:
        start = src.index(marker,start) + len(marker)
    assert src.count('Runtime->LastFall.release(') == 1
    for marker in ('Runtime->Curtain.follow(', 'Body->IsBoneHiddenByName(Bone)',
                   'Event.serial==F.touchSerial', 'Event.measured.valid()',
                   'Event.guarded', 'Event.parried', 'IsSimulatingPhysics(Site)'):
        assert marker in src, marker
    assert 'const FString Track=' not in src

def results(log,folder):
    data=Path(log).read_text(encoding='utf8',errors='replace')
    for marker in ['CP03_BOSS active=1 clock=0.000000','CP03_SHOP room=1 catalog=1 lodging=1',
                   'CP03_DEFEAT film=1 won=0 line=1 tracked=1','CP03_END film=1 won=1 actor=1',
                   'CP03_EXIT film=0 closed=1 phase=3']:
        assert data.count(marker)==1, marker
    assert not re.search(r'(Assertion failed|Ensure condition failed|Fatal error)',data)
    files={f.stem for f in Path(folder).rglob('*.png')}
    assert {'CP02'+i for i in ('Boss','Goods','Bed','Defeat','Ending','Plea','Supper')} <= files
    print('Win64: intro, shop and sleep, defeat, ending and exit markers; review all 7 captures')

if __name__=='__main__':
    verify((Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/ArenaMode.cpp').read_text(encoding='utf-8-sig'))
    if len(sys.argv)>1:
        results(*sys.argv[1:])
