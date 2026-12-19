#pragma once
#include "ArmorResponse.h"
#include "Arms.h"
#include "ShieldHull.h"
#include <algorithm>
#include <vector>

namespace Sand {
#include "GearStress.h"

// Geometry about the hand pivot in shield-local metres. One history
// per physical shield. Build only on a new contact, never on render ticks.
class ShieldFracture {
public:
    struct Piece {
        Mesh mesh;
        ShieldHull hull;
        V center{},away{};
        float share=0; // Fraction of fragment surface area.
    };
    struct Pieces {
        Piece piece[3];
        int count=0;
        void clear(){
            count=0;
            for(auto& p:piece){p.mesh.size=0;p.hull.points.clear();p.center=p.away={};p.share=0;}
        }
    };

    void equip(unsigned bout,unsigned item,School school){
        if(dents.bout==bout&&dents.item==item&&kit==school)return;
        *this=ShieldFracture{};
        kit=school;dents.equip(bout,item,ArmorPart::Shield);
    }
    bool record(unsigned bout,unsigned item,unsigned serial,const GearStress::Result& result){
        const Contact& h=result.local;
        if(!item||dents.bout!=bout||dents.item!=item||serial<=latest||broken||
           !usesShield(kit)||!result.accepted||!h.shield||!h.valid()||
           !(h.point.len()<1.f&&h.normal.len()>.1f&&h.relative.len()<1.e6f&&dot(h.normal,h.relative)<0)||
           !(result.dent>=0&&result.dent<=1&&result.crack>=0&&result.crack<=1&&
             result.energy>=0&&std::isfinite(result.energy)))return false;
        latest=serial;
        const bool mark=result.dent>0&&dents.strike(bout,item,serial,h,result.dent);
        if(result.crack>0)tear(h,result.crack);
        if(result.shieldBroke){broken=true;impact=result;}
        return mark||broken||result.crack>0;
    }
    bool rebuild(const Mesh& rest,Mesh& out,float clearance)const{
        return build(rest,out,clearance,false);
    }
    // A posture block supplies a guard sector and accumulated fatigue only.
    // Decorate the board at that sector without manufacturing a measured
    // contact, strike speed, energy or a second damage event.
    bool stance(unsigned bout,unsigned item,unsigned serial,int sector,float wear,bool lost,
                GearStress::Result& visual){
        if(!item||dents.bout!=bout||dents.item!=item||serial<=latest||broken||
           !usesShield(kit)||sector<0||sector>=6||!(wear>0&&wear<=1))return false;
        const V axis[]={{1,0},{.59f,.81f},{0,-1},{0,1},{-.80f,-.60f},{-.80f,.60f}};
        const float radius=halfX();
        const float side=tower()?halfY():radius;
        const V d=axis[sector];
        visual={};
        visual.local.point={d.x*radius*.72f,d.y*side*.72f,.105f};
        visual.local.relative=Up*(-1.f); // release direction in the hand frame
        visual.crack=lost?1.f:wear;
        visual.shieldBroke=lost;
        tear(visual.local,visual.crack);
        if(lost){broken=true;impact=visual;}
        latest=serial;
        return true;
    }
    bool split(const Mesh& rest,Pieces& out,float clearance)const{
        for(auto& part:out.piece)if(&part.mesh==&rest)return false;
        out.clear();
        if(!broken)return false;
        Mesh source;
        if(!build(rest,source,clearance,true))return false;
        const V point=planar(impact.local.point);
        V toward=point.len()>.015f?point.unit():planar(impact.local.relative).unit();
        const V grain=tower()?V{0,1}:V{1,0};
        if(toward.len()<.5f)toward=grain;
        const V n=(toward+grain*(dot(toward,grain)<0?-.29f:.29f)).unit();
        const float edge=tower()?fabsf(n.x)*halfX()+fabsf(n.y)*halfY():halfX();
        // Keep the handle, bolts and boss together even for a central hit.
        const float d=cap(dot(n,point),.159f,fmaxf(.159f,fminf(.31f,edge*.666f)));
        const Cut first{n,d,.0115f,point.x*29+point.y*13};
        auto& main=out.piece[0];auto& outer=out.piece[1];auto& shard=out.piece[2];
        if(!divide(source,main.mesh,outer.mesh,first)){out.clear();return false;}
        main.away=n*(-1);outer.away=n;out.count=2;
        if(impact.energy>78&&edge>.29f){
            const V across=n.right();
            float lo=2,hi=-2;
            for(int i=0;i<outer.mesh.size;++i){
                const float x=dot(outer.mesh.data[i].p,across);
                lo=fminf(lo,x);hi=fmaxf(hi,x);
            }
            const float center=(lo+hi)*.5f+.22f*(cap(dot(point,across),lo,hi)-(lo+hi)*.5f);
            Mesh side;
            if(divide(outer.mesh,side,shard.mesh,{across,center,.005f,first.seed+3.72f})){
                std::swap(side.data,outer.mesh.data);
                std::swap(side.capacity,outer.mesh.capacity);
                std::swap(side.size,outer.mesh.size);
                outer.away=(n-across*.60f).unit();shard.away=(n+across*.60f).unit();
                out.count=3;
            }else shard.mesh.size=0;
        }
        float area=0;
        for(int j=0;j<out.count;++j){
            auto& part=out.piece[j];
            for(int i=0;i<part.mesh.size;i+=3){
                auto* v=part.mesh.data+i;
                const float weight=cross(v[1].p-v[0].p,v[2].p-v[0].p).len();
                part.center=part.center+(v[0].p+v[1].p+v[2].p)*(weight/3);
                part.share+=weight;
            }
            if(!(part.share>.005f)){out.clear();return false;}
            part.center=part.center*(1/part.share);
            support(part);
            if(part.hull.points.size()<4){out.clear();return false;}
            area+=part.share;
        }
        for(int j=0;j<out.count;++j)out.piece[j].share/=area;
        return true;
    }

private:
    ArmorResponse dents{};
    GearStress::Result impact{};
    School kit=School::Open;
    unsigned latest=0;
    bool broken=false;
    bool tower()const{return kit==School::Murmillo||kit==School::Secutor;}
    float halfX()const{
        return kit==School::Murmillo?.56f:kit==School::Secutor?.49f:kit==School::Open?.35f:.252f;
    }
    float halfY()const{return kit==School::Murmillo?.33f:.295f;}
    // Same directions as ShieldHull::fit. Traverse only boxes capable of
    // beating the current support, keeping real vertices on slanted edges.
    struct Support {
        struct Box {
            V low{},high{};
            int first=0,last=0,left=-1,right=-1;
            float upper(V axis)const{
                return dot(axis,{axis.x<0?low.x:high.x,axis.y<0?low.y:high.y,axis.z<0?low.z:high.z});
            }
        };
        std::vector<Box> boxes;
        std::vector<V> points;
        int build(int first,int last,int depth){
            Box b{points[first],points[first],first,last};
            for(int i=first+1;i<last;++i){
                const V p=points[i];
                if(p.x<b.low.x)b.low.x=p.x;
                if(p.y<b.low.y)b.low.y=p.y;
                if(p.z<b.low.z)b.low.z=p.z;
                if(p.x>b.high.x)b.high.x=p.x;
                if(p.y>b.high.y)b.high.y=p.y;
                if(p.z>b.high.z)b.high.z=p.z;
            }
            const V extent=b.high-b.low;
            if(last-first>36&&depth<24&&extent.len()>.0001f){
                const V axis=extent.z>extent.x&&extent.z>extent.y?Up:extent.x>extent.y?V{1,0}:V{0,1};
                const float center=.5f*dot(axis,b.low+b.high);
                const int pivot=int(std::partition(points.begin()+first,points.begin()+last,
                    [&](V p){return dot(axis,p)<center;})-points.begin());
                if(pivot>first&&pivot<last){
                    b.left=build(first,pivot,depth+1);
                    b.right=build(pivot,last,depth+1);
                }
            }
            boxes.push_back(b);
            return int(boxes.size())-1;
        }
        void search(int id,V axis,V& best,float& height)const{
            const auto& b=boxes[id];
            if(b.left<0){
                for(int i=b.first;i<b.last;++i){
                    const float h=dot(points[i],axis);
                    if(h>height){best=points[i];height=h;}
                }
            }else{
                const float a=boxes[b.left].upper(axis),c=boxes[b.right].upper(axis);
                if(a>c&&a>height)search(b.left,axis,best,height);
                if(c>height)search(b.right,axis,best,height);
                if(a<=c&&a>height)search(b.left,axis,best,height);
            }
        }
    };
    void support(Piece& part)const{
        Support tree;
        // Corners repeat across adjacent triangles. Discard only exactly
        // coincident positions. A hash collision keeps both candidates.
        std::vector<int> last(4096,-1);
        tree.points.reserve(part.mesh.size/3);
        for(int i=0;i<part.mesh.size;++i){
            const V p=part.mesh.data[i].p;
            const unsigned h=unsigned((p.x+2)*8192)*73856093u^unsigned((p.y+2)*8192)*19349663u^
                             unsigned((p.z+2)*8192)*83492791u;
            int& index=last[h%last.size()];
            if(index>=0){
                const V prior=tree.points[index];
                if(prior.x==p.x&&prior.y==p.y&&prior.z==p.z)continue;
            }
            index=int(tree.points.size());tree.points.push_back(p);
        }
        tree.boxes.reserve(tree.points.size()/10);
        const int root=tree.build(0,int(tree.points.size()),0);
        V best=tree.points.front();
        auto extreme=[&](V axis){
            float height=dot(best,axis);
            tree.search(root,axis,best,height);
            for(auto p:part.hull.points)if(dot(p-best,p-best)<1.e-8f)return;
            part.hull.points.push_back(best);
        };
        extreme(Up);extreme(Up*(-1));
        constexpr float slope[]={-24,-6,-3,-1.75f,-1,-.54f,-.22f,0,.22f,.54f,1,1.75f,3,6,24};
        constexpr float mid[]={-10,-4,-2.25f,-1.36f,-.75f,-.37f,-.11f,.11f,.37f,.75f,1.36f,2.25f,4,10};
        constexpr int sectors=ShieldHull::Sectors,quarter=sectors/4;
        for(int i=0;i<sectors;++i){
            // Broken edges introduce corners between the intact shield's
            // horizontal sectors and slopes. Also sample these cell centres.
            const V aim=dir(Tau*i/sectors),diagonal=dir(Tau*(i+.5f)/sectors);
            for(float z:slope)extreme(aim+Up*z);
            for(float z:mid)extreme(diagonal+Up*z);
            if(!tower())continue;
            // The long rails have sharp support transitions near the axes.
            for(float z:mid)extreme(aim+Up*z);
            for(float z:slope)extreme(diagonal+Up*z);
            if(i%quarter==0||i%quarter==quarter-1)for(float dx:{.25f,.75f}){
                const V rail=dir(Tau*(i+dx)/sectors);
                for(float z:slope)extreme(rail+Up*z);
                for(float z:mid)extreme(rail+Up*z);
            }
        }
    }
    static V planar(V p){return {p.x,p.y,0};}
    static V unit(V p){return p*(1/fmaxf(1.e-14f,p.len()));}
    static void put(Mesh& m,const Vertex& v){m.put(v.p,v.n,v.color);}
    static void face(Mesh& m,V a,V b,V c,Tint color){
        const V normal=cross(b-a,c-a);
        if(normal.len()<1.e-11f)return;
        const V n=unit(normal);
        m.put(a,n,color);m.put(b,n,color);m.put(c,n,color);
    }
    static bool metal(Tint c){
        return c==Gilt||c==Steel||c==Brass||c==Iron||c==Edge||c==Gold||c==Silver||c==Dark;
    }
    bool plank(Tint c)const{
        if(tower())return c==Wine||c==0x16434b||c==0x175365;
        return c==0x661a16||c==0x153635||c==0x513516||c==0x421832||c==0x181a20||
               c==0x132738||c==0x71160e||c==0x4c1610||c==0x1b2828||c==0x473922||c==0x3a1929||c==0x172b36;
    }
    struct Tear {
        V center{},grain{};
        float severity=0;
        float span()const{return .048f+.117f*severity;}
        float groove(V point)const{
            const V p=point-center;
            const float x=dot(p,grain),t=fabsf(x)/span();
            if(t>=1)return 0;
            const float side=dot(p,grain.right());
            const float y=.004f*sinf(111*x)+.0017f*sinf(318*x);
            const float width=(.0021f+.0042f*severity)*(1-.76f*t);
            const float split=cap(1-fabsf(side-y)/width);
            const float branch=x>0?cap(1-fabsf(side-.45f*x-y)/(.55f*width))*cap(1-x/.059f):0;
            return fmaxf(split,branch)*cap((1-t)*6)*cap(severity*3);
        }
    } tears[4]{};
    void tear(const Contact& h,float severity){
        Tear* mark=&tears[0];
        for(auto& c:tears){
            if(c.severity>0&&planar(c.center-h.point).len()<.064f){
                c.severity=fmaxf(c.severity,severity);return;
            }
            if(c.severity<mark->severity)mark=&c;
        }
        if(mark->severity>severity)return;
        V grain=tower()?V{1,0}:V{0,1};
        const V slide=planar(h.relative).unit();
        grain=(grain+grain.right()*(.23f*dot(slide,grain.right()))).unit();
        *mark={h.point,grain,severity};
    }

