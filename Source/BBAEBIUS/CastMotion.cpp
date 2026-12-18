#ifndef BBAEBIUS_STRIDE_TEST
#include "CastMotion.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "Misc/CommandLine.h"
#include "ProceduralMeshComponent.h"
#include "TwoBoneIK.h"
#include "Sandal.inl"
#include "GroundPose.inl"
#include "LandingPose.h"
#include "CourtPerformance.h"
#include "PerformancePose.inl"

#endif
#include "HitMotion.h"

// One clock for the authored UE take and its BMC1 overlay. Coordinates are
// world cm except for the rig-local pelvis. Each proxy owns its two anchors.
namespace Sand {
struct StrideWarp {
    struct Support {
        V pin{},offset{};
        bool down=false;
    } feet[2];
    V origin{},face{1,0,0},axis{1,0,0},filtered{},lag{};
    float cycle=0,dt=0,stop=0,speed=0,stride=1.f;
    bool seeded=false,live=false,reverse=false,haveHip=false;

    void step(bool enabled,V root,V forward,PerformanceCue& cue,float pace,float seconds){
        const bool gait=cue.clip==7||cue.clip==9;
        const bool braking=cue.clip<0&&pace<=.12f&&seeded&&stop<.18f;
        if(!enabled||(!gait&&!braking)||!(seconds>0&&seconds<=.1f)){
            *this={};return;
        }
        V delta=root-origin;delta.z=0;
        const float cm=delta.len();
        if(!seeded||cm>fmaxf(45.f,seconds*1050.f)){
            *this={};seeded=true;origin=root;axis=face=forward;
            cycle=cue.phase;return;
        }
        origin=root;face=forward;dt=seconds;live=true;
        stop=braking?stop+dt:0;
        // Measure displacement after the arena and wall constraints. A blocked
        // actor must not keep advancing at the requested run speed.
        speed=fminf(7.2f,.01f*cm/dt);
        if(gait&&cm>.001f){
            const V along=delta*(1/cm);
            const float alignment=dot(face,along);
            if(fabsf(alignment)>.26f)reverse=alignment<0;
            const V goal=along*(reverse?-1.f:1.f);
            const V blend=mix(axis,goal,1-expf(-21*dt));
            axis=blend.len()>.1f?blend.unit():goal;
            // 1.28 m/s walk, 3.28 jog, 6.44 sprint. Blend across clip
            // boundaries without restarting the supporting leg.
            stride=cap(.89f+.31f*speed,1.03f,2.96f);
            cycle+=(reverse?-1.f:1.f)*speed*dt/stride;
            cycle-=floorf(cycle);
        }
        if(gait)cue.phase=cycle;
    }
    V pelvis(V local){
        if(!live)return local;
        // The actor already follows the root. Retain the small weight shift
        // instead of replaying the capture's full horizontal surge twice.
        const float moving=cap(speed/2.f)*(1-cap(stop/.18f));
        local.x*=1-.68f*moving;
        local.z-=moving*2.8f;
        if(!haveHip){lag=filtered=local;haveHip=true;}
        // Two time-based poles attenuate the position seam between clips.
        const float gain=1-expf(-34*dt);
        lag=mix(lag,local,gain);
        filtered=mix(filtered,lag,gain);
        return filtered;
    }
    // A flat landing takes priority over stride length. Clamp in the
    // horizontal plane before IK so an unreachable pin does not lift a boot.
    static V reach(V delta,float length){
        const float horizontal=sqrtf(sq(delta.x)+sq(delta.y));
        const float allowed=sqrtf(fmaxf(0.f,sq(length)-sq(delta.z)));
        if(horizontal<=allowed)return delta;
        const float ratio=allowed/horizontal;
        return {delta.x*ratio,delta.y*ratio,cap(delta.z,-length,length)};
    }
    V correction(int side,V sole,float gap){
        if(!live)return {};
        Support& s=feet[side];
        const float sign=side?1.f:-1.f;
        const V across=face.right();
        const float x=dot(sole-origin,face);
        const float y=dot(sole-origin,across);
        const float fade=1-cap(stop/.18f);
        // Estimate the middle of support from clips 7 and 9. Blend towards
        // a constant-speed backswing only near the floor. Preserve the high
        // knee and the original toe rotation during the airborne arc.
        const float run=cap((speed-1.6f)*.5f);
        const float center=side?.21f-.11f*run:.78f-.15f*run;
        float u=cycle-center;
        u-=floorf(u+.5f);
        const float step=cap(-u*100*stride,-34.f,29.f);
        const float contact=Footing::smooth((10-gap)/8)*Footing::smooth((.45f-fabsf(u))/.15f);
        const float sideways=dot(axis,across);
        const float stagger=sideways*sign*15;
        const V track=axis*(x+(step-x)*contact)+face*stagger;
        const float lane=4-11*sq(sideways);
        V steer=(track-face*x)*(cap(speed/1.1f)*fade);
        // Retain separate foot lanes when facing a target during a strafe.
        steer=steer+across*(sign*fmaxf(0,lane-sign*(y+dot(steer,across))));
        const V nominal=sole+steer;
        if(gap>3.25f||stop>.07f)s.down=false;
        if(!s.down&&gap<1.65f&&stop==0){
            s.pin=nominal+s.offset;
            s.down=true;
        }
        if(s.down){
            V drift=s.pin-nominal;drift.z=0;
            const float range=cap(13.f+speed*2.2f,13.f,26.f);
            s.offset=drift*(range/fmaxf(range,drift.len()));
            s.pin=nominal+s.offset;
        }else s.offset=s.offset*expf(-30*dt);
        V offset=(steer+s.offset)*fade;
        offset=offset+across*(sign*fmaxf(0,lane-1-sign*(y+dot(offset,across))));
        return offset;
    }
};
// Reuse the existing saddle, impact and recovery clocks. No live fighter
// access or separate fall timer is needed on the animation worker.
struct SaddleAction {
    bool wasSeated=false,ejected=false,lifted=false;
    int sequence=0;
    float strike=0,peel=0,twist=0,fold[2]={},reach[2]={};
    static float ease(float t){t=cap(t);return t*t*(3-2*t);}
    void step(const BodyReaction& body,float seat,float rootCm,float descent,
              int take,float phase,float brace,float recovery){
        strike=peel=twist=0;
        for(int i=0;i<2;++i)fold[i]=reach[i]=0;
        const bool leaving=wasSeated&&seat<=.5f;
        wasSeated=seat>.5f;
        if(!body.active||wasSeated||!body.low||!body.sequence){
            sequence=0;ejected=lifted=false;
            // Portrait24 slots Cut, Lunge, Heavy, with their authored
            // contact frames. The gait and rein arms stay free on idle.
            if(body.active&&wasSeated&&take>=4&&take<=6){
                const float impact=take==6?11.f/24:8.f/17;
                strike=ease((phase-.04f)/(impact-.04f))*ease((.89f-phase)/(.89f-impact))*(1-cap(brace));
            }
            return;
        }
        if(sequence!=body.sequence){
            sequence=body.sequence;ejected=leaving;lifted=false;
        }
        // A gallop throw lifts only the root. The ordinary knockdown stays
        // at sand height, and the bridge is 360 cm above this plane.
        if(!body.support.grounded&&rootCm>1&&rootCm<105)lifted=true;
        if(!landing()||body.support.grounded)return;
        const float side=body.support.orientation==4?-1.f:1.f;
        const float free=1-.68f*cap(recovery);
        peel=ejected?1-ease((descent-.02f)/.43f):0;
        for(int i=0;i<2;++i){
            const float bias=(i?1.f:-1.f)*side;
            const auto& limb=body.support.usable[i];
            const float load=cap(body.buckle[i]/.52f)*free;
            if(limb.knee)fold[i]=load*(.71f+.22f*bias);
            if(limb.palm)reach[i]=load*(.60f-.17f*bias);
        }
        twist=side*.5f*(fold[0]+fold[1]);
    }
    bool landing()const{return ejected||lifted;}
    // The recorded get-up uses a bare palm under the pelvis. Move the grip
    // of the held round shield, not the mesh. All positions are model cm.
    struct Lift {V bend{},wrist{};};
    bool shield(const BodyReaction& body,float capture,V shoulder,V elbow,V wrist,V grip,
                V pelvis,V chest,V knee,V boot,Lift& result)const{
        const auto& left=body.support.usable[0];
        if(!landing()||!body.active||!body.low||!body.shieldArm||!left.palm||!left.knee||
           !left.sole||body.leftHeight!=28.f||body.settled>0||!(capture>.05f))return false;
        const V out=V{.49f,-1,0}.unit(),across=out.right(); // Armory's unbraced normal
        const V safeGrip=grip+Up*fmaxf(0,42-grip.z);
        float push=0;
        auto clear=[&](V site,float margin){
            const auto delta=safeGrip-site;
            // 35 cm rim. Ease out the constraint as the rim passes a joint.
            const float radius=std::hypot(delta.z,dot(delta,across));
            push=fmaxf(push,(margin-dot(delta,out))*ease((35+margin+14-radius)/21));
        };
        clear(pelvis,24);clear(chest,26);clear(shoulder,8);clear(knee,19);clear(boot,15);
        const V shift=(safeGrip-grip+out*push)*ease((capture-.05f)/.60f);
        if(!(shift.len()>.01f))return false;
        const float range=(elbow-shoulder).len()+(wrist-elbow).len()-.3f;
        if(!(range>2&&range<170))return false;
        const V desired=wrist+shift;
        V target=desired;
        // Project the requested wrist into the two-link reach without
        // sacrificing ground or knee clearance on an extended arm.
        for(int i=0;i<4;++i){
            const V delta=target-shoulder;
            if(delta.len()<=range)break;
            target=shoulder+delta.unit()*range;
            if(i<3){
                target=target+out*fmaxf(0,dot(desired-target,out));
                target.z=fmaxf(target.z,fminf(desired.z,40-grip.z+wrist.z));
            }
        }
        // Transport the captured elbow pole with the shortest wrist arc.
        // Projecting the old pole onto the new bend plane flips the elbow
        // during the cross-body roll in the side landing take.
        const V old=(wrist-shoulder).unit(),aim=(target-shoulder).unit();
        const V axis=cross(old,aim);
        const float denominator=1+dot(old,aim);
        if(!(denominator>.001f&&old.len()>.9f&&aim.len()>.9f))return false;
        const V before=elbow-shoulder;
        const V bend=before+cross(axis,before)+cross(axis,cross(axis,before))*(1/denominator);
        result={shoulder+bend,target};
        return true;
    }
    // Sole coordinates in cm. The tread is linear across each row, so
    // its two outer vertices suffice even when the boot rolls on its side.
    static float bootLift(float bottom,float rise,float bank,float normal,float outside){
        using Shoe=Footing::Sole;
        float low=1000;
        for(int row=0;row<Shoe::Rows;++row){
            const float x=Shoe::x(row);
            const float y=Shoe::y(row,bank<0?Shoe::Cols-1:0,outside);
            low=fminf(low,bottom+x*rise+y*bank+Shoe::curve(x)*normal);
        }
        return cap(.25f-low,0,16);
    }
};

// Right arm only. The proxy receives the current cue directly, including a
// cancel, even if the captured overlay is still fading out or unavailable.
struct CrawlArm {
    V goal{}; // model-space centimetres
    bool active=false;
    static CrawlArm sample(const PerformanceCue& cue,bool grounded,bool shieldArm){
        if(!grounded||!cue.crawlStrike||!(cue.phase>=0&&cue.phase<=1)||
           (cue.attack!=AttackMotion::Line::Low&&cue.attack!=AttackMotion::Line::Point))return {};
        const float u=cue.phase;
        const V home{46.f,shieldArm?25.f:15.25f,12.f};
        const bool point=cue.attack==AttackMotion::Line::Point;
        const V wind=point?V{55,36,25}:V{62,8,27};
        const V release=point?V{91,21,24}:V{69,48,26};
        const float prepare=point?.185f:.24f,finish=point?.535f:.72f;
        const float t=smooth((u-prepare)/(finish-prepare));
        V path=mix(wind,release,t);
        if(!point)path=path+V{18,0,2}*(4*t*(1-t));
        path.x-=cap(cue.weak)*6+cap(cue.kick)*4;
        const float weight=smooth(u/prepare)*smooth((1-u)/(1-finish));
        return {mix(home,path,weight),true};
    }

