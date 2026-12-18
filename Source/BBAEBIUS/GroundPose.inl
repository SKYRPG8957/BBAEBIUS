#include "CombatStep.h"
#include "Duel.h"
#include "Footing.h"

// Component axes are forward, right, up. Actor travel is measured in cm
// between Prepare calls. The authoritative post-sweep speed remains in m/s.
struct FSlideMotion {
    struct Leg {
        double x=0,y=0,poleX=0,poleY=0,yaw=0,toes=0;
        float load=0;
    };
    float age=0,lag=0,peak=0,angle=0,blend=0,carry=0,brake=0;
    bool right=false;
    void step(const Sand::CombatStep::Pose& pose,bool allowed,float speed,double dx,double dy,float dt){
        using namespace Sand::Footing;
        if(dt==0&&allowed&&pose.slide>0&&right==pose.right)return;
        if(!allowed||!(pose.slide>0&&pose.slide<=1&&dt>0&&dt<=.12f&&speed>=0&&speed<=10.5f)||
           !(dx*dx+dy*dy<130.*130.)){*this={};return;}
        if(age==0||right!=pose.right){
            *this={};right=pose.right;lag=speed;peak=std::fmax(4.2f,speed);
        }
        // Preserve the last valid direction when the sweep hits a wall.
        // A side skid must not turn the knees through the back of the hips.
        if(speed>.12f&&dx*dx+dy*dy>.0025){
            const float yaw=clamp(float(std::atan2(dy,std::fmax(.1,dx))),-.59f,.59f);
            angle=age>0?follow(angle,yaw,24.f,dt):yaw;
        }
        age+=dt;
        peak=std::fmax(peak,speed);
        lag=follow(lag,speed,15.f,dt);
        carry=clamp(.62f*lag/peak+.38f*lag/6.4f);
        // For a constant deceleration, the filtered velocity trails the
        // actual velocity by a * dt / (exp(15 dt) - 1). Undo that lag
        // before comparing to ActionTravel's dry-sand brake of 11.4 m/s².
        const float slowing=(lag-speed)*std::expm1(15.f*dt)/dt;
        brake=follow(brake,clamp(slowing/11.4f),21.f,dt);
        blend=std::fmin(pose.slide,smooth(age/.145f));
    }
    double side()const{return right?1.:-1.;}
    double forward()const{return blend*(3.+7.5*carry+1.*brake);}
    double shift()const{return -side()*blend*(1.+2.*carry);}
    double rise()const{return blend*(1.38*brake-1.3*carry);}
    double twist()const{return blend*(angle*.52-side()*(.14+.18*carry));}
    double bank()const{return blend*(side()*.15*carry-angle*.18);}
    double lean()const{return blend*(-.14-.47*carry+.075*brake);}
    Leg leg(int index,double length,double dz)const{
        const bool lead=index==int(right);
        const double sign=index?1.:-1.,c=std::cos(angle),s=std::sin(angle);
        // Near extension without a locked knee. The trailing boot travels
        // behind and outwards, leaving room for the folded thigh and calf.
        const double width=sign*length*(lead?.085:.235);
        const double span=length*(.912+.078*carry-.012*brake);
        const double reach=lead?std::sqrt(std::fmax(0.,span*span-dz*dz-width*width)):
                                -length*(.285+.16*carry-.024*brake);
        const double front=lead?1.:.46,out=sign*(lead?.21:1.);
        return {reach*c-width*s,reach*s+width*c,front*c-out*s,front*s+out*c,
            angle+sign*(lead?.09:.42),lead?.19+.24*carry:-.75-.32*carry,
            lead?.38f+.15f*brake:.62f-.15f*brake};
    }
    // Intersect the horizontal circles swept by the thigh and shin at
    // guard height. This gives the knee pole without lengthening either
    // bone or moving the toe that the grip sweep already sampled.
    struct Knee { double x=0,y=0,z=0,weight=0; };
    Knee support(int index,double thigh,double shin,double hipZ,double dx,double dy,
                 double ankleZ,double ground)const{
        if(index==int(right)||!(blend>.42f&&hipZ<54&&hipZ>10&&
           ground>=0&&ground<12&&thigh>12&&shin>12&&thigh<70&&shin<70))return {};
        const double z=ground+9.35; // 8.4 cm knee capsule plus the guard
        const double a=thigh*thigh-(hipZ-z)*(hipZ-z);
        const double b=shin*shin-(ankleZ-z)*(ankleZ-z);
        const double d=std::hypot(dx,dy);
        if(!(a>0&&b>0&&d>5))return {};
        const double along=(d*d+a-b)/(2*d);
        if(!(along*along<a))return {};
        const double out=(index?1.:-1.)*std::sqrt(a-along*along);
        const double weight=Sand::Footing::smooth((blend-.42f)/.5f)*
                            Sand::Footing::smooth(float((54.-hipZ)/20.));
        return {(along*dx+out*dy)/d,(along*dy-out*dx)/d,z-hipZ,weight};
    }
    // Height needed by the lowest vertex of the rotated sole on flat ground.
    // Each transverse row is a line, so only the downhill end is needed.
    static double sole(double slope,double bankZ,double normal,double outside){
        using S=Sand::Footing::Sole;
        double lift=-100;
        for(int i=0;i<S::Rows;++i){
            const float x=S::x(i),y=S::y(i,bankZ<0?S::Cols-1:0,float(outside));
            lift=std::fmax(lift,-(x*slope+y*bankZ+S::curve(x)*normal));
        }
        return lift;
    }
};

