#include "Duel.h"
#include <cmath>

#if defined(BBAEBIUS_REACTION_TEST) || !UE_BUILD_SHIPPING
// Observes completed bones and the animation command submitted this tick.
// These are deliberately independent samples: melee sweeps run after Update.
struct FReactionProbe {
    using V=Sand::V;
    static bool window(int scenario,int frame,int sub){
        return scenario>=0&&scenario<5&&frame>=50&&frame<146&&(sub==0||sub==1);
    }
    static V local(V d,V face){
        face.z=0;face=face.unit();
        return {dot(d,face),dot(d,face.right()),d.z};
    }
    static float flex(V upper,V knee,V foot){
        const V a=knee-upper,b=foot-knee;
        if(!(a.len()>1.f&&b.len()>1.f))return -1;
        return std::acos(Sand::cap(dot(a.unit(),b.unit()),-1.f,1.f))*(360.f/Sand::Tau);
    }
    static float lean(float side,float vertical){
        return std::atan2(side,vertical)*(360.f/Sand::Tau);
    }
#ifndef BBAEBIUS_REACTION_TEST
    static void Observe(const FPerformer& Target,const Sand::Fighter& F,int Case,int N,
                        float Dt,int Sub=0){
        if(!window(Case,N,Sub)||!Target.Skin||!Target.Pose)return;
        const auto* Skin=Target.Skin;
        const auto& Anim=*Target.Pose;
        const auto& Body=Anim.Body;
        const auto& Motion=Body.reaction;
        const auto& Mark=F.touch(F.touchSerial);
        const FVector Origin=Skin->GetComponentLocation();
        auto Axis=[&](FVector P){
            return local({float(P.X),float(P.Y),float(P.Z)},F.face);
        };
        auto Joint=[&](const FName& Name){
            return Axis(Skin->GetSocketLocation(Name)-Origin);
        };
        const V Pelvis=Joint(TEXT("pelvis")),Spine=Joint(TEXT("spine_01"));
        const V Neck=Joint(TEXT("neck_01")),Head=Joint(TEXT("head"));
        const V HL=Joint(TEXT("thigh_l")),HR=Joint(TEXT("thigh_r"));
        const V KL=Joint(TEXT("calf_l")),KR=Joint(TEXT("calf_r"));
        const V FL=Joint(TEXT("foot_l")),FR=Joint(TEXT("foot_r"));
        const V Up=Neck-Pelvis;
        // The portrait is rigidly socketed to the hidden head. Record its
        // real forward axis too so a stale attachment is distinguishable.
        const V Skull=Axis(Skin->GetSocketTransform(TEXT("head")).GetRotation().GetForwardVector());
        const V Face=Target.CastHead?Axis(Target.CastHead->GetForwardVector()):V{};
        UE_LOG(LogTemp,Display,TEXT("ARENA_LEG_SIGNAL c=%d f=%d sub=%d dt=%.6f serial=%u measured=%d depth=%.4f zone=%d side=%d age=%.5f flash=%.4f pain=%.4f kick=%.4f slow=%.4f root=%.4f recoil=%.4f speed=%.4f swing=%.4f block=%d knocked=%d"),
            Case,N,Sub,Dt,F.touchSerial,int(Mark.measured.valid()),Mark.depth,F.lastZone,F.lastSide,F.hitAge,
            F.flash,Target.Pain,F.trauma.kick,F.slow,F.root,F.recoil,F.speed,F.swing,int(F.block),int(F.knock>0));
        UE_LOG(LogTemp,Display,TEXT("ARENA_LEG_CUE c=%d f=%d sub=%d body=%d low=%d single=%d fallen=%d support=%d recoilActive=%d side=%d shift=%.4f sink=%.4f hipRoll=%.5f bendL=%.5f bendR=%.5f chest=%.5f,%.5f,%.5f gaze=%.5f,%.5f clip=%d prior=%d mix=%.5f at=%.5f down=%.5f bones=%d"),
            Case,N,Sub,int(Body.active),int(Body.low),int(Body.oneLeg),int(Target.Fallen),
            int(Body.support.usable[0].sole&&Body.support.usable[0].knee&&
                Body.support.usable[1].sole&&Body.support.usable[1].knee),
            int(Motion.active),Motion.side,Motion.shift,Motion.sink,Motion.hipRoll,Body.buckle[0],Body.buckle[1],
            Body.chestPitch,Body.chestRoll,Body.turn,Body.lookPitch,Body.lookYaw,
            Anim.Current,Anim.Previous,Anim.Mix,Anim.At,Anim.Down,Skin->GetNumBones());
        UE_LOG(LogTemp,Display,TEXT("ARENA_LEG_POSE c=%d f=%d sub=%d origin=%.3f,%.3f,%.3f forward=%.5f,%.5f pelvis=%.3f,%.3f,%.3f spine=%.3f,%.3f,%.3f neck=%.3f,%.3f,%.3f head=%.3f,%.3f,%.3f skull=%.5f,%.5f,%.5f face=%.5f,%.5f,%.5f trunk=%.3f,%.3f lateral=%.3f"),
            Case,N,Sub,Origin.X,Origin.Y,Origin.Z,F.face.x,F.face.y,
            Pelvis.x,Pelvis.y,Pelvis.z,Spine.x,Spine.y,Spine.z,Neck.x,Neck.y,Neck.z,Head.x,Head.y,Head.z,
            Skull.x,Skull.y,Skull.z,Face.x,Face.y,Face.z,lean(Up.x,Up.z),lean(Up.y,Up.z),Pelvis.y-.5f*(FL.y+FR.y));
        UE_LOG(LogTemp,Display,TEXT("ARENA_LEG_STANCE c=%d f=%d sub=%d hipL=%.3f,%.3f,%.3f hipR=%.3f,%.3f,%.3f kneeL=%.3f,%.3f,%.3f kneeR=%.3f,%.3f,%.3f footL=%.3f,%.3f,%.3f footR=%.3f,%.3f,%.3f flexL=%.3f flexR=%.3f"),
            Case,N,Sub,HL.x,HL.y,HL.z,HR.x,HR.y,HR.z,KL.x,KL.y,KL.z,KR.x,KR.y,KR.z,
            FL.x,FL.y,FL.z,FR.x,FR.y,FR.z,flex(HL,KL,FL),flex(HR,KR,FR));
    }
#endif
};
#endif
