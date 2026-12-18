#include "StoryEpilogue.h"
#include "FacePerformance.h"
#include "CourtPerformance.h"
#include "RoyalCloth.h"

// Absolute film time, metres, +Z up. Neither scrubbing nor an extra draw
// at the same time may advance a constraint, a blink or a grain of ash.
namespace Sand::SupperAct {
using Film=StoryEpilogue;
constexpr V Seat{.754f,0,0};
inline V stage(V p){return Seat+V{-p.x,-p.y,p.z};}
inline V actor(V p){return {Seat.x-p.x,-p.y,p.z};}
struct Pose {
    float lift,swallow,heed,belch,breath,belly,blink,jaw,lean,nod,glance,food;
};
inline Pose at(const Film& f){
    auto ramp=[&](float t,float d){return f.phase(t,d);};
    auto accent=[&](float t,float attack,float release){
        return ramp(t,attack)-ramp(t+attack,release);
    };
    const float t=float(f.time);
    const float lift=ramp(9.65f,1.16f)-ramp(11.15f,1.07f);
    const float swallow=accent(11.13f,.18f,.34f),heed=ramp(13.15f,.53f)-ramp(16.98f,.43f);
    const float belch=accent(float(Film::Belch)-.08f,.23f,.57f);
    const float breath=.17f*sinf(2.95f*t)+.74f*accent(18.05f,.55f,1.21f);
    const float belly=heed*(.55f+.27f*sinf(t*11.5f)+.18f*sinf(t*17.1f));
    const float blink=accent(8.77f,.07f,.115f)+accent(11.19f,.065f,.14f)+
        accent(13.35f,.075f,.13f)+accent(15.92f,.06f,.14f)+accent(17.52f,.061f,.2f);
    const float jaw=.032f+.32f*(ramp(10.45f,.32f)-ramp(10.98f,.22f))+
        .72f*belch+.057f*breath;
    return {lift,swallow,heed,belch,breath,belly,blink,jaw,
        .16f-.065f*lift+.089f*heed-.21f*belch-.036f*breath,
        .37f-.255f*lift-.13f*swallow+.2f*heed-.60f*belch-.051f*breath,
        .08f*lift-.16f*heed+.065f*accent(14.02f,.45f,.56f),
        ramp(9.57f,.16f)-ramp(10.88f,.22f)};
}

// Two links keep their measured lengths. Any unreachable socket leaves
// an explicit residual. The utensil always follows the actual hand.
struct Chain {V mid,end;};
inline Chain solve(V root,float a,float b,V goal,V pole){
    V d=goal-root;
    V u=d.len()>.0001f?d.unit():Film::X;
    const float r=cap(d.len(),fabsf(a-b)+.001f,a+b-.001f);
    const float x=(r*r+a*a-b*b)*.5f/r;
    V v=pole-u*dot(pole,u);
    if(v.len()<.001f)v=cross(u,fabsf(u.z)<.9f?Up:Film::Y);
    return {root+u*x+v.unit()*sqrtf(fmaxf(.0f,a*a-x*x)),root+u*r};
}
struct Spoon {
    V edge,flat,axis,grip;
    V wrist()const{
        // ClaspR closes across local X, as on the signet. Point -Z
        // down the forearm and keep the thumb above the handle.
        return grip-palm();
    }
    V handZ()const{
        V z={.88f,.12f,.42f};
        return (z-axis*dot(axis,z)).unit();
    }
    V palm()const{
        const V p=CourtAct::palm(false),z=handZ();
        return axis*p.x+cross(z,axis)*p.y+z*p.z;
    }
};
inline Spoon spoon(const Film& f,const Pose& p,V lip){
    const float u=p.lift;
    const float dip=f.phase(9.07f,.49f),park=f.phase(11.80f,.54f);
    const V base{.108f+.035f*(1-dip),-.035f,.531f+.073f*(1-dip)+.051f*park};
    V edge=mix(base,lip,u)+Up*(.105f*sinf(Tau*.5f*u));
    const V axis=mix({.665f,-.52f,.54f},{-.63f,-.76f,-.135f},u).unit();
    const V flat=V{axis.x,axis.y,-.078f*u}.unit();
    return {edge,flat,axis,edge+flat*.071f+axis*.169f};
}
inline void utensil(Mesh& m,Spoon s,float food,V actual){
    const V center=s.edge+s.flat*.036f+(actual-s.grip);
    const V side=s.flat.right().unit(),normal=cross(s.flat,side);
    const auto rim=[&](int i,float scale,float depth){
        const float a=Tau*i/24;
        return center+(s.flat*(.036f*cosf(a))+side*(.025f*sinf(a)))*scale+normal*depth;
    };
    for(int i=0;i<24;++i){
        const V a=rim(i,1,0),b=rim(i+1,1,0);
        const V c=rim(i,.72f,-.0085f),d=rim(i+1,.72f,-.0085f);
        Gatework::quad(m,a,b,d,c,0x997049);
        Gatework::tri(m,c,d,center-normal*.014f,0x835639);
        Gatework::tri(m,b,a,center-normal*.018f,0x543621);
        // A spent spoon shows the inside of the bowl.
        const float radius=.35f+.53f*food,level=-.017f+.015f*food;
        Gatework::tri(m,rim(i,radius,level),rim(i+1,radius,level),
              center+normal*(.006f*food+level),0xe4b87c);
    }
    const V neck=actual-s.axis*.169f;
    Gatework::post(m,neck-s.axis*.005f,actual+s.axis*.051f,.005f,.009f,0x835439,12);
    for(float x:{.039f,.047f})Gatework::post(m,actual+s.axis*x,actual+s.axis*(x+.003f),.0095f,.0095f,Brass,12);
}
inline Film::Camera frame(const Film& f,const Game& g,V head){
    const V chest=mix(head,V{.63f,0,.51f},.49f);
    switch(f.shot()){
        case Film::Supper:return {{-.92f,-1.67f,1.16f},mix(chest,Film::Bowl,.24f)+Up*.062f,54};
        case Film::Plea:return {{-.55f,-1.57f,1.14f},chest+Up*.045f,53};
        case Film::Release:{
            auto c=f.camera(g);
            const float u=f.phase(18.31f,2.94f);
            c.aim=mix(chest+Up*.045f,V{.56f,0,2.90f},u);
            return c;
        }
        default:return f.camera(g);
    }
}
inline float fov(float lens,float aspect){
    return 720.f/Tau*atanf(tanf(lens*Tau/720.f)*cap(aspect*9/16,1,2));
}

// Hand-local bronze ewer. The pivot goes through the grip, 20 cm
// from the body of the vessel. The signet pose maps hand +X to up.
inline void ewer(Mesh& m){
    constexpr V x{1,0,0},y{0,1,0},z{0,0,1};
    struct Profile {float height,radius;Tint tone;};
    constexpr Profile rows[]={{-.155f,.053f,0x68412d},{-.145f,.085f,Brass},
        {-.129f,.086f,0x805137},{-.103f,.114f,0x88543b},{-.055f,.134f,0x925c40},
        {0,.142f,0x935e43},{.038f,.138f,0x935e43},{.078f,.122f,0x845238},
        {.110f,.095f,0x845238},{.137f,.072f,Brass},{.153f,.067f,0x7d5033},
        {.192f,.064f,0x805137},{.208f,.070f,Brass},{.221f,.078f,Brass},
        {.225f,.073f,Gold},{.224f,.061f,0x633819},{.193f,.055f,0x462d22},
        {.136f,.057f,Black}};
    const V center=y*(-.20f);
    for(int k=0;k<17;++k)for(int i=0;i<44;i++){
        auto vertex=[&](int row,int index){
            const float a=Tau*index/44;
            const V radial=y*cosf(a)+z*sinf(a);
            const auto& p=rows[row];
            const auto& lo=rows[row?row-1:row];
            const auto& hi=rows[row<17?row+1:row];
            m.put(center+x*p.height+radial*p.radius,
                (radial*(hi.height-lo.height)-x*(hi.radius-lo.radius)).unit(),rows[k].tone);
        };
        vertex(k,i);vertex(k,i+1);vertex(k+1,i);
        vertex(k+1,i);vertex(k,i+1);vertex(k+1,i+1);
    }
    Gatework::post(m,center-x*.156f,center-x*.153f,.053f,.053f,Iron,40);
    Gatework::post(m,center+x*.133f,center+x*.136f,.061f,.061f,Black,40);
    for(float sign:{-1.f,1.f}){
        V prev{};
        for(int k=0;k<=12;k++){
            float a=Tau*k/48;
            V p=x*(sign*(.056f+.042f*sinf(a)))-y*(.108f*(1-cosf(a)));
            if(k)Gatework::post(m,prev,p,.011f,.011f,Brass,10);
            prev=p;
        }
    }
    Gatework::post(m,x*(-.061f),x*.061f,.013f,.013f,0x542f22,16);
}
inline V ash(float u,float a,float seed,V lip){
    const float wave=sinf(Tau*.5f*u);
    // Lose the launch correction before the camera catches the cloud.
    return Film::flight(u)+(lip-Film::flight(0))*(1-Film::ease(u/.15f))+
        dir(a+u*8)*(.128f*wave+.085f*seed*u)+Up*(.21f*wave*sinf(a+u*14));
}
inline void grains(Mesh& m,float t,V lip,V mouth){
    auto grain=[&](V p,float r,Tint dye){
        for(int k=0;k<4;k++){
            V a=p+dir(k*Tau/4)*r,b=p+dir((k+1)*Tau/4)*r;
            Gatework::tri(m,a,b,p+Up*r,dye);
            Gatework::tri(m,b,a,p-Up*r,dye);
        }
    };
    Dice rng{238};
    const V hidden=Film::Bowl-Up*.17f;
    for(int i=0;i<168;i++){
        float seed=rng.roll(),a=Tau*rng.roll(),r=.006f+.009f*rng.roll();
        float u=(t-1.92f-1.59f*seed)/5.63f;
        grain(u>=0&&u<1?ash(u,a,seed,lip):hidden,r,i%3?0xf5e4be:0xad9886);
    }
    for(int i=0;i<92;i++){
        float seed=rng.roll(),u=cap((t-17.54f-1.45f*seed)/2.43f);
        V p=hidden;
        if(u>0&&u<1)p=mouth+Up*(3.1f*u)+dir(Tau*(seed*9.37f+u*1.25f))*(.57f*u)-
            Film::X*(.52f*sinf(u*3));
        grain(p,.009f+.018f*seed,i%2?Gold:0xfff5c3);
    }
}
// Reuse the fitted shoulder-to-cuff pattern without integrating the court
// mantle. Sleeve goals are a pure function of this frame's posed bones.
inline void sleeves(Mesh& m,Court::RoyalCloth& cloth,const Court::RoyalCloth::Rig& rig){
    using Cloth=Court::RoyalCloth;
    const int first=m.size;
    for(int i=0;i<2;i++){
        cloth.sleeveGoals(rig,i,false);
        auto& sleeve=cloth.sleeves[i];
        for(auto& n:sleeve.nodes)n.p=n.goal;
        sleeve.surface(m,Cloth::Rig{},[](int col,int row){
            return shade(row==Cloth::Length-2?0x876745u:row>Cloth::Length-5?0x433129u:0x604839u,
                         .94f+.05f*cosf(col*1.57f+row*.29f));
        },false);
    }
    // Tight folds at the inside of a bent elbow can be below V::unit's
    // cutoff before the lattice is scaled to metres.
    for(int i=first;i<m.size;++i)m.data[i].n=m.data[i].n.unit();
}

// The projected face uses the team's 478-point topology. Animate the
// inner lip rims separately, then read the same vertices sent to the GPU.
constexpr int DinerRole=3;
inline V expression(int i,V rest,const CourtAct::Portrait& shape,const Pose& p){
    float weight=shape.weight(rest);
    switch(i){
        case 13:case 82:case 312:case 12:case 37:case 267:weight=0;break;
        case 14:case 87:case 317:case 15:case 84:case 314:weight=1;break;
    }
    return rest+CourtAct::Portrait::travel*(weight*p.jaw);
}
inline V bite(V upper,V lower){return mix(upper,lower,.56f);}

struct Grasp {
    Spoon tool;
    V x,z,wrist;
    V palm()const{
        const auto p=CourtAct::palm(false);
        return x*p.x+cross(z,x)*p.y+z*p.z;
    }
};
constexpr V ElbowPole{.17f,-.8f,-1};
inline Grasp grasp(const Film& f,const Pose& p,V lip,V root,float a,float b){
    // Thumb towards the spoon bowl. As it clears the cauldron, roll
    // from a steep scoop into a level bite. Measure the arm after the
    // chest turn. Solve handle and forearm together, without frame history.
    const float u=p.lift,bend=sinf(u*Tau*.5f);
    const V guide=V{.065f-.81f*u,-.38f-.22f*u-.31f*bend,.92f-.94f*u-.153f*bend}.unit();
    Grasp r{spoon(f,p,lip),{},{},{}};
    auto& s=r.tool;
    // Bring the spent spoon back with the torso before the belch.
    s.edge=s.edge+V{.112f,-.092f,.054f}*f.phase(11.74f,.67f);
    r.wrist=s.edge+guide*.20f;
    for(int i=0;i<10;++i){
        auto arm=solve(root,a,b,r.wrist,ElbowPole);
        const V back=(arm.mid-arm.end).unit();
        s.axis=(guide-back*(.70f*dot(guide,back))).unit();
        s.flat=V{s.axis.x,s.axis.y,-.078f*u}.unit();
        s.grip=s.edge+s.flat*.071f+s.axis*.169f;
        r.x=s.axis*(-1);
        r.z=(back-r.x*dot(r.x,back)).unit();
        r.wrist=s.grip-r.palm();
    }
    return r;
}
inline Film::Camera inspect(const Film& f,const Game& g,V head,bool side){
    auto c=frame(f,g,head);
    if(f.shot()==Film::Supper||f.shot()==Film::Plea){
        // Keep the spoon arm on the far side. The alternate angle looks
        // across the lips, clear of the handle, without turning the actor.
        c.eye=side?V{-.065f,1.93f,1.04f}:V{-1.51f,.89f,1.19f};
    }else if(f.shot()==Film::Release)c.eye.y=-c.eye.y;
    return c;
}

// Cut the front over both raised thighs. The back ends at the seat.
// The shoulder line, neck, pelvis and knees all come from this pose.
using Wool=Court::RoyalCloth;
struct Cut {
    Wool::Rig body;
    V knees[2];
    static constexpr int Width=64,Rows=17;
    static constexpr Tint Dye=0x604839,Seam=0x876745;
    void align(){
        body.side=(body.arms[1].shoulder-body.arms[0].shoulder).unit();
        body.front=cross(body.side,body.neck-body.origin).unit();
        body.up=cross(body.front,body.side);
    }
    static float square(float x){return x*(1.50f-.50f*x*x);}
    void wear(Mesh& m,Wool& cloth,const Pose& p)const{
        const auto& r=body;
        const V mid=mix(r.arms[0].shoulder,r.arms[1].shoulder,.5f);
        const V lap=mix(knees[0],knees[1],.5f);
        const float span=(knees[0]-knees[1]).len()*.5f+.126f;
        const float shoulder=(r.arms[0].shoulder-r.arms[1].shoulder).len()*.5f;
        const float breath=.009f*p.belly+.012f*p.belch+.006f*p.breath;
        // A continuous loom from the neckline to the hem. Use one ring
        // per station so a loose front never grows a pointed centre seam.
        Wool::Panel<Width,Rows> panel;
        for(int i=0;i<Width;++i){
            const float a=Tau*i/Width,c=cosf(a),s=sinf(a);
            const float fold=.0045f*sinf(11*a+.53f)+.002f*sinf(23*a);
            const V radial=r.front*c+r.side*s;
            auto row=[&](int j,V center,float depth,float width,float gather){
                panel.at(i,j).p=center+r.front*(depth*c)+r.side*(width*s)+radial*(fold*gather);
            };
            const V opening=r.neck+r.up*(.021f-.024f*c)+r.front*(.006f+.067f*c)+r.side*(.071f*s);
            panel.at(i,0).p=opening-r.up*.014f-radial*.003f;
            panel.at(i,1).p=opening;
            panel.at(i,2).p=opening+radial*.014f+r.up*.002f;
            row(3,mid+r.up*(.073f-.023f*c),.115f,shoulder*.77f,.19f);
            row(4,mid+r.up*.053f,.157f,shoulder+.026f,.5f);
            row(5,mid+r.up*.012f,.179f,shoulder+.042f,.7f);
            row(6,mid-r.up*.042f,.184f,shoulder+.026f,.9f);
            row(7,mid-r.up*.100f,.178f,shoulder+.002f,1);
            row(8,mix(mid,r.origin,.35f),.168f+breath*.55f,.222f,1);
            row(9,mix(mid,r.origin,.47f),.161f+breath,.213f,.79f);
            row(10,mix(mid,r.origin,.53f),.167f+breath,.213f,.48f);
            row(11,mix(mid,r.origin,.57f),.179f+breath,.226f,.85f);
            const V hip=r.origin;
            const V forward=(lap-hip-Up*(lap.z-hip.z)).unit(),across=forward.right();
            const float front=cap(c*1.33f),acrossLegs=square(s);
            const V back=hip+forward*(.181f*c)+across*(.254f*s);
            const V knee=lap+across*(span*acrossLegs)+forward*(.016f*c+.043f*sq(acrossLegs));
            const V hem=mix(back,knee,front);
            const V waist=panel.at(i,11).p;
            V lapel=mix(waist,hem,.265f);
            lapel.z=waist.z-.051f+.019f*front;
            const float drape=.116f-.038f*sq(acrossLegs)+fold;
            panel.at(i,12).p=lapel;
            panel.at(i,13).p=mix(hem,lapel,.35f)+Up*(drape*.74f);
            panel.at(i,14).p=hem+Up*(drape-.013f);
            panel.at(i,15).p=hem+Up*(drape-.065f)+radial*.017f;
            panel.at(i,16).p=hem+Up*(drape-.142f)+radial*.029f;
            panel.at(i,17).p=hem+Up*(drape-.158f)+radial*.031f;
        }
        const int start=m.size;
        panel.surface(m,Wool::Rig{},[](int i,int j){
            return shade(j==1||j==16?Seam:j==10?0x493127u:Dye,
                .93f+.049f*sinf(3.3f*i+j*.21f)+.046f*cosf(.7f*i-j*.28f));
        },false);
        sleeves(m,cloth,r);
        // Fold the sleeve caps into the yoke. Each outer vertex is the
        // actual sleeve root, including at the maximum elbow flexion.
        for(int arm=0;arm<2;++arm){
            const V joint=r.arms[arm].shoulder;
            auto& sleeve=cloth.sleeves[arm];
            auto capPoint=[&](int i,float u){
                const V seam=sleeve.at(i,0).p;
                return mix(joint,mid,.53f*u)+(seam-joint)*(1-.42f*u)+r.up*(.033f*sinf(2.5f*u));
            };
            for(int i=0;i<Wool::Sides;++i)for(int j=0;j<5;++j){
                const float u=j*.2f,v=u+.2f;
                Court::patch(m,capPoint(i,u),capPoint(i+1,u),capPoint(i+1,v),capPoint(i,v),
                    sleeve.at(i,0).p-joint,j==0?Seam:Dye);
            }
        }
        for(int i=start;i<m.size;++i)m.data[i].n=m.data[i].n.unit();
    }
};
} // namespace Sand::SupperAct