// Only the game thread touches a Chaos component. Save the height at which
// each sphere stopped, including its radius. Values are in component cm.
struct FBoardLegSupport {
    static constexpr int Samples=5;
    struct Stop { double x=0,y=0,z=0; };
    struct Lift { double knee=0,ankle=0;int count=0; };
    struct Direction { double horizontal=0,vertical=0; };
    Stop stops[Samples]{};
    Lift last{};
    int sequence=0;
    static float radius(int i){return !i?8.4f:i==4?6.5f:7.3f;}
    static bool board(bool detached,bool visible,bool simulated,bool tagged,double top,double slope,
                      double axis,double vertical){
        return detached&&visible&&simulated&&tagged&&top>.35&&top<24&&slope>.38&&
               std::fabs(axis)>.52&&std::fabs(vertical)<125.;
    }
    void begin(int serial,bool usable){
        if(!usable||serial<=0){*this={};return;}
        if(sequence!=serial){*this={};sequence=serial;}
        for(auto& stop:stops)stop={};
    }
    void record(int index,double x,double y,double z){
        if(sequence&&index>=0&&index<Samples&&x*x+y*y<200.*200.&&z>.35&&z<34.&&z>stops[index].z)
            stops[index]={x,y,z};
    }
    // Project the two endpoint corrections onto the half-space at each
    // sample. Both coefficients are non-negative, so later contacts cannot
    // undo an earlier one. Ignore old sweeps after a turning recovery.
    Lift solve(Stop start,Stop end,double soleLift,double dt){
        if(!sequence||!(dt>=0&&dt<=.15)){last={};return {};}
        Lift out{};
        for(int i=0;i<Samples;++i){
            const auto& p=stops[i];
            if(!p.z)continue;
            const double v=.25*i,u=1.-v;
            const double dx=start.x*u+end.x*v-p.x,dy=start.y*u+end.y*v-p.y;
            if(!(dx*dx+dy*dy<14.*14.))continue;
            const double need=p.z+.4-(start.z+out.knee)*u-(end.z+out.ankle)*v;
            if(!(need>0&&need<30.))continue;
            const double gain=need/(u*u+v*v);
            out.knee+=u*gain;out.ankle+=v*gain;++out.count;
        }
        // Stop penetration immediately. Ease only the release, without
        // interpreting the previous adjusted pose as a new source pose.
        const double decay=std::exp(-30.*dt);
        out.knee=std::fmin(26.,std::fmax(out.knee,last.knee*decay));
        out.ankle=std::fmin(26.,std::fmax(out.ankle,last.ankle*decay));
        if(out.knee<.03)out.knee=0;
        if(out.ankle<.03)out.ankle=0;
        last=out;
        if(out.knee||out.ankle)out.ankle=std::fmax(out.ankle,std::fmin(16.,soleLift));
        return out;
    }
    // Keep the authored plan-view direction while solving the vertical
    // component exactly. A nearly straight leg cannot grow to reach a prop.
    static Direction direction(double length,double dz){
        if(!(length>1&&length<100&&std::isfinite(dz)))return {};
        const double z=std::fmax(-length+.01,std::fmin(length-.01,dz));
        return {std::sqrt(std::fmax(0.,length*length-z*z)),z};
    }
};

// Use the same wrist, forearm, knee and shin radii as MakeImpactRig.
// Component-space centimetres, X forward and Y toward the weapon hand.
struct FGripClearance {
    using V=Sand::V;
    struct Arm { V shoulder,elbow,wrist,palm; };
    struct Leg {
        V knee,ankle,thigh{};
        V hip()const{return thigh.z>0?thigh:knee;}
    };
    struct Fit { V elbow,wrist;float travel=0; };
    static float gap(V elbow,V wrist,V palm,Leg leg){
        auto dist=[](V a,V b,V c,V d){return std::sqrt(Sand::closest({a,b,0},{c,d,0}).dist2);};
        const auto hand=std::fmin(dist(wrist,palm,leg.knee,leg.ankle)-6.5f,
                                  dist(wrist,palm,leg.knee,leg.hip())-8.4f)-4.8f;
        const auto cuff=std::fmin(dist(elbow,wrist,leg.knee,leg.ankle)-6.5f,
                                  dist(elbow,wrist,leg.knee,leg.hip())-8.4f)-5.f;
        return std::fmin(hand,cuff);
    }
    static Fit room(Arm arm,Leg leg){
        const V old=arm.wrist-arm.shoulder,upper=arm.elbow-arm.shoulder;
        const float a=upper.len(),b=(arm.wrist-arm.elbow).len();
        const float grip=(arm.palm-arm.wrist).len(),shin=(leg.knee-leg.ankle).len();
        if(!(a>12&&a<52&&b>12&&b<52&&grip>6&&grip<12&&shin>20&&shin<65&&old.len()>2))return {};
        const float femur=(leg.knee-leg.hip()).len();
        if(!(femur==0||(femur>20&&femur<65)))return {};
        const float before=gap(arm.elbow,arm.wrist,arm.palm,leg);
        if(!(before<.75f&&before>=-14.f))return {};
        const V axis=old.unit(),pole=upper-axis*dot(upper,axis);
        const bool straight=pole.len()<.06f;
        const V bend=pole.unit(),hold=arm.palm-arm.wrist;
        // Leave room for the forearm roll applied last by SeatGrip. Fade
        // this reserve at the boundary so a glancing pass cannot pop.
        const float roomAfterRoll=.75f+std::fmin(.80f,.75f-before);
        auto test=[&](V move){
            const V dir=(old+move).unit();
            const float d=straight?old.len():std::fmin((old+move).len(),a+b-.01f);
            const float den=1+dot(axis,dir);
            if(!(d>std::fabs(a-b)+.05f&&den>.25f))return Fit{};
            const auto side=(bend-(axis+dir)*(dot(dir,bend)/den)).unit();
            const float x=(a*a-b*b+d*d)/(2*d);
            const V elbow=arm.shoulder+dir*x+side*(straight?pole.len():std::sqrt(std::fmax(0.f,a*a-x*x)));
            const V wrist=arm.shoulder+dir*d;
            const float travel=(wrist-arm.wrist).len();
            if(!(travel<=18.f&&(elbow-arm.elbow).len()<18.f))return Fit{};
            if(gap(elbow,wrist,wrist+hold,leg)<roomAfterRoll)return Fit{};
            return Fit{elbow,wrist,travel};
        };
        Fit best;
        // Carry the sword outside until half the palm radius has crossed
        // the knee. A widely folded rear knee still clears on the inside.
        const float sign=Sand::cap((arm.palm.y-leg.knee.y+2.4f)/5.f,-1.f,1.f);
        V paths[3]={{0,sign*.94f,.34f},{0,sign*.49f,.87f},{-.32f,sign*.94f,.11f}};
        const Sand::Segment thigh{leg.knee,leg.hip(),0};
        if(Sand::closest({arm.wrist,arm.palm,0},thigh).v>.02f||
           Sand::closest({arm.elbow,arm.wrist,0},thigh).v>.02f){
            // A tucked thigh lies between the knee and the returning guard.
            // Lift the wrist over it instead of drawing the grip under it.
            paths[0]={0,.56f,.83f};
            paths[1]={0,.90f,.44f};
            paths[2]=arm.palm.x>leg.hip().x+3.f?V{.68f,0,.74f}:V{-.30f,.80f,1.f};
        }
        for(V move:paths){
            move=move.unit();
            float low=0;
            for(float high:{2.f,4.f,8.f,12.f,17.f}){
                auto fit=test(move*high);
                if(!fit.travel){low=high;continue;}
                for(int j=0;j<6;++j){
                    const float mid=(low+high)*.5f;
                    auto next=test(move*mid);
                    if(next.travel){fit=next;high=mid;}else low=mid;
                }
                if(!best.travel||fit.travel<best.travel*.86f)best=fit;
                break;
            }
        }
        return best;
    }
};

