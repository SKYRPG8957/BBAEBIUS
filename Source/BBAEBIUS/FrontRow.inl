// Recycle the nearest seats as the player moves around the rail.
struct FFrontRow {
    static constexpr int Count=28;
    FPerformer People[Count];
    void Update(UWorld* World,const Sand::Game& G,const Sand::Spectacle& S,float Clock,bool Title){
        using namespace Sand;
        const bool Active=!Title&&G.field&&G.a.p.len()>90;
        float Angle=atan2f(G.a.p.y,G.a.p.x);
        int Center=FMath::RoundToInt(Angle*840/Tau);
        for(int Seat=Center-Count/2;Seat<Center+Count/2;++Seat){
            int I=(Seat+840)%Count;
            auto& Cast=People[I];
            if(!Active){
                if(Cast.Skin){
                    Cast.Skin->GetOwner()->SetActorHiddenInGame(true);
                    Cast.Skin->SetComponentTickEnabled(false);
                }
                continue;
            }
            if(!Cast.Skin){
                Cast.Extra=true;
                Cast.Init(World,10+I);
                Cast.Skin->SetWorldScale3D(FVector(.91+.026*(I%7)));
                Cast.Skin->HideBoneByName("head",PBO_None);
                Cast.CastHead=FPortrait::For((5*I+3)%6).Spawn(Cast.Skin);
                Mesh Drapes;
                Tint Palette[]={0x92432d,0xad8351,0x374957,0x747245,0x90565a,0xd2b489,0x633833,0x4c4a50,0x544236};
                Tint Cloth=Palette[I%9];
                V Across={0,1,0};
                const float Hem=-.37f-.06f*(I%4);
                Drapes.rod(Up*Hem,Up*.038f,.324f,.251f,Cloth,32,Across,.84f);
                Drapes.rod(Up*.016f,Up*.075f,.26f,.254f,Leather,32,Across,.88f);
                Drapes.rod(Up*(Hem+.018f),Up*(Hem+.042f),.326f,.322f,0xc6a266,32,Across,.84f);
                for(int K=0;K<24;K++){
                    float Phi=Tau*K/24;
                    V Fold={.843f*cosf(Phi),sinf(Phi),0};
                    Drapes.rod(Fold*.244f+Up*.03f,Fold*.32f+Up*Hem,.008f,.016f,shade(Cloth,.81f),6);
                }
                auto* Dress=ForgePiece(Cast.Skin,"pelvis",Drapes);
                auto* Fabric=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BBAEBIUS/Generated/M_ArenaVertex.M_ArenaVertex"));
                Dress->SetMaterial(0,Fabric);
                Drapes.size=0;
                for(int K=0;K<4;K++){
                    float W=.196f-.024f*K;
                    V Base=Up*(-.09f+.025f*K);
                    Drapes.rod(Base,Base+Up*.032f,W,W-.018f,shade(Cloth,.79f+.06f*K),24,Across,.84f);
                }
                ForgePiece(Cast.Skin,"neck_01",Drapes)->SetMaterial(0,Fabric);
            }
            auto* Figure=Cast.Skin;
            Figure->GetOwner()->SetActorHiddenInGame(false);
            Figure->SetComponentTickEnabled(true);
            V Radial=dir(Seat*Tau/840);
            V Place=Radial*122.24f+Up*.005f;
            float T=Clock*(.83f+.047f*(I%8))+I*3.17f;
            // The 28 pooled actors move between seats. Sample by the physical
            // angle, including negative seat numbers at the 21/0 seam.
            const int Sector=((Seat%840+840)%840)*CrowdWave::Sectors/840;
            const auto Levels=S.wave.at(Sector,0).level;
            const float Joy=cap(Levels[CrowdWave::Cheer]*1.5f);
            const float Anger=cap(Levels[CrowdWave::Boo]*1.24f);
            const float Toss=Levels[CrowdWave::Flowers], Rise=Levels[CrowdWave::Rise];
            V Watch=(G.a.p-Place).unit();
            Figure->SetWorldLocationAndRotation(WorldPoint(Place),
                WorldPoint(mix(Radial*(-1),Watch,.48f)).Rotation());
            auto* P=Cast.Pose;
            P->At=fmodf(T,P->Takes[0]->GetPlayLength());
            P->Crowd=1;
            P->Drag=sinf(T*6.7f);
            P->Lean=fmaxf(Joy*(.46f+.54f*cap(.5f+.5f*sinf(T*4.1f))),fmaxf(Toss,.72f*Rise));
            P->Labor=Anger*(.69f+.31f*cosf(T*4.3f));
            P->Flinch=cap(.3f+.27f*sinf(T)+.6f*Rise);
            P->Beat=T;
        }
    }
};
