#include "ArmorerGoods.h"
#include "SupplyGoods.h"
#include "ArmorerRoom.h"
#include "ArmoryVisit.h"

// The same two-bone reach and +X grip convention as the contract stamp.
// Work in room-local metres. Side -1 is the merchant's right (screen left).
namespace Sand::Shop::Merchant {
constexpr float Upper=.310326f,Fore=.316305f;
constexpr float BarX=.171f,BarY=.575f,BarZ=1.152f,Radius=.014016f;
constexpr float Spacing=.100f,FootX=.119f;
constexpr V ForwardAxis{1,0,0},Across{0,1,0};
inline bool serving(const Visit& v){
    // A direct cut to the bed can retain the previous reach and product.
    return v.stage>=Visit::Approach&&v.stage<=Visit::Withdraw&&v.reach>.0001f;
}
inline float fade(float t,float a,float b){return Visit::ease((t-a)/(b-a));}
inline float pulse(float t,float a,float b,float c,float d){return fade(t,a,b)*(1-fade(t,c,d));}
struct Arm {
    V handle,wrist,elbow,shoulder;
    V x,y,z;
    float clasp=1,load=0;
    V point(V local)const{return wrist+x*local.x+y*local.y+z*local.z;}
};
struct Gesture {
    float open=0,roll=0,load=0;
    // A refusal or an exchange may be cancelled before the palm or elbow
    // returns. Limit their rates in seconds, including at high refresh rates.
    void follow(const Gesture& from,float dt){
        open=from.open+cap(open-from.open,-11*dt,11*dt);
        roll=from.roll+cap(roll-from.roll,-4*dt,4*dt);
        load=from.load+cap(load-from.load,-10*dt,10*dt);
    }
    static Gesture at(const Visit& v,float side){
        Gesture g;
        const float t=v.elapsed;
        const bool right=side<0;
        const float lag=right?0.f:.069f;
        if(v.stage==Visit::Approach){
            g.open=1-fade(t,.012f+lag*.35f,.138f+lag*.35f);
            g.load=pulse(t,.10f,.33f,.48f,.76f);
        }else if(v.stage==Visit::Exchange){
            g.load=.66f*sinf(Tau*t/.68f);
            g.open=.36f*pulse(t,.21f,.31f,.35f,.45f);
        }else if(v.stage==Visit::Handover){
            // The right initiates the push. Keep the left thumb seated
            // until the last of the load has left the tray, then regrip
            // the empty carrier before the withdrawal starts.
            g.load=pulse(t,.01f+lag,.30f+lag,.62f,.90f);
            g.open=(right?1.f:.87f)*pulse(t,.81f+lag*2,1.16f+lag,1.42f+lag,1.82f);
        }else if(v.stage==Visit::Withdraw){
            g.load=(v.sold?-.84f:-.54f)*pulse(t,0,.14f,.38f,.65f);
            g.open=(v.sold?.35f:.54f)*fade(t,.49f+lag*.45f,.65f);
        }else if(v.stage==Visit::Inspect&&v.denial>0){
            const float refuse=pulse(1.65f-v.denial,0,.255f,.307f,.63f);
            g.open=right?.93f*refuse:0;
            g.roll=(right?.48f:-.10f)*refuse;
        }
        g.roll+=.122f+side*.076f+.048f*sinf(v.age*1.9f+side)+(right?.25f:.101f)*g.load;
        return g;
    }
};
// All rotations, including the load shift, pivot about the leather instead
// of the wrist. The shallow first part of the release clears the thumb
// before the palm rises. Dimensions measured on the paired Clasp morphs.
inline Arm solve(const Visit& v,float side,float breath,Gesture g){
    Arm a;
    const float base=trayX(v.reach,v.push);
    a.handle={base+BarX,side*BarY,BarZ};
    const float q=cap(g.open);
    a.clasp=1-.9f*q;a.load=g.load;
    a.x=Across*(-side);
    a.z={cosf(g.roll),0,sinf(g.roll)};
    a.y=cross(a.z,a.x);
    const float lift=.006f*q+.056f*fade(q,.34f,1);
    const float back=.023f*q+.079f*fade(q,.45f,1);
    a.wrist=a.handle-a.x*(.013f+.019f*fade(q,.51f,1))-a.y*(side*(.04319f+lift))+a.z*(.073196f+back);
    // The merchant leans down and over the counter as the hands extend.
    const float sx=base+.68f;
    const float limit=.819f;
    const float x=.5f*(sx+limit-sqrtf(sq(sx-limit)+.0016f));
    a.shoulder={x+.006f*side,side*.239f,1.303f+.0065f*side+.007f*breath};
    const V line=a.wrist-a.shoulder;
    const float length=line.len();
    const V aim=line.unit();
    const V pole={.065f,side,.36f+.123f*side+.225f*g.load+.055f*sinf(2.2f*v.age-side)};
    const V outside=(pole-aim*dot(pole,aim)).unit();
    const float along=(sq(Upper)-sq(Fore)+sq(length))/(2*length);
    a.elbow=a.shoulder+aim*along+outside*sqrtf(fmaxf(0,sq(Upper)-sq(along)));
    return a;
}
inline Arm pose(const Visit& v,float side,float breath){
    return solve(v,side,breath,Gesture::at(v,side));
}

// Two cantilevered rails leave room for the knuckles above the worktop.
// The bar axis is local hand X, just like the existing royal seal grip.
inline void rails(Mesh& m){
    for(float side:{-1.f,1.f}){
        const V c{BarX,side*BarY,BarZ};
        m.rod(c-Across*.106f,c+Across*.106f,Radius,Radius,Leather,32,Up);
        for(float end:{-1.f,1.f}){
            const V foot{FootX,c.y+end*Spacing,Pad};
            const V joint=c+Across*(end*Spacing);
            m.rod(foot,foot+Up*.006f,.026f,.021f,Iron,16);
            m.rod(foot+Up*.005f,joint,.0135f,.0115f,Brass,12,Up,.83f);
            m.rod(joint-Across*.008f,joint+Across*.008f,.017f,.017f,Brass,16,Up);
            m.rod(joint+Across*(end*.008f),joint+Across*(end*.011f),.008f,.006f,Iron,12,Up);
            for(int k=0;k<3;k++){
                const V q=c+Across*(end*(.088f-.004f*k));
                m.rod(q,q+Across*(end*.0013f),.0146f,.0146f,k==1?Brass:0x805332,20,Up);
            }
        }
    }
}

// The sword and mace include padded cross rests in their display mesh.
// Keep the rests on the tray when the purchaser lifts the weapon.
// Identify the two 65 mm half-width faces of each pad in any triangle order.
inline void displayPiece(Mesh& item,Mesh& pads,int id,int form=0){
    product(item,id,form);
    pads.size=0;
    if(id!=Armorer::Sword&&id!=Armorer::Mace)return;
    // Offset the wide mace head inboard so it cannot mask the left hand.
    if(id==Armorer::Mace)for(int i=0;i<item.size;++i)item.data[i].p.y-=.108f;
    int keep=0;
    for(int i=0;i<item.size;i+=3){
        bool pad=true;
        for(int j=i;j<i+3;++j){
            const auto& v=item.data[j];
            pad=pad&&v.color==Leather&&fabsf(fabsf(v.p.x)-.065f)<.00001f;
        }
        for(int j=i;j<i+3;++j){
            const auto v=item.data[j];
            if(pad)pads.put(v.p,v.n,v.color);
            else item.data[keep++]=v;
        }
    }
    item.size=keep;
}

// The rack reuses the smith's actual stock. Remove the tray pads and
// rotate each piece into a wall mount, keeping winding and normals intact.
inline void wallPiece(Mesh& m,Mesh& pads,int id,int form=0){
    displayPiece(m,pads,id,form);
    if(!m.size)return;
    auto rotate=[id](V v){
        return id==Armorer::Cuirass||id==Armorer::Helmet?V{v.y,-v.x,v.z}:V{-v.x,v.z,v.y};
    };
    V lo={10,10,10},hi={-10,-10,-10};
    for(int j=0;j<m.size;++j){
        auto& v=m.data[j];v.n=rotate(v.n);v.p=rotate(v.p);
        lo={fminf(lo.x,v.p.x),fminf(lo.y,v.p.y),fminf(lo.z,v.p.z)};
        hi={fmaxf(hi.x,v.p.x),fmaxf(hi.y,v.p.y),fmaxf(hi.z,v.p.z)};
    }
    const float span=id==Armorer::Helmet?.34f:Armorer::primary(id)?.30f:.56f;
    const float scale=fminf(.89f/(hi.z-lo.z),fminf(.355f/(hi.y-lo.y),span/(hi.x-lo.x)));
    const V anchor={Visit::peg(id)-(hi.x+lo.x)*scale*.5f,-2.346f-lo.y*scale,2.45f-(hi.z+lo.z)*scale*.5f};
    for(int j=0;j<m.size;++j)m.data[j].p=m.data[j].p*scale+anchor;
}
inline void wallRail(Mesh& m){
    m.size=0;
    for(float z:{2.24f,2.65f}){
        m.box({-2.37f,-2.46f,z},ForwardAxis*1.51f,Across*.062f,Up*.054f,0x51281a);
        m.box({-2.37f,-2.395f,z+.033f},ForwardAxis*1.51f,Across*.004f,Up*.005f,Brass);
        for(int id:Visit::slots){
            const float x=Visit::peg(id);
            for(float s:{-1.f,1.f}){
                const V p={x+s*.133f,-2.395f,z-.008f};
                m.rod(p,p+Across*.018f,.016f,.011f,Brass,9,Up);
            }
            const V pin={x,-2.39f,z};
            m.rod(pin,pin+Across*.085f,.019f,.013f,0x4b3726,10,Up);
            m.rod(pin+Across*.067f,pin+Across*.09f+Up*.042f,.013f,.014f,Brass,10,ForwardAxis);
        }
    }
}

// Rolled rawhide with two rows of saddle stitch and a hammered bronze
// clasp. Local X runs from wrist to elbow. This is fitted to the forearm,
// not a rigid glove or a replacement for the character's hand.
inline void bracer(Mesh& m,float side){
    m.size=0;
    auto p=[](float t,float a,float r){return V{t,cosf(a)*r,sinf(a)*r*.88f};};
    const float length=side<0?.076f:.063f;
    const Tint leather=side<0?0x522b1d:0x49261c;
    m.rod(ForwardAxis*(-.006f),ForwardAxis*length,.043f,.056f,leather,32,Up,.87f);
    for(float t:{0.f,1.f}){
        const float radius=.0455f+.012f*t;
        const float x=t*(length-.008f);
        m.rod(ForwardAxis*x,ForwardAxis*(x+.006f),radius,radius,0x331918,32,Up,.88f);
        for(int i=0;i<26;i++){
            const float a=Tau*i/26+side*.18f;
            m.rod(p(x+.002f,a,radius),p(x+.0035f,a+.143f,radius),.0008f,.00072f,0xc69b63,5,ForwardAxis);
        }
    }
    const float b=length*.55f;
    m.rod(ForwardAxis*(b-.009f),ForwardAxis*(b+.009f),.051f,.054f,0x6d3921,32,Up,.88f);
    for(int i=-2;i<=2;++i){
        const float a=Tau*.25f+(i*.43f+side*.23f);
        m.rod(p(b,a,.052f),p(b,a,.055f),.0036f,.0027f,Brass,9,ForwardAxis);
    }
    const V stud=p(b,Tau*.25f+side*.23f,.054f);
    m.rod(stud,stud+Up*.003f,.009f,.007f,Brass,14,Across);
    m.rod(stud+Up*.003f,stud+Up*.005f,.005f,.003f,0x18332c,10,Across);
}

// Close the shutter in the interval where the existing shop swaps its
// display. It stays shut at the bed, on return and after a cancelled deal.
inline float shutter(const Visit& v){
    return serving(v)?fade(.28f-trayX(v.reach,v.push),.041f,.148f):0.f;
}
inline void shadeCloth(Mesh& m,bool shutterPanel){
    m.size=0;
    auto at=[=](float u,float t){
        const float a=Tau*u;
        const float fold=.55f*cosf(19*a+.4f*t)+.24f*sinf(7*a+.9f*t)+.21f*sinf(33*a-2*t);
        const float x=shutterPanel?-.064f+.019f*fold:.48f*sq(2*u-1)+.041f*fold;
        const float hem=shutterPanel?.012f*cosf(3*a+.47f):.019f*fold;
        return V{x,2.32f*(u-.5f),.994f+hem+(.605f-hem)*t};
    };
    constexpr int N=114;
    for(int i=0;i<N;i++){
        const float u=float(i)/N,v=float(i+1)/N;
        for(int j=0;j<12;j++){
            const float t=j/12.f,h=(j+1)/12.f;
            const unsigned tone=shutterPanel?(j==1?0xb2876e:0x976765):0x110c0e;
            m.quad(at(u,t),at(u,h),at(v,h),at(v,t),shade(tone,.95f+.053f*cosf(12.7f*i+.3f*j)));
        }
        if(!shutterPanel)continue;
        for(float t:{.066f,.14f,.162f}){
            const auto a=at(u,t)-ForwardAxis*.002f,b=at(v,t)-ForwardAxis*.002f;
            m.rod(a,b,.00165f,.00165f,0xfad28b,5,Up);
        }
        if(i%6==3){
            auto p=at(u,.106f);
            m.rod(p,p-ForwardAxis*.006f,.007f,.004f,Brass,10);
        }
    }
}
} // namespace Sand::Shop::Merchant

