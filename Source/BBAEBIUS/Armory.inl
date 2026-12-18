#include "GladiatorGear.h"
#include "Performance.h"
#include "FallingBlade.h"
#include "CourtPerformance.h"
#include "BossEntrance.h"

namespace Sand {
// World metres, local +Z along the weapon. The origin is the component
// attached to hand_r, including its authored socket offset.
struct BladeMount {
    V origin{},x{},z{};
    bool ready=false;
    static bool mace(int gear,int style){return (gear&16)||style==1||style==4;}
    static AttackMotion motion(const Fighter& f,int style,const PerformanceCue& cue){
        // C02 slide cuts use Low. A stationary Trip and prone cuts share
        // that line but keep their own pitch.
        const bool slide=cue.attack==AttackMotion::Line::Low&&f.move!=Trip&&!f.prone();
        return AttackMotion::pose(f,style<0?0:style,slide,cue.kick);
    }
    V world(V p)const{return origin+x*p.x+cross(z,x)*p.y+z*p.z;}
    static constexpr float Palm=.048f+.005f;
    // BossEntrance::bind supplies a non-combat take. A normal walking cue has
    // mass, a combat cut has an attack line and a live guard has a guard take.
    template<class Pose>
    static float showcase(const Fighter& f,int style,const Pose& pose){
        using B=BossEntrance;
        const auto& cue=pose.Cue;
        if(style<0||f.swing||f.charging||f.throwing!=Throw::None||f.mounted||f.recoil||
           f.dodge||f.hp<=0||f.headLost||f.trauma.ending!=Condition::Active||f.stun||f.knock||
           f.broken||f.severed||f.prone()||f.trauma.falling()||
           cue.attack!=AttackMotion::Line::None||cue.guard.take>=0)return 0;
        const int now=pose.Current,prev=pose.Previous;
        if(now==B::Walk&&prev==B::Idle&&cue.clip==7&&cue.loop&&cue.mass==0)return 1;
        if(prev==B::Walk&&now==B::Guard&&f.block&&cue.clip<0&&
           fabsf(pose.Stride-.85f*(1-pose.Weight))<.00001f&&
           (fabsf(pose.GuardLift-15*pose.Weight)<.00001f||
            fabsf(pose.GuardLift+8*pose.Weight)<.00001f))return 1;
        if(prev==B::Walk&&!f.block&&((now==B::Cut&&(cue.clip==10||cue.clip==11))||
           (now==B::Lunge&&cue.clip==13)||(now==B::HeavyCut&&cue.clip==12)))return 1;
        // On return, bind raises Stride with the same .31 s ease as Mix.
        if(now==B::Idle&&prev>=B::Cut&&prev<=B::Guard&&cue.clip<0&&!f.block&&
           fabsf(pose.Stride-.85f*pose.Mix)<.00001f)return 1-cap(pose.Mix);
        return 0;
    }
    static BladeMount present(const Fighter& f,V pivot,V hand,V other,float weight,float stride){
        V front=f.face;
        const School kit=f.school;
        if(!(weight>0&&weight<=1)||!std::isfinite(stride)||!finite(f.p)||!finite(pivot)||!finite(other)||
           !(hand.len()>.99f&&hand.len()<1.01f)||!(front.len()>.99f&&front.len()<1.01f)||
           fabsf(front.z)>.001f)return {};
        front=front.unit();
        hand=hand.unit();
        // ClaspR runs along wrist X. When the captured wrist rolls behind
        // the shoulder, keep the point in front without reversing the haft.
        FallingBlade::Frame local;
        FallingBlade::weapon(local,kit,f.weapon!=0);
        if(!(local.blade.radius>0))return {};
        const float grip=dot(pivot-f.p,front);
        float minimum=-.32f;
        for(int i=0;i<=local.extras;++i){
            const auto e=local.edge(i);
            minimum=fmaxf(minimum,(.10f+fabsf(e.b.y)+e.radius-grip)/e.b.z);
        }
        const float ahead=dot(hand,front);
        if(minimum>=1)return {};
        if(ahead<minimum){
            const V tangent=hand-front*ahead;
            hand=front*minimum+(tangent.len()>.001f?tangent.unit():Up)*sqrtf(1-sq(minimum));
        }
        const bool pole=kit==School::Hoplomachus||kit==School::Retiarius;
        const V idle=pole?front*.75f+front.right()*.3f+Up*.36f:
                          front*.8f+front.right()*.33f+Up*(-.47f+stride*.82f);
        BladeMount out;
        out.origin=pivot;out.z=mix(idle.unit(),hand,weight).unit();
        if(!out.align(front))return {};
        const V side=front.right();
        // Keep the idle roll reference until the blade nearly parallels
        // the actor's side. There the projected side becomes singular.
        const float across=dot(side,out.z);
        const V rest=(side-out.z*across).unit();
        out.x=mix(rest,out.x,cap((fabsf(across)-.85f)/.13f)).unit();
        if(!(out.x.len()>.99f)||!out.clear(local,other))return {};
        out.ready=true;
        return out;
    }
    static BladeMount solve(const Fighter& f,const AttackMotion& motion,bool blunt,V pivot,V other){
        if(motion.line==AttackMotion::Line::None||motion.line==AttackMotion::Line::Shield||
           !finite(pivot)||(!f.severed&&!finite(other))||!finite(motion.axis)||
           !(motion.axis.len()>.99f&&motion.axis.len()<1.01f))return {};
        const V look{f.face.x,f.face.y,0};
        const V front=look.len()>.001f?look.unit():V{1,0,0};
        FallingBlade::Frame local;
        FallingBlade::weapon(local,f.school,blunt);
        if(!(local.blade.radius>0))return {};
        BladeMount out;
        out.origin=pivot;out.z=motion.axis.unit();
        if(f.mounted)out.z=flankCut(f,front,pivot,out.z,local);
        const bool club=f.school==School::Open&&blunt;
        if(!f.severed&&!out.avoid(local,other,front,club))return {};
        if(!out.align(front)||(!f.severed&&!out.clear(local,other)))return {};
        out.ready=true;
        return out;
    }
    // Keep the authored wind-up and recovery. Pass a downward strike on the
    // weapon side of the War Horse's jaw, not across the horse's neck.
    static V flankCut(const Fighter& f,V front,V pivot,V axis,const FallingBlade::Frame& local){
        if(!f.swing||!f.mounted||f.saddleAim.high)return axis;
        auto ease=[](float t){t=cap(t);return t*t*(3-2*t);};
        const V side=front.right(),grip=pivot-f.p;
        const float height=grip.z;
        const float t=AttackMotion::ContactAt-f.swing;
        const float down=ease((t+f.wind)/fmaxf(.01f,.8f*f.wind))*ease(f.swing/.20f);
        const float span=fmaxf(.50f,local.edge(local.extras).b.z);
        const float lower=cap(atan2f(1.45f-height,.90f*span),-.85f,-.16f);
        const float pitch=asinf(cap(axis.z,-1,1));
        const float dip=cap(pitch+down*(lower-.12f*pitch),-1.31f,1.31f);
        const float y=dot(grip,side);
        const float reach=fmaxf(.40f,1.73f-dot(grip,front));
        const float jaw=cap(atan2f(.30f-y,reach),-.46f,.70f);
        const float target=cap(atan2f(f.saddleAim.lateral-y,span),-.32f,.69f);
        const float yaw=atan2f(dot(axis,side),dot(axis,front))+target*down;
        const float turn=fminf(1.40f,jaw+.12f*log1pf(expf((yaw-jaw)/.12f)));
        return ((front*cosf(turn)+side*sinf(turn))*cosf(dip)+Up*sinf(dip)).unit();
    }
    // FRotationMatrix::MakeFromZX uses the vertical projection for the
    // local X axis. Test the equipped shield's actual Chaos support points
    // in centimetres. A tilt about the retained grip leaves its socket fixed.
    template<class Points>
    static float shieldTilt(float height,float pitch,const Points& hull){
        constexpr float limit=1.51f;
        if(height>70||pitch>=limit)return pitch;
        auto clears=[&](float a){
            const float vertical=cosf(a),outward=sinf(a);
            for(const auto& p:hull)
                if(height+float(p.X)*vertical+float(p.Z)*outward<1.6f)return false;
            return true;
        };
        if(clears(pitch))return pitch;
        float lo=pitch,hi=limit;
        for(int i=0;i<11;++i){
            const float mid=(lo+hi)*.5f;
            if(clears(mid))hi=mid;else lo=mid;
        }
        return hi;
    }
    // Do not drive the point through the floor while the owner stands up.
    static V clearTip(const Fighter& f,bool blunt,float height,V axis){
        FallingBlade::Frame shape;
        FallingBlade::weapon(shape,f.school,blunt);
        if(!(shape.blade.radius>0))return axis;
        axis=axis.unit();
        float minimum=-1.f;
        for(int i=0;i<=shape.extras;++i){
            const auto edge=shape.edge(i);
            const float depth=.018f+edge.radius+fmaxf(fabsf(edge.a.y),fabsf(edge.b.y))-height;
            minimum=fmaxf(minimum,depth/(depth>0?edge.a.z:edge.b.z));
        }
        if(axis.z>=minimum)return axis;
        const V planar{axis.x,axis.y,0};
        const float tilt=cap(minimum,-.99f,.99f);
        return (planar.len()>.001f?planar.unit():f.face)*sqrtf(1-sq(tilt))+Up*tilt;
    }
private:
    static bool finite(V p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
    bool avoid(const FallingBlade::Frame& local,V other,V front,bool club){
        const V span=other-origin;
        const float d=span.len(),haft=Palm+(club?.025f:.021f)+.0001f;
        if(!(d>haft))return false;
        const V to=span*(1/d);
        float limit=sqrtf(1-sq(haft/d));
        // At axial distance t the wrist clears a section of radius r if
        // d*d + t*t - 2*d*t*cos(angle) >= r*r. Minimise the cosine bound
        // over each finite section. A wide head never extends to the grip.
        for(int i=0;i<=local.extras;++i){
            const auto e=local.edge(i);
            const float width=club?.137f:e.radius+fmaxf(fabsf(e.a.y),fabsf(e.b.y));
            const float r=Palm+width+.0001f;
            const float t=cap(sqrtf(fmaxf(0,d*d-r*r)),e.a.z,e.b.z);
            limit=fminf(limit,(d*d+t*t-r*r)/(2*d*t));
        }
        const float along=dot(z,to);
        if(along<=limit)return true;
        const float sine=sqrtf(1-sq(limit));
        V tangent=z-to*along;
        // A nearly centred thrust can pass from below the wrist to above
        // in one tick. Guide it around the sword side through the crossing.
        const V side=front.right();
        const V away=side-to*dot(side,to);
        const float depth=cap((along-limit)/fmaxf(.0001f,1-limit));
        tangent=tangent+away*(depth*sine);
        if(tangent.len()<.0001f)tangent=cross(fabsf(to.z)<.9f?Up:front,to);
        z=(to*limit+tangent.unit()*sine).unit();
        return true;
    }
    bool align(V front){
        // Carry the lateral axis by the shortest rotation from forward to
        // the cut. Projecting the old side onto a sideways cut can flip it.
        const V side=front.right();
        const float d=1+dot(front,z);
        if(!(d>.001f))return false;
        x=(side-(front+z)*(dot(side,z)/d)).unit();
        return finite(x)&&x.len()>.99f;
    }
    bool clear(const FallingBlade::Frame& local,V other)const{
        for(int i=0;i<=local.extras;++i){
            const auto e=local.edge(i);
            const Segment edge{world(e.a),world(e.b),e.radius};
            if(closest(edge,{other,other,0}).dist2<sq(Palm+e.radius))return false;
        }
        return true;
    }
};
} // namespace Sand

#ifndef BBAEBIUS_GRIP_TEST
#include "Caliga.h"
#include "Harness.h"
#include "Serialization/MemoryReader.h"
#include "Portrait.inl"
#include "Components/BoxComponent.h"
static UProceduralMeshComponent* ForgePart(USceneComponent* Parent,FName Socket,const Sand::Mesh& Source){
    auto* Item=NewObject<UProceduralMeshComponent>(Parent->GetOwner());
    Item->SetupAttachment(Parent,Socket);
    Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TArray<FVector> P,N;
    TArray<FColor> Colors;
    TArray<FVector2D> UV;
    TArray<FProcMeshTangent> Tangents;
    TArray<int32> Index;
    const bool Shin=Socket==TEXT("calf_l")||Socket==TEXT("calf_r");
    for(int I=0;I<Source.size;I++){
        const auto& Vert=Source.data[I];
        P.Add(WorldPoint(Vert.p));N.Add(WorldPoint(Vert.n)*.01);
        FVector Normal=N.Last();
        FVector Axis=FMath::Abs(Normal.Z)>.71?FVector::UpVector:FMath::Abs(Normal.Y)>.71?FVector::RightVector:FVector::ForwardVector;
        FVector X=Axis.Z==1?FVector::ForwardVector:(FVector::UpVector^Axis);
        FVector Y=Axis^X;
        UV.Emplace((P.Last()|X)/69.+.3,(P.Last()|Y)/69.+.2);
        Tangents.Emplace((X-Normal*(X|Normal)).GetSafeNormal(),(Normal|Axis)<0);
        unsigned C=Vert.color;
        auto Linear=FLinearColor::FromSRGBColor(FColor(C>>16,(C>>8)&255,C&255));
        // Q1 varies the bronze shade per facet. Only the straps and lining
        // have fixed leather colours across its five finishes.
        const bool PlatedShin=Shin&&C!=0x623322&&C!=0x663320&&C!=0x762d22&&C!=0x3c2220&&C!=0x44302a;
        Linear.A=PlatedShin?.68f:C==Sand::Leather||C==Sand::Wine?.05f:C==Sand::Dark?.42f:
            (C==Sand::Gilt||C==Sand::Steel||C==Sand::Brass||C==Sand::Iron||C==Sand::Edge||
             C==Sand::Gold||C==Sand::Silver||C==0x4c6657||C==0xdca14b||C==0xd9a65c||C==0x556274||C==0x9d6737)?.79f:.03f;
        Colors.Add(Linear.ToFColor(false));
        Index.Add(I%3==0?I:I%3==1?I+1:I-1);
    }
    Item->CreateMeshSection(0,P,Index,N,UV,Colors,Tangents,false);
    Item->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BBAEBIUS/Generated/M_Patina.M_Patina")));
    Item->RegisterComponent();
    return Item;
}
static UProceduralMeshComponent* ForgePiece(USkeletalMeshComponent* Parent,FName Socket,const Sand::Mesh& Source){
    return ForgePart(Parent,Socket,Source);
}
static UProceduralMeshComponent* ForumPiece(USceneComponent* Parent,const Sand::Mesh& Source){
    return ForgePart(Parent,NAME_None,Source);
}
void FPerformer::Equip(){
    Sand::Mesh M;
    if(Equipment&8){
        // At court the portrait and the royal garments own the costume.
        // No gladiator harness, collision hull or invisible weapon mesh.
        Sword=ForgePiece(Skin,"hand_r",M);
        Shield=ForgePiece(Skin,"hand_l",M);
        Skin->HideBoneByName("head",PBO_None);
        CastHead=FPortrait::For(Style).Spawn(Skin);
        return;
    }
    Sand::primaryGear(M,Kit,Sand::BladeMount::mace(Equipment,Style));
    if(Equipment&1){
        using namespace Sand;
        for(float Sign:{-1.f,1.f}){
            V X={Sign*.009f,0,0};
            M.rod(Up*.153f+X,Up*.77f+X,.003f,.001f,Gilt,8);
            M.rod(Up*.11f,Up*.07f+V{0,Sign*.133f,0},.017f,.006f,Gilt,12);
        }
    }
    Sword=ForgePiece(Skin,"hand_r",M);
    Sword->SetRelativeLocation(WorldPoint(Sand::CourtAct::palm(false)));
    M.size=0;
    Sand::secondaryGear(M,Kit,Style,Extra);
    if(Ally){
        for(int I=0;I<M.size;++I){
            auto& Color=M.data[I].color;
            if(Color==Sand::Wine||Color==0x16434b)Color=0x175365;
        }
    }
    if(Sand::usesShield(Kit))GroundShield.Fit(M,Kit,Style,Extra);
    Shield=ForgePiece(Skin,"hand_l",M);
    // R1 is authored around the centre of the transverse hand grip.
    // Align it with the palm in the ClaspL/FoldL pose on the main cast.
    const bool RoundGrip=!Extra&&(Kit==Sand::School::Open||Kit==Sand::School::Thraex||
        Kit==Sand::School::Hoplomachus);
    Shield->SetRelativeLocation(RoundGrip?FVector(1.3,4.4,-7.3):FVector(4,0,-5));
    if(Equipment&4){
        M.size=0;
        using namespace Sand;
        V C={0,0,.083f};
        M.rod(C,C+Up*.024f,.156f,.155f,Leather,56,{1,0,0},.88f);
        for(float H:{.0f,.021f})M.rod(C+Up*H,C+Up*(H+.004f),.158f,.158f,Gilt,56,{1,0,0},.88f);
        Helm=ForgePiece(Skin,"head",M);
    }
    if(Style>=0 && !Extra){
        Skin->HideBoneByName("head",PBO_None);
        CastHead=FPortrait::For(Style).Spawn(Skin);
        M.size=0;
        using namespace Sand;
        for(int K=0;K<9;K++){
            float A=K*.17f,B=(K+1)*.17f;
            M.rod(Up*(.124f+.059f*sinf(A)),Up*(.124f+.059f*sinf(B)),.12f*cosf(A),.12f*cosf(B),Style==4?Gilt:Iron,44,{1,0,0},.864f);
        }
        M.rod(Up*.111f,Up*.126f,.122f,.122f,Gilt,48,{1,0,0},.87f);
        for(int J:{-1,1}){
            V P={.004f,.096f*J,.117f};
            M.rod(P,P+V{-.01f,.002f*J,-.142f},.043f,.029f,Iron,16,{1,0,0},.19f);
        }
        if(Kit==School::Murmillo||Kit==School::Secutor){
            const bool Crest=Kit==School::Murmillo;
            M.rod(Up*.111f,Up*.125f,.16f,.147f,Brass,54,{1,0,0},.88f);
            for(int I=0;I<13;++I){
                const float A=.135f*(I-6);
                V P={.129f*cosf(A),.116f*sinf(A),0};
                M.rod(P-Up*.04f,P+Up*.113f,I%3?.003f:.007f,.003f,Iron,6);
            }
            if(Crest){
                for(int I=0;I<25;I++){
                    const float U=I/24.f;
                    V P={.125f-.25f*U,0,.163f-.047f*sq(U*2-1)};
                    M.rod(P,P+V{.031f-.094f*U,0,.109f+.056f*sinf(Tau*.5f*U)},.013f,.009f,Ally?0x1e5961:Wine,8);
                }
            }
        }else if(Kit==School::Thraex){
            for(float S:{-1.f,1.f}){
                V A={.016f,.074f*S,.151f};
                M.rod(A,A+V{-.116f,.027f*S,.113f},.022f,.002f,Gilt,11);
            }
        }
        Helm=ForgePiece(Skin,"head",M);
        Helm->SetAbsolute(false,false,true);
    }else if(Style>=0){
        M.size=0;Sand::helmet(M,Style);
        Helm=ForgePiece(Skin,"head",M);
        Helm->SetRelativeLocation({-2,0,5.9});
        Helm->SetRelativeScale3D({1.23,1.17,1.18});
    }
    if(!Extra){
        for(int I=0;I<2;++I){
            M.size=0;
            Sand::Harness::boot(M,I==0);
            ForgePiece(Skin,I?"foot_r":"foot_l",M);
        }
    }
    if(Style>=0&&!Extra){
        using namespace Sand;
        M.size=0;
        for(int K=0;K<6;++K){
            float W=.175f-.014f*K;
            V P=Up*(-.074f+.019f*K);
            M.rod(P,P+Up*.026f,W,W-.008f,K==0?Gilt:K%2?Leather:Dark,32,{0,1,0},.85f);
        }
        ForgePiece(Skin,"neck_01",M);
    }
    const bool HeavyShell=Style>=0?(Kit!=Sand::School::Retiarius&&Kit!=Sand::School::Slinger):(Equipment&2)!=0;
    if(!Extra){
        M.size=0;Sand::Harness::cuirass(M,HeavyShell,Style);
        ForgePiece(Skin,"spine_01",M);
        if(!HeavyShell){
            M.size=0;Sand::Harness::crossbelt(M);
            ForgePiece(Skin,"spine_01",M);
        }
        Sand::Mesh LeftSkirt,RightSkirt;
        M.size=0;Sand::Harness::belt(M,LeftSkirt,RightSkirt,Style>=0);
        ForgePiece(Skin,"pelvis",M);
        ForgePiece(Skin,"thigh_l",LeftSkirt);
        ForgePiece(Skin,"thigh_r",RightSkirt);
        for(bool Right:{false,true}){
            M.size=0;Sand::Harness::greave(M,Right,Style,HeavyShell);
            ForgePiece(Skin,Right?"calf_r":"calf_l",M);
        }
        Sand::Mesh Lower;
        M.size=0;
        if(Sand::Harness::swordArm(M,Lower)){
            ForgePiece(Skin,"upperarm_r",M);
            ForgePiece(Skin,"lowerarm_r",Lower);
        }
        M.size=0;Sand::Harness::shieldArm(M,HeavyShell);
        ForgePiece(Skin,"lowerarm_l",M);
    }
    if(Kit!=Sand::School::Open){
        M.size=0;
        // Contrasting upper-arm bands keep allies identifiable after target changes.
        for(float H:{-.072f,-.046f}){
            M.rod(Sand::Up*H,Sand::Up*(H+.023f),.114f,.112f,Ally?0x237587:0x9a2523,26);
        }
        ForgePiece(Skin,"upperarm_r",M);
    }
    if(HeavyShell&&Extra){
        // The more distant squad wears a simpler set of overlapping lames.
        using namespace Sand;
        M.size=0;
        for(int J=-2;J<7;J++){
            float H=.046f*J,W=.25f+.018f*sinf(J*.49f)+(J<1?.018f:0);
            V P=Up*H+V{.021f,0,0};
            M.rod(P,P+Up*.051f,W+.006f,W,Style%2?Steel:Iron,48,{0,1,0},.764f);
            M.rod(P,P+Up*.006f,W+.008f,W+.008f,Gilt,48,{0,1,0},.764f);
            for(float Sign:{-1.f,1.f}){
                V Rivet=P+V{W*.64f,W*Sign*.544f,.025f};
                M.rod(Rivet,Rivet+V{.012f,.003f*Sign,0},.008f,.006f,Gilt,10);
            }
        }
        ForgePiece(Skin,"spine_01",M);
        for(int J:{0,1}){
            M.size=0;
            V End={.103f,J?.02f:-.02f,-.25f};
            M.rod(End*.26f,End,.067f,.051f,Iron,32);
            M.band(End*.26f,End,.08f,.071f,Gilt,.014f);
            M.band(End*.26f,End,.92f,.056f,Gilt,.014f);
            ForgePiece(Skin,J?"lowerarm_r":"lowerarm_l",M);
            M.size=0;
            for(int K=0;K<3;K++){
                V P={0,J?.028f:-.028f,-.045f*K};
                M.rod(P,P+Up*.064f,.106f,.082f,K%2?Iron:Gilt,32);
            }
            ForgePiece(Skin,J?"upperarm_r":"upperarm_l",M);
        }
    }
}
void FPerformer::Weapons(const Sand::Fighter& F,const Sand::Fighter&,const Sand::Relic& Drop){
    const FVector Front=WorldPoint(F.face)*.01;
    const FVector Side=WorldPoint(F.face.right())*.01;
    const FVector Up=FVector::UpVector;
    const bool Pole=Kit==Sand::School::Retiarius||Kit==Sand::School::Hoplomachus;
    if(Kit==Sand::School::Retiarius&&!Drop.active)Shield->SetVisibility(F.throwWait<=0&&!F.severed);
    if(Sand::usesShield(Kit)&&(Fallen||Drop.active))GroundShield.Drop(Shield,F,Drop);
    if(Fallen){
        auto Release=[&](UProceduralMeshComponent* Gear,FVector Half,float Center,double Spin){
            if(Gear->GetAttachParent()!=Skin)return;
            auto* Shape=NewObject<UBoxComponent>(Skin->GetOwner());
            Shape->SetWorldTransform(FTransform(Gear->GetComponentQuat(),Gear->GetComponentLocation()+Gear->GetUpVector()*Center));
            Shape->InitBoxExtent(Half);
            Shape->SetCollisionProfileName("PhysicsActor");
            Shape->SetCollisionResponseToAllChannels(ECR_Ignore);
            Shape->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
            Shape->RegisterComponent();
            Gear->AttachToComponent(Shape,FAttachmentTransformRules::KeepWorldTransform);
            Shape->SetSimulatePhysics(true);
            Shape->SetAngularDamping(2.4f);
            Shape->SetPhysicsLinearVelocity(Front*48+Side*Spin*92+Up*30);
            Shape->SetPhysicsAngularVelocityInDegrees(Side*230*Spin+Up*115);
        };
        Release(Sword,Pole?FVector(5,10,126):FVector(4,7,65),Pole?64:47,1);
        const bool Large=Kit==Sand::School::Murmillo||Kit==Sand::School::Secutor;
        if(!GroundShield.Released&&Shield->IsVisible())Release(Shield,Large?FVector(56,34,11):FVector(32,32,9),10,-1);
        return;
    }
    if(!Drop.active&&!GroundShield.Released){
        FVector Dir=FMath::Lerp(Front*.49-Side,Front-Side*.15,double(Pose->Weight));
        if(Pose->Body.release>.001f)
            Dir=FMath::Lerp(Dir,Front*.10-Side-Up*(.48+.22*Pose->Body.sway),double(Pose->Body.release));
        if(F.block&&F.guardZone==Sand::Head)Dir+=Up*.24;
        if(F.block&&F.guardZone==Sand::Leg)Dir-=Up*.38;
        if((F.trauma.falling()||F.prone())&&Sand::usesShield(Kit)&&!F.severed){
            const float Height=float(Shield->GetComponentLocation().Z)-F.p.z*100.f;
            const float Pitch=atan2f(float(Dir.Z),float(Dir.Size2D()));
            const float Lift=Sand::BladeMount::shieldTilt(Height,Pitch,GroundShield.Hull);
            if(Lift>Pitch)Dir=Dir.GetSafeNormal2D()*double(cosf(Lift))+Up*double(sinf(Lift));
        }
        Shield->SetWorldRotation(FRotationMatrix::MakeFromZX(Dir,Up).Rotator());
        GroundShield.Hold(Shield);
    }
    FVector Axis=Front*.8+Side*.33+Up*(-.47+Pose->Stride*.82);
    if(Pole)Axis=Front*.75+Side*.3+Up*.36;
    if(F.block)Axis=Up+Front*.22-Side*.3;
    if(F.charging)Axis=Front*(.8-F.charging)+Up*F.charging+Side*.54;
    if(Sword->GetAttachParent()!=Skin)return;
    FVector Lateral=Side;
    auto Metres=[](FVector P){return Sand::V{float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};};
    const float Show=(Extra||(Equipment&8))?0.f:Sand::BladeMount::showcase(F,Style,*Pose);
    if(Show>0){
        if(!Skin->DoesSocketExist(TEXT("hand_r"))||!Skin->DoesSocketExist(TEXT("hand_l")))return;
        const auto Hand=Skin->GetSocketTransform(TEXT("hand_r")).TransformVectorNoScale(FVector::ForwardVector);
        const auto Grip=Sand::BladeMount::present(F,Metres(Sword->GetComponentLocation()),
            {float(Hand.X),float(Hand.Y),float(Hand.Z)},Metres(Skin->GetSocketLocation(TEXT("hand_l"))),Show,Pose->Stride);
        if(!Grip.ready)return;
        Axis=WorldPoint(Grip.z)*.01;
        Lateral=WorldPoint(Grip.x)*.01;
    }else if(F.swing>0&&!(Equipment&8)){
        const auto Motion=Sand::BladeMount::motion(F,Style,Pose->Cue);
        if(Motion.line!=Sand::AttackMotion::Line::None&&Motion.line!=Sand::AttackMotion::Line::Shield){
            if(!F.severed&&!Skin->DoesSocketExist(TEXT("hand_l")))return;
            const auto Other=F.severed?Sand::V{}:Metres(Skin->GetSocketLocation(TEXT("hand_l")));
            const auto Grip=Sand::BladeMount::solve(F,Motion,Sand::BladeMount::mace(Equipment,Style),
                                                    Metres(Sword->GetComponentLocation()),Other);
            if(!Grip.ready)return; // Keep the attached orientation. C09a skips this sample.
            Axis=WorldPoint(Grip.z)*.01;
            Lateral=WorldPoint(Grip.x)*.01;
        }
    }
    if(F.throwing==Sand::Throw::Stone){
        const double Spin=F.progress()*UE_DOUBLE_PI*2;
        Axis=Front*FMath::Cos(Spin)+Up*FMath::Sin(Spin)+Side*.35;
    }
    if(F.trauma.falling()&&!F.swing){
        double U=F.trauma.low;
        Axis=FMath::Lerp(Axis,Front*.93+Side*(.82-U*1.28)-Up*.12,U);
        const auto Raised=Sand::BladeMount::clearTip(F,Sand::BladeMount::mace(Equipment,Style),
            Metres(Sword->GetComponentLocation()).z-F.p.z,{float(Axis.X),float(Axis.Y),float(Axis.Z)});
        Axis=WorldPoint(Raised)*.01;
    }
    Sword->SetWorldRotation(FRotationMatrix::MakeFromZX(Axis,Lateral).Rotator());
}

void FPerformer::Separate(FName Bone,Sand::V Push){
    const int32 Index=Skin->GetBoneIndex(Bone);
    if(Index!=4 && Index!=9 && Index!=13 && Index!=11 && Index!=18 && Index!=16)return;
    const bool Crown=Index==4,LeftArm=Index==13;
    auto Bones=Skin->GetBoneSpaceTransforms();
    if(!Bones.IsValidIndex(Index))return;
    const FTransform Pivot=Skin->GetSocketTransform(Bone);
    // An unrelated injury must never move a previous stream to a different limb.
    const int Site=Crown?Sand::Head:LeftArm?Sand::Arm:(Index==9||Index==11)?4:Sand::Leg;
    auto& Source=Wounds[Site];
    Source.Parent=Skin->GetParentBone(Bone);
    Source.Offset=Skin->GetSocketTransform(Source.Parent).InverseTransformPosition(Pivot.GetLocation());
    const FName End=LeftArm?"hand_l":Index==9?"foot_r":"foot_l";
    FVector Link=Crown?Pivot.GetUnitAxis(EAxis::Z)*16:Skin->GetSocketLocation(End)-Pivot.GetLocation();
    if(Index==11||Index==18)Link=Pivot.GetUnitAxis(EAxis::X)*18;
    FVector Center=Pivot.GetLocation()+Link*.5;
    FTransform Frame(FRotationMatrix::MakeFromZ(Link).ToQuat(),Center);
    AActor* Owner=Skin->GetOwner();
    auto* Shape=NewObject<UBoxComponent>(Owner);
    Shape->SetWorldTransform(Frame);
    float Radius=Crown?13:LeftArm?7:9;
    Shape->InitBoxExtent({Radius,Radius,Crown?14.:Link.Size()*.5+4});
    Shape->SetCollisionProfileName("PhysicsActor");
    Shape->SetCollisionResponseToAllChannels(ECR_Ignore);
    Shape->SetCollisionObjectType(ECC_PhysicsBody);
    Shape->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
    Shape->SetCollisionResponseToChannel(ECC_PhysicsBody,ECR_Block);
    Shape->SetUseCCD(true);
    Shape->SetMaxDepenetrationVelocity(NAME_None,90.f);
    Shape->RegisterComponent();
    Shape->SetMassOverrideInKg(NAME_None,Crown?4.1f:LeftArm?3.8f:Link.Size()<23?1.25f:8.8f);

    auto* Piece=NewObject<USkeletalMeshComponent>(Owner);
    Piece->SetupAttachment(Shape);
    Piece->SetRelativeTransform(Pivot.GetRelativeTransform(Frame));
    Piece->SetSkeletalMeshAsset(Skin->GetSkeletalMeshAsset());
    // Preserve the same skin and cloth instances on both sides of a break.
    for(int32 Slot=0;Slot<Skin->GetNumMaterials();++Slot)
        Piece->SetMaterial(Slot,Skin->GetMaterial(Slot));
    Piece->SetAnimInstanceClass(UCastMotion::StaticClass());
    Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Piece->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    Piece->SetVisibility(false);
    Piece->RegisterComponent();
    auto* Frozen=CastChecked<UCastMotion>(Piece->GetAnimInstance());
    Frozen->Snapshot=MoveTemp(Bones);
    Frozen->Branch=Index;
    Piece->TickAnimation(.001f,false);
    Piece->RefreshBoneTransforms();
    Piece->bPauseAnims=true;
    const int Cards=Piece->GetMaterialIndex("Locks");
    if(Cards>=0)for(int L=0;L<Piece->GetSkeletalMeshAsset()->GetLODNum();L++)
        Piece->ShowMaterialSection(Cards,Cards,false,L);
    if(Crown&&CastHead)Piece->HideBoneByName("head",PBO_None);
    Piece->SetVisibility(true);
    TArray<USceneComponent*> Items;
    Skin->GetChildrenComponents(false,Items);
    for(auto* Item:Items){
        FName Socket=Item->GetAttachSocketName();
        if(Socket.IsNone()||Item==Sword||Item==Shield)continue;
        if(Socket==Bone || Skin->BoneIsChildOf(Socket,Bone)){
            Item->AttachToComponent(Piece,FAttachmentTransformRules::KeepRelativeTransform,Socket);
            if(Item==Hair){Item->RemoveTickPrerequisiteComponent(Skin);Item->AddTickPrerequisiteComponent(Piece);}
        }
    }
    FVector Fwd=WorldPoint(Push).GetSafeNormal(),Side=FVector::UpVector^Fwd;
    Shape->SetSimulatePhysics(true);
    Shape->SetAngularDamping(2.6f);
    Shape->SetPhysicsLinearVelocity(Fwd*(Crown?178:113)+Side*(Index==9?92:LeftArm?-33:-89)+FVector(0,0,69));
    Shape->SetPhysicsAngularVelocityInDegrees(Side*194+Fwd*76);
    ++Pieces;
    UE_LOG(LogTemp,Display,TEXT("SEPARATE bone=%s count=%d body=%d length=%.1f"),
        *Bone.ToString(),Pieces,Shape->IsSimulatingPhysics(),Link.Size());
}
#endif // BBAEBIUS_GRIP_TEST
