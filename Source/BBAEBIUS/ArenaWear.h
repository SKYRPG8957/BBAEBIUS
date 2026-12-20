#pragma once
#include "ArenaForge.h"
#include "ArmorResponse.h"
#include "Harness.h"

namespace Sand {
// These six slots map to the actual moving sockets. A transition replaces
// section zero of that socket only. There is no damage or physics authority here.
struct ArenaWear {
    enum Part { Crown, Breast, LeftArm, RightArm, LeftLeg, RightLeg, Count };
    static int level(const Fighter& f,int part){
        if(part<0||part>=Count)return 0;
        constexpr int zones[]={Head,Chest,Arm,Arm,Leg,Leg};
        return f.armorStage(zones[part],part==RightArm||part==RightLeg);
    }
    static int outfit(int style,int gear){
        if(CampaignKit::read(gear).coat==3)return 3;
        if(!ArenaKit::active(gear))return style;
        const int type=ArenaKit::type(gear);
        return type<5?type:-1; // the rider and the protagonist share the eagle die
    }
    static void sleeveFinish(Mesh& m,int gear){
        if(!ArenaKit::active(gear))return;
        const auto dye=ArenaForge::colors(gear);
        for(int i=0;i<m.size;++i){
            Tint& c=m.data[i].color;
            if(c==Steel)c=dye.plate;
            else if(c==Brass)c=dye.trim;
            else if(c==Wine)c=dye.cloth;
        }
    }
    // Display wear in a repeatable, socket-local patch. The network carries
    // the damaged region and side, not a high-resolution cut position.
    struct Facet {V centre,out;float span;};
    static Facet patch(int part){
        switch(part){
        case Crown:return {{.105f,.043f,.140f},{.73f,.40f,.55f},.068f};
        case Breast:return {{.225f,-.069f,.181f},{1,-.20f,.05f},.109f};
        case LeftArm:return {{.107f,-.063f,-.154f},{.69f,-.62f,.33f},.065f};
        case RightArm:return {{.005f,.035f,-.166f},{-.88f,.32f,-.34f},.071f};
        default:{
            const float sign=part==LeftLeg?-1.f:1.f;
            return {{.076f,sign*.028f,-.135f},{.94f,sign*.32f,-.08f},.090f};
        }
        }
    }
    // Sample the actual raised relief. Look up a whole row of samples in
    // a single pass, testing only rows spanned by each triangle. Thin cracks
    // therefore remain on the fittings without relying on a flat decal plane.
    static void chase(Mesh& m,int size,Facet patch,V axis,int stage,float length){
        constexpr int n=24;
        float high[n+1]{},track[n+1]{};
        const V up=patch.out.unit(),side=cross(up,axis).unit();
        axis=cross(side,up);
        const float width=stage==1?.0018f:stage==2?.004f:.006f;
        for(int j=0;j<=n;++j){
            high[j]=-.044f;
            track[j]=sinf(j*1.795f)*.003f+sinf(j*3.66f)*.0013f;
        }
        const float scale=.5f*n/length;
        for(int i=0;i<size;i+=3){
            const auto* v=m.data+i;
            const V a=v[0].p-patch.centre,b=v[1].p-patch.centre,c=v[2].p-patch.centre;
            const float ya=dot(a,side),yb=dot(b,side),yc=dot(c,side);
            if((ya>.005f&&yb>.005f&&yc>.005f)||(ya<-.005f&&yb<-.005f&&yc<-.005f))continue;
            const float xa=dot(a,axis),xb=dot(b,axis),xc=dot(c,axis);
            const int first=int(ceilf(fminf(xa,fminf(xb,xc))*scale+n*.5f));
            const int last=int(floorf(fmaxf(xa,fmaxf(xb,xc))*scale+n*.5f));
            if(first>last||first>n||last<0)continue;
            const float d=(xb-xa)*(yc-ya)-(xc-xa)*(yb-ya);
            if(fabsf(d)<1.e-10f)continue;
            for(int j=first<0?0:first;j<=n&&j<=last;++j){
                const float x=(j-n*.5f)/scale-xa,y=track[j]-ya;
                const float u=(x*(yc-ya)-y*(xc-xa))/d,vv=((xb-xa)*y-(yb-ya)*x)/d;
                if(u<-.0001f||vv<-.0001f||u+vv>1.0001f)continue;
                const float h=dot(a*(1-u-vv)+b*u+c*vv,up);
                if(h<.043f)high[j]=fmaxf(high[j],h);
            }
        }
        auto point=[&](int j,int edge){
            const float w=width*(.11f+.89f*sinf(j*Tau*.5f/n));
            return patch.centre+axis*((j-n*.5f)/scale)+side*(track[j]+w*edge)+
                up*(high[j]+(edge==0?.0018f:.0008f));
        };
        for(int j=0;j<n;++j){
            if(high[j]<=-.044f||high[j+1]<=-.044f||fabsf(high[j+1]-high[j])>.014f)continue;
            for(int k=-1;k<1;++k){
                const Tint c=k<0?(stage>1?0x241412:Dark):(stage>1?0x9d6737:Edge);
                Shieldwork::quad(m,point(j,k),point(j+1,k),point(j+1,k+1),point(j,k+1),c);
            }
        }
    }
    static void scar(Mesh& m,int part,int stage){
        if(stage<=0||!m.size)return;
        const int size=m.size;
        Facet spot=patch(part);
        // Seat the mark on the nearest surface of this particular casting.
        float best=1.f;
        V centre=spot.centre;
        for(int i=0;i<size;++i){
            const V v=m.data[i].p;
            const float d=dot(v-spot.centre,v-spot.centre);
            if(d<best){best=d;centre=v;}
        }
        spot.centre=centre;
        const V out=spot.out.unit();
        ArmorResponse response;
        response.equip(1,1,ArmorPart::Cuirass);
        response.count=1;
        response.dents[0]={centre,out,stage==1?.34f:stage==2?.72f:1.f};
        for(int i=0;i<size;++i){
            auto& v=m.data[i];
            const V q=v.p-centre;
            if(dot(q,q)>sq(ArmorResponse::BroadRadius))continue;
            const auto bend=response.sample(v.p,.0018f);
            if(bend.wear<=0)continue;
            v.n=response.bentNormal(v.p,v.n,.0018f);
            v.p=v.p+bend.offset;
            if(bend.wear>.44f)v.color=Dark;
            else if(bend.wear>.19f)v.color=Iron;
        }
        const V side=cross(out,Up).unit();
        const V axis=Up+side*(part==LeftArm||part==LeftLeg?-.62f:.62f);
        chase(m,size,spot,axis,stage,spot.span*(stage==1?.49f:1.f));
        if(stage>1)chase(m,size,spot,side-Up*.18f,stage,spot.span*.59f);
        if(stage==3)chase(m,size,spot,Up-side,stage,spot.span*.68f);
    }
    static void chest(Mesh& m,int style,int gear,bool heavy,int stage){
        const int fit=outfit(style,gear);
        Harness::cuirass(m,heavy&&stage<3,fit,ArenaKit::active(gear));
        if(ArenaKit::active(gear)&&stage<3){
            const auto l=ArenaForge::colors(gear);
            const auto f=Cuirass::Finishes[fit<0?5:fit];
            for(int i=0;i<m.size;++i){
                auto& v=m.data[i];
                if(v.color==f.plate)v.color=l.plate;
                else if(v.color==f.rim)v.color=l.trim;
                else if(v.color==f.inlay)v.color=l.cloth;
            }
        }
        // When the shell buckles the fitted leather lining survives. Leave
        // the lower courses and two irregular fragments on the flank straps.
        if(stage==3&&heavy){
            const auto l=ArenaForge::colors(gear);
            const int first=m.size;
            for(float side:{-1.f,1.f})for(int i=0;i<12;++i){
                auto rim=[&](int j, float row){
                    const float t=j/12.f;
                    const float angle=side*(.35f+1.12f*t);
                    const float split=.51f+.08f*sinf(j*2.48f)+.16f*t;
                    return Harness::chest(angle,.07f+(split-.07f)*row,.023f-.008f*row);
                };
                for(int k=0;k<4;++k){
                    const int a=side<0?i+1:i,b=side<0?i:i+1;
                    const float s=.25f*k,t=s+.25f;
                    Shieldwork::quad(m,rim(a,s),rim(b,s),rim(b,t),rim(a,t),k?l.plate:l.trim);
                    if(k==3){
                        V p=rim(a,t),q=rim(b,t);
                        Shieldwork::quad(m,p,q,q-dir(side*(.35f+.094f*b))*.012f,
                            p-dir(side*(.35f+.094f*a))*.012f,Edge);
                    }
                }
            }
            Harness::easeShoulders(m,first);
        }
        scar(m,Breast,stage);
    }
    static void greave(Mesh& m,int style,int gear,bool heavy,bool right,int stage){
        const int fit=ArenaKit::active(gear)?ArenaKit::type(gear):style;
        Harness::greave(m,right,fit,heavy,stage==3);
        scar(m,right?RightLeg:LeftLeg,stage);
    }
    static void offHand(Mesh& m,int gear,bool plated,int stage){
        if(!ArenaKit::active(gear)){
            Harness::shieldArm(m,plated&&stage<3);
            scar(m,LeftArm,stage);
            return;
        }
        constexpr V v{Harness::Forearm.x,-Harness::Forearm.y,Harness::Forearm.z};
        const auto l=ArenaForge::colors(gear);
        const int count=4+ArenaKit::type(gear)%3;
        m.rod(v*.29f,v*.902f,.077f,.058f,Leather,24);
        for(int j=0;j<count;++j){
            if(stage==3&&j&&j<count-1)continue;
            const float u=float(j)/count,t=u+.98f/count,h=.29f+.61f*u,k=.29f+.61f*t;
            const float a=.082f-.019f*u,b=.080f-.019f*t;
            m.rod(v*h,v*k,a,b,plated?l.plate:0x603828,18);
            m.rod(v*h,v*(h+.013f),a+.001f,a+.001f,l.trim,18);
            const V axis=V{.62f,-.71f,.30f}.unit();
            const V rivet=v*((h+k)*.5f)+axis*(b-.001f);
            Shieldwork::post(m,rivet,rivet+axis*.007f,.005f,.003f,Silver,8);
        }
        scar(m,LeftArm,stage);
    }
    static bool swordArm(Mesh& upper,Mesh& lower,int gear,int stage){
        if(!Harness::swordArm(upper,lower,stage==3))return false;
        sleeveFinish(upper,gear);sleeveFinish(lower,gear);
        scar(lower,RightArm,stage);
        return true;
    }
};
} // namespace Sand
