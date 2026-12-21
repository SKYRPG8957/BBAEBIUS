#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include "../Source/BBAEBIUS/ShellCorslet.h"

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
            assert(dot(v.n,n)>.84f*area2);
            box.add(v.p);
        }
    }
    return box;
}

// Find the nearest triangle crossing on the positive half of an arbitrary ray.
float first(const Mesh& m,V eye,V ray){
    float best=10;
    for(int i=0;i<m.size;i+=3){
        const Vertex* t=m.data+i;
        V a=t[0].p,b=t[1].p-a,c=t[2].p-a;
        V p=cross(ray,c);
        float det=dot(b,p);
        if(std::abs(det)<1.e-10f)continue;
        float u=dot(eye-a,p)/det;
        V q=cross(eye-a,b);
        float v=dot(ray,q)/det,d=dot(c,q)/det;
        if(u>=-1.e-5f&&v>=-1.e-5f&&u+v<=1.00001f&&d>0)best=std::min(d,best);
    }
    return best;
}

void apertures(const Mesh& m){
    for(int k=0;k<32;++k){
        V delta=dir(k*Tau/32);
        assert(first(m,delta*.084f+Up*.01f,Up)>1);
        for(int s:{-1,1}){
            V eye={delta.x*.057f,0,.184f+delta.y*.057f};
            V ray={0,float(s),0};
            assert(first(m,eye,ray)>1);
        }
        // The yoke closes over each shoulder, keeping the neck hole separate.
        assert(first(m,delta*.148f+Up*.34f,Up*(-1))<.10f);
    }
    for(int s:{-1,1}){
        V ray={0,float(s),0};
        for(V p:{V{.117f,0,.18f},V{-.119f,0,.18f},V{0,0,.085f},V{0,0,.269f}}){
            float d=first(m,p,ray);
            assert(d>.13f&&d<.29f);
        }
        // Two protruding latch pins cross the leather straps on each side.
        for(float z:{-.030f,.050f}){
            float centre=first(m,{0,s*.34f,z},ray*(-1));
            float below=first(m,{0,s*.34f,z-.012f},ray*(-1));
            assert(centre+.001f<below);
        }
    }
}

void seam(const Mesh& m,int index){
    // Sample all 50 interior rings at the shared front meridian. All six
    // incident outside triangles must see exactly the same smoothed normal.
    for(int j=1;j<Cuirass::Top;++j){
        V p=Cuirass::sample(0,j,index);
        V normal;
        int count=0;
        for(int i=0;i<m.size;++i){
            Vertex v=m.data[i];
            if((v.p-p).len()<1.e-6f){
                if(count)assert(dot(normal,v.n)>.99999f);
                normal=v.n;
                ++count;
            }
        }
        assert(count==6);
        assert(normal.x>0&&std::abs(normal.y)<1.e-6f);
    }
}

struct Stamp {bool hit[9][17]{};};
void crests(const Mesh& m,int index,Stamp& mask){
    Mesh plate;
    Cuirass::shell(plate,index);
    inspect(plate,26000);
    seam(plate,index);
    int raised=0;
    for(int j=0;j<9;++j)for(int k=0;k<17;++k){
        V eye={.4f,(k-8)*.018f,.108f+.016f*j},ray={-1,0,0};
        float base=first(plate,eye,ray);
        float depth=base-first(m,eye,ray);
        assert(base<.32f&&depth>=-1.e-6f&&depth<.016f);
        mask.hit[j][k]=depth>.0015f;
        raised+=mask.hit[j][k];
    }
    assert(raised>=10);
    if(index==5)assert(raised>30&&mask.hit[4][8]);
}

int differences(const Stamp& a,const Stamp& b){
    int changed=0;
    for(int j=0;j<9;++j)for(int k=0;k<17;++k)
        changed+=a.hit[j][k]!=b.hit[j][k];
    return changed;
}
} // namespace

int main(){
    Stamp masks[6]{};
    constexpr int cost[]={35404,34216,34016,34288,34104,34760};
    for(int style=-1;style<=4;++style){
        Mesh m;
        assert(shellCorslet(m,style));
        Bounds b=inspect(m,36000);
        assert(m.size==3*cost[style+1]);
        assert(near(b.lo.z,-.09f)&&near(b.hi.z,.31f));
        assert(b.hi.y>=.24f&&b.hi.y<=.29f&&near(b.lo.y,-b.hi.y));
        assert(b.hi.x>=.19f&&b.hi.x<=.215f&&b.lo.x<=-.19f&&b.lo.x>=-.215f);
        apertures(m);
        crests(m,style<0?5:style,masks[style+1]);
        for(int i=0;i<=style;++i)assert(differences(masks[i],masks[style+1])>=8);
        auto profile=[&](float y,float z){return .4f-first(m,{.4f,y,z},{-1,0,0});};
        float chest=profile(.064f,.17f),waist=profile(.064f,-.048f);
        assert(chest>waist+.035f&&chest>profile(.064f,.26f)+.02f);
        // Paired pectoral and abdominal volumes flank a recessed sternum.
        for(float y:{-.043f,.043f}){
            assert(profile(y,.185f)>profile(0,.185f)+.008f);
            assert(profile(y,.09f)>profile(0,.09f)+.010f);
            assert(profile(y,.04f)>profile(0,.04f)+.009f);
        }
        float relief=0;
        // Sample both the crests and the intervening slopes at 10 mm steps.
        for(int k=0;k<=11;++k){
            float z=.01f*k;
            relief+=std::abs(profile(.107f,z)-2*profile(.107f,z-.01f)+profile(.107f,z-.02f));
        }
        assert(relief>.02f);
        std::printf("Corslet %d: %d triangles, half-width %.4f m, front %.4f m\n",
                    style,m.size/3,b.hi.y,b.hi.x);
    }
    Mesh invalid;
    assert(!shellCorslet(invalid,5)&&!shellCorslet(invalid,-2)&&!invalid.size);
}
