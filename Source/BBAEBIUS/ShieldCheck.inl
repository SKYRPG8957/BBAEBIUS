// Release the real held shield on sand and on the raised timber floor.
// Measure all visible vertices against world-space geometry every game frame.
bool ShieldCheck=FParse::Param(FCommandLine::Get(),TEXT("ArenaShieldTest"));
bool ShieldFilm=FParse::Param(FCommandLine::Get(),TEXT("ArenaShieldFilm"));
int ShieldFaults=0;
static constexpr int ShieldSpan=282;
struct FShieldTrial {
    double Low=1.e6,OldLow=1.e6,Rest=1.e6,Contact=0,FlatLow=1.e6;
    int DeepFrame=0;
    FVector Landed=FVector::ZeroVector;
    int Bodies=0,Near=0,BeforePushes=0;
    float Travel=0;
} ShieldRun;
int ShieldKeys(){
    using namespace Sand;
    Title=false;Entrance=Intro=0;
    const int N=CheckFrame++%ShieldSpan;
    const int Case=(CheckFrame-1)/ShieldSpan;
    const bool Deck=(Case&2)!=0;
    auto& G=Duel;
    if(!N){
        ShieldRun={};
        G.series=Deck?Series::Story:Series::Classic;
        G.level=Deck?8:1;
        G.climate.forced=Climate::Clear;G.round();G.think=99;
        G.a.p={0,0,Deck?DeckZ:0};G.b.p={8,0,G.a.p.z};G.b.root=99;
        G.a.face={1,0,0};G.b.face={-1,0,0};G.yaw=0;
        G.a.school=(Case&1)?School::Murmillo:School::Open;
        G.a.mounted=G.b.mounted=false;
        if(ShieldFilm&&!Case)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("ShieldFilm")),true);
    }
    if(N==40){
        // A drop event with a known impulse, independent of the AI cooldown.
        G.a.push={1,0,0};
        G.a.receive(Slash,Arm,1,1,false);
        G.a.receive(Slash,Arm,1,1,false);
        G.detach(G.a,{.94f,0,0});
    }
    if(N>192&&N<247&&!ShieldRun.Landed.IsNearlyZero()){
        const FVector Delta=ShieldRun.Landed-WorldPoint(G.a.p);
        if(Delta.Size2D()>20){
            G.yaw=FMath::Atan2(float(Delta.Y),float(Delta.X));
            return Sand::Forward;
        }
    }
    return 0;
}
void ShieldView(FVector& Eye,FVector& Aim,float& Lens,FPostProcessSettings& Post){
    const int N=(CheckFrame-1)%ShieldSpan,Case=(CheckFrame-1)/ShieldSpan;
    const double DeckZ=(Case&2)?100.*Sand::DeckZ:0.;
    const auto& Body=Hero.GroundShield;
    auto* Item=Hero.Shield;
    const auto T=Item->GetComponentTransform();
    if(Body.Released){
        // The arena floor now follows the sand ridges. Compare each rendered
        // vertex to the surface at its own XY, including the historical pose.
        // Keep the old flat datum in the log to distinguish the two readings.
        auto Clearance=[&](const FVector& P){
            return P.Z-(DeckZ>0?DeckZ:double(Terrain.sand(float(P.X),float(P.Y))));
        };
        double Gap=1.e8;
        for(int Section=0;Section<Item->GetNumSections();++Section){
            auto* Part=Item->GetProcMeshSection(Section);
            if(!Part||!Part->bSectionVisible)continue;
            for(const auto& Vtx:Part->ProcVertexBuffer){
                const FVector P=T.TransformPosition(Vtx.Position);
                ShieldRun.FlatLow=FMath::Min(ShieldRun.FlatLow,P.Z-DeckZ);
                Gap=FMath::Min(Gap,Clearance(P));
            }
        }
        if(Gap<ShieldRun.Low)ShieldRun.DeepFrame=N;
        ShieldRun.Low=FMath::Min(ShieldRun.Low,Gap);
        if(N>120&&N<192)ShieldRun.Rest=FMath::Min(ShieldRun.Rest,Gap);
        ShieldRun.Bodies+=int(Item->IsSimulatingPhysics());
        if(Gap<1.7)++ShieldRun.Near;
        if(N==192){ShieldRun.Landed=T.GetLocation();ShieldRun.BeforePushes=Hero.Contacts.Pushes;}
        if(N>192){
            ShieldRun.Travel=FMath::Max(ShieldRun.Travel,float(FVector::Dist2D(T.GetLocation(),ShieldRun.Landed)));
            for(auto& Pair:Hero.Contacts.Feet)for(auto& Foot:Pair)if(Foot.Valid){
                FVector Closest;
                const float D=Item->GetClosestPointOnCollision(Foot.Previous,Closest);
                if(D>=0&&D<Foot.Radius+2.f)ShieldRun.Contact+=1;
            }
        }
        // Compare the former centre-height-only transform on precisely the same asset.
        const auto& Old=Duel.debris[3];
        const auto Orientation=FRotationMatrix::MakeFromZ(FVector::UpVector*cosf(Old.pitch)+FVector::ForwardVector*sinf(Old.pitch));
        for(auto& P:Body.Hull){
            const FVector OldPoint=WorldPoint(Old.p)+Orientation.TransformVector(P);
            ShieldRun.OldLow=FMath::Min(ShieldRun.OldLow,Clearance(OldPoint));
        }
        if(N==58||N==76||N==110||N==191||N==246)
            UE_LOG(LogTemp,Display,TEXT("SHIELD_MOTION case=%d frame=%d floor=%.2f gap=%.2f speed=%.3f"),Case,N,DeckZ,Gap,Item->GetPhysicsLinearVelocity().Length());
    }
    const float Out=Sand::StoryEntrance::ease((N-46)/55.f);
    const FVector C=T.GetLocation();
    Aim=FMath::Lerp(WorldPoint(Duel.a.p)+FVector(32,-35,107),C+FVector(0,0,12),double(Out));
    Eye=Aim+FVector(100-57*Out,-247+92*Out,29+13*Out);
    Lens=51;
    Post.DepthOfFieldFstop=12;
    Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();
    if(ShieldFilm&&N%2==0){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("ShieldFilm/%04d.png"),(CheckFrame-1)/2),false,false);
    }else if(!ShieldFilm&&(N==38||N==64||N==78||N==116||N==189||N==216||N==243)){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Shield%d_%03d.png"),Case,N),false,false);
    }
    if(N!=ShieldSpan-1)return;
    const auto& R=ShieldRun;
    UE_LOG(LogTemp,Display,TEXT("SHIELD_DATUM case=%d flat_cm=%.3f surface_cm=%.3f deepest_frame=%d"),
        Case,R.FlatLow,R.Low,R.DeepFrame);
    const bool Grounded=R.Bodies>=230&&R.Near>45&&R.Low> -1.5&&R.Rest>-.6&&R.Rest<1.65;
    const bool Nudge=R.Contact>0&&R.Travel>1.f&&R.Travel<200.f&&Hero.Contacts.Pushes>R.BeforePushes;
    UE_LOG(LogTemp,Display,TEXT("SHIELD_RESULT case=%d valid=%d nudge=%d contact=%.0f old_cm=%.3f min_cm=%.3f rest_cm=%.3f travel_cm=%.2f near=%d bodies=%d pushes=%d"),
        Case,int(Grounded),int(Nudge),R.Contact,R.OldLow,R.Low,R.Rest,R.Travel,R.Near,R.Bodies,Hero.Contacts.Pushes-R.BeforePushes);
    if(!Grounded||!Nudge)++ShieldFaults;
    if(Case==3){
        UE_LOG(LogTemp,Display,TEXT("ARENA_SHIELD_END failures=%d"),ShieldFaults);
        FPlatformMisc::RequestExit(false);
    }
}
