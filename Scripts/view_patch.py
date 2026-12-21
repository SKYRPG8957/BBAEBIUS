"""Install player-controlled cameras into a separate UE 5.9 arena snapshot."""
from pathlib import Path
import sys

root=Path(__file__).resolve().parents[1]
d=Path(sys.argv[1]).resolve()/'Source/BBAEBIUS'
if not any(x in d.parents for x in (root/'Saved',root/'MinwooBuild')):
    raise ValueError("Use an isolated snapshot")
def replace(src,a,b):
    if src.count(a)!=1:
        raise ValueError((src.count(a),a))
    return src.replace(a,b)

def read(name):
    return (d/name).read_text(encoding="utf-8-sig")
def write(name,src):
    (d/name).write_text(src,encoding="utf8",newline="\n")

camera=(root/'Scripts/PlayerCamera.inl').read_text(encoding="utf-8-sig")
old=read('FieldCamera.inl')
camera=camera+'\n'+old[old.index('#if ARENA_DLSS'):]
duel=read('Duel.h')
duel=replace(duel,'bool focused=false,field=false','bool playerView=false,firstView=false,freeLook=false;\n    bool focused=false,field=false')
duel=replace(duel,'if(phase!=Fight||focused)return;', 'if(!playerView&&(phase!=Fight||focused))return;')
duel=replace(duel,'elevation=cap(elevation+vertical,-.19f,.61f);',
             'elevation=playerView?cap(elevation+vertical,-1.32f,1.42f):cap(elevation+vertical,-.19f,.61f);')
duel=replace(duel,'if(tap&Focus)focused=!focused;', '''if(tap&Focus){
                if(playerView){trackEnemy();focused=false;}
                else focused=!focused;
            }''')
duel=replace(duel,'            V view=forward();','            V view=playerView&&freeLook?a.face:forward();')
duel=replace(duel,'if(a.held || (keys&(Light|Heavy|Guard|Shove)))a.face=view;',
             '''if(playerView&&firstView&&!a.mounted)a.face=view;
                else if(a.held || (keys&(Light|Heavy|Guard|Shove)))a.face=view;''')
s=read("ArenaMode.cpp")
s=replace(s,'    bool InputTest=FParse::Param(FCommandLine::Get(),TEXT("ArenaInputTest"));','''    bool ViewTest=FParse::Param(FCommandLine::Get(),TEXT("ArenaViewTest"));
    bool InputTest=ViewTest||FParse::Param(FCommandLine::Get(),TEXT("ArenaInputTest"));''')
s=replace(s,'static constexpr bool Verify=false,InputTest=false,Reel=false;', 'static constexpr bool Verify=false,InputTest=false,Reel=false,ViewTest=false;')
s=replace(s,'if(Runtime->InputTest||Runtime->Injury)Runtime->Duel.field=false;', 'if((Runtime->InputTest&&!Runtime->ViewTest)||Runtime->Injury)Runtime->Duel.field=false;')
s=replace(s,'    Runtime->Duel.restart();','''    Runtime->Duel.playerView=!Runtime->Verify&&!Runtime->Reel&&Runtime->Duel.field;
    Runtime->Duel.restart();''')
s=replace(s,'Entrance=InputTest?0.f:2.35f;', 'Entrance=0;')
s=replace(s,'Entrance=Verify||InputTest?0:2.35f;', 'Entrance=Reel?2.35f:0;Director.Fresh=true;')
s=replace(s,'        if(!Verify && !Reel)Duel.rotateView(MouseX*.001f*Sens,-MouseY*.001f*Sens);','''        if(Duel.playerView){
            Director.Controls(Press(EKeys::V),Press(EKeys::C),int(Press(EKeys::MouseScrollUp))-int(Press(EKeys::MouseScrollDown)));
            Duel.firstView=Director.First;
            Duel.freeLook=PC->IsInputKeyDown(EKeys::LeftAlt)&&!Director.First;
            if(ViewTest){
                if(CheckFrame==94)MouseX=1.21f/(.001f*Sens);
                if(CheckFrame==128)MouseY=-.44f/(.001f*Sens);
                if(CheckFrame==155)MouseX=-1.21f/(.001f*Sens);
            }
        }
        if(!Verify && !Reel)Duel.rotateView(MouseX*.001f*Sens,-MouseY*.001f*Sens);''')
