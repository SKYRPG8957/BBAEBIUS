// The two parchment layouts and heraldic marks share one padded sRGB texture.
namespace Illumination
{
struct Stamp { int32 X,Y,W,H; };
#include "Pigments.inl"

// ArenaMode owns the single HUD pass and the existing cinematic and fight UI.
static void DrawMenu(AArenaHUD& HUD,UCanvas* Canvas,UTexture2D* Pigments,UFont* BookCanvasFont,FArenaRuntime& R)
{
    const auto& G=R.Duel;
    const float W=Canvas->SizeX,H=Canvas->SizeY,S=FMath::Min(W/1440.f,H/810.f);
    if(S<=0)return;
    const float X0=(W-1440*S)*.5f,Y0=(H-810*S)*.5f;
    using C=FLinearColor;
    using Stage=Sand::Prologue::Stage;
    namespace Art=Illumination;
    using Link=Folio::Link;
    auto RGB=[](int32 Hex,float Alpha=1.f){
        return C::FromSRGBColor(FColor((Hex>>16)&255,(Hex>>8)&255,Hex&255)).CopyWithNewOpacity(Alpha);
    };
    const C Ink=RGB(0x321e14),Brown=RGB(0x573622),Rubric=RGB(0x882318);
    const C Ivory=RGB(0xffefd0),Gold=RGB(0xf7d38e),Soft=RGB(0xe0cfaf),Gilt=RGB(0xc08b39);
    const C Dark=RGB(0x110d0a,.85f);
    const bool Painted=Pigments&&Pigments->GetResource();
    const float AW=Painted?float(Pigments->GetSizeX()):1.f,AH=Painted?float(Pigments->GetSizeY()):1.f;
    auto Rect=[&](float X,float Y,float DX,float DY,C Col){
        HUD.DrawRect(Col,X0+X*S,Y0+Y*S,DX*S,DY*S);
    };
    // Negative dimensions mirror heraldry and the opposing gauges.
    auto Paint=[&](const Art::Stamp& A,float X,float Y,float DX,float DY,C Tint=C::White){
        if(!Painted||DX==0||DY==0)return;
        float U=A.X,V=A.Y,DU=A.W,DV=A.H;
        if(DX<0){X+=DX;DX=-DX;U+=DU;DU=-DU;}
        if(DY<0){Y+=DY;DY=-DY;V+=DV;DV=-DV;}
        HUD.DrawTexture(Pigments,X0+X*S,Y0+Y*S,DX*S,DY*S,U/AW,V/AH,DU/AW,DV/AH,Tint,BLEND_Translucent);
    };
    auto Print=[&](const FString& Label,float X,float Y,float Size,C Col,bool Shadow,float Limit=0.f,int Align=0){
        FSlateFontInfo Font=R.BookFace?FSlateFontInfo(R.BookFace,Size*S):UEngine::GetLargeFont()->GetLegacySlateFontInfo();
        Font.Size=FMath::Max(8.f,Size*S);
        float PX=X0+X*S;
        if((Limit>0||Align==1)&&FSlateApplication::IsInitialized()){
            auto Metrics=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
            float Extent=Metrics->Measure(Label,Font).X;
            if(Limit>0&&Extent>Limit*S){
                Font.Size=FMath::Max(8.f,Font.Size*Limit*S/Extent);
                if(Align==1)Extent=Metrics->Measure(Label,Font).X;
            }
            if(Align==1)PX-=Extent;
        }
        FCanvasTextItem Item(FVector2D(roundf(PX),roundf(Y0+Y*S)),FText::FromString(Label),Font,Col);
        // UE 5.9 checks UFont even with an explicit Slate composite font.
        Item.Font=R.BookFace?BookCanvasFont:UEngine::GetLargeFont();
        Item.bCentreX=Align==0;
        Item.bCentreY=true;
        if(Shadow)Item.EnableShadow(C(0,0,0,.94f),FVector2D(1,FMath::Max(1.f,S*1.45f)));
        Canvas->DrawItem(Item);
    };
    auto Inscribe=[&](const FString& T,float X,float Y,float Size,C Col,float Limit=0.f,int Align=0){
        Print(T,X,Y,Size,Col,false,Limit,Align);
    };
    auto Lit=[&](const FString& T,float X,float Y,float Size,C Col,float Limit=0.f,int Align=0){
        Print(T,X,Y,Size,Col,true,Limit,Align);
    };
    auto Wash=[&](bool Top,float Depth,float Strength){
        Paint(Art::Sunset,-X0/S,Top?-Y0/S:(H-Y0)/S,W/S,Top?Depth:-Depth,C(1,1,1,Strength));
    };
    auto Ribbon=[&](const Art::Stamp& A,float X,float Y,float DX,float DY,bool Hot=false){
        if(!Painted){Rect(X-DX/2,Y-DY/2,DX,DY,Dark);return;}
        Paint(A,X-DX/2,Y-DY/2+3,DX,DY,C(0,0,0,.36f));
        Paint(A,X-DX/2,Y-DY/2,DX,DY,Hot?C(1.62f,1.42f,1.12f):C::White);
    };
    auto Button=[&](Folio::Area Area,Link Choice,const FString& Caption){
        const bool Selected=R.Hover==Choice;
        Ribbon(Art::Signal,Area.x,Area.y,Area.w,Area.h,Selected);
        Lit(Caption,Area.x,Area.y-2,15,Selected?C::White:Ivory,Area.w-44);
    };
    auto Sheet=[&](bool Small=false){
        HUD.DrawRect(C(.006f,.003f,.002f,.69f),0,0,W,H);
        const float DX=Small?736.f:988.f,DY=Small?316.f:640.f;
        if(!Painted)Rect(720-DX*.5f,405-DY*.5f,DX,DY,RGB(0xeed7a9));
        Paint(Small?Art::Brief:Art::Charter,720-DX*.5f,405-DY*.5f,DX,DY);
    };
    const TCHAR* WeatherText=G.climate.forced<0?BBA_TEXT("자동","Auto"):G.climate.sky==2?BBA_TEXT("눈","Snow"):G.climate.sky==1?BBA_TEXT("소나기","Showers"):BBA_TEXT("맑음","Clear");
    if(R.Title&&!R.Help&&!R.Confirm&&!R.Paused){
        // A gradual shadow keeps the running portrait in frame on every aspect ratio.
        if(R.PortraitFade<1.f)
            HUD.DrawRect(C(.004f,.003f,.002f,1.f-FMath::SmoothStep(0.f,1.f,R.PortraitFade)),0,0,W,H);
        Wash(false,178+Y0/S,.72f);
        const float FadeEnd=FMath::Min(W,X0+964*S);
        for(int I=0;I<160;++I){
            const float L=FMath::FloorToFloat(FadeEnd*I/160.f);
            const float Next=FMath::FloorToFloat(FadeEnd*(I+1)/160.f);
            const float T=FMath::Clamp(((L-X0)/S-105)/858.f,0.f,1.f);
            HUD.DrawRect(C(.004f,.003f,.002f,.935f*(1.f-T*T*(3.f-2.f*T))),L,0,Next-L,H);
        }
        const C GoldLeaf=RGB(0xecca8e),Smoke=RGB(0xd3c7b1);
        const float Mid=340.f;
        auto Rule=[&](float Y,float Span,float CenterGap){
            for(int I=0;I<42;I++){
                const float A=(Span-CenterGap)/42.f;
                const float Opacity=.78f*(1-I/42.f);
                for(float D:{1.f,-1.f})Rect(Mid+(D>0?CenterGap+I*A:-CenterGap-(I+1)*A),Y,A+.1f,1.25f,GoldLeaf.CopyWithNewOpacity(Opacity));
            }
        };
        Rule(131,171,45);
        // Laurel relief, lit from above. No instructional overlays on the front cover.
        for(float D:{1.f,-1.f}){
            for(int I=0;I<12;I++){
                const float U=.06f+I*.163f;
                float X=Mid+D*32*sinf(U),Y=100+33*cosf(U);
                auto Stroke=[&](float DX,float DY,float Width,C Color){
                    HUD.DrawLine(X0+X*S,Y0+Y*S,X0+(X+D*DX)*S,Y0+(Y+DY)*S,Color,Width*S);
                };
                Stroke(6*cosf(U),-6*sinf(U),1.45f,GoldLeaf);
                Stroke(10*cosf(U)+5*sinf(U),-10*sinf(U)+5*cosf(U),3.1f,GoldLeaf);
                Stroke(8*cosf(U)-4*sinf(U),-8*sinf(U)-4*cosf(U),2.6f,Gilt);
            }
        }
        Paint(Art::Pin,329,95,22,22);
        Lit(TEXT("BBAEBIUS"),Mid,210,60,GoldLeaf,484);
        Lit(BBA_TEXT("배 비 우 스 의    콜 로 세 움","THE COLOSSEUM"),Mid,278,18,Ivory,380);
        Rule(334,241,R.StartMenu.choosing?82.f:0.f);
        using Start=Folio::StartBook;
        const auto& Book=R.StartMenu;
        const TCHAR* Names[]={BBA_TEXT("게임 시작","Play"),BBA_TEXT("이어하기","Continue"),BBA_TEXT("스토리","Story"),BBA_TEXT("멀티플레이","Multiplayer"),BBA_TEXT("훈련장","Training"),
            BBA_TEXT("무한 도전","Endless"),BBA_TEXT("고전 결투","Classic duel"),BBA_TEXT("돌아가기","Back"),BBA_TEXT("수동 저장","Manual save"),BBA_TEXT("자동 저장","Autosave"),BBA_TEXT("쉬움","Easy"),BBA_TEXT("중간","Normal"),BBA_TEXT("어려움","Hard")};
        if(Book.choosing){
            Lit(BBA_TEXT("스토리 난이도","Story difficulty"),Mid,334,17,GoldLeaf,370);
            const auto Pick=Book.over==Start::Nothing?Book.row(Book.selected):Book.over;
            const TCHAR* Hint=Pick==Start::Easy?BBA_TEXT("상대가 천천히 공격하고 빈틈을 오래 보입니다.","Foes attack slowly and leave longer openings."):
                Pick==Start::Hard?BBA_TEXT("옆으로 파고들어 박자를 바꾸며 연달아 칩니다.","Foes flank you, vary their timing and chain strikes."):
                Pick==Start::Normal?BBA_TEXT("상대가 거리를 재며 반격할 때를 노립니다.","Foes judge the distance and wait to counter."):TEXT("");
            Lit(Hint,Mid,588,16,Smoke,465);
        }
        for(int I=0;I<Book.count(R.CanContinue);++I){
            const auto Entry=Book.row(I);
            const auto A=Start::area(Entry);
            const bool Hot=Book.over==Entry||(Book.over==Start::Nothing&&I==Book.selected&&!R.OverSettings&&R.Hover!=Link::Exit);
            const bool Minor=Entry>=Start::Infinite&&Entry<=Start::Back;
            if(Hot){
                const float Offset=Minor?74:114;
                if(!Minor)Rule(A.y,176,103);
                Paint(Art::Pin,A.x-Offset-8,A.y-8,16,16);
                Paint(Art::Pin,A.x+Offset-8,A.y-8,16,16);
            }
            if(Book.loading&&Entry!=Start::Back)Lit(R.Journal.Label(Entry==Start::Manual?0:1),A.x,A.y+34,16,Smoke,430);
            Lit(Names[Entry],A.x,A.y-1,Minor?17:Hot?25:22,Hot?Gold:Smoke,Minor?122:192);
        }
        if(!Book.loading&&!Book.open&&!Book.choosing&&R.CanContinue)Lit(R.SaveLabel,Mid,563,15,Smoke,430);
        Lit(BBA_TEXT("환경 설정","Settings"),R.TitleSettings.x,R.TitleSettings.y,16,R.OverSettings?Gold:Smoke);
        if(G.veteran&&!Book.choosing)Lit(BBA_TEXT("상급","High"),Mid,331,14,GoldLeaf);
        Lit(BBA_TEXT("종료","Quit"),Folio::Exit.x,Folio::Exit.y,16,R.Hover==Link::Exit?Gold:Smoke);
#if ARENA_DLSS
        if(R.Clock<3.f)Lit(TEXT("NVIDIA RTX™    ·    NVIDIA DLSS Super Resolution"),1382,760,12,
            Smoke.CopyWithNewOpacity(FMath::Clamp((3.f-R.Clock)*1.5f,0.f,1.f)),500,1);
#endif
        if(R.Story.stage==Stage::LeaveTitle)HUD.DrawRect(C(0,0,0,R.Story.darkness()),0,0,W,H);
    }
    if(R.Paused||R.Help||R.Confirm){
        using View=FArenaPanel::View;
        using Task=FArenaPanel::Task;
        auto& Panel=R.Panel;
        const auto Page=Panel.Current(R.Paused,R.Help,R.Confirm);
        Panel.Begin(Page);
        const C Brass=RGB(0xd5ad6d),Milk=RGB(0xfff3dc),Dim=RGB(0xc9bcaa);
        // Hold the shot on the right. Fade in physical pixels so a wide or
        // narrow viewport never exposes the end of the menu background.
        const bool Full=Page==View::Guide;
        HUD.DrawRect(RGB(0x090709,Full?.82f:.27f),0,0,W,H);
        const float ShadedWidth=Page==View::Options?674.f:Page==View::Leaving?520.f:353.f;
        const float Reach=FMath::Min(W,X0+(ShadedWidth+508.f)*S);
        for(int I=0;I<152;++I){
            const float L=floorf(Reach*I/152.f),End=floorf(Reach*(I+1)/152.f);
            const float U=FMath::Clamp(((L-X0)/S-ShadedWidth+150.f)/658.f,0.f,1.f);
            const float A=(Full?.36f:.94f)*(1.f-U*U*(3.f-2.f*U));
            HUD.DrawRect(RGB(0x100e0d,A),L,0,End-L,H);
        }
        Wash(true,138+Y0/S,.55f);Wash(false,165+Y0/S,.71f);
        auto Rule=[&](float X,float Y,float Width,float Alpha=.48f){
            Rect(X,Y,Width,FMath::Max(.9f,1.f/S),Brass.CopyWithNewOpacity(Alpha));
        };
        auto Arrow=[&](float X,float Y,float D,C Col){
            for(float K:{-1.f,1.f})
                HUD.DrawLine(X0+(X-D*5.f)*S,Y0+(Y+K*6.f)*S,X0+(X+D*1.f)*S,Y0+Y*S,Col,1.4f*S);
        };
        auto ChoiceMark=[&](float X,float Y){
            if(Painted)Paint(Art::Pin,X-10,Y-10,20,20);
            else {Arrow(X-5,Y,-1,Gold);Arrow(X+5,Y,1,Gold);}
        };
        auto Head=[&](const FString& Small,const FString& Big,float X,float Y,float Width){
            Rule(X,Y,32,.88f);
            Lit(Small,X+48,Y,14,Brass,Width-48,-1);
            Lit(Big,X-2,Y+61,38,Milk,Width,-1);
            Rule(X,Y+114,Width);
        };
        auto Choice=[&](Task Id,const TCHAR* Label,float X,float Y,float Width,float Font=20.f){
            const bool Focus=Panel.Add(Id,{X+Width*.5f,Y,Width,54.f});
            if(Focus){
                for(int I=0;I<96;++I){
                    const float A=1.f-I/96.f;
                    const float L=roundf(X0+(X+I*Width/96.f)*S);
                    const float End=roundf(X0+(X+(I+1)*Width/96.f)*S);
                    HUD.DrawRect(RGB(0x843624,.52f*A*A),L,Y0+(Y-24)*S,End-L,48*S);
                }
                Rect(X,Y-24,2,48,Brass);
                ChoiceMark(X+27,Y);
            }
            Lit(Label,X+51,Y,Font,Focus?Gold:Dim,Width-56,-1);
        };
        if(Page==View::Root){
            const FString Context=R.Arrival.active()?(R.Arrival.court()?BBA_TEXT("서 막    ·    왕과의 계약","Prologue    ·    The King's Contract"):BBA_TEXT("서 막    ·    콜로세움","Prologue    ·    The Colosseum")):
                R.InArmory()?BBA_TEXT("대 장 간","The forge"):
                G.series==Sand::Series::Story?BBA_FORMAT("스 토 리    ·    %d – %d    ·    %s","Story    ·    %d – %d    ·    %s",G.card.stage,G.card.bout,R.Journal.Difficulty(G.difficulty)):
                BBA_FORMAT("%s    ·    %d전","%s    ·    Bout %d",G.series==Sand::Series::Infinite?BBA_TEXT("무 한","Endless"):BBA_TEXT("고 전","Classic"),G.level);
            Head(Context,BBA_TEXT("일시 정지","Paused"),115,155,354);
            Choice(Task::Resume,BBA_TEXT("계속하기","Resume"),115,332,350);
            Choice(Task::Options,BBA_TEXT("환경 설정","Settings"),115,402,350);
            Choice(Task::Guide,BBA_TEXT("조작법","Controls"),115,472,350);
            if(R.Recordable())Choice(Task::SaveRun,BBA_TEXT("진행 저장      F9","Save game      F9"),115,542,350,19);
            Rule(115,591,304,.29f);
            Choice(Task::Leave,BBA_TEXT("첫 화면으로","Main menu"),115,632,350,18);
            Lit(BBA_TEXT("Esc    계속하기","Esc    Resume"),116,722,13,Dim,290,-1);
        }else if(Page==View::Options){
            Head(R.Title?BBA_TEXT("콜 로 세 움","COLOSSEUM"):BBA_TEXT("일 시 정 지","PAUSED"),BBA_TEXT("환경 설정","Settings"),110,68,548);
            const TCHAR* Names[]={BBA_TEXT("그래픽","Graphics"),BBA_TEXT("조작","Controls"),BBA_TEXT("소리","Audio")};
            for(int I=0;I<3;++I){
                Panel.Tabs[I]={177.f+I*181.f,214.f,129.f,45.f};
                const auto& A=Panel.Tabs[I];
                const bool Selected=Panel.Tab==I;
                Lit(Names[I],A.x,A.y-1,17,Selected?Gold:Dim);
                if(Selected)Rect(A.x-45,A.y+22,90,2,Brass);
            }
            Lit(TEXT("Tab"),651,212,13,Dim,58,1);
            Rule(110,236,548,.22f);
            auto Option=[&](Task Id,const TCHAR* Label,const FString& Value,float Y){
                const bool Hot=Panel.Add(Id,{384.f,Y,548.f,49.f},432.f);
                if(Hot){
                    Rect(110,Y-23,548,46,RGB(0x643523,.47f));
                    Rect(110,Y-23,2,46,Brass);
                }
                Lit(Label,132,Y,16,Hot?Gold:Dim,194,-1);
                const C Col=Hot?Gold:Milk;
                Arrow(403,Y,-1,Hot?Gold:Brass);
                Lit(Value,520,Y,16,Col,199);
                Arrow(637,Y,1,Hot?Gold:Brass);
            };
            auto Slider=[&](Task Id,const TCHAR* Label,float Y){
                using T=Sand::CameraTuning;
                const auto Field=Panel.Channel(Id);
                const bool Hot=Panel.Add(Id,{384.f,Y,548.f,49.f});
                const bool Typing=Hot&&Panel.Edit.active;
                if(Hot){
                    Rect(110,Y-23,548,46,RGB(0x633220,.42f));
                    Rect(110,Y-23,2,46,Brass);
                }
                const float Left=Panel.TrackStart,Right=Panel.TrackEnd;
                const float Pos=Left+(Right-Left)*R.Tune.fraction(Field);
                Lit(Label,132,Y,16,Hot?Gold:Dim,173,-1);
                Rect(Left,Y-1,Right-Left,2,RGB(0x665645));
                Rect(Left,Y-1,Pos-Left,2,Hot?Gold:Brass);
                Rect(Pos-2,Y-8,4,16,Hot?Milk:Brass);
                if(Hot||Typing)Rect(Panel.NumberStart,Y-16,82,32,RGB(Typing?0x563421:0x180f0b,.89f));
                const int Value=R.Tune.read(Field);
                const FString ValueText=Typing?FString(ANSI_TO_TCHAR(Panel.Edit.text)):
                    T::decimal(Field)?FString::Printf(TEXT("%d.%02d"),Value/100,Value%100):
                    FString::Printf(TEXT("%d%%"),Value);
                if(Typing&&Panel.Edit.selected)Rect(579,Y-14,64,28,RGB(0xb28742,.55f));
                Lit(ValueText+(Typing&&!Panel.Edit.selected?TEXT("|"):TEXT("")),611,Y,16,Hot?Milk:Dim,77);
                if(Typing)Rect(570,Y+15,82,1,Panel.Edit.invalid?RGB(0xf48465):Gold);
            };
            auto Toggle=[&](Task Id,const TCHAR* Label,bool On,float Y){
                Option(Id,Label,On?BBA_TEXT("켬","On"):BBA_TEXT("끔","Off"),Y);
            };
            FString Hint;
            if(Panel.Tab==0){
                const int Cap=R.Graphics.LimitFPS();
                const TCHAR* Methods[]={TEXT("TSR"),TEXT("DLAA"),BBA_TEXT("DLSS 품질","DLSS Quality"),BBA_TEXT("DLSS 균형","DLSS Balanced"),BBA_TEXT("TSR 원본","Native TSR")};
                const bool Low=R.Graphics.IsLite();
                const FString Method=Low?FString::Printf(TEXT("%s%d × %d"),
                    R.Graphics.AutoScale()?BBA_TEXT("자동  ","Auto  "):TEXT(""),
                    FMath::RoundToInt(R.Graphics.Size.X*R.Video.Percent*.01f),
                    FMath::RoundToInt(R.Graphics.Size.Y*R.Video.Percent*.01f)):FString(Methods[R.Graphics.Requested]);
                Option(Task::Quality,BBA_TEXT("그래픽 품질","Graphics quality"),FArenaGraphics::Name(R.Graphics.Preset),282);
                Option(Task::Scale,Low?BBA_TEXT("내부 해상도","Render scale"):BBA_TEXT("업스케일링","Upscaling"),Method,336);
                Option(Task::Cap,BBA_TEXT("프레임 제한","Frame limit"),Cap?FString::Printf(TEXT("%d FPS"),Cap):FString(BBA_TEXT("제한 없음","Unlimited")),390);
                Toggle(Task::Sync,BBA_TEXT("수직 동기화","VSync"),R.Graphics.VSync,444);
                Toggle(Task::Metrics,BBA_TEXT("성능 정보","Performance stats"),R.ShowDebug,498);
                Option(Task::Sky,BBA_TEXT("날씨","Weather"),WeatherText,552);
                if(Low&&Panel.Focus==Task::Scale)Hint=BBA_TEXT("자동은 전투 중 프레임이 낮아지면 해상도를 조절합니다.","Auto lowers render scale when the frame rate drops in combat.");
                else if(Low)Hint=BBA_FORMAT("출력 %d × %d     ·     FXAA     ·     F5로 해상도 변경","Output %d × %d     ·     FXAA     ·     F5   Resolution",R.Graphics.Size.X,R.Graphics.Size.Y);
                else Hint=FString::Printf(TEXT("%d × %d     ·     %s   %.1f%%"),R.Graphics.Size.X,R.Graphics.Size.Y,*R.Video.Label,R.Video.Percent);
            }else if(Panel.Tab==1){
                Slider(Task::AimX,BBA_TEXT("수평 감도","Horizontal sensitivity"),282);
                Slider(Task::AimY,BBA_TEXT("수직 감도","Vertical sensitivity"),336);
                Toggle(Task::Link,BBA_TEXT("감도 연동","Link sensitivity"),R.Tune.linked,390);
                Slider(Task::Tracking,BBA_TEXT("휠 방향 감도","Strike sensitivity"),444);
                Toggle(Task::FlipX,BBA_TEXT("좌우 반전","Invert horizontal"),R.Tune.flipX,498);
                Toggle(Task::FlipY,BBA_TEXT("상하 반전","Invert vertical"),R.Tune.flipY,552);
                if(Panel.Focus==Task::Tracking)Hint=BBA_TEXT("휠 버튼을 누른 채 공격 방향을 바꾸는 감도를 조절합니다.","Adjust direction control while holding the middle mouse button.");
                else if(Panel.Focus==Task::Link)Hint=BBA_TEXT("연동을 켜면 수평 감도를 두 축에 적용합니다.","Use horizontal sensitivity for both axes.");
                else Hint=BBA_TEXT("막대를 끌거나 숫자를 선택해 직접 입력하세요.","Drag the slider or click the value to edit it.");
            }else{
                Slider(Task::Master,BBA_TEXT("전체 음량","Master volume"),282);
                Slider(Task::Score,BBA_TEXT("음악","Music"),336);
                Slider(Task::Effects,BBA_TEXT("효과음","Effects"),390);
                Slider(Task::Movie,BBA_TEXT("서막 영상","Prologue"),444);
                Toggle(Task::Audio,BBA_TEXT("음소거","Mute"),R.Muted,498);
                Hint=R.Muted?BBA_TEXT("음소거를 해제하면 설정한 음량으로 재생됩니다.","Unmute to restore your volume settings."):
                    BBA_TEXT("나팔과 관중 소리는 효과음에 포함됩니다.","Effects include the horn and crowd.");
            }
            if(Panel.Edit.active){
                if(Panel.Edit.invalid)Hint=Sand::CameraTuning::decimal(Panel.Edit.key)?BBA_TEXT("0.01부터 10.00까지 입력하세요.","Enter a value from 0.01 to 10.00."):
                    Panel.Edit.key==Sand::CameraTuning::Value::Tracking?BBA_TEXT("1부터 100까지 입력하세요.","Enter a value from 1 to 100."):BBA_TEXT("0부터 100까지 입력하세요.","Enter a value from 0 to 100.");
                else Hint=BBA_TEXT("Enter   적용             Esc   취소","Enter   Apply             Esc   Cancel");
            }
            Rule(110,608,548);
            Lit(Hint,113,639,14,Panel.Edit.invalid?RGB(0xff9e81):Brass,545,-1);
            Choice(Task::Return,BBA_TEXT("Esc    돌아가기","Esc    Back"),110,712,254,16);
            if(Panel.Tab&&!Panel.Edit.active)Choice(Task::Defaults,BBA_TEXT("R    기본값 복원","R    Reset defaults"),420,712,238,16);
        }else if(Page==View::Leaving){
            Head(R.Title?TEXT("B B A E B I U S"):BBA_TEXT("일 시 정 지","PAUSED"),R.Title?BBA_TEXT("게임을 종료할까요?","Quit the game?"):BBA_TEXT("첫 화면으로 돌아갈까요?","Return to the main menu?"),116,203,538);
            if(!R.Title)Lit(BBA_TEXT("마지막 저장 이후의 진행은 사라집니다.","Progress since your last save will be lost."),116,362,17,Dim,535,-1);
            Choice(Task::Return,BBA_TEXT("취소","Cancel"),116,432,350);
            Choice(Task::Accept,R.Title?BBA_TEXT("게임 종료","Quit game"):BBA_TEXT("도전 종료","End run"),116,503,350);
        }else{
            Head(BBA_TEXT("콜 로 세 움","COLOSSEUM"),BBA_TEXT("조작법","Controls"),126,87,1170);
            auto Row=[&](float X,int I,const TCHAR* Key,const TCHAR* Label){
                const float Y=245+I*48;
                Lit(Key,X,Y,15,Gold,192,-1);
                Lit(Label,X+212,Y,16,Milk,305,-1);
            };
            const float A=128,B=753;
            Row(A,0,TEXT("W A S D"),BBA_TEXT("이동","Move"));
            Row(A,1,BBA_TEXT("마우스  /  휠","Mouse  /  Wheel"),BBA_TEXT("시점 회전  /  거리 조절","Look  /  Zoom"));
            Row(A,2,TEXT("V  /  Alt"),BBA_TEXT("시점 전환  /  둘러보기","Switch view  /  Free look"));
            Row(A,3,BBA_TEXT("휠 클릭","Middle click"),BBA_TEXT("상대 쪽 바라보기","Face opponent"));
            Row(A,4,TEXT("Shift  /  Ctrl"),BBA_TEXT("회피  /  걷기 · 달리다 Ctrl로 슬라이딩","Dodge  /  Walk or slide"));
            Row(A,5,BBA_TEXT("C 유지  /  Space","Hold C  /  Space"),BBA_TEXT("앉기  /  점프","Crouch  /  Jump"));
            Row(A,6,TEXT("H  /  G"),BBA_TEXT("승하마  /  단체전 상대 전환","Ride  /  Switch target"));
            Row(B,0,BBA_TEXT("좌클릭  /  J","LMB  /  J"),G.a.intactPole()?BBA_TEXT("찌르기  ·  근접 시 자루치기","Thrust  ·  Haft strike up close"):G.purse.mace?BBA_TEXT("휘두르기","Swing"):BBA_TEXT("베기","Slash"));
            Row(B,1,BBA_TEXT("우클릭  /  K","RMB  /  K"),G.a.intactPole()?BBA_TEXT("창 휘두르기","Spear sweep"):G.purse.mace?BBA_TEXT("강타","Smash"):BBA_TEXT("찌르기","Thrust"));
            Row(B,2,BBA_TEXT("공격 길게 누르기","Hold attack"),BBA_TEXT("힘 모으기  ·  방향 바꾸기","Charge  ·  Change direction"));
            Row(B,3,TEXT("F"),BBA_TEXT("방어  ·  타격 직전 받아치기","Guard  ·  Parry on impact"));
            Row(B,4,TEXT("E"),BBA_TEXT("방패 밀기  /  상점 상호작용","Shield bash  /  Trade"));
            Row(B,5,TEXT("X"),BBA_TEXT("둔기 쥔 손 바꾸기","Switch mace hand"));
            Row(B,6,BBA_TEXT("Tab  /  Esc 또는 P","Tab  /  Esc or P"),BBA_TEXT("전투 정보  /  일시 정지","Fight details  /  Pause"));
            Rule(126,567,1170);
            Lit(BBA_TEXT("1인칭은 마우스로, 3인칭은 휠 버튼을 누른 채 베기 방향을 정합니다.","Aim with the mouse in first person. In third person, hold the middle button to aim."),128,590,16,Milk,1150,-1);
            Lit(BBA_TEXT("휘두른 직후 반대로 끌면 검은 되베고, 둔기는 반대 손에 넘겨 칩니다.","Drag back after a swing to reverse your cut or pass a mace to your other hand."),128,618,16,Milk,1150,-1);
            Choice(Task::Return,BBA_TEXT("돌아가기","Back"),126,666,285,17);
            Lit(TEXT("War Horse  /  vinish.dev  ·  CC BY 4.0  ·  Adapted coat, mane and riding"),1295,705,12,Dim,805,1);
#if ARENA_DLSS
            Lit(TEXT("NVIDIA RTX™    ·    NVIDIA DLSS Super Resolution"),1295,735,12,Dim,805,1);
#endif
        }
        return;
    }
    if(!R.Title&&G.phase==Sand::Defeat){
        // Stay in the arena. The left edge is burnt down to umber and
        // falls away before the victor's silhouette. Use absolute pixel
        // boundaries here so fractional HUD scales never leave seams.
        const auto Ease=Sand::DefeatScene::fade;
        const float T=FMath::Max(0.f,G.wait-FMath::Max(.85f,R.Loss.owns(G)?R.Loss.span:0.f));
        const float EdgeX=X0+S*887;
        const float ShadeStart=FMath::Max(0.f,X0+S*48);
        if(ShadeStart>0)HUD.DrawRect(RGB(0x100a08,.97f),0,0,roundf(ShadeStart),H);
        for(int I=0;I<112;++I){
            const float L=roundf(FMath::Lerp(ShadeStart,EdgeX,I/112.f));
            const float Right=roundf(FMath::Lerp(ShadeStart,EdgeX,(I+1)/112.f));
            const float Shade=.97f-.1f*Ease(I+.5f,0,50)-.87f*Ease(I+.5f,39,112);
            if(Right>L&&Shade>0)HUD.DrawRect(RGB(0x100a08,Shade),L,0,Right-L,H);
        }
        Wash(false,290,.63f);
        const C Chalk=RGB(0xf4e9d1),Dim=RGB(0xc2b39a),Bronze=RGB(0xe8bd7c);
        auto Rule=[&](float Y,float A){
            for(int I=0;I<20;++I)
                Rect(99+24*I,Y,24,1,RGB(0xc7a266,A*(1-Ease(I,11,20))));
        };
        const int AlignLeft=-1;
        const bool Story=G.series==Sand::Series::Story;
        const TCHAR* Mode=Story?BBA_TEXT("스토리","Story"):G.series==Sand::Series::Infinite?BBA_TEXT("무한 도전","Endless"):BBA_TEXT("고전","Classic");
        const FString Battle=BBA_FORMAT("%s     /     제%d전","%s     /     Bout %d",Mode,G.level);
        const float Rise=14.f*(1-Ease(T,0,.56f));
        Lit(Battle,101,125+Rise,17,Bronze,468,AlignLeft);
        Lit(BBA_TEXT("패배","Defeat"),92,222+Rise,80,Chalk,406,AlignLeft);
        // A single tapered cut below the title.
        for(int I=0;I<31;++I){
            const float Q=I/31.f;
            Rect(102+I*10,301-3*Q,10,1+4*(1-Q),RGB(I<7?0xbc3923:0x912316,1-Q*Q));
        }
        const auto Ending=G.a.trauma.ending;
        const auto& Strike=R.Loss.last;
        const bool Witnessed=R.Loss.owns(G)&&Strike.swing&&Strike.touch==G.a.touchSerial;
        const TCHAR* Cause=Ending==Sand::Condition::Immediate?BBA_TEXT("치명상","Fatal wound"):
            Ending==Sand::Condition::Delayed?BBA_TEXT("출혈","Blood loss"):BBA_TEXT("전투 불능","Incapacitated");
        FString Last(Cause);
        if(Witnessed){
            const auto& Hit=G.a.touch(Strike.touch);
            const TCHAR* Where=Sand::Language::authored(Sand::DefeatScene::region(Hit));
            const TCHAR* How=Sand::Language::authored(Sand::DefeatScene::blow(Strike.move));
            Last=FString::Printf(TEXT("%s %s   ·   %s"),Where,How,Cause);
        }
        const FString Opponent=G.card.teams()?FString(BBA_TEXT("단체전","Team battle")):
            FString(Sand::BossEntrance::school(G.b.school));
        Lit(Opponent,99,353,24,Chalk,456,AlignLeft);
        Lit(Last,101,397,18,Dim,476,AlignLeft);
        Rule(441,.56f);
        const auto Stat=[&](float X,const TCHAR* Label,const FString& Value,float Limit){
            Lit(Label,X,474,15,Dim,Limit,AlignLeft);
            Lit(Value,X,516,24,Chalk,Limit,AlignLeft);
        };
        const int Seconds=int(G.elapsed);
        Stat(101,BBA_TEXT("연승","Win streak"),FString::Printf(TEXT("%llu"),G.totalWins()),100);
        Stat(217,BBA_TEXT("전투 시간","Time"),FString::Printf(TEXT("%02d:%02d"),Seconds/60,Seconds%60),122);
        Stat(369,BBA_TEXT("명중","Hits"),FString::FromInt(G.hits),86);
        Stat(481,BBA_TEXT("받아치기","Riposte"),FString::FromInt(G.parries),102);
        auto Command=[&](Folio::Area Hit,Link Action,const TCHAR* Key,const TCHAR* Label){
            const float Left=Hit.x-Hit.w*.5f;
            const bool Hot=R.Hover==Action,Main=Action==Link::Again;
            if(Hot||Main){
                for(int I=0;I<24;++I){
                    const float Opacity=(Hot?.99f:.77f)*(1-Ease(float(I),12,24));
                    Rect(Left+I*Hit.w/24,Hit.y-27,Hit.w/24,54,RGB(Hot?0x9f3021:0x721811,Opacity));
                }
                Rect(Left,Hit.y-27,2.5f,54,Hot?Ivory:Gilt);
            }
            Lit(Key,Left+28,Hit.y-1,18,Hot?Ivory:Bronze);
            Lit(Label,Left+59,Hit.y-1,18,Hot?C::White:Chalk,Hit.w-71,AlignLeft);
        };
        Command(Folio::NewGame,Link::Again,TEXT("R"),BBA_TEXT("처음부터 다시","New run"));
        Command(Folio::DefeatHome,Link::Home,TEXT("T"),BBA_TEXT("시작 화면","Main menu"));
        Lit(BBA_TEXT("다시 시작하면 금화와 장비가 초기화됩니다.","Starting over resets your gold and gear."),101,694,15,Dim,518,AlignLeft);
        const float Veil=1-Ease(T,0,.38f);
        if(Veil>0)HUD.DrawRect(C(0,0,0,Veil),0,0,W,H);
        return;
    }
    if(!R.Title&&G.phase==Sand::Champion){
        const auto Ending=G.b.trauma.ending;
        Sheet();
        Paint(Art::Eagle,667,142,106,113);
        Paint(Art::Twig,454,191,180,49);
        Paint(Art::Twig,986,191,-180,49);
        Inscribe(BBA_TEXT("콜로세움의 챔피언","Champion of the Colosseum"),720,293,32,Rubric,702);
        const FString Cause=Ending==Sand::Condition::Immediate?BBA_TEXT("치명타","Killing blow"):Ending==Sand::Condition::Delayed?
            BBA_TEXT("출혈로 쓰러짐","Bled out"):BBA_TEXT("전투 불능","Incapacitated");
        Inscribe(Cause,720,338,17,Brown,650);
        Paint(Art::Divider,401,359,638,33);
        const auto Stat=[&](float X,const TCHAR* Label,const FString& Value){
            Inscribe(Label,X,415,15,Brown,158);
            Inscribe(Value,X,452,19,Ink,164);
        };
        Stat(449,BBA_TEXT("연승","Win streak"),FString::Printf(TEXT("%llu"),G.totalWins()));
        Stat(629,BBA_TEXT("전투 시간","Time"),BBA_FORMAT("%02d분 %02d초","%02d min %02d s",int(G.elapsed)/60,int(G.elapsed)%60));
        Stat(811,BBA_TEXT("명중","Hits"),FString::FromInt(G.hits));
        Stat(991,BBA_TEXT("받아치기","Riposte"),FString::FromInt(G.parries));
        for(float X : {539.f,720.f,901.f})Paint(Art::Pin,X-8,424,16,16);
        Inscribe(BBA_FORMAT("우승 상금  +%d 금화    ·    무한 도전으로 잔액과 장비를 이어갑니다","Prize  +%d gold    ·    Keep your gold and gear in Endless",G.purse.earned),
                 720,508,16,Rubric,720);
        Button(Folio::Endless,Link::Resume,BBA_TEXT("Enter    상점과 무한 도전","Enter    Shop and enter Endless"));
        Button(Folio::Restart,Link::Again,BBA_TEXT("R    새 도전","R    New run"));
        Inscribe(BBA_TEXT("새 도전을 시작하면 금화와 장비가 초기화됩니다","A new run resets your gold and gear"),720,633,14,Brown,677);
    }
}
} // namespace Illumination
