#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include "../Source/BBAEBIUS/SwordSleeve.h"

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

V mirror(V p){return {p.x,-p.y,p.z};}

void measure(const Mesh& m,V joint,V delta,V plane,bool upper){
    inspect(m,6300);
    float reach=0,radius=0;
    int thread=0,metal=0,seam=0,cuff=0;
    for(int i=0;i<m.size;++i){
        const Vertex& v=m.data[i];
        V offset=v.p-joint;
        float along=dot(offset,delta.unit());
        assert(dot(offset,plane)>-2.e-6f);
        if(std::abs(dot(offset,plane))<2.e-6f)++seam;
        float r=cross(offset,delta.unit()).len();
        if(near(along,delta.len())){
            assert(upper?(r>.069f&&r<.075f):(r>.037f&&r<.043f));
            ++cuff;
        }
        if(v.color==Linen)++thread;
        if(v.color==Brass)++metal;
        reach=std::max(reach,along);
        radius=std::max(radius,r);
    }
    assert(near(reach,delta.len())&&radius<.095f&&radius>.061f);
    assert(cuff>100&&thread>1000&&metal>1000&&seam>=144);
}

// Match both rims from the two independent meshes, not just their endpoints.
void jointFit(const Mesh& upper,const Mesh& lower,V joint,V plane){
    int samples=0;
    for(int i=0;i<upper.size;++i){
        V p=upper.data[i].p;
        if(std::abs(dot(p-joint,plane))>2.e-6f)continue;
        float gap=1;
        for(int j=0;j<lower.size;++j){
            V q=lower.data[j].p;
            gap=std::min(gap,(p-q).len());
            if(gap<2.e-6f)break;
        }
        assert(gap<2.e-6f);
        ++samples;
    }
    assert(samples>=144);
}

V threadCentre(const Mesh& m){
    V sum;
    int count=0;
    for(int i=0;i<m.size;++i)if(m.data[i].color==Linen){
        sum=sum+m.data[i].p;
        ++count;
    }
    assert(count>0);
    return sum*(1.f/count);
}
}

int main(){
    Mesh upper,lower;
    constexpr V elbow{.11f,.13f,.04f},bend{1,0,0};
    int vertices=0;
    for(int degrees=0;degrees<=135;++degrees){
        float angle=degrees*Tau/360;
        for(float length:{.19f,.27f,.40f}){
            V arm=Up*(length+.03f);
            V wrist=(bend*sinf(angle)-Up*cosf(angle))*length;
            V plane=(wrist.unit()-Up).unit();
            for(float roll:{-1.65f,0.f,1.65f}){
                upper.size=lower.size=0;
                assert(swordSleeve(upper,lower,elbow+arm,elbow,wrist,bend,false,roll));
                measure(upper,elbow,arm,plane*(-1),true);
                measure(lower,elbow,wrist,plane,false);
                if(!vertices)vertices=upper.size+lower.size;
                assert(upper.size+lower.size==vertices);
                if(degrees%15==0)jointFit(upper,lower,elbow,plane);
            }
        }
    }
    // Armory.inl reference wrist vector with a non-axis-aligned upper bone.
    V arm={-.03f,.02f,.3f},wrist={.103f,.02f,-.25f};
    Mesh leftU,leftL,restU,restL;
    upper.size=lower.size=0;
    assert(swordSleeve(upper,lower,elbow+arm,elbow,wrist,bend,false,1.3f));
    assert(swordSleeve(leftU,leftL,mirror(elbow+arm),mirror(elbow),mirror(wrist),bend,true,1.3f));
    assert(swordSleeve(restU,restL,elbow+arm,elbow,wrist,bend,false,0));
    for(const Mesh* mesh:{&leftU,&leftL,&restU,&restL,&upper,&lower})inspect(*mesh,6300);
    assert((mirror(threadCentre(upper))-threadCentre(leftU)).len()<1.e-5f);
    assert((mirror(threadCentre(lower))-threadCentre(leftL)).len()<1.e-5f);
    for(int i=0;i<upper.size;++i)assert((upper.data[i].p-restU.data[i].p).len()<1.e-6f);
    int turned=0;
    for(int i=0;i<lower.size;++i){
        V a=restL.data[i].p-elbow,b=lower.data[i].p-elbow;
        if(near(dot(a,wrist.unit()),wrist.len())){
            V x=cross(a,wrist).unit(),y=cross(b,wrist).unit();
            assert(near(dot(x,y),cosf(1.3f),.0001f));
            ++turned;
        }
    }
    assert(turned>100);
    assert(!swordSleeve(upper,lower,arm,{},V{},bend,false,0));
    assert(!swordSleeve(upper,lower,arm,{},arm,bend,false,0));
    assert(!swordSleeve(upper,lower,arm,{},wrist,bend,false,NAN));
    assert(!swordSleeve(upper,upper,arm,{},wrist,bend,false,0));
    assert(upper.size+lower.size==vertices);
    std::printf("SwordSleeve 0..135 deg, 3 lengths x 3 rolls: %d + %d triangles\n",
                upper.size/3,lower.size/3);
}