    static Vertex between(const Vertex& a,const Vertex& b,float t){
        Tint color=a.color;
        if(a.color!=b.color){
            color=0;
            for(int shift:{0,8,16}){
                const float x=float((a.color>>shift)&255),y=float((b.color>>shift)&255);
                color|=unsigned(x+t*(y-x)+.5f)<<shift;
            }
        }
        const V n=mix(a.n,b.n,t);
        return {mix(a.p,b.p,t),n.len()>.001f?unit(n):a.n,color};
    }
    // The tower shield is authored as sixteen broad front strips. Refine
    // only near the contact so the D04 profile reaches the middle of a strip.
    bool develop(Mesh& out,const Vertex& a,const Vertex& b,const Vertex& c,
                 bool wood,float clearance,int depth)const{
        if(out.size>=900000)return false;
        const float ab=(a.p-b.p).len(),bc=(b.p-c.p).len(),ca=(c.p-a.p).len();
        const float size=fmaxf(ab,fmaxf(bc,ca));
        if(wood&&size>.00425f&&depth<22){
            const V p=(a.p+b.p+c.p)*(1.f/3);
            bool divideHere=false;
            if(size>.028f)for(int j=0;j<dents.count;++j)
                if((p-dents.dents[j].center).len()<size+.075f){divideHere=true;break;}
            for(const auto& f:tears)if(f.severity>0){
                const V v=p-f.center;
                const float s=dot(v,f.grain),across=dot(v,f.grain.right());
                const bool stem=fabsf(s)<size+f.span()&&fabsf(across)<size+.009f;
                const bool side=s>-size&&s<.060f+size&&fabsf(across-.45f*s)<size+.005f;
                if(stem||side){
                    divideHere=true;break;
                }
            }
            if(divideHere){
                const Vertex& x=size==ab?a:size==bc?b:c;
                const Vertex& y=size==ab?b:size==bc?c:a;
                const Vertex& z=size==ab?c:size==bc?a:b;
                const auto mid=between(x,y,.5f);
                return develop(out,x,mid,z,wood,clearance,depth+1)&&
                       develop(out,mid,y,z,wood,clearance,depth+1);
            }
        }
        Vertex v[]={a,b,c};
        bool changed=false;
        for(auto& corner:v){
            const V p=corner.p;
            const auto mark=dents.sample(p,clearance);
            if(mark.wear>0)corner.p=p+mark.offset;
            // ForgePart recognises metal by its exact tint. Preserve that
            // material key on dimples, gilding, rivets, grip and heraldry.
            if(mark.wear>0&&wood){
                const float along=tower()?p.x:p.y,across=tower()?p.y:p.x;
                const float grain=sinf(810*across+1.1f*sinf(83*along))+.57f*sinf(391*across-105*along);
                const float chip=mark.wear*(1+.33f*grain);
                corner.color=chip>.36f?shade(0xb07a48,.79f+.105f*grain):
                    chip>.27f?0x754224:shade(corner.color,1-.64f*mark.wear);
            }
            if(wood&&p.z>.025f){
                float groove=0;
                for(auto& f:tears)if(f.severity>0)groove=fmaxf(groove,f.groove(p));
                groove*=cap((planar(p).len()-.135f)/.016f);
                if(groove>0){
                    const float free=fmaxf(0,clearance-mark.offset.len());
                    corner.p.z-=fminf(.0028f,free)*groove;
                    corner.color=groove>.38f?shade(0x391d0b,1-.65f*groove):
                        groove>.12f?0xa26d41:shade(corner.color,1-.70f*groove);
                }
            }
            changed|=(corner.p-p).len()>0;
        }
        if(changed){
            const V old=cross(b.p-a.p,c.p-a.p),normal=cross(v[1].p-v[0].p,v[2].p-v[0].p);
            if(old.len()>1.e-10f&&dot(old,normal)<=0)return false;
            if(normal.len()>1.e-10f)for(auto& p:v)p.n=unit(normal)*(dot(normal,p.n)<0?-1.f:1.f);
        }
        for(auto& x:v)put(out,x);
        return true;
    }

