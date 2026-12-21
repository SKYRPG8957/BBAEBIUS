"""Submit shared vertices at the cape and collar seams; retain their split normals and trim."""
from pathlib import Path
import shutil,sys
src,dst=[Path(x)/'Source/BBAEBIUS' for x in sys.argv[1:]]
if src.resolve()==dst.resolve():raise ValueError('Need separate snapshots')
shutil.copytree(src,dst,dirs_exist_ok=True)
def patch(name,old,new):
    path=dst/name
    code=path.read_text(encoding='utf8')
    assert code.count(old)==1,old
    path.write_text(code.replace(old,new),encoding='utf8',newline='\n')
host='ArenaMode.cpp'
patch(host,'    void Upload(UProceduralMeshComponent* Geo,int32 Section,const Sand::Mesh& Mesh)', '''    // Each source quad is two triangles. Reuse only vertices for which
    // position, shading normal and colour are identical. Never combine the
    // coincident points of a dormant blood spray or a folded cape.
    struct FIndexedCloth {
        TArray<int32> Original,Map,Triangles;
        TArray<FVector> Pos,Normal;
        TArray<FColor> Colour;
        bool Same(const Sand::Vertex& A,const Sand::Vertex& B)const{
            return A.color==B.color&&A.p.x==B.p.x&&A.p.y==B.p.y&&A.p.z==B.p.z&&
                A.n.x==B.n.x&&A.n.y==B.n.y&&A.n.z==B.n.z;
        }
        void Build(const Sand::Mesh& M){
            Map.Reset(M.size);Original.Reset(M.size);Triangles.Reset(M.size);
            // The shoulder panel has a permanent 128 by 24 grid and changes
            // dye across embroidered rows. Use a separate edge per dye.
            constexpr int Begin=360*3,End=Begin+128*24*6;
            int32 Grid[128][25][2]={};
            for(int32 I=0;I<M.size;I++){
                int32 Id=-1;
                if(I>=Begin&&I<End){
                    const int32 Cell=(I-Begin)/6,V=(I-Begin)%6;
                    const int32 U=(Cell/24+(V==2||V==4||V==5))%128;
                    const int32 J=Cell%24+(V==1||V==2||V==4);
                    // Each grid point belongs to no more than two row bands.
                    for(auto& Slot:Grid[U][J]){
                        if(!Slot){Slot=Original.Num()+1;break;}
                        if(Same(M.data[I],M.data[Original[Slot-1]])){Id=Slot-1;break;}
                    }
                }else if(I>=End){
                    const int Offset=I%6;
                    if(Offset>=3){
                        const int32 Start=I-Offset;
                        for(int J=Start;J<Start+3;J++)if(Same(M.data[I],M.data[J])){
                            Id=Map[J];break;
                        }
                    }
                }
                if(Id<0)Id=Original.Add(I);
                Map.Add(Id);
            }
            for(int I=0;I<M.size;I+=3){
                Triangles.Add(Map[I]);Triangles.Add(Map[I+2]);Triangles.Add(Map[I+1]);
            }
            Pos.SetNumUninitialized(Original.Num());Normal.SetNumUninitialized(Original.Num());Colour.SetNumUninitialized(Original.Num());
            UE_LOG(LogTemp,Display,TEXT("CLOTH_BUFFER in=%d unique=%d"),M.size,Original.Num());
        }
        void Submit(UProceduralMeshComponent* Geo,const Sand::Mesh& M){
            bool Init=Map.Num()!=M.size;
            // If a submerged seam reappears, split it before the draw.
            if(!Init)for(int I=0;I<M.size;I++){
                const int Source=Original[Map[I]];
                if(Source!=I&&!Same(M.data[Source],M.data[I])){Init=true;break;}
            }
            if(Init)Build(M);
            for(int I=0;I<Original.Num();I++){
                const auto& V=M.data[Original[I]];
                Pos[I]=WorldPoint(V.p);Normal[I]=FVector(V.n.x,V.n.y,V.n.z);
                auto C=V.color;
                FLinearColor L=FLinearColor::FromSRGBColor(FColor(C>>16,(C>>8)&255,C&255));
                L.A=(C==Sand::Gold||C==Sand::Brass||C==Sand::Silver||C==Sand::Iron)?.57f:0;
                Colour[I]=L.ToFColor(false);
            }
            if(Init)Geo->CreateMeshSection(0,Pos,Triangles,Normal,TArray<FVector2D>(),Colour,TArray<FProcMeshTangent>(),false);
            else Geo->UpdateMeshSection(0,Pos,Normal,TArray<FVector2D>(),Colour,TArray<FProcMeshTangent>());
        }
    } Woven;
    void Upload(UProceduralMeshComponent* Geo,int32 Section,const Sand::Mesh& Mesh)''')
patch(host,'    Runtime->Upload(Geometry,0,Runtime->Characters);','''    const double TimeStitch=FPlatformTime::Seconds();
    Runtime->Woven.Submit(Geometry,Runtime->Characters);
    const double TimeLens=FPlatformTime::Seconds();''')
patch(host,'dress=%.3f rain=%.3f','dress=%.3f stitch=%.3f buffer=%.3f lens=%.3f rain=%.3f')
patch(host,'(FPlatformTime::Seconds()-TimeWeather)*1000,BannerPoints);','''(TimeStitch-TimeDress)*1000,(TimeLens-TimeStitch)*1000,(TimeWeather-TimeLens)*1000,
            (FPlatformTime::Seconds()-TimeWeather)*1000,BannerPoints);''')