#ifndef BBAEBIUS_MERCHANT_FIT_ONLY
#if defined(WITH_ENGINE) && WITH_ENGINE
// A fitted separate layer over the two animated arms. Keep both ring indices
// and weave coordinates, including a shared seam normal, through a bend.
struct FArmorerSleeve {
    using Arm=Sand::Shop::Merchant::Arm;
    UProceduralMeshComponent *Linen=nullptr,*Cuff=nullptr;
    static constexpr int Rows=44,Sides=36,Count=(Rows+1)*(Sides+1);
    TArray<FVector> P,N;
    TArray<FVector2D> UV;
    TArray<FColor> Pigment;
    TArray<FProcMeshTangent> Tangent;
    TArray<int32> Faces;
    static int At(int I,int J){return I*(Sides+1)+J;}
    void Sew(USceneComponent* Root,float Side,Sand::Mesh& M){
        Sand::Shop::Merchant::bracer(M,Side);
        Cuff=ForumPiece(Root,M);
        Linen=NewObject<UProceduralMeshComponent>(Root->GetOwner());
        Linen->SetupAttachment(Root);
        Linen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if(auto* Weave=ArenaFinish(TEXT("M_ClothShade"))){
            auto* Dye=UMaterialInstanceDynamic::Create(Weave,Linen);
            Dye->SetVectorParameterValue(TEXT("Variation"),FLinearColor(.1f,.143f,.156f));
            Linen->SetMaterial(0,Dye);
        }
        Linen->RegisterComponent();
        P.SetNumUninitialized(Count);N.SetNumUninitialized(Count);
        Tangent.SetNumUninitialized(Count);UV.SetNumUninitialized(Count);
        Pigment.SetNumUninitialized(Count);
        Faces.Reset(Rows*Sides*6);
        for(int I=0;I<=Rows;++I)for(int J=0;J<=Sides;++J){
            const int A=At(I,J),B=A+1,C=A+Sides+1,D=C+1;
            const float T=float(I)/Rows,Theta=Sand::Tau*(J%Sides)/Sides;
            // Occlusion under the counter canopy. End the dye gradient
            // behind the turn of the elbow, before it meets the hanging.
            const float Opening=1.f-Sand::Shop::Merchant::fade(T,.04f,.44f);
            const float Stain=.041f*sinf(7*Theta+T*15)+.043f*cosf(3*Theta+Side*9*T)+.018f*sinf(16*Theta-T*43);
            const float Wash=(.02f+.95f*Opening)*(.89f+Stain);
            Pigment[A]=FLinearColor(Wash,Wash*(1.f-Stain*.37f),Wash*(.93f-Stain),1).ToFColor(false);
            UV[A]=FVector2D(float(J)/Sides*.40f,float(I)/Rows*.81f);
            if(I<Rows&&J<Sides)Faces.Append({A,C,B,B,C,D});
        }
    }
    void Show(bool Visible){
        Cuff->SetVisibility(Visible,false);Linen->SetVisibility(Visible,false);
    }
    void Pose(const Arm& A,float Side){
        using namespace Sand;
        const V X=(A.elbow-A.wrist).unit();
        const V Start=A.wrist+X*(Side<0?.062f:.051f);
        const auto WristFrame=FRotationMatrix::MakeFromXZ(WorldPoint(X),FVector::UpVector).ToQuat();
        Cuff->SetRelativeLocationAndRotation(WorldPoint(A.wrist),WristFrame);
        // A rounded elbow between two rigid chains. Transport the weave
        // around the outside of the bend instead of pinching it to a point.
        const V Upper=(A.shoulder-A.elbow).unit();
        const V Before=A.elbow-X*.087f,After=A.elbow+Upper*.087f;
        auto Path=[&](float T){
            if(T<.31f)return mix(Start,Before,T/.31f);
            if(T>.61f)return mix(After,A.shoulder+Upper*.014f,(T-.61f)/.39f);
            const float U=(T-.31f)/.30f;
            return mix(mix(Before,A.elbow,U),mix(A.elbow,After,U),U);
        };
        V Right=cross(Up,X).unit();
        for(int I=0;I<=Rows;++I){
            const float T=float(I)/Rows;
            const V F=(Path(T+.002f)-Path(T-.002f)).unit();
            Right=(Right-F*dot(Right,F)).unit();
            const V Lift=cross(F,Right);
            const float Gather=Shop::Visit::ease(T/.12f);
            const float Fold=expf(-sq((T-.18f)/.15f))+.73f*expf(-sq((T-.43f)/.13f));
            const V Center=Path(T)-Up*(.0085f*Fold*Gather);
            for(int J=0;J<=Sides;++J){
                const float Angle=Tau*(J%Sides)/Sides;
                const float Twist=Angle+Side*T*.81f+T*A.load*.23f;
                const float Bias=cosf(Twist*3.0f+.8f)+sinf(Twist*5.f+Side*1.2f);
                const float Ripple=.0024f*cosf(8*Twist+.5f*sinf(6*T))+.0018f*sinf(13*Twist+4*T);
                const float Crease=.0065f*Fold*sinf(44*T+.87f*Bias+Side+3.3f*sinf(Twist+T*3)+A.load*.55f);
                const float Dart=.0068f*expf(-sq((T-.26f-.088f*sinf(Twist+Side))/.047f));
                const float R=.048f+Gather*(.019f+.023f*T+Ripple+Crease+.003f*Bias-Dart);
                P[At(I,J)]=WorldPoint(Center+Right*(R*cosf(Angle))+Lift*(R*sinf(Angle)*.96f));
            }
        }
        for(int I=0;I<=Rows;++I)for(int J=0;J<=Sides;++J){
            const int K=At(I,J);
            const auto U=(P[At(I,(J+1)%Sides)]-P[At(I,(J+Sides-1)%Sides)]).GetSafeNormal();
            const auto T=P[At(FMath::Min(I+1,Rows),J)]-P[At(FMath::Max(0,I-1),J)];
            N[K]=(U^T).GetSafeNormal();
            Tangent[K]=FProcMeshTangent(U,false);
        }
        if(!Linen->GetProcMeshSection(0))
            Linen->CreateMeshSection(0,P,Faces,N,UV,Pigment,Tangent,false);
        else Linen->UpdateMeshSection(0,P,N,UV,Pigment,Tangent);
    }
};

