"""Apply the integration layer in an isolated copy of the arena, after B1 review."""
from pathlib import Path
from hashlib import sha256
import sys

root=Path(__file__).resolve().parents[1]
d=Path(sys.argv[1]).resolve()/'Source/BBAEBIUS'
b1=Path(sys.argv[2])/'Source/BBAEBIUS/ReadOpponent.h'
if root/'Saved' not in d.parents and root/'MinwooBuild' not in d.parents:
    raise ValueError("Use an isolated snapshot")
if sha256(b1.read_bytes().replace(b'\r\n',b'\n')).hexdigest()!='1253a799ef346a04d9cfef6d4dcccdfd5dc3da48cc6163fbcab316e5e85154f4':
    raise ValueError("Review the new B1 commit before integration")
writes={}


def edit(file,*pairs):
    text=(d/file).read_text(encoding="utf8")
    for old,new in pairs:
        if text.count(old)!=1:
            raise ValueError(f"{file}: {old[:80]}")
        text=text.replace(old,new)
    writes[d/file]=text


if "double Y=(S+.5)" in (d/'Portico.inl').read_text(encoding="utf8"):
    edit("Portico.inl",('double Y=(S+.5)*((2*Half-4)/Number)-(Half-2);\n                            if(Stairs&&FMath::Abs(Y)<121)continue;\n                            Cube(Oak,R+40,Y,Height+40,35,68,6);\n                            for(int J:{-1,1})Cube(Oak,R+32,Y+J*26,Height,14,6,40);\n                            if(Bank==0&&Row<4){\n                                Cube(Oak,R+62,Y,Height+45,5,65,39);\n                                Cube(Trim,R+62,Y,Height+82,9,71,5);','double SeatOffset=(S+.5)*((2*Half-4)/Number)-(Half-2);\n                            if(Stairs&&FMath::Abs(SeatOffset)<121)continue;\n                            Cube(Oak,R+40,SeatOffset,Height+40,35,68,6);\n                            for(int J:{-1,1})Cube(Oak,R+32,SeatOffset+J*26,Height,14,6,40);\n                            if(Bank==0&&Row<4){\n                                Cube(Oak,R+62,SeatOffset,Height+45,5,65,39);\n                                Cube(Trim,R+62,SeatOffset,Height+82,9,71,5);'))

if "Model->GetStaticMaterials().Add(FStaticMaterial(Fabric));" in (d/'Audience.inl').read_text(encoding="utf8"):
    edit("Audience.inl",('Model->GetStaticMaterials().Add(FStaticMaterial(Fabric));','FStaticMaterial ClothSlot(Fabric);\n        // Fast runtime builds bypass the editor UV density pass.\n        ClothSlot.UVChannelData=FMeshUVChannelInfo(100.f);\n        Model->GetStaticMaterials().Add(ClothSlot);'))

text=(d/'Duel.h').read_text(encoding="utf8")
start=text.index("            if(field&&dist>5)")
stop=text.index("            if(field){\n                bool Push=",start)
old=text[start:stop]
edit('Duel.h',
    ('#include <math.h>','#include <math.h>\n#include "ReadOpponent.h"'),
    ('    bool block=false,severed=false;', '''    bool block=false,severed=false;
    int guardZone=Chest;
    bool infantryLance=false;
    float feint=0;'''),
    ('(mounted?1.03f:0.f)','(mounted||infantryLance?1.03f:0.f)'),
    ('struct Game {','#include "RivalPlan.inl"\nstruct Game {\n    RivalPlan plan;'),
    ('        if(style()==4)b.maxHp=b.hp+=18;', '''        if(style()==4)b.maxHp=b.hp+=18;
        if(field){
            plan.reset(level,b.weapon,a.mounted?2:a.weapon,rng.seed+unsigned(level)*2917u);
            b.infantryLance=plan.spear;
            if(level>5){
                b.skill=cap(.965f+.003f*(level-5));
                b.power=1.32f+.055f*(level-5);
                b.maxHp=b.hp=158.f+13.f*(level-5);
            }
        }'''),
    ('            sounds|=Whoosh;','''            sounds|=Whoosh;
            if(field&&&f==&a)plan.swung(roundTime,f.move,f.target);'''.replace('&&&',' && &')),
    ('            if(t.dodge>.08f)return;', '''            if(t.dodge>.08f){
                if(field && &t==&a)plan.reader.recordDefense(roundTime,ReadOpponent::Defense::Dodge);
                return;
            }'''),
    ('            if(d<0)return;', '''            if(d<0)return;
            if(field && &t==&a && d==0)
                plan.reader.recordDefense(roundTime,timed?ReadOpponent::Defense::Parry:ReadOpponent::Defense::Block);'''),
    (old,'''            if(field){
                plan.decide(*this,dt,dist);
                b.feint=b.freeToAct()?plan.fake:0;
            }else '''+old[old.index('if(think<=0'):]),
    ('                V Want=b.face*Enemy+b.face.right()*Flank;','''                if(!b.prone()&&dist<5){
                    Flank*=1.f+.6f*plan.tempo;
                    if(b.infantryLance&&!b.disarmed&&dist<2.25f)Enemy=-1.68f;
                    if(plan.reply>0&&dist>1.95f)Enemy=2.95f;
                }
                V Want=b.face*Enemy+b.face.right()*Flank;'''))
