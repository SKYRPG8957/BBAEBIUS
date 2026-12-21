// The 240 m playing surface dictates the scale. The inner promenade shelters
// the lower banks, with a second gallery, a high loggia and a fabric velarium.
namespace Roman {
struct FTier {
    double First,Height,Run,Rise;int Rows;
    // Leave room for the backrest and for a sandal in the row behind.
    double Depth(int Row)const{return Run+(First==12300&&Row<4?18.:0.);}
    double At(int Row)const{return First+Row*Run+(First==12300?18.*FMath::Min(4,Row):0.);}
    double Pitch(int Row)const{return First!=12300?76.:Row<4?98.:84.;}
};
static constexpr FTier Tiers[]={{12300,20,74,46,12},{13668,1102,78,55,14},{15254,2464,81,58,16}};
static constexpr int Bays=132;
static constexpr double Step=2*UE_DOUBLE_PI/Bays;
static FVector Axis(double T){return FVector(FMath::Cos(T),FMath::Sin(T),0);}
static inline FColor Dye(int Hex,float Exposure=1){
    FLinearColor C=FLinearColor::FromSRGBColor(FColor(Hex>>16,(Hex>>8)&255,Hex&255));
    return (C*Exposure).ToFColor(false);
}
}
static void BuildPortico(AActor* Stage){
    using namespace Roman;
    FRandomStream Gen(2194);
    FVector Up=FVector::UpVector;
    const auto Tau=2*UE_DOUBLE_PI;
    // Each sector is culled separately in close views. A block's UV scale
    // stays fixed on every face regardless of the length of the chord.
    for(int Section=0;Section<12;++Section){
        FMasonry Wall,Trim,Block,Oak,Canvas;
        auto Cord=[&](FVector A,FVector B,double Radius){
            FVector D=(B-A).GetSafeNormal();
            FVector X=(D^Up).GetSafeNormal();
            if(X.IsNearlyZero())X=FVector::ForwardVector;
            Oak.Block((A+B)*.5,X*Radius,(D^X)*Radius,(B-A)*.5);
        };
        auto Cloth=[&](FVector A,FVector B,FVector C,FVector D,int Pigment,float Shade){
            Canvas.Face(A,B,C,D,116);
            FColor C0=Dye(Pigment,Shade);
            for(int K=0;K<4;++K)Canvas.Colors.Add(C0);
        };
        for(int I=Section*11;I<(Section+1)*11;++I){
            const double Angle=I*Step;
            FVector X=Axis(Angle),Y=Up^X;
            auto Cube=[&](FMasonry& M,double R,double T,double H,double Depth,double Width,double Height){
                M.Block(X*R+Y*T+Up*(H+Height*.5),X*(Depth*.5),Y*(Width*.5),Up*(Height*.5));
            };
            auto Belt=[&](FMasonry& M,double R,double H,double Depth,double Height){
                Cube(M,R,0,H,Depth,2*(R+Depth*.5)*FMath::Tan(Step*.5)+3,Height);
            };
            for(int Bank=0;Bank<=2;++Bank){
                const auto& Seats=Tiers[Bank];
                // Alternating broad access stairs and seating, then a solid
                // parapet with a chipped limestone cap.
                bool Stairs=I%6==2;
                for(int Row=0;Row<Seats.Rows;Row++){
                    double R=Seats.At(Row);
                    double Depth=Seats.Depth(Row);
                    double Height=Seats.Height+Row*Seats.Rise;
                    double Half=R*FMath::Tan(Step*.5)+2;
                    Cube(Block,R,0,Height-Seats.Rise-13,Depth+2,2*Half,Seats.Rise+7);
                    bool Wood=Bank==2&&Row>=12;
                    Cube(Wood?Oak:Trim,R-2,0,Height-7,Depth+6,2*Half,7);
                    // The top row and the four broad front ranks have
                    // freestanding seats. Other rows sit on the next riser.
                    if(Row==Seats.Rows-1||(Bank==0&&Row<4)){
                        int Number=FMath::FloorToInt((Half*2-4)/Seats.Pitch(Row));
                        for(int S=0;S<Number;++S){
                            double SeatY=(S+.5)*((2*Half-4)/Number)-(Half-2);
                            if(Stairs&&FMath::Abs(SeatY)<121)continue;
                            Cube(Oak,R+40,SeatY,Height+40,35,68,6);
                            for(int J:{-1,1})Cube(Oak,R+32,SeatY+J*26,Height,14,6,40);
                            if(Bank==0&&Row<4){
                                Cube(Oak,R+54,SeatY,Height+45,5,65,34);
                                Cube(Trim,R+54,SeatY,Height+77,9,71,5);
                            }
                        }
                    }
                    if((Bank==2&&Row==12)||(Bank==0&&Row==4)){
                        Cube(Trim,R-10,0,Height-22,Depth+6,2*Half,12);
                    }
                    if(Stairs){
                        Cube(Trim,R-Depth*.32,0,Height,Depth*.5,170,Seats.Rise*.33);
                        Cube(Trim,R+2,0,Height,Depth*.4,170,Seats.Rise*.66);
                    }
                }
                if(!Bank){
                    Belt(Block,Seats.First-112,-8,131,71);
                    Belt(Trim,Seats.First-112,63,145,8);
                    if(I%6==0){
                        // Raised, purple-dyed enclosure in the senators' row.
                        for(int K=0;K<11;++K){
                            double A=-192.+K*34.,B=A+34.;
                            auto P=[&](double D,double Height){
                                return X*(12104.+FMath::Sin(.17*D)*3.8-Height*.076)+Y*D+Up*Height;
                            };
                            Cloth(P(A,21),P(A,76),P(B,76),P(B,21),K&&K<10?0x651b30:0xc2a259,1);
                        }
                    }
                    continue;
                }
                Belt(Block,Seats.First-99,Seats.Height-107,137,155);
                Belt(Trim,Seats.First-125,Seats.Height+43,108,13);
            }
            // Large recessed round arches. Individual voussoirs have radial
            // sides and return into the soffit. Dark backing makes the depth
            // of the passage readable even when the arcade faces a low sun.
            for(int Level=0;Level<3;Level++){
                double R=Level==0?13362.:Level==1?14830.:16817.;
                double Base=Level==0?499.:Level==1?1746.:3198.;
                double Crown=Level==0?1051.:Level==1?2380.:4145.;
                double Bay=R*FMath::Tan(Step*.5);
                double Inner=(Level==2?.681:.62)*Bay;
                double ArchTop=Crown-64;
                double Spring=ArchTop-Inner;
                double Thick=Level==2?47.:35.;
                double Span=Bay-Inner;
                double Head=Spring-Base;
                Belt(Wall,R+207,Base-120,83,Crown-Base+123);
                Belt(Trim,R-27,Base-33,366,42);
                Belt(Block,R+30,Base-145,244,118);
                for(int Sign:{-1,1}){
                    Cube(Block,R,Sign*(Bay-Span*.5),Base,214,Span+4,Crown-Base);
                    Cube(Trim,R-82,Sign*(Bay-Span*.5),Base,110,Span+14,46);
                    Cube(Trim,R-44,Sign*(Bay-Span*.5),Spring-27,172,Span+10,27);
                }
                FVector Center=X*(R-100)+Up*Spring;
                for(int J=0;J<17;J++){
                    double A=J*UE_DOUBLE_PI/17.,B=(J+1)*UE_DOUBLE_PI/17.;
                    FVector D0=Y*FMath::Cos(A)+Up*FMath::Sin(A);
                    FVector D1=Y*FMath::Cos(B)+Up*FMath::Sin(B);
                    bool Key=J==8;
                    double T=Thick+(Key?15:0);
                    FVector F0=Center+D0*Inner-X*(Key?24:10);
                    FVector F1=Center+D1*Inner-X*(Key?24:10);
                    FVector E0=F0+D0*T,E1=F1+D1*T;
                    Trim.Face(F0,E0,E1,F1);
                    Trim.Face(F0,F1,F1+X*204,F0+X*204);
                    Trim.Face(E0,E0+X*39,E1+X*39,E1);
                    // Fill the spandrel behind the first ring.
                    FVector A0=F0+X*41,A1=F1+X*41;
                    FVector Cap0=A0,Cap1=A1;Cap0.Z=Cap1.Z=Crown+12;
                    Block.Face(A0,Cap0,Cap1,A1);
                }
                // Fluted engaged shafts with stepped base, collar and abacus.
                FVector Foot=X*(R-144)+Y*Bay+Up*(Base+49);
                double H=Head-87,Width=Level==2?52.:41.;
                constexpr int Flutes=24;
                for(int K=0;K<Flutes;K++){
                    double A=K*Tau/Flutes,B=(K+1)*Tau/Flutes;
                    FVector D=Axis(A)*(K%2?.933:1.),E=Axis(B)*(K%2?1.:.933);
                    Trim.Face(Foot+D*Width,Foot+E*Width,Foot+E*(Width*.88)+Up*H,Foot+D*(Width*.88)+Up*H);
                }
                Cube(Trim,R-150,Bay,Base,Width*2.5,Width*2.5,51);
                Cube(Trim,R-150,Bay,Spring-46,Width*2.35,Width*2.35,19);
                Cube(Trim,R-144,Bay,Spring-29,Width*2.95,Width*2.95,28);
                Cube(Trim,R-144,Bay,Spring-5,Width*3.2,Width*3.2,15);
                Belt(Trim,R-53,Crown-19,235,28);
                Belt(Block,R-21,Crown+9,225,41);
                Belt(Trim,R-66,Crown+48,293,15);
                if(Level<2)continue;
                Belt(Block,R+4,Crown+62,171,224);
                Belt(Trim,R-15,Crown+274,224,23);
                Belt(Trim,R-22,Crown+296,271,17);
                for(int K=-3;K<=3;++K)Cube(Trim,R-92,K*104,Crown+249,68,39,26);
            }

            // Canvas bays are suspended from independent masts. Slender
            // seams and a corded hem silhouette against the open oculus.
            FVector Top=X*17180+Up*(5350+95*FMath::Cos(Angle*4));
            Cord(X*17180+Up*3510,Top,15);
            Cord(Top,Axis(Angle+Step)*17180+Up*(5350+95*FMath::Cos((Angle+Step)*4)),4.5);
            double End=12920.+940.*FMath::Sin(Angle*4)+Gen.FRandRange(-80,80);
            int Color=I%6==0?0x8e3024:I%6==1?0xc89354:I%3==0?0xe3ce9a:0xf3dfbd;
            auto Sail=[&](double U,double V){
                double A=Angle+Step*(U-.5);
                double R=FMath::Lerp(17000.,End,V);
                double Height=FMath::Lerp(5070.,4400.,V)-435.*FMath::Sin(V*UE_DOUBLE_PI)
                    -116.*FMath::Sin(U*UE_DOUBLE_PI)+79.*FMath::Cos(A*4);
                return Axis(A)*R+Up*Height;
            };
            Cord(Top,Sail(.5,1),3.8);
            Cord(Top,Sail(0,0),5.5);
            bool Open=(I+2)%11==0 || I%33>28;
            if(!Open){
                for(int U=0;U<6;++U)for(int V=0;V<9;++V){
                    double A=U/6.,B=(U+1)/6.,C=V/9.,D=(V+1)/9.;
                    Cloth(Sail(A,C),Sail(A,D),Sail(B,D),Sail(B,C),Color,U%2?.86f:1.f);
                    if(!U)Cord(Sail(A,C),Sail(A,D),4.);
                    if(V==8)Cord(Sail(A,D),Sail(B,D),5.5);
                }
            }
            if(I%3==0){
                // Hanging standards, long folds under the upper pediment.
                auto Panel=[&](double U,double V){
                    return X*(16540.-21*FMath::Sin(19*U+V*3)-42*V)+Y*(U*306-153)+
                        Up*(4447.-V*(694.-99*FMath::Square(2*U-1)));
                };
                for(int U=0;U<12;++U)for(int V=0;V<7;++V){
                    double A=U/12.,B=(U+1)/12.,C=V/7.,D=(V+1)/7.;
                    Cloth(Panel(A,C),Panel(A,D),Panel(B,D),Panel(B,C),
                          U==1||U==10||V==5?0xd5a356:I%4?0x82241d:0x263849,1);
                }
            }
        }
        Trim.Build(Stage,TEXT("M_ForumMarble"));
        Block.Build(Stage,TEXT("M_ForumBlock"));
        Wall.Build(Stage,TEXT("M_ForumWall"));
        Oak.Build(Stage,TEXT("Surfaces/M_OldOak"));
        Canvas.Build(Stage,TEXT("M_ForumLinen"));
    }
    UE_LOG(LogTemp,Display,TEXT("PORTICO bays=132 arcades=3 classes=5 rows=42"));
}