    // Exact link lengths. Use the conventional outward elbow pole, then
    // rotate it on its feasible circle if that bend would be below the floor.
    bool solve(V shoulder,float a,float b,V& elbow,V& wrist)const{
        if(!active||!(a>=1&&a<100&&b>=1&&b<100))return false;
        const V offset=goal-shoulder;
        const float distance=offset.len();
        if(!(distance>.001f&&distance<500))return false;
        const float d=cap(distance,fabsf(a-b)+.1f,a+b-.15f);
        const V n=offset*(1/distance);
        const float x=(d*d+a*a-b*b)/(2*d);
        const V centre=shoulder+n*x;
        const float radius=sqrtf(fmaxf(0,a*a-x*x));
        const V preferred{-.46f,1,-.27f};
        V pole=preferred-n*dot(preferred,n);
        const V rise=Up-n*n.z;
        if(pole.len()<.001f)pole=rise;
        pole=pole.unit();
        if(centre.z+pole.z*radius<7.1f&&rise.len()>.001f&&radius>.001f){
            const V vertical=rise.unit();
            V side=pole-vertical*dot(pole,vertical);
            if(side.len()<.001f)side=cross(Up,n);
            const float up=cap((7.1f-centre.z)/(radius*rise.len()),-1,1);
            pole=vertical*up+side.unit()*sqrtf(fmaxf(0,1-up*up));
        }
        wrist=d==distance?goal:shoulder+n*d;
        elbow=centre+pole*radius;
        return true;
    }
private:
    static float smooth(float t){t=cap(t);return t*t*(3-2*t);}
};
// Pose->Takes uses EAct::Hurt (9), independent of the BMC1 clip IDs.
// Keep the original take when a flinch reaches full mix. On its way out,
// reconstruct the same weighted pose before blending to the new action.
struct HurtBlend {
    static constexpr int Hurt=9;
    int base=-1;
    float at=0,mask[18]{},lower=1;
    bool entering=false,leaving=false;

    void step(const HitMotion& hit,int current,int previous,float from,float mix,float dt,float phase){
        if(!hit.active||!(mix>=0&&mix<=1)||!(from>=0&&std::isfinite(from))||
           !(dt>=0&&dt<=.125f)||!(phase>=0&&phase<=1)){
            clear();return;
        }
        if(current==Hurt&&previous>=0&&previous<=7){
            const bool continuing=entering&&previous==base;
            base=previous;at=from;entering=true;leaving=false;
            // Interrupted cuts can end far from the guard. Start their
            // return sooner and spread it across the existing .36 s take.
            const bool cut=base>=4&&base<=6;
            const float start=cut?.10f:.42f;
            const float u=cap((phase-start)/(1-start));
            const float settle=u*(.4f+.6f*u*(3-2*u))*(cut?.88f:.90f);
            // Allow the shield to tilt first. Ease the reach over .24 s
            // instead of dragging a fully extended arm down in .12 s.
            auto ease=[](float x){x=cap(x);return x*x*(3-2*x);};
            const float hold=.85f*ease(u*(.25f+.75f*u));
            lower=hit.arm&&hit.side==0?ease(phase*1.5f)/fmaxf(.000001f,ease(phase*3)):1.f;
            for(int id=1;id<=18;++id){
                float target=hit.weight(id);
                // The other arm inherits the pelvis and spine rotations too.
                // Retain its own keys through the short recoil.
                if(hit.arm&&id==2)target*=.52f;
                const bool opposite=hit.arm&&((hit.side==0&&id>=5&&id<=8)||
                                               (hit.side==1&&id>=12&&id<=15));
                if(opposite)target*=.30f;
                if(id==1||(id>=9&&id<=11)||id>=16)target*=.43f;
                target*=cut?.33f:.70f;
                const bool protect=opposite||(hit.arm&&id<=2);
                target+=(1-target)*(protect?hold:settle);
                float& value=mask[id-1];
                value=continuing?value+cap(target-value,-dt*7,dt*7):target;
            }
        }else if(previous==Hurt&&current>=0&&current<=7&&base>=0&&mix<1){
            entering=false;leaving=true;
            lower=fminf(1,lower+dt*7);
        }else clear();
    }
    void clear(){base=-1;lower=1;entering=leaving=false;}
    float weight(int id)const{
        return base>=0&&id>=1&&id<=18?mask[id-1]:1.f;
    }
};

// All positions are component-space cm. Solve about the captured bend
// plane, without stretching a segment or changing the hand/sole rotation.
struct HitLimb {
    V joint{},end{};
    static V handOffset(const HitMotion::Hand& hand,int side,V wrist){
        const float room=cap((wrist.z-61.f)/18.f);
        return {-hand.back,(side?1.f:-1.f)*hand.out,
                -hand.down*(hand.down>0?room:1.f)};
    }
    bool solve(V original,V hinge,V tip,V root,V goal,V fallback,float bias=0){
        const V upper=hinge-original,lower=tip-hinge;
        const float a=upper.len(),b=lower.len(),span=(goal-root).len();
        if(!(a>1&&b>1&&a<150&&b<150&&span>.001f&&span<400))return false;
        const V line=(goal-root)*(1/span),was=(tip-original).unit();
        const float d=cap(span,fabsf(a-b)+.001f,a+b);
        const float x=(d*d+a*a-b*b)/(2*d);
        V pole=upper-was*dot(upper,was);
        pole=pole-line*dot(pole,line);
        V safe=fallback-line*dot(fallback,line);
        if(pole.len()<.05f)pole=safe;
        if(!(pole.len()>.001f))return false;
        const V bend=(pole.unit()+safe.unit()*cap(bias,0,.5f)).unit();
        joint=root+line*x+bend*sqrtf(fmaxf(0,a*a-x*x));
        end=root+line*d;
        return std::isfinite(joint.len())&&std::isfinite(end.len());
    }
};
} // namespace Sand

