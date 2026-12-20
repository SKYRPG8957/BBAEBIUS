#pragma once
#include <algorithm>
#include "Arms.h"
#include "ShieldHull.h"

namespace Sand {
#include "WeaponRemnant.h"

// Rest mesh is measured at the original hand_r pivot in local metres. Keep
// corner references so ForgePart's authentic UVs and material keys survive.
class WeaponFracture {
    using Kind=WeaponRemnant::Kind;
public:
    struct Origin {int a=-1,b=-1;float t=0;};
    struct Piece {
        Mesh mesh;
        std::vector<Origin> source;
        ShieldHull hull[5];
        int groups=0;
        V center{};
        float mass=0;
        void clear(){
            mesh.size=groups=0;center={};mass=0;source.clear();
            for(auto& h:hull)h.points.clear();
        }
    };
    struct Pieces {
        Piece held,free;
        void clear(){held.clear();free.clear();}
    };
    static bool split(const Mesh& rest,School school,bool mace,Pieces& out){
        if(&rest==&out.held.mesh||&rest==&out.free.mesh)return false;
        out.clear();
        const auto p=WeaponRemnant::profile(school,mace);
        if(!p.active()||!rest.data||rest.size<=0||rest.size%3)return false;
        float high=-3;
        for(int i=0;i<rest.size;++i){
            const auto& v=rest.data[i];
            if(!(v.p.len()<2.5f&&std::isfinite(v.n.len())))return false;
            high=fmaxf(high,v.p.z);
        }
        if(fabsf(high-p.original)>.002f)return false;
        // The socket or blade fractures on a slightly oblique plane. Never
        // cross the guard, the first curve of the sica, or a trident branch.
        const V plane=p.blunt?V{-.24f,.28f,1}:V{.19f,-.14f,1};
        int edges=0;
        for(int i=0;i<rest.size;i+=3){
            Corner lo[4]{},hi[4]{},edge[2]{};
            int l=0,h=0,n=0;
            for(int j=0;j<3;++j){
                const int x=i+j,y=i+(j+1)%3;
                const auto& a=rest.data[x];const auto& b=rest.data[y];
                const float da=dot(a.p,plane)-p.length,db=dot(b.p,plane)-p.length;
                const Corner v{a,{x,x,0}};
                if(da<=0)lo[l++]=v;
                if(da>=0)hi[h++]=v;
                if(da==0&&n<2)edge[n++]=v;
                if((da<0&&db>0)||(da>0&&db<0)){
                    const Corner seam=da<0?join(rest,x,y,da,db,p):join(rest,y,x,db,da,p);
                    lo[l++]=hi[h++]=seam;
                    if(n<2)edge[n++]=seam;
                }
            }
            polygon(out.held,lo,l);polygon(out.free,hi,h);
            if(n==2&&l>=3&&h>=3){
                section(out,p,plane,edge[0].v.p,edge[1].v.p,rest.data[i].color);
                ++edges;
            }
        }
        if(!edges||!finish(out.held,p,true)||!finish(out.free,p,false)){
            out.clear();return false;
        }
        return true;
    }

private:
    struct Corner {Vertex v;Origin origin;};
    static V unit(V v){return v*(1/fmaxf(v.len(),1.e-13f));}
    static Corner join(const Mesh& m,int i,int j,float low,float high,const WeaponRemnant& shape){
        const auto& a=m.data[i];const auto& b=m.data[j];
        const V seam=mix(a.p,b.p,-low/(high-low));
        // Shift each crossing along its original edge. Both triangles sharing
        // that edge obtain the same chipped metal or splintered wood profile.
        const bool wood=shape.kind==Kind::Spear||shape.kind==Kind::Trident;
        const float wave=.64f*sinf(495*seam.y+112*seam.x)+.36f*cosf(309*seam.x-253*seam.y);
        const float relief=wood?.0075f:shape.kind==Kind::Mace?.0045f:.0055f;
        const float t=cap((wave*relief-low)/(high-low),.001f,.999f);
        const V n=mix(a.n,b.n,t);
        return {{mix(a.p,b.p,t),n.len()>.0001f?unit(n):a.n,a.color},{i,j,t}};
    }
    static void emit(Piece& piece,const Corner& c){
        piece.mesh.put(c.v.p,c.v.n,c.v.color);
        piece.source.push_back(c.origin);
    }
    static void polygon(Piece& piece,const Corner* v,int n){
        for(int i=1;i+1<n;++i){
            if(cross(v[i].v.p-v->v.p,v[i+1].v.p-v->v.p).len()<1.e-11f)continue;
            emit(piece,v[0]);emit(piece,v[i]);emit(piece,v[i+1]);
        }
    }
    static void capTriangle(Pieces& out,V a,V b,V c,Tint color){
        const V crossFace=cross(b-a,c-a);
        if(crossFace.len()<1.e-12f)return;
        const V normal=unit(crossFace);
        for(auto p:{a,b,c})emit(out.held,{{p,normal,color},{}});
        for(auto p:{a,c,b})emit(out.free,{{p,normal*(-1),color},{}});
    }
    static void section(Pieces& out,const WeaponRemnant& shape,V plane,V a,V b,Tint old){
        const bool inlay=old==Gilt;
        const bool wood=shape.kind==Kind::Spear||shape.kind==Kind::Trident;
        // The upgraded gold fillets are two independent rods, not spokes
        // across the middle of the blade. Close each on its own axis.
        const float x=inlay?(a.x+b.x<0?-.009f:.009f):0;
        const V center={x,0,shape.length-x*plane.x};
        if(cross(a-center,b-center).z<0)std::swap(a,b);
        const auto tooth=[&](V v){
            const float phase=atan2f(v.y,v.x-x);
            const float ridge=.68f*sinf(phase*11)+.32f*sinf(phase*23);
            return mix(center,v,.68f)+Up*(ridge*(inlay?.00015f:wood?.0038f:.00165f));
        };
        const V u=tooth(a),v=tooth(b);
        const Tint rim=inlay?Gilt:wood?0x684029:Iron;
        const Tint core=inlay?Gilt:wood?(a.x*b.y<0?0xb37a43:0x996138):
                        (a.x*b.y<0?Steel:Silver);
        capTriangle(out,a,b,v,rim);
        capTriangle(out,a,v,u,rim);
        capTriangle(out,u,v,center,core);
    }

