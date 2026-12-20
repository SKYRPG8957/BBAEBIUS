"""Recompile the changed Equip and Weapons paths against the working gear views."""
from lead_performer_gear import SRC, between, native


def build():
    code = (SRC / "Armory.inl").read_text(encoding="utf-8")
    equip = between(code, "void FPerformer::Equip()", "void FPerformer::Weapons(")
    weapons = between(code, "void FPerformer::Weapons(", "void FPerformer::Separate(")
    order = ("if(Equipment&8)", "return;", "Sand::primaryGear(", "Sand::BladeMount::inlay(M,Kit,Equipment,Style);",
             'Sword=ForgePiece(Skin,"hand_r",M);\n    Sword->SetRelativeLocation(',
             "WeaponView.Capture(", "Sand::secondaryGear(", "if(Ally)", "GroundShield.Fit(",
             "Shield->SetRelativeLocation(", "ShieldView.Capture(")
    points = [equip.index(token) for token in order]
    if points != sorted(points):
        raise ValueError("capture the final geometry at the correct hand before scratch reuse")
    order = ("ShieldView.Step(", "WeaponView.Step(", "GroundShield.Drop(", "if(Fallen||!F.armed()){",
             "if(!WeaponView.OwnsRelease())", "Release(Sword,", "if(Fallen&&!GroundShield.Released")
    points = [weapons.index(token) for token in order]
    if points != sorted(points) or weapons.count("Release(Sword,") != 1:
        raise ValueError("death and fracture must have exactly one release owner")
    primary = between(equip, "    if(!Extra&&Kit!=Sand::School::Slinger)", "    if(Line.size)")
    guard = between(equip, "    const auto Fitted=Sand::CampaignKit::read(Equipment);", "    if(Ally)")
    secondary = between(equip, "    if(HandGrip)ShieldView.Capture", "    if(Equipment&4)")
    step = between(weapons, "    if(!Extra&&!(Equipment&8)){", "    if(Fallen||!F.armed()){")
    release = between(weapons, "        if(!WeaponView.OwnsRelease())", "        const bool Large=")
    return TEST.replace("// FIT GUARD", guard).replace("// CAPTURE PRIMARY", primary).replace(
        "// CAPTURE SECONDARY", secondary).replace(
        "// UPDATE", step).replace("// DEFAULT RELEASE", release)


TEST = r"""
#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#undef BBAEBIUS_GRIP_TEST

namespace {
struct FighterState:Sand::Fighter {Sand::GearStress gear;};
struct Stage:Rig {
    int Equipment=0,Style=-1,releases=0;
    School Kit=School::Open;
    bool Fallen=false,Extra=false;
    Item* Sword=nullptr;
    USceneComponent* Skin=nullptr;
    void equip(Fixture& f){
        Kit=f.Player.school;Skin=&f.Hand;Sword=f.Sword;
        Shield=NewObject<Item>(&f.Owner);
        Shield->Registered=true;Shield->Parent=Skin;Shield->Socket=2;
        Shield->Pose.p={21,37,143};Shield->Material=5;
        Mesh M;primaryGear(M,Kit,BladeMount::mace(Equipment,Style));
        BladeMount::inlay(M,Kit,Equipment,Style);
        // CAPTURE PRIMARY
        M.size=0;
        constexpr bool Issued=false,Ally=false;
        // FIT GUARD
        const bool HandGrip=!Extra&&usesShield(Kit);
        if(HandGrip){
            ShieldHull hull;hull.fit(M);
            for(auto p:hull.points)GroundShield.Hull.Add(WorldPoint(p));
        }
        // CAPTURE SECONDARY
        M.size=0;
    }
    void run(const FighterState& F,const Relic& Drop={}){
        auto FollowParent=[&](Item* p){assert(p==Shield);};
        // UPDATE
        if(Fallen||!F.armed()){
            const bool Pole=Kit==School::Hoplomachus||Kit==School::Retiarius;
            auto Release=[&](Item* p,FVector,float,int){
                if(p->GetAttachParent()!=Skin)return;
                ++releases;
                p->Parent=nullptr;
            };
            // The native FVector double is an aggregate in C++17.
#define FVector(...) FVector{__VA_ARGS__}
            // DEFAULT RELEASE
#undef FVector
        }
    }
};

void run(School kit,bool mace,int board=0){
    Fixture f(kit,mace);
    complete();f.View.Reset();
    Stage actor;
    actor.Equipment=(mace?16:0)|CampaignKit{0,0,board}.flags();actor.equip(f);
    FighterState body;
    body.school=kit;body.gear=f.Attacker;
    actor.run(body);
    assert(Queue.size()==1);
    f.Hit.swing=1;
    auto result=f.Attacker.strike(f.Defender,f.Hit);
    assert(result.accepted&&!result.weaponBroke);
    assert(actor.WeaponView.Contact(3,11,1,result,{0,0,-12},Up));
    float felt=actor.WeaponView.BendCm();
    assert(felt>.1f);
    actor.run(body);actor.run(body);
    assert(actor.WeaponView.BendCm()>0&&actor.WeaponView.BendCm()<felt);
    f.fracture();
    assert(actor.WeaponView.Contact(3,11,f.Hit.swing,f.Event,{0,0,-12},Up));
    body.gear=f.Attacker;
    body.severed=true;
    actor.run(body);
    assert(actor.WeaponView.OwnsRelease()&&actor.releases==0);
    complete();actor.run(body);
    auto* tip=actor.WeaponView.TipPart();
    auto* grip=actor.WeaponView.GripPart();
    assert(tip&&tip->Physics&&grip&&!grip->Physics&&grip->Parent==actor.Sword);
    assert(!actor.Sword->Section.bSectionVisible);
    actor.Fallen=true;body.hp=0;
    for(int i=0;i<8;++i)actor.run(body);
    assert(!actor.releases&&grip->Physics&&tip->Physics&&!actor.Sword->Physics);
    if(usesShield(kit))assert(actor.GroundShield.Launches==1);
    actor.ResetGearView();
    assert(!tip->Alive&&!grip->Alive&&actor.Sword->Section.bSectionVisible);
    std::printf("Kit %d mace=%d flex %.3fcm, no duplicate release\n",int(kit),int(mace),felt);
}
}
int main(){
    run(School::Open,false);run(School::Open,true);run(School::Thraex,false);
    run(School::Hoplomachus,false);run(School::Retiarius,false);
    for(int board=1;board<=3;++board)run(School::Hoplomachus,false,board);
    for(bool extra:{false,true}){
        Fixture f(School::Open);
        complete();f.View.Reset();
        Stage actor;actor.Extra=extra;actor.equip(f);
        assert(Queue.size()==(extra?0u:1u));
        FighterState normal;normal.gear=f.Attacker;
        actor.Fallen=true;
        actor.run(normal);actor.run(normal);
        assert(actor.releases==1);
        actor.ResetGearView();
        if(!extra)complete();
    }
    Fixture f(School::Slinger);
    Stage actor;actor.equip(f);
    assert(Queue.empty());
}
"""

if __name__ == "__main__":
    native("armory_gear", build())
