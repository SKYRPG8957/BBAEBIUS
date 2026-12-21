"""Exercise the shipped Weapons branch using the native grip and contact solvers."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
compiler = parser.add_mutually_exclusive_group()
compiler.add_argument("--cxx", help="C++17 compiler executable")
compiler.add_argument("--zig", help="Zig executable for zig c++")
args = parser.parse_args()
command = [args.zig, "c++"] if args.zig else [args.cxx or os.getenv("CXX") or "c++"]

# Use the original routing logic, including both sides of the carry branch.
# UE component doubles only supply transforms, visibility and socket presence.
here = Path(__file__).resolve().parent
root = next(p for p in here.parents if (p / "Source/BBAEBIUS/Armory.inl").is_file())
source = root / "Source/BBAEBIUS"
armory = (source / "Armory.inl").read_text(encoding="utf-8-sig")
fit = armory[armory.index("static Sand::AttackMotion HeldMotion("):armory.index("void FPerformer::Weapons(")]
begin = armory.index("    FVector Lateral=Side;", armory.index("void FPerformer::Weapons("))
end = armory.index("    if(!F.swing&&(F.trauma.falling()", begin)
branch = armory[begin:end]
assert "FitHeldBlade(" in branch
assert "Sword=ForgePiece(Skin,\"hand_r\",M);" in armory
assert "Sword->SetRelativeLocation(WorldPoint(Sand::CourtAct::palm(false)))" in armory

cpp = r'''
#define BBAEBIUS_GRIP_TEST
#include "Armory.inl"
#define BBAEBIUS_EDGE_TEST
#include "EdgeRig.inl"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
using namespace Sand;
#define TEXT(s) s
using FName=const char*;
struct FVector {
    double X=0,Y=0,Z=0;
    FVector operator*(double k)const{return {X*k,Y*k,Z*k};}
    FVector operator-(FVector p)const{return {X-p.X,Y-p.Y,Z-p.Z};}
    static const FVector ForwardVector;
};
const FVector FVector::ForwardVector{1,0,0};
static FVector WorldPoint(V v){return {v.x*100.,v.y*100.,v.z*100.};}
static V metres(FVector p){return {float(p.X*.01),float(p.Y*.01),float(p.Z*.01)};}
struct USkeletalMeshComponent {
    bool left=true;
    mutable int offReads=0;
    V other{.27f,-.41f,1.22f};
    bool DoesSocketExist(FName n)const{return !strcmp(n,"hand_r")||(!strcmp(n,"hand_l")&&left);}
    const USkeletalMeshComponent& GetSocketTransform(FName n)const{assert(!strcmp(n,"hand_r"));return *this;}
    FVector TransformVectorNoScale(FVector v)const{return v;}
    FVector GetSocketLocation(FName n)const{
        assert(left&&!strcmp(n,"hand_l"));++offReads;return WorldPoint(other);
    }
};
struct Tool {
    V pivot{};
    FVector GetComponentLocation()const{return WorldPoint(pivot);}
    const USkeletalMeshComponent* parent=nullptr;
    const USkeletalMeshComponent* GetAttachParent()const{return parent;}
    bool IsVisible()const{return true;}
    const Tool& GetComponentTransform()const{return *this;}
    FVector TransformPosition(FVector v)const{return WorldPoint(pivot+metres(v));}
};
struct PoseView {
    PerformanceCue Cue{};
    int Current=0,Previous=0;
    float Weight=0,Mix=0,Stride=0,GuardLift=0;
};
struct FPerformer {
    Tool *Sword=nullptr,*Shield=nullptr;
    PoseView* Pose=nullptr;
    USkeletalMeshComponent* Skin=nullptr;
    struct { bool Released=false; FVector Hull[2]{}; } GroundShield;
    int Style=0,Equipment=0;
};
__FIT__
struct Check : FPerformer {
    USkeletalMeshComponent skin{};
    Tool tool{};
    PoseView pose{};
    V z{},x{};
    bool parent=false;
    void aim(const Fighter& F,int gear){
        Pose=&pose;Skin=&skin;Sword=&tool;Equipment=gear;
        const bool Extra=false;
        const FVector Side{0,1,0};
        FVector Axis{};
        auto FollowParent=[&](Tool* item){assert(item==Sword);parent=true;};
        __BRANCH__
        z=metres(Axis*100.);
        x=metres(Lateral*100.);
    }
};
void matched(const Fighter& f,V pivot,bool withoutShield=false){
    Check c;c.tool.pivot=pivot;c.pose.Cue=PerformanceCue::actor(f,0,false,0);
    c.skin.left=!withoutShield;
    c.aim(f,16);
    const auto motion=BladeMount::motion(f,0,{});
    const auto target=BladeMount::solve(f,motion,true,pivot,f.severed?V{}:c.skin.other);
    assert(target.ready&&!c.parent);
    assert((target.origin-pivot).len()<1e-6f&&MeasuredStrike::attached(target.origin,c.tool.pivot));
    assert(dot(target.z,c.z)>.99999f&&dot(target.x,c.x)>.99999f);
    assert((c.tool.pivot-pivot).len()<1e-6f&&c.skin.offReads==int(!f.severed));
    assert(fabsf((target.world(Up*.95f)-pivot).len()-.95f)<1e-5f);
}
int main(){
    const V wrist{.14f,.43f,1.62f};
    const V pivot=wrist+CourtAct::palm(false);
    assert(CourtAct::palm(false).y<0&&CourtAct::palm(true).y>0);
    assert(!MeasuredStrike::attached(wrist+CourtAct::palm(true),pivot));
    int held=0,released=0,freeAim=0;
    float worst=0;
    for(int button:{int(Light),int(Heavy)})for(auto cut:{BladeLine::High,BladeLine::Free})
    for(float t:{.016f,.12f,.29f,.412222f,.70f,.93f}){
        Fighter f,victim;
        f.face={1,0,0};f.weapon=1;f.school=School::Open;
        f.held=button;f.cut=cut;f.charging=t;f.chamber=0;
        assert(!MeasuredStrike::swinging(f,victim));
        if(!AttackMotion::maceOverhead(f))continue;
        const auto first=BladeMount::motion(f,0,{});
        assert(first.line!=AttackMotion::Line::None);
        matched(f,pivot);++held;
        if(cut==BladeLine::Free)++freeAim;
        Check lost;lost.skin.left=false;lost.tool.pivot=pivot;lost.aim(f,16);
        assert(lost.parent&&lost.skin.offReads==0);
        Check court;court.tool.pivot=pivot;court.aim(f,16|8);
        assert(!court.parent&&!court.skin.offReads&&court.z.len()==0);
        auto severed=f;severed.severed=true;
        if(AttackMotion::maceOverhead(severed))matched(severed,pivot,true);
        auto blade=f;blade.weapon=0;
        assert(!AttackMotion::maceOverhead(blade));
        Check sword;sword.tool.pivot=pivot;sword.aim(blade,0);
        assert(!sword.parent&&sword.z.len()==0);
        f.start(button==Light?Swing:Smash,t,false,cut);
        assert(f.swing>0&&MeasuredStrike::swinging(f,victim));
        matched(f,pivot);++released;
        const auto next=BladeMount::motion(f,0,{});
        worst=fmaxf(worst,acosf(cap(dot(first.axis,next.axis),-1,1))*360.f/Tau);
    }
    std::printf("mace right-palm hold=%d free=%d released=%d max handoff angle=%.3f deg\n",
                held,freeAim,released,worst);
    assert(held==18&&held==released&&freeAim==6&&worst<.1f);
}
'''.replace("__FIT__", fit).replace("__BRANCH__", branch)

with tempfile.TemporaryDirectory(prefix="mace-grip-", dir=here) as tmp:
    unit = Path(tmp) / "grip.cpp"
    unit.write_text(cpp, encoding="utf-8")
    exe = Path(tmp) / ("grip.exe" if os.name == "nt" else "grip")
    flags = ["-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror", "-UNDEBUG"]
    subprocess.run([*command, *flags, "-I", str(source), str(unit), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
