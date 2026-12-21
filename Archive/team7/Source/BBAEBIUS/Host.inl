// Small clashes continue independently of the player's duel.
// Only the rival with a marker is a scoring opponent.
struct FHost{
    static constexpr int Pairs=9;
    FPerformer Men[Pairs*2];
    Sand::Fighter Mob[Pairs*2];
    Sand::Relic None;
    float Next[Pairs]={};
    void Update(UWorld* W,const Sand::Game& G,float Clock,float Dt,bool Title){
        using namespace Sand;
        for(int I=0;I<Pairs;I++){
            V Place=dir(I*2.4f+.67f)*(I<3?12.f+I*4:I<6?39.f:74.f);
            float D=(Place-G.a.p).len();
            bool Visible=!Title&&D<75;
            if(!Visible){
                for(int J:{0,1}){
                    auto& M=Men[2*I+J];
                    if(M.Skin){
                        M.Skin->GetOwner()->SetActorHiddenInGame(true);
                        M.Skin->SetComponentTickEnabled(false);
                    }
                }
                continue;
            }
            if(Clock<Next[I])continue;
            float Step=D>34?1.f/20:1.f/38;
            Next[I]=Clock+Step;
            float Cycle=Clock+I*7.319f;
            V Facing=dir(I+Cycle*.19f);
            float Range=.82f+.65f*cap(sinf(Cycle*1.18f))+.13f*cosf(Cycle*3);
            V Origin=Place+dir(Cycle*.47f)*2.67f;
            for(auto Player:{G.a.p,G.b.p}){
                V Delta=Origin-Player;
                if(Delta.len()<4)Origin=Player+Delta.unit()*4;
            }
            for(int J:{0,1}){
                int K=2*I+J;
                auto& F=Mob[K];
                auto& M=Men[K];
                M.Extra=true;
                if(M.Skin){
                    M.Skin->GetOwner()->SetActorHiddenInGame(false);
                    M.Skin->SetComponentTickEnabled(true);
                }
                F.face=Facing*(J?-1:1);
                F.p=Origin-F.face*Range;
                F.stride=F.face;F.speed=1.36f;
                float Beat=fmodf(Cycle+J*1.7f,3.4f);
                F.move=(int(Cycle/3.4f)+I+J)%2;F.wind=.51f;
                F.swing=Beat<.89f?.89f-Beat:0;
                F.block=Beat>1.62f&&Beat<2.33f;
                F.flash=Beat>2.2f&&Beat<2.39f?2.39f-Beat:0;
                F.force=I%2?.54f:.17f;
                M.Update(W,F,J?2:0,Cycle,FMath::Max(Step,Dt),false,0);
            }
            for(int J:{0,1})Men[2*I+J].Weapons(Mob[2*I+J],Mob[2*I+1-J],None);
        }
    }
};
