#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include "../Source/BBAEBIUS/HonorBox.h"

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


int measure(bool royal,bool farView){
    Mesh m;
    HonorSeat seat=honorBox(m,royal,farView);
    Bounds b=inspect(m,farView?1000:10000);
    assert(near(b.lo.z,0)&&b.hi.z>(royal?1.3f:1.1f));
    assert(near(-b.lo.y,b.hi.y)&&b.hi.y<=.41f);
    assert(near(b.hi.y,royal?.390f:.371f));
    float pad=first(m,seat.pelvis,Up*(-1));
    assert(near(pad,.10f)&&near(seat.pelvis.z-pad,.46f));
    for(V elbow:{seat.leftElbow,seat.rightElbow}){
        assert(near(first(m,elbow+Up*.2f,Up*(-1)),.2f));
        assert(near(elbow.z-seat.pelvis.z+pad,.266f));
    }
    float spacing=(seat.rightElbow-seat.leftElbow).len();
    assert(near(spacing,royal?.682f:.644f));
    float gap=0;
    for(int s:{-1,1})gap+=first(m,{0,0,.716f},{0,float(s),0});
    assert(near(gap,spacing-.088f)&&gap>.55f);
    bool feet[2][2]{};
    for(int i=0;i<m.size;i+=3){
        Bounds box;
        for(int j=i;j<i+3;++j){
            V p=m.data[j].p;
            box.add(p);
            if(near(p.z,0))feet[p.x>0][p.y>0]=true;
        }
        // Keep a 44 cm wide leg corridor ahead of the seat clear of any triangle.
        assert(box.hi.x<.29f||box.lo.y>.22f||box.hi.y<-.22f||box.lo.z>.66f);
    }
    for(auto& pair:feet)assert(pair[0]&&pair[1]);
    int open=0,closed=0;
    for(int j=-20;j<=20;++j)for(int k=0;k<9;++k){
        float hit=first(m,{0,.012f*j,.62f+.038f*k},{-1,0,0});
        if(hit>1)++open;
        else{assert(hit>.22f&&hit<.39f);++closed;}
    }
    assert(open>80&&closed>35);
    if(!farView){
        // Sample across the front pleats, counting independent slope reversals.
        float previous=0,slope=0;
        int folds=0;
        for(int k=-40;k<=40;++k){
            float h=first(m,{.213f,k*.005f,.55f},Up*(-1));
            assert(h>.065f&&h<.135f);
            if(k>-39&&(h-previous)*slope<0)++folds;
            slope=h-previous;previous=h;
        }
        assert(folds>=5);
    }
    float lo=10,hi=-10;
    for(int j=0;j<6;++j){
        float rowMin=10,rowMax=-10;
        for(int i=0;i<m.size;++i){
            float y=m.data[i].p.y+(j-2.5f)*.84f;
            rowMin=std::min(rowMin,y);rowMax=std::max(rowMax,y);
        }
        if(j)assert(rowMin-hi>.059f);
        lo=std::min(rowMin,lo);hi=rowMax;
    }
    assert(near(hi-lo,royal?4.980f:4.942f));
    std::printf("%s %s: %d triangles, six seats %.3f m, clear %.3f m\n",
                royal?"imperial":"guest",farView?"far":"near",m.size/3,hi-lo,gap);
    return m.size/3;
}
} // namespace

int main(){
    for(bool royal:{false,true}){
        int high=measure(royal,false),low=measure(royal,true);
        assert(low*10<high);
    }
}
