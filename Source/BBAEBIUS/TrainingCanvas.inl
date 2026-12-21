// A short path on the straw shows the gesture. The HUD goes quiet as
// soon as a swing starts, including the frame the blade touches the post.
if(R.Practice.Course.active){
    using Lesson=Sand::Training::Lesson;
    const auto& Course=R.Practice.Course;
    const auto Step=Course.step;
    const float T=Course.elapsed;
    const bool Retry=R.Practice.Hint>0;
    const auto Goal=Sand::Training::desired(Step);
    const bool Tracing=Goal!=Sand::BladeLine::Free;
    const bool InMotion=G.a.swing>0||G.a.dodge>0||G.a.held;
    const auto Skip=[&](){
        if(R.Practice.BeforeStory)
            Text(R.Practice.Complete()?BBA_TEXT("SPACE   본편 시작","SPACE   Begin story"):BBA_TEXT("SPACE   훈련 건너뛰기","SPACE   Skip training"),1280,745,17,Paper);
    };
    if(Course.success>0||InMotion||G.a.passing){Skip();return;}
    const C Frost=C::FromSRGBColor(FColor(255,243,211));
    const C Umber=C::FromSRGBColor(FColor(38,19,9));
    const C Shine=C::FromSRGBColor(FColor(255,211,130));
    if(Tracing&&!Retry){
        const FVector At=Project(WorldPoint(Sand::Training::Anchor+Sand::Up*(Step==Lesson::High?1.66f:1.315f)));
        if(At.Z>0){
            const auto Start=Sand::DirectionInput::startAxis(Goal);
            const float CX=(At.X-X0)/S,CY=(At.Y-Y0)/S;
            const float DX=-Start.x,DY=Start.y;
            // A tapering sweep and a forward barb. Both end points move
            // along one path. There is no second, stationary crosshair.
            const float Cycle=FMath::Fmod(T,1.92f);
            const float U=Sand::cap((Cycle-.015f)/.66f),Tail=Sand::cap((Cycle-.68f)/.43f);
            const float Radius=R.Director.First?115.f:84.f;
            const float Opacity=Sand::cap(U*5)*Sand::cap((1.14f-Cycle)*3);
            const auto Point=[&](float Z){
                const float Span=Radius*(2.f*Z-1.f),Arc=Radius*.092f*(1-4*Sand::sq(Z-.5f));
                return Sand::V{CX+DX*Span-DY*Arc,CY+DY*Span+DX*Arc,0};
            };
            if(Opacity>.02f&&Tail<U){
                for(int Pass=0;Pass<2;++Pass){
                    const auto End=Point(U);
                    for(int I=0;I<18;++I){
                        const auto A=Point(Tail+(U-Tail)*I/18.f),B=Point(Tail+(U-Tail)*(I+1)/18.f);
                        const float Alpha=(I+1)/18.f;
                        Line(A.x,A.y,B.x,B.y,(Pass?Frost:Umber).CopyWithNewOpacity(Opacity*Alpha),
                            (Pass?.7f:2.9f)+Alpha*2.9f);
                    }
                    for(float D:{-1.f,1.f})
                        Line(End.x,End.y,End.x-DX*15-DY*D*7,End.y-DY*15+DX*D*7,
                             (Pass?Frost:Umber).CopyWithNewOpacity(Opacity),Pass?2.7f:4.8f);
                }
            }
        }
    }
    const TCHAR* Caption=nullptr;
    if(Course.atRack()){
        if(T>7.f)return;
        const float A=Sand::cap(T*6)*Sand::cap(7.f-T);
        const TCHAR* Hint=Course.loan==Sand::Armorer::Mace?BBA_TEXT("X로 손을 바꾸세요. 왼손에 쥐면 방패는 등에 멥니다.","Press X to switch hands. Your shield goes on your back when you fight left-handed."):
            Course.loan==Sand::Armorer::Spear?BBA_TEXT("왼쪽 버튼으로 찌르세요. 가까이 붙으면 자루로 칩니다.","Left click to thrust. Up close, you strike with the shaft."):
            G.firstView?BBA_TEXT("왼쪽 버튼을 놓고 칼이 닿는 순간 마우스를 반대로 그으세요.","Release LMB. Drag back just as the blade lands."):
            BBA_TEXT("휠 버튼을 누른 채 베고, 칼이 닿는 순간 반대로 그으세요.","Hold the middle button and slash. Drag back on impact.");
        Wash(-X0/S,603,W/S,(H-Y0)/S-603,Ink.CopyWithNewOpacity(0),Ink.CopyWithNewOpacity(.8f*A),true);
        Text(Hint,720,702,20,Frost.CopyWithNewOpacity(A));
        Text(BBA_TEXT("1  검      2  둔기      3  창      같은 번호로 교체      Enter  돌아가기","1  Sword      2  Mace      3  Spear      Press again to cycle      Enter  Back"),720,744,16,Shine.CopyWithNewOpacity(A));
        return;
    }
    if(R.Practice.Complete())Caption=R.Practice.BeforeStory?BBA_TEXT("훈련을 마쳤다. 경기장으로 갈 시간이다.","Training complete. The arena awaits."):BBA_TEXT("훈련을 마쳤다.     1  검     2  둔기     3  창     Enter  돌아가기","Training complete.     1  Sword     2  Mace     3  Spear     Enter  Back");
    else if(Retry&&Step!=Lesson::Walk)Caption=Tracing?BBA_TEXT("화살표를 따라 짚단을 베세요.","Cut the straw along the arrow."):
        Step==Lesson::Block?BBA_TEXT("봉이 닿기 전에 F를 길게 누르세요.","Hold F before the bar reaches you."):
        Step==Lesson::Escape?BBA_TEXT("봉이 움직이면 옆으로 피하세요.","Dodge sideways when the bar moves."):BBA_TEXT("칼날이 짚단에 닿아야 합니다.","Make the blade hit the straw.");
    else if(Step==Lesson::Walk&&(Course.walked<.18f||T>3.4f)){
        Caption=BBA_TEXT("WASD로 허수아비에 다가가세요.","Use WASD to approach the dummy.");
        if(!R.Practice.BeforeStory&&Course.walked<.05f)Text(BBA_TEXT("자유 연습     1  검     2  둔기     3  창","Free practice     1  Sword     2  Mace     3  Spear"),720,767,16,Shine.CopyWithNewOpacity(Sand::cap(T*4)));
    }
    else if(Step==Lesson::Right)Caption=BBA_TEXT("마우스 왼쪽 버튼을 누른 채 화살표를 따라 긋고 놓으세요.","Hold LMB, drag along the arrow and release.");
    else if(Step==Lesson::Block)Caption=BBA_TEXT("F를 누르고 회전봉을 막으세요.","Hold F to block the spinning bar.");
    else if(Step==Lesson::Escape)Caption=BBA_TEXT("회전봉이 다가오면 왼쪽 Shift와 A 또는 D로 피하세요.","As it swings toward you, press Left Shift with A or D to dodge.");
    else if(Step==Lesson::Spar)Caption=BBA_TEXT("원하는 방향으로 한 번 더 베세요.","Slash once more in any direction.");
    else if(Tracing&&T>3.4f)Caption=BBA_TEXT("왼쪽 버튼을 누른 채 화살표 방향으로 그으세요.","Hold LMB and drag along the arrow.");
    if(Caption){
        const float Alpha=Retry||R.Practice.Complete()?1.f:Sand::cap(T*5);
        Wash(-X0/S,603,W/S,(H-Y0)/S-603,Ink.CopyWithNewOpacity(0),Ink.CopyWithNewOpacity(.78f*Alpha),true);
        Text(Caption,720,728,18,(Retry?Shine:Frost).CopyWithNewOpacity(Alpha));
    }
    Skip();
    return;
}
