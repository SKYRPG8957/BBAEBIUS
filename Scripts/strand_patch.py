"""Prepare a patch for the separate field branch, leaving its files untouched."""
from pathlib import Path
from difflib import unified_diff
import sys

root = Path(__file__).resolve().parents[1]
field = Path(sys.argv[1]).resolve()
module = Path('Source/BBAEBIUS')
changes = []


def add(file, before, after):
    name = (module/file).as_posix()
    changes.append(f"diff --git a/{name} b/{name}\n")
    if not before:
        changes.append("new file mode 100644\n")
    changes.extend(unified_diff(before.splitlines(True), after.splitlines(True),
                                "a/"+name if before else "/dev/null", "b/"+name))


def adapt(file, replacements):
    text = (field/module/file).read_text(encoding="utf8")
    changed = text
    for a, b in replacements:
        if changed.count(a) != 1:
            raise ValueError(f"Field source changed in {file}: {a}")
        changed = changed.replace(a, b)
    add(file, text, changed)


schema = (field/module/"CastMotion.h").read_text(encoding="utf8")
if "class UInletLockData" not in schema or "SkinPlanes" not in schema:
    raise ValueError("Missing serialized guide metadata")
header = (root/module/"ArenaLocks.h").read_text(encoding="utf8")
header = '#pragma once\n#include "CastMotion.h"\n\n'+header[header.index('class UGroomAsset;'):]
add("ArenaLocks.h", "", header)
add("ArenaLocks.cpp", "", (root/module/"ArenaLocks.cpp").read_text(encoding="utf8"))
adapt("BBAEBIUS.Build.cs", [('"HairStrandsCore"', '"HairStrandsCore","RenderCore","RHI"')])
has_lance="--dress" in sys.argv and (field/module/"Arms.h").is_file() and "LanceTip" in (field/module/"Arms.h").read_text(encoding="utf8")
mount=[]
wrist=[]
if has_lance:
    from rein_patch import apply as install_reins
    install_reins(root,adapt,add)
    add("LancePlane.inl","",(root/"Scripts/LancePlane.inl").read_text(encoding="utf8"))
    wrist=[('M.WristCross=(F.mounted?21.f:0.f)+(F.move==Thrust?0:cap((F.swing-.38f)*4,-1,1)*24);','M.WristCross=F.mounted?28.f+cap((F.swing-.38f)*4)*11.f:(F.move==Thrust?0:cap((F.swing-.38f)*4,-1,1)*24);')]
    mount=[('#include "FieldDress.inl"', '#include "FieldDress.inl"\n#include "LancePlane.inl"'),
           ('    Hero.Weapons(Game.a,Game.b,Game.debris[3],&Rival);','    Hero.Weapons(Game.a,Game.b,Game.debris[3],&Rival);\n    if(Game.a.mounted&&Game.a.swing&&!Game.a.disarmed)ClearMount(Hero,Runtime->Steed.Horse,Runtime->Coat);')]
