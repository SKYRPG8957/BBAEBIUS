#include "WetEdge.h"

// Section zero is the physical weapon. Section one is an opaque,
// non-colliding film, rebuilt only when the transfer pattern changes.
struct FSteelPrint {
    using Part=UProceduralMeshComponent;
    using V=Sand::V;
    using Touch=Sand::Fighter::Touch;
    TWeakObjectPtr<Part> Owner,Grip,Tip;
    unsigned Bout=0;
    Sand::WetEdge Surface;
    float Curvature=0;
    FTransform Previous=FTransform::Identity;
    bool Last=false;

    static void Clear(Part* Item){
        if(IsValid(Item)&&Item->GetNumSections()>1)Item->ClearMeshSection(1);
    }
    void Reset(){
        if(Bout){Clear(Owner.Get());Clear(Grip.Get());Clear(Tip.Get());}
        *this=FSteelPrint{};
    }
    int Paint(Part* Item,FVector Centre)const{
        if(!IsValid(Item))return 0;
        const auto* Section=Item->GetProcMeshSection(0);
        if(!Section||!Section->bSectionVisible){Clear(Item);return 0;}
        // ForgePiece and the two fracture sections retain their unshared
        // triangle vertices. Work in the original steel frame until upload.
        const auto& Buffer=Section->ProcVertexBuffer;
        Sand::Mesh Film;
        auto P=[&](int I){return FFallingWeapon::Point(Buffer[I].Position+Centre);};
        for(int I=0;I+2<Buffer.Num();I+=3){
            const FVector N=Buffer[I].Normal+Buffer[I+1].Normal+Buffer[I+2].Normal;
            Surface.coat(Film,P(I),P(I+1),P(I+2),{float(N.X),float(N.Y),float(N.Z)});
        }
        if(!Film.size){Clear(Item);return 0;}
        const V Shift=FFallingWeapon::Point(Centre);
        for(int I=0;I<Film.size;++I)Film.data[I].p=Film.data[I].p-Shift;
        FillForgedSection(Item,NAME_None,Film,0,1);
        Item->SetMaterial(1,Item->GetMaterial(0));
        return Film.size;
    }
    void Step(FPerformer& Cast,const Sand::Fighter& F,unsigned Round,float Dt,
              Sand::ImpactFlow& Flow,int Index,float Floor,float Rain,
              const Touch* Hit,int Piece,bool Stance){
        auto* Item=Cast.Sword;
        if(Bout&&(Round!=Bout||Owner.Get()!=Item||!IsValid(Item)))Reset();
        if(!IsValid(Item)||(!Bout&&(!Hit||!Sand::WetEdge::cut(*Hit))))return;
        const auto Pose=Item->GetComponentTransform();
        auto Local=[&](V A){return FFallingWeapon::Point(Pose.InverseTransformVectorNoScale(WorldPoint(A)));};
        auto& Split=Cast.WeaponView;
        auto* Hand=Split.GripPart();
        auto* Head=Split.TipPart();
        // A droplet inherits the velocity of its own position on the blade,
        // not just the root velocity. Once detached it falls in world space.
        const bool Moving=Last&&Dt>.00001f&&Dt<.15f&&Item->IsVisible()&&!Hand&&!Head&&
            (Previous.GetLocation()-Pose.GetLocation()).SizeSquared()<110.*110.;
        auto Drip=[&](V P,float Ink,int Order){
            if(!Moving)return;
            const auto Q=WorldPoint(P);
            const V A=FFallingWeapon::Point(Pose.TransformPosition(Q));
            const V B=FFallingWeapon::Point(Previous.TransformPosition(Q));
            const V Speed=(A-B)*(1.f/Dt);
            if(A.z<Floor+.028f||Speed.len()>46.f)return;
            const V Throw=Speed*(.72f*Sand::cap(6.f/FMath::Max(.01f,Speed.len())));
            Flow.drop(Index,A,Throw-Sand::Up*.14f,Floor,(.012f+.012f*Ink)*(Order%2?.78f:1.f),.021f);
        };
        bool Changed=Surface.step(Dt,Rain,Local(Sand::Up*(-1)),Drip);
        if(Hit){
            const V Travel=Stance?Hit->incoming:Hit->measured.relative;
            if(Surface.press(F.edgeSchool(),Sand::BladeMount::mace(Cast.Equipment,Cast.Style),
                             Piece,*Hit,Local(Travel),Stance,F.gear.weaponBroken)){
                Bout=Round;Owner=Item;Changed=true;
            }
        }
        if(!Bout)return;
        const float Bent=Split.BendCm();
        Changed|=Grip.Get()!=Hand||Tip.Get()!=Head||FMath::Abs(Curvature-Bent)>.09f;
        if(Changed){
            Grip=Hand;Tip=Head;Curvature=Bent;
            int Painted=Paint(Item,FVector::ZeroVector);
            if(Hand)Painted+=Paint(Hand,Split.SurfaceOrigin(false));
            if(Head)Painted+=Paint(Head,Split.SurfaceOrigin(true));
#if !UE_BUILD_SHIPPING
            if(Hit&&FParse::Param(FCommandLine::Get(),TEXT("ArenaJetStats"))){
                UE_LOG(LogTemp,Display,TEXT("STEEL_PRINT owner=%d touch=%u part=%d depth=%.3f edge=%.3f prints=%u vertices=%d"),
                    Index,Hit->serial,Piece,Hit->depth,Hit->measured.blade,Surface.serial,Painted);
            }
#else
            (void)Painted;
#endif
        }
        Last=true;Previous=Pose;
    }
};
