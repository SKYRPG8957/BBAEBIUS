"""Compatibility with the earlier procedural terraces, before FAudience."""


def apply(root,field,module,adapt,add):
    # Close the open joints on the nearest benches. Keep the same shader
    # phases and random stream, including where a lower-detail row begins.
    upper=[]
    if (field/module/"Portico.inl").is_file():
        add("UpperSeats.inl","",(root/"Scripts/UpperSeats.inl").read_text(encoding="utf8"))
        upper=[('    void Build(AActor* Stage){','#include "UpperSeats.inl"\n    void Build(AActor* Stage){'),
               ('            auto* Part=NewObject<UProceduralMeshComponent>(Stage);',
                '            Total+=AddUpperRows(Sector);\n            auto* Part=NewObject<UProceduralMeshComponent>(Stage);')]
        # Match each radial aisle to the exact blocks removed from the lower ring.
        # Five sub-sectors per bay, with the inner three reserved every fifth bay.
        upper.append(('FMath::Abs(FMath::Sin(Angle*13))<.13',
                      'IsLowerAisle(Angle,12300.+Row*74.)'))
        adapt("Forum.inl", [
            ('Mesh->SetMaterial(0,Material);',
             '''Mesh->SetMaterial(0,Material);
        // Flat sand only receives shadows. Avoid marking the entire arena
        // for a single 324 m two-triangle caster in every clipmap.
        if(Key==TEXT("Surfaces/M_Silt"))Mesh->SetCastShadow(false);'''),
            ('FMasonry Steps,Stone,Track;', 'FMasonry Track;'),
            ('    for(int I=0;I<Spans;I++){',
             '''    // Bound shadow and visibility work to an eleven-bay arc.
    for(int Sector=0;Sector<12;++Sector){
        FMasonry Steps,Stone;
        for(int I=Sector*11;I<(Sector+1)*11;I++){'''),
            ('''                if(I%5==0 && abs(J)<=1)continue;
                float Radius=12300+K*74;''',
             '''                float Radius=12300+K*74;
                if(I%5==0 && abs(J)<=1){
                    for(int Flight=0;Flight<2;++Flight){
                        double Riser=K*46+Flight*23-3;
                        double Center=Radius+(Flight?18.5:-18.5);
                        if(Riser<=0.)continue;
                        double Width=.0048*(Center+19);
                        Steps.Block(Axis*Center+Z*(Riser*.5-4),Axis*18.6,Side*Width,Z*(Riser*.5+4));
                        Stone.Block(Axis*(Center-1)+Z*(Riser-2),Axis*19.6,Side*(Width+.1),Z*2.1);
                    }
                    continue;
                }'''),
            ('    Steps.Build(Stage,TEXT("M_ForumBlock")); Stone.Build(Stage,TEXT("M_ForumMarble"));',
             '''        Steps.Build(Stage,TEXT("M_ForumBlock"));
        Stone.Build(Stage,TEXT("M_ForumMarble"));
    }''')
        ])
    adapt("Gallery.inl", upper+[
        ('void Person(Sand::Dice& D,int Id){','void Person(Sand::Dice& D,int Id,int Row){'),
        ('Person(D,int(D.roll()*6));','Person(D,int(D.roll()*6),Row);'),
        ('Ring(Elbow,Hand,5.4,3.3,Flesh,6,1.34*S,1.9*S);', '''Ring(Elbow,Hand,5.4,3.3,Flesh,6,1.34*S,1.9*S);
            if(Row<4){
                const FVector Z=FVector::UpVector;
                Ring(Elbow-Z*5.8,Elbow,.4,6.1,Flesh,8,1.34*S,1.34*S);
                Ring(Elbow,Elbow+Z*5.8,6.1,.4,Flesh,8,1.34*S,1.34*S);
                Ring(Shoulder-Z*5,Shoulder,7.3,9.4,Robe,8,.81*S,.81*S);
                Ring(Shoulder,Shoulder+Z*8.7,9.4,.5,Robe,8,.81*S,.81*S);
                const FVector Wrist=Hand-Elbow;
                Ring(Elbow+Wrist*.69,Elbow+Wrist*.82,4.9,4.7,Sash,7,1.7264*S,1.7992*S);
                const FVector Cuff=Elbow-Shoulder;
                Ring(Shoulder+Cuff*.43+Z*2.3,Shoulder+Cuff*.51+Z*2.,10.4,10.6,Sash,8,1.038*S,1.08*S);
            }'''),
        ('Ring({0,0,88},{0,0,96}', '''if(Row<3){
            for(int I=0;I<7;++I){
                const double Theta=(I-3)*.406;
                FVector Fold(FMath::Cos(Theta)*.77,FMath::Sin(Theta),0);
                Ring(Fold*(W*1.16)+FVector(0,0,38),Fold*(W*.83)+FVector(0,0,89),
                    1.1,.72,Robe,4,0,.255);
            }
        }
        Ring({0,0,88},{0,0,96}'''),
    ])
    adapt("FrontRow.inl", [
        ('Drapes.rod(Up*Hem,Up*.038f,.324f,.251f,Cloth,32,Across,.84f);',
         '''Drapes.rod(Up*Hem,Up*.038f,.332f,.26f,Cloth,48,Across,.91f);
                Drapes.rod(Up*(Hem+.058f),Up*(Hem+.067f),.327f,.326f,shade(Cloth,.64f),48,Across,.925f);'''),
        ('.26f,.254f,Leather,32,Across,.88f);', '.275f,.269f,Leather,48,Across,.93f);'),
        ('.326f,.322f,0xc6a266,32,Across,.84f);','.333f,.331f,0xc6a266,48,Across,.916f);'),
        ('V Fold={.843f*cosf(Phi),sinf(Phi),0};', 'V Fold={.915f*cosf(Phi),sinf(Phi),0};'),
        ('Fold*.244f+Up*.03f,Fold*.32f+Up*Hem','Fold*.253f+Up*.03f,Fold*.33f+Up*Hem'),
        ('auto* Dress=ForgePiece(Cast.Skin,"pelvis",Drapes);','''for(int K=0;K<16;K++){
                    float Phi=Tau*K/16;
                    V Rim={.934f*cosf(Phi),sinf(Phi),0};
                    V Button=Rim*.271f+Up*.046f;
                    Drapes.rod(Button,Button+Rim*.006f,.008f,.006f,Brass,7,Up);
                }
                auto* Dress=ForgePiece(Cast.Skin,"pelvis",Drapes);'''),
    ])