#if !defined(BBAEBIUS_SUPPER_MATH_ONLY)
#if defined(WITH_ENGINE) && WITH_ENGINE
#include "AnimationRuntime.h"
#include "Components/PoseableMeshComponent.h"

// Keep this poseable copy separate from the champion. Its head is the
// team's projected cast portrait on the sampled, unscaled skull frame.
struct FEpilogueDiner {
    using V=Sand::V;
    UPoseableMeshComponent* Body=nullptr;
    USkeletalMesh* Model=nullptr;
    UProceduralMeshComponent* Face=nullptr;
    TUniquePtr<FCombatThroat> Join;
    TArray<FVector> Points,Normals;
    struct Tuft {int a,b,c;float x,y,u,v;};
    std::vector<Tuft> Tufts;
    Sand::Dice Random{381};
    TUniquePtr<Sand::Court::RoyalCloth> Cloth;
    TArray<FTransform> Neutral;
    TMap<FName,float> Curves;
    static V M(const FVector& p){return {float(.01*p.X),float(.01*p.Y),float(.01*p.Z)};}
    bool Bind(AActor* Owner,USceneComponent* Root){
        Model=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Headland/Cast/Littoral41/SK_Minwoo.SK_Minwoo"));
        if(!Model)return false;
        const auto& Ref=Model->GetRefSkeleton();
        for(FName Name:{FName("pelvis"),FName("spine_01"),FName("neck_01"),FName("head"),
                FName("upperarm_r"),FName("lowerarm_r"),FName("hand_r"),FName("upperarm_l"),
                FName("lowerarm_l"),FName("hand_l"),FName("thigh_l"),FName("calf_l"),FName("foot_l"),
                FName("thigh_r"),FName("calf_r"),FName("foot_r")})
            if(Ref.FindBoneIndex(Name)==INDEX_NONE)return false;
        Body=NewObject<UPoseableMeshComponent>(Owner);
        Body->SetupAttachment(Root);
        Body->SetRelativeLocationAndRotation(WorldPoint(Sand::SupperAct::Seat),FRotator(0,180,0));
        Body->SetSkinnedAssetAndUpdate(Model);
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetForcedLOD(1);
        Body->SetBoundsScale(1.55f);
        Body->RegisterComponent();
        // Sample the idle once. Restore it before solving each film time.
        if(auto* Idle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Headland/Cast/Portrait24/A_Minwoo_idle.A_Minwoo_idle"))){
            auto* Sample=NewObject<USkeletalMeshComponent>(Owner);
            Sample->SetupAttachment(Root);
            Sample->SetVisibility(false);
            Sample->SetCastShadow(false);
            Sample->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Sample->SetSkeletalMeshAsset(Model);
            Sample->RegisterComponent();
            Sample->PlayAnimation(Idle,false);
            Sample->SetPosition(.42f,false);
            Sample->TickAnimation(0,false);
            Sample->RefreshBoneTransforms();
            Body->CopyPoseFromSkeletalComponent(Sample);
            Sample->DestroyComponent();
        }
        Neutral=Body->BoneSpaceTransforms;
        if(Neutral.Num()!=Ref.GetNum())return false;
        if(!FPaths::FileExists(FPaths::ProjectContentDir()/TEXT("Field/Heads.bin")))return false;
        const auto& Rest=FPortrait::For(Sand::SupperAct::DinerRole);
        auto* Material=FPortrait::Surface();
        if(!Material||Rest.Points.Num()<478)return false;
        // Face also carries the trapezius. Keep it and Skin, suppress only
        // the skinned head and the modern uniform, including its hair cards.
        const int Skin=Body->GetMaterialIndex(TEXT("Skin")),Trap=Body->GetMaterialIndex(TEXT("Face"));
        const int Nails=Body->GetMaterialIndex(TEXT("Nails"));
        if(Skin==INDEX_NONE||Trap==INDEX_NONE)return false;
        for(int I=0;I<Body->GetNumMaterials();++I)if(I!=Skin&&I!=Trap&&I!=Nails)
            for(int L=0;L<Model->GetLODNum();++L)Body->ShowMaterialSection(I,I,false,L);
        if(auto* SkinShade=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BBAEBIUS/Generated/M_SkinShade.M_SkinShade")))
            for(int I:{Skin,Trap})if(auto* Dye=Body->CreateDynamicMaterialInstance(I,SkinShade))
                Dye->SetVectorParameterValue(TEXT("Variation"),FLinearColor(.64f,.43f,.37f));
        Body->HideBoneByName(TEXT("head"),PBO_None);
        Face=NewObject<UProceduralMeshComponent>(Owner);
        Face->SetupAttachment(Body);
        Face->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Face->SetMaterial(0,Material);
        Points=Rest.Points;
        Normals=Rest.Normals;
        Face->CreateMeshSection(0,Points,Rest.Indices,Normals,Rest.Tex,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
        Face->RegisterComponent();
        // Pin to the same neck profile as the combat cast. Poseable bodies
        // supply both transforms here, without an extra world tick delegate.
        Join=MakeUnique<FCombatThroat>();
        if(!Join->Bind(Face))return false;
        Sand::Court::Head Cap;
        for(int I=0;I<Rest.Indices.Num();I+=3){
            const int A=Rest.Indices[I],B=Rest.Indices[I+1],C=Rest.Indices[I+2];
            const V a=M(Points[A]),b=M(Points[B]),c=M(Points[C]);
            Cap.face.push_back({a,b,c});
            // Fit short salt-and-pepper tufts to the lower cheeks and
            // chin triangles. Their barycentric roots travel with the jaw.
            const int count=int(Sand::cross(b-a,c-a).len()*57000);
            for(int K=0;K<count;++K){
                float x=Random.roll(),y=Random.roll();
                if(x+y>1){x=1-x;y=1-y;}
                const V q=a+(b-a)*x+(c-a)*y;
                const float z=q.z-M(Points[14]).z;
                if(q.x<.026f||z<-.068f||z>-.020f+.044f*Sand::cap((fabsf(q.y)-.031f)*27))continue;
                Tufts.push_back({A,B,C,x,y,Random.roll(),Random.roll()});
            }
        }
        Sand::Mesh Hair;
        Cap.hair(Hair);
        for(int I=0;I<Hair.size;++I){
            auto& v=Hair.data[I];
            const float grey=Sand::cap((fabsf(v.p.y)-.042f)*28.f)*Sand::cap((.108f-v.p.z)*16.f);
            v.color=Sand::shade(v.color,1.03f+.89f*grey);
        }
        ForumPiece(Face,Hair);
        Cloth=MakeUnique<Sand::Court::RoyalCloth>();
        return true;
    }
    // Recompose only the chain being solved. Local rotations keep every
    // child (fingers, cuffs, head) on the same hierarchy.
    FTransform Bone(FName Name)const{
        const auto& Ref=Model->GetRefSkeleton();
        int32 I=Body->GetBoneIndex(Name);
        FTransform T=Body->BoneSpaceTransforms[I];
        for(I=Ref.GetParentIndex(I);I!=INDEX_NONE;I=Ref.GetParentIndex(I))
            T=T*Body->BoneSpaceTransforms[I];
        return T;
    }
    void Put(FName Name,FTransform CS){
        int32 I=Body->GetBoneIndex(Name);
        const FName Parent=Body->GetParentBone(Name);
        Body->BoneSpaceTransforms[I]=Parent.IsNone()?CS:CS.GetRelativeTransform(Bone(Parent));
    }
    void Turn(FName Name,double Pitch,double Yaw){
        auto T=Bone(Name);
        T.SetRotation((FQuat(FVector::UpVector,Yaw)*FQuat(FVector::RightVector,Pitch)*
                       T.GetRotation()).GetNormalized());
        Put(Name,T);
    }
    void Limb(FName Upper,FName Lower,FName End,V goal,V pole,FQuat orientation){
        using namespace Sand::SupperAct;
        FTransform a=Bone(Upper),b=Bone(Lower),c=Bone(End);
        const V root=M(a.GetLocation()),mid=M(b.GetLocation()),tip=M(c.GetLocation());
        const auto ik=solve(root,(mid-root).len(),(tip-mid).len(),goal,pole);
        auto swing=[&](FName Name,FTransform T,V from,V to){
            FQuat delta=FQuat::FindBetweenNormals(WorldPoint(from.unit())*.01,WorldPoint(to.unit())*.01);
            T.SetRotation((delta*T.GetRotation()).GetNormalized());
            Put(Name,T);
        };
        swing(Upper,a,mid-root,ik.mid-root);
        b=Bone(Lower);
        swing(Lower,b,M(Bone(End).GetLocation()-b.GetLocation()),ik.end-ik.mid);
        c=Bone(End);
        c.SetRotation(orientation);
        Put(End,c);
    }
    V Portrait(const FTransform& Skull,const FTransform& Neck,const Sand::SupperAct::Pose& p,Sand::Mesh& m){
        const auto& Rest=FPortrait::For(Sand::SupperAct::DinerRole);
        const Sand::CourtAct::Portrait Shape{float((Rest.Points[13].Z+Rest.Points[14].Z)*.005),
            float(Rest.Points[152].Z*.01)};
        Face->SetRelativeTransform(Skull);
        for(int I=0;I<Points.Num();++I){
            const V P=M(Rest.Points[I]),N=M(Rest.Normals[I]*100.);
            Points[I]=WorldPoint(Sand::SupperAct::expression(I,P,Shape,p));
            Normals[I]=(Rest.Normals[I]+WorldPoint(Shape.normalDelta(P,N))*(.01*p.jaw)).GetSafeNormal();
        }
        auto Close=[&](int A,int B){
            const FVector delta=(Rest.Points[B]-Rest.Points[A])*double(p.blink);
            Points[A]+=delta*.78;
            Points[B]=Points[B]-delta*.20;
        };
        Close(160,144);Close(159,145);Close(158,153);Close(157,154);
        Close(387,373);Close(386,374);Close(385,380);Close(384,381);
        Face->UpdateMeshSection(0,Points,Normals,Rest.Tex,TArray<FColor>(),TArray<FProcMeshTangent>());
        using Profile=Sand::Court::Throat;
        auto& Pts=Join->Points;
        auto& Ns=Join->Normals;
        auto Vertex=[&](int I){return M(Points[I]);};
        // Fit neck_01 into the portrait in its unscaled frame, before
        // collapsing the original head. Both ends follow the actual pose.
        for(int I=0;I<Profile::Sides;++I){
            const float Angle=Sand::Tau*I/Profile::Sides;
            const auto Jaw=Join->Pins.ring[I].sample(Vertex);
            const V Base=M(Skull.InverseTransformPositionNoScale(
                Neck.TransformPositionNoScale(WorldPoint(Sand::CastNeck::collar(I)))));
            for(int J=0;J<=Profile::Rows;++J)
                Pts[Profile::offset(I,J)]=WorldPoint(Profile::section(Jaw,Base,Sand::dir(Angle),Angle,float(J)/Profile::Rows));
        }
        for(int I=0;I<Profile::Sides;++I)for(int J=0;J<=Profile::Rows;++J){
            const auto Across=Pts[Profile::offset(I+1,J)]-Pts[Profile::offset(I-1,J)];
            const auto Vertical=Pts[Profile::offset(I,J?J-1:0)]-Pts[Profile::offset(I,J<Profile::Rows?J+1:J)];
            Ns[Profile::offset(I,J)]=(Across^Vertical).GetSafeNormal();
        }
        if(!Face->GetProcMeshSection(1)){
            Face->SetMaterial(1,Face->GetMaterial(0));
            Face->CreateMeshSection(1,Pts,Join->Triangles,Ns,Join->UV,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
        }else Face->UpdateMeshSection(1,Pts,Ns,Join->UV,TArray<FColor>(),TArray<FProcMeshTangent>());
        auto here=[&](V v){return Sand::SupperAct::stage(M(Skull.TransformPosition(WorldPoint(v))));};
        for(const auto& h:Tufts){
            const V a=Vertex(h.a),q=a+(Vertex(h.b)-a)*h.x+(Vertex(h.c)-a)*h.y;
            const V n=(q-Sand::Court::Centre).unit(),t=Sand::cross(Sand::Up,n).unit();
            const V tip=q+n*(.002f+.003f*h.u)-Sand::Up*(.004f+.008f*h.u)+t*(.002f*(h.v-.5f));
            Sand::Gatework::tri(m,here(q-t*.0013f),here(tip),here(q+t*.0013f),
                Sand::shade(h.v<.22f?0x918478u:0x443730u,.85f+.31f*h.u));
        }
        return here(Sand::SupperAct::bite(Vertex(13),Vertex(14)));
    }
    void Perform(const Sand::StoryEpilogue& f,Sand::Mesh& m,V& head,V& lip){
        using namespace Sand::SupperAct;
        const Pose p=at(f);
        Body->BoneSpaceTransforms=Neutral;
        auto Hip=Bone(TEXT("pelvis"));
        Hip.SetLocation(FVector(0,0,42));
        Put(TEXT("pelvis"),Hip);
        for(int side:{-1,1}){
            FName Foot=side>0?TEXT("foot_r"):TEXT("foot_l");
            auto sole=FTransform(Model->GetComposedRefPoseMatrix(Body->GetBoneIndex(Foot)));
            Limb(side>0?TEXT("thigh_r"):TEXT("thigh_l"),side>0?TEXT("calf_r"):TEXT("calf_l"),
                Foot,{.315f,.25f*side,float(sole.GetLocation().Z*.01)},
                {.93f,.2f*side,.65f},sole.GetRotation());
        }
        Turn(TEXT("spine_01"),p.lean,p.glance*.2);
        Turn(TEXT("neck_01"),(p.nod-p.lean)*.42,p.glance*.5);
        auto Neck=Bone(TEXT("neck_01"));
        Neck.AddToTranslation(FVector(.33,0,.71)*p.swallow);
        Put(TEXT("neck_01"),Neck);
        Turn(TEXT("head"),(p.nod-p.lean)*.58,p.glance*.3);
        const auto Skull=Bone(TEXT("head"));
        head=stage(M(Skull.GetLocation()));
        lip=Portrait(Skull,Neck,p,m);
        auto joint=[&](FName Name){return stage(M(Bone(Name).GetLocation()));};
        const V Shoulder=joint(TEXT("upperarm_r")),Elbow=joint(TEXT("lowerarm_r"));
        const auto grip=grasp(f,p,lip,Shoulder,(Elbow-Shoulder).len(),(joint(TEXT("hand_r"))-Elbow).len());
        const Spoon& s=grip.tool;
        auto facing=[](V v){return FVector(-v.x,-v.y,v.z);};
        const FQuat R=FRotationMatrix::MakeFromXZ(facing(grip.x),facing(grip.z)).ToQuat();
        Limb(TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r"),Sand::SupperAct::actor(grip.wrist),
             {-ElbowPole.x,-ElbowPole.y,ElbowPole.z},R);
        const float press=f.phase(12.80f,.82f)-f.phase(18.23f,.86f);
        const FQuat L=FQuat(FVector::UpVector,1.12*press)*FQuat(FVector::RightVector,-.31);
        const V rest=Sand::mix({.32f,-.24f,.535f},{.26f+.025f*p.belly,-.085f,.595f},press);
        Limb(TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l"),
             rest-M(L.RotateVector(WorldPoint(Sand::CourtAct::palm(true)))),{-.28f,-.79f,-1},L);
        Curves.Add(TEXT("ClaspR"),1.f);
        Curves.Add(TEXT("FoldR"),.86f);
        Curves.Add(TEXT("ClaspL"),.13f);
        Curves.Add(TEXT("FoldL"),.23f);
        // No duplicate facial morphs on the hidden head.
        Body->BoneSpaceTransforms[Body->GetBoneIndex(TEXT("head"))].SetScale3D(FVector(.0001));
        Body->ActiveMorphTargets.Reset();
        Body->MorphTargetWeights.Reset();
        FAnimationRuntime::AppendActiveMorphTargets(Model,Curves,Body->ActiveMorphTargets,Body->MorphTargetWeights);
        Body->RefreshBoneTransforms();
        const auto Hand=Body->GetSocketTransform(TEXT("hand_r"),RTS_Component);
        const V actual=stage(M(Hand.TransformPosition(WorldPoint(Sand::CourtAct::palm(false)))));
        utensil(m,s,p.food,actual);
        Cut cut;
        auto& rig=cut.body;
        rig.origin=joint(TEXT("pelvis"));
        rig.neck=joint(TEXT("neck_01"));
        rig.head=head;
        for(int i=0;i<2;++i){
            rig.arms[i]={joint(i?"upperarm_r":"upperarm_l"),joint(i?"lowerarm_r":"lowerarm_l"),
                         joint(i?"hand_r":"hand_l")};
            cut.knees[i]=joint(i?"calf_r":"calf_l");
        }
        cut.align();
        cut.wear(m,*Cloth,p);
#if !UE_BUILD_SHIPPING
        if(FParse::Param(FCommandLine::Get(),TEXT("ArenaNoonCheck"))&&f.time>=9.50&&f.time<=12.30)
            UE_LOG(LogTemp,Display,TEXT("E_DINER t=%.3f portrait=%d lip_vertices=13,14 grip_mm=%.2f lip_mm=%.2f wrist_deg=%.2f side=%d"),
                f.time,DinerRole,1000.*(actual-s.grip).len(),1000.*(s.edge+(actual-s.grip)-lip).len(),
                360.*acosf(Sand::cap(Sand::dot((rig.arms[1].elbow-rig.arms[1].wrist).unit(),grip.z),-1,1))/Sand::Tau,
                int(FParse::Param(FCommandLine::Get(),TEXT("ArenaDinerSide"))));
#endif
    }
};
#endif
// Include next to ArmoryScene.inl. The host owns the existing Upload buffers,
// which are reused after the ordinary arena update on the game thread.
struct FStoryEpilogueScene {
    AActor* Set=nullptr;
    UProceduralMeshComponent* Figures=nullptr;
    Sand::Mesh Moving;
    unsigned Bout=0;
    static FVector Origin(){return FVector(0,0,-15200);}
    // A vacant, dedicated FPerformer supplied by the host. The gameplay
    // hero (including his physics, wounds and gear) never changes owner.
    FPerformer* Lead=nullptr;
    Sand::FacePerformance Expression;
    double LastTime=0;
#if defined(WITH_ENGINE) && WITH_ENGINE
    FEpilogueDiner Diner;
    UProceduralMeshComponent* Jug=nullptr;
#endif
    void Close(){
#if defined(WITH_ENGINE) && WITH_ENGINE
        Diner=FEpilogueDiner{};
        Jug=nullptr;
#endif
        if(Lead){
            if(Lead->Skin)Lead->Skin->GetOwner()->Destroy();
            *Lead=FPerformer{};
            Lead=nullptr;LastTime=0;Expression.reset(0);
        }
        if(Set)Set->Destroy();
        Set=nullptr;Figures=nullptr;Bout=0;Moving.size=0;
    }
    bool Build(UWorld* World){
        Set=World->SpawnActor<AActor>();
        if(!Set){Close();return false;}
        auto* Root=NewObject<USceneComponent>(Set);
        Set->SetRootComponent(Root);
        Root->RegisterComponent();
        Root->SetWorldLocation(Origin());
        Sand::Mesh StaticSet;
        Sand::StoryEpilogue::buildSet(StaticSet);
        const auto Seat=Sand::SupperAct::Seat;
        StaticSet.rod(Seat+Sand::Up*.264f,Seat+Sand::Up*.30f,.224f,.223f,0x634735,32);
        for(float x:{-.139f,.139f})for(float y:{-.128f,.128f}){
            Sand::V P=Seat+Sand::V{x,y,0};
            StaticSet.rod(P,P+Sand::Up*.27f,.026f,.032f,0x4b3026,10);
        }
        if(!ForumPiece(Root,StaticSet)){Close();return false;}
#if defined(WITH_ENGINE) && WITH_ENGINE
        if(!Diner.Bind(Set,Root)){
            UE_LOG(LogTemp,Warning,TEXT("E_DINER missing Headland rig, keeping subtitles and set"));
            if(Diner.Face)Diner.Face->DestroyComponent();
            if(Diner.Body)Diner.Body->DestroyComponent();
            Diner=FEpilogueDiner{};
            Lead=nullptr;
        }
#endif
        auto Lamp=[&](FVector Position,FLinearColor Tint,float Lumens,float Radius,float Size,bool Shadow){
            auto* L=NewObject<UPointLightComponent>(Set);
            L->SetupAttachment(Root);
            L->SetRelativeLocation(Position);
            L->SetIntensityUnits(ELightUnits::Lumens);
            L->SetLightColor(Tint);
            L->SetIntensity(Lumens);
            L->SetAttenuationRadius(Radius);
            L->SetSourceRadius(Size);
            L->SetCastShadows(Shadow);
            L->RegisterComponent();
        };
        Lamp(FVector(-490,-164,803),FLinearColor(1,.71f,.43f),2330,930,86,true);
        Lamp(FVector(-56,-137,225),FLinearColor(1,.82f,.65f),805,560,71,true);
#if defined(WITH_ENGINE) && WITH_ENGINE
        Lamp(FVector(-73,162,156),FLinearColor(.94f,.88f,.78f),286,370,66,false);
#endif
        Lamp(FVector(-295,247,593),FLinearColor(.58f,.71f,1),3510,1360,143,false);
        return true;
    }
    void PoseLead(UWorld* World,const Sand::StoryEpilogue& Film){
        using Story=Sand::StoryEpilogue;
        const float Delta=Sand::cap(float(Film.time-LastTime),0,.10f);
        LastTime=Film.time;
        const float Tilt=Film.phase(.53f,1.54f)-Film.phase(3.74f,1.40f);
        const float Follow=Film.phase(1.93f,1.74f);
        Sand::Fighter Stand;
        Stand.p=Story::Top-Sand::Up*152.f;
        Stand.face=Sand::dir(-.07f+.13f*Follow);
        Lead->Update(World,Stand,-1,float(Film.time),Delta,true,0);
        if(Lead->Sword)Lead->Sword->SetVisibility(false,true);
        if(Lead->Shield)Lead->Shield->SetVisibility(false,true);
        // CastMotion's signet constraint places the right grasp at
        // (42.3, 9.1, 103.69+SealLift) cm. Pivot the urn about that palm.
        Lead->Pose->Oath=.55f-.30f*Follow;
        Lead->Pose->SealHand=1;
        Lead->Pose->SealLift=15.31f+21*Tilt;
        Sand::FaceInput Look;
        Look.lookUp=-.63f+.52f*Follow;
        Look.lookRight=.16f*Follow;
        Look.effort=.22f;
        const auto Face=Expression.update(Delta,Look);
        Lead->Skin->SetMorphTarget(TEXT("BlinkL"),Face.blinkL);
        Lead->Skin->SetMorphTarget(TEXT("BlinkR"),Face.blinkR);
        Lead->Skin->SetMorphTarget(TEXT("ActCrease"),Face.crease);
        Lead->Skin->SetMorphTarget(TEXT("ClaspR"),1);
        Lead->Skin->SetMorphTarget(TEXT("ClaspL"),0);

#if defined(WITH_ENGINE) && WITH_ENGINE
        if(!Jug){
            Sand::Mesh Pot;
            Sand::SupperAct::ewer(Pot);
            Jug=ForgePart(Lead->Skin,TEXT("hand_r"),Pot);
        }
        // Keep the pivot on the real hand during tick latency, jumps and
        // holds. Only the rotation changes relative to its grasp.
        Jug->SetRelativeLocationAndRotation(WorldPoint(Sand::CourtAct::palm(false)),
            FQuat(FVector::RightVector,1.82*Tilt));
#endif
    }
    template<class Runtime>
    bool Frame(UWorld* World,AArenaView* View,Runtime& Host,const Sand::Game& G,
               const Sand::StoryEpilogue& Film,float Aspect=16.f/9,FPerformer* Vacant=nullptr){
        if(!Film.active()||!World||!View||G.boutId!=Film.bout){Close();return false;}
        if(Set&&(!Film.won||Bout!=Film.bout))Close();
        Sand::V Head{.63f,0,1.08f};
        if(Film.won){
            if(!Set&&Vacant&&!Vacant->Skin&&!Vacant->Extra)Lead=Vacant;
            if(!Set){
                if(!Build(World))return false;
                Bout=Film.bout;
            }
            // No legacy stand-in mesh in the live scene. The static set,
            // rig, jug and moving section each have exactly one owner.
            Moving.size=0;
            if(Lead)PoseLead(World,Film);
            auto Launch=Sand::StoryEpilogue::flight(0);
            Sand::V Lip=Head+Sand::V{-.115f,0,-.018f};
#if defined(WITH_ENGINE) && WITH_ENGINE
            if(Jug)Launch=FEpilogueDiner::M(Jug->GetComponentTransform().TransformPosition(
                FVector(22.5,-20,0))-Origin());
            if(Diner.Body)Diner.Perform(Film,Moving,Head,Lip);
#endif
            Sand::SupperAct::grains(Moving,float(Film.time),Launch,Lip);
            if(!Figures){
                Figures=ForumPiece(Set->GetRootComponent(),Moving);
                if(!Figures){Close();return false;}
            }else Host.Upload(Figures,0,Moving);
        }
        bool Side=false;
#if defined(WITH_ENGINE) && WITH_ENGINE && !UE_BUILD_SHIPPING
        Side=FParse::Param(FCommandLine::Get(),TEXT("ArenaDinerSide"));
#endif
        const auto Shot=Sand::SupperAct::inspect(Film,G,Head,Side);
        FVector Eye=WorldPoint(Shot.eye);
        if(Film.won)Eye=Origin()+Eye;
        auto* Camera=View->GetCameraComponent();
        Camera->SetFieldOfView(Sand::SupperAct::fov(Shot.lens,Aspect));
        auto& Post=Camera->PostProcessSettings;
        Post.AutoExposureBias=Film.won?.20f-.19f*Film.phase(6.65f,1.9f):.19f;
        Post.VignetteIntensity=Film.won?.30f:.60f;
        View->GateOffset=FVector2D::ZeroVector;
        View->SetActorLocationAndRotation(Eye,WorldPoint(Shot.aim-Shot.eye).Rotation());
        return true;
    }
    // Bind the existing DrawHUD rectangle and Korean typeface callbacks.
    template<class Shade,class Text>
    void Caption(const Sand::StoryEpilogue& Film,Shade darken,Text line)const{
        if(!Film.active())return;
        if(Film.fade()>0)darken(Film.fade());
        if(const auto* Words=Film.subtitle())line(Words);
    }
};
#endif
