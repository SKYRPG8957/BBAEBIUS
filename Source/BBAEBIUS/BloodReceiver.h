#pragma once
#include "SurfaceHit.h"
#include "Scene.h"
#include <vector>
#include <algorithm>

namespace Sand {
// Local-space receiver. A swept droplet is consumed only by the nearest
// actual triangle. Leaf ordering is private to this cache, never to the rig.
struct BloodReceiver {
    struct Triangle { V a,b,c; };
    struct Span {
        V lo,hi;
        int start=0,end=0,child=0;
        bool close(V a,V b)const{
            return fminf(a.x,b.x)<=hi.x&&fmaxf(a.x,b.x)>=lo.x&&
                   fminf(a.y,b.y)<=hi.y&&fmaxf(a.y,b.y)>=lo.y&&
                   fminf(a.z,b.z)<=hi.z&&fmaxf(a.z,b.z)>=lo.z;
        }
        void expand(V p){
            lo={fminf(lo.x,p.x),fminf(lo.y,p.y),fminf(lo.z,p.z)};
            hi={fmaxf(hi.x,p.x),fmaxf(hi.y,p.y),fmaxf(hi.z,p.z)};
        }
    };
    std::vector<Triangle> tris;
    std::vector<Span> nodes;
    void divide(int index,int start,int end){
        Span s{tris[start].a,tris[start].a,start,end,0};
        for(int i=start;i<end;i++){s.expand(tris[i].a);s.expand(tris[i].b);s.expand(tris[i].c);}
        const V d=s.hi-s.lo;
        if(end-start>19){
            const V axis=d.x>d.y&&d.x>d.z?V{1,0,0}:d.y>d.z?V{0,1,0}:Up;
            const int at=(start+end)/2;
            std::nth_element(tris.begin()+start,tris.begin()+at,tris.begin()+end,[&](const Triangle& a,const Triangle& b){
                return dot(a.a+a.b+a.c,axis)<dot(b.a+b.b+b.c,axis);
            });
            s.child=int(nodes.size());
            nodes.resize(nodes.size()+2);
            divide(s.child,start,at);divide(s.child+1,at,end);
        }
        nodes[index]=s;
    }
    void seal(){
        nodes.clear();
        if(tris.empty())return;
        nodes.resize(1);divide(0,0,int(tris.size()));
    }
    bool cast(SurfaceHit& h,V from,V to,int index=0)const{
        if(nodes.empty()||!nodes[index].close(from,to))return false;
        const auto& s=nodes[index];
        if(s.child){
            const bool a=cast(h,from,to,s.child);
            return cast(h,from,to,s.child+1)||a;
        }
        bool found=false;
        for(int i=s.start;i<s.end;++i){
            const auto& t=tris[i];
            if(h.intersect(t.a,t.b,t.c,from,to,i))found=true;
        }
        return found;
    }
    static constexpr int Rim=13;
    struct Mark {
        V p{},normal{},edge[Rim]{};
        float age=0,rinsed=0,strength=0;
        unsigned seed=0;
        void ageBy(float dt,float rain){
            if(!strength||!(dt>0))return;
            age=fminf(3600.f,age+dt);
            rinsed+=dt*cap(rain)*(.106f+.067f*float(seed%31u)/30.f);
            if(rinsed>=1)strength=0;
        }
        template<class World> void draw(Mesh& m,const World& transform)const{
            if(!strength)return;
            const float damp=cap(1-age/42.f+rinsed*.9f);
            const float pooled=.78f+.22f*float((seed>>2)%17)/16.f;
            const auto c=(unsigned(34*damp)<<24)|(unsigned((39+40*damp)*pooled)<<16)|
                         (unsigned(10-7*damp)<<8)|unsigned(6+2*damp);
            const V mid=transform(p);
            const float radius=(1-sq(rinsed))*(.8f+.2f*cap(16*age));
            V prev=transform(mix(p,edge[Rim-1],radius));
            for(int k=0;k<Rim;k++){
                const V next=transform(mix(p,edge[k],radius));
                if((prev-mid).len()>.0006f&&(next-mid).len()>.0006f){
                    V n=cross(prev-mid,next-mid);
                    const float len=n.len();
                    if(len>1.e-8f){
                        n=n*(1.f/len);m.put(mid,n,c);
                        unsigned rim=shade(c,.78f+.14f*float((seed>>k)&7)/7.f)|(c&0xff000000u);
                        m.put(prev,n,rim);m.put(next,n,rim);
                    }
                }
                prev=next;
            }
        }
    };
    void stamp(Mark& out,const SurfaceHit& h,V motion,V down,float radius,unsigned seed)const{
        out={};
        if(h.face<0||!(radius>.0007f&&radius<.12f))return;
        const V n=h.normal;
        auto project=[&](V d){return d-n*dot(d,n);};
        V axis=project(motion.unit()*.61f+down.unit()*.80f);
        if(axis.len()<.01f)axis=cross(n,fabsf(n.z)>.8f?V{0,1,0}:Up);
        axis=axis.unit();
        const V side=cross(n,axis);
        const float touch=.00091f;
        out.p=h.point+n*touch;out.normal=n;out.seed=seed;
        out.strength=radius;
        Dice r{seed*997u+354867u};
        const float drag=1.f+1.37f*r.roll();
        for(int i=0;i<Rim;++i){
            const float a=(i+.23f*(r.roll()-.5f))*Tau/Rim;
            const float x=cosf(a);
            const float len=radius*(.61f+.56f*r.roll());
            V d=(axis*(x*(x>0?1+(drag-1)*x*x:.83f))+side*(sinf(a)*.77f))*len;
            V p=h.point+d;
            auto& e=out.edge[i];e=out.p;
            // Stop at an actual edge. A few narrow tails wrap over
            // adjacent triangles but never bridge a gap in the helmet.
            for(int k=0;k<3;k++){
                SurfaceHit q;
                const float depth=fminf(.019f,.0035f+d.len()*.50f);
                if(cast(q,p+n*depth,p-n*depth)&&dot(n,q.normal)>.32f){
                    e=q.point+q.normal*touch;
                    break;
                }
                d=d*.54f;p=h.point+d;
            }
        }
    }
};
} // namespace Sand