#ifndef BBAEBIUS_STRIDE_TEST
void FTreadBinding::Set(USkeletalMeshComponent* Rider,USkeletalMeshComponent* Source,float Heading){
    check(IsInGameThread());
#if !UE_BUILD_SHIPPING
    // At the handoff to the next frame, compare the last evaluated boots in
    // component space to the exact tread samples seen by their worker.
    static const bool Inspect=FParse::Param(FCommandLine::Get(),TEXT("ArenaStoryCheck"))
        ||FParse::Param(FCommandLine::Get(),TEXT("ArenaTour"));
    if(Inspect&&Horse.IsValid()&&Rider&&!Rider->IsRunningParallelEvaluation()){
        const auto* Actor=Cast<UCastMotion>(Rider->GetAnimInstance());
        if(Actor&&Actor->Evaluated.Valid&&Actor->Seat>.5f){
            for(int I=0;I<2;++I){
                const auto Foot=Rider->GetSocketTransform(I?TEXT("foot_l"):TEXT("foot_r"),RTS_Component);
                const double Gap=(Foot.TransformPosition(FTreadPose::Ball())-Actor->Evaluated.Bearing[I]).Size();
                ++Samples;TotalGap+=Gap;MaxGap=FMath::Max(MaxGap,Gap);
            }
        }
        if(Samples&&(Samples%64==0||Source!=Horse.Get()))
            UE_LOG(LogTemp,Display,TEXT("ARENA_TREAD samples=%d mean_cm=%.3f max_cm=%.3f"),
                Samples,TotalGap/Samples,MaxGap);
    }
    if(Source!=Horse.Get()){Samples=0;TotalGap=MaxGap=0;}
#endif
    if(Source==Horse.Get())return;
    if(Horse.IsValid())Rider->RemoveTickPrerequisiteComponent(Horse.Get());
    Horse.Reset();
    Adjustable=false;
    if(!Source||!Source->GetSkeletalMeshAsset())return;
    for(int J=0;J<6;J++){
        int Index=Source->GetBoneIndex(Bones[J]);
        if(Index<0)return;
        Bind[J]=FTransform(Source->GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(Index)).Inverse();
    }
    Front=FRotator(0,Heading,0).Vector();
    Right=FVector::UpVector^Front;
    if(auto* Mounted=Cast<UCastMotion>(Source->GetAnimInstance()))Adjustable=Mounted->RaisedTack;
    Horse=Source;
    Rider->AddTickPrerequisiteComponent(Source);
}

FTreadPose FTreadBinding::Read(USkeletalMeshComponent* Rider)const{
    check(IsInGameThread());
    FTreadPose Result;
    Result.Adjustable=Adjustable;
    auto* Source=Horse.Get();
    if(!Source||!Rider)return Result;
    if(Source->IsRunningParallelEvaluation())Source->HandleExistingParallelEvaluationTask(true,true);
    // Mean skin weights and bearing surface of the steel treads, measured
    // from the rigged GLB. The horse has finished the current pose before
    // the rider's animation proxy snapshots both positions.
    const FTransform Local=Source->GetComponentTransform().GetRelativeTransform(Rider->GetComponentTransform());
    FTransform Skin[6];
    for(int J=0;J<6;J++)Skin[J]=Bind[J]*Source->GetSocketTransform(Bones[J],RTS_Component);
    auto Shift=[&](int Bone,Sand::RiderOffset P){
        const FVector Rest=Front*P.forward+Right*P.right+FVector::UpVector*P.up;
        const FVector Delta=Skin[Bone].TransformPosition(Rest)-Rest;
        return Sand::RiderOffset{float(Delta|Front),float(Delta|Right),float(Delta.Z)};
    };
    // Stable moves the component 72 cm plus the smoothed bounce.
    const float Bob=float(-Local.GetTranslation().Z-Sand::SaddleFit::Origin);
    Result.Support=Sand::SaddleMotion::warHorse(Bob,
        [&](auto P){return Shift(0,P);},[&](auto P){return Shift(1,P);});
    if(!Result.Support.valid())return FTreadPose{};
    for(int I=0;I<2;I++){
        const FVector Rest=Right*(I?-36.91:36.91)+Front*2.43+FVector::UpVector*Sand::SaddleFit::Tread;
        const int Joints[]={0,1,I?4:2,I?5:3};
        constexpr double Weights[]={.456,.5076,.0209,.0155};
        FVector Point(0,0,0);
        for(int K=0;K<4;K++)Point+=Skin[Joints[K]].TransformPosition(Rest)*Weights[K];
        Result.Bearing[I]=Local.TransformPosition(Point)+FVector::UpVector*Sand::SaddleFit::lift(Adjustable);
        if(Result.Bearing[I].ContainsNaN()||Result.Bearing[I].SizeSquared()>10000.)return FTreadPose{};
    }
    Result.Valid=true;
    return Result;
}