#endif
// Keep the display mesh's vertex order and size stable. For the short draw
// only, cancel the rigid motion on the pad vertices. When the weapon leaves
// the frame, the tray keeps drawing those pads in its own coordinate space.
struct FCounterRests {
    UProceduralMeshComponent* Empty=nullptr;
    TArray<FVector> P;
    TArray<FVector> Rest;
    int First=0,Count=0;
    bool Moved=false;
    void Fit(USceneComponent* Tray,Sand::Mesh& Body,Sand::Mesh& Pads){
        if(!Pads.size)return;
        Empty=ForumPiece(Tray,Pads);
        First=Body.size;Count=Pads.size;
        P.SetNumUninitialized(First+Count);
        Rest.SetNumUninitialized(Count);
        for(int I=0;I<First;++I)P[I]=WorldPoint(Body.data[I].p);
        for(int I=0;I<Count;++I){
            const auto V=Pads.data[I];
            Rest[I]=P[First+I]=WorldPoint(V.p);
            Body.put(V.p,V.n,V.color);
        }
    }
    void Lift(UProceduralMeshComponent* Item,FVector Offset,bool Moving){
        if(!Empty||(!Moving&&!Moved))return;
        for(int I=0;I<Count;++I)P[First+I]=Rest[I]+Offset*(-1.);
        Item->UpdateMeshSection(0,P,TArray<FVector>(),TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>());
        Moved=Moving;
    }
};

