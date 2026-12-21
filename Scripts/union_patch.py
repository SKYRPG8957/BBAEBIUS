"""Join the partner's Citizens and gaze data to the verified free-camera controls."""
from pathlib import Path
import shutil,sys
src,peer,dst=[Path(x)/'Source/BBAEBIUS' for x in sys.argv[1:]]
if dst.resolve() in (src.resolve(),peer.resolve()):raise ValueError('Separate snapshots required')
shutil.copytree(src,dst,dirs_exist_ok=True)
for item in ('FacePerformance.h','FaceAnatomy.h','PortraitAct.inl','Portrait.inl','CrowdWave.h','Terraces.h','Portico.inl','Audience.inl'):
    shutil.copy2(peer/item,dst/item)
def read(folder,file):return (folder/file).read_text(encoding='utf8')
def write(file,text):(dst/file).write_text(text,encoding='utf8',newline='\n')
def span(text,start,end):
    i=text.index(start)
    return text[i:text.index(end,i)]
def replace(file,old,new):
    text=read(dst,file)
    assert text.count(old)==1,old
    write(file,text.replace(old,new))

replace('Armory.inl','#include "Portrait.inl"','')
replace('Recorded.h','    float ProtectSide','    float LookYaw=0,LookPitch=0;\n    float ProtectSide')
neck=span(read(peer,'CastMotion.cpp'),'        if(Out.Pose.GetNumBones()==65&&(Motion.LookYaw','        if(Motion.Extension')
replace('CastMotion.cpp','        if(Motion.ProtectSide',neck+'        if(Motion.ProtectSide')
p='Performer.inl'
actor=read(peer,p)
s=read(dst,p)
s=s.replace('#include "Impact.inl"','#include "Impact.inl"\n#include "Serialization/MemoryReader.h"\n#include "Portrait.inl"\n#include "PortraitAct.inl"')
s=s.replace(span(s,'    float EyeX=','    UCastMotion* Pose='),
    span(actor,'    Sand::FacePerformance Expression;','    void ActFace(').replace('    UMaterialInstanceDynamic* EyeSurface=nullptr;','')+
    '    void ActFace(const Sand::Game& G,const Sand::Fighter& F,FVector Opponent,float Dt,bool Title);\n')
s=s.replace(span(s,'            ExpressionNoise.Initialize','            int32 Slot='),'')
s=s.replace('if(F.flash>LastFlash)Pain=.36f;', 'NewHit=F.flash>LastFlash;\n        if(NewHit)Pain=.36f;')
s=s.replace(span(s,'        float Grit=cap(Pain','        Skin->SetMorphTarget("Winter"'),'')
features=actor[actor.index('void FPerformer::ActFace('):]
features=features.replace('if(EyeSurface)EyeSurface->','if(Iris.IsValid())Iris->')
s+='\n'+features
write(p,s)
host='ArenaMode.cpp'
s=read(dst,host)
s=s.replace(span(s,'    if(!Runtime->PortraitStudy){\n        Hero.Observe','    Runtime->ContactA.Check'),'''    if(!Runtime->PortraitStudy){
        auto Attention=[](FPerformer& Target,const Sand::Fighter& F){
            FVector P=Target.Skin->GetSocketLocation(TEXT("head"));
            if(F.swing>.35f&&!F.disarmed&&!F.connected&&Target.Sword){
                P=FMath::Lerp(P,Target.Sword->GetComponentLocation(),.69);
            }
            return P;
        };
        Hero.ActFace(Game,Game.a,Attention(Rival,Game.b),Dt,Runtime->Title);
        Rival.ActFace(Game,Game.b,Attention(Hero,Game.a),Dt,Runtime->Title);
    }
''')
write(host,s)
replace(host,'Spectators.cast(G.a.p,35);','Spectators.celebrate(G.a.p);')
replace('PortraitAct.inl','if(Index!=INDEX_NONE)Eye=UMaterialInstanceDynamic::Create(Body->GetMaterial(Index),Head);','''if(Index!=INDEX_NONE){
                // Each combatant owns one eye surface on its skeletal mesh.
                // UE disallows using a dynamic instance as the parent of another.
                auto* Surface=Body->GetMaterial(Index);
                Eye=Cast<UMaterialInstanceDynamic>(Surface);
                if(!Eye&&Surface)Eye=UMaterialInstanceDynamic::Create(Surface,Head);
            }''')
