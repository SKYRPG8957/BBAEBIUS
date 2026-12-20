from pathlib import Path
import re
import sys

def read(name):
    return (Path(__file__).resolve().parents[1]/'Source/BBAEBIUS'/name).read_text('utf-8-sig')
code=read('ArenaMode.cpp')
assert 'Edge.Live.cut();Edge.Sweep.reset();' in code
assert 'EndingAudio.Pump(Wave,Curtain,Paused,Muted,Track)' in code
# The close-up also suppresses the ordinary health bars after a lethal hit.
hud=code.split('void AArenaHUD::DrawHUD()',1)[1]
assert hud.index('#include "ArmoryCaption.inl"') < hud.index('if(G.phase==Sand::Reward||R.Closing.playing(G))return;')
portable=code.split('if(Runtime->PortableFrame>=0){',1)[1].split('FPlatformMisc::RequestExit(false);',1)[0]
for s in ('Mixer.ready','Pigments','BookFace.IsValid()','voices.count()>0','Stands.ready()', 'InstrumentBank.Num()', 'Movies/BbaebiusPrologue.mp4','PortableCheck.txt'):
    assert s in portable, s
if len(sys.argv)>1:
    report=Path(sys.argv[1]).read_text(encoding='utf-8-sig')
    assert re.search(r'Voices=[1-9]\d* instruments=23 stands=1',report)
print("PASS noon_a_portable_voice")
