#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include "../Source/BBAEBIUS/Scutum.h"

using namespace Sand;

namespace {
bool near(float a,float b,float eps=1.e-5f){return std::abs(a-b)<eps;}

struct Bounds {
    V lo{1e6f,1e6f,1e6f},hi{-1e6f,-1e6f,-1e6f};
    void add(V p){
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
};

Bounds inspect(const Mesh& m,int budget){
    assert(m.size>0&&m.size%3==0&&m.size<=3*budget);
    Bounds box;
    for(int i=0;i<m.size;i+=3){
        const Vertex* t=m.data+i;
        V n=cross(t[1].p-t[0].p,t[2].p-t[0].p);
        float area2=n.len();
        assert(std::isfinite(area2)&&area2>1.e-9f);
        for(int j=0;j<3;++j){
            const Vertex& v=t[j];
            assert(std::isfinite(v.p.len())&&near(v.n.len(),1.f,.0002f));
            assert(dot(v.n,n)>.999f*area2);
            box.add(v.p);
        }
    }
    return box;
}

float radius(const Mesh& mesh){
    float r=0;
    for(int i=0;i<mesh.size;++i){
        V p=mesh.data[i].p;
        r=std::max(r,std::hypot(p.x,p.y));
    }
    return r;
}

// Orthographic front/back visibility. Limit Z to separate grip, board and boss.
float surface(const Mesh& m,float x,float y,bool front,float low=-1,float high=1,Tint material=0){
    float hit=front?-10.f:10.f;
    for(int i=0;i<m.size;i+=3){
        const Vertex* t=m.data+i;
        if(material&&t->color!=material)continue;
        if((front?1:-1)*t->n.z<.001f)continue;
        V a=t->p,b=t[1].p-a,c=t[2].p-a;
        float det=b.x*c.y-b.y*c.x;
        float u=((x-a.x)*c.y-(y-a.y)*c.x)/det;
        float v=((y-a.y)*b.x-(x-a.x)*b.y)/det;
        if(u<-.00001f||v<-.00001f||u+v>1.00001f)continue;
        float z=a.z+u*b.z+v*c.z;
        if(z>=low&&z<=high)hit=front?std::max(z,hit):std::min(z,hit);
    }
    assert(std::abs(hit)<1);
    return hit;
}

void clearance(const Mesh& m){
    // No triangle may enter a finger box above the transverse leather grip.
    for(int i=0;i<m.size;i+=3){
        Bounds b;
        for(int k=0;k<3;++k)b.add(m.data[i+k].p);
        assert(b.lo.x>=.044f||b.hi.x<=-.044f||b.lo.y>=.058f||b.hi.y<=-.058f||
               b.lo.z>=.085f||b.hi.z<=.020f);
    }
    for(int k=-6;k<=6;++k){
        float y=k*.010f;
        float back=surface(m,.0005f,y,false);
        float top=surface(m,.0005f,y,true,-1,.025f);
        float inside=surface(m,.0005f,y,false,.025f);
        assert(back<-.014f&&top-back>.029f&&top-back<.037f);
        assert(inside-top>.085f&&inside<.116f);
    }
    for(int s:{-1,1}){
        assert(surface(m,0,s*.096f,false)<-.011f);
        assert(surface(m,.005f,s*.096f,true,.08f,.115f)>.103f);
    }
}
} // namespace

int main(){
    // Geometry signatures ignore tint. Each bit is a raised sample on the curved board.
    bool pattern[6][240]{};
    for(int style=-1;style<5;++style){
        Mesh m,legacy;
        buckler(legacy,style);
        assert(scutum(m,style));
        Bounds b=inspect(m,15500);
        assert(near(radius(m),radius(legacy))&&near(radius(m),.35f));
        assert(near(b.hi.x,.35f)&&near(b.lo.x,-.35f)&&near(b.hi.y,.35f)&&near(b.lo.y,-.35f));
        assert(near(b.hi.z,.193f)&&near(b.lo.z,-.020f));
        assert(near(surface(m,.002f,.002f,true),.193f));
        assert(surface(m,.002f,.002f,false)<-.016f);
        assert(surface(m,.348f,0,true)-surface(m,.348f,0,false)>.020f);
        clearance(m);
        for(int j=0;j<240;++j){
            float r=.154f+(j/80)*.057f;
            V p=dir((j%80+.23f)*Tau/80)*r;
            float deck=.132f-.5f*r*r;
            float front=surface(m,p.x,p.y,true);
            constexpr Tint hide[]={0x132738,0x661a16,0x153635,0x513516,0x421832,0x181a20};
            float board=surface(m,p.x,p.y,true,.06f,deck+.00001f,hide[style+1]);
            float back=surface(m,p.x,p.y,false);
            assert(near(board,deck,.0006f)&&front>=board&&front<deck+.007f);
            if(std::abs(std::abs(p.y)-.096f)>.025f)assert(near(board-back,.018f,.0001f));
            pattern[style+1][j]=front>deck+.001f;
        }
        for(int i=0;i<=style;++i){
            int differences=0;
            for(int j=0;j<240;++j)differences+=pattern[i][j]!=pattern[style+1][j];
            assert(differences>=12);
        }
        std::printf("Scutum %d: %d triangles, diameter %.3f m\n",style,m.size/3,2*radius(m));
    }
    Mesh bad;
    assert(!scutum(bad,-2)&&!scutum(bad,5)&&!bad.size);
}
