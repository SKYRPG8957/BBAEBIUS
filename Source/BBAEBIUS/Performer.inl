#include "CourtDress.h"

namespace Sand {
// The existing Littoral41 takes have a loading pose and a planted finish.
// Keep the proxy on the fighter's motion clock even after immunity expires.
struct EvadeBlend {
    float elapsed=0,source=0,gaitRate=0;
    static float ease(float u){return u*u*(3-2*u);}
    static float phase(const Fighter& f){
        const float t=f.evadePhase();
        return t+(ease(t)-t)*(f.evade.roll?.40f:.28f);
    }
    void begin(float outgoing){elapsed=0;source=outgoing;}
    float step(float dt,bool entering,bool roll,bool fromGait,bool fromEvade,
               float span,float& outgoing){
        const float seconds=entering?(roll?.105f:.085f):(roll?.14f:.115f);
        elapsed=fminf(seconds,elapsed+fmaxf(dt,0));
        const float u=elapsed/seconds,alpha=ease(u);
        if(fromGait&&span>0){
            // Integrate the outgoing foot's fading cadence. A held launch
            // frame makes the trailing shoe slide along the sand.
            const float travel=elapsed*(1-u*u+.5f*u*u*u);
            const float cycle=source/span+gaitRate*travel;
            outgoing=(cycle-floorf(cycle))*span;
        }else if(fromEvade){
            outgoing=source+(span-source)*alpha;
        }
        return alpha;
    }
};
// The six combat portraits share the skull pins used for the king's speech.
// A combat collar is the last 32-sided neck_01 strip built in Armory.inl.
struct CastNeck {
    using Profile=Court::Throat;
    // Armory's top strip is a capped, tapered 32-gon. Seat the throat
    // inside that cap. Stretching it out to the 19.4 cm armour diameter
    // makes an upward-facing shelf with a strong grazing highlight.
    static constexpr float Seat=-.020f;
    static V collar(int i){
        const auto n=dir(Tau*i/Profile::Sides);
        return {.003f+.067f*n.x,.069f*n.y,Seat};
    }
    static V turn(V p,V axis){
        return axis*p.x+axis.right()*p.y+Up*p.z;
    }
    // Interpolating the endpoints in a straight line shortens the throat
    // on the inside of a turn. Untwist the rim, loft the skin, then restore
    // the yaw gradually along the neck. Keep both end rings pinned.
    struct Frame {
        V centre,undo,slice[Profile::Rows+1];
        Frame(V origin,float yaw):centre(origin),undo(dir(yaw)){
            for(int j=0;j<=Profile::Rows;++j)slice[j]=dir(-yaw*j/Profile::Rows);
        }
    };
    struct Pattern {
        V shape[Profile::Count]{},edge[Profile::Sides]{};
        Pattern(){
            for(int i=0;i<Profile::Sides;++i){
                const float a=Tau*i/Profile::Sides;
                edge[i]=collar(i);
                for(int j=0;j<=Profile::Rows;++j)
                    shape[Profile::offset(i,j)]=Profile::section({},{},dir(a),a,float(j)/Profile::Rows);
            }
        }
    };
    static const Pattern& pattern(){
        static const Pattern p;
        return p;
    }
    static V surface(int i,int row,V jaw,V straight,const Frame& frame){
        const float t=float(row)/Profile::Rows;
        const V local=mix(jaw,straight,t)+pattern().shape[Profile::offset(i,row)];
        return turn(local,frame.slice[row])+frame.centre*t;
    }
};

// Armory.inl::Separate stores left arm, head and left leg in their Zone
// slots, and the right thigh or ankle in slot 4. A right forearm hit
// cannot borrow the shield arm's cut, even when that cut already exists.
struct ImpactSite {
    static constexpr int RightLeg=4,Count=5;
    const char* bone;
    int slot;
    static constexpr ImpactSite select(int zone,bool right){
        if(zone==Arm)return right?ImpactSite{"lowerarm_r",-1}:ImpactSite{"lowerarm_l",Arm};
        if(zone==Leg)return right?ImpactSite{"calf_r",RightLeg}:ImpactSite{"calf_l",Leg};
        if(zone==Head)return {"head",Head};
        return {nullptr,-1};
    }
    template<typename Source> const Source* cut(const Source (&sites)[Count])const{
        return slot>=0&&slot<Count&&!sites[slot].Parent.IsNone()?&sites[slot]:nullptr;
    }
};
} // namespace Sand

