#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include "../Source/BBAEBIUS/ParadeDoor.h"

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

float measure(const ParadeLeaf& leaf,float t,int sign,Mesh& output){
    auto transform=paradeSwing(leaf,t);
    for(float z:{.72f,2.79f,5.10f}){
        V pivot=leaf.pivot+Up*z;
        assert((transform.point(pivot)-pivot).len()<.000001f);
        bool found=false;
        for(int i=0;i<leaf.hinges.size;++i)
            if((leaf.hinges.data[i].p-(pivot+Up*.256f)).len()<.000001f)found=true;
        assert(found);
    }
    output.size=0;
    for(const Mesh* part:{&leaf.planks,&leaf.bands,&leaf.handle})transform.append(output,*part);
    int end=output.size;
    paradeSwing(leaf,0).append(output,leaf.hinges);
    Bounds box=inspect(output,7500);
    assert(near(box.lo.z,.024f)&&near(box.hi.z,5.8f));
    if(!t)assert(near(sign>0?box.hi.y:-box.lo.y,2.60f));
    else if(t==1)assert(box.lo.x< -2.37f);
    float clearance=10;
    int handle=0;
    for(int i=0;i<output.size;++i){
        V p=output.data[i].p;
        clearance=std::min(clearance,sign*p.y);
        if(i>=end)assert((p-leaf.hinges.data[i-end].p).len()<1.e-6f);
        if(i>=end-leaf.handle.size&&i<end){
            V offset=p-transform.point(leaf.ring);
            if(near(offset.len(),.197f,.0002f))++handle;
        }
    }
    assert(handle>20);
    assert(clearance>.0099f);
    return clearance;
}
} // namespace

int main(){
    ParadeDoor door;
    paradeDoor(door);
    int costs=0;
    for(const ParadeLeaf* leaf:{&door.left,&door.right}){
        for(const Mesh* part:{&leaf->planks,&leaf->bands,&leaf->hinges,&leaf->handle}){
            inspect(*part,7000);costs+=part->size/3;
            // For 0..90 degrees both sine and cosine are nonnegative. Bound
            // the full inward sweep, including angles between frame samples.
            for(int i=0;i<part->size;++i){
                V p=part->data[i].p;
                float inward=std::max(0.f,2.545f-std::abs(p.y));
                float ahead=std::max(0.f,p.x-leaf->pivot.x);
                assert(2.545f-std::hypot(inward,ahead)>.0099f);
            }
        }
    }
    Mesh left,right;
    float opening[101]{};
    V last{};
    for(int frame=0;frame<=200;++frame){
        int step=100-std::abs(100-frame);
        float t=step/100.f;
        float a=measure(door.left,t,-1,left),b=measure(door.right,t,1,right);
        assert(near(a,b));
        float width=a+b;
        if(frame<=100){
            opening[step]=width;
            if(step)assert(opening[step-1]<=width+.00001f);
        }else assert(near(width,opening[step]));
        auto pose=paradeSwing(door.left,t);
        V edge=pose.point({0,-.010f,2.5f});
        if(frame)assert((edge-last).len()<.061f);
        if(t>0)assert(edge.x<0);
        last=edge;
    }
    assert(near(opening[0],.020f)&&opening[100]>4.76f);
    assert(opening[60]>2.f);
    assert(near(paradeSwing(door.left,-1).s,0)&&near(paradeSwing(door.right,2).s,-1));
    assert(near(paradeSwing(door.left,NAN).s,0));
    int count=door.left.planks.size;
    paradeDoor(door);
    assert(door.left.planks.size==count);
    std::printf("ParadeDoor: %d triangles, opening at 0/60/100%% %.4f / %.4f / %.4f m\n",
                costs,opening[0],opening[60],opening[100]);
}