edit('Armory.inl',
     ('    if(Style<0){\n        Sand::lance(M);','    if(Style<0||Style==3){\n        Sand::lance(M);'),
     ('    if(!Fallen&&!F.disarmed&&Lance&&F.mounted!=RidingArmed){\n        RidingArmed=F.mounted;',
      '''    const bool Spear=F.mounted||F.infantryLance;
    if(!Fallen&&!F.disarmed&&Lance&&Spear!=RidingArmed){
        RidingArmed=Spear;'''),
     ('    if(F.charging)Axis=', '''    if(F.feint>0)Axis=Axis+Up*(1.1*FMath::Sin(UE_DOUBLE_PI*F.feint*4.));
    if(F.charging)Axis='''),
     ('          Dir=FMath::Lerp(Dir,Up+Front*.12,Low);'.strip(),'''if(F.block&&F.guardZone==Sand::Head)Dir+=Up*.24;
        if(F.block&&F.guardZone==Sand::Leg)Dir-=Up*.38;
        Dir=FMath::Lerp(Dir,Up+Front*.12,Low);'''))
edit('EdgeRig.inl',('G.distance()>(A.mounted?3.65f:3.1f)','G.distance()>((A.mounted||A.infantryLance)?3.65f:3.1f)'))
edit('CastMotion.h',('    FReinPose Rein;','    FReinPose Rein;\n    float GuardLift=0;'))
edit('CastMotion.cpp',
     ('    FReinPose Rein;','    FReinPose Rein;\n    float GuardLift=0;'),
     ('Rein=State->Rein;','Rein=State->Rein;GuardLift=State->GuardLift;'),
     ('Reach(Out,13,FVector(46,-10,135),Brace,-1);','Reach(Out,13,FVector(46,-10,135+GuardLift),Brace,-1);'))
edit('Performer.inl',
     ('        Pose->Weight=FMath::FInterpConstantTo', '''        const float LiftTarget=F.block?(F.guardZone==Sand::Head?19.f:F.guardZone==Sand::Leg?-44.f:0.f):0.f;
        Pose->GuardLift=FMath::FInterpConstantTo(Pose->GuardLift,LiftTarget,Dt,210.f);
        Pose->Weight=FMath::FInterpConstantTo'''))
edit('ArenaMode.cpp',('            LastShot=Id;','            LastShot=Id;\n            UE_LOG(LogTemp,Display,TEXT("RIVAL checkpoint=%d round=%d t=%.3f guards=%d timed_tries=%d read=%d evades=%d fakes=%d attacks=%d hp=%.1f rival=%.1f parries=%d"),\n                Id,G.level,G.roundTime,G.plan.guards,G.plan.parries,G.plan.answers,G.plan.evades,G.plan.feints,G.plan.attempts,G.a.hp,G.b.hp,G.parries);'))
edit('FieldPilot.h',('    if(game.distance()>1.7f)','    if(style==13){\n        // Only the public keys. Let the opponent commit and parry on the way in.\n        if(game.distance()>1.45f)keys|=Sand::Forward;\n        float toHit=game.b.swing-.38f;\n        if(game.a.held){\n            if(game.a.charging<.72f)keys|=Light;\n        }else if(toHit>-.11f&&toHit<.115f){\n            keys|=Guard;\n        }else if(game.distance()<(game.a.mounted?2.92f:2.0f)&&game.a.freeToAct()&&!game.a.cool&&\n                 (game.opening>.52f||(game.b.swing>0&&toHit<-.11f))){\n            keys|=Light;\n        }\n        return keys;\n    }\n    if(game.distance()>1.7f)'))
writes[d/'ReadOpponent.h']=b1.read_text(encoding='utf8')
writes[d/'RivalPlan.inl']=(root/'Scripts/RivalPlan.inl').read_text(encoding="utf-8-sig")
for file,text in writes.items():
    file.write_text(text,encoding="utf8",newline="\n")