struct FCastProxy final : FAnimInstanceProxy {
    TUniquePtr<FGroundPose> Footwork;
    Sand::BodyReaction Body;
    Sand::LandingMotion Landing;
    Sand::LandingPose SupportPose;
    FMeasuredPose Measured;
    Sand::StrideWarp Gait;
    Sand::CrawlArm LowArm;
    Sand::HurtBlend Hurt;
    UAnimSequence* HurtBase=nullptr;
    Sand::SaddleAction Saddle;
    FReinPose Rein;
    FTreadPose Treads;
    Sand::RiderBalance Balance;
    Sand::RiderPose Rider;
    int32 Branch=INDEX_NONE;
    TArray<FTransform> Frozen;
    UAnimSequence* A=nullptr;
    UAnimSequence* B=nullptr;
    UAnimSequence* GuardTake=nullptr;
    Sand::GuardStride ShieldStep;
    float Oath=0,SealHand=0,SealLift=0;
    float TimeA=0,TimeB=0,T=0,Down=0,Brace=0,GuardLift=0,Ready=0,Seat=0,Lean=0,Crawl=0,Drag=0,Tilt=0,Labor=0,Flinch=0,Crowd=0,Beat=0;
    explicit FCastProxy(UAnimInstance* In):FAnimInstanceProxy(In){}
    virtual void PreUpdate(UAnimInstance* In,float Dt) override{
        FAnimInstanceProxy::PreUpdate(In,Dt);
        LowArm={};
        HurtBase=nullptr;
        auto* State=CastChecked<UCastMotion>(In);
        if(State->Branch!=INDEX_NONE){
            Hurt.clear();
            if(Branch!=State->Branch){Branch=State->Branch;Frozen=State->Snapshot;}
            return;
        }
        if(!State->Takes.IsValidIndex(State->Current)){
            A=B=nullptr;Hurt.clear();return;
        }
        Body=State->Body;
        Rein=State->Rein;
        Treads=State->Drive.mounted?State->Stirrups.Read(State->GetSkelMeshComponent()):FTreadPose{};
        Treads.Adjustable=State->Stirrups.Adjustable;
#if !UE_BUILD_SHIPPING
        State->Evaluated=Treads;
#endif
        Rider=State->Drive.evaluate(Balance,Treads.Valid?&Treads.Support:nullptr);
        Oath=State->Oath;SealHand=State->SealHand;SealLift=State->SealLift;
        auto Cue=State->Cue;
        const auto* Skin=State->GetSkelMeshComponent();
        const auto Root=Skin->GetComponentLocation(),Forward=Skin->GetForwardVector();
        Gait.step(State->Ground.Active&&State->Ground.Shuffle&&State->Current<=3&&
            Skin->GetSkeletalMeshAsset()&&Skin->GetSkeletalMeshAsset()->GetRefSkeleton().GetNum()==65,
            {float(Root.X),float(Root.Y),float(Root.Z)}, {float(Forward.X),float(Forward.Y),0},
            Cue,State->Ground.Speed,Dt);
        Measured.Update(Cue,Dt);
        ShieldStep=State->Cue.guard;
        GuardTake=State->Takes.IsValidIndex(ShieldStep.take)?State->Takes[ShieldStep.take].Get():nullptr;
        if(State->Ground.ShowSoles&&!Footwork)Footwork=MakeUnique<FGroundPose>();
        if(Footwork)Footwork->Prepare(State->GetSkelMeshComponent(),State->Ground,Dt);
        A=State->Takes[State->Current];
        B=State->Takes.IsValidIndex(State->Previous)?State->Takes[State->Previous].Get():nullptr;
        TimeA=State->At;TimeB=State->From;T=State->Mix;Down=State->Down;Brace=State->Weight;GuardLift=State->GuardLift;Ready=State->Stride;Seat=State->Seat;Lean=State->Lean;Crawl=State->Crawl;Drag=State->Drag;Tilt=State->Tilt;Labor=State->Labor;Flinch=State->Flinch;Crowd=State->Crowd;Beat=State->Beat;
        if(A&&B&&StandingHit()){
            const float Phase=Sand::cap(TimeA/FMath::Max(.001f,A->GetPlayLength()));
            Hurt.step(Body.reaction,State->Current,State->Previous,TimeB,T,Dt,Phase);
            if(Hurt.leaving&&State->Takes.IsValidIndex(Hurt.base))
                HurtBase=State->Takes[Hurt.base].Get();
            if(Hurt.leaving&&!HurtBase)Hurt.clear();
        }else Hurt.clear();
        if(Gait.live&&Cue.move()){
            if(A)TimeA=Gait.cycle*A->GetPlayLength();
            if(B&&T<1&&State->Previous>=1&&State->Previous<=3)TimeB=Gait.cycle*B->GetPlayLength();
        }
        const float TakeSpan=A?A->GetPlayLength():0.f;
        Saddle.step(Body,Seat,float(Root.Z),Crawl,State->Current,
            TakeSpan>.001f?TimeA/TakeSpan:0.f,Brace,Measured.Recovery());
        SupportPose=Landing.sample(Body,Measured.Recovery());
        const float Free=1-Measured.Recovery();
        Crawl*=Free;Ready*=Free;Down*=Free;
        LowArm=Sand::CrawlArm::sample(Cue,Body.active&&Body.low&&Body.support.grounded&&
            Crawl>.5f&&Seat<=0&&SealHand<=0,Body.shieldArm);
    }
    virtual void PostEvaluate(UAnimInstance* In) override{
        FAnimInstanceProxy::PostEvaluate(In);
        if(Footwork&&Branch==INDEX_NONE){
            Footwork->Finish(In->GetSkelMeshComponent());
            CastChecked<UCastMotion>(In)->GroundResult=Footwork->Result;
#if !UE_BUILD_SHIPPING
            static const bool InspectStride=FParse::Param(FCommandLine::Get(),TEXT("ArenaStrideCheck"));
            if(InspectStride&&Gait.live&&Footwork->Result.Evaluated){
                const auto& Result=Footwork->Result;
                UE_LOG(LogTemp,Display,TEXT("ARENA_STRIDE actor=%u dt=%.4f clip=%d phase=%.4f speed=%.3f hip=%.2f %.2f %.2f left=%.2f %.2f %.2f right=%.2f %.2f %.2f"),
                    uint32(In->GetUniqueID()),Gait.dt,Measured.Active.clip,Gait.cycle,Gait.speed,
                    Gait.filtered.x,Gait.filtered.y,Gait.filtered.z,
                    Result.Load[0],Result.Heel[0].X,Result.Heel[0].Y,Result.Load[1],Result.Heel[1].X,Result.Heel[1].Y);
            }
#endif
        }
    }
    static void Sample(FPoseContext& Pose,UAnimSequence* Seq,float Time){
        Pose.ResetToRefPose();
        FAnimationPoseData Data(Pose);
        Seq->GetAnimationPose(Data,FAnimExtractContext(double(Time),false));
    }
    // Two-link correction on the Portrait24 rig. Work in model space and retain
    // the authored wrist, finger and shoulder motion outside the guard window.
    static void Reach(FPoseContext& Out,int Root,FVector Goal,float Weight,float Side,
                      const Sand::CrawlArm* Stroke=nullptr){
        if(Weight<=.001f || Out.Pose.GetNumBones()!=65)return;
        auto Local=[&](int I)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(I)];};
        FTransform Parent=Local(Root-1)*Local(2)*Local(1)*Local(0);
        FTransform Upper=Local(Root)*Parent, Lower=Local(Root+1)*Upper;
        FVector Shoulder=Upper.GetLocation(),Elbow=Lower.GetLocation();
        FVector Wrist=(Local(Root+2)*Lower).GetLocation();
        FVector Target=FMath::Lerp(Wrist,Goal,double(Weight));
        double A=(Elbow-Shoulder).Size(),B=(Wrist-Elbow).Size();
        if(A<1||B<1)return;
        FVector Bend,End;
        if(Stroke){
            Sand::V Joint,Grip;
            if(!Stroke->solve({float(Shoulder.X),float(Shoulder.Y),float(Shoulder.Z)},
                              float(A),float(B),Joint,Grip))return;
            Bend=FVector(Joint.x,Joint.y,Joint.z);
            End=FVector(Grip.x,Grip.y,Grip.z);
        }else{
            double D=FMath::Clamp((Target-Shoulder).Size(),FMath::Abs(A-B)+.1,A+B-.15);
            FVector Along=(Target-Shoulder).GetSafeNormal();
            double X=(D*D+A*A-B*B)/(2*D);
            FVector Pole=FVector::VectorPlaneProject(FVector(-.25,Side*.74,-1),Along).GetSafeNormal();
            Bend=Shoulder+Along*X+Pole*FMath::Sqrt(FMath::Max(0.,A*A-X*X));
            End=Shoulder+Along*D;
        }
        auto Align=[](FTransform& Bone,FVector From,FVector To){
            Bone.SetRotation((FQuat::FindBetweenNormals(From.GetSafeNormal(),To.GetSafeNormal())*Bone.GetRotation()).GetNormalized());
        };
        Align(Upper,Elbow-Shoulder,Bend-Shoulder);
        Local(Root).SetRotation(Upper.GetRelativeTransform(Parent).GetRotation());
        Lower=Local(Root+1)*Upper;
        FVector Previous=(Local(Root+2)*Lower).GetLocation();
        Align(Lower,Previous-Lower.GetLocation(),End-Lower.GetLocation());
        Local(Root+1).SetRotation(Lower.GetRelativeTransform(Upper).GetRotation());
    }
    // Preserve the captured wrist/sole orientation in component space.
    // Use the lengths of the animated rig for both segments.
    static bool RecoilChain(FPoseContext& Out,int N,const FTransform& Before,
                            const FTransform& After,int Side,const Sand::HitMotion::Hand* Hand,
                            float KneeBias=0){
        auto Local=[&](int Id)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(Id)];};
        auto Point=[](FVector P){return Sand::V{float(P.X),float(P.Y),float(P.Z)};};
        auto Vector=[](Sand::V P){return FVector(P.x,P.y,P.z);};
        const FTransform Original=Local(N)*Before,Mid=Local(N+1)*Original,Tip=Local(N+2)*Mid;
        FTransform Upper=Local(N)*After;
        const auto End=Point(Tip.GetLocation());
        const auto Shift=Hand?Sand::HitLimb::handOffset(*Hand,Side,End):Sand::V{};
        if(Hand&&Shift.len()<.001f)return false;
        const float Sign=Side?1.f:-1.f;
        const Sand::V Pole=Hand?Sand::V{-.25f,Sign*.74f,-1}:Sand::V{1,Sign*.10f,0};
        Sand::HitLimb Fit;
        if(!Fit.solve(Point(Original.GetLocation()),Point(Mid.GetLocation()),End,
                      Point(Upper.GetLocation()),End+Shift,Pole,KneeBias))return false;
        auto Align=[](FTransform& Bone,FVector From,FVector To){
            const auto Delta=FQuat::FindBetweenNormals(From.GetSafeNormal(),To.GetSafeNormal());
            Bone.SetRotation((Delta*Bone.GetRotation()).GetNormalized());
        };
        Align(Upper,(Local(N+1)*Upper).GetLocation()-Upper.GetLocation(),
              Vector(Fit.joint)-Upper.GetLocation());
        FTransform Lower=Local(N+1)*Upper;
        Align(Lower,(Local(N+2)*Lower).GetLocation()-Lower.GetLocation(),
              Vector(Fit.end)-Lower.GetLocation());
        Local(N).SetRotation(Upper.GetRelativeTransform(After).GetRotation().GetNormalized());
        Local(N+1).SetRotation(Lower.GetRelativeTransform(Upper).GetRotation().GetNormalized());
        Local(N+2).SetRotation(Tip.GetRelativeTransform(Lower).GetRotation().GetNormalized());
        return true;
    }
    bool StandingHit()const{
        return Body.active&&Body.reaction.active&&!Body.low&&!Body.oneLeg&&
               Seat<=0&&Crawl<=0&&Crowd<=0&&Oath<=0&&SealHand<=0;
    }
    bool CanDip()const{
        const auto& Feet=Body.support.usable;
        return StandingHit()&&Body.reaction.sink>.001f&&Feet[0].knee&&Feet[1].knee&&
               Feet[0].sole&&Feet[1].sole;
    }
    void Recoil(FPoseContext& Out)const{
        if(!StandingHit())return;
        const auto& Hit=Body.reaction;
        auto Local=[&](int Id)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(Id)];};
        if(CanDip()){
            const FTransform Before=Local(1)*Local(0);
            FTransform After=Before;
            After.AddToTranslation(FVector(0,Hit.shift,-Hit.sink));
            After.SetRotation((FQuat(FVector::ForwardVector,Hit.hipRoll)*Before.GetRotation()).GetNormalized());
            // Commit the pelvis only if both legs have a usable bend plane.
            const FTransform Save[]={Local(9),Local(10),Local(11)};
            if(RecoilChain(Out,9,Before,After,1,nullptr,.35f*Body.buckle[1])){
                if(RecoilChain(Out,16,Before,After,0,nullptr,.35f*Body.buckle[0]))
                    Local(1)=After.GetRelativeTransform(Local(0));
                else for(int K=0;K<3;++K)Local(9+K)=Save[K];
            }
        }
        if(Hit.arm&&(Hit.side==0||Hit.side==1)){
            const int I=Hit.side;
            if((!I&&!Body.shieldArm)||SupportPose.side[I].reach>.001f)return;
            const int N=I?6:13;
            const FTransform Parent=Local(N-1)*Local(2)*Local(1)*Local(0);
            RecoilChain(Out,N,Parent,Parent,I,&Hit.hand[I]);
        }
    }
    // Keep the bend plane of the authored mounted pose. This solve is for
    // the bearing bar only. GroundPose handles the sand after dismounting.
    static void OnTread(FPoseContext& Out,int N,const FTransform& Stirrup){
        auto Local=[&](int I)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(I)];};
        const FTransform Parent=Local(1)*Local(0);
        FTransform Upper=Local(N)*Parent;
        FTransform Lower=Local(N+1)*Upper;
        const FTransform Ankle=Local(N+2)*Lower;
        FVector Hip=Upper.GetLocation(),Knee=Lower.GetLocation(),Foot=Ankle.GetLocation();
        const FVector Goal=Stirrup.GetLocation();
        double A=(Knee-Hip).Size(),B=(Foot-Knee).Size();
        if(A<2||B<2)return;
        const FVector Line=(Goal-Hip).GetSafeNormal();
        double D=FMath::Clamp((Goal-Hip).Size(),FMath::Abs(A-B)+.1,A+B-.05);
        double X=(D*D+A*A-B*B)/(2*D);
        FVector Pole=FVector::VectorPlaneProject(Knee-Hip,(Foot-Hip).GetSafeNormal());
        if(Pole.SizeSquared()<1.)Pole=Parent.GetUnitAxis(EAxis::X);
        Pole=FVector::VectorPlaneProject(Pole,Line).GetSafeNormal();
        if(Pole.IsNearlyZero())return;
        FVector Bend=Hip+Line*X+Pole*FMath::Sqrt(FMath::Max(0.,A*A-X*X));
        Upper.SetRotation((FQuat::FindBetweenNormals((Knee-Hip).GetSafeNormal(),(Bend-Hip).GetSafeNormal())*Upper.GetRotation()).GetNormalized());
        Local(N).SetRotation(Upper.GetRelativeTransform(Parent).GetRotation());
        Lower=Local(N+1)*Upper;
        FVector Source=(Local(N+2)*Lower).GetLocation()-Lower.GetLocation();
        FVector Dest=Hip+Line*D-Lower.GetLocation();
        Lower.SetRotation((FQuat::FindBetweenNormals(Source.GetSafeNormal(),Dest.GetSafeNormal())*Lower.GetRotation()).GetNormalized());
        Local(N+1).SetRotation(Lower.GetRelativeTransform(Upper).GetRotation());
        Local(N+2).SetRotation(Stirrup.GetRelativeTransform(Lower).GetRotation().GetNormalized());
    }
    // Apply stride warping before the regular GroundPose pass. It still owns
    // gravel height, leather deformation, balance, and the final socket samples.
    void WarpStride(FCompactPose& Bones){
        if(!Gait.live||!Footwork||!Footwork->Bound||Bones.GetNumBones()!=65)return;
        using Index=FCompactPoseBoneIndex;
        const FTransform& World=Footwork->World;
        const FTransform Hips=Bones[Index(1)]*Bones[Index(0)];
        const auto Local=Hips.GetLocation();
        const auto P=Gait.pelvis({float(Local.X),float(Local.Y),float(Local.Z)});
        FTransform Shifted=Hips;
        Shifted.SetLocation(FVector(P.x,P.y,P.z));
        Bones[Index(1)]=Shifted.GetRelativeTransform(Bones[Index(0)]);
        for(int I=0;I<2;I++){
            const Index Upper(I?9:16),Lower(I?10:17),End(I?11:18);
            FTransform Thigh=Bones[Upper]*Hips,Knee=Bones[Lower]*Thigh,Foot=Bones[End]*Knee;
            const auto& Leg=Footwork->Legs[I];
            const FTransform Base=Leg.Offset*Foot*World;
            const FVector Origin=Base.GetLocation(),Toe=Base.GetUnitAxis(EAxis::X);
            const float Gap=float(Origin.Z-World.GetLocation().Z+FMath::Min(-2.*Toe.Z,11.*Toe.Z))-
                Footwork->Frame.Stones.height(float(Origin.X),float(Origin.Y));
            const auto D=Gait.correction(I,{float(Origin.X),float(Origin.Y),float(Origin.Z)},Gap);
            const FVector Wanted=Foot.GetLocation()+World.InverseTransformVectorNoScale(FVector(D.x,D.y,0));
            const FQuat Rotation=Foot.GetRotation();
            const FVector Line=(Foot.GetLocation()-Thigh.GetLocation()).GetSafeNormal();
            FVector Pole=FVector::VectorPlaneProject(Knee.GetLocation()-Thigh.GetLocation(),Line);
            if(Pole.SizeSquared()<1.)Pole=Footwork->Facing.GetForwardVector();
            const FVector Shift=Shifted.GetLocation()-Hips.GetLocation();
            Thigh.AddToTranslation(Shift);Knee.AddToTranslation(Shift);Foot.AddToTranslation(Shift);
            const FVector Span=Wanted-Thigh.GetLocation();
            const double Length=(Thigh.GetLocation()-Knee.GetLocation()).Size()+
                (Knee.GetLocation()-Foot.GetLocation()).Size();
            if(Length<1.)continue;
            const auto Aim=Sand::StrideWarp::reach({float(Span.X),float(Span.Y),float(Span.Z)},float(Length-.12));
            const FVector Goal=Thigh.GetLocation()+FVector(Aim.x,Aim.y,Aim.z);
            const FVector Bend=Knee.GetLocation()+Pole.GetSafeNormal()*45.;
            AnimationCore::SolveTwoBoneIK(Thigh,Knee,Foot,Bend,Goal,false,1.,1.);
            Foot.SetRotation(Rotation);
            Bones[Upper]=Thigh.GetRelativeTransform(Shifted);
            Bones[Lower]=Knee.GetRelativeTransform(Thigh);
            Bones[End]=Foot.GetRelativeTransform(Knee);
        }
    }
    // GroundPose suspends planting while knocked down. Correct only an
    // intruding sole on the way down and up. Preserve ankle rotation and
    // segment lengths, and leave the other leg and hip in the captured pose.
    void LandBoots(FCompactPose& Bones){
        if(!Saddle.landing()||!Footwork||!Footwork->Bound||Bones.GetNumBones()!=65)return;
        using Index=FCompactPoseBoneIndex;
        const auto& World=Footwork->World;
        const FTransform Hips=Bones[Index(1)]*Bones[Index(0)];
        for(int I=0;I<2;++I){
            if(!Body.support.usable[I].sole||!Body.support.usable[I].knee)continue;
            const Index Upper(I?9:16),Lower(I?10:17),End(I?11:18);
            FTransform Thigh=Bones[Upper]*Hips,Knee=Bones[Lower]*Thigh,Foot=Bones[End]*Knee;
            const FTransform Base=Footwork->Legs[I].Offset*Foot*World;
            const float Raise=Sand::SaddleAction::bootLift(float(Base.GetLocation().Z),
                float(Base.GetUnitAxis(EAxis::X).Z),float(Base.GetUnitAxis(EAxis::Y).Z),
                float(Base.GetUnitAxis(EAxis::Z).Z),I?1.f:-1.f);
            if(Raise<=.01f)continue;
            const auto Angle=Foot.GetRotation();
            const FVector Root=Thigh.GetLocation(),From=Foot.GetLocation()-Root;
            const double Range=(Knee.GetLocation()-Root).Size()+(Foot.GetLocation()-Knee.GetLocation()).Size()-.05;
            if(Range<1)continue;
            const FVector Want=From+World.InverseTransformVectorNoScale(FVector(0,0,Raise));
            const double Dz=FMath::Clamp(Want.Z,-Range,Range);
            const double Flat=FMath::Min(Want.Size2D(),FMath::Sqrt(FMath::Max(0.,Range*Range-Dz*Dz)));
            const FVector Goal=Root+Want.GetSafeNormal2D()*Flat+FVector(0,0,Dz);
            FVector Pole=FVector::VectorPlaneProject(Knee.GetLocation()-Root,From.GetSafeNormal());
            if(Pole.SizeSquared()<.01)Pole=FVector::UpVector;
            const FVector Bend=Knee.GetLocation()+Pole.GetSafeNormal()*45.;
            AnimationCore::SolveTwoBoneIK(Thigh,Knee,Foot,Bend,Goal,false,1.,1.);
            Foot.SetRotation(Angle);
            Bones[Upper]=Thigh.GetRelativeTransform(Hips);
            Bones[Lower]=Knee.GetRelativeTransform(Thigh);
            Bones[End]=Foot.GetRelativeTransform(Knee);
        }
    }
    void LandShield(FCompactPose& Bones)const{
        if(!Saddle.landing()||Bones.GetNumBones()!=65||Seat>0||Brace>.001f||SealHand>0)return;
        auto Local=[&](int I)->FTransform&{return Bones[FCompactPoseBoneIndex(I)];};
        auto Point=[](FVector P){return Sand::V{float(P.X),float(P.Y),float(P.Z)};};
        const FTransform Hip=Local(1)*Local(0),Chest=Local(2)*Hip,Parent=Local(12)*Chest;
        const FTransform Knee=Local(17)*Local(16)*Hip,Boot=Local(18)*Knee;
        FTransform Upper=Local(13)*Parent,Lower=Local(14)*Upper,Hand=Local(15)*Lower;
        const auto Palm=Sand::CourtAct::palm(true)*100;
        const auto Grip=Hand.TransformPosition(FVector(Palm.x,Palm.y,Palm.z));
        Sand::SaddleAction::Lift Fit;
        if(!Saddle.shield(Body,Measured.Recovery(),Point(Upper.GetLocation()),Point(Lower.GetLocation()),
            Point(Hand.GetLocation()),Point(Grip),Point(Hip.GetLocation()),Point(Chest.GetLocation()),
            Point(Knee.GetLocation()),Point(Boot.GetLocation()),Fit))return;
        const auto Angle=Hand.GetRotation();
        const FVector Bend(Fit.bend.x,Fit.bend.y,Fit.bend.z),Goal(Fit.wrist.x,Fit.wrist.y,Fit.wrist.z);
        AnimationCore::SolveTwoBoneIK(Upper,Lower,Hand,Bend,Goal,false,1.,1.);
        Hand.SetRotation(Angle);
        Local(13)=Upper.GetRelativeTransform(Parent);
        Local(14)=Lower.GetRelativeTransform(Upper);
        Local(15)=Hand.GetRelativeTransform(Lower);
    }
    virtual bool Evaluate(FPoseContext& Out) override{
        if(Branch!=INDEX_NONE){
            Out.ResetToRefPose();
            if(Frozen.Num()!=Out.Pose.GetNumBones()||!Frozen.IsValidIndex(Branch))return true;
            // The same skin weights close around the branch pivot on the two
            // complementary meshes. Keep ancestor transforms at the pivot.
            for(FCompactPoseBoneIndex Bone:Out.Pose.ForEachBoneIndex())Out.Pose[Bone]=Frozen[Bone.GetInt()];
            Out.Pose[FCompactPoseBoneIndex(0)]=FTransform(FQuat::Identity,FVector::ZeroVector,FVector(.0001));
            Out.Pose[FCompactPoseBoneIndex(1)]=FTransform::Identity;
            if(Branch==11||Branch==18){
                Out.Pose[FCompactPoseBoneIndex(Branch-1)]=FTransform::Identity;
                Out.Pose[FCompactPoseBoneIndex(Branch-2)]=FTransform::Identity;
            }
            if(Branch==4||Branch==13){
                Out.Pose[FCompactPoseBoneIndex(2)]=FTransform::Identity;
                Out.Pose[FCompactPoseBoneIndex(Branch==4?3:12)]=FTransform::Identity;
            }
            Out.Pose[FCompactPoseBoneIndex(Branch)]=FTransform(FQuat::Identity,FVector::ZeroVector,FVector(10000));
            return true;
        }
        if(!A){Out.ResetToRefPose();return true;}
        Sample(Out,A,TimeA);
        const bool Weighted=Out.Pose.GetNumBones()==65&&Hurt.entering;
        if(B && (T<.999f||Weighted)){
            FPoseContext Old(Out); Sample(Old,B,TimeB);
            if(HurtBase&&Hurt.leaving&&Out.Pose.GetNumBones()==65){
                FPoseContext Prior(Out);Sample(Prior,HurtBase,Hurt.at);
                for(int Id=1;Id<=18;++Id){
                    const FCompactPoseBoneIndex Bone(Id);
                    FTransform Held;
                    Held.Blend(Prior.Pose[Bone],Old.Pose[Bone],Hurt.weight(Id));
                    Old.Pose[Bone]=Held;
                }
            }
            for(FCompactPoseBoneIndex Bone:Out.Pose.ForEachBoneIndex()){
                FTransform Tmp;
                const float Alpha=Weighted?T*Hurt.weight(Bone.GetInt()):T;
                Tmp.Blend(Old.Pose[Bone],Out.Pose[Bone],Alpha);
                Out.Pose[Bone]=Tmp;
            }
        }
        Measured.Apply(Out.Pose);
        // Restore the authored shield stance above the moving pelvis after
        // the gait capture. The hand target and hit response still run last.
        if(GuardTake&&ShieldStep.weight>0&&Out.Pose.GetNumBones()==65&&
           (A!=GuardTake||T<.999f||Measured.Alpha>.001f)){
            FPoseContext GuardPose(Out);
            Sample(GuardPose,GuardTake,ShieldStep.at);
            const auto& Bones=Out.Pose.GetBoneContainer();
            const auto Parent=[&](int Id){
                return Bones.GetParentBoneIndex(FCompactPoseBoneIndex(Id)).GetInt();
            };
            for(FCompactPoseBoneIndex Id:Out.Pose.ForEachBoneIndex()){
                if(!Sand::GuardStride::upper(Id.GetInt(),Parent))continue;
                FTransform Joint;
                Joint.Blend(Out.Pose[Id],GuardPose.Pose[Id],ShieldStep.weight);
                Out.Pose[Id]=Joint;
            }
        }
        // Only the horse sets neck indices. The proxy has its own copy,
        // so evaluation on animation threads never reads the live component.
        if(Rein.Tension>.0001f){
            const auto& Bones=Out.Pose.GetBoneContainer();
            for(int i=0;i<3;i++){
                if(Rein.Neck[i]==INDEX_NONE)continue;
                auto Joint=Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Rein.Neck[i]));
                if(Joint.GetInt()==INDEX_NONE)continue;
                FQuat Basis=FQuat::Identity;
                for(auto P=Bones.GetParentBoneIndex(Joint);P.GetInt()!=INDEX_NONE;P=Bones.GetParentBoneIndex(P))
                    Basis=Out.Pose[P].GetRotation()*Basis;
                // Distribute flexion from the withers toward the poll.
                const double Weight=Rein.Tension*(i==0?.26:i==1?.39:.35);
                FQuat Bend=FQuat(FVector::UpVector,-.51*Weight)*FQuat(Rein.LiftAxis,.146*Weight);
                auto& LocalJoint=Out.Pose[Joint];
                LocalJoint.SetRotation((Basis.Inverse()*Bend*Basis*LocalJoint.GetRotation()).GetNormalized());
            }
        }
        if(Ready>.001f){
            FVector WeaponGoal(31,36,103),ShieldGoal(36,-31,116);
            if(!Body.low&&!Body.oneLeg&&Seat<=0&&Crowd<=0&&Oath<=0&&SealHand<=0&&Brace<=.001f){
                const auto& H=Measured.Hips;
                const auto Offset=[&](bool Left){
                    const auto D=Measured.Active.carry(Left,Measured.Alpha,float(H.X),float(H.Y),float(H.Z));
                    return FVector(D.x,D.y,D.z);
                };
                WeaponGoal+=Offset(false);ShieldGoal+=Offset(true);
            }
            if(!Body.low)Reach(Out,6,WeaponGoal,Ready,1);
            if(!Body.low&&(!Body.active||Body.shieldArm))Reach(Out,13,ShieldGoal,Ready,-1);
        }
        if((!Body.active||Body.shieldArm)&&SupportPose.side[0].reach<=.001f)
            Reach(Out,13,FVector(46,-10,135+GuardLift),Brace,-1);
        if((Labor>0||Flinch>0) && Out.Pose.GetNumBones()==65){
            auto& Chest=Out.Pose[FCompactPoseBoneIndex(2)];
            auto& Neck=Out.Pose[FCompactPoseBoneIndex(3)];
            Chest.SetRotation(FQuat(FVector::RightVector,Labor*(.12+.052*Drag))*Chest.GetRotation());
            Neck.SetRotation(FQuat(FVector::ForwardVector,.19*Flinch*Drag)*Neck.GetRotation());
        }
        // A short additive bow and a socket-space IK target for the signet.
        // The underlying spine, wrist rotation and fingers retain the team's idle take.
        if(Oath>0 && Out.Pose.GetNumBones()==65){
            for(int Id:{2,3}){
                auto& Bone=Out.Pose[FCompactPoseBoneIndex(Id)];
                Bone.SetRotation((FQuat(FVector::RightVector,(Id==2?.23:.21)*Oath)*Bone.GetRotation()).GetNormalized());
            }
            if(SealHand<=0)Reach(Out,6,FVector(23,4,121),Oath,1);
        }
        if(Crowd>0 && Out.Pose.GetNumBones()==65){
            float Clap=FMath::Abs(FMath::Sin(Beat*5.3f));
            float Lift=FMath::Max(Lean,.23f+.22f*FMath::Sin(Beat*1.4f));
            // Use procedural reaches only in the remaining gesture envelope.
            const float Gesture=FMath::Max(Lift,Labor)*Measured.Active.freeHands(Measured.Alpha);
            float Height=99+Lift*(80+14*Drag)+Labor*(16+12*Drag);
            float Gap=5+Clap*(19+Lean*17);
            Reach(Out,6,FVector(44+11*Labor*Drag,Gap,Height),Gesture,1);
            Reach(Out,13,FVector(43,-Gap,Height-28*Labor),Gesture,-1);
        }
        if(Crawl>0 && Out.Pose.GetNumBones()==65){
            auto& Hips=Out.Pose[FCompactPoseBoneIndex(1)];
            const FVector SupportCentre(0,SupportPose.shift,20.+SupportPose.lift);
            Hips.SetTranslation(FMath::Lerp(Hips.GetTranslation(),SupportCentre,double(Crawl)));
            Hips.SetRotation(FQuat(FVector(-FMath::Sin(Tilt),FMath::Cos(Tilt),0),1.32*Crawl)*Hips.GetRotation());
            auto Curl=[&](int Id,double Angle){
                auto& B=Out.Pose[FCompactPoseBoneIndex(Id)];
                B.SetRotation(FQuat(FVector::RightVector,Angle*Crawl)*B.GetRotation());
            };
            Curl(2,-.24);Curl(3,-.78);
            for(int I=0;I<2;++I){
                const int Thigh=I?9:16;
                const auto& Leg=SupportPose.side[I];
                if(!Body.support.usable[I].knee)continue;
                Curl(Thigh,Leg.thigh);Curl(Thigh+1,Leg.knee);
                if(Body.support.usable[I].sole)Curl(Thigh+2,Leg.ankle);
            }
        }
        if(Seat>0 && Out.Pose.GetNumBones()==65){
            auto& Hips=Out.Pose[FCompactPoseBoneIndex(1)];
            // Compose the pelvis and upper spine separately. The desired foot
            // location stays relative to the saddle, never the displaced hips.
            auto Offset=[](const Sand::RiderTarget& P){return FVector(P.forward,P.right,P.up);};
            auto TiltBy=[](const Sand::RiderTarget& P){
                return FQuat(FVector::ForwardVector,-P.bank)*FQuat(FVector::RightVector,P.pitch);
            };
            using Fit=Sand::SaddleFit;
            const FTransform SeatBase(FQuat::Identity,FVector(0,0,Fit::hip(Treads.Adjustable)));
            Hips.SetTranslation(SeatBase.GetTranslation()+Offset(Rider.pelvis));
            Hips.SetRotation(TiltBy(Rider.pelvis).GetNormalized());
            auto& Spine=Out.Pose[FCompactPoseBoneIndex(2)];
            const FQuat UpperTilt=FQuat(FVector::ForwardVector,-Treads.Support.bank)*
                FQuat(FVector::RightVector,Treads.Support.pitch*.64)*TiltBy(Rider.back)*FQuat(FVector::RightVector,.11);
            Spine.SetRotation((Hips.GetRotation().Inverse()*UpperTilt*Spine.GetRotation()).GetNormalized());
            for(int N:{9,16}){
                double Sign=N==9?1:-1;
                auto& Leg=Out.Pose[FCompactPoseBoneIndex(N)];
                auto& Knee=Out.Pose[FCompactPoseBoneIndex(N+1)];
                auto& Foot=Out.Pose[FCompactPoseBoneIndex(N+2)];
                FQuat Thigh=FQuat(FVector::ForwardVector,.84*Sign)*FQuat(FVector::RightVector,-.71);
                Leg.SetRotation(FQuat::Slerp(Leg.GetRotation(),Thigh,Seat));
                Knee.SetRotation(FQuat::Slerp(Knee.GetRotation(),Thigh.Inverse()*FQuat(FVector::RightVector,.44),Seat));
                Foot.SetRotation(FQuat::Slerp(Foot.GetRotation(),FQuat(FVector::RightVector,-.36),Seat));
                const auto& Goal=N==9?Rider.rightFoot:Rider.leftFoot;
                FTransform Stirrup=Foot*Knee*Leg*SeatBase;
                Stirrup.AddToTranslation(Offset(Goal));
                Stirrup.SetRotation((TiltBy(Goal)*Stirrup.GetRotation()).GetNormalized());
                Stirrup=Stirrup*Out.Pose[FCompactPoseBoneIndex(0)];
                if(Treads.Valid||Rider.contactWeight>0){
                    // The toe rests on the load-bearing bar. Retain the
                    // rider's ankle roll and pitch around this contact.
                    const FQuat Angle=FQuat(FVector::UpVector,.076*Sign)
                        *FQuat(FVector::RightVector,Fit::pitch(Treads.Adjustable))
                        *TiltBy(Goal);
                    const auto& Rest=N==9?Sand::SaddleMotion::rightRest:Sand::SaddleMotion::leftRest;
                    const FVector Held=FVector(Rest.forward,Rest.right,Fit::Tread-Fit::Origin+Fit::lift(Treads.Adjustable))+Offset(Goal);
                    const FVector Sole=Treads.Valid?Treads.Bearing[N==9?0:1]:Held;
                    const FTransform Target(Angle.GetNormalized(),Sole-Angle.RotateVector(FTreadPose::Ball()));
                    Stirrup.BlendWith(Target,Rider.contactWeight);
                }
                OnTread(Out,N,Stirrup);
            }
        }
        if(Down>0 && Out.Pose.GetNumBones()==65){
            // Share the same depth with the pre-existing symmetric limp.
            const float Dip=CanDip()?FMath::Max(0.f,Down-Body.reaction.sink/23):Down;
            Out.Pose[FCompactPoseBoneIndex(1)].AddToTranslation(FVector(0,0,-Dip*23));
            for(int N:{9,16}){
                if(Body.active&&!Body.support.usable[N==9?1:0].knee)continue;
                auto& Thigh=Out.Pose[FCompactPoseBoneIndex(N)];
                auto& Calf=Out.Pose[FCompactPoseBoneIndex(N+1)];
                Thigh.SetRotation(FQuat(FVector::RightVector,-.74*Dip)*Thigh.GetRotation());
                Calf.SetRotation(FQuat(FVector::RightVector,1.44*Dip)*Calf.GetRotation());
            }
        }
        if(Body.active&&Out.Pose.GetNumBones()==65){
            auto Twist=[&](int I,FVector Axis,float Angle){
                auto& Part=Out.Pose[FCompactPoseBoneIndex(I)];
                Part.SetRotation((FQuat(Axis,Angle)*Part.GetRotation()).GetNormalized());
            };
            auto& Hip=Out.Pose[FCompactPoseBoneIndex(1)];
            Hip.AddToTranslation(FVector(0,Body.oneLeg?6.:0.,(Body.hop*12-Body.drop)*(1-Crawl)*(1-Seat)));
            Twist(2,FVector::RightVector,Body.chestPitch);
            Twist(2,FVector::ForwardVector,Body.chestRoll+Body.shake);
            Twist(2,FVector::UpVector,Body.turn);
            Twist(3,FVector::RightVector,Body.head-Body.chestPitch*.37f);
            Twist(6,FVector::ForwardVector,-2*Body.shake);
            Twist(3,FVector::UpVector,.62f*Body.lookYaw);
            Twist(3,FVector::RightVector,.55f*Body.lookPitch);
            Twist(4,FVector::UpVector,.38f*Body.lookYaw);
            Twist(4,FVector::RightVector,.45f*Body.lookPitch);
            if(Body.release>.001f){
                Reach(Out,13,FVector(9+9*Body.sway,-41-5*Body.sway,79+3*Body.sway),Body.release*Hurt.lower,-1);
                Twist(15,FVector::ForwardVector,.24f*Body.release);
            }
            if(Body.oneLeg){
                Twist(9,FVector::RightVector,-.38f+.26f*Body.hop);
                Twist(10,FVector::RightVector,.77f-.53f*Body.hop);
                Twist(11,FVector::RightVector,-.39f+.27f*Body.hop);
                Twist(6,FVector::ForwardVector,.64f-.22f*Body.hop);
            }
            if(Saddle.strike>.001f){
                // The existing take supplies the wind-up. Extend outside the
                // mane, with the shield arm still beside the other rein.
                Twist(2,FVector::RightVector,.16f*Saddle.strike);
                Twist(2,FVector::ForwardVector,-.12f*Saddle.strike);
                Twist(3,FVector::RightVector,.075f*Saddle.strike);
                Reach(Out,6,FVector(98,41,123),.94f*Saddle.strike,1);
                if(Body.shieldArm)Reach(Out,13,FVector(39,-39,121),.57f*Saddle.strike,-1);
            }
            if(Saddle.landing()&&!Body.support.grounded){
                Twist(2,FVector::UpVector,.28f*Saddle.twist);
                Twist(3,FVector::RightVector,.19f*FMath::Abs(Saddle.twist));
                Twist(2,FVector::ForwardVector,-.23f*Saddle.twist);
                for(int I=0;I<2;++I){
                    const auto& Limb=Body.support.usable[I];
                    const int Leg=I?9:16;
                    const double Side=I?1.:-1.;
                    if(Limb.knee&&Saddle.peel>.001f){
                        // Release the stirrups over the first part of the
                        // existing fall instead of snapping both legs closed.
                        const auto PoseLeg=[&](int Id,FQuat Target){
                            auto& Joint=Out.Pose[FCompactPoseBoneIndex(Id)];
                            Joint.SetRotation(FQuat::Slerp(Joint.GetRotation(),Target,double(Saddle.peel)).GetNormalized());
                        };
                        const FQuat Mounted=FQuat(FVector::ForwardVector,.84*Side)*FQuat(FVector::RightVector,-.71);
                        PoseLeg(Leg,Mounted);
                        PoseLeg(Leg+1,Mounted.Inverse()*FQuat(FVector::RightVector,.44));
                        if(Limb.sole)PoseLeg(Leg+2,FQuat(FVector::RightVector,-.36));
                    }
                    if(Limb.knee){
                        const float Load=Saddle.fold[I]*(1-.66f*Saddle.peel);
                        Twist(Leg,FVector::RightVector,-.69f*Load);
                        Twist(Leg+1,FVector::RightVector,1.06f*Load);
                        if(Limb.sole)Twist(Leg+2,FVector::RightVector,-.27f*Load);
                    }
                    if(Saddle.reach[I]>.001f){
                        const FVector Goal=I?FVector(23,59,103):FVector(18,-53,123);
                        Reach(Out,I?6:13,Goal,Saddle.reach[I],I?1:-1);
                    }
                }
            }
            // One target per available arm, after torso and pelvis adjustments.
            for(int I=0;I<2;++I){
                if(I==1&&LowArm.active){
                    const auto& P=LowArm.goal;
                    Reach(Out,6,FVector(P.x,P.y,P.z),1,1,&LowArm);
                    continue;
                }
                const auto& Arm=SupportPose.side[I];
                if(Arm.reach<=.001f)continue;
                Reach(Out,I?6:13,FVector(Arm.wrist.x,Arm.wrist.y,Arm.wrist.z),Arm.reach,I?1:-1);
            }
            Recoil(Out);
        }
        WarpStride(Out.Pose);
        if(Footwork)Footwork->Apply(Out.Pose);
        LandBoots(Out.Pose);
        LandShield(Out.Pose);
        if(SealHand>0&&Out.Pose.GetNumBones()==65){
            // ClaspR closes around local +X. Constrain the centre of that
            // grasp to the stamp, then express its rotation in forearm space.
            const FQuat Grip(FVector::RightVector,-UE_DOUBLE_PI*.5);
            const FVector Palm(1.3,-4.4,-7.3);
            const FVector Goal(42.3,9.1,103.69+SealLift);
            Reach(Out,6,Goal-Grip.RotateVector(Palm),SealHand,1);
            auto Bone=[&](int I)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(I)];};
            const auto Arm=Bone(7)*Bone(6)*Bone(5)*Bone(2)*Bone(1)*Bone(0);
            Bone(8).SetRotation(FQuat::Slerp(Bone(8).GetRotation(),Arm.GetRotation().Inverse()*Grip,
                double(SealHand)).GetNormalized());
        }
        return true;
    }
};
FAnimInstanceProxy* UCastMotion::CreateAnimInstanceProxy(){return new FCastProxy(this);}
void UCastMotion::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy){delete static_cast<FCastProxy*>(Proxy);}
#endif
