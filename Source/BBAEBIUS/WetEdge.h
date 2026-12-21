#pragma once
#include "ImpactFlow.h"
#include "FallingBlade.h"

namespace Sand {
// A transfer print lives in the weapon's coordinate system (metres).
// It never alters the section used for sweeps, fracture or damage.
struct WetEdge {
    static constexpr int Capacity=5;
    struct Print {
        V centre{},axis{};
        float span=0,width=0,skew=0,side=0,ink=0,run=0,age=0,seed=0;
        float minSlide=0,maxSlide=0;
        bool point=false;
        int shed=0;
        float weight(V p)const{
            const V offset=p-centre;
            const float y=offset.y*axis.z-offset.z*axis.y;
            const float u=dot(offset,axis)-skew*y;
            // Drag metal out of the cut. A point carries a longer trail
            // towards the hilt. The leading edge wets first on a slash.
            const float drift=cap(run,-.058f,.058f);
            const float spine=u-cap(u,fminf(drift,0.f),fmaxf(drift,0.f));
            const float crosswise=(y-side)/width;
            const float offsetZ=spine/(span*(point&&spine>0?.72f:1.f));
            const float curl=sinf(81.f*p.z+173.f*y+seed);
            const float tooth=sinf(312.f*p.z-46.f*y+seed)*sinf(647.f*y+seed);
            const float pool=1-sq(offsetZ)-sq(crosswise)*.66f+.24f*curl+.28f*tooth;
            const float vein=.54f-sq(spine/(span*1.46f))-
                sq((y-side*.58f-.009f*sinf(seed+p.z*24))/.0078f);
            return fmaxf(pool,vein);
        }
    };
    unsigned serial=0;
    int count=0;
    Print marks[Capacity]{};
    bool pole=false;
    static bool cut(const Fighter::Touch& h){
        return h.serial&&!h.straw&&!h.parried&&!h.guarded&&!h.measured.shield&&
            (h.action==Slash||h.action==Thrust)&&h.depth>0&&h.depth<=1&&
            h.load>=0&&h.load<=1&&h.protection>=0&&h.protection<=1;
    }

    // piece and blade come from the accepted time of impact. Projecting
    // the wound onto the hand one frame later smears the wrong part of
    // a fast edge. Host-only stance contacts are explicitly approximate.
    bool press(School school,bool blunt,int piece,const Fighter::Touch& h,V travel,
               bool stance=false,bool broken=false){
        if((blunt&&school==School::Open)||school==School::Slinger||!cut(h)||!ImpactFlow::finitePoint(travel))return false;
        const auto& touch=h.measured;
        if(stance?touch.valid():!touch.valid())return false;
        if(!stance&&(!(touch.blade>=0&&touch.blade<=1)||!(touch.velocity>=0&&touch.velocity<500)))return false;
        FallingBlade::Frame frame{};
        FallingBlade::weapon(frame,school,false);
        if(broken&&WeaponRemnant::profile(school,false).blunt)return false;
        WeaponRemnant::trim(frame,school,false,broken);
        if(piece<0||piece>frame.extras)return false;
        const Segment edge=frame.edge(piece);
        const bool point=h.action==Thrust;
        const float depth=cap(h.depth*(1-.38f*h.protection));
        const float u=stance?(point?.94f:.68f):touch.blade;
        const float speed=stance?h.load:cap(touch.velocity/12.f);
        const float spread=cap(.68f*depth+.19f*speed+.13f*h.load);
        const V axis=(edge.b-edge.a).unit();
        if(!(axis.z>.1f))return false;
        const V direction=travel.unit();
        const float across=direction.y*axis.z-direction.z*axis.y;
        const float sign=across<0?-1.f:1.f;
        pole=school==School::Hoplomachus||school==School::Retiarius;
        const bool fork=school==School::Retiarius;
        Print fresh;
        fresh.point=point;
        fresh.centre=edge.at(u);
        fresh.axis=axis;
        fresh.span=(.051f+.164f*spread)*(point?1.12f:1.f)*(fork?.78f:1.f);
        const float along=point?.49f:cap(dot(direction,axis),-.75f,.75f)*.37f;
        fresh.centre=fresh.centre-axis*(along*fresh.span);
        // Keep the entry point wet, including contacts with the guard
        // shoulder, the crook in a sica and the tip of a polearm.
        fresh.centre=edge.at(cap(dot(fresh.centre-edge.a,axis)/(edge.b-edge.a).len()));
        fresh.minSlide=dot(edge.a-fresh.centre,axis);
        fresh.maxSlide=dot(edge.b-fresh.centre,axis);
        fresh.width=(fork?.009f:pole?.022f:.018f)*(1.04f+spread);
        fresh.skew=point?.17f:sign*(.4f+.61f*speed);
        fresh.side=point?0:sign*fresh.width*.43f;
        fresh.ink=.41f+.59f*spread;
        fresh.seed=.811f*float(h.serial%23)+.611f*float(piece);
        fresh.shed=(spread>.6f?4:spread>.23f?2:1);
        marks[serial++%Capacity]=fresh;
        if(count<Capacity)++count;
        return true;
    }
    static constexpr float Life=74;
    // Integrate gravity in the current blade frame. No teleport, paused
    // frame or re-equip may throw a streak across the map.
    template<class Shed>
    bool step(float dt,float rain,V down,Shed&& cast){
        if(!(dt>0&&dt<=.25f)||!ImpactFlow::finitePoint(down))return false;
        bool dirty=false;
        for(int i=0;i<count;++i){
            auto& m=marks[i];
            if(m.age>=Life)continue;
            const float age=m.age;
            m.age=fminf(Life,age+dt*(1.f+6.f*cap(rain)));
            const float old=m.run;
            if(age<2.f){
                const float k=fminf(m.age,2.f);
                const float fall=(k-age)*(1-(k+age)*.25f);
                m.run=cap(m.run+.083f*fall*dot(down,m.axis),-.058f,.058f);
            }
            dirty|=int(m.run*84)!=int(old*84)||int(age/12)!=int(m.age/12)||m.age>=Life;
            while(m.shed>0&&m.age>=.075f+sq(float(4-m.shed))*.042f){
                const float lead=m.run+(.55f*dot(down,m.axis))*m.span;
                const V spot=m.centre+m.axis*cap(lead,m.minSlide,m.maxSlide);
                cast(spot,m.ink,m.shed);
                --m.shed;
            }
        }
        return dirty;
    }

