"""Check the live HUD binding. Pass --compiler c++ (or the Zig path) to replay it."""
from argparse import ArgumentParser
from pathlib import Path
from tempfile import TemporaryDirectory
import os
import re
import subprocess

source = Path(__file__).resolve().parents[1] / "Source/BBAEBIUS"


def binding():
    draw = (source / "ArenaMode.cpp").read_text("utf-8-sig").split("void AArenaHUD::DrawHUD()", 1)[1]
    # Check the actual live branch, not the expanded HUD or the test camera.
    compact = re.sub(r"\s+", "", re.sub(r"//[^\n]*|/\*.*?\*/", "", draw, flags=re.S))
    start = compact.index("if(G.playerView&&G.phase==Sand::Fight&&!R.Paused&&")
    live = compact[start:compact.index("FStringSigns;", start)]
    for expr in ("S=FMath::Min(W/1440.f,H/810.f)", "X0=(W-1440*S)*.5f,Y0=(H-810*S)*.5f"):
        assert expr in compact[:start], expr
    # Both screen axes need the offsets for letterboxing or pillarboxing.
    order = (
        "if(!G.entry.holding()){R.Vitals.read(G);",
        "ChampionBout=G.longStory()&&Sand::storyBoss(G.level);",
        "auto&Plate=R.Vitals.plate;", "boolProjected=false;", "if(G.distance()>7){",
        "RivalBase=WorldPoint(G.b.p);",
        "ProjectWorldLocationToScreen(RivalBase+FVector(0,0,211),Mark)",
        "X=float((Mark.X-X0)/S),Y=float((Mark.Y-Y0)/S);",
        "Line(X+6*D,Y-6,X,Y,Gold,1.8f);",
        "if(Y<246.f&&PlayerOwner->ProjectWorldLocationToScreen(RivalBase,Feet))",
        "Plate.avoid(ChampionBout,X,Y,float((Feet.X-X0)/S),float((Feet.Y-Y0)/S));",
        "Projected=true;", "if(!Projected)Plate={};", "R.Vitals.draw(ChampionBout,",
        "Text(FString(Name),Plate.center(),37,", "if(Condition)Text(Condition,Plate.center(),96,",
    )
    cursor = 0
    for expr in order:
        found = live.find(expr, cursor)
        assert found >= 0, f"Missing or out of order in live HUD: {expr}"
        cursor = found + len(expr)
    for expr in ("R.Vitals.read(G)", "Plate.avoid(", "Text(FString(Name),", "Text(Condition,", "211),Mark)"):
        assert live.count(expr) == 1, expr
    print("PASS live HUD projection, marker, name and condition bindings", flush=True)
    return draw[draw.index("auto& Plate=R.Vitals.plate;"):draw.index("auto Pigment=", draw.index("auto& Plate=R.Vitals.plate;"))]


# CP07Camera head (+163 cm) and feet from ARENA_COMPOSITION in 1280x720.
# View168 has no log row. The fifth pair is measured from that still.
replay = r"""
#include "DuelVitals.h"
#include <cassert>
#include <cstdio>
struct FVector {
    double x,y,z;
    FVector(double a,double b,double c):x(a),y(b),z(c){}
    FVector operator+(FVector v)const{return {x+v.x,y+v.y,z+v.z};}
};
struct FVector2D {double X,Y;};
struct Projector {
    FVector2D marker,feet;
    bool valid,baseValid;
    int calls=0;
    bool ProjectWorldLocationToScreen(FVector p,FVector2D& out){
        ++calls;
        assert(p.x>0&&p.y==0&&(p.z==211||p.z==0));
        out=p.z?marker:feet;
        return valid&&(p.z||baseValid);
    }
};
struct Runtime { Sand::DuelVitals Vitals; };
struct Shot { float x,y,fx,fy; };
struct Screen { float width,height; };
int main(){
    const Shot shots[]={
        {.5901f,.3191f,.5895f,.3633f},{.5893f,.3194f,.5886f,.3642f},
        {.5876f,.3184f,.5870f,.3643f},{.4946f,.4983f,.4946f,.5384f},
        {617.f/1280,59.f/720,618.f/1280,100.f/720},
        {.3726f,.0544f,.3755f,.1159f},{.5465f,.0761f,.5455f,.1355f},
        {.5912f,.0584f,.5890f,.1253f}};
    const Screen screens[]={{1280,720},{1600,900},{1920,1080},{1024,768},{2560,1080},{3840,2160}};
    int frames=0,moved=0;
    Sand::Game G;
    G.a.p={0,0,0};
    for(bool ChampionBout:{false,true})for(auto screen:screens){
        Runtime R;
        float W=screen.width,H=screen.height,S=fminf(W/1440,H/810);
        float X0=(W-1440*S)*.5f,Y0=(H-810*S)*.5f;
        auto frame=[&](Shot s,float distance,bool valid=true,bool baseValid=true){
            G.b.p={distance,0,0};R.Vitals.read(G);
            float mx=1440*(s.fx+(s.x-s.fx)*211/163),my=810*(s.fy+(s.y-s.fy)*211/163);
            Projector owner{{X0+mx*S,Y0+my*S},{X0+s.fx*1440*S,Y0+s.fy*810*S},valid,baseValid};
            auto* PlayerOwner=&owner;
            auto WorldPoint=[](Sand::V v){return FVector(v.x*100,v.y*100,v.z*100);};
            int lines=0;
            const int Gold=0;
            auto Line=[&](float,float,float u,float v,int,float){
                assert(fabsf(mx-u)<.01f&&fabsf(my-v)<.01f);
                ++lines;
            };
            // Inject the actual projection code from AArenaHUD::DrawHUD.
            @binding@
            assert(lines==2*int(valid&&distance>7));
            assert(owner.calls==(distance<=7?0:1+int(valid&&my<246)));
            return Plate.center();
        };
        for(int i=0;i<8;++i){
            float x=frame(shots[i],10);
            if(i<4)assert(x==720);
            else{
                const float half=R.Vitals.plate.span(ChampionBout)*.5f+(ChampionBout?76:50);
                assert(fabsf(x-shots[i].x*1440)>half+18);
                ++moved;
            }
            ++frames;
        }
        assert(frame(shots[4],7)==720);
        assert(frame(shots[4],7.01f)!=720);
        assert(frame(shots[4],10,false)==720);
        assert(frame(shots[4],10)!=720);
        assert(frame(shots[4],10,true,false)==720);
        assert(frame(shots[4],10)!=720);
        assert(frame(shots[0],10)==720);
    }
    printf("PASS %d projected frames, %d moved, 7 m gate and projection failures\n",frames,moved);
}
"""


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", help="C++17 compiler name or path, including zig")
    compiler = parser.parse_args().compiler
    block = binding()
    if not compiler:
        return
    with TemporaryDirectory() as folder:
        cpp = Path(folder) / "replay.cpp"
        exe = Path(folder) / ("replay.exe" if os.name == "nt" else "replay")
        cpp.write_text(replay.replace("@binding@", block), encoding="utf-8")
        cmd = [compiler]
        if Path(compiler).stem.lower() == "zig":
            cmd.append("c++")
        subprocess.run(cmd + ["-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror", "-UNDEBUG",
                              "-I", str(source), str(cpp), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)


if __name__ == "__main__":
    main()
