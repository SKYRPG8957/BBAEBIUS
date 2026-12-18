// Included in FArenaRuntime. The field director takes the next frame after Centre.
void StoryView(FVector& Eye,FVector& Aim,float& Lens,FPostProcessSettings& Post){
    using Scene=Sand::StoryEntrance;
    using Shot=Scene::Shot;
    const float T=Arrival.age();
    const FVector O=FContractSet::Origin(),A=WorldPoint(Duel.a.p),B=WorldPoint(Duel.b.p);
    Lens=42;
    switch(Arrival.shot){
    case Shot::King:{
        const float U=Scene::ease(T/Scene::Answer);
        Eye=O+FVector(-127+42*U,-65+29*U,157+2*U);
        Aim=O+FVector(30+20*U,0,144+8*U);
        Lens=46-6*U;
        break;
    }
    case Shot::Oath:{
        const float U=Scene::ease((T-Scene::Answer)/(Scene::Sign-Scene::Answer));
        const float Bow=Scene::pulse(T,3.73f,4.54f,5.1f,6.15f);
        Eye=O+FVector(72-7*U,-59+7*U,161+U);
        Aim=A+FVector(9,-2,158-4*Bow);
        // Follow only part of the bow. A stale socket at a cut must not steer the lens.
        if(Hero.Skin&&Hero.Skin->DoesSocketExist(TEXT("head"))){
            const FVector Skull=Hero.Skin->GetSocketLocation(TEXT("head"));
            const double Offset=Skull.Z-4-Aim.Z;
            if((Skull-Aim).Length()<36&&Offset>-15&&Offset<15)Aim.Z+=.4*Offset;
        }
        Lens=48-2*U;
        break;
    }
    case Shot::Seal:{
        const float U=Scene::ease((T-Scene::Sign)/(Scene::Chamber-Scene::Sign));
        // Stay nearly square to the lines of ink through contact and release.
        Eye=O+FVector(-1.2+1.2*U,-50+2*U,152-2*U);
        Aim=O+FVector(0,-2.7,96);
        Lens=42;
        break;
    }
    case Shot::Prepare:{
        float U=Scene::ease((T-Scene::Chamber)/(Scene::Call-Scene::Chamber));
        Eye=A+FVector(193+39*U,73-106*U,137+19*U);
        Aim=A+FVector(11,1,147+5*U);
        Lens=46+3*U;
        break;
    }
    case Shot::Horn:case Shot::Through:{
        const float U=Scene::ease((T-Scene::Call)/(Scene::Opponent-Scene::Call));
        Eye=A+FVector(-218+66*U,-71+32*U,130+40*U);
        Aim=A+FVector(279,14,151-26*U);
        Lens=71-9*U;
        break;
    }
    case Shot::Rival:case Shot::Minwoo:{
        bool RivalShot=Arrival.shot==Shot::Rival;
        const float U=Scene::ease((T-(RivalShot?Scene::Opponent:Scene::Hero))/2.84f);
        const float D=RivalShot?-1.f:1.f;
        FVector P=RivalShot?B:A;
        Eye=P+FVector(D*(316-60*U),-136+63*U,109+34*U);
        Aim=P+FVector(7,43,124+9*U);
        Lens=53-3*U;
        break;
    }
    case Shot::Centre:{
        const double U=Scene::ease(float(Arrival.walkIn.state().cameraPhase));
        Eye=A+FVector(-444+196*U,-520+567*U,326-157*U);
        Aim=A+FVector(801-334*U,0,118+10*U);
        Lens=65+6*U;
        break;
    }
    default:return;
    }
    const bool Speaking=Arrival.shot==Shot::Oath;
    const float Lift=Arrival.corridor()?1-Scene::ease((T-Scene::Call)/(Scene::Walk-Scene::Call)):0;
    if(Arrival.court()){
        // This is the last exposure write. Spare the cool fill and restore
        // the chamber key before the wax impression, even after a frame jump.
        if(Chamber.Key)Chamber.Key->SetIntensity(Speaking?302.f:540.f);
        Post.AutoExposureBias=Speaking?-1.24f:Arrival.shot==Shot::Seal?-1.06f:-.68f;
    }else if(Arrival.corridor()){
        // ArenaMode has already blended the gate exposure with the outside.
        // Fade the extra interior lift out before the first step.
        Post.AutoExposureBias+=.52f*Lift;
    }
    Director.Fresh=true;
    Post.DepthOfFieldFocalDistance=(Aim-Eye).Length();
    Post.DepthOfFieldFstop=(Arrival.court()||Arrival.corridor())?5.f:6.f;
    if(Arrival.shot==Shot::Seal)Post.DepthOfFieldFstop=8.f;
    Post.VignetteIntensity=Arrival.court()&&!Speaking?.47f:.31f;
    Post.VignetteIntensity-=.09f*Lift;
}