    // Only called on a change in the wet pattern, never for a static pose.
    // Cut long forge facets into stations across the blade, then clip
    // against the union of the prints. Splitting along the blade rather
    // than in both dimensions avoids quadratic costs on the long bevels.
    struct Sample { V p;float density,ink; };
    Sample sample(V p)const{
        Sample result{p,-8,0};
        for(int i=0;i<count;++i){
            const auto& m=marks[i];
            if(m.age>=Life||fabsf(m.centre.z-p.z)>.48f)continue;
            const float dry=cap(m.age/Life);
            const float d=m.weight(p)-sq(dry)*.46f;
            if(d>result.density){
                result.density=d;
                result.ink=m.ink*(1-.67f*sqrtf(dry));
            }
        }
        // No transfer through the guard, leather wrapping or shaft.
        result.density=fminf(result.density,(p.z-(pole?1.405f:.121f))*220.f);
        return result;
    }
    static Tint colour(const Sample& s){
        const float u=s.p.z*376+103*s.p.y;
        const float tooth=.14f*sinf(u)+.14f*sinf(71*s.p.z-389*s.p.y);
        const float ridge=sq(cap(1-fabsf(s.density-.22f)*4.f));
        const float wet=cap(s.ink);
        const int red=int(65+wet*(112+tooth*136+35*ridge)+15*cap(s.density));
        return (unsigned(red)<<16)|(unsigned(5+wet*(8+31*ridge))<<8)|unsigned(10+wet*(12+16*ridge));
    }
    void fragment(Mesh& film,V a,V b,V c,V normal)const{
        if(film.size>29994)return;
        const Sample tri[3]={sample(a),sample(b),sample(c)};
        Sample cutout[4]{};
        int n=0;
        for(int i=0;i<3;++i){
            const Sample& p=tri[i];
            const Sample& q=tri[(i+1)%3];
            if(p.density>=0)cutout[n++]=p;
            if((p.density>=0)!=(q.density>=0)){
                const float t=cap(p.density/(p.density-q.density));
                cutout[n++]={mix(p.p,q.p,t),0,p.ink+(q.ink-p.ink)*t};
            }
        }
        const auto put=[&](int k){
            const auto& s=cutout[k];
            // Lift the film less than a millimetre. The fuller and the
            // gold inlay remain visible at the dry edge.
            film.put(s.p+normal*(.00069f+.00024f*cap(s.density)),normal,colour(s));
        };
        for(int i=2;i<n;++i){put(0);put(i-1);put(i);}
    }
    void coat(Mesh& film,V a,V b,V c,V normal)const{
        const float lo=fminf(a.z,fminf(b.z,c.z)),hi=fmaxf(a.z,fmaxf(b.z,c.z));
        if(hi<(pole?1.405f:.121f)||film.size>=30000)return;
        bool close=false;
        for(int i=0;i<count&&!close;++i){
            const auto& m=marks[i];
            const float radius=m.span*1.58f+.116f;
            close=m.age<Life&&m.centre.z>=lo-radius&&m.centre.z<=hi+radius;
        }
        if(!close||!ImpactFlow::finitePoint(a)||!ImpactFlow::finitePoint(b)||
           !ImpactFlow::finitePoint(c)||!(normal.len()>.01f&&normal.len()<4))return;
        // Preserve winding for both faces. Each of the two trapezoids
        // between successive stations has at most four vertices.
        if(b.z<a.z&&b.z<=c.z){const V t=a;a=b;b=c;c=t;}
        else if(c.z<a.z&&c.z<b.z){const V t=a;a=c;c=b;b=t;}
        const V n=normal.unit();
        const bool swap=b.z>c.z;
        if(swap){const V t=c;c=b;b=t;}
        if(c.z-a.z<.013f){
            if(swap)fragment(film,a,c,b,n);else fragment(film,a,b,c,n);
            return;
        }
        const V across=mix(a,c,(b.z-a.z)/(c.z-a.z));
        auto strip=[&](V left,V right,V topL,V topR,int pieces){
            for(int i=1;i<=pieces;++i){
                const float t0=float(i-1)/pieces,t1=float(i)/pieces;
                const V u=mix(left,topL,t0),v=mix(right,topR,t0);
                const V w=mix(right,topR,t1),x=mix(left,topL,t1);
                if((u-v).len()>.00001f){
                    if(swap)fragment(film,u,w,v,n);else fragment(film,u,v,w,n);
                }
                if((w-x).len()>.00001f){
                    if(swap)fragment(film,u,x,w,n);else fragment(film,u,w,x,n);
                }
            }
        };
        // Viewed in (distance across, height), the a-b-c triangle
        // puts b on the right of the long a-c edge.
        strip(a,a,across,b,int(cap(ceilf((b.z-a.z)/.013f),0,64)));
        strip(across,b,c,c,int(cap(ceilf((c.z-b.z)/.013f),0,64)));
    }
};
} // namespace Sand
