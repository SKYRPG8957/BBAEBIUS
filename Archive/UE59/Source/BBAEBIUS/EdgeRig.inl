// Read each live capsule from the physics asset. Hidden or detached bones must
// not produce contacts even if the ragdoll still has a disabled body for them.
struct FEdgeRig {
    struct FSample {
        Sand::Segment Edge,Guard[9],Part[15];
        int Bone[15]={},Zone[15]={};
        bool Right[15]={},Ankle[15]={};
        int Count=0;
        int Number=0;
        bool Blocking=false;
        void Collect(FPerformer& Attacker,FPerformer& Target,
                     const Sand::Fighter& Source,const Sand::Fighter& Victim,bool Falling=false){
            auto Point=[](FVector P){return Sand::V{float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};};
            auto* Weapon=!Falling&&Source.move==Sand::Bash?Attacker.Shield:Attacker.Sword;
            FVector Hilt=Weapon->GetComponentLocation(),Axis=Weapon->GetUpVector();
            if(!Falling&&Source.move==Sand::Bash){
                Edge={Point(Hilt+Axis*8),Point(Hilt+Axis*17),.267f};
            }else if(Attacker.RidingArmed){
                Edge={Point(Hilt+Axis*(100.*Sand::LanceRoot)),Point(Hilt+Axis*(100.*Sand::LanceTip)),.042f};
            }else if(Source.weapon){
                Edge={Point(Hilt+Axis*69),Point(Hilt+Axis*94),.097f};
            }else{
                Edge={Point(Hilt+Axis*11.5),Point(Hilt+Axis*114),.033f};
            }
            Number=int(Source.swingId);
            auto* Skin=Target.Skin;
            auto* Rig=Skin->GetPhysicsAsset();
            if(!Rig)return;
            for(const auto& Body:Rig->SkeletalBodySetups){
                if(!Body||Body->AggGeom.SphylElems.IsEmpty()||Count>=15)continue;
                FName Joint=Body->BoneName;
                int32 Index=Skin->GetBoneIndex(Joint);
                // A portrait retains the animated head socket and its collider.
                // Hiding only the underlying face does not remove the head.
                bool Portrait=Index==4&&Target.CastHead&&!Victim.headLost;
                if(Index<1||Index>18||(!Portrait&&Skin->IsBoneHiddenByName(Joint)))continue;
                bool Upper=(Index>=6&&Index<=8)||(Index>=13&&Index<=15);
                bool Lower=(Index>=9&&Index<=11)||Index>=16;
                bool R=Index>=6&&Index<=11;
                bool Foot=Index==11||Index==18;
                if((Upper&&Victim.missingArm(R))||(Lower&&Victim.missingLeg(R))||
                   (Foot&&Victim.missingFoot(R))||(Index==4&&Victim.headLost))continue;
                const auto& Form=Body->AggGeom.SphylElems[0];
                FTransform World=Skin->GetSocketTransform(Joint);
                FVector Center=World.TransformPositionNoScale(Form.Center);
                FVector Half=World.TransformVectorNoScale(Form.Rotation.RotateVector(FVector::UpVector)*(.5*Form.Length));
                Part[Count]={Point(Center-Half),Point(Center+Half),float(Form.Radius*.01)};
                Bone[Count]=Index;Right[Count]=R;Ankle[Count]=Foot;
                Zone[Count]=Index==4?Sand::Head:Upper?Sand::Arm:Lower?Sand::Leg:Sand::Chest;
                ++Count;
            }
            Blocking=Victim.block&&!Victim.severed&&!Victim.broken;
            if(!Blocking)return;
            // Nine overlapping parallel strips approximate the buckler's
            // actual disc. An edge through the uncovered legs stays unblocked.
            auto Frame=Target.Shield->GetComponentTransform();
            for(int I=0;I<9;++I){
                double Y=(I-4)*7.5;
                double Span=FMath::Sqrt(31.*31.-Y*Y);
                Guard[I]={Point(Frame.TransformPosition(FVector(-Span,Y,9))),
                    Point(Frame.TransformPosition(FVector(Span,Y,9))),.057f};
            }
        }
    } Last;
    bool Valid=false;
    void Check(Sand::Game& G,FPerformer& Actor,FPerformer& Target,Sand::Fighter& A,Sand::Fighter& B,float Dt){
        if(!G.liveContacts||!G.field||G.phase!=Sand::Fight||A.hp<=0||B.hp<=0||
            A.swing<=0||A.connected||A.swing<.196f||A.swing>.65f||G.distance()>(A.longWeapon()?3.65f:3.1f)||
            A.move==Sand::Net||(A.disarmed&&A.move!=Sand::Bash)){
            Valid=false; return;
        }
        FSample Now;
        Now.Collect(Actor,Target,A,B);
        bool Same=Valid&&Last.Number==Now.Number&&Dt<=.12f;
        if(A.swing<.48f&&Sand::dot(A.face,(B.p-A.p).unit())>.08f){
            Sand::Contact Hit;
            if(Now.Blocking){
                for(int I=0;I<9;++I){
                    auto& Prior=Same&&Last.Blocking?Last.Guard[I]:Now.Guard[I];
                    if(Sand::sweepPair(Same?Last.Edge:Now.Edge,Now.Edge,Prior,Now.Guard[I],Dt,Hit)){
                        Hit.bone=-2;Hit.zone=Sand::Arm;Hit.shield=true;
                    }
                }
            }
            for(int I=0;I<Now.Count;++I){
                bool Correct=Same&&Last.Count==Now.Count&&Last.Bone[I]==Now.Bone[I];
                if(Sand::sweepPair(Same?Last.Edge:Now.Edge,Now.Edge,
                        Correct?Last.Part[I]:Now.Part[I],Now.Part[I],Dt,Hit)){
                    Hit.bone=Now.Bone[I];Hit.zone=Now.Zone[I];Hit.shield=false;
                    Hit.right=Now.Right[I];Hit.foot=Now.Ankle[I];
                }
            }
            if(Hit.valid() && (Hit.shield||Hit.velocity>.90f)){
                G.resolve(A,B,&Hit);
                if(B.dodge>.08f){Last=Now;Valid=true;return;}
                UE_LOG(LogTemp,Display,TEXT("BLADE_TOUCH fighter=%d n=%d part=%d goal=%d bone=%d guard=%d speed=%.2f at=%.3f"),
                    (&A==&G.a)?0:1,Now.Number,Hit.zone,A.target,Hit.bone,Hit.shield,Hit.velocity,A.swing);
            }
        }
        Last=Now;Valid=true;
    }
};