    // Separate the curved tip, fork branches and prongs. A single convex
    // envelope would bridge the empty space between the trident tines.
    static int group(const Vertex* v,Kind kind,bool held){
        const float low=fminf(v[0].p.z,fminf(v[1].p.z,v[2].p.z));
        const float high=fmaxf(v[0].p.z,fmaxf(v[1].p.z,v[2].p.z));
        if(held)return kind==Kind::Spear||kind==Kind::Trident?0:int(.5f*(low+high)>.15f);
        if(kind==Kind::Sica){
            const float mid=.5f*(low+high);
            return mid<.59f?0:mid<.78f?1:2;
        }
        if(kind==Kind::Mace)return high>.68f&&v->color!=Iron?1:0;
        if(kind==Kind::Spear)return high>1.50f?1:0;
        if(kind==Kind::Trident){
            const V a=v[0].p,b=v[1].p,c=v[2].p;
            if(fmaxf(fabsf(a.y),fmaxf(fabsf(b.y),fabsf(c.y)))>.055f)
                return 1+int(a.y+b.y+c.y>0)+(high>1.50f?2:0);
        }
        return 0;
    }
    static void support(ShieldHull& hull,const Mesh& cluster,bool flanged){
        // Most triangle corners share a point. Keep every distinct position,
        // including hash collisions, before sampling the support function.
        std::vector<int> last(2048,-1);
        Mesh points;
        for(int i=0;i<cluster.size;++i){
            const V p=cluster.data[i].p;
            const unsigned h=unsigned((p.x+3)*8192)*73856093u^unsigned((p.y+3)*8192)*19349663u^
                             unsigned((p.z+3)*8192)*83492791u;
            int& index=last[h%last.size()];
            if(index>=0){
                const V q=points.data[index].p;
                if(q.x==p.x&&q.y==p.y&&q.z==p.z)continue;
            }
            index=points.size;
            points.put(p,{},0);
        }
        hull.fit(points);
        // Between the axe eye, the flange shoulder and its crown there
        // are supports a shield's sparse axial slopes skip entirely.
        if(flanged)for(int i=0;i<32;++i){
            const V aim=dir(Tau*i/32);
            for(float z:{.268f,.32f,.38f,.45f,.62f,.74f,.86f,1.20f,1.45f,2.25f}){
                hull.addExtreme(points,aim+Up*z);
                hull.addExtreme(points,aim-Up*z);
            }
        }
        // A dropped blade or long pole balances almost perpendicular to +Z.
        // The same directions as a broad shield alone can miss that contact.
        for(int i=0;i<32;++i){
            const V aim=dir(Tau*i/32);
            for(float z:{.004f,.008f,.016f,.032f,.056f,.084f,.12f,.16f}){
                hull.addExtreme(points,aim+Up*z);
                hull.addExtreme(points,aim-Up*z);
            }
        }
    }
    static bool finish(Piece& part,const WeaponRemnant& shape,bool held){
        if(part.mesh.size<12||int(part.source.size())!=part.mesh.size)return false;
        float area=0;
        Mesh clusters[5];
        for(int i=0;i<part.mesh.size;i+=3){
            const auto* v=part.mesh.data+i;
            const float weight=cross(v[1].p-v->p,v[2].p-v->p).len();
            area+=weight;
            part.center=part.center+(v[0].p+v[1].p+v[2].p)*(weight/3);
            auto& cloud=clusters[group(v,shape.kind,held)];
            for(int j=0;j<3;++j)cloud.put(v[j].p,{},0);
        }
        if(!(area>.001f))return false;
        part.center=part.center*(1/area);
        part.mass=held?shape.gripMass:shape.mass-shape.gripMass;
        for(auto& cluster:clusters)if(cluster.size){
            auto& hull=part.hull[part.groups++];
            support(hull,cluster,shape.kind==Kind::Mace&&!held);
            if(hull.points.size()<4)return false;
        }
        return part.groups>0;
    }
};
} // namespace Sand