    void back(Mesh& out,const Vertex* v)const{
        const V depth=Up*.018f;
        face(out,v[0].p-depth,v[2].p-depth,v[1].p-depth,0x70452a);
        // Close only the perimeter, not the shared diagonal of each strip.
        for(int i=0;i<3;++i){
            const V a=v[i].p,b=v[(i+1)%3].p;
            const bool x=fabsf(a.x-b.x)<.00001f&&fabsf(fabsf(a.x)-halfX())<.0001f;
            const bool y=fabsf(a.y-b.y)<.00001f&&fabsf(fabsf(a.y)-halfY())<.0001f;
            if(!x&&!y)continue;
            face(out,b,a,a-depth,0x8b5833);
            face(out,b,a-depth,b-depth,0x8b5833);
        }
    }
    bool build(const Mesh& rest,Mesh& out,float clearance,bool brokenShell)const{
        if(&rest==&out)return false;
        out.size=0;
        if(!dents.item||!usesShield(kit)||!rest.data||rest.size<=0||rest.size%3)return false;
        for(int i=0;i<rest.size;++i)
            if(!(rest.data[i].p.len()<1.5f&&std::isfinite(rest.data[i].n.len())))return false;
        const float travel=std::isfinite(clearance)?cap(clearance,0,.005f):0;
        // As in D04, never publish an inverted triangle. Retry on a tighter
        // clearance, down to colour-only wear if the fitting is too thin.
        for(float limit:{travel,travel*.5f,0.f}){
            out.size=0;
            bool good=true;
            for(int i=0;i<rest.size;i+=3){
                const auto* v=rest.data+i;
                // The distant buckler also paints the flat end caps of
                // its tapered rod. Refine only the exposed conical face.
                const bool capFace=v[0].p.z==v[1].p.z&&v[1].p.z==v[2].p.z&&
                                    (v[0].p.z==.09f||v[0].p.z==.14f);
                const bool wood=plank(v->color)&&(!capFace||tower());
                if(!develop(out,v[0],v[1],v[2],wood,limit,0)){good=false;break;}
                if(brokenShell&&wood&&tower())back(out,v);
            }
            if(good)return true;
            if(!limit)break;
        }
        out.size=0;
        return false;
    }

