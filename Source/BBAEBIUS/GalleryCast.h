#pragma once
#include "Audience.h"
#include <array>
#include <vector>

namespace Sand {
// Startup only. Use M_Audience's existing per-instance dye/linen branch
// without changing the team bake, motion atlas, face atlas or LOD mapping.
struct GalleryCast {
    using File=CrowdFile;
    using Row=std::array<int,64>;
    Row previous{},current{};
    int lastBand=-1,lastSector=-1,lastRow=-1,one=-1,two=-1;
    static_assert(File::People==6&&Cavea[0].seats<=62&&Cavea[1].seats<=62&&Cavea[2].seats<=62);
    // Called for occupied seats in the existing band, sector, row, seat order.
    // Reuse the old actor draw. Never perturb occupancy or the next seat's RNG.
    int next(int band,int sector,int row,int seat,float draw){
        if(band!=lastBand||sector!=lastSector||row!=lastRow){
            if(band==lastBand&&sector==lastSector&&row==lastRow+1)previous=current;
            else previous.fill(-1);
            current.fill(-1);one=two=-1;
            lastBand=band;lastSector=sector;lastRow=row;
        }
        if(seat<0||seat>=int(current.size())-2)return 0;
        int choices[File::People],count=0;
        for(int i=0;i<File::People;++i){
            if(i==one||i==two||i==previous[seat]||i==previous[seat+1]||i==previous[seat+2])continue;
            choices[count++]=i;
        }
        const int id=choices[int(cap(draw,0,.999999f)*count)];
        two=one;one=id;current[seat+1]=id;
        return id;
    }
    static V shape(int band,int sector,int row,int seat,float height){
        const unsigned key=unsigned(((band*22+sector)*18+row)*64+seat);
        Dice d{(key+73u)*2654435761u};
        const float breadth=.928f+.138f*d.roll();
        return {height*(.946f+.084f*d.roll()+.36f*(breadth-.99f)),height*breadth,height};
    }
    struct Dye {
        using Byte=File::Byte;
        using Word=File::Word;
        std::vector<Byte> tag;
        struct Patch {
            float lo=512,hi=-512,left=512,right=-512;
            bool protectedPart=false;
            void see(const File::Vertex& v){
                lo=fminf(lo,v.position[2]);hi=fmaxf(hi,v.position[2]);
                left=fminf(left,v.position[1]);right=fmaxf(right,v.position[1]);
                protectedPart|=v.dye[3]!=255||fabsf(v.face[0])>.0001f||fabsf(v.face[1])>.0001f;
            }
            Byte material()const{
                // Whole connected shells in the original BCW2 bind pose (cm).
                // Mixing tags within a face would interpolate skin into cloth.
                const float width=right-left,drop=hi-lo;
                if(protectedPart||lo<18||hi>149||drop<14)return 255;
                if(width>=31&&lo>=116&&drop<26)return 32; // mantle stays contrasting
                const bool robe=width>=31&&drop>=25&&lo<=109&&hi>=78;
                const bool sleeve=width>14&&lo>=80&&lo<96&&hi>121&&hi<135&&drop>=30;
                return robe||sleeve?0:255;
            }
        };
        // File::parse has already range-checked every topology index. Join
        // the small shells once for each of the 18 meshes, never per spectator.
        explicit Dye(const File::Body& body):tag(body.points,255){
            std::vector<Word> parent(body.points);
            for(Word i=0;i<body.points;++i)parent[i]=i;
            auto root=[&](Word id){
                while(parent[id]!=id){parent[id]=parent[parent[id]];id=parent[id];}
                return id;
            };
            for(Word i=0;i<body.indices;i+=3){
                const Word b=root(body.index(i+1));
                parent[root(body.index(i))]=b;
                parent[root(body.index(i+2))]=b;
            }
            std::vector<Patch> pieces(body.points);
            for(Word i=0;i<body.points;++i)pieces[root(i)].see(body.vertex(i));
            for(Word i=0;i<body.points;++i)tag[i]=pieces[root(i)].material();
        }
        File::Vertex vertex(const File::Body& body,Word i)const{
            auto v=body.vertex(i);
            if(tag[i]==255)return v;
            // Keep the baked folds but remove the saturated base hue that
            // otherwise makes every copy of a performer wear the same colour.
            if(tag[i]==0){
                const float light=.26f*v.dye[0]+.63f*v.dye[1]+.11f*v.dye[2];
                for(int c=0;c<3;++c)v.dye[c]=Byte(18.f+.34f*light+.16f*v.dye[c]);
            }
            v.dye[3]=tag[i];
            return v;
        }
    };
};
} // namespace Sand
