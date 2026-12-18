// Read each live capsule from the physics asset. Hidden or detached bones must
// not produce contacts even if the ragdoll still has a disabled body for them.
struct FEdgeRig {
    struct FSample {
        Sand::Segment Edge,Guard[9],Part[15];
        int Bone[15]={},Zone[15]={};
        bool Right[15]={},Ankle[15]={};
        int Count=0;
        int Number=0;
        FTransform ShieldPose=FTransform::Identity;
        bool Blocking=false;
        void Collect(FPerformer& Attacker,FPerformer& Target,
                     const Sand::Fighter& Source,const Sand::Fighter& Victim){
            auto Point=[](FVector P){return Sand::V{float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};};
            auto* Weapon=Source.move==Sand::Bash?Attacker.Shield:Attacker.Sword;
            FVector Hilt=Weapon->GetComponentLocation(),Axis=Weapon->GetUpVector();
            if(Source.move==Sand::Bash){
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
            ShieldPose=Target.Shield->GetComponentTransform();
            const auto& Frame=ShieldPose;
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
            A.swing<=0||A.connected||A.swing<.196f||A.swing>.65f||G.distance()>((A.mounted||A.infantryLance)?3.65f:3.1f)||
            A.move==Sand::Net||(A.disarmed&&A.move!=Sand::Bash)){
            Valid=false; return;
        }
        FSample Now;
        Now.Collect(Actor,Target,A,B);
        bool Same=Valid&&Last.Number==Now.Number&&Dt<=.12f;
        if(A.swing<.48f&&B.dodge<=.08f&&Sand::dot(A.face,(B.p-A.p).unit())>.08f){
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
                const float At=A.swing;
                if(Hit.shield){
                    auto ShieldAtHit=Now.ShieldPose;
                    if(Same&&Last.Blocking)ShieldAtHit.Blend(Last.ShieldPose,Now.ShieldPose,Hit.time);
                    const auto P=ShieldAtHit.InverseTransformPosition(WorldPoint(Hit.point));
                    Hit.wood=!Sand::metalOnBuckler(float(P.X*.01),float(P.Y*.01));
                    UE_LOG(LogTemp,Display,TEXT("GUARD_MATERIAL wood=%d radius=%.2f speed=%.2f slide=%.2f"),
                        int(Hit.wood),P.Size2D(),Hit.velocity,Hit.slide.len());
                }
                G.resolve(A,B,&Hit);
                if(Hit.shield&&A.bind>.349f){
                    // Keep a world-space contact pose while the hips finish turning.
                    Actor.BoundEdge=Actor.Sword->GetUpVector();
                    Actor.BoundNormal=WorldPoint(Hit.normal).GetSafeNormal();
                }
                UE_LOG(LogTemp,Display,TEXT("BLADE_TOUCH fighter=%d n=%d part=%d goal=%d bone=%d guard=%d speed=%.2f at=%.3f"),
                    (&A==&G.a)?0:1,Now.Number,Hit.zone,A.target,Hit.bone,Hit.shield,Hit.velocity,At);
            }
        }
        Last=Now;Valid=true;
    }
};
