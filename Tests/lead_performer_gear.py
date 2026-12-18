"""Compile the actual FPerformer gear methods with the team's native UE doubles."""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

TESTS = Path(__file__).resolve().parent
SRC = TESTS.parent / "Source/BBAEBIUS"


def between(body, start, end):
    first = body.index(start)
    return body[first:body.index(end, first + len(start))]


def native(name, test):
    parser = argparse.ArgumentParser()
    parser.add_argument("--zig", type=Path)
    parser.add_argument("--cxx", default="c++")
    args = parser.parse_args()
    compiler = [str(args.zig), "c++"] if args.zig else [args.cxx]
    # Reuse the same UE component, worker queue and real C09a fixture. Do
    # not include that test's own main or redefine either view in this test.
    fixture = (TESTS / "weapon_break_view.cpp").read_text(encoding="utf-8")
    body = fixture[:fixture.index("void active(School")] + "\n}\n"
    code = (SRC / "Performer.inl").read_text(encoding="utf-8")
    methods = between(code, "    FShieldBody GroundShield;", "    FGearFeet Contacts;")
    body += "struct Rig {\n    Item* Shield=nullptr;\n" + methods + "};\n"
    with TemporaryDirectory(prefix=name) as folder:
        unit = Path(folder) / (name + ".cpp")
        binary = unit.with_suffix(".exe")
        unit.write_text(body + test, encoding="utf-8")
        subprocess.run(compiler + ["-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror",
                                  "-UNDEBUG", "-I", str(TESTS), str(unit), "-o", str(binary)],
                       check=True)
        subprocess.run([str(binary)], check=True)


def wiring():
    code = (SRC / "Performer.inl").read_text(encoding="utf-8")
    keys = ('#include "ShieldBody.inl"', '#include "ShieldBreakView.inl"',
            '#include "WeaponBreakView.inl"', "struct FPerformer {",
            "FShieldBreakView ShieldView;", "FWeaponBreakView WeaponView;",
            "void ResetGearView()", "void CollectGear(",
            "ResetGearView();", "Skin->GetOwner()->Destroy();", "*this=FPerformer();")
    points = [code.index(k) for k in keys]
    if points != sorted(points):
        raise ValueError("old pieces must be retired before replacing the performer")


TEST = r"""
int main(){
    using namespace Sand;
    for(bool retireEarly:{true,false}){
        Fixture f(School::Open);
        Rig actor;
        actor.WeaponView=std::move(f.View);
        actor.Shield=NewObject<Item>(&f.Owner);
        auto* board=actor.Shield;
        board->Registered=true;board->Parent=&f.Hand;board->Socket=7;
        board->Material=23;board->Pose.p={36,62,168};
        Mesh m;secondaryGear(m,School::Open,-1);
        ShieldHull hull;hull.fit(m);
        for(auto v:hull.points)actor.GroundShield.Hull.Add(WorldPoint(v));
        actor.ShieldView.Capture(m,board,School::Open);
        actor.GroundShield.LastHeld=board->Pose;
        actor.GroundShield.Tracking=true;
        f.fracture();
        assert(actor.WeaponView.Contact(3,11,f.Hit.swing,f.Event,{7,0,-10},Up));
        // Force simultaneous retirement in this isolated ownership test.
        // The gameplay strike and fatigue tests cover actual break thresholds.
        auto other=f.Event;
        other.local.point={.2f,.04f,.118f};other.shieldBroke=true;other.energy=135;
        f.Attacker.shieldBroken=true;
        assert(actor.ShieldView.Contact(3,12,1,other,.004f));
        Relic loss;loss.active=true;
        f.Player.hp=0;f.Player.severed=true;
        auto step=[&](){
            actor.ShieldView.Step(actor.GroundShield,f.Player,loss,f.Attacker);
            actor.WeaponView.Step(f.Attacker,f.Player,true);
            actor.GroundShield.Drop(board,f.Player,loss);
        };
        auto count=[&](){FLooseGuards free;actor.CollectGear(free);return free.Items.size();};
        step();step();
        assert(actor.GroundShield.Launches==1&&count()==1&&f.Owner.bodies()==1);
        if(retireEarly)actor.ResetGearView();
        complete(1);complete();
        if(!retireEarly){
            for(int k=0;k<12;++k)step();
            assert(actor.ShieldView.Count()==3&&count()==3&&f.Owner.bodies()==5);
            assert(actor.WeaponView.GripPart()&&actor.WeaponView.TipPart());
            assert(!board->Physics&&!board->Visible&&!f.Sword->Visible);
        }
        actor.ResetGearView();actor.ResetGearView();
        assert(!count()&&!f.Owner.bodies()&&f.Owner.visible()==2);
        assert(!actor.GroundShield.Tracking&&!actor.GroundShield.Released);
        assert(board->Parent==&f.Hand&&board->Socket==7);
        assert(!actor.WeaponView.GripPart()&&!actor.WeaponView.TipPart());
        assert(f.Sword->Section.bSectionVisible&&board->Section.bSectionVisible);
        actor=Rig{};
        assert(!count()&&!actor.ShieldView.Count());
    }
    std::puts("Gear view: retire before/after worker, one guard then three, both weapons reclaimed");
}
"""

if __name__ == "__main__":
    wiring()
    native("performer_gear", TEST)
