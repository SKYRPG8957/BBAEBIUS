#include "../Source/BBAEBIUS/WoundPaint.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace Sand;
int main(){
    Mesh m;WoundMark w;
    assert(!WoundPaint::append(m,w,{},Up,{1,0,0},false));
    int count=0;
    for(auto kind:{WoundKind::Graze,WoundKind::Cut,WoundKind::Puncture,WoundKind::Bruise})
    for(bool metal:{false,true})for(int zone:{Chest,Arm,Leg,Head})for(int n=0;n<24;++n){
        m.size=0;
        const V p={19,-5,1};
        const V fwd=dir(n*Tau/24),axis=(fwd+Up*.31f).unit();
        w.kind=kind;w.zone=zone;w.bone=4;w.severity=.84f;w.swelling=.91f;
        assert(WoundPaint::append(m,w,p,axis,fwd.right(),metal));
        assert(m.size==6*WoundPaint::Strips*WoundPaint::Slices);
        float highest=0;
        for(int i=0;i<m.size;i+=3){
            const auto& a=m.data[i];const auto& b=m.data[i+1];const auto& c=m.data[i+2];
            assert(fabsf(a.n.len()-1)<.0001f&&dot(cross(b.p-a.p,c.p-a.p),a.n)>0);
            assert((a.p-p).len()<.105f&&dot(a.n,axis)>0);
            highest=fmaxf(highest,dot(a.p-p,axis));
        }
        assert(highest>0&&highest<.024f);
        if(!metal&&kind==WoundKind::Bruise)assert(highest>.014f);
        ++count;
    }
    assert(!WoundPaint::append(m,w,{},Up,Up,false));
    assert(!WoundPaint::append(m,w,{},Up*0.f,{1,0,0},false));
    std::printf("%d live orientations, closed bruising, open cuts, graze, point and metal relief OK\n",count);
}
