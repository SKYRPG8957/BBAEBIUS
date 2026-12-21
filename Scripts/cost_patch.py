"""Stagger distant banners and measure gameplay costs in UE without changing contact timing."""
from pathlib import Path
import shutil,sys
src,dst=[Path(x)/'Source/BBAEBIUS' for x in sys.argv[1:]]
if src.resolve()==dst.resolve():raise ValueError('Need separate snapshots')
shutil.copytree(src,dst,dirs_exist_ok=True)
def patch(name,old,new):
    path=dst/name
    code=path.read_text(encoding='utf8')
    assert code.count(old)==1,old
    path.write_text(code.replace(old,new),encoding='utf8',newline='\n')
host='ArenaMode.cpp'
patch('Standards.h','Mesh& mesh,float clock','Mesh& mesh,float clock,int begin=0,int end=48,bool far=false')
patch('Standards.h','for(int i=0;i<48;i++){','for(int i=begin;i<end;i++){')
patch('Standards.h','''        for(int j=0;j<18;j++)for(int k=0;k<22;k++){
            float x=j/9.f-1,t=k/22.f;
            bool edge=j==1||j==16||k==20;
            float f=fabsf(x+.055f)+1.85f*fabsf(t-.405f);''','''        // Keep both rows of trim and the pointed hem. Share sample points
        // between adjoining cells instead of evaluating each four times.
        constexpr int cols[]={0,1,2,4,6,8,9,10,12,14,16,17,18};
        constexpr int rows[]={0,2,4,6,7,8,9,10,11,12,14,16,18,20,21,22};
        const int W=far?12:18,H=far?15:22;
        auto col=[&](int j){return far?cols[j]:j;};
        auto row=[&](int k){return far?rows[k]:k;};
        V sample[19][23];
        for(int j=0;j<=W;j++)for(int k=0;k<=H;k++)
            sample[j][k]=cloth(col(j)/9.f-1,row(k)/22.f);
        for(int j=0;j<W;j++)for(int k=0;k<H;k++){
            float x=(col(j)+col(j+1))/18.f-1,t=(row(k)+row(k+1))/44.f;
            bool edge=col(j)==1||col(j)==16||row(k)==20;
            float f=fabsf(x)+1.85f*fabsf(t-.428f);''')
patch('Standards.h','mesh.quad(cloth(x,t),cloth(x+1/9.f,t),cloth(x+1/9.f,t+1/22.f),cloth(x,t+1/22.f),color);',
    'mesh.quad(sample[j][k],sample[j+1][k],sample[j+1][k+1],sample[j][k+1],color);')
patch(host,'    float NextCloth=0,Entrance=0,Slow=0;', '''    UProceduralMeshComponent* Pennants[6]={};
    float NextCloth[6]={};
    bool Detailed[6]={};
    float Entrance=0,Slow=0;
    bool SampleCost=FParse::Param(FCommandLine::Get(),TEXT("ArenaCosts"));
    int CostFrame=0;
    double PreviousCost=0;''')
patch(host,'        Sand::Mesh Stands;', '''        for(auto& Panel:Runtime->Pennants){
            Panel=NewObject<UProceduralMeshComponent>(Stage);
            Panel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Panel->SetMaterial(0,Geometry->GetMaterial(0));
            Panel->RegisterComponent();
        }
        Sand::Mesh Stands;''')
patch(host,'    Runtime->Host.Update(GetWorld(),Game,Runtime->Clock,Dt,Runtime->Title);','''    const double TimeHost=FPlatformTime::Seconds();
    Runtime->Host.Update(GetWorld(),Game,Runtime->Clock,Dt,Runtime->Title);
    const double TimeFighters=FPlatformTime::Seconds();''')
patch(host,'''    if(Runtime->Clock>=Runtime->NextCloth){
        Runtime->NextCloth=Runtime->Clock+.0416f;
        Sand::standards(Runtime->Flags,Runtime->Clock);
        Runtime->Upload(Geometry,1,Runtime->Flags);
        if(Geometry->GetMaterial(1)!=Geometry->GetMaterial(0))Geometry->SetMaterial(1,Geometry->GetMaterial(0));
    }''','''    const double TimeFlags=FPlatformTime::Seconds();
    int BannerPoints=0;
    for(int Panel=0;Panel<6;Panel++){
        auto& Due=Runtime->NextCloth[Panel];
        if(Runtime->Clock+.0001f<Due)continue;
        bool Near=Runtime->Detailed[Panel];
        float Best=300;
        for(int I=Panel*8;I<Panel*8+8;++I)
            Best=FMath::Min(Best,(Sand::dir(I*Sand::Tau/48)*130.65f-Game.a.p).len());
        Near=Best<(Near?81.f:73.f);
        Runtime->Detailed[Panel]=Near;
        Sand::standards(Runtime->Flags,Runtime->Clock,Panel*8,Panel*8+8,!Near);
        BannerPoints+=Runtime->Flags.size;
        Runtime->Upload(Runtime->Pennants[Panel],0,Runtime->Flags);
        const float Interval=Near?1.f/30:1.f/20;
        if(!Due)Due=Runtime->Clock+(1+Panel%3)*(Interval/3);
        else Due=FMath::Max(Due+Interval,Runtime->Clock+.0001f);
    }
    const double TimeDress=FPlatformTime::Seconds();''')
patch(host,'    Runtime->Weather.Render(Geometry,Game.climate,Eye,Aim,Runtime->Clock);','''    const double TimeWeather=FPlatformTime::Seconds();
    Runtime->Weather.Render(Geometry,Game.climate,Eye,Aim,Runtime->Clock);
    if(Runtime->SampleCost){
        const double Stamp=FPlatformTime::Seconds();
        const double Span=Runtime->PreviousCost>0?(Stamp-Runtime->PreviousCost)*1000.:0.;
        Runtime->PreviousCost=Stamp;
        UE_LOG(LogTemp,Display,TEXT("ARENA_COST n=%d frame=%.3f mob=%.3f cast=%.3f flags=%.3f dress=%.3f rain=%.3f verts=%d"),
            ++Runtime->CostFrame,Span,(TimeFighters-TimeHost)*1000,(TimeFlags-TimeFighters)*1000,
            (TimeDress-TimeFlags)*1000,(TimeWeather-TimeDress)*1000,
            (FPlatformTime::Seconds()-TimeWeather)*1000,BannerPoints);
    }''')
