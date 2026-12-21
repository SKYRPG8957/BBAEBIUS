#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include "../Source/BBAEBIUS/ArenaBrazier.h"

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


void structure(const Mesh& m,BrazierMount mount,float scale){
    Bounds b=inspect(m,7600);
    assert(near(b.lo.z,0)&&near(b.hi.z,.769f*scale));
    assert(near(mount.fire.x,0)&&near(mount.fire.y,0)&&near(mount.fire.z,.782f*scale));
    V moment;
    double volume=0;
    float reach=0;
    int pads[3]{};
    for(int i=0;i<m.size;i+=3){
        V p=m.data[i].p,q=m.data[i+1].p,r=m.data[i+2].p;
        float weight=dot(p,cross(q,r))/6;
        volume+=weight;
        moment=moment+(p+q+r)*(weight*.25f);
        if(near(p.z,0)&&near(q.z,0)&&near(r.z,0)){
            assert(m.data[i].n.z<-.999f);
            for(int k=0;k<3;++k){
                V centre=dir(k*Tau/3)*(.307f*scale);
                if(((p+q+r)*(1.f/3)-centre).len()<.0521f*scale)++pads[k];
            }
        }
        for(V v:{p,q,r})if(near(v.z,0))reach=std::max(reach,v.len());
    }
    assert(near(reach,mount.footRadius)&&near(reach,.359f*scale));
    assert(volume>.004*scale*scale*scale);
    V centre=moment*(1.f/float(volume));
    assert(centre.z>0&&centre.z<b.hi.z);
    for(int k=0;k<3;++k){
        assert(pads[k]==12);
        V edge=dir((k+.5f)*Tau/3);
        assert(.1535f*scale-dot(centre,edge)>.14f*scale);
    }
}

void contents(const Mesh& m,BrazierMount mount,float scale){
    int coals=0,ash=0;
    for(int i=0;i<m.size;++i){
        Vertex v=m.data[i];
        V p=v.p*(1/scale);
        if(v.color==Tripod::Ash){
            assert(p.z>=.6199f&&p.z<=.6601f&&std::hypot(p.x,p.y)<.29f);
            ++ash;
        }
        if(v.color==Tripod::Ember||v.color==0x302725||v.color==0x221a19||
           v.color==0x4f2319||v.color==Black){
            assert(p.z>.640f&&p.z<.744f&&std::hypot(p.x,p.y)<.255f);
            ++coals;
        }
    }
    assert(coals>300&&ash>100);
    float centre=first(m,mount.fire,Up*(-1));
    assert(centre>.039f*scale&&centre<.055f*scale);
    for(int j=0;j<20;++j){
        V d=dir(Tau*j/20);
        assert(near(first(m,mount.fire+d*(.253f*scale),Up*(-1)),.122f*scale));
        float wall=first(m,Up*(.748f*scale),d);
        assert(wall>.255f*scale&&wall<.325f*scale);
    }
}

void handles(const Mesh& m,BrazierMount mount,float scale){
    for(int s:{-1,1}){
        V pin=mount.hinges[s>0],out={0,float(s),0};
        V top=pin+out*(.10f*scale);
        float bolt=first(m,top,out*(-1));
        assert(bolt>.069f*scale&&bolt<.08f*scale);
        V hole=top-Up*(.084f*scale);
        assert(first(m,hole,out*(-1))>.16f*scale);
        // The far ten-sided loop cuts a chord across the lowest 36-degree arc.
        float contact=first(m,hole-Up*(.084f*scale),out*(-1))/scale;
        assert(contact>.0879f&&contact<.093f);
        assert(first(m,pin+out*(.018f*scale),out*(-1))<.10f*scale);
    }
}
} // namespace

int main(){
    for(bool large:{false,true}){
        int high=0;
        for(bool farView:{false,true}){
            Mesh m;
            auto mount=arenaBrazier(m,large,farView);
            float scale=large?1.f:.72f;
            structure(m,mount,scale);
            contents(m,mount,scale);
            handles(m,mount,scale);
            if(farView)assert(m.size*9<high);
            else high=m.size;
            std::printf("Brazier %s %s: %d triangles, fire %.5f m, radius %.5f m\n",
                        large?"large":"small",farView?"far":"near",m.size/3,mount.fire.z,mount.footRadius);
        }
    }
}
