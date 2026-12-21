// Included in FGallery after the lower-bank crowd has been defined.
// Reuse its sector, material and vertex-animation channels. No new actors.
static bool IsLowerAisle(double Angle,double Radius){
    const int Bay=FMath::RoundToInt(Angle/Roman::Step);
    // Only the center three fifths of a passage bay are open. Keep
    // another shoulder width clear on both sides of each staircase.
    return (Bay%Roman::Bays)%5==0&&FMath::Abs(Angle-Bay*Roman::Step)<.3*Roman::Step+27./Radius;
}
int AddUpperRows(int Sector){
    static constexpr int Colors[]={0xab4227,0x773831,0xb79b70,0x465661,0x344750,
        0x996f4b,0xa9a677,0xe7c9a2,0x703831,0x754939,0xddad56,0x6d6e51};
    FRandomStream Draw(11057+Sector*3517);
    int Added=0;
    auto Roll=[&](){return Draw.FRand();};
    for(int Bank=1;Bank<=2;Bank++){
        const auto& Tier=Roman::Tiers[Bank];
        for(int Bay=Sector*6;Bay<(Sector+1)*6;Bay++){
            const bool Stair=Bay%6==2;
            const double Full=.62+.31*Roll();
            // The high front balustrade obscures the first seats of each bank.
            for(int Row=4;Row<Tier.Rows;Row++){
                const double Radius=Tier.First+Row*Tier.Run;
                const double Sill=Tier.Height+Row*Tier.Rise;
                const int Seats=Bank==1?7:8;
                for(int Seat=0;Seat<Seats;Seat++){
                    double Offset=(Seat+.44+.12*(Row%2)+.14*(Roll()-.5))/Seats-.5;
                    double Side=Offset*2.*Radius*FMath::Tan(Roman::Step*.5);
                    if((Stair&&FMath::Abs(Side)<114.)||Roll()>Full)continue;
                    FVector Radial=Roman::Axis(Bay*Roman::Step);
                    FVector Tangent=FVector::UpVector^Radial;
                    Origin=Radial*(Radius+10.*(Roll()-.5))+Tangent*Side+FVector(0,0,Sill+1.);
                    double Angle=Bay*Roman::Step+Side/Radius;
                    if(Angle<0)Angle+=2.*UE_DOUBLE_PI;
                    Phase=FMath::FloorToDouble(Angle*1000)+.99*Roll();
                    F=(-Radial).RotateAngleAxis(40.*Roll()-20.,FVector::UpVector);
                    R=FVector::UpVector^F;
                    Scale=.83+.21*Roll();
                    const double H=123+13*Roll();
                    const FColor Shirt=Roman::Dye(Colors[Draw.RandRange(0,11)],.62f+.4f*Roll());
                    const FColor Face=Roman::Dye(Roll()<.25?0x764131:0xb77956,.66f+.37f*Roll());
                    const FColor Cap=Roman::Dye(Roll()<.75?0x321f1a:0x83634d);
                    Ring({0,0,4},{0,0,88},23.,16.,Shirt,5,0,.25,.69);
                    Ring({0,0,87},{0,0,H},16.,24.,Shirt,6,.25,.83,.63);
                    Ring({2,0,H-1},{2,0,H+23},8.,10.,Face,6,.83,1.);
                    Ring({1,0,H+20},{1,0,H+31},11.,6.,Cap,6,1.,1.);
                    for(double Sign:{-1.,1.}){
                        FVector Shoulder(0,Sign*18.,H-4.);
                        double Cheer=Roll();
                        FVector Joint(8.+13.*Roll(),Sign*(22.+10.*Roll()),H-29.+29.*Cheer);
                        FVector Hand=Joint+FVector(12.+9.*Roll(),-Sign*(7.+9.*Roll()),Cheer>.63?21.:Cheer>.35?5.:-16.);
                        Ring(Shoulder,Joint,8.5,5.,Shirt,4,.82*Sign,1.34*Sign);
                        Ring(Joint,Hand,5.6,3.6,Face,4,1.34*Sign,1.93*Sign);
                    }
                    ++Added;
                }
            }
        }
    }
    return Added;
}
