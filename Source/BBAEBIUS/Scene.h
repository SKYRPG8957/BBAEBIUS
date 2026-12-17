#pragma once
#include "Duel.h"
#include <stdlib.h>

namespace Sand {
using Tint=unsigned;
constexpr Tint Gold=0xffbc6c,Brass=0xb67a37,Iron=0x434754,Silver=0xd1e0e3,Black=0x211923,
    Wine=0x991e27,Linen=0xffdfa6,Leather=0x532921,Stone=0xcfad81,Skin=0xbb6742;
inline Tint shade(Tint c,float f){
    return (unsigned(cap((c>>16)*f,0,255))<<16)|(unsigned(cap(((c>>8)&255)*f,0,255))<<8)|unsigned(cap((c&255)*f,0,255));
}
struct Vertex { V p,n; Tint color; };
struct Mesh {
    Vertex* data=nullptr;
    int size=0,capacity=0;
    Mesh()=default;
    Mesh(const Mesh&)=delete;
    Mesh& operator=(const Mesh&)=delete;
    ~Mesh(){free(data);}
    void put(V p,V n,Tint c){
        if(size==capacity){
            capacity=capacity?capacity*2:8192;
            data=static_cast<Vertex*>(realloc(data,sizeof(Vertex)*capacity));
        }
        data[size++]={p,n,c};
    }
    void tri(V a,V b,V c,Tint col){
        V n=cross(b-a,c-a).unit();put(a,n,col);put(b,n,col);put(c,n,col);
    }
    void quad(V a,V b,V c,V d,Tint col){tri(a,b,c,col);tri(a,c,d,col);}
    // Half-extent vectors, with no requirement that the axes be world aligned.
    void box(V p,V x,V y,V z,Tint c){
        for(int i=0;i<3;i++){
            for(float s=-1;s<=1;s+=2){
                V q=p+z*s;
                quad(q-x-y*s,q+x-y*s,q+x+y*s,q-x+y*s,c);
            }
            V t=x;x=y;y=z;z=t;
        }
    }
    void rod(V a,V b,float r,float end,Tint c,int sides=10,V ax={0,1,0},float ratio=1){
        V w=(b-a).unit();
        if(cross(w,ax).len()<.01f)ax=Up;
        V y=cross(w,ax).unit(),x=cross(y,w);
        V prev=x;
        for(int i=1;i<=sides;i++){
            float t=Tau*i/sides;
            V next=x*cosf(t)+y*(sinf(t)*ratio);
            V n=(prev+w*((r-end)/(b-a).len())).unit();
            V m=(next+w*((r-end)/(b-a).len())).unit();
            V p=a+prev*r,q=a+next*r,u=b+next*end,v=b+prev*end;
            put(p,n,c);put(q,m,c);put(u,m,c);put(p,n,c);put(u,m,c);put(v,n,c);
            if(r>0)tri(a,q,p,c);
            if(end>0)tri(b,v,u,c);
            prev=next;
        }
    }
    void band(V a,V b,float t,float r,Tint c,float thickness=.025f){
        V p=mix(a,b,t),delta=(b-a).unit()*thickness*.5f;
        rod(p-delta,p+delta,r,r,c,12);
    }
};
inline void stadium(Mesh& m){
    Dice rng;
    m.size=0;
    m.rod({0,0,-.4f},{},25,25,0xd6aa71,100);
    for(int i=0;i<2600;i++){
        V x=dir(rng.roll()*Tau),p=x*(sqrtf(rng.roll())*15.5f);
        float s=.006f+sq(rng.roll())*.045f;
        m.tri(p-x*s,p+x.right()*s,p+Up*.012f,shade(0xba8657,.72f+rng.roll()*.69f));
    }
    for(int i=0;i<52;i++){
        float angle=i*Tau/52;
        V out=dir(angle),side=out.right();
        auto pt=[&](float r,float z,float y=0){return out*r+side*y+Up*z;};
        auto slab=[&](float r,float z,float half,float h,Tint c){
            m.box(pt(r,z),out*half,side*(r*.062f),Up*h,c);
        };
        slab(16,1.18f,.4f,1.21f,shade(Stone,.82f+.22f*rng.roll()));
        slab(15.6f,.21f,.17f,.21f,Brass);
        slab(15.7f,2.39f,.24f,.09f,Linen);
        slab(15.65f,2.19f,.21f,.055f,Brass);
        if(i%2==0){
            V p=pt(15.47f,2.45f);
            m.box(p-Up*.58f,out*.04f,side*.56f,Up*.58f,Wine);
            m.tri(p-side*.56f-Up*1.16f,p-Up*1.65f,p+side*.56f-Up*1.16f,Wine);
            p=p-out*.05f-Up*.68f;
            m.quad(p+Up*.49f,p-side*.29f,p-Up*.49f,p+side*.29f,Gold);
        }
        for(int j=0;j<9;j++){
            float r=16.9f+j*.94f,z=2.1f+j*.49f;
            slab(r,z-.28f,.53f,.28f,shade(Stone,.68f+.16f*rng.roll()));
            for(int k=-2;k<=2;k++){
                if(i%5==0 && k==0)continue;
                V base=pt(r,z,r*.0237f*(k+rng.roll()*.26f));
                Tint clothes[]={Wine,Iron,0x364344,Leather,Linen,0xab6f43,0x61383b};
                Tint cloth=shade(clothes[int(rng.roll()*7)],.6f+.44f*rng.roll());
                V neck=base+Up*(.64f+.32f*rng.roll());
                m.box(mix(neck,base,.5f),out*.136f,side*.17f,(neck-base)*.5f,cloth);
                m.box(neck+Up*.105f,out*.102f,side*.095f,Up*.13f,shade(Skin,.5f+rng.roll()));
                if(rng.roll()<.5f)m.box(neck+Up*.216f,out*.108f,side*.101f,Up*.056f,Black);
            }
        }
        for(int tier=0;tier<2;tier++){
            float z=6.38f+tier*4.5f;
            V mid=pt(26,z),pillar=mid+side*1.57f;
            m.rod(pillar,pillar+Up*4.3f,.39f,.3f,Stone,9);
            m.rod(pillar+Up*2.88f,pillar+Up*3.12f,.39f,.48f,Linen,8);
            slab(26,z+.07f,.6f,.17f,Stone);
            slab(26,z+4.38f,.55f,.18f,Linen);
            slab(26,z+4.13f,.49f,.08f,Brass);
            for(int k=0;k<10;k++){
                auto arch=[&](int idx,float r){
                    float t=idx*Tau/20;
                    return mid+Up*2.91f+(side*cosf(t)+Up*sinf(t))*r;
                };
                V a=arch(k,1.18f),b=arch(k+1,1.18f),c=arch(k+1,1.63f),d=arch(k,1.63f);
                m.quad(a,b,c,d,shade(Stone,.89f+rng.roll()*.23f));
                m.quad(a,b,b+out*.86f,a+out*.86f,shade(Stone,.65f));
            }
        }
        if(i%2==0){
            V p=pt(25.5f,15.35f);
            m.rod(p,p+Up*3,.09f,.065f,Leather,7);
            for(int j=0;j<7;j++){
                auto flag=[&](int k,float h){return p+Up*(h-.026f*k)+side*(k*.44f)+out*(.24f*sinf(k*1.38f));};
                m.quad(flag(j,2.96f),flag(j+1,2.96f),flag(j+1,1.71f),flag(j,1.71f),i%4?Wine:Linen);
            }
        }
        if(i%13<9){
            V a=dir(angle-Tau/104),b=dir(angle+Tau/104);
            m.quad(a*26+Up*15.5f,b*26+Up*15.5f,b*15+Up*13,a*15+Up*13,i%2?Wine:Linen);
            m.rod(a*26+Up*15.52f,a*15+Up*13,.045f,.045f,Leather,5);
        }
    }
}
inline void crowd(Mesh& m,const Game& g){
    float cheer=cap(g.cheer);
    for(int i=0;i<244;i++){
        V x=dir(i*2.413f),y=x.right();
        int j=i%8;
        V base=x*(16.8f+j*.94f)+Up*(2.78f+j*.49f);
        for(float s=-1;s<=1;s+=2){
            float q=.15f+cheer*.78f+.19f*sinf(g.time*8+i*s);
            V a=base+y*(s*.12f),b=a+y*(s*.21f)+Up*(q*.61f)-x*.13f;
            m.quad(a-x*.048f,b-x*.04f,b+x*.04f,a+x*.048f,Skin);
            m.quad(a-y*.048f,b-y*.04f,b+y*.04f,a+y*.048f,Skin);
        }
    }
}
inline void shieldMesh(Mesh& m,ShieldPose pose,Tint accent,Tint trim){
    V n=pose.normal,c=pose.centre,side=cross(pose.top,n);
    m.rod(c-n*.09f,c,.39f,.4f,trim,32,side);
    m.rod(c,c+n*.02f,.37f,.36f,accent,32,side);
    m.rod(c+n*.022f,c+n*.11f,.132f,.059f,Brass,20,side);
    for(int j=0;j<12;j++){
        V radial=side*cosf(j*Tau/12)+pose.top*sinf(j*Tau/12);
        V rivet=c+radial*.33f+n*.02f;
        m.rod(rivet,rivet+n*.015f,.017f,.011f,Gold,6,side);
        m.tri(c+n*.023f+radial*.12f,c+n*.023f+radial*.29f,
            c+n*.023f+radial*.119f+cross(radial,n)*.045f,Gold);
    }
}
inline void spearMesh(Mesh& m,V hand,V blade,V side,Tint accent){
    V butt=hand-blade*.49f,tip=hand+blade*(1.03f+SpearExtension);
    V socket=tip-blade*.38f;
    m.rod(butt,hand-blade*.18f,.028f,.022f,Leather);
    m.rod(butt-blade*.09f,butt,0,.036f,Brass);
    m.rod(hand+blade*.18f,socket,.024f,.021f,0x915332);
    m.rod(socket-blade*.21f,socket,.029f,.026f,accent);
    for(int i=0;i<4;i++)m.band(socket-blade*.21f,socket,(i+.5f)/4,.032f,Gold,.012f);
    m.rod(socket,socket+blade*.08f,.037f,.03f,Brass);
    V base=socket+blade*.07f,centre=base+blade*.1f;
    V wide=cross(blade,side).unit()*.076f,ridge=cross(wide,blade).unit()*.024f;
    V edges[]={wide,ridge,wide*(-1),ridge*(-1)};
    for(int i=0;i<4;i++){
        V a=centre+edges[i],b=centre+edges[(i+1)%4];
        m.tri(base,a,b,Iron);
        m.tri(tip,b,a,i%2?Silver:0x92a1ae);
    }
}
inline void gladiator(Mesh& m,const Fighter& f,float time,bool hero,int tier){
    const Stance pose=f.stance(time);
    float run=pose.run,wave=pose.wave,pain=pose.pain,kneel=pose.kneel;
    V x=pose.x,y=pose.y,z=pose.z,origin=pose.origin,hip=pose.hip,neck=pose.neck;
    float strike=pose.strike,draw=pose.draw,recoil=pose.recoil;
    int action=pose.action;
    int zone=f.swing?f.attackZone:f.target;
    bool stab=action==Thrust,overhead=action==Smash,low=action==Trip;
    V spine=neck-hip;
    bool spear=f.weapon==Weapon::Spear;
    Tint accent=hero?Wine:spear?0x493677:0x146575,trim=tier?Gold:Brass;
    Tint metal=hero?0x78503a:0x394958;
    Tint skin=hero?Skin:0x945031;
    if(f.flash>.12f)metal=0xff8555;
    for(float side=-1;side<=1;side+=2){
        V thigh=hip+y*(.127f*side);
        if(f.legLost && side<0){
            m.rod(thigh,thigh-z*.28f+x*.12f,.132f,.087f,skin,12,y);
            m.rod(thigh-z*.28f+x*.12f,thigh-z*.31f+x*.12f,.088f,.07f,0x801423);
            continue;
        }
        V foot=origin+y*(side*.223f)+x*(side*(-.21f+.36f*run*wave))+
           z*(.075f+.16f*run*cap(side*cosf(f.step)));
        foot=mix(foot,origin+y*(side*.18f)-x*.25f+z*.07f,kneel);
        V knee=mix(mix(thigh,foot,.53f)+x*(.153f+.09f*run),origin+y*(side*.18f)+x*.21f+z*.09f,kneel);
        m.rod(thigh,knee,.134f,.085f,skin,12,y);
        m.rod(knee,foot,.097f,.062f,Leather,12,y);
        m.rod(knee,mix(knee,foot,.82f),.104f,.074f,metal,12,y);
        m.band(knee,foot,.06f,.111f,trim);m.band(knee,foot,.78f,.082f,trim);
        m.rod(foot-x*.06f,foot+x*.185f,.081f,.06f,Leather,10,y,.85f);
        m.rod(knee+x*.046f-z*.065f,knee+x*.046f+z*.07f,.08f,.1f,Brass,8,y,.73f);
    }
    m.rod(hip-z*.19f,hip+z*.06f,.304f,.212f,accent,18,y,.8f);
    for(int i=0;i<16;i++){
        float t=i*Tau/16;
        V r=x*cosf(t)+y*sinf(t),v=(y*cosf(t)-x*sinf(t))*.041f;
        V top=hip+r*.219f+z*.05f,bot=hip+r*.321f-z*(.231f+.023f*(i%2));
        m.quad(top+v,top-v,bot-v,bot+v,Leather);
        m.quad(bot+v,bot-v,bot-v+z*.02f,bot+v+z*.02f,trim);
    }
    auto torso=[&](float p,float q,float r,float s,Tint c){
        m.rod(hip+spine*p,hip+spine*q,r,s,c,18,y,.746f);
    };
    torso(.02f,.9f,.205f,.28f,Leather);
    for(int i=0;i<4;i++){
        float r=.215f+i*.012f;
        torso(.17f+i*.105f,.3f+i*.105f,r,r+.012f,metal);
        torso(.17f+i*.105f,.185f+i*.105f,r+.003f,r+.004f,Brass);
    }
    torso(.03f,.17f,.227f,.223f,Black);torso(.08f,.12f,.229f,.229f,trim);
    torso(.56f,.86f,.263f,.305f,metal);torso(.86f,1,.305f,.143f,metal);
    torso(.91f,.96f,.26f,.21f,trim);
    m.rod(hip+spine*.2f-y*.175f-x*.12f,neck+y*.176f-x*.16f,.034f,.05f,Leather,8);
    m.rod(neck-z*.04f,neck+z*.17f,.106f,.091f,skin,12,y);
    if(!f.headLost){
    V head=neck+z*.19f+x*(.046f+pain*.04f);
    auto helmet=[&](float p,float q,float r,float s,Tint c){
        m.rod(head+z*p,head+z*q,r,s,c,20,y,1.12f);
    };
    helmet(-.133f,.055f,.098f,.144f,Black);helmet(.034f,.13f,.153f,.118f,metal);
    helmet(.13f,.164f,.118f,.042f,trim);helmet(.026f,.052f,.169f,.157f,trim);
    m.box(head+x*.159f-z*.025f,x*.017f,y*.015f,z*.071f,Brass);
    for(float side=-1;side<=1;side+=2){
        V cheek=head+y*(side*.094f)-z*.063f+x*.067f;
        m.box(cheek,x*.079f-y*(side*.04f),y*.021f,z*.078f,metal);
        m.rod(cheek+y*(side*.022f),cheek+y*(side*.041f),.025f,.019f,Gold,8);
    }
    for(int i=0;i<19;i++){
        float t=-.48f+i*.13f;
        V r=z*cosf(t)-x*sinf(t);
        m.rod(head+r*.141f,head+r*(.317f+.02f*sinf(i*3.f)) - x*.056f,.021f,.035f,
              shade(accent,.8f+.47f*fabsf(sinf(i*4.f))),5,y);
    }
    }
    for(float s=-1;s<=1;s+=2){
        V shoulder=neck+y*(s*.309f)-z*.079f;
        m.rod(shoulder-z*.083f,shoulder+z*.031f,.15f,.14f,metal,12,y);
        m.rod(shoulder+z*.031f,shoulder+z*.105f,.14f,.062f,trim,12,y);
        if(s<0 && f.severed){
            m.rod(shoulder-z*.09f,pose.armWound(),.103f,.074f,0x721421,10);
            continue;
        }
        float guard=f.block?.29f:0;
        float high=zone==Head?.35f:zone==Leg?-.45f:-.07f;
        V hand=s<0?pose.shieldHand:shoulder+x*(.35f+guard)+y*.11f-z*(.32f-guard+.044f*wave*run);
        V blade=spear?x*.8f+z*.6f:x*.61f+z*.79f;
        if(s>0 && action!=Bash){
            // Draw a thrust to the ribs, lift a smash overhead, or open out for a sweep.
            V ready=stab?x*.13f-z*.18f:overhead?z*.59f-x*.11f:
                y*.43f-x*.22f+z*(low?-.34f:.18f);
            V aim=stab?x:overhead?z-x*.65f:y+z*(low?-.22f:.46f)-x*.47f;
            hand=mix(hand,shoulder+ready,draw);
            hand=mix(hand,shoulder+x*.684f-y*(stab?.15f:.39f)+z*high,strike);
            hand=hand+y*(recoil*.35f)+z*(recoil*.42f)-x*(recoil*.32f);
            blade=mix(mix(blade,aim,draw),x+z*(spear?high*.55f:high)-y*(stab?0:.39f),strike).unit();
        }
        V elbow=mix(shoulder,hand,.52f)+(y*s*.13f-x*.1f-z*.24f)*(1-.8f*strike);
        m.rod(shoulder,elbow,.106f,.083f,skin,12);
        m.rod(elbow,hand,.089f,.055f,metal,12);
        m.band(elbow,hand,.13f,.09f,trim);m.band(elbow,hand,.88f,.066f,trim);
        m.rod(hand-z*.06f,hand+z*.065f,.061f,.069f,Leather);
        if(s>0){
            m.rod(hand-blade*.18f,hand+blade*.18f,.037f,.032f,Leather);
            m.band(hand-blade*.19f,hand,.13f,.052f,Gold,.055f);
            V start=hand+blade*.13f,tip=start+blade*.9f;
            if(spear){
                spearMesh(m,hand,blade,y,accent);
            }else if(f.weapon==Weapon::Mace){
                m.rod(start,tip,.037f,.032f,Iron);
                m.rod(tip-blade*.195f,tip,.12f,.105f,Brass,7);
                m.band(start,tip,.89f,.133f,Gold,.046f);
            }else{
                V wide=cross(blade,y).unit()*.064f;
                m.rod(start-wide*1.9f,start+wide*1.9f,.038f,.037f,Gold);
                for(float sign=-1;sign<=1;sign+=2){
                    V ridge=y*(sign*.019f);
                    for(float edge=-1;edge<=1;edge+=2){
                        V h=wide*edge;
                        Tint c=edge*sign>0?Silver:0x88949e;
                        m.quad(start+ridge,start+h,start+h*.7f+blade*.69f,start+ridge+blade*.69f,c);
                        m.tri(start+h*.7f+blade*.69f,start+ridge+blade*.69f,tip,c);
                    }
                }
            }
        }
    }
    shieldMesh(m,f.severed?f.dropped.pose():pose.shield,accent,trim);
}
inline void moving(Mesh& m,const Game& g){
    m.size=0;
    gladiator(m,g.a,g.time,true,g.level-1);
    gladiator(m,g.b,g.time,false,g.level%2);
    crowd(m,g);
    for(auto& p:g.dust)if(p.life>0){
        float s=p.size*cap(p.life*6);
        m.tri(p.p-Up*s,p.p+g.a.face.right()*s,p.p+Up*s+p.v*.014f,
              p.type==1?0xa31016:p.type?0xffdb72:0xf3cc8c);
    }
}
struct Camera {
    V eye,look;
    explicit Camera(const Game& g){
        V forward=g.forward(),side=forward.right();
        float pitch=.226f+g.elevation;
        V pivot=g.a.p+Up*1.18f;
        eye=pivot-forward*(3.85f*cosf(pitch))+Up*(3.85f*sinf(pitch))+side*1.14f;
        look=pivot+forward*1.48f-Up*(1.48f*tanf(pitch));
        if(g.focused){
            float close=cap((4-(g.b.p-g.a.p).len())*.4f);
            eye=pivot-forward*(3.7f-close*.76f)+side*(1.25f+close*1.51f)+Up*1.14f;
            look=mix(g.a.p,g.b.p,.45f)+Up*1.1f;
        }
        eye.z+=g.shake*.19f*sinf(g.time*133);
        look.z+=g.shake*.11f*sinf(g.time*97);
    }
};
}
