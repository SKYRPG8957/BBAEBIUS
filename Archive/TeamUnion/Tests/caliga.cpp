#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include "../Source/BBAEBIUS/Caliga.h"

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


void support(const Mesh& m){
    float prevX=-1,prevLift=0;
    for(int step=-60;step<=80;++step){
        float radians=step*.01f;
        SoleRoll pose=caligaRoll(m,radians);
        float low=1,loadX=0;
        for(int i=0;i<m.size;++i){
            V p=m.data[i].p,q=pose.place(p);
            assert(std::isfinite(q.len())&&q.z>=-.113002f);
            if(q.z<low){low=q.z;loadX=p.x;}
        }
        assert(near(low,-.113f));
        assert(loadX>=prevX-.00001f);
        if(step>-60)assert(std::abs(pose.lift-prevLift)<.002f);
        if(step==-60)assert(loadX<-.060f);
        if(step==80)assert(loadX>.19f);
        if(!step)assert(near(pose.lift,0));
        prevX=loadX;prevLift=pose.lift;
    }
}

void foot(const Mesh& m,int medial){
    Bounds b=inspect(m,8200);
    assert(near(b.lo.x,-.08f)&&near(b.hi.x,.215f)&&near(b.lo.z,-.113f));
    assert(near(b.hi.y-b.lo.y,.125f)&&near(b.hi.z,.039f,.001f));
    int nails=0,heel=0,ball=0,tips=0;
    float arch=1;
    V anchor={.0925f,0,-.113f};
    for(int i=0;i<m.size;++i){
        V p=m.data[i].p;
        if(near(p.x,.215f)){assert(medial*p.y>.020f);++tips;}
        if(p.x>=.018f&&p.x<=.028f)arch=std::min(arch,p.z);
        if(near(p.z,-.113f)){
            assert(m.data[i].color==Iron);
            if(p.x<-.025f)++heel;
            if(p.x>.07f)++ball;
            if((p-anchor).len()<1.e-6f)++nails;
        }
    }
    assert(heel>60&&ball>60&&nails>=8&&tips>0);
    assert(arch>-.10f&&arch<-.09f);
    // A 140 mm test stirrup, including the seated foot pitch in CastMotion.
    for(float a:{-.36f,0.f,.32f}){
        SoleRoll pose=caligaRoll(m,a);
        V centre=pose.place(anchor);
        assert(near(centre.x,.0925f)&&near(centre.y,0));
        for(int i=0;i<m.size;++i){
            V p=pose.place(m.data[i].p);
            if(std::abs(p.x-centre.x)<.024f)
                assert(.070f-std::abs(p.y)>=.00749f);
        }
    }
    // A ray through the toe slot sees the insole. The next one meets leather.
    assert(first(m,{.174f,medial*.0115f,0},Up*(-1))>.078f);
    assert(first(m,{.174f,medial*.0195f,0},Up*(-1))<.065f);
    assert(first(m,{-.12f,medial*.009f,-.048f},{1,0,0})>.08f);
    assert(first(m,{-.12f,0,-.048f},{1,0,0})<.05f);
    support(m);
}
} // namespace

int main(){
    Mesh left,right;
    caliga(left,true);caliga(right,false);
    foot(left,1);foot(right,-1);
    assert(left.size==right.size);
    for(int i=0;i<left.size;i+=3)for(int k=0;k<3;++k){
        const Vertex& a=left.data[i+k];
        const Vertex& b=right.data[i+(3-k)%3];
        V p=b.p,n=b.n;
        p.y*=-1;n.y*=-1;
        assert((a.p-p).len()<1.e-6f&&(a.n-n).len()<1.e-6f&&a.color==b.color);
    }
    int before=right.size;
    caliga(right,true);
    assert(right.size==before*2&&right.data[0].p.y<0);
    std::printf("Caliga: %d triangles per boot, 125 mm, 161 roll poses per foot\n",left.size/3);
}
