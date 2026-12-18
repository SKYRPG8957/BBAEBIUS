// The two parchment layouts and heraldic marks share one padded sRGB texture.
namespace Illumination
{
struct Stamp { int32 X,Y,W,H; };
#include "Pigments.inl"
}

void AArenaHUD::DrawHUD()
{
    Super::DrawHUD();
    if(!Canvas||!Runtime)return;
    auto& R=*Runtime;
#if !UE_BUILD_SHIPPING
    if(R.Tour)return;
#endif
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
    const C Ink=RGB(0x321e14),Brown=RGB(0x573622),Rubric=RGB(0x882318),Azure=RGB(0x223d55);
    const C Ivory=RGB(0xffefd0),Gold=RGB(0xf7d38e),Soft=RGB(0xe0cfaf),Gilt=RGB(0xc08b39);
    const C Dark=RGB(0x110d0a,.85f);
    const bool Painted=Pigments&&Pigments->GetResource();
    const float AW=Painted?float(Pigments->GetSizeX()):1.f,AH=Painted?float(Pigments->GetSizeY()):1.f;
    auto Rect=[&](float X,float Y,float DX,float DY,C Col){
        DrawRect(Col,X0+X*S,Y0+Y*S,DX*S,DY*S);
    };
    // Negative dimensions mirror heraldry and the opposing gauges.
    auto Paint=[&](const Art::Stamp& A,float X,float Y,float DX,float DY,C Tint=C::White){
        if(!Painted||DX==0||DY==0)return;
        float U=A.X,V=A.Y,DU=A.W,DV=A.H;
        if(DX<0){X+=DX;DX=-DX;U+=DU;DU=-DU;}
        if(DY<0){Y+=DY;DY=-DY;V+=DV;DV=-DV;}
        DrawTexture(Pigments,X0+X*S,Y0+Y*S,DX*S,DY*S,U/AW,V/AH,DU/AW,DV/AH,Tint,BLEND_Translucent);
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
        Item.Font=BookCanvasFont;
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
        DrawRect(C(.006f,.003f,.002f,.69f),0,0,W,H);
        const float DX=Small?736.f:988.f,DY=Small?316.f:640.f;
        if(!Painted)Rect(720-DX*.5f,405-DY*.5f,DX,DY,RGB(0xeed7a9));
        Paint(Small?Art::Brief:Art::Charter,720-DX*.5f,405-DY*.5f,DX,DY);
    };
    auto HoverInk=[&](Link Key){return R.Hover==Key?Rubric:Ink;};
    auto Hint=[&](Link Key,Folio::Area A,const FString& Label,float Size){
        Inscribe(Label,A.x,A.y,Size,HoverInk(Key),A.w-4);
        if(R.Hover==Key)Rect(A.x-A.w*.42f,A.y+Size*1.12f,A.w*.84f,1.3f,Rubric);
    };
    const TCHAR* Names[]={TEXT("마르쿠스 아틸리우스"),TEXT("켈라두스"),TEXT("우르비쿠스"),TEXT("힐라루스"),TEXT("플람마")};
    const TCHAR* Zones[]={TEXT("가슴"),TEXT("방패 팔"),TEXT("다리"),TEXT("머리")};
    const TCHAR* WeatherText=G.climate.forced<0?TEXT("자동"):G.climate.sky==2?TEXT("눈"):G.climate.sky==1?TEXT("소나기"):TEXT("맑음");
    const TCHAR* SoundText=R.Muted?TEXT("소리 끔"):TEXT("소리 켬");
    if(R.Story.stage==Stage::Playing||R.Story.stage==Stage::FadeOut){
        DrawRect(C::Black,0,0,W,H);
        if(StoryTexture&&R.Story.position>0.)
            DrawTexture(StoryTexture,X0,Y0,1440*S,810*S,0,0,1,1,C::White,BLEND_Opaque);
        if(R.Story.position>.5&&R.Story.position<4.5){
            Paint(Art::Pin,1211,763,22,22);
            Lit(TEXT("Enter   건너뛰기"),1314,774,13,Ivory);
        }
        DrawRect(C(0,0,0,R.Story.darkness()),0,0,W,H);
        return;
    }
    if(R.Story.stage==Stage::EnterArena){
        DrawRect(C::Black,0,0,W,H*.087f);
        DrawRect(C::Black,0,H*.913f,W,H*.087f);
        DrawRect(C(0,0,0,R.Story.darkness()),0,0,W,H);
        return;
    }
    if(!R.Title&&!R.Paused&&(R.Entrance>0||(G.phase!=Sand::Fight&&G.wait<.85f))){
        float Amount=Sand::cap((R.Entrance>0?R.Entrance:.85f-G.wait)*4);
        DrawRect(C::Black,0,0,W,H*.087f*Amount);
        DrawRect(C::Black,0,H*(1-.087f*Amount),W,H*.087f*Amount);
        if(R.Entrance>0){
            Wash(false,135+Y0/S,.84f);
            Lit(FString::Printf(TEXT("제 %d 결투     ·     %s"),G.level,Names[G.style()]),720,763,18,Ivory,540);
            Paint(Art::Pin,477,751,24,24);
            Paint(Art::Pin,939,751,24,24);
            Lit(TEXT("Enter   건너뛰기"),1309,767,13,Soft);
        }
        return;
    }
    if(R.Title){
        // Cover the left edge on very wide viewports, but keep the portrait live.
        if(X0>0)DrawRect(Dark,0,0,X0+10*S,H);
        if(Y0>0){DrawRect(Dark,0,0,W,Y0);DrawRect(Dark,0,H-Y0,W,Y0);}
        Wash(false,152+Y0/S,.68f);
        Paint(Art::Binding,0,0,850,810);
        if(Painted)Paint(Art::Leaf,0,0,704,810);
        else{
            Rect(5,0,665,810,RGB(0xeed7a9));
            Inscribe(TEXT("Bbaebius"),340,193,62,Ink);
        }
        Inscribe(TEXT("배 민 우 의    콜 로 세 움"),340,290,21,Rubric,461);
        Inscribe(G.veteran?TEXT("같은 곳을 거듭 노리면 반격을 당한다."):TEXT("다섯 검투사를 꺾고 월계관을 차지하라."),340,364,15,Ink,470);
        using Story=Sand::Prologue;
        const float BX=Story::X+Story::W*.5f,BY=Story::Y+Story::H*.5f;
        const float Lift=R.OverStory?-2.f:0.f;
        Ribbon(Art::Start,BX,BY+Lift,460,83,R.OverStory);
        Lit(TEXT("스토리 시작"),BX-32,BY-2+Lift,22,Ivory);
        Lit(TEXT("Enter"),BX+100,BY-1+Lift,14,Gold);
        Hint(Link::Level,Folio::Level,G.veteran?TEXT("Tab    상급"):TEXT("Tab    일반"),15);
        Paint(Art::Pin,329,501,22,22);
        Inscribe(FString::Printf(TEXT("최고 기록   %02d 연승"),R.Best[G.veteran]),467,512,14,Brown,200);
        Hint(Link::Sound,Folio::Sound,FString::Printf(TEXT("M   %s"),SoundText),13);
        Inscribe(FString::Printf(TEXT("‹  감도 %d  ›"),R.Sens),340,728,13,Brown);
        Hint(Link::Help,Folio::Help,TEXT("F1   조작법"),13);
        Inscribe(FString::Printf(TEXT("F5   %s       ·       F6   날씨 %s"),*R.Video.Label,WeatherText),340,768,12,Brown,414);
        Paint(Art::Pin,1264,742,22,22);
        Lit(TEXT("Esc   종료"),1341,753,15,R.Hover==Link::Exit?C::White:Ivory);
        if(R.Story.stage==Stage::LeaveTitle)DrawRect(C(0,0,0,R.Story.darkness()),0,0,W,H);
    }

    else if(G.phase==Sand::Fight&&!R.Paused){
        // The fighting space, especially hands and weapon contact, stays clear.
        Wash(false,188+Y0/S,1.f);
        const float Bottom=780+Y0/S*.65f;
        const float Top=-Y0/S;
        const float Spread=FMath::Min(210.f,X0/S*.75f);
        Paint(Art::Standard,672,Top-3,96,99);
        const TCHAR* Numerals[]={TEXT("I"),TEXT("II"),TEXT("III"),TEXT("IV"),TEXT("V")};
        Lit(G.endless?TEXT("무한"):G.veteran?TEXT("상급"):TEXT("결투"),720,Top+19,12,Gold);
        Lit(G.endless?FString::FromInt(G.level):FString(Numerals[G.style()]),720,Top+47,20,Ivory,51);
        auto Bars=[&](const Sand::Fighter& F,bool Right){
            const float Sign=Right?-1.f:1.f;
            const float Edge=Right?1404+Spread:36-Spread;
            const float Origin=Edge+Sign*60;
            const float Y=Bottom-51;
            const float Life=Sand::cap(F.hp/F.maxHp);
            const float Meter=Sign*.93f;
            Paint(Art::Rail,Origin,Y,440*Meter,44);
            Paint(Art::Life,Origin+Meter*6,Y+4,411*Meter*Life,17);
            Paint(Art::Guard,Origin+Meter*6,Y+25,397*Meter*Sand::cap(F.guard*.01f),6);
            Paint(Art::Breath,Origin+Meter*6,Y+33,388*Meter*Sand::cap(F.breath*.01f),5);
            // Divisions are keyed to remaining quarters of the life bar.
            for(int32 I=1;I<=3;I++){
                const float D=Origin+(6+411*I*.25f)*Meter;
                Rect(D,Y+4,1,17,RGB(0x240a07,.6f));
                Rect(D,Y+3,1.6f,3.f,Gold);
            }
            const auto& Arms=Right?Art::Eagle:Art::Sheaf;
            const float X=Right?Edge-82:Edge;
            Paint(Arms,X-1,Y-29,84,91,C(0,0,0,.66f));
            Paint(Arms,X,Y-32,82,88);
            const float NameX=Edge+Sign*92;
            Lit(Right?Names[G.style()]:TEXT("배민우"),NameX,Y-22,17,Ivory,272,Right?1:-1);
            Lit(FString::Printf(TEXT("%d / %d"),FMath::CeilToInt(FMath::Max(0.f,F.hp)),FMath::CeilToInt(F.maxHp)),Edge+Sign*448,Y-21,13,Gold,91,Right?-1:1);
            TArray<FString,TInlineAllocator<12>> States;
            if(F.crawling())States.Add(TEXT("포복"));
            else if(F.trauma.falling())States.Add(TEXT("넘어짐"));
            else if(F.trauma.grip>.53f&&!F.severed)States.Add(TEXT("악력 저하"));
            else if(F.trauma.dizzy>.53f)States.Add(TEXT("휘청임"));
            else if(F.trauma.limp>.53f&&!F.prone())States.Add(TEXT("절뚝임"));
            if(F.bleed)States.Add(TEXT("출혈"));
            if(F.lung)States.Add(TEXT("호흡 곤란"));
            if(F.severed)States.Add(TEXT("방패 상실"));
            if(F.ankle)States.Add(TEXT("발목 손상"));
            if(F.legLost)States.Add(TEXT("균형 상실"));
            if(F.broken)States.Add(TEXT("가드 붕괴"));
            if(F.block)States.Add(TEXT("방어"));
            if(F.stun)States.Add(TEXT("기절"));
            if(F.warmth<99)States.Add(FString::Printf(TEXT("체온 %.0f%%"),F.warmth));
            for(int32 I=0;I<States.Num();I+=4){
                FString Row=States[I];
                for(int32 K=I+1;K<FMath::Min(I+4,States.Num());++K){Row+=TEXT("  ·  ");Row+=States[K];}
                Lit(Row,NameX,Y-53-24*(I/4),13,(F.bleed||F.broken)?RGB(0xffab83):Gold,400,Right?1:-1);
            }
        };
        Bars(G.a,false);Bars(G.b,true);
        const float Distance=G.distance();
        const Sand::V Bearing=(G.b.p-G.a.p).unit();
        const bool OffSide=!G.focused&&Sand::dot(G.forward(),Bearing)<.52f;
        FVector2D Screen;
        const bool Visible=PlayerOwner->ProjectWorldLocationToScreen(WorldPoint(G.b.p)+FVector(0,0,G.b.mounted?318:216),Screen);
        if(!OffSide&&Visible&&Screen.X>31*S&&Screen.X<W-31*S&&Screen.Y>48*S&&Screen.Y<H-105*S){
            const float X=(Screen.X-X0)/S,Y=(Screen.Y-Y0)/S;
            if(Distance>4){
                float Offset=Y;
                if(FMath::Abs(X-720)<84)Offset=FMath::Max(Y,Top+158);
                Paint(Art::Mark,X-14,Offset-35,28,36);
                Lit(FString::Printf(TEXT("%.0f m"),Distance),X,Offset-49,14,Ivory);
            }else if(G.focused&&Y>Top+110)Paint(Art::Pin,X-9,Y-16,18,18);
        }else if(OffSide||!Visible||Screen.X<0||Screen.X>W){
            const bool OnRight=Sand::dot(G.forward().right(),Bearing)>=0;
            const float X=OnRight?1385+Spread:55-Spread;
            Paint(Art::Mark,X-13,355,26,33);
            Lit(TEXT("F  주시"),X,405,14,Gold);
        }
        // A single timing cue sits below the line of attack, above the permanent gauges.
        const float Cue=Bottom-172;
        if(G.perfect>0){
            Ribbon(Art::Band,720,Cue,256,47);
            Lit(TEXT("받아치기 성공"),720,Cue-2,16,Gold);
        }else if(G.countered>0){
            Ribbon(Art::Band,720,Cue,348,48);
            Lit(TEXT("공격을 읽혔다   ·   Q  부위 변경"),720,Cue-2,14,Ivory,295);
        }else if(G.b.swing>.38f){
            const TCHAR* Moves[]={TEXT("베기"),TEXT("찌르기"),TEXT("휘두르기"),TEXT("강타"),TEXT("밀기"),TEXT("넘어뜨리기"),TEXT("그물")};
            const float Progress=Sand::cap(1.f-(G.b.swing-.38f)/FMath::Max(G.b.wind,.001f));
            Ribbon(Art::Signal,720,Cue,270,51,Progress>.78f);
            Lit(FString::Printf(TEXT("%s   ·   %s"),Moves[G.b.move],Zones[G.b.target]),720,Cue-3,16,Ivory,205);
            Rect(614,Cue+17,212,6,Dark);
            Paint(Art::Guard,614,Cue+17,212*Progress,5);
            Paint(Art::Pin,606+212*Progress,Cue+12,16,16);
        }else if(R.Intro>0){
            Ribbon(Art::Band,720,Top+127,264,48);
            Lit(G.level==Sand::FinalRound?TEXT("최종 결투"):TEXT("결투 시작"),720,Top+124,16,Gold);
        }
        if(G.climate.thunder>0&&G.climate.struck)
            Lit(G.climate.struck==1?TEXT("낙뢰 피격"):TEXT("상대 낙뢰 피격"),720,Top+192,17,Ivory);
        if(G.horseUnlocked())
            Lit(G.a.mounted?TEXT("H  하마     Ctrl  천천히"):TEXT("H  군마 호출"),67-Spread,Bottom-157,14,Gold,260,-1);
        if(G.veteran&&G.exposed==G.a.target&&G.readCooldown<=0&&!G.b.severed&&!G.opening)
            Lit(TEXT("상대가 이 부위를 경계 중"),720,Bottom-122,14,Gold);
        if(G.a.charging>0){
            Lit(FString::Printf(TEXT("힘 모으기    %.0f%%"),100*G.a.charging),720,Bottom-84,14,Gold);
            Rect(612,Bottom-67,216,7,Dark);
            Paint(Art::Guard,613,Bottom-66,214*Sand::cap(G.a.charging),5);
        }
        const bool Warn=G.b.swing>.38f||G.countered>0||G.perfect>0;
        if(G.level==1&&!Warn&&G.roundTime<7&&Distance>5)
            Lit(TEXT("좌클릭  베기      우클릭  찌르기      Space  방어"),720,Bottom-90,13,Soft,384);
        Lit(FString::Printf(TEXT("Q   %s"),Zones[G.a.target]),630,Bottom-42,14,Ivory,143);
        Paint(Art::Pin,708,Bottom-54,24,24);
        Lit(G.focused?TEXT("F   적 주시 중"):TEXT("F   자유 시점"),812,Bottom-42,14,Ivory,155);
        Lit(FString::Printf(TEXT("%.1f m"),Distance),720,Bottom-11,14,Gold);
        if(G.a.flash>0){
            const float Alpha=Sand::cap(G.a.flash*1.9f);
            Paint(Art::Binding,-X0/S,-Y0/S,W*.29f/S,H/S,C(24,0,0,Alpha));
            Paint(Art::Binding,(W-X0)/S,-Y0/S,-W*.29f/S,H/S,C(24,0,0,Alpha));
        }
    }

else if(!R.Paused&&G.phase!=Sand::Fight&&G.wait>=.85f){
        Sheet();
        const bool Won=G.phase==Sand::Reward,Crown=G.phase==Sand::Champion;
        const auto Outcome=(Won||Crown?G.b:G.a).trauma.ending;
        const TCHAR* EndText=Outcome==Sand::Condition::Immediate?TEXT("치명타"):Outcome==Sand::Condition::Delayed?TEXT("출혈로 쓰러짐"):TEXT("전투 불능");
        Inscribe(FString::Printf(TEXT("제 %d 결투     ·     %s"),G.level,EndText),720,164,14,Brown);
        Inscribe(Won?TEXT("승리"):Crown?TEXT("콜로세움의 챔피언"):TEXT("패배"),720,218,34,Rubric,570);
        Paint(Art::Divider,452,246,536,24);
        Inscribe(FString::Printf(TEXT("%d 연승       ·       %02d분 %02d초       ·       명중 %d       ·       받아치기 %d"),
            G.wins(),int(G.elapsed)/60,int(G.elapsed)%60,G.hits,G.parries),720,292,15,Ink,731);
        if(Won){
            const TCHAR* Items[]={TEXT("검 연마"),TEXT("흉갑 보강"),TEXT("투구 강화")};
            const TCHAR* Perks[]={TEXT("공격력 +19%"),G.upgrades[1]>=6?TEXT("최대 체력 +12"):G.upgrades[1]==5?TEXT("피해 감소 +8%"):TEXT("피해 감소 +10%"),TEXT("최대 체력 +22")};
            const Art::Stamp Objects[]={Art::Sword,Art::Plate,Art::Helm};
            for(int I=0;I<3;I++){
                const float X=Folio::prize(I).x;
                const bool Focus=R.Hover==Folio::awards[I];
                if(I>0){
                    Rect(X-138,362,1,175,Gilt);
                    Paint(Art::Pin,X-146,349,17,17);
                    Paint(Art::Pin,X-146,533,17,17);
                }
                Paint(Objects[I],X-76,335-(Focus?5:0),152,115);
                if(Focus)Ribbon(Art::Signal,X,479,228,48);
                FString Label=FString::Printf(TEXT("%d   %s"),I+1,Items[I]);
                if(G.upgrades[I]>0)Label+=FString::Printf(TEXT("  +%d"),G.upgrades[I]);
                if(Focus)Lit(Label,X,476,17,Ivory);
                else Inscribe(Label,X,476,17,Rubric);
                Inscribe(Perks[I],X,520,15,Azure);
            }
            Paint(Art::Divider,496,560,448,22);
            Inscribe(TEXT("장비 하나를 고르면 부상을 회복하고 다음 결투에 나섭니다."),720,607,15,Ink,758);
            Inscribe(TEXT("숫자  1  ·  2  ·  3     또는 클릭으로 선택"),720,643,13,Brown);
        }else{
            Paint(Crown?Art::Helm:Art::Sword,629,334,182,138);
            Inscribe(Crown?TEXT("관중이 일제히 배민우의 이름을 외친다."):TEXT("금빛 선이 끝에 닿기 직전, 방패를 들어 공격을 받아치세요."),720,507,16,Ink,763);
            if(Crown){
                Button(Folio::Endless,Link::Resume,TEXT("Enter   무한 도전"));
                Button(Folio::Restart,Link::Again,TEXT("R   새 도전"));
            }else Button(Folio::NewGame,Link::Again,TEXT("R    처음부터 다시 도전"));
        }
    }
    if(R.Confirm){
        Sheet(true);
        Paint(Art::Bloom,701,301,38,38);
        Inscribe(R.Title?TEXT("게임을 종료할까요?"):TEXT("이번 도전을 끝내고 돌아갈까요?"),720,379,23,Ink,565);
        Button(Folio::Yes,Link::Resume,TEXT("Enter   확인"));
        Button(Folio::No,Link::Cancel,TEXT("Esc   취소"));
        return;
    }
    if(R.Paused||R.Help){
        Sheet();
        Inscribe(R.Help?TEXT("결투 조작법"):TEXT("일시정지"),720,171,27,Rubric);
        Paint(Art::Divider,500,199,440,22);
        auto Row=[&](const TCHAR* Key,const TCHAR* Tip,float X,float Y){
            Inscribe(Key,X,Y,14,Rubric,164,-1);
            Inscribe(Tip,X+178,Y,14,Ink,204,-1);
        };
        Rect(720,245,1.3f,207,Gilt);
        Paint(Art::Pin,710,229,21,21);
        Paint(Art::Pin,710,448,21,21);
        Row(TEXT("W A S D"),TEXT("이동"),319,254);
        Row(TEXT("마우스"),TEXT("시점 회전"),319,300);
        Row(TEXT("F   /   Q"),TEXT("주시 / 공격 부위"),319,346);
        Row(TEXT("Shift   /   Ctrl"),TEXT("회피 / 걷기"),319,392);
        Row(TEXT("H"),TEXT("군마 호출 · 승하마"),319,438);
        Row(TEXT("좌클릭  ·  J"),TEXT("베기"),760,254);
        Row(TEXT("우클릭  ·  K"),TEXT("찌르기"),760,300);
        Row(TEXT("길게 누르기"),TEXT("힘 모으기"),760,346);
        Row(TEXT("Space"),TEXT("방어 · 받아치기"),760,392);
        Row(TEXT("E"),TEXT("방패 밀기"),760,438);
        Inscribe(TEXT("체력"),499,489,14,Rubric);
        Paint(Art::Life,409,484,54,11);
        Inscribe(TEXT("가드"),731,489,14,Brown);
        Paint(Art::Guard,642,485,54,9);
        Inscribe(TEXT("호흡"),966,489,14,Azure);
        Paint(Art::Breath,876,485,54,9);
        Inscribe(FString::Printf(TEXT("M   %s        ‹  감도 %d  ›        F5   %s        F6   날씨 %s"),SoundText,R.Sens,*R.Video.Label,WeatherText),720,539,14,Ink,759);
        Inscribe(TEXT("F1   조작법       ·       P   일시정지       ·       F3   전투 정보"),720,572,12,Brown);
        if(R.Help){
            Button(Folio::Close,Link::Resume,TEXT("Enter   닫기"));
            Lit(TEXT("War Horse   /   vinish.dev   ·   CC BY 4.0   ·   Adapted coat, mane and riding"),720,756,12,Soft);
        }else{
            Button(Folio::Resume,Link::Resume,TEXT("Enter   계속하기"));
            Button(Folio::Home,Link::Home,TEXT("T   첫 화면"));
        }
        return;
    }
    if(R.ShowDebug){
        Ribbon(Art::Band,720,149,555,46);
        Lit(FString::Printf(TEXT("F5   %s   %.0f%%      F6   %s       %.1f m/s"),*R.Video.Label,R.Video.Percent,WeatherText,G.a.speed),720,146,13,Ivory,488);
    }
}