    // Piecewise-linear fracture in object XY. Clipping triangles at every
    // knot makes the two exposed edges coincide, including on long planks.
    struct Cut {
        V n;
        float offset,roughness,seed;
        static constexpr float pitch=.0327f;
        int cell(float s)const{return int(floorf(s/pitch+.37f));}
        float along(int k)const{return (k-.37f)*pitch;}
        float tooth(int k)const{
            return offset+roughness*(.68f*sinf(seed+k*2.49f)+.32f*sinf(k*1.71f-seed*.6f));
        }
        float at(float s)const{
            const int k=cell(s);
            return tooth(k)+(tooth(k+1)-tooth(k))*((s-along(k))/pitch);
        }
        V point(float s,float z)const{return n*at(s)+n.right()*s+Up*z;}
    };
    struct Poly {
        Vertex v[8]{};
        int count=0;
        void emit(Mesh& out)const{
            for(int i=1;i+1<count;++i){
                if(cross(v[i].p-v[0].p,v[i+1].p-v[0].p).len()<=1.e-11f)continue;
                put(out,v[0]);put(out,v[i]);put(out,v[i+1]);
            }
        }
    };
    static void halve(const Poly& src,V n,float distance,Poly& lo,Poly& hi){
        for(int j=0;j<src.count;++j){
            const auto& p=src.v[j];const auto& q=src.v[(j+1)%src.count];
            const float a=dot(n,p.p)-distance,b=dot(n,q.p)-distance;
            if(a<=0)lo.v[lo.count++]=p;
            if(a>=0)hi.v[hi.count++]=p;
            if((a<0&&b>0)||(a>0&&b<0)){
                const auto hit=a<0?between(p,q,a/(a-b)):between(q,p,b/(b-a));
                lo.v[lo.count++]=hi.v[hi.count++]=hit;
            }
        }
    }

