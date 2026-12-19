// Draw in the same letterboxed 1440 by 810 space as the manuscript. A stroke
// always shows travel towards its arrowhead, in the same sense as the mouse.
    auto Ornament=[&](const Illumination::Stamp& Glyph,float X,float Y,float DX,float DY,C Tint=C::White){
        if(!Pigments||!Pigments->GetResource()||DX==0||DY==0)return;
        float U=Glyph.X,V=Glyph.Y,DU=Glyph.W,DV=Glyph.H;
        if(DX<0){X+=DX;DX=-DX;U+=DU;DU=-DU;}
        if(DY<0){Y+=DY;DY=-DY;V+=DV;DV=-DV;}
        const float AW=Pigments->GetSizeX(),AH=Pigments->GetSizeY();
        DrawTexture(Pigments,X0+X*S,Y0+Y*S,DX*S,DY*S,U/AW,V/AH,DU/AW,DV/AH,Tint,BLEND_Translucent);
    };
    // Local exposure control without a solid panel over the actors. Vertices
    // are in the same logical coordinates as mouse hits and text.
    auto Wash=[&](float X,float Y,float DX,float DY,C A,C B,bool Vertical=false){
        TArray<FCanvasUVTri> Quads;Quads.SetNum(2);
        const FVector2D P(X0+X*S,Y0+Y*S),Q=P+FVector2D(DX*S,0),
                        U=P+FVector2D(0,DY*S),V=P+FVector2D(DX*S,DY*S);
        auto Tri=[](FCanvasUVTri& T,FVector2D L,FVector2D Rr,FVector2D D,C Lc,C Rc,C Dc){
            T.V0_Pos=L;T.V1_Pos=Rr;T.V2_Pos=D;
            T.V0_Color=Lc;T.V1_Color=Rc;T.V2_Color=Dc;
            T.V0_UV=T.V1_UV=T.V2_UV=FVector2D::ZeroVector;
        };
        Tri(Quads[0],P,Q,U,A,Vertical?A:B,Vertical?B:A);
        Tri(Quads[1],Q,V,U,Vertical?A:B,B,Vertical?B:A);
        FCanvasTriangleItem Sheet(Quads,GWhiteTexture);
        Sheet.BlendMode=SE_BLEND_Translucent;
        Canvas->DrawItem(Sheet);
    };
    // A single chased bronze point marks focus. The feathered selection
    // follows the type baseline, with no border around unselected replies.
    auto Lance=[&](float X,float Y,float Width,float Tall,C Color){
        const C Shade=Color.CopyWithNewOpacity(.17f);
        Wash(X-18,Y-Tall*.5f,Width,Tall,Shade,Shade.CopyWithNewOpacity(0));
        for(float Side:{1.f,-1.f}){
            const float Edge=Y+Side*Tall*.5f;
            Wash(X-18,Edge,Width*.88f,1.15f,Color.CopyWithNewOpacity(.57f),Color.CopyWithNewOpacity(0));
            Line(X-21,Y,X-30,Y+Side*6,Color,1.75f);
            Line(X-30,Y+Side*6,X-33,Y,Color,1.1f);
        }
        Line(X-38,Y,X-22,Y,Color,1.7f);
        Line(X-18,Y-Tall*.5f,X-18,Y+Tall*.5f,Color,2.f);
    };
    auto TravelMark=[&](Sand::BladeLine Cut,float X,float Y,float Radius,C Tint){
        const auto Stroke=Sand::DirectionInput::startAxis(Cut);
        const float DX=-Stroke.x,DY=Stroke.y;
        auto Edge=[&](float X1,float Y1,float X2,float Y2,float Thickness=1.8f){
            Line(X1,Y1,X2,Y2,Ink,Thickness+2.6f);
            Line(X1,Y1,X2,Y2,Tint,Thickness);
        };
        if(Cut==Sand::BladeLine::Point){
            for(int I:{-1,1})for(int J:{-1,1})Edge(X+7*I,Y,X,Y+7*J);
        }else if(Cut==Sand::BladeLine::Free){
            Box(X-3,Y-3,6,6,Ink);Box(X-1.5f,Y-1.5f,3,3,Tint);
        }else{
            const float A=X+DX*Radius,B=Y+DY*Radius;
            const float TailX=X-DX*Radius,TailY=Y-DY*Radius;
            Edge(TailX,TailY,X-DX*(Radius-8),Y-DY*(Radius-8),2.4f);
            Edge(A-DX*13,B-DY*13,A,B);
            for(float Side:{-1.f,1.f})Edge(A-7*DX+Side*DY*5,B-7*DY-Side*DX*5,A,B);
        }
    };