#if !defined(BBAEBIUS_NECK_GEOMETRY_ONLY) && !defined(BBAEBIUS_IMPACT_ORIGIN_ONLY) && !defined(BBAEBIUS_EVADE_ONLY)
#include "CastMotion.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GroomAsset.h"
#include "GroomComponent.h"
#include "Impact.inl"

static UMaterialInterface* ArenaFinish(const TCHAR* Name);

template<class T> static T* Island(const FString& Name){
    FString Base,Leaf;
    Name.Split(TEXT("/"),&Base,&Leaf,ESearchCase::CaseSensitive,ESearchDir::FromEnd);
    auto* Item=LoadObject<T>(nullptr,*(FString(TEXT("/Game/Headland/"))+Name+TEXT(".")+Leaf));
    checkf(Item,TEXT("Required cast dependency %s missing. Run StageCast.py before cooking."),*Name);
    return Item;
}

#include "ShieldBody.inl"
// The head bone is hidden by Equip, but CastHead retains absolute scale.
// ProjectedJaw runs after the skeletal refresh on some frames. Sample once
// both updates have finished, before the world's render updates are sent.
// A weak delegate and weak component handles survive neither a wardrobe
// change nor a detached head. Never capture a reusable FPerformer.
struct FCombatThroat {
    using Join=Sand::CastNeck;
    using Profile=Join::Profile;
    TWeakObjectPtr<USkeletalMeshComponent> Body;
    TWeakObjectPtr<UProceduralMeshComponent> Portrait;
    FDelegateHandle Handle;
    ~FCombatThroat(){
        if(Handle.IsValid())FWorldDelegates::OnWorldPostActorTick.Remove(Handle);
    }
    Profile Pins;
    TArray<FVector> Points,Normals;
    TArray<FVector2D> UV;
    TArray<int32> Triangles;
    static Sand::V Metres(const FVector& P){
        return {float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};
    }
    bool Bind(UProceduralMeshComponent* Face){
        const auto* S=Face->GetProcMeshSection(0);
        if(!S||S->ProcVertexBuffer.Num()<478)return false;
        if(!Pins.fit(S->ProcIndexBuffer.Num(),
            [S](int I){return Metres(S->ProcVertexBuffer[I].Position);},
            [S](int I){return int(S->ProcIndexBuffer[I]);}))return false;
        Points.SetNumUninitialized(Profile::Count);
        Normals.SetNumUninitialized(Profile::Count);
        UV.SetNumUninitialized(Profile::Count);
        Triangles.Reserve(Profile::Sides*Profile::Rows*6);
        const FVector2D Cheek=S->ProcVertexBuffer[123].UV0;
        for(int I=0;I<Profile::Sides;++I){
            const auto Axis=Sand::dir(Sand::Tau*I/Profile::Sides);
            for(int J=0;J<=Profile::Rows;++J){
                const int A=Profile::offset(I,J);
                UV[A]=Cheek+FVector2D(.007*Axis.y,.010*(double(J)/Profile::Rows-.5));
                if(J==Profile::Rows)continue;
                const int B=Profile::offset(I+1,J),C=A+Profile::Sides,D=B+Profile::Sides;
                Triangles.Append({A,B,C,B,D,C});
            }
        }
        return true;
    }
    void Refresh(USkeletalMeshComponent* Skin,UProceduralMeshComponent* Face){
        if(Face->GetAttachParent()!=Skin)return;
        const auto* S=Face->GetProcMeshSection(0);
        if(!S||S->ProcVertexBuffer.IsEmpty())return;
        const auto Neck=Skin->GetSocketTransform(TEXT("neck_01"));
        const auto Skull=Skin->GetSocketTransform(TEXT("head"));
        const auto Relative=Skull.GetRotation().Inverse()*Neck.GetRotation();
        const auto Forward=Relative.UnrotateVector(FVector::ForwardVector);
        const auto Local=[&](Sand::V V){
            return Metres(Skull.InverseTransformPositionNoScale(
                Neck.TransformPositionNoScale(WorldPoint(V))));
        };
        const Join::Frame Frame(Local(Sand::Up*Join::Seat),float(FMath::Atan2(Forward.Y,Forward.X)));
        const auto Vertex=[S](int I){return Metres(S->ProcVertexBuffer[I].Position);};
        for(int I=0;I<Profile::Sides;++I){
            const auto Jaw=Pins.ring[I].sample(Vertex);
            const auto Straight=Join::turn(Local(Join::pattern().edge[I])-Frame.centre,Frame.undo);
            for(int J=0;J<=Profile::Rows;++J)
                Points[Profile::offset(I,J)]=WorldPoint(Join::surface(I,J,Jaw,Straight,Frame));
        }
        for(int I=0;I<Profile::Sides;++I)for(int J=0;J<=Profile::Rows;++J){
            const auto Across=Points[Profile::offset(I+1,J)]-Points[Profile::offset(I-1,J)];
            const auto Vertical=Points[Profile::offset(I,FMath::Max(J-1,0))]-
                Points[Profile::offset(I,FMath::Min(J+1,Profile::Rows))];
            Normals[Profile::offset(I,J)]=(Across^Vertical).GetSafeNormal();
        }
        if(!Face->GetProcMeshSection(1)){
            Face->SetMaterial(1,Face->GetMaterial(0));
            Face->CreateMeshSection(1,Points,Triangles,Normals,UV,
                TArray<FColor>(),TArray<FProcMeshTangent>(),false);
        }else Face->UpdateMeshSection(1,Points,Normals,UV,TArray<FColor>(),TArray<FProcMeshTangent>());
    }
    void EndPose(UWorld* W,ELevelTick,float){
        auto* Skin=Body.Get();
        auto* Face=Portrait.Get();
        if(Skin&&Face&&Skin->GetWorld()==W&&Skin->IsRegistered()&&Face->IsRegistered())
            Refresh(Skin,Face);
    }
    static TSharedPtr<FCombatThroat> Attach(USkeletalMeshComponent* Skin,UProceduralMeshComponent* Face){
        auto Fit=MakeShared<FCombatThroat>();
        if(!Fit->Bind(Face)){
            UE_LOG(LogTemp,Warning,TEXT("Combat neck cannot bind the current portrait"));
            return nullptr;
        }
        Fit->Body=Skin;
        Fit->Portrait=Face;
        Fit->Refresh(Skin,Face);
        Fit->Handle=FWorldDelegates::OnWorldPostActorTick.AddSP(Fit,&FCombatThroat::EndPose);
        return Fit;
    }
};