// A self-contained underground space, streamed only during the intermission.
// All component transforms are relative to a single root in centimetres.
struct FArmoryScene {
    AActor* Room=nullptr;
#if defined(WITH_ENGINE) && WITH_ENGINE
    UProceduralMeshComponent* Stored[Sand::Armorer::StockSize]={};
    UProceduralMeshComponent* Preparation[Sand::BoutSupplies::Count]={};
    UPointLightComponent* RackLight=nullptr;
    TWeakObjectPtr<UCameraComponent> CounterCamera;
    bool SavedCrop=false,SavedOverride=false;
    EAspectRatioAxisConstraint SavedAxis=AspectRatio_MaintainXFOV;
#endif
    UProceduralMeshComponent *Tray=nullptr,*Goods[Sand::Armorer::Count]={};
    UProceduralMeshComponent* Alternatives[Sand::Armorer::StockSize-Sand::Armorer::Count]={};
    UProceduralMeshComponent*& SampleAt(int I){
        return I<Sand::Armorer::Count?Goods[I]:Alternatives[I-Sand::Armorer::Count];
    }
    FCounterRests Pads[Sand::Armorer::StockSize];
    UPointLightComponent *Lamp[2]={};
    UPointLightComponent *DoorLight=nullptr,*CounterLight=nullptr,*Clerestory=nullptr;
#if defined(WITH_ENGINE) && WITH_ENGINE
    USkeletalMeshComponent* Hands=nullptr;
    UAnimationAsset* Take=nullptr;
    UProceduralMeshComponent *Shade=nullptr,*Shutter=nullptr;
    FArmorerSleeve Sleeves[2];
    float LastAge=-1;
    Sand::Shop::Merchant::Gesture History[2]{};
    int32 Bones[2][3]{};
    void FitMerchant(USceneComponent* Root,Sand::Mesh& M){
        using namespace Sand::Shop::Merchant;
        shadeCloth(M,true);Shutter=ForumPiece(Root,M);
        shadeCloth(M,false);Shade=ForumPiece(Root,M);
        if(auto* Weave=ArenaFinish(TEXT("M_ClothShade"))){
            auto* Dye=UMaterialInstanceDynamic::Create(Weave,Shade);
            Dye->SetVectorParameterValue(TEXT("Variation"),FLinearColor(.017f,.009f,.012f));
            Shade->SetMaterial(0,Dye);
            auto* Damask=UMaterialInstanceDynamic::Create(Weave,Shutter);
            Damask->SetVectorParameterValue(TEXT("Variation"),FLinearColor(.86f,.59f,.49f));
            Shutter->SetMaterial(0,Damask);
        }
        Hands=NewObject<USkeletalMeshComponent>(Room);
        Hands->SetupAttachment(Root);
        Hands->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        auto* Model=Island<USkeletalMesh>(TEXT("Cast/Littoral41/SK_Minwoo"));
        Hands->SetSkeletalMeshAsset(Model);
        Hands->SetBoundsScale(1.7f);
        Hands->SetForcedLOD(1);
        Hands->SetAnimationMode(EAnimationMode::AnimationSingleNode);
        Hands->RegisterComponent();
        const FName Chain[2][3]={
            {TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r")},
            {TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l")}};
        for(int K=0;K<2;++K){
            for(int J=0;J<3;++J){
                Bones[K][J]=Hands->GetBoneIndex(Chain[K][J]);
                check(Bones[K][J]!=INDEX_NONE);
            }
            Sleeves[K].Sew(Root,K?1.f:-1.f,M);
        }
        // Evaluate a private instance on the game thread. The world never
        // ticks this mesh a second time after its wrist targets have been set.
        Take=Island<UAnimSequence>(TEXT("Cast/Portrait24/A_Minwoo_idle"));
        Hands->SetAnimation(Take);
        Hands->SetComponentTickEnabled(false);
        Hands->SetComponentSpaceTransformsDoubleBuffering(false);
        Hands->HideBoneByName(TEXT("head"),PBO_None);
        const int32 Skin=Hands->GetMaterialIndex(TEXT("Skin"));
        // Strip the costume, portrait and hair on this instance only. Skin
        // and fingernails still share the original morphs and skin weights.
        const int32 Nails=Hands->GetMaterialIndex(TEXT("Nails"));
        for(int32 Slot=0;Slot<Hands->GetNumMaterials();++Slot)
            if(Slot!=Skin&&Slot!=Nails)Hands->ShowMaterialSection(Slot,Slot,false,0);
        if(Skin!=INDEX_NONE)if(auto* Base=ArenaFinish(TEXT("M_SkinShade")))
            if(auto* Dye=Hands->CreateDynamicMaterialInstance(Skin,Base))
                Dye->SetVectorParameterValue(TEXT("Variation"),FLinearColor(.49f,.35f,.28f));
        if(Nails!=INDEX_NONE)if(auto* Base=ArenaFinish(TEXT("M_SkinShade")))
            if(auto* Dye=Hands->CreateDynamicMaterialInstance(Nails,Base))
                Dye->SetVectorParameterValue(TEXT("Variation"),FLinearColor(.65f,.43f,.39f));
        LastAge=-1;
    }
    void Serve(const Sand::Shop::Visit& V,bool Visible){
        using namespace Sand::Shop::Merchant;
        Shutter->SetRelativeLocation(FVector(0,0,60.f*shutter(V)));
        Hands->SetVisibility(Visible,false);Shade->SetVisibility(Visible,false);
        for(auto& Sleeve:Sleeves)Sleeve.Show(Visible);
        if(!Visible){LastAge=-1;return;}
        if(LastAge==V.age)return;
        const float Dt=V.age-LastAge;
        for(int K=0;K<2;++K){
            auto G=Gesture::at(V,K?1.f:-1.f);
            if(LastAge>=0&&Dt>0&&Dt<.12f)G.follow(History[K],Dt);
            Hands->SetMorphTarget(K?TEXT("ClaspL"):TEXT("ClaspR"),1-.9f*G.open);
            History[K]=G;
        }
        LastAge=V.age;
        const float Length=Take->GetPlayLength();
        if(Length>0)Hands->SetPosition(FMath::Fmod(V.age,Length),false);
        Hands->TickAnimation(0.f,false);
        Hands->RefreshBoneTransforms();
        auto& Pose=Hands->GetEditableComponentSpaceTransforms();
        const FVector ShoulderA=Pose[Bones[0][0]].GetLocation(),ShoulderB=Pose[Bones[1][0]].GetLocation();
        const FVector Mid=(ShoulderA+ShoulderB)*.5;
        const float Breath=FMath::Clamp(float((Mid.Z-134.9)*.52),-1.f,1.f);
        const Arm Arms[]={solve(V,-1,Breath,History[0]),solve(V,1,Breath,History[1])};
        const FVector Target=WorldPoint((Arms[0].shoulder+Arms[1].shoulder)*.5f);
        const FQuat Facing(FVector::UpVector,UE_DOUBLE_PI);
        // Keep the source torso inside the screen, even in the deepest
        // forward lean. The six solved link positions stay in room space.
        const FTransform Space(Facing,Target+FVector(14,0,0)-Facing.RotateVector(Mid));
        Hands->SetRelativeTransform(Space);
        Shade->SetRelativeLocation(FVector(Target.X-21.,0,0));
        // Work from freshly evaluated motion. Preserve forearm roll from
        // the take, rotate into each solved chain and seat the palm last.
        for(int K=0;K<2;++K){
            const auto& A=Arms[K];
            const Sand::V Ends[]={A.shoulder,A.elbow,A.wrist};
            for(int J=0;J<2;++J){
                auto& Link=Pose[Bones[K][J]];
                const FVector Before=Pose[Bones[K][J+1]].GetLocation()-Link.GetLocation();
                const FVector After=Space.InverseTransformVectorNoScale(WorldPoint(Ends[J+1]-Ends[J]));
                // Leave a small allowance inside the folds at the elbow.
                // Scale transverse tissue only. Preserve the endpoint and
                // the artist's roll on both links. Never scale the hands.
                const FVector CrossSection(.66,.66,1.);
                const FQuat Motion=Link.GetRotation();
                const FVector Inner=Motion.RotateVector(Motion.UnrotateVector(Before)*CrossSection);
                Link.SetScale3D(CrossSection*(After.Size()/FMath::Max(.01,Inner.Size())));
                const auto Turn=FQuat::FindBetweenVectors(Inner,After);
                Link.SetRotation((Turn*Link.GetRotation()).GetNormalized());
                Link.SetLocation(Space.InverseTransformPosition(WorldPoint(Ends[J])));
            }
            const auto Grip=FRotationMatrix::MakeFromXZ(WorldPoint(A.x),WorldPoint(A.z)).ToQuat();
            Pose[Bones[K][2]]=FTransform(Grip,WorldPoint(A.wrist)).GetRelativeTransform(Space);
            Sleeves[K].Pose(A,K?1.f:-1.f);
        }
        Hands->UpdateBounds();
        Hands->MarkRenderDynamicDataDirty();
    }
#endif
    static FVector Origin(){return FVector(0,0,-8500);}
    void Close(){
#if defined(WITH_ENGINE) && WITH_ENGINE
        if(auto* Camera=CounterCamera.Get()){
            Camera->SetConstraintAspectRatio(SavedCrop);
            Camera->bOverrideAspectRatioAxisConstraint=SavedOverride;
            Camera->SetAspectRatioAxisConstraint(SavedAxis);
        }
        for(auto& Item:Stored)Item=nullptr;
        RackLight=nullptr;
        CounterCamera.Reset();
#endif
        if(Room)Room->Destroy();
        Room=nullptr;Tray=nullptr;
#if defined(WITH_ENGINE) && WITH_ENGINE
        Shade=Shutter=nullptr;Hands=nullptr;Take=nullptr;
        for(auto& Item:Preparation)Item=nullptr;
        for(auto& Sleeve:Sleeves)Sleeve=FArmorerSleeve{};
#endif
        for(auto& Item:Goods)Item=nullptr;
        for(auto& Item:Alternatives)Item=nullptr;
        for(auto& Rest:Pads)Rest=FCounterRests{};
        for(auto& Wick:Lamp)Wick=nullptr;
        DoorLight=CounterLight=Clerestory=nullptr;
    }
    void Build(UWorld* World){
        Room=World->SpawnActor<AActor>();
        auto* Root=NewObject<USceneComponent>(Room);
        Room->SetRootComponent(Root);
        Root->RegisterComponent();
        Root->SetWorldLocation(Origin());
        Sand::Mesh M;
        Sand::Shop::buildRoom(M);
        ForumPiece(Root,M);
        Sand::Shop::bench(M);
        Sand::Shop::Merchant::rails(M);
        Tray=ForumPiece(Root,M);
#if defined(WITH_ENGINE) && WITH_ENGINE
        FitMerchant(Root,M);
        for(int I=0;I<Sand::BoutSupplies::Count;++I){
            Sand::Shop::supplyItem(M,I);
            Preparation[I]=ForumPiece(Tray,M);
        }
        Sand::Shop::Merchant::wallRail(M);
        ForumPiece(Root,M);
#endif
        Sand::Mesh Supports;
        for(int I=0;I<Sand::Armorer::StockSize;++I){
            const int Id=I%Sand::Armorer::Count,Form=I/Sand::Armorer::Count;
            if(!Sand::Armorer::item(Id)||Form>=Sand::Armorer::forms(Id))continue;
            Sand::Shop::Merchant::displayPiece(M,Supports,Id,Form);
            Pads[I].Fit(Tray,M,Supports);
            SampleAt(I)=ForumPiece(Tray,M);
#if defined(WITH_ENGINE) && WITH_ENGINE
            Sand::Shop::Merchant::wallPiece(M,Supports,Id,Form);
            Stored[I]=ForumPiece(Root,M);
#endif
        }
        auto Light=[&](FVector At,FLinearColor Color,float Lumens,float Radius,float Size,bool Shadows){
            auto* L=NewObject<UPointLightComponent>(Room);
            L->SetupAttachment(Root);
            L->SetRelativeLocation(At);
            L->SetIntensityUnits(ELightUnits::Lumens);
            L->SetLightColor(Color);
            L->SetIntensity(Lumens);
            L->SetAttenuationRadius(Radius);
            L->SetSourceRadius(Size);
            L->SetCastShadows(Shadows);
#if defined(WITH_ENGINE) && WITH_ENGINE
            if(Shadows){L->ContactShadowLengthInWS=true;L->ContactShadowLength=4.f;}
#endif
            L->RegisterComponent();
            return L;
        };
#if defined(WITH_ENGINE) && WITH_ENGINE
        RackLight=Light(FVector(-241,-168,257),FLinearColor(1.f,.745f,.438f),0,147,14,false);
#endif
        for(int I=0;I<2;++I)
            Lamp[I]=Light(WorldPoint(Sand::Shop::Light[I]),FLinearColor(1.f,.52f,.23f),430,510,18,true);
        // Diffuse skylight leaking in from the arena door. The aperture
        // behind the counter stays dark, with only hands and sleeves lit.
        DoorLight=Light(FVector(-300,162,208),FLinearColor(.58f,.76f,1.f),215,390,75,false);
        CounterLight=Light(FVector(-99,-24,185),FLinearColor(1.f,.83f,.61f),213,232,23,true);
        Clerestory=Light(FVector(-416,132,276),FLinearColor(.87f,.91f,1.f),155,325,48,false);
    }
    void Frame(UWorld* World,AArenaView* View,const Sand::Shop::Visit& V,float Aspect){
        if(!Room)Build(World);
        // Absolute phase, so cancellation and a resumed night need no light history.
        const float Night=V.night();
        DoorLight->SetIntensity(FMath::Lerp(215.f,12.f,Night));
        CounterLight->SetIntensity(FMath::Lerp(213.f,17.f,Night));
        Clerestory->SetIntensity(FMath::Lerp(155.f,8.f,Night));
        for(int I=0;I<2;++I){
            const float T=V.age+I*.79f;
            Lamp[I]->SetIntensity(FMath::Lerp(430.f,166.f,Night)+17*FMath::Sin(T*4.4f)+9*FMath::Cos(T*14.3f));
        }
        const bool Visible=Sand::Shop::Merchant::serving(V);
#if defined(WITH_ENGINE) && WITH_ENGINE
        for(int Id:Sand::Shop::Visit::slots)for(int Form=0;Form<Sand::Armorer::forms(Id);++Form)
            Stored[Sand::Armorer::shelf(Id,Form)]->SetVisibility(V.stored(Id)&&V.shown[Id]==Form,false);
        RackLight->SetRelativeLocation(FVector(V.rackX*100,-168,261));
        RackLight->SetIntensity(98.f*V.rackPan);
        for(int I=0;I<Sand::BoutSupplies::Count;++I)
            Preparation[I]->SetVisibility(Visible&&V.supplies&&V.supply==I,false);
        Serve(V,Visible);
#endif
        Tray->SetVisibility(Visible,false);
        auto* Active=Sand::Armorer::item(V.display)?SampleAt(V.sample()):nullptr;
        for(int I=0;I<Sand::Armorer::StockSize;++I){
            if(auto* Item=SampleAt(I))Item->SetVisibility(Visible&&Item==Active&&V.hasProduct(),false);
            if(Pads[I].Empty)Pads[I].Empty->SetVisibility(Visible&&!V.supplies&&I==V.sample()&&!V.hasProduct(),false);
        }
        if(Visible){
            const float X=Sand::Shop::trayX(V.reach,V.push);
            Tray->SetRelativeLocation(FVector(100*X,0,0));
            // Clear the thumb pads vertically before the player draws the
            // purchase towards the lower edge of the frame.
            const float Draw=Sand::Shop::Visit::ease((V.lift-.28f)/.72f);
            if(Active){
                const float Drop=Sand::Shop::Visit::ease((Draw-.69f)/.31f);
                const float Rise=14*FMath::Sin(V.lift*3.141593f);
                const FVector Offset(-86*Draw,0,Rise-52*Drop);
                Active->SetRelativeLocation(Offset);
                if(V.hasProduct())Pads[V.sample()].Lift(Active,Offset,V.lift>0);
            }
        }
        auto* Camera=View->GetCameraComponent();
#if defined(WITH_ENGINE) && WITH_ENGINE
        // The reward cut can inherit a 16:9 cinematic crop. Widen the
        // lens once for the actual viewport and leave the old cut intact.
        if(!CounterCamera.IsValid()){
            CounterCamera=Camera;
            SavedCrop=Camera->bConstrainAspectRatio;
            SavedOverride=Camera->bOverrideAspectRatioAxisConstraint;
            SavedAxis=Camera->AspectRatioAxisConstraint;
        }
        Camera->SetConstraintAspectRatio(false);
        Camera->bOverrideAspectRatioAxisConstraint=true;
        Camera->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
#endif
        auto& Post=Camera->PostProcessSettings;
        Post.AutoExposureBias=FMath::Lerp(.42f,-.78f,Night);
        Post.VignetteIntensity=FMath::Lerp(.37f,.63f,V.prone());
        Post.ColorSaturation=FVector4(1,1,1,.92f);
        const float Detail=V.detail();
        Post.DepthOfFieldFocalDistance=FMath::Lerp(FMath::Lerp(255.f,FMath::Lerp(140.f,241.f,V.registerView()),V.focus()),75.f,Detail);
        Post.DepthOfFieldFstop=FMath::Lerp(FMath::Lerp(6.f,3.2f,V.focus()),5.6f,Detail);
        const float Lens=FMath::Lerp(FMath::Lerp(81.f,69.f,V.focus()),46.f,Detail);
        Camera->SetFieldOfView(2.f*FMath::RadiansToDegrees(FMath::Atan(
            FMath::Tan(FMath::DegreesToRadians(Lens*.5f))*FMath::Clamp(Aspect/1.77778f,1.f,1.48f))));
        View->GateOffset=FVector2D::ZeroVector;
        const float Slide=.893f*V.registerView()*(1-Detail)*FMath::Clamp(Aspect/1.77778f,1.f,1.48f);
        View->SetActorLocationAndRotation(Origin()+WorldPoint(V.eye())-FVector(0,100*Slide,0),WorldPoint(V.direction()).Rotation());
    }
};
#endif // BBAEBIUS_MERCHANT_FIT_ONLY
