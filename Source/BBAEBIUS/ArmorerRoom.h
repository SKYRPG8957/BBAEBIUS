#pragma once
#include "ParadeDoor.h"

// Positions in metres. The 18 cm room-light source spheres sit on the
// room side of their wicks, clear of the bronze bowls and nearby props.
namespace Sand::Shop {
inline constexpr V Lamp[]={{-.38f,-1.76f,1.93f},{-1.42f,2.21f,1.93f}};
inline constexpr V Light[]={{-.675f,-1.68f,2.095f},{-1.57f,1.933f,2.10f}};

namespace Interior {
inline constexpr V X{1,0,0},Y{0,1,0};
inline constexpr Tint Bed=0x59483c,Travertine=0xc4a47e,Tufa=0x967964,Tile=0x9c5038,
    Heartwood=0x60351f,Oak=0x824927,Pitch=0x38251f,Scale=0x292827,Steel=0x556274,
    Bronze=0x9d6737,Verdigris=0x4c6657,Void=0x010101;
inline constexpr float Sill=1.02f,Slot=1.15f,Head=1.55f,Door=.68f,Spring=1.72f;
using Gatework::post;
using Gatework::hoop;
using Gatework::quad;
using Gatework::tri;

// Horizontal and vertical axes on a finished face. Positive relief always
// points into the room, including for the inside of the right-hand door.
struct Plane {
    V origin,u,v;
    V front()const{return cross(u,v);}
    V at(float a,float b,float relief=0)const{return origin+u*a+v*b+front()*relief;}
};
inline constexpr Plane West{{-4.4f,0,0},Y,Up},North{{0,0,0},{0,-1,0},Up};
inline constexpr Plane Forge{{0,-2.55f,0},{-1,0,0},Up};
inline constexpr Plane Exit{{-2.6f,2.55f,0},X,Up};

struct ShopRoom {
    Mesh& m;
    Dice rng{};
    float pick(float lo,float hi){return lo+(hi-lo)*rng.roll();}
    // Gatework normalises millimetre-sized facets without V::unit's clamp.
    void solid(V p,V a,V b,V c,Tint tint){
        if(dot(cross(a,b),c)<0)b=b*(-1.f);
        for(int i=0;i<3;++i){
            for(float s:{-1.f,1.f}){
                const V q=p+c*s,r=b*s;
                quad(m,q-a-r,q+a-r,q+a+r,q-a+r,tint);
            }
            const V t=a;a=b;b=c;c=t;
        }
    }
    void box(V p,float w,float d,float h,Tint tint){solid(p,X*(w*.5f),Y*(d*.5f),Up*(h*.5f),tint);}
    void timber(V a,V b,V across,float width,float depth,Tint tint){
        V axis=(b-a).unit(),normal=cross(axis,across).unit();
        solid((a+b)*.5f,(b-a)*.5f,cross(normal,axis)*(width*.5f),normal*(depth*.5f),tint);
    }
    void slab(const Plane& p,float a,float b,float width,float height,float inset,float depth,Tint c){
        solid(p.at(a,b,inset+depth*.5f),p.u*(width*.5f),p.v*(height*.5f),p.front()*(depth*.5f),c);
    }
    // Broken arrises and slightly different bed depths expose a thin mortar
    // joint. The floor uses the same cut stones at a common walking height.
    void ashlar(const Plane& p,float left,float low,float right,float high,float depth,Tint color){
        float w=right-left,h=high-low;
        const float bevel=fminf(.009f,fminf(w,h)*.1f);
        const float limit=fminf(w,h)*.12f;
        const float a=pick(.1f,.9f)*limit,b=pick(.13f,.9f)*limit,c=pick(.1f,1)*limit,d=pick(.16f,.82f)*limit;
        const float u[8]={left+a,right-b,right,right,right-c,left+d,left,left};
        const float v[8]={low,low,low+b,high-c,high,high,high-d,low+a};
        V rim[8],face[8];
        for(int i=0;i<8;++i){
            rim[i]=p.at(u[i],v[i],depth*.38f);
            face[i]=p.at(u[i]+(u[i]>(left+right)*.5f?-bevel:bevel),
                         v[i]+(v[i]>(low+high)*.5f?-bevel:bevel),depth);
        }
        for(int i=0;i<8;++i){
            const int j=(i+1)%8;
            const V r=p.front()*(depth*.38f+.002f);
            quad(m,rim[i]-r,rim[j]-r,rim[j],rim[i],shade(color,.64f));
            quad(m,rim[i],rim[j],face[j],face[i],shade(color,i==4?1.06f:.87f));
        }
        for(int i=1;i<7;++i)tri(m,face[0],face[i],face[i+1],color);
    }
    void course(const Plane& p,float lo,float hi,float base,float top,float step,Tint tint){
        while(hi-lo>.06f){
            float end=lo+step*pick(.64f,1.39f);
            if(hi-end<step*.39f)end=hi;
            float tone=pick(.84f,1.11f);
            const V q=p.at((lo+end)*.5f,(base+top)*.5f);
            for(V wick:Lamp)if(q.z>wick.z){
                const V soot=q-wick;
                tone*=1.f-.40f*cap(1.f-(soot.x*soot.x+soot.y*soot.y)*1.8f);
            }
            ashlar(p,lo+.004f,base+.004f,end-.004f,top-.004f,pick(.016f,.031f),shade(tint,tone));
            lo=end;
        }
    }
    void wall(const Plane& p,float lo,float hi){
        constexpr float heights[]={0,.22f,.57f,.89f,1.00f,1.11f,1.45f,1.79f,2.10f,2.44f,2.56f,2.68f,3.01f,3.3f};
        const bool front=&p==&North,door=&p==&Exit;
        if(!front)slab(p,(lo+hi)*.5f,1.65f,hi-lo,3.3f,-.13f,.13f,Bed);
        for(int i=0;i<13;++i){
            const float base=heights[i],top=heights[i+1];
            const bool brick=top-base<.16f;
            const Tint tint=brick?Tile:i<3?Tufa:Travertine;
            const float step=brick?.38f:.64f;
            if(&p==&West&&base==2.68f){
                course(p,lo,.56f,base,top,step,tint);
                course(p,2.08f,hi,base,top,step,tint);
                // Splay the high window toward the pillow. A deep bottom
                // ledge eclipses the entire opening from a reclining eye.
                slab(p,1.32f,2.845f,1.52f,.33f,.009f,.016f,0xcad7dc);
                for(int bar=0;bar<=8;++bar)
                    slab(p,.56f+.19f*bar,2.845f,.022f,.33f,.025f,.018f,Verdigris);
                slab(p,1.32f,2.68f,1.60f,.035f,.009f,.021f,Travertine);
            }else if(front){
                course(p,lo,-Slot,base,top,step,tint);
                course(p,Slot,hi,base,top,step,tint);
                if(base>2.68f)course(p,-Slot,Slot,base,top,step,tint);
            }else if(door&&base<2.4f){
                const float span=base<Spring?Door:sqrtf(sq(Door)-sq(base-Spring));
                course(p,lo,-span,base,top,step,tint);
                course(p,span,hi,base,top,step,tint);
            }else course(p,lo,hi,base,top,step,tint);
        }
    }
    void shell(){
        box({-2.2f,0,-.061f},4.4f,5.1f,.10f,0x62574e);
        const Plane floor{{0,0,-.011f},X,Y};
        float a=-4.4f;
        for(int row=0;row<9;++row){
            const float b=row==8?0:a+pick(.432f,.525f);
            for(float start=-2.55f;start<2.54f;){
                float end=start+pick(.43f,.94f);
                if(2.55f-end<.21f)end=2.55f;
                ashlar(floor,a+.002f,start+.002f,b-.002f,end-.002f,.011f,shade(0x9f8c74,pick(.78f,1.08f)));
                start=end;
            }
            a=b;
        }
        wall(West,-2.55f,2.55f);
        wall(Forge,0,4.4f);
        wall(Exit,-1.8f,2.6f);
        for(float side:{-1.f,1.f})
            box({.15f,side*1.855f,1.65f},.30f,1.39f,3.3f,Bed);
        box({.15f,0,.458f},.30f,2.32f,.916f,Bed);
        box({.15f,0,(Head+3.308f)*.5f},.30f,2.32f,3.292f-Head,Bed);
        wall(North,-2.55f,2.55f);
        // The only opening looks into a light trap. Do not use a card
        // at the mouth of the recess: hands have to cross the wall plane.
        box({.96f,0,1.28f},.02f,2.36f,.62f,Void);
        for(float side:{-1.f,1.f})box({.485f,side*1.153f,1.28f},.934f,.006f,.60f,Void);
        box({.49f,0,Head+.004f},.94f,2.30f,.008f,Void);
        box({.775f,0,Sill-.01f},.35f,2.30f,.02f,Void);
        box({-2.2f,0,3.35f},4.4f,5.1f,.1f,Pitch);
        for(int i=0;i<19;++i)
            box({-2.2f,(i-9)*(5.1f/19),3.285f},4.4f,.265f,.03f,shade(Heartwood,pick(.76f,.98f)));
        for(float x:{-.48f,-2.05f,-3.82f}){
            box({x,0,3.18f},.21f,5.1f,.20f,0x422819);
            for(float s:{-1.f,1.f}){
                box({x,2.40f*s,3.02f},.25f,.30f,.13f,Heartwood);
                box({x,s*2.19f,3.08f},.219f,.074f,.022f,Scale);
                for(float sign:{-1.f,1.f})
                    box({x+sign*.107f,s*2.19f,3.16f},.01f,.074f,.17f,Scale);
            }
        }
    }
    void arch(const Plane& p,float z,float radius,float wide,int count){
        for(int i=0;i<count;++i){
            const bool key=i==count/2;
            float t=Tau*.5f*i/count+.002f,u=Tau*.5f*(i+1)/count-.002f;
            const float outer=radius+wide+(key?.045f:0.f),depth=key?.155f:pick(.101f,.123f);
            const Tint color=key?0xdcc49e:shade(i%5==1?0xbca182:Travertine,pick(.83f,1.06f));
            auto point=[&](float angle,float r,float offset){return p.at(r*cosf(angle),z+r*sinf(angle),offset);};
            const V base[]={point(t,radius,.004f),point(t,outer,.004f),point(u,outer,.004f),point(u,radius,.004f)};
            V high[4],rim[4];
            for(int j=0;j<4;++j){
                high[j]=base[j]+p.front()*(depth-.017f);
                const float a=(j==0||j==1)?t+.004f:u-.004f;
                rim[j]=point(a,(j==0||j==3)?radius+.012f:outer-.012f,depth);
            }
            quad(m,rim[0],rim[1],rim[2],rim[3],color);
            for(int j=0;j<4;++j){
                const int k=(j+1)%4;
                quad(m,base[j],base[k],high[k],high[j],shade(color,.75f));
                quad(m,high[j],high[k],rim[k],rim[j],shade(color,.90f));
            }
        }
        for(float side:{-1.f,1.f}){
            const float bottom=&p==&Exit?0:Sill;
            const int blocks=&p==&Exit?6:2;
            float step=(z-bottom-.075f)/blocks;
            for(int i=0;i<blocks;++i){
                const float x=side*(radius+wide*.5f);
                slab(p,x,bottom+(i+.5f)*step,wide,step-.003f,0,.104f,shade(Travertine,pick(.78f,1)));
            }
            slab(p,side*(radius+wide*.5f),z-.044f,wide+.013f,.066f,.0f,.131f,0xb79874);
            slab(p,side*(radius+wide*.5f),z-.009f,wide+.017f,.024f,.0f,.147f,0xdec7a1);
        }
    }
    // A round bronze shop seal above a stone lintel. The anvil silhouette
    // stays readable from the opposite wall without a painted sign.
    void window(){
        const Plane& p=North;
        constexpr float r=1.16f;
        arch(p,Spring,r,.186f,17);
        slab(p,0,(Spring+Head)*.5f,Slot*2+.022f,Spring-Head,0,.093f,0x947659);
        slab(p,0,Head+.025f,Slot*2+.022f,.048f,.086f,.022f,0x584030);
        slab(p,0,Spring-.029f,Slot*2+.022f,.018f,.089f,.012f,Bronze);
        for(int i=0;i<48;++i){
            auto edge=[&](int k,float radius){return p.at(radius*cosf(k*Tau/96),Spring+radius*sinf(k*Tau/96),.054f);};
            tri(m,p.at(0,Spring,.054f),edge(i,r+.04f),edge(i+1,r+.04f),0x632c25);
            for(float t:{1.053f,1.107f})
                quad(m,edge(i,t)+p.front()*.006f,edge(i,t+.012f)+p.front()*.006f,
                    edge(i+1,t+.012f)+p.front()*.006f,edge(i+1,t)+p.front()*.006f,0xb78950);
        }
        const V hub=p.at(0,2.214f,.052f),n=p.front();
        post(m,hub,hub+n*.032f,.344f,.331f,Pitch,40);
        post(m,hub+n*.031f,hub+n*.049f,.292f,.282f,0x283936,40);
        hoop(m,hub+n*.033f,p.u,Up,.318f,.012f,Bronze,40,6);
        hoop(m,hub+n*.05f,p.u,Up,.279f,.005f,Brass,40,5);
        const V shape[]={{-.215f,0,.076f},{-.064f,0,.076f},{-.064f,0,.096f},{.183f,0,.096f},
            {.183f,0,.033f},{.069f,0,.006f},{.055f,0,-.075f},{.127f,0,-.108f},
            {.127f,0,-.134f},{-.107f,0,-.134f},{-.107f,0,-.108f},{-.039f,0,-.071f},
            {-.048f,0,.008f},{-.128f,0,.026f}};
        auto edge=[&](int i){return hub+p.u*shape[i].x+Up*shape[i].z+n*.058f;};
        auto plate=[&](int a,int b,int c,int d){
            quad(m,edge(d),edge(c),edge(b),edge(a),Brass);
        };
        plate(0,1,12,13);plate(2,3,4,5);plate(1,2,5,12);
        plate(12,5,6,11);plate(11,6,7,10);plate(10,7,8,9);
        for(int i=0;i<14;++i){
            const V a=edge(i),b=edge((i+1)%14);
            quad(m,a,b,b-n*.012f,a-n*.012f,Bronze);
        }
        for(float side:{-1.f,1.f}){
            V last=p.at(side*.418f,1.89f,.073f);
            for(int i=1;i<=9;++i){
                float t=i/9.f;
                const V stem=p.at(side*(.418f+.47f*t),1.89f+.34f*t*t,.073f);
                post(m,last,stem,.006f,.005f,Bronze,6);
                for(float rise:{-1.f,1.f}){
                    V path=(stem-last).unit(),crossing=cross(n,path)*(side*rise);
                    V tip=last+path*.078f+crossing*.077f;
                    V leaf=mix(last,tip,.5f),half=(path-crossing)*.012f;
                    V ridge=leaf+n*.012f;
                    for(float s:{-1.f,1.f}){
                        V corner=leaf+half*s;
                        if(dot(cross(corner-last,tip-last),n)>0)quad(m,corner,tip,ridge,last,Bronze);
                        else quad(m,corner,last,ridge,tip,Brass);
                    }
                }
                last=stem;
            }
        }
    }
    void door(){
        const Plane& p=Exit;
        arch(p,Spring,Door,.18f,13);
        slab(p,0,Spring*.5f,Door*2,Spring,0,.039f,Pitch);
        auto top=[](float u){return Spring+sqrtf(fmaxf(0,Door*Door-u*u));};
        for(int i=0;i<44;++i){
            float u=Door*(i/22.f-1),v=Door*((i+1)/22.f-1);
            tri(m,p.at(0,Spring,.039f),p.at(v,top(v),.039f),p.at(u,top(u),.039f),Pitch);
        }
        constexpr float step=2*Door/9;
        for(int i=0;i<9;++i){
            const float a=-Door+i*step+.0035f,b=-Door+(i+1)*step-.0035f;
            const float depth=pick(.052f,.057f);
            const Tint tint=shade(Oak,pick(.72f,1.05f));
            for(int j=0;j<4;++j){
                const float u=a+(b-a)*j*.25f,v=a+(b-a)*(j+1)*.25f;
                quad(m,p.at(u,.006f,depth),p.at(v,.006f,depth),
                     p.at(v,top(v),depth),p.at(u,top(u),depth),tint);
            }
            for(float u:{a,b}){
                V A=p.at(u,.006f,depth),B=p.at(u,top(u),depth),back=p.front()*(.037f-depth);
                if(u==a)quad(m,A,B,B+back,A+back,Heartwood);
                else quad(m,B,A,A+back,B+back,Heartwood);
            }
            for(int j=0;j<7;++j){
                const float h=pick(.05f,1.61f),x=pick(a+.008f,b-.008f);
                const float l=fminf(top(x)-.026f-h,pick(.19f,.66f));
                if(l<.04f)continue;
                V start=p.at(x,h,depth+.0009f),mid=p.at(x+pick(-.005f,.005f),h+l*.45f,depth+.0009f);
                V end=p.at(x,h+l,depth+.0009f),spread=p.u*pick(.0008f,.003f);
                if(j>=3+(i*7)%5)continue;
                quad(m,start,mid+spread,end,mid-spread,shade(tint,.84f));
            }
        }
        for(float h:{.28f,1.42f,2.01f}){
            const float half=h>1.8f?.552f:.641f;
            slab(p,0,h,2*half,.081f,.049f,.027f,Scale);
            slab(p,0,h+.030f,2*half,.006f,.075f,.003f,Bronze);
            for(int k=-3;k<=3;++k){
                V nail=p.at(k*half*.30f,h,.074f);
                post(m,nail,nail+p.front()*.012f,.016f,.011f,Bronze,8);
            }
            if(h<1.8f){
                V pin=p.at(.626f,h,.082f);
                post(m,pin-Up*.11f,pin+Up*.11f,.022f,.022f,Iron,12);
                for(float s:{-1.f,1.f})
                    post(m,pin+Up*(s*.068f),pin+Up*(s*.094f),.027f,.027f,Brass,12);
            }
        }
        const V fitting=p.at(-.4f,1.142f,.05f),n=p.front();
        post(m,fitting,fitting+n*.031f,.116f,.109f,Scale,20);
        hoop(m,fitting+n*.031f,p.u,Up,.098f,.006f,Bronze,20,6);
        post(m,fitting+n*.027f,fitting+n*.112f,.041f,.023f,Brass,10);
        hoop(m,fitting+n*.094f-Up*.062f,p.u,Up,.070f,.0115f,Brass,24,8);
    }
    void counter(){
        // Worktop planed flush at 1.02 m. No goods, balances or fittings on
        // its surface. Only the part penetrating the dark passage is black.
        box({-.510f,0,.953f},1.08f,2.90f,.079f,Pitch);
        box({.315f,0,.978f},.570f,2.90f,.084f,Void);
        for(int k=0;k<6;++k){
            const float x=-.96f+k*.18f;
            const Tint timberColor=shade(0x8a5231,pick(.78f,1.07f));
            box({x,0,.985f},.1788f,2.898f,.069f,timberColor);
            // Worn hand paths interrupt the fibres. A distinct knot or
            // split on each plank bends the nearby fibres around it.
            // Keep the existing colour sequence of later planks, stock
            // and bedding. Reserve the old 22 samples of five draws each.
            Dice grain=rng;
            for(int j=0;j<22*5;++j)rng.roll();
            const float knot=x-.014f+.033f*grain.roll();
            const float at=-1.14f+2.28f*grain.roll();
            const float lean=.011f*(grain.roll()-.5f);
            const int count=8+int(grain.roll()*6);
            for(int i=0;i<count;++i){
                float line=x-.072f+.137f*(i+.64f*grain.roll())/count;
                const float start=-1.39f+2.48f*grain.roll();
                const float length=fminf(1.416f-start,.143f+1.33f*grain.roll());
                const float width=.0008f+.0017f*grain.roll(),phase=Tau*grain.roll();
                auto point=[&](int j,float side){
                    const float u=j/6.f,y=start+length*u;
                    float fibre=line+.0023f*sinf(6*y+phase)+lean*y;
                    const float d=fibre-knot;
                    fibre+=.011f*expf(-sq((y-at)/.152f)-sq(d/.044f))*(d<0?-1.f:1.f);
                    const float wear=.47f+.53f*cap(fabsf(y)*2);
                    const float edge=width*(.17f+.83f*sinf(Tau*.5f*u))*wear;
                    return V{cap(fibre,x-.084f,fminf(x+.083f,-.008f))+side*edge,y,Sill};
                };
                const Tint streak=shade(timberColor,i%4?.86f:1.077f);
                for(int j=0;j<6;++j)quad(m,point(j,-1),point(j,1),point(j+1,1),point(j+1,-1),streak);
            }
            if(k%3!=1){
                const float radius=.007f+.007f*grain.roll(),length=.032f+.042f*grain.roll();
                const V center={knot,at,Sill+.00019f};
                auto bark=[&](int j){
                    const float a=Tau*j/20;
                    return center+V{radius*cosf(a)+.003f*sinf(a),length*sinf(a),0};
                };
                for(int j=0;j<20;++j)
                    tri(m,center,bark(j),bark(j+1),shade(timberColor,j<9?.72f:.79f));
            }
        }
        box({-.49f,0,.085f},1.055f,2.85f,.17f,0x77604c);
        box({-.50f,0,.147f},1.073f,2.875f,.039f,0xa48b69);
        box({-.476f,0,.54f},.982f,2.74f,.75f,Pitch);
        for(int i=-8;i<=8;++i)
            box({-.977f,i*.16f,.525f},.028f,.157f,.72f,shade(Heartwood,pick(.77f,1.14f)));
        for(int i=-1;i<=1;++i)for(float side:{-1.f,1.f}){
            const float middle=i*.904f;
            V a={-1.006f,middle-side*.375f,.23f},b={-1.006f,middle+side*.374f,.804f};
            if(i==0?side>0:side*i<0)timber(a,b,X,.032f,.067f,0x713d24);
        }
        for(float h:{.211f,.859f})box({-1.007f,0,h},.055f,2.85f,.10f,0x6e3c22);
        for(float y:{-1.354f,-.453f,.453f,1.354f}){
            box({-1.009f,y,.535f},.049f,.111f,.752f,Oak);
            for(float z:{.207f,.865f}){
                box({-1.038f,y,z},.01f,.108f,.102f,.21f<z?Scale:0x342e2b);
                for(float s:{-1.f,1.f}){
                    V pin={-1.043f,y+.031f*s,z};
                    post(m,pin,pin-X*.006f,.012f,.008f,Bronze,8);
                }
            }
        }
        for(float side:{-1.f,1.f}){
            for(int i=0;i<6;++i)box({-.878f+i*.158f,1.385f*side,.534f},.154f,.063f,.73f,shade(Heartwood,pick(.85f,1.05f)));
            box({-.48f,1.412f*side,.80f},.96f,.031f,.04f,Scale);
        }
        box({-1.038f,0,.908f},.017f,2.887f,.014f,Bronze);
    }
    void light(int i){
        const V flame=Lamp[i],out=i?Y*(-1):X*(-1),across=out.right();
        const V wall=flame-out*(i?.34f:.38f),foot=wall+out*.067f-Up*.336f;
        solid(foot,across*.069f,Up*.187f,out*.052f,Scale);
        for(float s:{-1.f,1.f}){
            const V a=foot+Up*(s*.139f)+out*.045f;
            post(m,a,a+out*.019f,.020f,.012f,Brass,9);
        }
        const V base=flame-Up*.187f;
        timber(foot-Up*.114f,base,across,.045f,.036f,Verdigris);
        timber(foot+Up*.014f,base,across,.032f,.027f,Bronze);
        post(m,base-Up*.043f,base+Up*.052f,.027f,.051f,Bronze,16);
        post(m,base,base+Up*.069f,.037f,.122f,0x865332,20);
        post(m,base+Up*.069f,base+Up*.108f,.122f,.133f,Verdigris,20);
        hoop(m,base+Up*.107f,X,Y,.132f,.008f,Brass,20,6);
        post(m,base+Up*.107f,base+Up*.113f,.120f,.114f,Scale,16);
        post(m,flame-Up*.078f,flame-Up*.021f,.015f,.009f,0x302217,9);
        V wick=flame-Up*.044f,tip=flame+Up*.078f+across*.012f;
        post(m,wick,flame,.012f,.027f,0xff9e39,10);
        post(m,flame,tip,.027f,.001f,0xffc95d,10);
        post(m,wick+out*.011f,flame+out*.021f+Up*.033f,.015f,.002f,0xffcb85,9);
    }
    void jar(V base,float scale,Tint tint,bool sealed){
        const V top=base+Up*(.31f*scale);
        post(m,base,base+Up*(.05f*scale),.068f*scale,.102f*scale,tint,16);
        post(m,base+Up*(.05f*scale),base+Up*(.18f*scale),.102f*scale,.117f*scale,tint,16);
        post(m,base+Up*(.18f*scale),top-Up*(.055f*scale),.117f*scale,.054f*scale,tint,16);
        post(m,top-Up*(.056f*scale),top,.052f*scale,.041f*scale,shade(tint,.80f),16);
        hoop(m,top,X,Y,.044f*scale,.009f*scale,tint,16,5);
        hoop(m,base+Up*(.175f*scale),X,Y,.117f*scale,.005f*scale,0x492f23,16,4);
        for(float side:{-1.f,1.f}){
            auto point=[&](int j){
                float t=j/8.f;
                return base+X*(side*scale*(.047f+.049f*t+.075f*sinf(t*Tau*.5f)))+Up*(scale*(.28f-.083f*t));
            };
            for(int j=0;j<8;++j)post(m,point(j),point(j+1),.013f*scale,.013f*scale,shade(tint,.95f),6);
        }
        if(sealed)post(m,top,top+Up*(.029f*scale),.035f*scale,.037f*scale,Tufa,10);
        else post(m,top,top+Up*.002f,.038f*scale,.038f*scale,Pitch,16);
    }
    // A pitched iron face, horn, heel and drawn waist on a banded oak stump.
    void anvil(){
        V root={-.784f,-2.16f,0};
        post(m,root,root+Up*.619f,.263f,.226f,0x603d24,15);
        for(int i=0;i<15;++i){
            const V d=dir(Tau*i/15.f);
            post(m,root+d*.261f+Up*.013f,root+d*.223f+Up*.602f,.006f,.003f,Pitch,5);
        }
        for(float z:{.089f,.507f}){
            V p=root+Up*z;const float r=.267f-z*.060f;
            post(m,p,p+Up*.039f,r,r-.002f,Scale,16);
        }
        const V foot=root+Up*.62f;
        box(foot+Up*.022f,.331f,.236f,.045f,Scale);
        box(foot+Up*.149f,.17f,.12f,.216f,0x39383a);
        for(float s:{-1.f,1.f}){
            timber(foot+X*(s*.134f)+Up*.045f,foot+X*(s*.058f)+Up*.112f,Y,.178f,.048f,Iron);
            timber(foot+X*(s*.061f)+Up*.145f,foot+X*(s*.168f)+Up*.222f,Y,.105f,.048f,Scale);
        }
        V surface=foot+Up*.259f;
        box(surface,.421f,.144f,.082f,Iron);
        box(surface+Up*.042f,.418f,.15f,.01f,Steel);
        box(surface+Up*.048f+X*.167f,.034f,.033f,.003f,Scale);
        const V horn=surface-X*.206f;
        post(m,horn,horn-X*.09f,.061f,.042f,Steel,12);
        post(m,horn-X*.09f,horn-X*.231f+Up*.034f,.042f,.007f,Steel,12);
    }
    void tongs(V hinge,V tangent,V axis){
        const V normal=cross(axis,tangent).unit();
        for(float s:{-1.f,1.f}){
            const V at=hinge+normal*(s*.007f);
            const V handle=at+axis*.34f+tangent*(s*.051f);
            const V jaw=at-axis*.08f-tangent*(s*.048f);
            post(m,at,handle,.013f,.009f,Iron,8);
            post(m,handle-axis*.057f,handle,.012f,.011f,Pitch,8);
            timber(at,jaw,normal,.012f,.021f,Iron);
            timber(jaw,at-axis*.144f-tangent*(s*.011f),normal,.013f,.018f,Steel);
        }
        post(m,hinge-normal*.026f,hinge+normal*.026f,.016f,.017f,Bronze,10);
    }
    void smith(){
        anvil();
        constexpr float y=-2.217f;
        for(float x:{-3.647f,-1.53f})for(float side:{-1.f,1.f}){
            box({x,y+side*.211f,.405f},.093f,.099f,.81f,0x5d3924);
            box({x,y+side*.211f,.085f},.10f,.105f,.036f,Scale);
        }
        box({-2.59f,y,.787f},2.364f,.552f,.103f,Pitch);
        for(int j=-1;j<=1;++j)box({-2.59f,y+j*.204f,.863f},2.436f,.201f,.070f,shade(Oak,1+j*.10f));
        box({-2.59f,y,.266f},2.16f,.484f,.044f,Heartwood);
        for(int j=0;j<8;++j){
            V p={-1.86f-.015f*j,y+(j%3-1)*.062f,.312f+.045f*(j/3)};
            box(p,.535f-.021f*j,.055f,.044f,j%3?Iron:Steel);
        }
        jar({-3.15f,y,.288f},1.018f,0xaa6041,true);
        jar({-3.42f,y+.034f,.288f},.608f,0x825034,false);
        box({-2.505f,-2.49f,1.885f},2.16f,.069f,.093f,Heartwood);
        for(float x:{-3.44f,-3.15f,-2.92f,-2.41f,-2.09f,-1.865f,-1.67f}){
            V p={x,-2.46f,1.883f};
            post(m,p,p+Y*.131f+Up*.019f,.011f,.014f,Bronze,8);
        }
        for(float x:{-3.44f,-3.15f,-1.67f}){
            const float length=x<-3.3f?.61f:x<-3.f?.437f:.56f;
            const V base={x,-2.387f,1.825f};
            post(m,base,base-Up*length,.02f,.014f,0x865431,11);
            post(m,base-Up*(length-.093f),base-Up*length,.019f,.018f,Leather,10);
            box(base+Up*.034f,.185f,.066f,.064f,Iron);
            for(float s:{-1.f,1.f})box(base+Up*.034f+X*(s*.091f),.017f,.070f,.069f,Steel);
        }
        tongs({-2.92f,-2.375f,1.79f},X,Up*(-1.f));
        tongs({-2.372f,-2.372f,1.782f},X,dir(.01f)*.24f-Up*.97f);
        for(float x:{-2.09f,-1.865f}){
            V h={x,-2.371f,1.9f};
            post(m,h,h-Up*.185f,.019f,.016f,Oak,10);
            post(m,h-Up*.165f,h-Up*.191f,.023f,.022f,Brass,10);
            box(h-Up*.361f,.042f,.015f,.345f,Iron);
            for(int notch=0;notch<14;++notch)
                box(h-Up*(.225f+notch*.021f)+Y*.008f,.041f,.002f,.003f,Steel);
        }
        // A punch block with iron drifts, a palm stone and a small hand maul.
        box({-3.429f,y,.963f},.28f,.18f,.13f,Heartwood);
        for(int i=0;i<5;++i){
            V p={-3.517f+.044f*i,y+.025f*cosf(i*5.f),1.018f};
            post(m,p,p+Up*(.185f+.05f*sinf(i*5.41f)),.013f,.009f,i%2?Iron:Steel,9);
        }
        box({-2.83f,y+.05f,.922f},.276f,.109f,.047f,0x73817b);
        timber({-2.20f,-2.01f,.94f},{-1.86f,-2.28f,.94f},Up,.032f,.041f,Oak);
        timber({-1.921f,-2.357f,.94f},{-1.783f,-2.18f,.94f},Up,.084f,.074f,Iron);
        tongs({-2.52f,-2.16f,.923f},Y,X);
    }
    // A folded length of dyed wool turns continuously over the shelf lip.
    void cloth(float x,float z){
        const float w=.356f;
        for(int i=0;i<25;++i){
            auto edge=[&](int k,int j){
                const float t=k/25.f,s=j/9.f;
                const float fold=.019f*sinf(t*Tau*3.68f)+.008f*cosf(t*Tau*6);
                if(j<0)return V{x+w*(t-.5f),j==-2?2.392f:2.022f,z+.025f+fold*.29f};
                return V{x+w*(t-.5f),2.f+fold*(.3f+s),z-s*(.318f+.031f*cosf(t*4.1f))};
            };
            for(int j=-2;j<9;++j){
                const Tint color=i==1||i==23||j==7?0xc19755:0x732b22;
                quad(m,edge(i+1,j),edge(i,j),edge(i,j+1),edge(i+1,j+1),color);
            }
        }
    }
    void shelves(){
        for(float x:{-1.141f,-.157f})for(float y:{2.079f,2.438f})
            box({x,y,1.095f},.071f,.075f,2.19f,Heartwood);
        for(float z:{.16f,.733f,1.273f,1.826f,2.10f}){
            box({-.65f,2.267f,z-.039f},1.119f,.473f,.078f,0x75442a);
            for(float x:{-1.139f,-.157f}){
                V a={x,2.025f,z-.03f};
                box(a,.09f,.026f,.105f,Scale);
                post(m,a,a-Y*.024f,.011f,.007f,Bronze,8);
            }
        }
        for(int i=0;i<3;++i){
            const float r=i==1?.106f:.091f;
            V core={-.947f+.261f*i,2.412f,.16f+r};
            post(m,core,core-Y*.334f,r,r,i==1?0x8c592e:Leather,16);
            hoop(m,core-Y*.339f,X,Up,r*.66f,.006f,0x3b221c,14,5);
            hoop(m,core-Y*.339f,X,Up,r*.30f,.005f,0x3b221c,12,4);
        }
        jar({-.921f,2.272f,.733f},1.2f,Tile,true);
        jar({-.509f,2.30f,.733f},.944f,0xc59861,false);
        cloth(-.871f,1.273f);
        for(int j=0;j<3;++j)box({-.444f-.009f*j,2.286f,1.306f+.061f*j},.294f,.319f,.061f,j%2?0xb18959:0x484433);
        for(float x:{-.817f,-.487f})jar({x,2.258f,1.826f},.639f,0xa96643,true);
        box({-.612f,2.26f,2.223f},.67f,.361f,.235f,0x72401f);
        for(float x:{-.84f,-.39f}){
            box({x,2.077f,2.223f},.043f,.011f,.235f,Scale);
            box({x,2.262f,2.343f},.043f,.369f,.011f,Scale);
        }
    }
    void hide(){
        // A leather apron with a buckled belt hanging beside a folded spare.
        for(int count=0;count<2;++count){
            const float center=count?1.21f:-.59f;
            V eye=West.at(center,2.34f,.074f);
            post(m,eye-X*.049f,eye+X*.078f,.016f,.018f,Bronze,10);
            for(float s:{-1.f,1.f})
                timber(eye+X*.036f,West.at(center+s*.124f,2.05f,.083f),X,.014f,.031f,0x41251a);
            for(int i=0;i<26;++i){
                auto fold=[&](int k,int j){
                    const float t=k/26.f,h=j/17.f;
                    const float width=count?.376f:.26f+.409f*cap(h*3);
                    float wrinkle=.025f*cosf(t*Tau*3.5f+h)+.014f*sinf(t*Tau*6);
                    return West.at(center+width*(t-.5f),2.056f-h*(1.27f+.035f*sinf(9*t)),.109f+wrinkle);
                };
                for(int j=0;j<17;++j){
                    Tint tint=j==5?Pitch:i==0||i==25?0x4d2f20:count?0x554535:0x874c2c;
                    quad(m,fold(i,j),fold(i,j+1),fold(i+1,j+1),fold(i+1,j),tint);
                }
            }
            hoop(m,West.at(center,1.641f,.15f),Y,Up,.043f,.007f,Bronze,12,5);
        }
    }
    void wear(){
        // Scuffed bronze edging below the lintel, away from moving sleeves.
        for(int i=-12;i<=12;i++){
            slab(North,i*.09f,1.586f,.089f,.027f,.109f,.005f,
                shade(i%5?Bronze:Verdigris,pick(.64f,1.11f)));
            if(i%3==0){
                V pin=North.at(i*.09f,1.586f,.114f);
                post(m,pin,pin-X*.006f,.009f,.006f,Brass,8);
            }
        }
        for(int i=0;i<38;i++){
            V start={pick(-3.72f,-1.61f),-1.911f,pick(.836f,.888f)};
            tri(m,start,start+Up*.003f,start+X*pick(.05f,.21f),i%4?Pitch:0xae7650);
        }
        for(float x:{-3.64f,-1.53f}){
            box({x,-1.905f,.841f},.08f,.012f,.110f,Verdigris);
            for(float z:{.81f,.87f})post(m,{x,-1.90f,z},{x,-1.886f,z},.012f,.008f,Bronze,8);
        }
    }
    void cot(){
        // The west wall leaves a clear aisle at x=-2.60 and a clear start
        // at (-3.54,0). The head is at +Y. Visit uses the padded footprint.
        const V centre={-3.83f,1.38f,0};
        for(float s:{-1.f,1.f}){
            for(float t:{-1.f,1.f}){
                const V foot=centre+X*(s*.351f)+Y*(t*.921f);
                box(foot+Up*.224f,.074f,.075f,.448f,Oak);
                box(foot+Up*.061f,.079f,.080f,.040f,Scale);
            }
            box(centre+X*(s*.35f)+Up*.323f,.053f,1.85f,.118f,Heartwood);
            box(centre+Y*(s*.926f)+Up*.326f,.66f,.054f,.112f,Oak);
        }
        for(int i=-7;i<=7;i++)
            box(centre+Y*(i*.12f)+Up*.348f,.68f,.092f,.024f,Oak);
        box(centre+Up*.42f,.705f,1.772f,.12f,0xb69a6b);
        box(centre+Y*.657f+Up*.481f,.59f,.395f,.002f,0xc1a877);
        // Quilt and bolster, with rolled side hems and a woven border.
        for(int layer=0;layer<2;layer++){
            const int rows=layer?10:30;
            auto sample=[&](int i,int j){
                float u=(i-10)*.1f,t=float(j)/rows;
                float bulge=(1-u*u)*4*t*(1-t);
                if(layer)return centre+X*(.307f*u)+Y*(.45f+.42f*t)+Up*(.482f+.13f*sqrtf(cap(bulge)));
                float h=.493f+.024f*bulge+.008f*sinf(13*u+6*t)+.004f*cosf(21*t+3*u);
                if(i==0||i==20)h-=.153f;
                return centre+X*(.385f*u)+Y*(-.905f+1.35f*t)+Up*h;
            };
            for(int i=0;i<20;i++)for(int j=0;j<rows;j++){
                Tint dye=layer?0xd3bd93:(i==2||i==17||j==3||j==5)?0xc39751:0x743832;
                quad(m,sample(i,j),sample(i+1,j),sample(i+1,j+1),sample(i,j+1),
                    shade(dye,pick(.94f,1.04f)));
            }
        }
    }
    void build(){
        shell();window();door();counter();
        light(0);light(1);
        smith();shelves();hide();wear();cot();
    }
};
} // namespace Interior

inline void buildRoom(Mesh& m){
    m.size=0;
    Interior::ShopRoom{m}.build();
}
} // namespace Sand::Shop