adapt("Performer.inl", wrist+[
    ('#include "GroomComponent.h"', '#include "GroomComponent.h"\n#include "ArenaLocks.h"'),
    ('    UGroomComponent* Hair=nullptr;', '    UGroomComponent* Hair=nullptr;\n    FStrandMotion Silhouette;\n    bool GuideVerified=false;'),
    ('            Hair->SetGroomAsset(Island<UGroomAsset>(TEXT("Cast/G_Portrait29")));',
     '''            auto* Groom=Island<UGroomAsset>(TEXT("Cast/G_Portrait29"));
            if(Silhouette.Init(*Groom))Hair->SetGroomSolver(Skin);
            else UE_LOG(LogTemp,Warning,TEXT("Field guide metadata unavailable"));
            Hair->SetGroomAsset(Groom);'''),
    ('        Pose->Drag=sinf(Time*6.2f);', '''        if(Hair&&!F.headLost){
            Silhouette.Pose(*Hair,Time,Dt);
            if(!GuideVerified&&Silhouette.Active()){
                GuideVerified=true;
                UE_LOG(LogTemp,Display,TEXT("FIELD_STRANDS_UPLOAD_OK guides=2048"));
            }
        }
        Pose->Drag=sinf(Time*6.2f);''')
])
if "--dress" in sys.argv:
    mantle = (root/module/"Mantle.h").read_text(encoding="utf8")
    mantle = mantle.replace("color,float(x)/Width*1.45f,float(y)/Length*1.7f", "color")
    add("Mantle.h", "", mantle)
    add("Collar.h", "", (root/"Scripts/Collar.h").read_text(encoding="utf8"))
    add("Laurel.h", "", (root/"Scripts/Laurel.h").read_text(encoding="utf8"))
    add("FieldDress.inl", "", (root/"Scripts/FieldDress.inl").read_text(encoding="utf8"))
    shoes = r"""    if(Style<0){
        using namespace Sand;
        for(int J:{0,1}){
            M.size=0;
            M.rod({.06f,0,-.111f},{.06f,0,-.091f},.146f,.146f,Leather,32,{1,0,0},.445f);
            for(int K=0;K<5;K++){
                float T=K*.25f;
                auto Point=[T](float A,float DX){
                    return V{.018f+.13f*T+DX,.069f*cosf(A),-.092f+(.107f-.065f*T)*sinf(A)};
                };
                for(int I=0;I<12;I++){
                    float A=I*Tau/24,B=(I+1)*Tau/24;
                    M.quad(Point(A,-.012f),Point(A,.012f),Point(B,.012f),Point(B,-.012f),Leather);
                }
                V Pin=Point(Tau/4,0);
                M.rod(Pin,Pin+Up*.005f,.007f,.006f,Gilt,8);
            }
            for(int S:{-1,1}){
                V BackEdge={-.069f,0,-.015f},Front={.031f,.067f*S,-.012f};
                M.quad(BackEdge,{-.06f,.04f*S,-.097f},{.04f,.066f*S,-.094f},Front,Leather);
                M.rod(BackEdge,Front,.013f,.011f,Leather,8,Up);
            }
            for(int K=0;K<3;K++){
                V Base=Up*(K*.025f);
                M.rod(Base,Base+Up*.019f,.067f+.003f*K,.068f+.003f*K,Leather,18);
            }
            ForgePiece(Skin,J?"foot_r":"foot_l",M);
        }
    }
"""
    armory = (field/module/"Armory.inl").read_text(encoding="utf8")
    arm_edits=[]
    if 'ForgePiece(Skin,FootSocket,M)' not in armory:
        arm_edits.append(('    if(Equipment&4){',shoes+'    if(Equipment&4){'))
    if has_lance:
        # Cut across the target from the rider's right on a low thrust.
        # Lifting from every target into the same overhead backswing made
        # a leg thrust cross the face during the active interval.
        arm_edits.append(('''            Axis=Hit+Up*(T*T*(RidingArmed?1.19:.38));
            if(RidingArmed)Axis+=Side*(T*FMath::Abs(T)*.43);''',
            '''            if(RidingArmed){
                double Lift=F.target==Sand::Head?1.19:F.target==Sand::Leg?.025:.24;
                double Outside=F.target==Sand::Head?.43:.78;
                Axis=Hit+(Up*Lift+Side*Outside)*(T*T);
            }else Axis=Hit+Up*(T*T*.38);'''))
    if arm_edits:
        adapt("Armory.inl",arm_edits)
    audience="FAudience Gallery;" in (field/module/"ArenaMode.cpp").read_text(encoding="utf8")
    if audience:
        source=(field/module/"Audience.inl").read_text(encoding="utf8")
        repairs=[]
        macro='if(!Read(Stage))UE_LOG(LogTemp,Error,TEXT("AUDIENCE could not load converted crowd. Check generated content before packaging."));'
        if macro in source:
            repairs.append((macro,macro.replace("))UE_LOG",")){UE_LOG")+"}"))
        if '#include "Serialization/MemoryReader.h"' not in source:
            repairs.append(('#include "Engine/Texture2D.h"','#include "Engine/Texture2D.h"\n#include "Serialization/MemoryReader.h"'))
        if repairs:
            adapt("Audience.inl",repairs)
        adapt("Forum.inl",[("Mesh->SetMaterial(0,Material);",
            'Mesh->SetMaterial(0,Material);\n        if(Key==TEXT("Surfaces/M_Silt"))Mesh->SetCastShadow(false);')])
    else:
        from legacy_seats import apply
        apply(root,field,module,adapt,add)
    pilot = []
    if "--pilot" in sys.argv:
        # The field team also maintains its own QA strategy. Only change
        # the deterministic driver when explicitly testing the alternate pilot.
        host = (field/module/"ArenaMode.cpp").read_text(encoding="utf8")
        at = host.index("        int Keys=G.focused?0:Focus;", host.index("    int TestInput()"))
        end = host.index("        return Keys;",at)+len("        return Keys;")
        original = host[at:end]
        if any("Keys" not in line for line in original.splitlines()):
            raise ValueError("Review the field test driver before replacing it")
        add("FieldPilot.h", "", (root/"Scripts/FieldPilot.h").read_text(encoding="utf8"))
        args="G,G.liveContacts" if "Duel.liveContacts" in host else "G"
        pilot = [(original, "        return Sand::fieldButtons("+args+");")]
        if "FEdgeRig ContactA,ContactB;" in host:
            add("FieldTactics.inl","",(root/"Scripts/FieldTactics.inl").read_text(encoding="utf-8-sig").rstrip()+"\n")
            pilot = [(original, "        return TacticKeys();"),
                     ("        if(RiderStudy)return RiderKeys();", """        if(RiderStudy)return RiderKeys();
        if(FParse::Param(FCommandLine::Get(),TEXT("TacticStudy"))){
            ++CheckFrame;
            if(CheckFrame<60)return 0;
            if(CheckFrame==60){
                Title=false;Entrance=Intro=0;
                Duel.level=Sand::FinalRound;
                Duel.upgrades[0]=Sand::FinalRound-1;
                Duel.round();
            }
            return TacticKeys();
        }"""),
                     ("    bool RiderStudy=", '#include "FieldTactics.inl"\n    bool RiderStudy=')]
            if "Runtime->ReadBlade();" in host and "LanceTip" in (field/module/"Arms.h").read_text(encoding="utf8"):
                add("LanceStudy.inl","",(root/"Scripts/LanceStudy.inl").read_text(encoding="utf8"))
                pilot.extend([('#include "FieldTactics.inl"','#include "FieldTactics.inl"\n#include "LanceStudy.inl"'),
                              ('Runtime->ReadBlade();','Runtime->ReadBlade();Runtime->MeasureLance();')])
    adapt("FieldCamera.inl", [
        ('''        float Riding=A.mounted?1:0;''', '''        float Riding=A.mounted?1:0;
        // Begin the arc before the horse decelerates. Zero derivatives
        // at both ends keep the camera steady when crossing the threshold.
        float Cross=Riding*cap((10.8f-G.distance())/7.8f);
        Cross=Cross*Cross*(3.f-2.f*Cross);'''),
        ('''            Goal=FMath::Lerp(Goal,Flank,double(Near));
            Target=FMath::Lerp(Target,Mid,double(Near));''', '''            // A longer lateral boom separates the face from the bridle.
            // Keep the hilt, the shield edge and both heads in the frame.
            if(A.mounted){
                Flank=Anchor-F*68.+R*526.+Z*60.;
                Mid=FMath::Lerp(Anchor,WorldPoint(G.b.p)+Z*(121-G.b.trauma.low*62),.52);
            }
            const double Tight=A.mounted?Cross:Near;
            Goal=FMath::Lerp(Goal,Flank,Tight);
            Target=FMath::Lerp(Target,Mid,Tight);'''),
        ('''        float Lean=cap(Sand::dot(A.stride,G.forward().right()),-1,1)*Pace*1.65f;''', '''        if(G.focused)Intended-=Cross*6.f;
        else if(A.mounted){
            // Free aim stays parallel to the mouse heading.
            const FVector Slide=R*(Cross*66.f);
            Goal+=Slide;
            Target+=Slide;
        }
        float Lean=cap(Sand::dot(A.stride,G.forward().right()),-1,1)*Pace*1.65f;'''),
    ])
    adapt("ArenaMode.cpp", [
        ('    int TestInput(){', """    // Fixed opening positions only. Use the normal game camera, movement
    // and contact resolver throughout the shot.
    bool RiderStudy=FParse::Param(FCommandLine::Get(),TEXT("RiderStudy"));
    int RiderKeys(){
        using namespace Sand;
        auto& G=Duel;
        int N=++CheckFrame;
        if(N==1){
            Title=false;Entrance=Intro=0;
            G.level=5;G.climate.forced=Climate::Clear;
            G.round();G.yaw=G.horseYaw=0;G.focused=true;
            G.a.p={-12,0};G.a.face={1,0};
            G.b.p={0,0};G.b.face={-1,0};G.b.root=90;G.think=98;
        }
        // Hold the stationary practice partner for the mounted framing test.
        G.think=98;
        for(int Shot:{20,45,65,82,98,115,124,136,150,172,195,215,240}){
            if(N!=Shot)continue;
            UE_LOG(LogTemp,Display,TEXT("RIDER_MEASURE n=%d distance=%.3f mounted=%d focus=%d"),
                N,G.distance(),int(G.a.mounted),int(G.focused));
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Clash%d.png"),N),false,false);
        }
        if(N==246){
            UE_LOG(LogTemp,Display,TEXT("RIDER_STUDY_END hits=%d"),G.hits);
            FPlatformMisc::RequestExit(false);
        }
        if(N==112||N==166)return Light;
        if(N==200)return Focus;
        return G.distance()>1.76f?Sand::Forward:0;
    }
    int TestInput(){
        if(RiderStudy)return RiderKeys();"""),
        ('            Lens=76-10*U;', '''            Lens=76-10*U;
            if(Game.a.mounted){
                // Track the rider in three-quarter profile and settle into chase view.
                const float Arc=1.23f-1.1f*U;
                const float Radius=627.f-67.f*U;
                Eye=Origin+(-Axis*FMath::Cos(Arc)+Side*FMath::Sin(Arc))*Radius+FVector(0,0,91.f+207.f*U);
                Aim=Origin+Axis*(36.f+300.f*U)+FVector(0,0,143.f+33.f*U);
                Lens=47.f+22.f*U;
            }'''),
        ('        Post.DepthOfFieldFstop=11;', '''        Post.DepthOfFieldFstop=11;
        if(Game.perfect>0.f&&Game.distance()<4.5f){
            float T=Sand::cap((.78f-Game.perfect)/.39f);
            float Beat=FMath::Square(FMath::Sin(PI*T));
            Lens-=6.f*Beat;
            const FVector Contact=Hero.Shield?Hero.Shield->GetComponentLocation():Aim;
            Aim=FMath::Lerp(Aim,Contact,double(.13f*Beat));
            Post.DepthOfFieldFocalDistance=FMath::Lerp(Post.DepthOfFieldFocalDistance,
                float((Eye-Contact).Size()),Beat);
            Post.DepthOfFieldFstop=11.f-7.f*Beat;
        }'''),
        ('TEXT("전투 불능"),720,373,13,Gold);', '''Crown?TEXT("최종 결투 승리"):Won?TEXT("상대 전투 불능"):TEXT("전투 불능"),720,378,13,Gold);'''),
        ('        if(CheckFrame==118){Title=false;Entrance=2.35f;Intro=1.5f;Transition=true;}',
         '''        if(CheckFrame==118){
            int32 Round=1;
            if(FParse::Value(FCommandLine::Get(),TEXT("ReelStage="),Round)&&Round>=2&&Round<=Sand::FinalRound){
                Duel.level=Round;
                Duel.upgrades[0]=Round-1;
                Duel.round();
                UE_LOG(LogTemp,Display,TEXT("FIELD_REEL stage=%d riding=%d"),Round,Duel.a.mounted);
            }
            Title=false;Entrance=2.35f;Intro=1.5f;Transition=true;
        }'''),
        ('#include "FieldCamera.inl"', '#include "FieldCamera.inl"\n#include "FieldDress.inl"' + ('\n#include "FieldPilot.h"' if pilot else "")),
        ('    FFieldCamera Director;', '    FFieldCamera Director;\n    FFieldDress Dress;'),
        ('    Sand::spray(Runtime->Characters,Game);',
         '    Sand::spray(Runtime->Characters,Game);\n'
         '    Runtime->Dress.Track(Runtime->Steed.Horse,Runtime->Coat,Game.a.mounted);\n'
         '    Runtime->Dress.Draw(Runtime->Characters,Hero.Skin,Runtime->Clock,Game.climate.water,Game.a.mounted);')
    ] + pilot + mount)
path = root/("Saved/Field-Pilot.patch" if "--pilot" in sys.argv else "Saved/Field-Dress.patch" if "--dress" in sys.argv else "Saved/Field-Strands.patch")
path.parent.mkdir(exist_ok=True)
path.write_text("".join(changes), encoding="utf8", newline="\n")
print(path)
