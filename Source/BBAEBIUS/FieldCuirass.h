#pragma once
#include "ArenaWear.h"

namespace Sand {
// Parallel hits in a twenty-person room must not cook whole breastplates
// on the game thread. Keep the triangles common to all three pre-break
// levels once and swap the small changed areas by section visibility.
// The open, buckled shell has different topology and gets one full section.
struct FieldCuirass {
    static constexpr int Common=0,Intact=1,Light=2,Deep=3,Broken=4,Count=5;
    Mesh parts[Count];

    static constexpr bool visible(int part,int stage){
        return stage==3?part==Broken:(part==Common||part==stage+Intact);
    }
    static bool same(const Vertex& a,const Vertex& b){
        return a.color==b.color&&a.p.x==b.p.x&&a.p.y==b.p.y&&a.p.z==b.p.z&&
               a.n.x==b.n.x&&a.n.y==b.n.y&&a.n.z==b.n.z;
    }
    static void append(Mesh& to,const Mesh& source,int first,int end){
        for(int i=first;i<end;++i){
            const auto& v=source.data[i];
            to.put(v.p,v.n,v.color);
        }
    }
    bool prepare(const Mesh& intact,int style,int gear,bool heavy){
        if(!intact.size||intact.size%3||!ArenaKit::active(gear))return false;
        for(auto& m:parts)m.size=0;
        Mesh light,deep;
        append(light,intact,0,intact.size);
        append(deep,intact,0,intact.size);
        ArenaWear::scar(light,ArenaWear::Breast,1);
        ArenaWear::scar(deep,ArenaWear::Breast,2);
        if(light.size<intact.size||deep.size<intact.size)return false;
        for(int i=0;i<intact.size;i+=3){
            bool shared=true;
            for(int j=i;j<i+3;++j)
                shared&=same(intact.data[j],light.data[j])&&same(intact.data[j],deep.data[j]);
            if(shared)append(parts[Common],intact,i,i+3);
            else{
                append(parts[Intact],intact,i,i+3);
                append(parts[Light],light,i,i+3);
                append(parts[Deep],deep,i,i+3);
            }
        }
        append(parts[Light],light,intact.size,light.size);
        append(parts[Deep],deep,intact.size,deep.size);
        ArenaWear::chest(parts[Broken],style,gear,heavy,3);
        for(const auto& m:parts)if(!m.size||m.size%3)return false;
        return true;
    }
};
} // namespace Sand