s=replace(s,'        Pulse(EKeys::Tab,15);', '''        if(ViewTest){
            Pulse(EKeys::Enter,20);Pulse(EKeys::W,25,48);Pulse(EKeys::C,55);
            Pulse(EKeys::V,77);Pulse(EKeys::D,98,20);Pulse(EKeys::V,174);
            Pulse(EKeys::MouseScrollDown,180);
            if(CheckFrame==205){UE_LOG(LogTemp,Display,TEXT("ARENA_VIEW_END"));FPlatformMisc::RequestExit(false);}
            return;
        }
        Pulse(EKeys::Tab,15);''')
s=replace(s,'        if(Runtime->Slow>0)MotionRate=.26f;', '        if(Runtime->Slow>0&&!Game.playerView)MotionRate=.26f;')
s=replace(s,'        if(Game.phase!=Sand::Fight)MotionRate=', '        if(!Game.playerView&&Game.phase!=Sand::Fight)MotionRate=')
s=replace(s,'    if(Runtime->Title){\n        float Clock=Runtime->Clock;', '''    const bool Eyes=Game.field&&Runtime->Director.First&&!Runtime->Title&&!Hero.Head;
    if(Hero.Hair)Hero.Hair->SetVisibility(!Eyes&&!Hero.Head,false);
    if(Hero.Helm)Hero.Helm->SetVisibility(!Eyes&&!Hero.Head,false);
    const float Harm=Runtime->Title?0.f:Sand::cap(Game.a.flash*3.f+Game.a.trauma.dizzy*.24f+
        (1.f-Game.a.hp/Game.a.maxHp)*.16f+FMath::Min(Game.a.bleed*.02f,.18f));
    Post.VignetteIntensity=Runtime->Title?.49f:.24f+Harm*.54f;
    Post.bOverride_ColorSaturation=true;
    Post.ColorSaturation=FVector4(1,1,1,1.f-Harm*.46f);
    if(Runtime->Title){
        float Clock=Runtime->Clock;''')
s=replace(s,'    }else if(Game.phase!=Sand::Fight){\n        auto& Down=', '    }else if(!Game.playerView&&Game.phase!=Sand::Fight){\n        auto& Down=')
a=s.index('        Runtime->Director.Frame(Game,Dt,Eye,Aim,Lens);')
b=s.index('    }else{\n        Lens-=Game.a.charging',a)
s=s[:a]+'''        Runtime->Director.Frame(Game,Dt,Hero.Skin->GetSocketLocation("head"),Hero.Saddle,Eye,Aim,Lens);
        Post.DepthOfFieldFocalDistance=800.f;Post.DepthOfFieldFstop=16.f;
#if !UE_BUILD_SHIPPING
        if(Runtime->ViewTest){
            int N=Runtime->CheckFrame;
            if(N==45||N==72||N==88||N==115||N==146||N==168||N==198){
                UE_LOG(LogTemp,Display,TEXT("VIEW frame=%d first=%d side=%.0f distance=%.0f yaw=%.4f pitch=%.4f lens=%.1f locked=%d"),
                    N,int(Eyes),Runtime->Director.Shoulder,Runtime->Director.Distance,Game.yaw,Game.elevation,Lens,int(Game.focused));
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("View%d.png"),N),false,false);
            }
        }
#endif
'''+s[b:]
s=replace(s,'if(!R.Title && (R.Entrance>0', 'if(!G.playerView&&!R.Title && (R.Entrance>0')
s=replace(s,'TEXT("F   주시")','TEXT("F   방향")')
s=replace(s,'Text(FString::Printf(TEXT("F    %s"),G.focused?TEXT("적 주시 중"):TEXT("자유 시점")),64,754,13,Ash,false);','Text(R.Director.First?TEXT("V   1인칭     휠   거리"):TEXT("V   3인칭     C   어깨 전환"),64,754,13,Ash,false);')
s=replace(s,'적 주시 전환   /   공격 부위 변경','상대 쪽으로 한 번 보기   /   공격 부위 변경')
s=replace(s,'            Settings(720,568);','''            Text(TEXT("V   1·3인칭     휠   거리     C   좌우 어깨     왼쪽 Alt   둘러보기"),720,538,13,Gold);
            Settings(720,568);''')
write("ArenaMode.cpp",s)
write("FieldCamera.inl",camera)
write("Duel.h",duel)
