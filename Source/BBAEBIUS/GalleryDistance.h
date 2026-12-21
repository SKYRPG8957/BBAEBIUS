#pragma once
#include "Audience.h"
#include <array>

namespace Sand {
// A spectator a handful of pixels high needs the motion of a gesture, not
// every fold of a sleeve. Bind each corner to the existing far clip atlas.
// No new animation clock, bake or material, even when a sector stands up.
struct DistantSpectator {
    using Body=CrowdFile::Body;
    using Vertex=CrowdFile::Vertex;
    using Word=CrowdFile::Word;
    struct Point{Vertex vertex{};Word track=0;};
    std::array<Point,21> points{};
    static constexpr Word indices[]={
        0,3,1, 1,3,4, 1,4,2, 2,4,5,       // folded tunic
        6,8,7, 7,8,9, 10,12,11, 11,12,13, // forearms
        14,16,15, 15,16,17, 18,20,19      // face and hair
    };
    static Word closest(const Body& b,float y,float z){
        Word id=0;
        float best=1.e9f;
        for(Word i=0;i<b.points;++i){
            auto p=b.vertex(i);
            float dy=p.position[1]-y,dz=p.position[2]-z;
            float d=dy*dy+dz*dz+.09f*p.position[0]*p.position[0];
            if(d<best){best=d;id=i;}
        }
        return id;
    }
    explicit DistantSpectator(const Body& b){
        float crown=0;
        for(Word i=0;i<b.points;++i)crown=fmaxf(crown,b.vertex(i).position[2]);
        float h=crown/173.f;
        using Tone=std::array<unsigned char,4>;
        constexpr Tone hem={32,24,21,0},fold={67,57,45,0},collar={90,72,56,0};
        constexpr Tone face={113,60,33,255},hair={16,7,4,255};
        auto point=[&](int i,float x,float y,float z,Word track,Tone colour){
            auto& v=points[i].vertex;
            points[i].track=track;
            v.position[0]=x;v.position[1]=y;v.position[2]=z*h;
            v.normal[0]=1;v.normal[1]=y*.016f;v.normal[2]=.13f;
            v.fabric[0]=y*.015f;v.fabric[1]=z*.015f;
            for(int k=0;k<4;++k)v.dye[k]=colour[k];
        };
        for(int i=0;i<3;++i){
            float y=float(i-1);
            point(i,i==1?12:0,y*20,3,closest(b,y*12,5),hem);
            point(i+3,i==1?14:0,y*23,139,closest(b,y*18,134*h),i==1?collar:fold);
        }
        for(int side:{-1,1}){
            const int i=side<0?6:10;
            const auto hand=closest(b,side*36,74*h),elbow=closest(b,side*29,118*h);
            point(i,7,side*30-5,77,hand,face);point(i+1,7,side*30+5,77,hand,face);
            point(i+2,4,side*22-7,135,elbow,fold);point(i+3,4,side*22+7,135,elbow,fold);
        }
        const auto head=closest(b,0,156*h);
        point(14,8,-9,136,head,face);point(15,8,9,136,head,face);
        point(16,9,-12,163,head,face);point(17,9,12,163,head,face);
        point(18,10,-14,161,head,hair);point(19,10,14,161,head,hair);
        point(20,10,0,173,head,hair);
    }
};
} // namespace Sand