// A low cut can replace the run clip while the boots are separating.
// Keep the last solved stride as the source until the skid takes the load.
struct FSlideEntry {
    static float hold(float age){
        return age>0?1.f-Sand::Footing::smooth((age-.145f)/.12f):0.f;
    }
    template<class V>
    static V travel(V start,V live,V goal,V last,float age,float slide,float dt,double leg){
        const double w=hold(age);
        const V source=live+(start-live)*w;
        // Start the swing before the descending pelvis folds over the foot.
        const double reach=slide+.75*w*slide*(1.-slide);
        V aim=source+(goal-source)*reach;
        if(w<=0||!(leg>20&&leg<160&&dt>=0&&dt<=.12f))return aim;
        // Bound horizontal velocity in leg lengths per second. Leave the
        // vertical target free to clear stones and the rotating toe cap.
        const double dx=aim.X-last.X,dy=aim.Y-last.Y;
        const double span=std::hypot(dx,dy),limit=14.*leg*dt;
        if(span>limit){
            aim.X=last.X+dx*limit/span;
            aim.Y=last.Y+dy*limit/span;
        }
        return aim;
    }
};

#ifndef BBAEBIUS_SLIDE_TEST
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"

struct FGroundPose {
    FSlideMotion Slide;
    FVector StrideHip=FVector::ZeroVector;
    struct FLeg {
        FName Socket;
        int32 Ankle=INDEX_NONE;
        int32 Arm=INDEX_NONE,Hand=INDEX_NONE;
        FTransform Offset=FTransform::Identity;
        FTransform Last=FTransform::Identity,Launch=FTransform::Identity;
        FVector LastPole=FVector::ZeroVector,LaunchPole=FVector::ZeroVector;
        bool Tracked=false,Skidding=false;
        Sand::Footing::Foot Plant;
        FLeatherSole Sole;
    } Legs[2];
    FArenaGroundFrame Frame;
    FArenaGroundResult Result;
    FTransform World=FTransform::Identity;
    FQuat Facing=FQuat::Identity;
    int32 NeckBone=INDEX_NONE,SpineBone=INDEX_NONE,HipBone=INDEX_NONE;
    float Dt=0;
    bool Bound=false;
    FBoardLegSupport Rest[2];
    void ReadBoards(USkeletalMeshComponent* Skin){
        auto* State=!Frame.Active&&Frame.ShowSoles?Cast<UCastMotion>(Skin->GetAnimInstance()):nullptr;
        auto* Scene=State?Skin->GetWorld():nullptr;
        if(!Scene||!State->Body.active||!State->Body.low||!State->Body.sequence||
           State->Seat>.01f||State->Drive.mounted||Skin->IsSimulatingPhysics()||!(Dt>=0&&Dt<=.15f)){
            Rest[0]={};Rest[1]={};return;
        }
        using Support=FBoardLegSupport;
        const double Floor=World.GetLocation().Z;
        const FCollisionObjectQueryParams Objects(ECC_PhysicsBody);
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(ArenaBoardSupport),false);
        TArray<FHitResult> Hits;
        for(int I=0;I<2;++I){
            auto& Pad=Rest[I];
            const auto& Limb=State->Body.support.usable[I];
            const FName Joint=I?TEXT("calf_r"):TEXT("calf_l");
            const auto Socket=Legs[I].Socket;
            Pad.begin(State->Body.sequence,Limb.sole&&Limb.knee&&
                !Skin->IsBoneHiddenByName(Joint)&&!Skin->IsBoneHiddenByName(Socket));
            if(!Pad.sequence)continue;
            const FVector Knee=Skin->GetSocketLocation(Joint),Ankle=Skin->GetSocketLocation(Socket);
            if(FMath::Min(Knee.Z,Ankle.Z)-Floor>46.)continue;
            for(int J=0;J<Support::Samples;++J){
                FVector From=FMath::Lerp(Knee,Ankle,.25*J);
                From.Z=Floor+46.;
                Hits.Reset();
                // The same actor can own both the falling skeleton and the
                // detached shield. Ignore held gear, not the owner.
                Scene->SweepMultiByObjectType(Hits,From,From-FVector(0,0,48),FQuat::Identity,
                    Objects,FCollisionShape::MakeSphere(Support::radius(J)),Query);
                for(const FHitResult& Hit:Hits){
                    auto* Piece=Cast<UProceduralMeshComponent>(Hit.GetComponent());
                    if(!Piece||Hit.bStartPenetrating||!Support::board(!Piece->GetAttachParent(),
                        Piece->IsVisible(),Piece->IsSimulatingPhysics(),Piece->ComponentHasTag(TEXT("ArenaShieldGrip")),
                        Hit.ImpactPoint.Z-Floor,Hit.ImpactNormal.Z,Piece->GetUpVector().Z,
                        Piece->GetPhysicsLinearVelocityAtPoint(Hit.ImpactPoint).Z))continue;
                    const FVector Stop=World.InverseTransformPosition(Hit.Location);
                    Pad.record(J,Stop.X,Stop.Y,Stop.Z);
                }
            }
        }
    }
    // Inactive regular planting includes falls, rides and rolls. Only a
    // living fall with measured board contacts can enter this correction.
    void RestOnBoards(FCompactPose& Bones){
        if(!Rest[0].sequence&&!Rest[1].sequence)return;
        using Index=FCompactPoseBoneIndex;
        auto Compact=[&](int32 Id){return Bones.GetBoneContainer().MakeCompactPoseIndex(FMeshPoseBoneIndex(Id));};
        const Index Pelvis=Compact(HipBone);
        if(!Pelvis.IsValid())return;
        const Index Root=Bones.GetParentBoneIndex(Pelvis);
        if(!Root.IsValid())return;
        const FTransform Hips=Bones[Pelvis]*Bones[Root];
        auto Point=[](FVector P){return FBoardLegSupport::Stop{P.X,P.Y,P.Z};};
        for(int I=0;I<2;++I){
            if(!Rest[I].sequence)continue;
            const Index End=Compact(Legs[I].Ankle);
            if(!End.IsValid())continue;
            const Index Lower=Bones.GetParentBoneIndex(End);
            if(!Lower.IsValid())continue;
            const Index Upper=Bones.GetParentBoneIndex(Lower);
            if(!Upper.IsValid()||Bones.GetParentBoneIndex(Upper)!=Pelvis)continue;
            FTransform Thigh=Bones[Upper]*Hips,Knee=Bones[Lower]*Thigh,Foot=Bones[End]*Knee;
            const FVector A=Thigh.GetLocation(),B=Knee.GetLocation(),C=Foot.GetLocation();
            const auto Bottom=Legs[I].Offset*Foot;
            const double Sole=.32+FSlideMotion::sole(Bottom.GetUnitAxis(EAxis::X).Z,Bottom.GetUnitAxis(EAxis::Y).Z,
                Bottom.GetUnitAxis(EAxis::Z).Z,I?1.:-1.)-Bottom.GetLocation().Z;
            const auto Lift=Rest[I].solve(Point(B),Point(C),Sole,Dt);
            if(!Lift.knee&&!Lift.ankle)continue;
            auto Raise=[](FTransform& Bone,FVector Span,double Z){
                const auto D=FBoardLegSupport::direction(Span.Size(),Z);
                const FVector Heading=Span.GetSafeNormal2D();
                if(!D.horizontal||Heading.IsNearlyZero())return;
                const auto Goal=Heading*D.horizontal+FVector(0,0,D.vertical);
                const auto Rotation=FQuat::FindBetweenNormals(Span.GetSafeNormal(),Goal.GetSafeNormal());
                Bone.SetRotation((Rotation*Bone.GetRotation()).GetNormalized());
            };
            // Compute both target directions in component space. Applying the
            // parent's rotation twice would also roll the ankle and the boot.
            Raise(Thigh,B-A,B.Z+Lift.knee-A.Z);
            Knee.SetLocation((Bones[Lower]*Thigh).GetLocation());
            Raise(Knee,C-B,C.Z+Lift.ankle-Knee.GetLocation().Z);
            Foot.SetLocation((Bones[End]*Knee).GetLocation());
            Bones[Upper]=Thigh.GetRelativeTransform(Hips);
            Bones[Lower]=Knee.GetRelativeTransform(Thigh);
            Bones[End]=Foot.GetRelativeTransform(Knee);
#if !UE_BUILD_SHIPPING
            if(Lift.count)UE_LOG(LogTemp,Display,
                TEXT("SHIELD_REST drop=%d side=%d samples=%d knee_cm=%.2f ankle_cm=%.2f"),
                Rest[I].sequence,I,Lift.count,Knee.GetLocation().Z-B.Z,Foot.GetLocation().Z-C.Z);
#endif
        }
    }
    FVector WeaponOffset=FVector::ZeroVector;
    void ReadLowCut(USkeletalMeshComponent* Skin){
        WeaponOffset=FVector::ZeroVector;
        if(!Frame.Active||Frame.InAir||Frame.Stance.duck+Frame.Stance.slide<.10f)return;
        const auto* State=Cast<UCastMotion>(Skin->GetAnimInstance());
        if(!State||State->Seat>.01f||State->Drive.mounted||State->Body.low||
           (State->Cue.attack!=Sand::AttackMotion::Line::Low&&State->Cue.attack!=Sand::AttackMotion::Line::None)||
           Skin->IsBoneHiddenByName(TEXT("hand_r")))return;
        for(const USceneComponent* Item:Skin->GetAttachChildren()){
            if(!Item||Item->GetAttachParent()!=Skin||!Item->IsVisible()||
               Item->GetAttachSocketName()!=TEXT("hand_r")||!Item->ComponentHasTag(TEXT("ArenaWeaponGrip")))continue;
            WeaponOffset=Item->GetRelativeLocation();break;
        }
    }
    void ClearWrist(FCompactPose& Bones,FCompactPoseBoneIndex Arm,FCompactPoseBoneIndex LowerLeg,
                    FCompactPoseBoneIndex Ankle){
        if(WeaponOffset.IsNearlyZero()||Legs[1].Hand<0)return;
        using Index=FCompactPoseBoneIndex;
        const Index Hand=Bones.GetBoneContainer().MakeCompactPoseIndex(FMeshPoseBoneIndex(Legs[1].Hand));
        if(!Hand.IsValid())return;
        const Index Fore=Bones.GetParentBoneIndex(Hand);
        if(!Fore.IsValid()||Bones.GetParentBoneIndex(Fore)!=Arm)return;
        auto ParentOf=[&](Index Id){
            FTransform Parent=FTransform::Identity;
            for(Index J=Bones.GetParentBoneIndex(Id);J.IsValid();J=Bones.GetParentBoneIndex(J))
                Parent=Parent*Bones[J];
            return Parent;
        };
        auto Point=[&](FVector P){
            const auto A=Facing.UnrotateVector(P);
            return Sand::V{float(A.X),float(A.Y),float(A.Z)};
        };
        auto Vector=[&](Sand::V P){return Facing.RotateVector(FVector(P.x,P.y,P.z));};
        const auto Shoulder=ParentOf(Arm),Thigh=ParentOf(LowerLeg),Shin=Bones[LowerLeg]*Thigh;
        FTransform Upper=Bones[Arm]*Shoulder,Elbow=Bones[Fore]*Upper,Palm=Bones[Hand]*Elbow;
        const auto Fit=FGripClearance::room({Point(Upper.GetLocation()),Point(Elbow.GetLocation()),
            Point(Palm.GetLocation()),Point(Palm.TransformPosition(WeaponOffset))},
            {Point(Shin.GetLocation()),Point((Bones[Ankle]*Shin).GetLocation()),Point(Thigh.GetLocation())});
        if(!Fit.travel)return;
        const FVector A=Upper.GetLocation(),B=Elbow.GetLocation(),C=Palm.GetLocation();
        const auto Aim=[&](FTransform& Bone,FVector Before,FVector After){
            const auto Q=FQuat::FindBetweenNormals(Before.GetSafeNormal(),After.GetSafeNormal());
            Bone.SetRotation((Q*Bone.GetRotation()).GetNormalized());
        };
        const auto Joint=Vector(Fit.elbow),Wrist=Vector(Fit.wrist);
        Aim(Upper,B-A,Joint-A);
        Aim(Elbow,C-B,Wrist-Joint);
        Elbow.SetLocation(Joint);
        Palm.SetLocation(Wrist);
        Bones[Arm]=Upper.GetRelativeTransform(Shoulder);
        Bones[Fore]=Elbow.GetRelativeTransform(Upper);
        Bones[Hand]=Palm.GetRelativeTransform(Elbow);
    }
    void Prepare(USkeletalMeshComponent* Skin,const FArenaGroundFrame& In,float Delta){
        Frame=In;Dt=Delta;Result={};
        if(!Bound){
            USkeletalMesh* Model=Skin->GetSkeletalMeshAsset();
            if(!Model)return;
            NeckBone=Skin->GetBoneIndex(TEXT("neck_01"));
            HipBone=Skin->GetBoneIndex(TEXT("pelvis"));SpineBone=Skin->GetBoneIndex(TEXT("spine_01"));
            if(NeckBone<0||HipBone<0||SpineBone<0)return;
            const int32 R=Skin->GetBoneIndex(TEXT("thigh_r")),L=Skin->GetBoneIndex(TEXT("thigh_l"));
            if(R<0||L<0)return;
            const FVector Side=FTransform(Model->GetComposedRefPoseMatrix(R)).GetLocation()-
                FTransform(Model->GetComposedRefPoseMatrix(L)).GetLocation();
            Facing=FRotationMatrix::MakeFromYZ(Side.GetSafeNormal2D(),FVector::UpVector).ToQuat();
            for(int I=0;I<2;++I){
                FLeg& Leg=Legs[I];
                Leg.Socket=I?TEXT("foot_r"):TEXT("foot_l");
                Leg.Sole.Outside=I?1.f:-1.f;
                Leg.Ankle=Skin->GetBoneIndex(Leg.Socket);
                Leg.Arm=Skin->GetBoneIndex(I?TEXT("upperarm_r"):TEXT("upperarm_l"));
                Leg.Hand=Skin->GetBoneIndex(I?TEXT("hand_r"):TEXT("hand_l"));
                if(Leg.Ankle<0||Leg.Arm<0)return;
                const FTransform Bind(Model->GetComposedRefPoseMatrix(Leg.Ankle));
                // Orient the tread in bind space, independent of the imported ankle axes.
                const double Depth=Model->GetRefSkeleton().GetNum()==65?12.48:FMath::Clamp(Bind.GetLocation().Z,5.,14.)+.42;
                FQuat Tread=Facing;
                const int32 Toe=Skin->GetBoneIndex(I?TEXT("ball_r"):TEXT("ball_l"));
                if(Toe>=0){
                    const FVector Tip=FTransform(Model->GetComposedRefPoseMatrix(Toe)).GetLocation();
                    const FVector Forward=(Tip-Bind.GetLocation()).GetSafeNormal2D();
                    if(!Forward.IsNearlyZero())Tread=FRotationMatrix::MakeFromXZ(Forward,FVector::UpVector).ToQuat();
                }
                Leg.Offset=FTransform(Bind.GetRotation().Inverse()*Tread,
                    Bind.InverseTransformVectorNoScale(FVector(0,0,-Depth)));
            }
            Bound=true;
        }
        if(!Frame.Active||FVector::DistSquared(Skin->GetComponentLocation(),World.GetLocation())>130*130){
            for(FLeg& Leg:Legs){
                Leg.Tracked=false;
                Leg.Plant={};
                Leg.Sole.Sample({},FTransform::Identity,0,0);
            }
        }
        const FTransform Next=Skin->GetComponentTransform();
        const FVector Move=Facing.UnrotateVector(Next.InverseTransformVectorNoScale(
            Next.GetLocation()-World.GetLocation()));
        Slide.step(Frame.Stance,Frame.Active&&!Frame.InAir,Frame.Speed,Move.X,Move.Y,Dt);
        for(FLeg& Leg:Legs){
            if(Frame.InAir||!(Dt>=0&&Dt<=.12f))Leg.Tracked=false;
            if(!Leg.Tracked||Slide.blend<=0||Slide.age<=Dt)Leg.Skidding=false;
        }
        World=Next;
        ReadBoards(Skin);
        ReadLowCut(Skin);
    }
    void Finish(USkeletalMeshComponent* Skin){
        if(Bound)for(FLeg& Leg:Legs)Leg.Sole.Draw(Skin,Leg.Socket,Leg.Offset,Frame.ShowSoles);
    }

    // No scene queries, UObjects or component writes in the parallel evaluation.
    void Apply(FCompactPose& Bones){
        if(!Bound)return;
        if(!Frame.Active){RestOnBoards(Bones);return;}
        using Index=FCompactPoseBoneIndex;
        struct FChain { Index Thigh,Knee,Ankle,Arm; FTransform Foot; };
        FChain Chain[2];
        auto Compact=[&](int32 Id){return Bones.GetBoneContainer().MakeCompactPoseIndex(FMeshPoseBoneIndex(Id));};
        const Index Pelvis=Compact(HipBone),Spine=Compact(SpineBone),Neck=Compact(NeckBone);
        if(!Pelvis.IsValid()||!Spine.IsValid()||!Neck.IsValid())return;
        const Index Root=Bones.GetParentBoneIndex(Pelvis);
        if(!Root.IsValid())return;
        FTransform Hips=Bones[Pelvis]*Bones[Root];
        for(int I=0;I<2;++I){
            FLeg& Leg=Legs[I];
            FChain& C=Chain[I];
            C.Arm=Compact(Leg.Arm);C.Ankle=Compact(Leg.Ankle);
            if(!C.Arm.IsValid()||!C.Ankle.IsValid())return;
            C.Knee=Bones.GetParentBoneIndex(C.Ankle);
            if(!C.Knee.IsValid())return;
            C.Thigh=Bones.GetParentBoneIndex(C.Knee);
            if(!C.Thigh.IsValid()||Bones.GetParentBoneIndex(C.Thigh)!=Pelvis)return;
            C.Foot=Bones[C.Ankle]*Bones[C.Knee]*Bones[C.Thigh]*Hips;
            const FTransform Base=Leg.Offset*C.Foot*World;
            const FVector P=Base.GetLocation(),X=Base.GetUnitAxis(EAxis::X),Y=Base.GetUnitAxis(EAxis::Y);
            Sand::Footing::Contact Sample{float(P.X),float(P.Y),float(P.Z-World.GetLocation().Z),
                float(X.X),float(X.Y),float(X.Z),float(Y.Z),Leg.Sole.Outside};
            Leg.Plant.step(Sample,Frame.Stones,Dt);
        }
        const auto& L=Legs[0].Plant;
        const auto& R=Legs[1].Plant;
        const auto& B=Frame.Balance;
        const float Flow=Frame.Shuffle?Sand::Footing::clamp(Frame.Speed/1.8f):0;
        const float Shift=(R.load-L.load)*Flow;
        const float Stagger=FMath::Clamp(B.step,-10.f,10.f);
        const double Sway=1.26*Shift+.36*Stagger;
        const double Lower=.42*(L.lift+R.lift)-.22*FMath::Abs(Stagger)-.54*FMath::Abs(Shift);
        const auto& Action=Frame.Stance;
        const double Fold=FMath::Clamp(double(Action.bend()+Action.slide+Action.jump),0.,1.);
        // Keep the pre-drop origin continuous. A taller incoming clip
        // otherwise straightens the planted knee for one frame.
        if(Slide.blend<=0||!Legs[0].Tracked)StrideHip=Hips.GetLocation();
        else if(Slide.blend<1){
            const double Keep=FSlideEntry::hold(Slide.age)*(1.-Slide.blend);
            Hips.SetLocation(FMath::Lerp(Hips.GetLocation(),StrideHip,Keep));
        }
        Hips.AddToTranslation(Facing.RotateVector(FVector(-B.back*6+Action.back(),Sway,Lower-Action.drop())));
        Hips.SetRotation(FQuat(Facing.GetForwardVector(),-.026*Shift-.2*B.side)*Hips.GetRotation());
        Bones[Pelvis]=Hips.GetRelativeTransform(Bones[Root]);
        auto Turn=[&](Index Id,double Roll,double Pitch,double Yaw){
            auto& Bone=Bones[Id];
            const FQuat Q=FQuat(FVector::UpVector,Yaw)*FQuat(FVector::RightVector,Pitch)*
                FQuat(FVector::ForwardVector,Roll);
            FQuat Parent=FQuat::Identity;
            for(Index J=Bones.GetParentBoneIndex(Id);J.IsValid();J=Bones.GetParentBoneIndex(J))
                Parent=Bones[J].GetRotation()*Parent;
            const FQuat Basis=Parent.Inverse()*Facing;
            Bone.SetRotation((Basis*Q*Basis.Inverse()*Bone.GetRotation()).GetNormalized());
        };
        Turn(Spine,.017*Shift-B.side,-B.back+Action.lean(),B.twist);
        Turn(Neck,B.side*.46,B.back*.38-Action.lean()*.72,-B.twist*.33);
        for(int I=0;I<2;++I)if(I||Frame.ShieldArm){
            const double Retract=FMath::Max(0.,B.twist*(I?1.:-1.));
            Turn(Chain[I].Arm,.45*B.side,-.52*Retract,.28*B.twist);
        }
        if(Slide.blend>0){
            // The strike has already been authored. Keep its grip and the
            // shield grip in component space while the trunk rides the skid.
            const FTransform Chest=Bones[Spine]*Hips;
            Hips.AddToTranslation(Facing.RotateVector(FVector(Slide.forward(),Slide.shift(),Slide.rise())));
            Hips.SetRotation((FQuat(FVector::UpVector,Slide.twist())*Hips.GetRotation()).GetNormalized());
            Bones[Pelvis]=Hips.GetRelativeTransform(Bones[Root]);
            Turn(Spine,Slide.bank(),Slide.lean(),.20*Slide.angle*Slide.blend-Slide.twist());
            Turn(Neck,-.74*Slide.bank(),-.84*Slide.lean(),-.14*Slide.angle*Slide.blend);
            const FTransform SkidChest=Bones[Spine]*Hips;
            for(int I=0;I<2;++I){
                if((!I&&!Frame.ShieldArm)||Legs[I].Hand<0)continue;
                const Index Hand=Compact(Legs[I].Hand),Arm=Chain[I].Arm;
                if(!Hand.IsValid())continue;
                const Index Elbow=Bones.GetParentBoneIndex(Hand),Collar=Bones.GetParentBoneIndex(Arm);
                if(!Elbow.IsValid()||!Collar.IsValid()||Bones.GetParentBoneIndex(Elbow)!=Arm||
                    Bones.GetParentBoneIndex(Collar)!=Spine||Bones.GetParentBoneIndex(Spine)!=Pelvis)continue;
                const FTransform Before=Bones[Arm]*Bones[Collar]*Chest;
                const FTransform Joint=Bones[Elbow]*Before,Grip=Bones[Hand]*Joint;
                const FTransform Parent=Bones[Collar]*SkidChest;
                FTransform Upper=Bones[Arm]*Parent,Forearm=Bones[Elbow]*Upper,End=Bones[Hand]*Forearm;
                const FVector Line=(Grip.GetLocation()-Before.GetLocation()).GetSafeNormal();
                FVector Hint=FVector::VectorPlaneProject(Joint.GetLocation()-Before.GetLocation(),Line);
                if(Hint.SizeSquared()<1.)Hint=Facing.RotateVector(FVector(-.25,I?.74:-.74,-1.));
                const FVector Pole=Joint.GetLocation()+Hint.GetSafeNormal()*50.;
                AnimationCore::SolveTwoBoneIK(Upper,Forearm,End,Pole,Grip.GetLocation(),false,1.,1.);
                End.SetRotation(Grip.GetRotation());
                Bones[Arm]=Upper.GetRelativeTransform(Parent);
                Bones[Elbow]=Forearm.GetRelativeTransform(Upper);
                Bones[Hand]=End.GetRelativeTransform(Forearm);
            }
        }
        for(int I=0;I<2;++I){
            FChain& C=Chain[I];
            FLeg& Leg=Legs[I];
            const auto& P=Leg.Plant;
            const double Sign=I?1:-1;
            // Maintain the planted ankle while the pelvis moves. The free leg takes
            // a short recovery step in the direction of travel of the upper body.
            FTransform Thigh=Bones[C.Thigh]*Hips,Knee=Bones[C.Knee]*Thigh,Foot=Bones[C.Ankle]*Knee;
            FVector Target=C.Foot.GetLocation()+World.InverseTransformVectorNoScale(
                FVector(P.dx,P.dy,0)*(Frame.Shuffle?1.:0.));
            Target.Z+=P.lift;
            const double Catch=Frame.Shuffle?FMath::Max(0.,Stagger*Sign)*(1-P.load):0;
            Target+=Facing.RotateVector(FVector(0,Sign*Catch,.33*Catch));
            const double Skid=Slide.blend;
            const FQuat Terrain=FQuat(Facing.GetForwardVector(),P.roll)*FQuat(Facing.GetRightVector(),-P.pitch);
            FQuat FootAxis=C.Foot.GetRotation();
            FVector Open=Facing.RotateVector(FVector(1.,Sign*(.17+.26*Action.slide),0.));
            float Load=Frame.InAir?0.f:P.load;
            const float Hold=FSlideEntry::hold(Slide.age);
            if(Skid>0){
                if(!Leg.Skidding){
                    if(!Leg.Tracked){
                        Leg.Last=C.Foot;
                        Leg.LastPole=Facing.RotateVector(FVector(1.,Sign*.17,0.))*78.;
                    }
                    Leg.Launch=Leg.Last;
                    Leg.LaunchPole=Leg.LastPole;
                    Leg.Skidding=true;
                }
                const double Length=(Thigh.GetLocation()-Knee.GetLocation()).Size()+
                                    (Knee.GetLocation()-Foot.GetLocation()).Size();
                const auto Shape=Slide.leg(I,Length,0.);
                const FQuat Tread=Facing*FQuat(FVector::UpVector,Shape.yaw)*FQuat(FVector::RightVector,-Shape.toes);
                const FQuat Aim=Tread*Leg.Offset.GetRotation().Inverse();
                const double Lift=FSlideMotion::sole(Tread.GetForwardVector().Z,Tread.GetRightVector().Z,
                    Tread.GetUpVector().Z,Sign)-Aim.RotateVector(Leg.Offset.GetTranslation()).Z+.1;
                const auto Step=Slide.leg(I,Length,Thigh.GetLocation().Z-Lift);
                FVector Goal=Thigh.GetLocation()+Facing.RotateVector(FVector(Step.x,Step.y,0.));
                Goal.Z=Lift;
                // Use the terrain below the intended skid, not the original
                // sprinting foot. Allow just the sole's existing dent budget.
                if(Frame.Stones.count){
                    using S=Sand::Footing::Sole;
                    const FTransform Bottom=Leg.Offset*FTransform(Aim,Goal)*World;
                    double Rise=0.;
                    for(int Row=0;Row<S::Rows;Row+=2)for(int Col=0;Col<S::Cols;Col+=2){
                        const float X=S::x(Row),Y=S::y(Row,Col,float(Sign));
                        const FVector W=Bottom.TransformPosition(FVector(X,Y,S::curve(X)));
                        Rise=FMath::Max(Rise,Frame.Stones.height(float(W.X),float(W.Y))-
                            (W.Z-World.GetLocation().Z)-S::MaxDent*Step.load);
                    }
                    Goal.Z+=Rise;
                }
                Target=FSlideEntry::travel(Leg.Launch.GetLocation(),Target,Goal,Leg.Last.GetLocation(),
                    Slide.age,Slide.blend,Dt,Length);
                Open=FMath::Lerp(Open,Facing.RotateVector(FVector(Step.poleX,Step.poleY,0.)),Skid);
                const FQuat Origin=FQuat::Slerp(Terrain*FootAxis,Leg.Launch.GetRotation(),Hold);
                FootAxis=FQuat::Slerp(Origin,Aim,Skid);
                if(Hold>0&&Skid<1){
                    const FQuat Bottom=FootAxis*Leg.Offset.GetRotation();
                    const double MinZ=FSlideMotion::sole(Bottom.GetForwardVector().Z,Bottom.GetRightVector().Z,
                        Bottom.GetUpVector().Z,Sign)-FootAxis.RotateVector(Leg.Offset.GetTranslation()).Z+.1;
                    Target.Z=FMath::Max(MinZ,Target.Z);
                }
                Load=FMath::Lerp(Load,Step.load,Slide.blend);
            }else if(Fold>.00001){
                // Keep the authored horizontal step for a crouching walk. A slide
                // replaces the run with one heel leading and a bent support knee.
                const double Sink=FMath::Clamp(Action.duck*(1.-Frame.Speed/1.05),0.,1.);
                const double Plant=FMath::Clamp(Sink+Action.slide,0.,1.);
                const FQuat Flat=Facing*Leg.Offset.GetRotation().Inverse();
                const double Height=-Flat.RotateVector(Leg.Offset.GetTranslation()).Z;
                FVector Local=Facing.UnrotateVector(Target);
                Local.X=Local.X*(1.-Action.slide)+Action.reach(I);
                Local.Y=FMath::Lerp(Local.Y+Sign*Action.duck*4.,Sign*15.,double(Action.slide));
                Local.Z=FMath::Lerp(Local.Z,Height+P.lift,Plant)+Action.lift(I);
                Target=Facing.RotateVector(Local);
                FootAxis=FQuat::Slerp(FootAxis,Flat,Plant);
            }
            FVector Axis=(Foot.GetLocation()-Thigh.GetLocation()).GetSafeNormal();
            FVector Bend=FVector::VectorPlaneProject(Knee.GetLocation()-Thigh.GetLocation(),Axis);
            if(Bend.SizeSquared()<1.)Bend=Facing.RotateVector(FVector(1,Sign*.09,0));
            const FVector Draw=Knee.GetLocation()+Bend.GetSafeNormal()*45.;
            const FVector Start=FMath::Lerp(Draw,Thigh.GetLocation()+Leg.LaunchPole,Hold);
            FVector Pole=FMath::Lerp(Start,
                Thigh.GetLocation()+Open*78.,Fold);
            if(Skid>.42&&I!=int(Action.right)){
                const FVector Hip=Thigh.GetLocation(),Span=Target-Hip;
                const double Upper=(Knee.GetLocation()-Hip).Size(),Shin=(Foot.GetLocation()-Knee.GetLocation()).Size();
                auto BendAt=[&](double Floor){
                    return Slide.support(I,Upper,Shin,Hip.Z,Span.X,Span.Y,Target.Z,Floor);
                };
                auto Touch=BendAt(0.);
                if(Touch.weight&&Frame.Stones.count){
                    const FVector At=World.TransformPosition(Hip+FVector(Touch.x,Touch.y,Touch.z));
                    Touch=BendAt(Frame.Stones.height(float(At.X),float(At.Y)));
                }
                if(Touch.weight){
                    const auto Direction=FVector(Touch.x,Touch.y,Touch.z).GetSafeNormal();
                    Pole=FMath::Lerp(Pole,Hip+Direction*78.,Touch.weight);
                }
            }
            AnimationCore::SolveTwoBoneIK(Thigh,Knee,Foot,Pole,Target,false,1.,1.);
            Foot.SetRotation((Skid>0?FootAxis:Terrain*FootAxis).GetNormalized());
            Bones[C.Thigh]=Thigh.GetRelativeTransform(Hips);
            Bones[C.Knee]=Knee.GetRelativeTransform(Thigh);
            Bones[C.Ankle]=Foot.GetRelativeTransform(Knee);
            if(!Frame.InAir&&Dt>0&&Dt<=.12f){
                Leg.Last=Foot;
                Leg.LastPole=Pole-Thigh.GetLocation();
                Leg.Tracked=true;
            }
            const FTransform Base=Leg.Offset*Foot*World;
            Leg.Sole.Sample(Frame.Stones,Base,World.GetLocation().Z,Load);
            Result.Forefoot[I]=Base.TransformPosition(FVector(11,Sign*2,0));
            // Centre of the rounded toe cap, 4.6 cm behind the actual 17.65 cm tip.
            Result.ToeBox[I]=Base.TransformPosition(FVector(13.05,Sign*1.7,3.9));
            Result.Heel[I]=Base.TransformPosition(FVector(-1.9,0,0));
            Result.Load[I]=Load;
            for(float D:Leg.Sole.Dent)Result.Dent[I]=FMath::Max(Result.Dent[I],D);
        }
        ClearWrist(Bones,Chain[1].Arm,Chain[1].Knee,Chain[1].Ankle);
        Result.Side=B.side;Result.Evaluated=true;
    }
};
#endif // BBAEBIUS_SLIDE_TEST
