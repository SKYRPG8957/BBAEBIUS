#include "Interlude.h"
#include "InterludeWorld.inl"

// Plays one Sand::Interlude. The scene owns its actors, its set and its lamps,
// borrows the sun, sky light, fog and camera grade, and returns all of them.
struct FInterludeStage {
    using Script=Sand::Interlude;
    struct FRole {
        std::string Name;
        FPerformer Body;
        FString Look;
        TUniquePtr<Sand::Mantle> Wool;
        UProceduralMeshComponent *Cape=nullptr,*Hood=nullptr;
        TArray<FVector> Points,Normals;
        FVector Last=FVector::ZeroVector;
    };
    struct FThing { std::string Name; USceneComponent* Part=nullptr; };
    struct FBeam { std::string Name; UPointLightComponent* Light=nullptr; };
    Script Scene;
    AActor* Set=nullptr;
    TArray<TUniquePtr<FRole>> Cast;
    TArray<FThing> Things;
    TArray<FBeam> Beams;
    FInterludeWorld::FCrop Crop;
    bool Outside=false,Fresh=true,Quick=false;
    double Time=0;
    UProceduralMeshComponent *Air=nullptr,*Glow=nullptr;
    enum EGrain { Mote,Ash,Spark,Puff,Blood };
    struct FMote { FVector At,Drift; float Age,Life,Size; int Kind; };
    TArray<FMote> Grains;
    float Owed=0;
    FRandomStream Chance{90};
    FVector Focus=FVector::ZeroVector;
    TWeakObjectPtr<UCameraComponent> Graded;
    TOptional<FPostProcessSettings> Before;
    struct FDaylight { FRotator Angle; FLinearColor Tint; float Power=0,Sky=0,Bounce=0,Soft=0,Scatter=0,Fog=0,Start=0; FLinearColor Mist; float Haze=1; };
    TOptional<FDaylight> Day;
    bool Active()const{return Set!=nullptr;}
    double Length()const{return Scene.length;}
    float Read(const std::string& Who,const char* Channel,int Axis=0,float Base=0)const{return Scene.value(Who,Channel,float(Time),Axis,Base);}
    FVector Vec(const std::string& Who,const char* Channel,FVector Base=FVector::ZeroVector)const{
        return FVector(Read(Who,Channel,0,Base.X),Read(Who,Channel,1,Base.Y),Read(Who,Channel,2,Base.Z));
    }
    static FVector Ground(FVector P,bool Out){
        if(Out)P.Z+=FInterludeWorld::Floor(P.X,P.Y,true);
        return P*100;
    }
    static FQuat Bend(FVector A){ // pitch, yaw, roll in degrees
        const double D=UE_DOUBLE_PI/180;
        return FQuat(FVector::UpVector,A.Y*D)*FQuat(FVector::RightVector,A.X*D)*FQuat(FVector::ForwardVector,A.Z*D);
    }
    FTransform Frame()const{return Set->GetRootComponent()->GetComponentTransform();}
    FRole* Role(const std::string& Name){for(auto& R:Cast)if(R->Name==Name)return R.Get();return nullptr;}

