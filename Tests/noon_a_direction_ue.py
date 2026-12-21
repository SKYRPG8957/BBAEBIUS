"""Inspect the UE adapter. When given a real run, reject missing frames or results."""
from argparse import ArgumentParser
from pathlib import Path
import re

EXPECTED = {
    54: (0, 2), 65: (0, 1), 79: (0, 1),
    139: (1, 5), 147: (1, 2), 161: (1, 2),
    230: (1, 8), 245: (1, 8), 296: (1, 7), 311: (1, 7),
    363: (1, 6), 379: (1, 6),
}

def adapter():
    src = (Path(__file__).resolve().parents[1]/"Source/BBAEBIUS/ArenaMode.cpp").read_text(encoding="utf-8")
    order = ["PC->GetInputMouseDelta", "Blade.input(Duel", "Duel.rotateView(Yaw,Look.pitch*LookShare)", "Duel.tick(Dt,Keys)",
             "Hero.Weapons(ShownHero", "Runtime->Blade.sample(Game", "Runtime->EdgeA.Check(Game"]
    positions = [src.index(t) for t in order]
    assert positions == sorted(positions), "evaluation order"
    assert "Q로 부위 변경" not in src and 'TEXT("Q    %s")' not in src
    assert 'Read(EKeys::Q,Aim)' in src  # shop command
    assert 'TEXT("ArenaDirectionTest")' in src and 'Direction%03d.png' in src
    calls = re.findall(r"if\((N==\d+(?:\|\|N==\d+)?)\)Expect\(L::(\w+),(true|false)\);", src)
    names = ["Free", "High", "FromRight", "LowRight", "LowLeft", "FromLeft", "Point", "ChopLeft", "ChopRight"]
    frames = {int(t): (int(first=="true"), names.index(line)) for seq, line, first in calls for t in re.findall(r"\d+", seq)}
    assert frames == EXPECTED
    print("UE direction adapter source order and 12 capture checkpoints checked")

def review(log, directory):
    data = log.read_text(encoding="utf-8-sig", errors="replace")
    frames = re.findall(r"ARENA_DIRECTION frame=(\d+) first=(\d+) line=(\d+) held=(\d+) yaw=([-.\d]+) pitch=([-.\d]+) hits=(\d+)", data)
    assert len(frames)==len(EXPECTED), "use the log of exactly one complete DirectionTest run"
    assert {int(t):(int(v),int(l)) for t,v,l,*_ in frames} == EXPECTED
    for t,_,_,held,yaw,pitch,_ in frames:
        n=int(t)
        assert bool(int(held))==(n in (54,65,139,147,230,296,363))
        # Chambering now deliberately preserves a share of camera motion.
        assert abs(float(pitch))<=.20 and abs(float(yaw))<=.20
        if n==54:assert abs(float(pitch))<.001
        if n==65:assert .04<float(pitch)<.09
        if n==147:assert float(yaw)<-.05
        if n==363:assert .12<float(pitch)<.19
        if n<100:assert abs(float(yaw))<.001
        picture=directory/f"Direction{n:03d}.png"
        with picture.open("rb") as png:
            head=png.read(24)
        assert head[:8]==b"\x89PNG\r\n\x1a\n" and int.from_bytes(head[16:20],"big")>0 and int.from_bytes(head[20:24],"big")>0
    finish = re.findall(r"ARENA_DIRECTION_END swings=(\d+) hits=(\d+) failures=(\d+)",data)
    assert len(finish)==1 and finish[0][0]=="5" and 1<=int(finish[0][1])<=5 and finish[0][2]=="0"
    print(f"UE run recorded {finish[0][1]} measured hits. Inspect all captures and review the animation in motion.")

if __name__=="__main__":
    cli=ArgumentParser()
    cli.add_argument("--log", type=Path)
    cli.add_argument("--saved", type=Path)
    args=cli.parse_args()
    adapter()
    if args.log:
        review(args.log,args.saved or args.log.parent.parent)
    else:
        print("UE run not supplied. No rendering or runtime approval.")