#include "FallingBlade.h"

struct FFallingWeapon {
    Sand::FallingBlade Sweep;
    void Check(Sand::Game& G,FPerformer& Cast,FPerformer& Other,
               Sand::Fighter& Owner,Sand::Fighter& Victim,float Dt){
        using namespace Sand;
        const auto& Body=Owner.trauma;
        if(!G.field||!G.liveContacts||G.phase!=Fight||!Owner.hp||!Victim.hp||
           !Body.contact||Body.fallTime>Body.contact+.065f||Owner.mounted||
           Owner.disarmed||G.distance()>(Owner.longWeapon()?4.f:3.6f)){
            Sweep.reset();
            return;
        }
        FEdgeRig::FSample Sample;
        Sample.Collect(Cast,Other,Owner,Victim,true);
        FallingBlade::Frame Frame;
        Frame.blade=Sample.Edge;Frame.level=G.level;
        Frame.sequence=Body.sequence;Frame.time=Body.fallTime;
        if(Sample.Blocking){
            for(int I=0;I<9;I++)Frame.body[Frame.count++]={Sample.Guard[I],-2-I,Arm,false,false,true};
        }
        for(int I=0;I<Sample.Count;I++){
            Frame.body[Frame.count++]={Sample.Part[I],Sample.Bone[I],Sample.Zone[I],
                                       Sample.Right[I],Sample.Ankle[I],false};
        }
        Contact Touch;
        if(Sweep.sample(Frame,Dt,Touch)&&G.fallHit(Owner,Victim,Touch)){
            UE_LOG(LogTemp,Display,TEXT("EDGE_CONTACT owner=%d side=%d phase=%d speed=%.2f closing=%.2f lost=%d zone=%d bone=%d guard=%d time=%.4f"),
                &Owner==&G.a?0:1,int(Touch.right),Body.sequence,Touch.velocity,Touch.closing,
                int(Victim.missingFoot(Touch.right)),Touch.zone,Touch.bone,int(Touch.shield),Touch.time);
        }
    }
};
