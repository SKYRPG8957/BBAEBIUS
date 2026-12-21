"""Replay the actual ArenaMode handoff at low and high presentation rates."""
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
src = root / "Source/BBAEBIUS"
mode = (src / "ArenaMode.cpp").read_text("utf-8-sig")
start = mode.index("const bool LiveIntro=")
end = mode.index("#if !UE_BUILD_SHIPPING",start)
assert mode.index("if(Title)EnterDuel(Keys);") < start
assert mode.index("if(Click==Link::Again)Keys|=Sand::Restart;") < start
cpp = r"""
#include "Duel.h"
#include "BossEntrance.h"
#include "DefeatScene.h"
#include <cassert>
#include <cstdio>
namespace FMath {float Min(float a,float b){return fminf(a,b);}}
struct Menu { bool active(){return false;} bool Run=false;int Frame=-1; };
using namespace Sand;
int main(){
    for(int hz:{30,60,75,90,100,120,144}){
        for(int scenario:{0,1,2,3}){
            Game Duel;BossEntrance Boss;LastBlow Closing;DefeatScene Loss;VictoryLens LastView;Menu Meter,Probe,Arrival,Story;
            Duel.field=Duel.playerView=Duel.extendedStory=true;
            Duel.series=scenario==0?Series::Infinite:Series::Story;
            Duel.restart();
            if(scenario){Duel.phase=scenario==1?Defeat:Champion;Duel.wait=2;}
            const bool Verify=false,InputTest=false,TeamTest=false,Reel=false;
            const int Before=Duel.phase;
            int Keys=scenario==0?0:scenario==3?ContinueRun:Restart;
            const int PressedHere=Keys;
            int BlockedButtons=0;
            const float Dt=1.f/hz;
            auto play=[&](){
@block@
            };
            play();
            if(scenario==3){assert(Duel.phase==Reward&&!Boss.active());continue;}
            assert(Duel.phase==Fight&&Duel.roundTime==0);
            if(scenario)assert(Boss.present(Duel));
            assert(Boss.active()&&!Boss.present(Duel));
            Boss.advance(Dt,true);
            assert(!Boss.active()&&!Boss.present(Duel));
            Duel.tick(Dt,0);assert(Duel.roundTime>0);
        }
    }
    puts("PASS 28 title, defeat, champion retry and continue paths at 30-144 Hz");
}
"""
compiler = sys.argv[1:] or ["c++"]
with TemporaryDirectory(dir=root/"Saved" if (root/"Saved").is_dir() else root) as tmp:
    path = Path(tmp)
    test = path / "intro.cpp"
    test.write_text(cpp.replace("@block@",mode[start:end]),encoding="utf8")
    exe = path / "intro.exe"
    subprocess.run(compiler+["-std=c++17","-Wall","-Wextra","-Werror","-UNDEBUG","-O1","-I",str(src),
                            str(test),"-o",str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
