"""Drive the original character materials' air collection and capture matched close views."""
from pathlib import Path
import shutil,sys

src=Path(sys.argv[1])/'Source/BBAEBIUS'
dst=Path(sys.argv[2])/'Source/BBAEBIUS'
if src.resolve()==dst.resolve():raise ValueError('Need separate snapshots')
shutil.copytree(src,dst,dirs_exist_ok=True)
p=dst/'ArenaMode.cpp'
code=p.read_text(encoding='utf8')
def change(find,write):
    global code
    if code.count(find)!=1:raise ValueError(find)
    code=code.replace(find,write)

change('#include "CloseFoley.h"','''#include "CloseFoley.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"''')
change('    FSquall Weather;', '''    FSquall Weather;
    TWeakObjectPtr<UMaterialParameterCollectionInstance> Air;
    float LastRain=-2,LastFilm=-2;
    void SyncAir(float Rain,float Film){
        if(!Air.IsValid())return;
        if(FMath::Abs(LastRain-Rain)>.004f||FMath::Abs(LastFilm-Film)>.004f){
            LastRain=Rain;LastFilm=Film;
            Air->SetScalarParameterValue(TEXT("Rain"),Rain);
            Air->SetScalarParameterValue(TEXT("WaterFilm"),Film);
            Air->SetScalarParameterValue(TEXT("Wind"),.14f+.6f*Rain);
        }
    }''')
change('    Runtime->Weather.Link(Stage);','''    Runtime->Weather.Link(Stage);
    if(auto* Air=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Headland/Surfaces/Air.Air"))){
        Runtime->Air=World->GetParameterCollectionInstance(Air);
        float Value=0;
        bool Connected=Runtime->Air.IsValid()&&Runtime->Air->GetScalarParameterValue(TEXT("WaterFilm"),Value)&&
          Runtime->Air->GetScalarParameterValue(TEXT("Rain"),Value)&&Runtime->Air->GetScalarParameterValue(TEXT("Wind"),Value);
        UE_LOG(LogTemp,Display,TEXT("PORTRAIT_AIR linked=%d"),int(Connected));
    }''')
change('    bool FootStudy=FParse::Param','''    bool PortraitStudy=FParse::Param(FCommandLine::Get(),TEXT("ArenaPortraitStudy"));
    bool FootStudy=PortraitStudy||FParse::Param''')
change('GateTest=false,FootStudy=false;', 'GateTest=false,FootStudy=false,PortraitStudy=false;')
change('            Pulse(EKeys::F,40,195);','''            if(PortraitStudy){
                if(CheckFrame==180){
                    UE_LOG(LogTemp,Display,TEXT("ARENA_PORTRAIT_END"));
                    FPlatformMisc::RequestExit(false);
                }
                return;
            }
            Pulse(EKeys::F,40,195);''')
change('    Hero.Update(GetWorld(),Game.a,-1,Runtime->Clock,Dt,Runtime->Title,Gear);',
       '    Hero.Update(GetWorld(),Game.a,-1,Runtime->PortraitStudy?1.3f:Runtime->Clock,Dt,Runtime->Title,Gear);')
change('        if(Runtime->FootStudy){','''        if(Runtime->PortraitStudy){
            const int N=Runtime->CheckFrame;
            const auto Base=WorldPoint(Game.a.p);
            Eye=Base+FVector(102,45,157);Aim=Base+FVector(0,0,149);Lens=41;
            if(N==64||N==113||N==166)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Skin%d.png"),N),false,false);
        }else if(Runtime->FootStudy){''')
change('    FRotator Angle=(Aim-Eye).Rotation();','''    const float Outdoors=Game.entry.enabled?Game.entry.outside:1.f;
    const float Wet=FMath::Max(Game.climate.water*.88f,Game.climate.rain*.54f);
    float Film=Sand::cap(Wet+Game.climate.snow*.13f)*Outdoors;
    float Rain=Game.climate.rain*Outdoors;
#if !UE_BUILD_SHIPPING
    if(Runtime->PortraitStudy){
        const int N=Runtime->CheckFrame;
        Film=Rain=N>75&&N<125?1.f:0.f;
    }
#endif
    Runtime->SyncAir(Rain,Film);
#if !UE_BUILD_SHIPPING
    if(Runtime->PortraitStudy&&Runtime->Air.IsValid()&&
       (Runtime->CheckFrame==64||Runtime->CheckFrame==113||Runtime->CheckFrame==166)){
        float Read=-1;
        Runtime->Air->GetScalarParameterValue(TEXT("WaterFilm"),Read);
        UE_LOG(LogTemp,Display,TEXT("PORTRAIT_FILM frame=%d wet=%.3f"),Runtime->CheckFrame,Read);
    }
#endif
    FRotator Angle=(Aim-Eye).Rotation();''')
change('    if(!Canvas || !Runtime)return;', '    if(!Canvas || !Runtime||Runtime->PortraitStudy)return;')
p.write_text(code,encoding='utf8',newline='\n')
