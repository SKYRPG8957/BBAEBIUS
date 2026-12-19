// Seven small sRGB game portraits. The source-only build keeps the
// numbered fallback. No file paths or unbounded image sizes from peers.
struct FRoomPortraits {
    static constexpr int Count=Sand::Custom::ChampionCount;
    static constexpr int Side=144,Stride=Side*Side*4,Header=8;
    static constexpr uint8 Mark[Header]={'B','P','R',1,Count,Side,4,0};
    TStrongObjectPtr<UTexture2D> Images[Count];
    bool Read=false;
    void Load(){
        if(Read)return;
        Read=true;
        const FString File=FPaths::Combine(FPlatformProcess::BaseDir(),TEXT("Roster.bpr"));
        TArray<uint8> Bytes;
        if(IFileManager::Get().FileSize(*File)!=Header+Count*Stride||
           !FFileHelper::LoadFileToArray(Bytes,*File)||Bytes.Num()!=Header+Count*Stride||
           FMemory::Memcmp(Bytes.GetData(),Mark,Header)!=0)return;
        for(int I=0;I<Count;++I){
            const auto Pixels=TConstArrayView64<uint8>(Bytes.GetData()+Header+Stride*I,Stride);
            if(auto* T=UTexture2D::CreateTransient(Side,Side,PF_B8G8R8A8,NAME_None,Pixels)){
                Images[I].Reset(T);
                T->SRGB=true;T->NeverStream=true;T->Filter=TF_Bilinear;
                T->UpdateResource();
            }
        }
#if !UE_BUILD_SHIPPING
        UE_LOG(LogTemp,Display,TEXT("ARENA_ROSTER loaded=%d side=%d"),Count,Side);
#endif
    }
#if !UE_BUILD_SHIPPING
    // The portrait pass uses the same rigs and lens as the game. Crop and
    // reduce inside Unreal. Full QA frames stay in the local Saved folder.
    static bool Bake(){
        TArray<uint8> Bytes;
        Bytes.Reserve(Header+Count*Stride);
        Bytes.Append(Mark,Header);
        for(int I=0;I<Count;++I){
            const FString Path=FPaths::ProjectSavedDir()/
                FString::Printf(TEXT("MP53-Direct-Champion%d.png"),I);
            FImage Source;
            if(!FImageUtils::LoadImage(*Path,Source)||Source.SizeX<Source.SizeY||
               Source.SizeY<224||Source.NumSlices!=1)return false;
            Source.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
            const int D=FMath::RoundToInt(Source.SizeY*(I==Sand::Custom::Minwoo?.799f:.842f));
            FImage Square(D,D,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
            for(int Row=0;Row<D;++Row){
                const int Start=(Source.SizeY-D+Row)*Source.SizeX+(Source.SizeX-D)/2;
                FMemory::Memcpy(Square.AsBGRA8().GetData()+D*Row,Source.AsBGRA8().GetData()+Start,D*4);
            }
            FImage Portrait;
            Square.ResizeTo(Portrait,Side,Side,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
            if(Portrait.RawData.Num()!=Stride)return false;
            for(FColor& Pixel:Portrait.AsBGRA8())Pixel.A=255;
            Bytes.Append(Portrait.RawData.GetData(),Stride);
        }
        return FFileHelper::SaveArrayToFile(Bytes,*(FPaths::ProjectSavedDir()/TEXT("Roster.bpr")));
    }
#endif
};