struct FPerformer {
    TSharedPtr<FCombatThroat> CombatNeck;
    FShieldBody GroundShield;
    FGearFeet Contacts;
    USkeletalMeshComponent* Skin=nullptr;
    UGroomComponent* Hair=nullptr;
    UMaterialInstanceDynamic* Locks=nullptr;
    UCastMotion* Pose=nullptr;
    struct FSource { FName Parent;FVector Offset=FVector::ZeroVector; };
    FSource Wounds[Sand::ImpactSite::Count]{};
    FVector ImpactLocation(int Zone,const Sand::Fighter& F,bool Right=false) const {
        const auto Site=Sand::ImpactSite::select(Zone,Right);
        if(const auto* Cut=Site.cut(Wounds))
            return Skin->GetSocketTransform(Cut->Parent).TransformPosition(Cut->Offset);
        if(Site.bone){
            const FVector Pivot=Skin->GetSocketLocation(FName(Site.bone));
            return Zone==Sand::Head?Pivot+WorldPoint(F.face)*.085:Pivot;
        }
        return FMath::Lerp(Skin->GetSocketLocation(TEXT("spine_01")),Skin->GetSocketLocation(TEXT("neck_01")),.57)+
            WorldPoint(F.face)*.155;
    }
    bool Extra=false,Foot=false;
    float Saddle=0;
    bool Fallen=false,Arm=false,Leg=false,OtherLeg=false,Head=false;
    int32 Style=-1,Equipment=0;
    Sand::School Kit=Sand::School::Open;
    bool Ally=false;
    float Pain=0,LastFlash=0,Cycle=0;
    Sand::FootCadence Cadence;
    Sand::EvadeBlend Evasion;
    enum EAct { Idle,Walk,Jog,Run,Cut,Lunge,Heavy,Block,Roll,Hurt,Dash };
    void Init(UWorld* W,int32 Outfit){
        Style=Outfit;
        AActor* Owner=W->SpawnActor<AActor>();
        Skin=NewObject<USkeletalMeshComponent>(Owner);
        Owner->SetRootComponent(Skin);
        auto* Model=Extra?LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/BBAEBIUS/Generated/SK_Levy.SK_Levy")):nullptr;
        if(!Model)Model=Island<USkeletalMesh>(TEXT("Cast/Littoral41/SK_Minwoo"));
        Skin->SetSkeletalMeshAsset(Model);
        Skin->SetCollisionProfileName(TEXT("Ragdoll"));
        Skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if(!Extra)Skin->SetPhysicsAsset(MakeImpactRig(Model,Skin),true);
        else Skin->SetForcedLOD(Model->GetLODNum());
        Skin->SetAnimInstanceClass(UCastMotion::StaticClass());
        Skin->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        Skin->SetBoundsScale(1.4f);
        Skin->RegisterComponent();
        Pose=CastChecked<UCastMotion>(Skin->GetAnimInstance());
        for(const TCHAR* Name:{TEXT("idle"),TEXT("walk"),TEXT("jog"),TEXT("run"),TEXT("attack"),TEXT("attack2"),
            TEXT("attack3"),TEXT("guard"),TEXT("roll"),TEXT("hurt"),TEXT("dash")}){
            FString Root=Pose->Takes.Num()<4?TEXT("Cast/Portrait24/"):TEXT("Cast/Littoral41/");
            Pose->Takes.Add(Island<UAnimSequence>(Root+TEXT("A_Minwoo_")+Name));
        }
        if(Style<0){
            Hair=NewObject<UGroomComponent>(Owner);
            Hair->SetupAttachment(Skin,TEXT("head"));
            const FMatrix Ref=Model->GetComposedRefPoseMatrix(Skin->GetBoneIndex(TEXT("head")));
            Hair->SetRelativeTransform(FTransform(Ref).Inverse());
            Hair->AttachmentName=TEXT("head");
            Hair->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Hair->SimulationSettings.bOverrideSettings=true;
            Hair->SimulationSettings.SolverSettings.bEnableSimulation=false;
            Hair->SetGroomAsset(Island<UGroomAsset>(TEXT("Cast/G_Portrait29")));
            Hair->SetScatterSceneLighting(false);
            if(auto* Fiber=ArenaFinish(TEXT("M_ArenaLocks"))){
                Locks=UMaterialInstanceDynamic::Create(Fiber,Hair);
                const int Slots=FMath::Max(1,Hair->GetNumMaterials());
                for(int I=0;I<Slots;++I)Hair->SetMaterial(I,Locks);
                UE_LOG(LogTemp,Display,TEXT("ARENA_GROOM strands=1 materials=%d"),Slots);
            }
            Hair->RegisterComponent();
            Hair->AddTickPrerequisiteComponent(Skin);
        }
        int Cards=Skin->GetMaterialIndex(TEXT("Locks"));
        if(Cards>=0)for(int L=0;L<Model->GetLODNum();L++)Skin->ShowMaterialSection(Cards,Cards,false,L);
        static bool First=true;
        if(First){
            First=false;
            for(int I=0;I<19;I++){
                auto T=FTransform(Model->GetComposedRefPoseMatrix(I));
                UE_LOG(LogTemp,Display,TEXT("RIG %d %s %s %s"),I,*Skin->GetBoneName(I).ToString(),*T.GetLocation().ToString(),*T.Rotator().ToString());
            }
            for(auto N:Skin->GetMaterialSlotNames())UE_LOG(LogTemp,Display,TEXT("CAST SLOT %s"),*N.ToString());
        }
        {
            auto Dye=[this](const TCHAR* Slot,const TCHAR* Path,FLinearColor Tint){
                int32 Part=Skin->GetMaterialIndex(Slot);
                if(Part==INDEX_NONE)return;
                auto* Surface=LoadObject<UMaterialInterface>(nullptr,Path);
                if(Surface)if(auto* MI=Skin->CreateDynamicMaterialInstance(Part,Surface))
                    MI->SetVectorParameterValue("Variation",Tint);
            };
            int Portrait=Style>=10?(5*(Style-10)+3)%6:FMath::Max(0,Style)%6;
            FLinearColor Complexion[]={{.91f,.76f,.66f},{.74f,.54f,.47f},{.24f,.16f,.15f},
                {.64f,.43f,.37f},{.49f,.32f,.27f},{.52f,.39f,.31f}};
            FLinearColor Cloth[]={{.46f,.17f,.115f},{.86f,.65f,.38f},{.27f,.33f,.42f},
                {.61f,.53f,.38f},{.31f,.13f,.145f},{.24f,.31f,.24f},{.93f,.91f,.79f}};
            if(Style>=0){
                const TCHAR* BodySurface=TEXT("/Game/BBAEBIUS/Generated/M_SkinShade.M_SkinShade");
                Dye(TEXT("Skin"),BodySurface,Complexion[Portrait]);
                // Face includes the trapezius above the straps. Hiding the material
                // removes the shoulder too. Keep those vertices and match the body.
                if(Style<10&&!Extra&&!(Equipment&8))Dye(TEXT("Face"),BodySurface,Complexion[Portrait]);
            }
            const TCHAR* Linen=TEXT("/Game/BBAEBIUS/Generated/M_ClothShade.M_ClothShade");
            Dye(TEXT("Weave"),Linen,(Equipment&8)?FLinearColor(.123f,.012f,.046f):Style<0?FLinearColor(.28f,.043f,.024f):Cloth[Style%7]);
            if(!Extra){
                Dye(TEXT("Shorts"),Linen,Style<0?FLinearColor(.205f,.042f,.022f):FLinearColor(.102f,.066f,.039f));
                Dye(TEXT("Sash"),Linen,Style<0?FLinearColor(.38f,.075f,.028f):FLinearColor(.21f,.085f,.035f));
            }
        }
        if(Style<10)Equip();
        // The king has his own tunic opening and speech fit in FCourtPerformance.
        if(CastHead&&!Extra&&!(Equipment&8))CombatNeck=FCombatThroat::Attach(Skin,CastHead);
    }
    void Equip();
    void Separate(FName Bone,Sand::V Push);
    int Pieces=0;
    void Weapons(const Sand::Fighter& F,const Sand::Fighter& Enemy,const Sand::Relic& ShieldDrop);
    UProceduralMeshComponent *CastHead=nullptr,*Sword=nullptr,*Shield=nullptr,*Helm=nullptr;
    void Update(UWorld* W,const Sand::Fighter& F,int Costume,float Time,float Dt,bool Title,int Gear,
                const Sand::RideDrive& Balance={}){
        if(!Skin || Costume!=Style || Gear!=Equipment || Kit!=F.school || Ally!=(F.slot>=5) || (F.hp>0 && (Fallen || (Foot&&!F.ankle) || (Arm&&!F.severed)||(Leg&&!F.legLost)))){
            if(Skin)Skin->GetOwner()->Destroy();
            bool InCrowd=Extra;float Height=Saddle;
            *this=FPerformer();Extra=InCrowd;Saddle=Height;
            Equipment=Gear;Kit=F.school;Ally=F.slot>=5;
            Init(W,Costume);
        }
        if(Fallen)return;
        using namespace Sand;
        auto Face=WorldPoint(F.face).Rotation();
        // Leave the mounted root in place for the first frame of ragdoll.
        // A forced dismount must not teleport a dying rider to the ground.
        const bool OffHorse=F.hp<=0&&Pose->Seat>.5f;
        if(!OffHorse){
            // Lift only the visual root. The fall and its horizontal
            // displacement already come from the combat substeps.
            const float Height=Saddle+100.f*F.launchHeight();
            Skin->SetWorldLocationAndRotation(WorldPoint(F.p)+FVector(0,0,Height),Face);
        }
        Pose->Crawl=F.trauma.low;
        Pose->Tilt=F.prone()?0:F.trauma.orientation==2?3.14159f:F.trauma.orientation==3?1.5708f:F.trauma.orientation==4?-1.5708f:0;
        Pose->Labor=F.trauma.fatigue+.65f*(1-F.breath*.01f);
        Pose->Flinch=F.trauma.dizzy;
        Pose->Crawl=Pose->Crawl*Pose->Crawl*(3-2*Pose->Crawl);
        Pose->Drag=sinf(Time*6.2f);
        const bool Seated=F.mounted&&F.hp>0&&!F.legLost&&!F.bothLegsLost&&!F.ankle;
        Pose->Seat=Seated?1.f:0.f;
        Pose->Drive=Seated?Balance:Sand::RideDrive{};
        Pose->Lean=Sand::cap(F.speed/15);
        auto Lose=[&](bool New,bool& Old,FName Bone){
            if(New&&!Old){Old=true;Separate(Bone,F.push);Skin->HideBoneByName(Bone,PBO_None);}
        };
        Lose(F.ankle,Foot,F.rightFoot?"foot_r":"foot_l");
        Lose(F.severed,Arm,"upperarm_l");Lose(F.legLost,Leg,"thigh_l");
        Lose(F.bothLegsLost,OtherLeg,"thigh_r");
        if(F.headLost&&!Head&&CombatNeck){
            CombatNeck.Reset();
            if(CastHead)CastHead->ClearMeshSection(1);
        }
        Lose(F.headLost,Head,"head");
        if(F.hp<=0){
            Fallen=true;
            Pose->Body={};Pose->Cue={};
            Pose->Weight=Pose->Stride=Pose->Flinch=0;
            Skin->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            Skin->SetAllBodiesSimulatePhysics(true);
            Skin->SetSimulatePhysics(true);
            Skin->SetAllBodiesPhysicsBlendWeight(1.f);
            if(Foot)Skin->SetAllBodiesBelowPhysicsDisabled(F.rightFoot?"foot_r":"foot_l",true);
            if(Head)Skin->SetAllBodiesBelowPhysicsDisabled("head",true);
            if(Arm)Skin->SetAllBodiesBelowPhysicsDisabled("upperarm_l",true);
            if(Leg)Skin->SetAllBodiesBelowPhysicsDisabled("thigh_l",true);
            if(OtherLeg)Skin->SetAllBodiesBelowPhysicsDisabled("thigh_r",true);
            Skin->WakeAllRigidBodies();
            const FVector Push=WorldPoint(F.push.len()>.1f?F.push:F.face*(-1));
            const double Drive=F.trauma.kick;
            FVector Carry=WorldPoint(F.trauma.arrival).GetClampedToMaxSize(540.);
            Skin->SetAllPhysicsLinearVelocity(Push*(1.65*Drive)+Carry*.65+FVector(0,0,38));
            FName Bone=F.lastZone==Sand::Head&&!Head?"head":F.lastZone==Sand::Leg&&!OtherLeg?"thigh_r":"spine_01";
            Skin->AddImpulse(Push*(2.8*Drive)+FVector(0,0,40),Bone,true);
            if(F.headLost||F.bothLegsLost){
                // The pelvis drops first. Preserve momentum without driving missing joints.
                Skin->AddImpulse(FVector(0,0,-145),TEXT("pelvis"),true);
                if(!Leg)Skin->AddImpulse(-Skin->GetForwardVector()*56,TEXT("calf_l"),true);
                if(!OtherLeg)Skin->AddImpulse(-Skin->GetForwardVector()*56,TEXT("calf_r"),true);
            }
            UE_LOG(LogTemp,Display,TEXT("IMPACT bodies=%d sim=%d hip=%.2f"),Skin->Bodies.Num(),Skin->IsSimulatingPhysics("pelvis"),Skin->GetSocketLocation("pelvis").Z);
            return;
        }
        if(F.flash>LastFlash)Pain=.36f;
        LastFlash=F.flash;Pain=FMath::Max(0.f,Pain-Dt);
        if(!Extra)Pose->Body=Sand::BodyReaction::derive(F,Time,Pain);
        float T=Time+(Style>=0?1.32f:0);
        auto ShieldStep=Pose->Cue.guard;
        const bool GuardRig=!Title&&(F.block||ShieldStep.weight>0)&&
            Skin->GetSkeletalMeshAsset()->GetRefSkeleton().GetNum()==65;
        ShieldStep.update(F,Dt,Pose->Takes[Block]->GetPlayLength(),Block,GuardRig,Pain);
        int Act=Idle;
        float U=-1;
        if(F.evading()){Act=F.evade.roll?Roll:Dash;U=EvadeBlend::phase(F);}
        else if(F.swing||F.charging){
            Act=F.move==Thrust||F.move==Bash?Lunge:(F.force>.48f||F.weapon||F.move==Smash)?Heavy:Cut;
            float Contact=Act==Heavy?11.f/24:8.f/17;
            U=F.swing?(F.swing>.38f?Contact*cap(1-(F.swing-.38f)/F.wind):Contact+(1-Contact)*cap(1-F.swing/.38f)):F.charging*.22f;
        }else if(Pain>0||F.stun||F.knock||F.broken){
            Act=Hurt;U=Pain>0?1-Pain/.36f:.55f+.07f*sinf(T*7);
        }else if((F.block&&!ShieldStep.moving)||F.recoil)Act=Block;
        else if(!F.mounted && F.speed>.12f)Act=F.speed<1.6f?Walk:F.speed<3.6f?Jog:Run;
        const float Span=Pose->Takes[Act]->GetPlayLength();
        const bool Evading=Act==Roll||Act==Dash;
        const bool Repeat=Evading&&Pose->Current==Act&&Pose->At>U*Span+.001f;
        if(Pose->Current!=Act||Repeat){
            Pose->From=Pose->At;Pose->Previous=Pose->Current;
            Pose->Current=Act;Pose->Mix=0;
            Evasion.begin(Pose->From);
            if(Act>Run||Pose->Previous>Run)Cycle=0;
        }
        const bool Leaving=Pose->Previous==Roll||Pose->Previous==Dash;
        if(Pose->Mix<1&&(Evading||(Leaving&&Act<=Run))){
            const bool WasMoving=Pose->Previous>=Walk&&Pose->Previous<=Run;
            Pose->Mix=Evasion.step(Dt,Evading,(Evading?Act:Pose->Previous)==Roll,WasMoving,
                Leaving,Pose->Takes[Pose->Previous]->GetPlayLength(),Pose->From);
        }else Pose->Mix=cap(Pose->Mix+Dt*(Act>=Cut?16:8));
        const bool Moving=Act>=Walk&&Act<=Run;
        const float Rate=Cadence.rate(F,Dt,Span,Moving);
        if(Moving)Evasion.gaitRate=dot(F.face,F.stride)<-.2f?-Rate:Rate;
        if(U<0){
            Cycle=FootCadence::advance(Cycle,Dt*Rate,F,Moving);U=Cycle;
            // Both sides of a gait transition keep stepping. Freezing the
            // outgoing foot for a whole blend used to stall each acceleration.
            if(Moving&&Pose->Mix<1&&Pose->Previous>=Walk&&Pose->Previous<=Run)
                Pose->From=Cycle*Pose->Takes[Pose->Previous]->GetPlayLength();
        }
        Pose->At=Act==Block&&ShieldStep.take==Block?ShieldStep.at:cap(U)*Span;
        Pose->Cue=Title?Sand::PerformanceCue{}:Sand::PerformanceCue::actor(F,Style<0?0:Style,
            F.speed>.12f&&Moving,Cycle);
        Pose->Cue.guard=ShieldStep;
        // Keep the weapon-side hand active after losing the shield arm.
        // The shield-side solve independently checks the missing limb.
        const float Ready=(!Title&&Act<=Run&&!F.block&&!Leg&&!F.prone()&&(!Extra||!Arm))?
            (Act==Idle?.85f:Act==Walk?.61f:Act==Jog?.54f:.48f):0;
        Pose->Stride=FMath::FInterpConstantTo(Pose->Stride,F.mounted&&Act==Idle?1.f:Ready,Dt,Act>=Cut||ShieldStep.moving?15:5);
        const bool Brace=!Arm && (F.block || F.recoil>.02f || (F.move==Bash && F.swing>.27f));
        const float LiftTarget=F.block?(F.guardZone==Sand::Head?19.f:F.guardZone==Sand::Leg?-44.f:0.f):0.f;
        Pose->GuardLift=FMath::FInterpConstantTo(Pose->GuardLift,LiftTarget,Dt,210.f);
        Pose->Weight=FMath::FInterpConstantTo(Pose->Weight,Brace?1.f-.24f*F.trauma.grip:0.f,Dt,Brace?18:6);
        Pose->Down=F.prone()?0:F.legLost?.43f:.23f*F.trauma.limp*(.5f+.5f*sinf(F.step));
        if(Arm)Pose->Weight=0;
        if(Pose->Body.oneLeg||Seated)Pose->Down=0;
        if(Extra)return;
        Skin->SetMorphTarget("Winter",Style<0?0:.84f);
        for(FName N:{FName("FoldL"),FName("FoldR")})Skin->SetMorphTarget(N,.88f);
    }
};
#endif // UE performer