    struct Span {
        float a,b,za,zb;
        bool hard;
        float z(float s)const{return za+(zb-za)*cap((s-a)/(b-a));}
    };
    static void gather(const Poly& polygon,const Cut& cut,V plane,float offset,
                       std::vector<Span>& edges){
        Span span{2,-2,0,0,metal(polygon.v[0].color)};
        for(int j=0;j<polygon.count;++j){
            const V p=polygon.v[j].p;
            if(fabsf(dot(p,plane)-offset)>.000002f)continue;
            const float s=dot(p,cut.n.right());
            if(s<span.a){span.a=s;span.za=p.z;}
            if(s>span.b){span.b=s;span.zb=p.z;}
        }
        if(span.b-span.a>.000001f)edges.push_back(span);
    }
    static void laminate(Mesh& left,Mesh& right,V low,V high,V endLow,V endHigh,Tint color){
        face(left,low,endLow,endHigh,color);face(left,low,endHigh,high,color);
        face(right,low,endHigh,endLow,color);face(right,low,high,endHigh,color);
    }
    // Sweep the actual cross-section. Source meshes contain overlapping
    // fittings, an open relief and rolled rims, not a single watertight solid.
    static bool seal(Mesh& left,Mesh& right,const Cut& cut,std::vector<Span>& edges){
        if(edges.size()<2)return false;
        const int start=left.size;
        std::sort(edges.begin(),edges.end(),[](const Span& a,const Span& b){return a.a<b.a;});
        std::vector<float> knots;
        knots.reserve(2*edges.size());
        for(const auto& edge:edges){knots.push_back(edge.a);knots.push_back(edge.b);}
        std::sort(knots.begin(),knots.end());
        std::vector<const Span*> active;
        size_t next=0;
        for(size_t k=1;k<knots.size();++k){
            const float a=knots[k-1],b=knots[k];
            if(b-a<.0000002f)continue;
            const float middle=(a+b)*.5f;
            while(next<edges.size()&&edges[next].a<=middle)active.push_back(&edges[next++]);
            active.erase(std::remove_if(active.begin(),active.end(),
                [&](const Span* edge){return edge->b<middle;}),active.end());
            std::sort(active.begin(),active.end(),[&](const Span* x,const Span* y){
                const float u=x->z(middle),v=y->z(middle);
                return u!=v?u<v:x->hard&&!y->hard;
            });
            for(size_t i=1;i<active.size();++i){
                const Span& p=*active[i-1];const Span& q=*active[i];
                const float gap=q.z(middle)-p.z(middle);
                if(gap<.000025f||gap>.055f)continue;
                const V x=cut.point(a,fminf(p.z(a),q.z(a))),y=cut.point(a,fmaxf(p.z(a),q.z(a)));
                const V u=cut.point(b,fminf(p.z(b),q.z(b))),v=cut.point(b,fmaxf(p.z(b),q.z(b)));
                if(p.hard&&q.hard)laminate(left,right,x,y,u,v,Iron);
                else if(gap<.009f)laminate(left,right,x,y,u,v,0x714830);
                else{
                    const float grain=.13f+.047f*sinf(334*middle+cut.seed);
                    const V x1=mix(x,y,grain),u1=mix(u,v,grain),x2=mix(x,y,.81f),u2=mix(u,v,.81f);
                    laminate(left,right,x,x1,u,u1,0x673916);
                    laminate(left,right,x1,x2,u1,u2,0x9b653b);
                    laminate(left,right,x2,y,u2,v,0xb88854);
                }
            }
        }
        return left.size>start;
    }
    static bool divide(const Mesh& src,Mesh& inside,Mesh& outside,const Cut& cut){
        inside.size=outside.size=0;
        std::vector<Span> edges;
        const V across=cut.n.right();
        for(int j=0;j<src.size;j+=3){
            const auto* v=src.data+j;
            float low=2,high=-2,first=2,last=-2;
            for(int i=0;i<3;++i){
                const float d=dot(v[i].p,cut.n)-cut.offset,s=dot(v[i].p,across);
                low=fminf(low,d);high=fmaxf(high,d);first=fminf(first,s);last=fmaxf(last,s);
            }
            if(high<-cut.roughness||low>cut.roughness){
                Mesh& m=low>cut.roughness?outside:inside;
                put(m,v[0]);put(m,v[1]);put(m,v[2]);continue;
            }
            Poly rest{{v[0],v[1],v[2]},3};
            const int end=cut.cell(last);
            for(int k=cut.cell(first);k<=end&&rest.count>=3;++k){
                Poly strip;
                if(k==end)strip=rest;
                else{
                    Poly more;
                    halve(rest,across,cut.along(k+1),strip,more);
                    rest=more;
                }
                if(strip.count<3)continue;
                const float slope=(cut.tooth(k+1)-cut.tooth(k))/Cut::pitch;
                const V plane=cut.n-across*slope;
                const float offset=cut.tooth(k)-slope*cut.along(k);
                Poly left,right;
                halve(strip,plane,offset,left,right);
                left.emit(inside);right.emit(outside);
                if(left.count>=3&&right.count>=3)gather(left,cut,plane,offset,edges);
            }
        }
        return inside.size&&outside.size&&seal(inside,outside,cut,edges);
    }
};
} // namespace Sand
