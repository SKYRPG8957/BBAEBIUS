// Evaluate on the game thread after the previous pose has been committed.
// The position of the lower of the heel and forefoot defines first contact.
struct FFootfalls {
    float Quiet=0;
    float Height[2]={0,0};
    bool Air[2]={false,false};
    int Last=-1;
    void Update(Sand::Game& G,USkeletalMeshComponent* Body,int Character,float Dt){
        const auto& F=Character?G.b:G.a;
        const int Mask=1<<Character;
        G.steps&=~Mask;
        if(!Body||!F.hp||F.mounted||F.prone()||F.knock||F.speed<.15f||G.phase!=Sand::Fight){
            *this=FFootfalls{};
            return;
        }
        Quiet+=Dt;
        for(int Foot=0;Foot<2;++Foot){
            if(F.missingFoot(Foot==1))continue;
            const auto Joint=Body->GetSocketTransform(Foot?TEXT("foot_r"):TEXT("foot_l"));
            const double Sole=FMath::Min(Joint.TransformPosition(FVector(-6,0,-10.8)).Z,
                                        Joint.TransformPosition(FVector(18,0,-10.8)).Z);
            float H=float(Sole-Body->GetComponentLocation().Z);
            if(H>4.5f)Air[Foot]=true;
            if(Air[Foot]&&H<2.25f&&H<Height[Foot]){
                if(Quiet>.135f&&(Last!=Foot||Quiet>.36f)){
                    G.steps|=Mask;
                    if(Foot)G.rightStep|=Mask;else G.rightStep&=~Mask;
                    Quiet=0;Last=Foot;
                }
                Air[Foot]=false;
            }
            Height[Foot]=H;
        }
    }
};