    static void Urn(Sand::Mesh& M,bool Lid){
        using namespace Sand;
        struct Ring {float h,r;Tint c;};
        constexpr Ring Body[]={{0,.040f,0x51392a},{.006f,.058f,0x6b4a34},{.018f,.056f,0x7c5338},{.050f,.078f,0x83573a},
            {.090f,.096f,0x8a5d3e},{.130f,.103f,0x8d6040},{.166f,.099f,0x8a5d3e},{.196f,.082f,0x80563a},{.216f,.064f,0x76502f},
            {.226f,.058f,0x5c3f2a},{.236f,.064f,0x82583a},{.241f,.062f,0x82583a}};
        constexpr Ring Cap[]={{.240f,.066f,0x7a5236},{.250f,.063f,0x84593b},{.262f,.044f,0x8a5d3e},{.270f,.022f,0x80563a},
            {.276f,.014f,0x76502f},{.288f,.020f,0x8a5d3e},{.298f,.013f,0x8a5d3e},{.302f,.001f,0x8a5d3e}};
        auto Turn=[&](const Ring* R,int N){
            for(int K=0;K+1<N;++K)for(int I=0;I<40;++I){
                auto Put=[&](int J,int A){
                    const float T=Tau*A/40;const auto& Lo=R[J?J-1:J];const auto& Hi=R[J+1<N?J+1:J];
                    M.put(V{cosf(T)*R[J].r,sinf(T)*R[J].r,R[J].h},(V{cosf(T)*(Hi.h-Lo.h),sinf(T)*(Hi.h-Lo.h),Lo.r-Hi.r}).unit(),
                        shade(R[J].c,.94f+.08f*sinf(J*7.f+A*.9f)));
                };
                Put(K,I);Put(K,I+1);Put(K+1,I);Put(K+1,I);Put(K,I+1);Put(K+1,I+1);
            }
        };
        Turn(Body,12);if(Lid)Turn(Cap,8);
        // One worn band and a strip of her red shawl tied at the neck.
        M.rod({0,0,.108f},{0,0,.112f},.1022f,.1024f,0x4a3022,40);
        for(int I=0;I<40;++I){
            const float A=Tau*I/40,B=Tau*(I+1)/40,R=.0665f;
            const float Wa=.004f*sinf(5*A),Wb=.004f*sinf(5*B);
            M.quad({cosf(A)*R,sinf(A)*R,.214f+Wa},{cosf(B)*R,sinf(B)*R,.214f+Wb},{cosf(B)*(R-.003f),sinf(B)*(R-.003f),.234f+Wb},{cosf(A)*(R-.003f),sinf(A)*(R-.003f),.234f+Wa},0x8c2a20);
        }
        for(float S:{-1.f,1.f})for(int K=0;K<6;++K){
            const float Z=.222f-.024f*K,Y=S*(.010f+.006f*K),X=.071f+.010f*sinf(K*.6f)+.030f*fminf(1,K/3.f);
            const float X2=.071f+.010f*sinf((K+1)*.6f)+.030f*fminf(1,(K+1)/3.f);
            M.quad({X,Y-.009f,Z},{X,Y+.009f,Z},{X2,Y+.009f+S*.006f,Z-.024f},{X2,Y-.009f+S*.006f,Z-.024f},0x93291f);
        }
        if(!Lid)M.rod({0,0,.226f},{0,0,.228f},.054f,.054f,0x171210,40);
    }
    UProceduralMeshComponent* Make(const std::string& Kind,const Script::Part& P){
        using namespace Sand;
        Mesh M;const char* Look=nullptr;
        if(Kind=="urn")Urn(M,!P.is("open"));
        else if(Kind=="staff"){
            V Prev{0,0,-1.12f};
            for(int K=1;K<=12;++K){
                const V Next{.012f*sinf(K*1.3f),.010f*cosf(K*.9f),-1.12f+K*.155f};
                M.rod(Prev,Next,.0175f-.0003f*K,.0172f-.0003f*K,shade(0x5a4029,.85f+.1f*(K%3)),12);Prev=Next;
            }
            M.rod(Prev,Prev+V{.004f,0,.03f},.021f,.012f,0x4c3522,12);
        }else if(Kind=="axe"){
            M.rod({0,0,-.30f},{0,0,.50f},.016f,.0145f,0x6b4a2c,12);
            const V C{0,0,.44f};
            M.box(C,{.030f,0,0},{0,.017f,0},{0,0,.034f},Iron);
            for(float S:{-1.f,1.f}){
                M.quad(C+V{.03f,.015f*S,.034f},C+V{.15f,0,.075f},C+V{.15f,0,-.085f},C+V{.03f,.015f*S,-.034f},Silver);
            }
        }else if(Kind=="log"){
            M.rod({0,0,0},{0,0,.36f},.095f,.090f,0x5d4028,18);M.rod({0,0,.359f},{0,0,.362f},.084f,.084f,0xb9945f,18);
        }else if(Kind=="stump"){
            M.rod({0,0,-.1f},{0,0,.46f},.30f,.265f,0x4b3421,26);M.rod({0,0,.458f},{0,0,.464f},.245f,.243f,0xa98456,26);
        }else if(Kind=="split"){
            for(float S:{-1.f,1.f})M.rod({0,S*.03f,0},{0,S*.03f,.36f},.07f,.066f,S>0?0x6a4a2e:0xb48e58,7);
        }else if(Kind=="candle"){
            M.rod({0,0,0},{0,0,.012f},.055f,.050f,Brass,24);M.rod({0,0,.01f},{0,0,.115f},.017f,.015f,0xd8c49a,14);
            M.rod({0,0,.115f},{0,0,.125f},.0018f,.0018f,Black,5);
        }else if(Kind=="flame"){
            for(int K=0;K<7;++K){const float T=K/7.f,U=(K+1)/7.f;auto R=[](float t){return .0085f*sinf(3.14f*powf(t,.55f))+.0004f;};
                M.rod({0,0,.040f*T},{0,0,.040f*U},R(T),R(U),0xffc874,10);}
        }else if(Kind=="blanket"){
            // Wool over a sleeping body: long folds and a turned hem. It lies
            // flat across both legs, so a bent knee stays under the cloth.
            auto H=[](float x,float y){
                const float body=.165f*expf(-powf(y/.20f,2))*(1-.35f*cap((-.1f-x)*1.1f));
                const float legs=.232f*expf(-powf(y/.33f,4))*(1-.22f*cap((-.62f-x)*2.6f));
                float u=cap((.24f-x)*3.2f);u=u*u*(3-2*u);
                return .02f+(body*(x<.62f?1:.8f))*(1-u)+legs*u+(.075f-.035f*u)*expf(-powf((x+.48f)/.17f,2)-powf(y/.21f,2))+
                    .012f*sinf(9*x+5*y)+.009f*sinf(21*y+3*x)-.42f*cap((fabsf(y)-.50f)*6);
            };
            constexpr int Nx=96,Ny=72;
            auto Put=[&](int i,int j){
                const float x=-1.02f+i*(1.66f/Nx),y=-.60f+j*(1.2f/Ny),e=.006f;
                const V n=V{H(x-e,y)-H(x+e,y),H(x,y-e)-H(x,y+e),2*e}.unit();
                M.put({x,y,H(x,y)},n,shade(i>Nx-9?0x9c8a6c:0x6d3a2a,.92f+.08f*sinf(j*.67f)));
            };
            for(int I=0;I<Nx;++I)for(int J=0;J<Ny;++J){
                Put(I,J);Put(I+1,J);Put(I,J+1);Put(I,J+1);Put(I+1,J);Put(I+1,J+1);
            }
        }else if(Kind=="sword")primaryGear(M,School::Open,false,0,false);
        else if(Kind=="stool"){
            M.rod({0,0,.40f},{0,0,.44f},.19f,.19f,0x66482e,20);
            for(int K=0;K<3;++K){const V D=dir(Tau*K/3);M.rod(D*.17f,D*.10f+Up*.40f,.022f,.025f,0x553b26,10);}
        }else if(Kind=="chest"){
            for(float S:{-1.f,1.f}){
                M.box({S*.17f,0,.15f},{.016f,0,0},{0,.33f,0},{0,0,.15f},0x5a3d26);
                M.box({0,S*.33f,.15f},{.18f,0,0},{0,.016f,0},{0,0,.15f},0x523722);
                M.box({0,S*.22f,.15f},{.189f,0,0},{0,.022f,0},{0,0,.153f},Iron);
            }
            M.box({0,0,.012f},{.18f,0,0},{0,.33f,0},{0,0,.012f},0x4b321f);
            for(int K=0;K<7;++K){ // lid, thrown back
                const float A=1.75f+K*.12f,X=.19f+.05f*K*.35f,Z=.30f+K*.052f;
                M.box({X,0,Z},{.012f*sinf(A),0,-.012f*cosf(A)},{0,.345f,0},{.010f,0,.028f},shade(0x5f4129,.9f+.05f*(K%3)));
            }
        }else if(Kind=="shawl"){
            // Folded in the chest, or hanging from a fist.
            if(P.is("hung"))for(int I=0;I<26;++I)for(int J=0;J<22;++J){
                auto P3=[&](int i,int j){const float a=i/26.f-.5f,t=j/22.f,w=.035f+.36f*powf(t,.75f);
                    return V{a*w*2,.030f*sinf(17*a+2*t)*t+.045f*sinf(7*a+5*t)*t,.02f-.78f*t+.05f*t*cosf(9*a)};};
                for(int S=0;S<2;++S){const Tint C=shade(0x8e1d16,.84f+.18f*sinf(I*1.1f+J*.2f));
                    if(S)M.quad(P3(I,J),P3(I+1,J),P3(I+1,J+1),P3(I,J+1),C);else M.quad(P3(I,J+1),P3(I+1,J+1),P3(I+1,J),P3(I,J),C);}
            }
            else for(int I=0;I<30;++I)for(int J=0;J<18;++J){
                auto P3=[&](int i,int j){const float x=-.145f+i*(.29f/30),y=-.30f+j*(.60f/18);
                    return V{x,y,.035f*sinf(19*x+4*y)*sinf(7*y+1)+.022f*sinf(31*y+11*x)+.05f*(1-powf(x/.15f,2))*(1-powf(y/.31f,2))};};
                M.quad(P3(I,J),P3(I+1,J),P3(I+1,J+1),P3(I,J+1),shade(0x8e1d16,.88f+.14f*sinf(I*.9f+J*.5f)));
            }
        }else if(Kind=="mound"){
            for(int I=0;I<9;++I)for(int J=0;J<40;++J){
                auto P3=[&](int i,int j){const float r=i/9.f,a=Tau*j/40;return V{cosf(a)*r*.22f,sinf(a)*r*.22f,.055f*(1-r)*(1-r)+.004f*sinf(9*a+i)};};
                M.quad(P3(I,J),P3(I+1,J),P3(I+1,J+1),P3(I,J+1),shade(0x9a8f80,.9f+.1f*sinf(I*3.f+J)));
            }
        }
        (void)Look;
        if(!M.size)return nullptr;
        auto* Item=ForumPiece(Set->GetRootComponent(),M);
        if(Kind!="sword"&&Kind!="axe"&&Kind!="candle")Item->SetMaterial(0,ArenaFinish(Kind=="flame"?TEXT("M_Cinders"):TEXT("M_ArenaVertex")));
        if(Kind=="flame")Item->SetCastShadow(false);
        return Item;
    }
    // A shawl that keeps an old face in shadow: cowl, shoulders, long skirt.
    void Drape(FRole& R,bool Lying){
        using namespace Sand;
        Mesh M;
        for(int I=0;I<30;++I)for(int J=0;J<14;++J){
            auto P3=[&](int i,int j){
                const float a=(-2.42f+4.84f*i/30),t=j/14.f;
                const float r=.118f+.012f*sinf(7*a)+.06f*powf(1-t,3.f),front=cosf(a);
                return V{.012f-r*front+.034f*(t>.8f?t-.8f:0),r*.92f*sinf(a),-.17f+t*.335f-.05f*powf(t,6.f)*fabsf(sinf(a))}*1.f;
            };
            M.quad(P3(I,J),P3(I+1,J),P3(I+1,J+1),P3(I,J+1),shade(0x6b5a48,.86f+.12f*sinf(I*1.7f)));
        }
        for(int I=0;I<30;++I){
            const float a=-2.42f+4.84f*I/30,b=a+4.84f/30;
            auto Q=[&](float t){const float r=.118f+.012f*sinf(7*t);return V{.0188f-r*cosf(t),r*.92f*sinf(t),.165f-.05f*fabsf(sinf(t))};};
            M.tri(Q(a),Q(b),V{-.01f,0,.196f},0x6b5a48);
        }
        R.Hood=ForgePart(R.Body.Skin,TEXT("head"),M);
        R.Hood->SetMaterial(0,ArenaFinish(TEXT("M_ArenaVertex")));
        M.size=0;
        for(int I=0;I<40;++I)for(int J=0;J<10;++J){
            auto P3=[&](int i,int j){const float a=Tau*i/40,t=j/10.f;
                const float r=.10f+.17f*powf(t,.6f)+.010f*sinf(9*a)*t;
                return V{-.01f+r*.80f*cosf(a),r*1.12f*sinf(a),.40f-.52f*t};};
            M.quad(P3(I,J+1),P3(I+1,J+1),P3(I+1,J),P3(I,J),shade(0x5f4b3d,.88f+.12f*sinf(I*1.4f)));
        }
        ForgePart(R.Body.Skin,TEXT("spine_01"),M)->SetMaterial(0,ArenaFinish(TEXT("M_ArenaVertex")));
        if(Lying)return;
        M.size=0;
        for(int I=0;I<44;++I)for(int J=0;J<14;++J){
            auto P3=[&](int i,int j){const float a=Tau*i/44,t=j/14.f,r=.20f+.13f*t+.018f*sinf(11*a)*t;
                return V{r*cosf(a),r*sinf(a),.16f-1.06f*t};};
            M.quad(P3(I,J+1),P3(I+1,J+1),P3(I+1,J),P3(I,J),shade(0x54443a,.86f+.14f*sinf(I*1.3f)));
        }
        ForgePart(R.Body.Skin,TEXT("pelvis"),M)->SetMaterial(0,ArenaFinish(TEXT("M_ArenaVertex")));
    }
    void Enlist(UWorld* World,const Script::Part& P){
        auto R=MakeUnique<FRole>();
        R->Name=P.name;R->Look=UTF8_TO_TCHAR(P.look.c_str());
        auto& B=R->Body;
        const auto Number=[&](const char* Prefix,int Base){
            for(const auto& T:P.traits)if(T.rfind(Prefix,0)==0)return atoi(T.c_str()+strlen(Prefix));
            return Base;
        };
        const bool Fighter=P.look=="rival";
        B.Kit=Fighter?Sand::School(Number("school=",1)):Sand::School::Open;
        B.Equipment=Fighter?Number("gear=",32):Number("gear=",0);
        B.Init(World,Fighter?Number("style=",1):-1,nullptr,Quick);
        // Strands answer a near lamp many times harder than skin does. They
        // keep the sun and the sky, and ignore the stage lamps.
        if(B.Hair)B.Hair->SetLightingChannels(false,true,false);
        const bool Armed=P.is("armed");
        TArray<USceneComponent*> Worn=B.Skin->GetAttachChildren();
        if(!Fighter)for(auto* Child:Worn){
            auto* Piece=::Cast<UProceduralMeshComponent>(Child);
            if(!Piece)continue;
            const FName Bone=Piece->GetAttachSocketName();
            const bool Boot=Bone==TEXT("foot_l")||Bone==TEXT("foot_r");
            const bool Mail=P.is("mail")&&Bone!=TEXT("hand_l")&&Bone!=TEXT("hand_r");
            const bool Blade=(Armed&&Piece==B.Sword)||(P.is("board")&&Piece==B.Shield);
            if(!Boot&&!Mail&&!Blade){Piece->SetVisibility(false,true);}
        }
        for(auto* Piece:{B.Sword,B.Shield})if(Piece&&Piece->IsVisible()){
            // Shaft along the closed grip, edge away from the knuckles.
            Piece->SetRelativeRotation(Piece==B.Sword?FRotationMatrix::MakeFromZX(FVector::ForwardVector,-FVector::UpVector).Rotator():
                FRotationMatrix::MakeFromZX(-FVector::RightVector,FVector::UpVector).Rotator());
        }
        auto Colour=[&](const TCHAR* Slot,FLinearColor Tint){
            const int I=B.Skin->GetMaterialIndex(Slot);
            if(I!=INDEX_NONE)if(auto* Base=ArenaFinish(TEXT("M_ClothShade")))
                B.Skin->CreateDynamicMaterialInstance(I,Base)->SetVectorParameterValue(TEXT("Variation"),Tint);
        };
        if(P.is("plain")){ // the farm: undyed wool
            Colour(TEXT("Weave"),{.33f,.255f,.165f});Colour(TEXT("Shorts"),{.16f,.115f,.07f});Colour(TEXT("Sash"),{.10f,.062f,.036f});
        }
        if(P.look=="elder"){
            B.Skin->HideBoneByName(TEXT("head"),PBO_None);
            if(B.Hair)B.Hair->SetVisibility(false);
            const int I=B.Skin->GetMaterialIndex(TEXT("Skin"));
            if(auto* Base=ArenaFinish(TEXT("M_SkinShade")))if(I!=INDEX_NONE)
                B.Skin->CreateDynamicMaterialInstance(I,Base)->SetVectorParameterValue(TEXT("Variation"),FLinearColor(.80f,.66f,.58f));
            B.Skin->SetWorldScale3D(FVector(.90));
            Drape(*R,P.is("lying"));
        }
        if(P.is("cape")){
            R->Wool=MakeUnique<Sand::Mantle>();
            auto* C=R->Cape=NewObject<UProceduralMeshComponent>(Set);
            C->SetupAttachment(Set->GetRootComponent());
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetBoundsScale(1.6f);
            if(auto* Base=ArenaFinish(TEXT("M_ClothShade"))){
                auto* Dyed=UMaterialInstanceDynamic::Create(Base,C);
                Dyed->SetVectorParameterValue(TEXT("Variation"),FLinearColor(.47f,.030f,.020f));
                C->SetMaterial(0,Dyed);C->SetMaterial(1,Dyed);
            }
            C->RegisterComponent();
            // The roll of wool at the collar hides the seam.
            Sand::Mesh Roll;Sand::V Prev{};
            for(int K=0;K<=26;++K){
                const float A=-2.62f+5.24f*K/26;
                const Sand::V P3{-.004f-.112f*cosf(A),.190f*sinf(A),.332f-.050f*powf(fabsf(sinf(A*.5f)),2.f)*2.f-.03f*Sand::cap(fabsf(A)-2.f)};
                if(K)Roll.rod(Prev,P3,.026f+.004f*sinf(K*2.1f),.026f+.004f*sinf((K+1)*2.1f),Sand::shade(0x7a1a14,.9f+.1f*sinf(K*1.9f)),12);
                Prev=P3;
            }
            auto* Neck=ForgePart(B.Skin,TEXT("spine_01"),Roll);
            Neck->SetMaterial(0,ArenaFinish(TEXT("M_ArenaVertex")));
            Roll.size=0;
            Roll.rod({.118f,0,.262f},{.129f,0,.262f},.026f,.022f,Sand::Brass,22);
            ForgePart(B.Skin,TEXT("spine_01"),Roll);
        }
        Cast.Add(MoveTemp(R));
    }
    bool Open(UWorld* World,const Script& S,UDirectionalLightComponent* Sun,UExponentialHeightFogComponent* Fog,bool Low){
        Close(Sun,Fog);
        if(!S.ok()){UE_LOG(LogTemp,Error,TEXT("INTERLUDE %s"),UTF8_TO_TCHAR(S.problem.c_str()));return false;}
        Scene=S;Time=0;Fresh=true;Quick=Low;Grains.Reset();Owed=0;Chance=FRandomStream(90);
        Outside=S.stage=="field"||S.stage=="rim";
        Set=World->SpawnActor<AActor>();
        auto* Root=NewObject<USceneComponent>(Set);
        Set->SetRootComponent(Root);Root->RegisterComponent();
        const bool Bowl=S.stage=="arena";
        Root->SetWorldTransform(Bowl?FTransform::Identity:FInterludeWorld::Base());
        if(Outside){
            const double CX=S.value("set","centre",0,0),CY=S.value("set","centre",0,1);
            FInterludeWorld::Ground(Set,CX,CY,Low);
            FInterludeWorld::Facade(Set,Low);
            FInterludeWorld::Farm(Set);
            const double Radius=S.value("set","crop",0,0,34)*(Low?.55:1);
            const double Clear=S.value("set","clear",0,0,1.9);
            if(Radius>1)Crop.Sow(Set,CX,CY,Radius,[&](double X,double Y){
                const double Off=FMath::Abs(Y-FInterludeWorld::Path(X));
                const double Yard=FMath::Sqrt(FMath::Square((X-10)/9.5)+FMath::Square((Y-8)/7.5));
                return Off>Clear+.35*FInterludeWorld::Noise(X*.8,Y*.8)&&Yard>1&&FMath::Sqrt(FMath::Square(X-FInterludeWorld::Reach)+Y*Y)>250;
            });
            FRandomStream R(4);
            TArray<FVector4> Tall,Broad,Rock;
            for(int I=0;I<150;++I){
                const double X=R.FRandRange(-560.f,500.f),Y=R.FRandRange(-380.f,380.f);
                if(FMath::Abs(Y-FInterludeWorld::Path(X))<16||FMath::Sqrt(X*X+Y*Y)<26)continue;
                if(FInterludeWorld::Noise(X*.02,Y*.02)<.02&&I%5)continue;
                (I%2?Tall:Broad).Emplace(X,Y,R.FRandRange(7.f,14.f),.2);
            }
            Broad.Emplace(17,15,9.5,.2);Tall.Emplace(-13,-19,12,.2);Tall.Emplace(24,-21,10,.2);
            for(int I=0;I<34;++I){
                const double X=R.FRandRange(-260.f,120.f),Y=FInterludeWorld::Path(X)+R.FRandRange(2.4f,16.f)*(I%2?1:-1);
                if(FMath::Abs(X)<6)continue;
                Rock.Emplace(X,Y,R.FRandRange(.18f,.9f),.08);
            }
            FInterludeWorld::Plant(Set,TEXT("Pine1"),Tall,5);FInterludeWorld::Plant(Set,TEXT("Pine2"),Broad,6);
            FInterludeWorld::Plant(Set,TEXT("Fieldstone1"),Rock,7);
        }else if(!Bowl)FInterludeWorld::Room(Set,S.stage=="cell");
        for(const auto& P:S.parts){
            if(P.kind=="actor")Enlist(World,P);
            else if(P.kind=="prop"){if(auto* Item=Make(P.look,P))Things.Add({P.name,Item});}
            else if(P.kind=="lamp"){
                auto* L=NewObject<UPointLightComponent>(Set);
                L->SetupAttachment(Root);
                L->SetIntensityUnits(ELightUnits::Lumens);
                L->SetCastShadows(P.look=="shadow");
                L->SetVolumetricScatteringIntensity(.25f);
                L->RegisterComponent();Beams.Add({P.name,L});
            }
        }
        if(Sun){
            FDaylight D;D.Angle=Sun->GetComponentRotation();D.Tint=Sun->GetLightColor();D.Power=Sun->Intensity;
            D.Soft=Sun->LightSourceAngle;D.Scatter=Sun->VolumetricScatteringIntensity;
            if(auto* Sky=Sun->GetOwner()->FindComponentByClass<USkyLightComponent>())D.Sky=Sky->Intensity;
            TInlineComponentArray<UDirectionalLightComponent*> All(Sun->GetOwner());
            for(auto* L:All){if(L!=Sun)D.Bounce=L->Intensity;L->SetLightingChannels(true,true,false);}
            if(Fog){D.Fog=Fog->FogDensity;D.Start=Fog->StartDistance;D.Mist=Fog->FogInscatteringLuminance;D.Haze=Fog->VolumetricFogExtinctionScale;}
            Day=D;
        }
#if !UE_BUILD_SHIPPING
        Lengths();
#endif
        return true;
    }
    void Close(UDirectionalLightComponent* Sun=nullptr,UExponentialHeightFogComponent* Fog=nullptr){
        if(Sun&&Day.IsSet()){
            const auto& D=Day.GetValue();
            Sun->SetWorldRotation(D.Angle);Sun->SetLightColor(D.Tint);Sun->SetIntensity(D.Power);
            Sun->SetLightSourceAngle(D.Soft);Sun->SetVolumetricScatteringIntensity(D.Scatter);
            if(auto* Sky=Sun->GetOwner()->FindComponentByClass<USkyLightComponent>())Sky->SetIntensity(D.Sky);
            TInlineComponentArray<UDirectionalLightComponent*> All(Sun->GetOwner());
            for(auto* L:All){if(L!=Sun)L->SetIntensity(D.Bounce);L->SetLightingChannels(true,false,false);}
            if(Fog){Fog->SetFogDensity(D.Fog);Fog->SetStartDistance(D.Start);Fog->SetFogInscatteringColor(D.Mist);Fog->SetVolumetricFogExtinctionScale(D.Haze);}
        }
        Day.Reset();
        if(auto* C=Graded.Get();C&&Before.IsSet())C->PostProcessSettings=Before.GetValue();
        Before.Reset();Graded.Reset();
        for(auto& R:Cast)if(R->Body.Skin)R->Body.Skin->GetOwner()->Destroy();
        Cast.Reset();Things.Reset();Beams.Reset();Crop=FInterludeWorld::FCrop();
        if(Set)Set->Destroy();
        Set=nullptr;Air=Glow=nullptr;
    }
#if !UE_BUILD_SHIPPING
    void Lengths()const{
        static const TCHAR* Names[]={TEXT("airStep"),TEXT("chest"),TEXT("chop"),TEXT("fall"),TEXT("gather"),TEXT("jump"),TEXT("land"),TEXT("wake")};
        if(Cast.Num())for(int I=0;I<8;++I)UE_LOG(LogTemp,Display,TEXT("TAKE %s %.3f"),Names[I],Cast[0]->Body.Pose->Takes[11+I]->GetPlayLength());
    }
#endif
    // Take cues are "time name from rate blend". A rate of zero holds a pose.
    static int32 TakeOf(const std::string& Name){
        static const char* Names[]={"idle","walk","jog","run","attack","attack2","attack3","guard","roll","hurt","dash",
            "airstep","chest","chop","fall","gather","jump","land","wake"};
        for(int I=0;I<19;++I)if(Name==Names[I])return I;
        return 0;
    }
    float Clip(FRole& R,const Script::Key& K,double Now)const{
        const int32 Id=TakeOf(K.word[0]);
        const float Span=R.Body.Pose->Takes[Id]->GetPlayLength(),Rate=K.count>1?K.v[1]:1;
        float T=(K.count?K.v[0]:0)+float(Now-K.t)*Rate;
        if(Id<4||K.word[1]=="loop"){T=FMath::Fmod(T,Span);if(T<0)T+=Span;}
        return FMath::Clamp(T,0.f,Span-.002f);
    }
    void Act(FRole& R,float Dt){
        auto& B=R.Body;auto& P=B.Pose->Staged;
        P=FStagedPose();P.On=true;
        const std::string& N=R.Name;
        const FVector At=Ground(Vec(N,"at"),Outside);
        B.Skin->SetWorldLocationAndRotation(Frame().TransformPosition(At),
            Frame().GetRotation()*Bend(FVector(Read(N,"tip"),Read(N,"yaw"),Read(N,"tip",1))));
        if(const auto* T=Scene.track(N,"play")){
            const int I=FMath::Max(0,T->event(float(Time)));
            const auto& K=T->keys[I];
            P.A=TakeOf(K.word[0]);P.TimeA=Clip(R,K,Time);
            const float Blend=K.count>2?K.v[2]:.30f;
            P.Mix=I?Sand::cap(float(Time-K.t)/FMath::Max(.001f,Blend)):1;
            P.Mix=P.Mix*P.Mix*(3-2*P.Mix);
            if(P.Mix<1){P.B=TakeOf(T->keys[I-1].word[0]);P.TimeB=Clip(R,T->keys[I-1],Time);}
        }
        if(const auto* T=Scene.track(N,"over")){
            const int I=T->event(float(Time));
            if(I>=0){const auto& K=T->keys[I];P.Over=TakeOf(K.word[0]);P.TimeOver=Clip(R,K,Time);P.Layer=Read(N,"layer",0,1);}
        }
        P.Hip=Vec(N,"hip");
        static const char* Joints[19]={"root","pelvis","spine","neck","head","clavr","armr","elbowr","wristr","thighr","kneer","ankler",
            "clavl","arml","elbowl","wristl","thighl","kneel","anklel"};
        for(int I=1;I<19;++I)if(Scene.has(N,Joints[I]))P.Turn[I]=Bend(Vec(N,Joints[I]));
        const float Depth=Read(N,"breath",0,1),Pace=Read(N,"breath",1,.27f);
        const float Lung=FMath::Sin(float(Time)*Pace*UE_TWO_PI+float(N.size()));
        P.Turn[2]=FQuat(FVector::RightVector,-.013*Depth*Lung)*P.Turn[2];
        P.Turn[3]=FQuat(FVector::RightVector,.010*Depth*Lung)*P.Turn[3];
        const char* Hand[]={"handr","handl"};const char* Hold[]={"holdr","holdl"};const char* Palm[]={"palmr","palml"};
        const char* Foot[]={"footr","footl"};const char* Plant[]={"plantr","plantl"};const char* Sole[]={"soler","solel"};
        const FTransform Body=B.Skin->GetComponentTransform();
        for(int I=0;I<2;++I){
            if(Scene.has(N,Hand[I])){P.Hand[I]=Vec(N,Hand[I]);P.HandWeight[I]=Read(N,Hand[I],3,1);}
            else if(Scene.has(N,Hold[I])){ // metres on the stage
                P.Hand[I]=Body.InverseTransformPosition(Frame().TransformPosition(Ground(Vec(N,Hold[I]),Outside)));
                P.HandWeight[I]=Read(N,Hold[I],3,1);
            }
            if(Scene.has(N,Palm[I])){P.Palm[I]=Bend(Vec(N,Palm[I]));P.PalmWeight[I]=Read(N,Palm[I],3,1);}
            if(Scene.has(N,Foot[I])){P.Foot[I]=Vec(N,Foot[I]);P.FootWeight[I]=Read(N,Foot[I],3,1);}
            else if(Scene.has(N,Plant[I])){
                P.Foot[I]=Body.InverseTransformPosition(Frame().TransformPosition(Ground(Vec(N,Plant[I]),Outside)+FVector(0,0,9.5)));
                P.FootWeight[I]=Read(N,Plant[I],3,1);
            }
            if(Scene.has(N,Sole[I]))P.Sole[I]=Bend(Vec(N,Sole[I]));
        }
        // Blinks keep a still face alive. Authored lids win.
        const double Phase=FMath::Fmod(Time+1.7*N.size(),3.7);
        const float Lid=Scene.has(N,"blink")?Read(N,"blink"):float(FMath::Max(0.,1-FMath::Abs(Phase-.09)/.085));
        const float Clasp[]={Read(N,"grip",0,.35f),Read(N,"grip",1,.35f)};
        B.Skin->SetMorphTarget(TEXT("BlinkL"),Lid);B.Skin->SetMorphTarget(TEXT("BlinkR"),Lid);
        B.Skin->SetMorphTarget(TEXT("JawOpen"),Read(N,"jaw"));B.Skin->SetMorphTarget(TEXT("ActCrease"),Read(N,"brow"));
        B.Skin->SetMorphTarget(TEXT("ActCheek"),Read(N,"cheek"));B.Skin->SetMorphTarget(TEXT("ActNose"),Read(N,"nose"));
        B.Skin->SetMorphTarget(TEXT("ClaspR"),Clasp[0]);B.Skin->SetMorphTarget(TEXT("ClaspL"),Clasp[1]);
        for(FName F:{FName("FoldL"),FName("FoldR")})B.Skin->SetMorphTarget(F,.88f);
        B.Skin->GetOwner()->SetActorHiddenInGame(Read(N,"show",0,1)<.5f);
        if(R.Cape)R.Cape->SetVisibility(Read(N,"show",0,1)>=.5f);
        B.Skin->TickAnimation(Dt,false);
        B.Skin->RefreshBoneTransforms();
        if(R.Cape)Weave(R,Dt);
    }
    void Weave(FRole& R,float Dt){
        using M=Sand::Mantle;
        auto* Skin=R.Body.Skin;
        const FTransform To=R.Cape->GetComponentTransform();
        auto Metre=[&](FVector P){P=To.InverseTransformPosition(P)*.01;return M::Vec{float(P.X),float(P.Y),float(P.Z)};};
        const FTransform Chest=Skin->GetSocketTransform(TEXT("spine_01"));
        M::Vec Line[M::Columns];
        for(int I=0;I<M::Columns;++I){
            const double A=(-1.30+2.60*I/(M::Columns-1));
            Line[I]=Metre(Chest.TransformPosition(FVector(-1.2-11.8*FMath::Cos(A),19.8*FMath::Sin(A),33.6-3.4*FMath::Abs(FMath::Sin(A)))));
        }
        auto Joint=[&](const TCHAR* Name){return Metre(Skin->GetSocketLocation(Name));};
        const auto Hip=Joint(TEXT("pelvis")),Top=Metre(Chest.TransformPosition(FVector(-1,0,24)));
        std::vector<M::Bone> Bones={{Hip,Top,.158f},{Joint(TEXT("thigh_l")),Joint(TEXT("calf_l")),.105f},{Joint(TEXT("thigh_r")),Joint(TEXT("calf_r")),.105f},
            {Joint(TEXT("calf_l")),Joint(TEXT("foot_l")),.075f},{Joint(TEXT("calf_r")),Joint(TEXT("foot_r")),.075f},
            {Joint(TEXT("upperarm_l")),Joint(TEXT("lowerarm_l")),.068f},{Joint(TEXT("upperarm_r")),Joint(TEXT("lowerarm_r")),.068f},
            {Joint(TEXT("lowerarm_l")),Joint(TEXT("hand_l")),.052f},{Joint(TEXT("lowerarm_r")),Joint(TEXT("hand_r")),.052f}};
        const auto Behind=To.InverseTransformVectorNoScale(-Skin->GetForwardVector());
        const FVector Wind=Vec("set","wind",FVector(1.2,.4,0));
        const float Floor=float(To.InverseTransformPosition(Skin->GetComponentLocation()).Z*.01)+Read("set","hem",0,0); // raked sand stands proud of the floor
        auto& W=*R.Wool;W.pile=Read("set","hem",1,0);
        const M::Vec Air2{float(Wind.X),float(Wind.Y),float(Wind.Z)},Back{float(Behind.X),float(Behind.Y),float(Behind.Z)};
        if(Fresh){
            W.live=false;
            for(int I=0;I<66;++I)W.step(Line,Back,Bones,Air2,Read("set","gust",0,.6f),Floor,1/30.f);
        }else W.step(Line,Back,Bones,Air2,Read("set","gust",0,.6f),Floor,Dt);
        constexpr int C=M::Columns,H=M::Rows+1,Count=M::Count;
        auto At=[&](int I,int J){I=FMath::Clamp(I,0,C-1);J=FMath::Clamp(J,0,H-1);const auto& P=W.p[M::id(I,J)];return FVector(P.x,P.y,P.z)*100;};
        R.Points.SetNum(Count*2);R.Normals.SetNum(Count*2);
        TArray<FVector2D> UV;TArray<int32> I3;TArray<FColor> Tone;
        const bool First=R.Cape->GetNumSections()==0;
        for(int J=0;J<H;++J)for(int I=0;I<C;++I){
            const FVector N=((At(I+1,J)-At(I-1,J))^(At(I,J+1)-At(I,J-1))).GetSafeNormal();
            const int K=M::id(I,J);
            R.Points[K]=At(I,J)+N*.35;R.Normals[K]=N;R.Points[K+Count]=At(I,J)-N*.35;R.Normals[K+Count]=-N;
        }
        for(int S=0;S<2;++S)for(int J=0;J<H;++J)for(int I=0;I<C;++I){
            UV.Emplace(I*.085,J*.085);
            Tone.Add(FColor(255,255,255,0));
            if(First&&I+1<C&&J+1<H){
                const int A=M::id(I,J)+S*Count,B=A+1,D=A+C,E=D+1;
                if(S)I3.Append({A,B,D,B,E,D});else I3.Append({A,D,B,B,D,E});
            }
        }
        if(First)R.Cape->CreateMeshSection(0,R.Points,I3,R.Normals,UV,Tone,TArray<FProcMeshTangent>(),false);
        else R.Cape->UpdateMeshSection(0,R.Points,R.Normals,UV,Tone,TArray<FProcMeshTangent>());
    }
    // Anything can ride a bone: "urn.on 0 lead hand_r | 3 stage".
    FTransform Mount(const std::string& Name,const char* Channel="on"){
        if(const auto* T=Scene.track(Name,Channel)){
            const int I=T->event(float(Time));
            if(I>=0)if(auto* R=Role(T->keys[I].word[0])){
                const auto& Bone=T->keys[I].word[1];
                if(Bone.empty()||Bone=="root")return R->Body.Skin->GetComponentTransform();
                const FTransform S=R->Body.Skin->GetSocketTransform(UTF8_TO_TCHAR(Bone.c_str()));
                if(Bone=="hand_r"||Bone=="hand_l"){
                    // The grip frame: +Z along the closed fist, origin in the palm.
                    const FVector Palm=S.TransformPosition(WorldPoint(Sand::CourtAct::palm(Bone=="hand_l")));
                    return FTransform(FRotationMatrix::MakeFromZX(S.GetUnitAxis(EAxis::X),-S.GetUnitAxis(EAxis::Z)).ToQuat(),Palm);
                }
                return FTransform(S.GetRotation(),S.GetLocation());
            }
        }
        return Frame();
    }
    bool Riding(const std::string& Name,const char* Channel="on"){
        const auto* T=Scene.track(Name,Channel);
        const int I=T?T->event(float(Time)):-1;
        return I>=0&&Role(T->keys[I].word[0]);
    }
    FVector Spot(const std::string& Name,const char* Channel,const char* Base){
        const FVector P=Vec(Name,Channel);
        if(!Riding(Name,Base))return Frame().TransformPosition(Ground(P,Outside));
        // Lens and lamp offsets keep the stage axes. Only the origin follows.
        return Mount(Name,Base).GetLocation()+Frame().TransformVectorNoScale(P*100);
    }
    void Weather(float Dt,UDirectionalLightComponent* Sun,UExponentialHeightFogComponent* Fog,UMaterialInstanceDynamic* Dome){
        auto Warm=[](float K){return FLinearColor::MakeFromColorTemperature(FMath::Clamp(K,1000.f,15000.f));};
        const float Bolt=Read("set","bolt");
        if(Sun){
            Sun->SetWorldRotation(FRotator(-Read("sun","at",1,16),Set->GetActorRotation().Yaw+Read("sun","at",0,-130),0));
            Sun->SetIntensity(Read("sun","power",0,9)+26*Bolt);
            Sun->SetLightColor(Warm(Read("sun","power",1,4300)));
            Sun->SetLightSourceAngle(Read("sun","power",2,1.2f));
            Sun->SetVolumetricScatteringIntensity(Read("sun","power",3,1.6f));
            if(auto* Sky=Sun->GetOwner()->FindComponentByClass<USkyLightComponent>())Sky->SetIntensity(Read("sky","power",0,.9f));
            TInlineComponentArray<UDirectionalLightComponent*> All(Sun->GetOwner());
            for(auto* L:All)if(L!=Sun)L->SetIntensity(Read("sky","power",1,.8f)+3.4f*Bolt);
        }
        if(Fog){
            Fog->SetFogDensity(Read("air","fog",0,.03f));Fog->SetStartDistance(Read("air","fog",1,600));
            Fog->SetVolumetricFogExtinctionScale(Read("air","fog",2,1));
            Fog->SetFogInscatteringColor(Warm(Read("air","tint",0,6500))*Read("air","tint",1,.13f));
        }
        if(Dome){Dome->SetScalarParameterValue(TEXT("Storm"),Read("sky","storm",0,.2f));Dome->SetScalarParameterValue(TEXT("Flash"),.92f*Bolt);}
        for(auto& B:Beams){
            const auto& N=B.Name;
            const double F=Read(N,"flicker");
            const double Dance=1+F*(.44*FMath::Sin(6.85*Time)+.30*FMath::Sin(12.84*Time+1)+.26*FMath::Sin(21.2*Time));
            B.Light->SetWorldLocation(Spot(N,"at","on"));
            B.Light->SetIntensity(Read(N,"power",0,300)*Dance);
            B.Light->SetLightColor(Warm(Read(N,"power",1,4200)));
            B.Light->SetSourceRadius(Read(N,"power",2,22));
            B.Light->SetAttenuationRadius(Read(N,"power",3,600));
        }
        (void)Dt;
    }
    // Chaff, ash and lamp dust. Lit specks, not glowing points.
    void Dust(float Dt,const FVector& Eye){
        const float Rate=Read("dust","rate"),Pour=Read("pour","rate");
        const FVector Wind=Frame().TransformVectorNoScale(Vec("set","wind",FVector(1.2,.4,0))*100);
        const FVector Look=(Focus-Eye).GetSafeNormal();
        const float Depth=FMath::Clamp(float((Focus-Eye).Size())*1.7f,160.f,900.f);
        if(Fresh)for(int I=0;I<int(Rate*3);++I)Emit(Eye,Look,Depth,Wind,true);
        Owed+=Rate*Dt;
        for(;Owed>=1;Owed-=1)Emit(Eye,Look,Depth,Wind,false);
        if(Pour>0){
            const FVector From=Mount("pour","on").TransformPosition(Vec("pour","at"));
            const int N=int(Pour*Dt)+int(Chance.FRand()<FMath::Frac(Pour*Dt));
            for(int I=0;I<N;++I)Grains.Add({From+Chance.GetUnitVector()*1.4,FVector(0,0,-22)+Chance.GetUnitVector()*9+Wind*.10,0,2.6f,float(Chance.FRandRange(.05f,.17f)),Ash});
        }
        // One-off bursts: "spark.burst time x y z count speed".
        static const char* Kinds[]={"","","spark","puff","blood"};
        for(int K=Spark;K<=Blood;++K)if(const auto* T=Scene.track(Kinds[K],"burst"))for(const auto& E:T->keys){
            if(!(E.t<=Time&&E.t>Time-Dt)&&!(Fresh&&E.t<=0))continue;
            const FVector From=Frame().TransformPosition(Ground(FVector(E.v[0],E.v[1],E.v[2]),Outside));
            const FVector Way=Frame().TransformVectorNoScale(Vec(Kinds[K],"way"));
            const float Speed=E.count>4?E.v[4]:3;
            for(int I=0;I<int(E.v[3]);++I){
                const FVector U=Chance.GetUnitVector();
                const float V=Speed*100*FMath::Pow(Chance.FRand(),K==Puff?1.f:1.8f);
                FVector D=(U+Way)*V;if(K==Puff)D.Z=FMath::Abs(D.Z)*.45;
                Grains.Add({From+U*(K==Puff?14:1.5),D,0,float(K==Spark?Chance.FRandRange(.22f,.85f):K==Puff?Chance.FRandRange(1.2f,3.f):Chance.FRandRange(.6f,1.1f)),
                    float(K==Spark?Chance.FRandRange(.10f,.30f):K==Puff?Chance.FRandRange(9.f,30.f):Chance.FRandRange(.12f,.62f)),K});
            }
        }
        struct FBatch { TArray<FVector> P,N;TArray<FColor> C;TArray<int32> I;TArray<FVector2D> UV; } Solid,Light;
        const FVector Side=(FVector::UpVector^Look).GetSafeNormal(),Up=Look^Side;
        const FLinearColor Tint(Read("dust","tint",0,.62f),Read("dust","tint",1,.50f),Read("dust","tint",2,.33f));
        const float Haze=Read("puff","tone",0,.012f);
        for(int I=Grains.Num()-1;I>=0;--I){
            auto& G=Grains[I];
            G.Age+=Dt;
            if(G.Age>G.Life){Grains.RemoveAtSwap(I);continue;}
            if(G.Kind==Ash)G.Drift+=(FVector(0,0,-190)+(Wind-G.Drift)*FVector(1.9,1.9,.9))*Dt;
            else if(G.Kind==Spark||G.Kind==Blood)G.Drift+=(FVector(0,0,-981)-G.Drift*(G.Kind==Spark?1.1:.5))*Dt;
            else if(G.Kind==Puff)G.Drift+=(Wind*.35+FVector(0,0,9)-G.Drift)*(2.6*Dt);
            else G.Drift+=((Wind*.5+FVector(0,0,-4))-G.Drift)*(.8*Dt)+Chance.GetUnitVector()*(26*FMath::Sqrt(Dt));
            G.At+=G.Drift*Dt;
        }
        for(const auto& G:Grains){
            const double Fade=FMath::Min(1.,FMath::Min(G.Age*(G.Kind==Spark||G.Kind==Blood?60.:4.),(G.Life-G.Age)*2.));
            if(G.Kind==Spark||G.Kind==Puff){
                // Streaks for sparks, soft discs for lifted sand.
                FVector A=Side*G.Size,B=Up*G.Size;float Power=0;FLinearColor K(1,.62f,.24f);
                if(G.Kind==Spark){
                    const FVector Run=G.Drift-Look*(G.Drift|Look);
                    B=Run.GetSafeNormal()*FMath::Max(.3,Run.Size()*.011);A=(B.GetSafeNormal()^Look)*G.Size;Power=float(.75*Fade);
                }else{
                    const double Grow=1+1.5*G.Age;A*=Grow;B*=Grow*.8;
                    K=Tint*float(Haze*Fade*(1-G.Age/G.Life));
                }
                const int V=Light.P.Num();
                Light.P.Append({G.At-A-B,G.At+A-B,G.At+A+B,G.At-A+B});
                Light.UV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
                FColor Q=K.ToFColor(false);Q.A=uint8(255*Power);
                for(int J=0;J<4;++J){Light.C.Add(Q);Light.N.Add(FVector::UpVector);}
                Light.I.Append({V,V+2,V+1,V,V+3,V+2});
                continue;
            }
            const double S=G.Size*Fade;
            const int B=Solid.P.Num();
            Solid.P.Append({G.At-Side*S-Up*S,G.At+Side*S-Up*S*.4,G.At+Up*S*1.3});
            const FColor K=(G.Kind==Ash?FLinearColor(.40f,.37f,.34f):G.Kind==Blood?FLinearColor(.16f,.006f,.004f):Tint).ToFColor(false);
            for(int J=0;J<3;++J){Solid.N.Add(FVector::UpVector);Solid.C.Add(FColor(K.R,K.G,K.B,G.Kind==Blood?90:0));Solid.UV.Emplace(0,0);}
            Solid.I.Append({B,B+1,B+2});
        }
        // The disc itself, far beyond the hills. "sun.disc size level".
        const float Disc=Read("sun","disc",0,0),Level=Read("sun","disc",1,1);
        if(Disc>0){
            const FVector Ray=-FRotator(-Read("sun","at",1,16),Set->GetActorRotation().Yaw+Read("sun","at",0,-130),0).Vector();
            const FVector Far=Eye+Ray*260000,Sx=(FVector::UpVector^Ray).GetSafeNormal(),Sy=Ray^Sx;
            const FLinearColor Warm=FLinearColor::MakeFromColorTemperature(Read("sun","power",1,4300));
            const float Wide[]={1.f,3.2f,9.f},Glare[]={.95f,.20f,.055f};
            for(int J=0;J<3;++J){
                const double W2=26000.*Disc*Wide[J];const int V=Light.P.Num();
                Light.P.Append({Far-Sx*W2-Sy*W2,Far+Sx*W2-Sy*W2,Far+Sx*W2+Sy*W2,Far-Sx*W2+Sy*W2});
                Light.UV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
                FColor Q=(Warm*(Glare[J]*Level)).ToFColor(false);Q.A=J?0:200;
                for(int I=0;I<4;++I){Light.C.Add(Q);Light.N.Add(FVector::UpVector);}
                Light.I.Append({V,V+2,V+1,V,V+3,V+2,V,V+1,V+2,V,V+2,V+3});
            }
        }
        auto Show=[&](UProceduralMeshComponent*& Mesh,FBatch& B,const TCHAR* Look2){
            if(!B.P.Num()){if(Mesh)Mesh->ClearAllMeshSections();return;}
            if(!Mesh){
                Mesh=NewObject<UProceduralMeshComponent>(Set);
                Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->SetCastShadow(false);
                Mesh->SetMaterial(0,ArenaFinish(Look2));
                Mesh->RegisterComponent();
            }
            Mesh->CreateMeshSection(0,B.P,B.I,B.N,B.UV,B.C,TArray<FProcMeshTangent>(),false);
        };
        Show(Air,Solid,TEXT("M_ArenaVertex"));Show(Glow,Light,TEXT("M_Cinders"));
    }
    void Emit(const FVector& Eye,const FVector& Look,float Depth,const FVector& Wind,bool Aged){
        const FVector Side=(FVector::UpVector^Look).GetSafeNormal();
        const double D=FMath::Max(70.,Depth*(.12+.88*Chance.FRand()));
        const FVector P=Eye+Look*D+Side*(D*Chance.FRandRange(-.75f,.75f))+FVector(0,0,D*Chance.FRandRange(-.42f,.42f))-Wind*.6;
        Grains.Add({P,Wind*.5,Aged?float(Chance.FRandRange(.3f,2.4f)):0.f,float(Chance.FRandRange(2.6f,4.6f)),float(Chance.FRandRange(.03f,.11f))*float(FMath::Clamp(D/260.,.35,1.6)),Mote});
    }
    template<class Host> void Frame(UWorld* World,AArenaView* View,Host& H,float Dt,float Aspect){
        if(!Active())return;
        const float Slow=Read("set","pace",0,1);
        Dt*=Slow;
        for(auto& R:Cast)Act(*R,Dt);
        for(auto& T:Things){
            const FTransform Base=Mount(T.Name);
            const FTransform Own(Bend(Vec(T.Name,"turn")),Riding(T.Name)?Vec(T.Name,"at"):Ground(Vec(T.Name,"at"),Outside),
                FVector(Read(T.Name,"size",0,1)));
            T.Part->SetWorldTransform(Own*Base);
            T.Part->SetVisibility(Read(T.Name,"show",0,1)>=.5f,true);
        }
        Weather(Dt,H.Weather.Sun,H.Weather.Fog,H.Weather.Sky);
        if(Outside){
            const FVector W=Vec("set","wind",FVector(1.2,.4,0));
            Crop.Blow(Time,FVector2D(W.X,W.Y),Read("set","gust",0,.6f));
        }
        FVector Eye=Spot("cam","eye","from"),Aim=Spot("cam","aim","on");
        const float Shake=Read("cam","hand",0,.0f),Speed=Read("cam","hand",1,1);
        const FVector Line=(Aim-Eye).GetSafeNormal(),Side=(FVector::UpVector^Line).GetSafeNormal();
        const double T=Time*Speed,Dist=(Aim-Eye).Size();
        const FVector Drift=Side*(FMath::Sin(1.9*T)+.34*FMath::Sin(5.7*T+1))+FVector::UpVector*(.7*FMath::Cos(2.5*T)+.25*FMath::Sin(7.9*T));
        Eye+=Drift*(.35*Shake);Aim+=Drift*(-.0045*Shake*Dist);
        FVector Knock=FVector::ZeroVector;
        if(const auto* J=Scene.track("cam","jolt")){
            const int I=J->event(float(Time));
            if(I>=0){const double A=Time-J->keys[I].t;const double Q=J->keys[I].v[0]*FMath::Exp(-7.5*A);
                Knock=Side*(Q*FMath::Sin(47*A))+FVector::UpVector*(Q*FMath::Sin(39*A+.8));}
        }
        Aim+=Knock*(Dist*.012);
        Focus=Aim;
        Dust(Dt,Eye);
        auto* Lens=View->GetCameraComponent();
        const float Fov=Read("cam","lens",0,38);
        Lens->SetFieldOfView(2*FMath::RadiansToDegrees(FMath::Atan(FMath::Tan(FMath::DegreesToRadians(Fov*.5f))*FMath::Clamp(Aspect,1.25f,2.5f)/1.77778f)));
        auto& Post=Lens->PostProcessSettings;
        if(!Graded.IsValid()){Graded=Lens;Before.Emplace(Post);}
        Post.bOverride_DepthOfFieldFocalDistance=Post.bOverride_DepthOfFieldFstop=Post.bOverride_DepthOfFieldSensorWidth=Post.bOverride_DepthOfFieldMinFstop=true;
        Post.DepthOfFieldSensorWidth=36;Post.DepthOfFieldMinFstop=1.2f;
        Post.DepthOfFieldFstop=Read("cam","focus",1,2.8f);
        Post.DepthOfFieldFocalDistance=FMath::Max(8.f,float(Dist)+100*Read("cam","focus",0,0));
        Post.bOverride_MotionBlurAmount=Post.bOverride_MotionBlurTargetFPS=Post.bOverride_MotionBlurMax=true;
        Post.MotionBlurAmount=.38f;Post.MotionBlurTargetFPS=24;Post.MotionBlurMax=4;
        Post.bOverride_AutoExposureBias=Post.bOverride_VignetteIntensity=Post.bOverride_BloomIntensity=true;
        Post.AutoExposureBias=Read("look","ev",0,.2f);
        Post.VignetteIntensity=Read("look","vig",0,.3f);Post.BloomIntensity=Read("look","bloom",0,.45f);
        Post.bOverride_ColorSaturation=Post.bOverride_ColorContrast=true;
        Post.ColorSaturation=FVector4(1,1,1,Read("look","sat",0,.94f));Post.ColorContrast=FVector4(1,1,1,Read("look","con",0,1.04f));
        View->GateOffset=FVector2D::ZeroVector;
        FRotator Angle=(Aim-Eye).Rotation();Angle.Roll=Read("cam","roll");
        bool Cut=Fresh;
        for(const char* C:{"eye","aim"})if(const auto* K=Scene.track("cam",C)){
            const int I=K->event(float(Time)),J=K->event(float(Time)-Dt);
            Cut|=I!=J&&I>=0&&K->keys[I].cut;
        }
        auto* Player=World->GetFirstPlayerController();
        if(Cut&&Player&&Player->PlayerCameraManager)Player->PlayerCameraManager->SetGameCameraCutThisFrame();
        View->SetActorLocationAndRotation(Eye,Angle);
        Fresh=false;
        Time+=Dt;
    }
};
