#pragma once
#include "Duel.h"
#include <stdlib.h>
#include <initializer_list>

namespace Sand {
using Tint=unsigned;
constexpr Tint Gold=0xffbc6c,Brass=0xb67a37,Iron=0x434754,Silver=0xd1e0e3,Black=0x211923,
    Wine=0x991e27,Linen=0xffdfa6,Leather=0x532921,Stone=0xcfad81,Skin=0xbb6742;
inline Tint shade(Tint c,float f){
    return (unsigned(cap((c>>16)*f,0,255))<<16)|(unsigned(cap(((c>>8)&255)*f,0,255))<<8)|unsigned(cap((c&255)*f,0,255));
}
struct Vertex { V p,n; Tint color; float u=-1,v=0; };
// Vertex spans let the host detach the exact last visible pose on a hit.
constexpr int Equipment=ZoneCount;
struct Span {int begin=0,end=0;};
struct Mesh {
    Span spans[2][ZoneCount+1]={};
    Vertex* data=nullptr;
    int size=0,capacity=0;
    Mesh()=default;
    Mesh(const Mesh&)=delete;
    Mesh& operator=(const Mesh&)=delete;
    ~Mesh(){free(data);}
    void put(V p,V n,Tint c,float u=-1,float v=0){
        if(size==capacity){
            capacity=capacity?capacity*2:8192;
            data=static_cast<Vertex*>(realloc(data,sizeof(Vertex)*capacity));
        }
        data[size++]={p,n,c,u,v};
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
// Distant spectators share the row layout and deterministic seated poses.
// Only the cheering arms need to move each frame.
struct Seat {
    V x,y,hip,shoulders,head;
    Tint robe,skin,hair;
    float width,gesture;
    int id;
    Seat(int bay,int row,int spot){
        id=(bay*9+row)*5+spot+2;
        Dice d{unsigned(31147+id*1559)};
        float radius=16.94f+row*.94f;
        float angle=(bay+(spot+(row%2?.19f:-.19f)+.19f*d.roll())*.196f)*Tau/52;
        x=dir(angle);y=x.right();
        float stand=d.roll()>.83f?.29f:0;
        hip=x*(radius+d.roll()*.11f)+Up*(2.41f+row*.49f+stand);
        shoulders=hip+Up*(.477f+.158f*d.roll())-x*(.055f+.17f*d.roll())+y*(d.roll()-.5f)*.18f;
        head=shoulders+Up*(.141f+.023f*d.roll())-x*.043f;
        width=.167f+.051f*d.roll();
        gesture=d.roll();
        const Tint colours[]={0x9e4531,0xbc8f57,0x526165,0x86755c,0xc1a37b,0x62422e,0x704142,0x544444,0x968671,0x443225};
        robe=shade(colours[int(d.roll()*9.999f)],.53f+.58f*d.roll());
        skin=shade(0xbe8058,.48f+.5f*d.roll());
        hair=d.roll()>.91f?0x816754:d.roll()>.68f?0x462a16:0x201715;
    }
    void limb(Mesh& m,V a,V b,float ra,float rb,Tint tint,int n=5,float ratio=1)const{
        V axis=(b-a).unit(),v=cross(axis,y).unit(),u=cross(v,axis);
        V prev=u;
        for(int k=1;k<=n;k++){
            V next=u*cosf(k*Tau/n)+v*(ratio*sinf(k*Tau/n));
            V p=a+prev*ra,q=a+next*ra,r=b+next*rb,s=b+prev*rb;
            m.put(p,prev,tint);m.put(q,next,tint);m.put(r,next,tint);
            m.put(r,next,tint);m.put(s,prev,tint);m.put(p,prev,tint);
            prev=next;
        }
    }
    void sit(Mesh& m)const{
        V mid=mix(hip,shoulders,.88f);
        limb(m,hip-Up*.29f,mid,width*.98f,width,robe,7,.75f);
        limb(m,mid,shoulders+Up*.018f,width,.08f,robe,7,.74f);
        limb(m,shoulders,head,.064f,.067f,skin);
        auto chin=head-Up*.049f;
        limb(m,chin,head+Up*.099f,.075f,.097f,skin,7,1.11f);
        limb(m,head+Up*.081f,head+Up*.141f,.104f,.088f,hair,7,1.11f);
        limb(m,head+Up*.141f,head+Up*.18f,.088f,.004f,hair,7);
        V nose=head-x*.089f+Up*.003f;
        m.tri(nose-y*.031f,nose+y*.031f,nose-x*.034f+Up*.019f,skin);
        if(id%4==1)limb(m,chin-Up*.052f-x*.022f,head+Up*.009f,.044f,.087f,hair,5,1.27f);
        if(id%3){
            V a=shoulders-y*(width*.73f)+Up*.008f-x*.106f;
            V b=hip+y*(width*.86f)-x*.156f;
            m.quad(a,a+y*.095f,b,b-y*.097f,shade(robe,1.45f));
        }
        if(id%8)arms(m,0,0);
    }
    void arms(Mesh& m,float t,float cheer)const{
        for(float s:{-1.f,1.f}){
            float motion=sinf(t*6.5f+.47f*id+1.4f*s);
            float v=cap((gesture-.75f)*4+cheer*.89f+motion*.095f);
            float dissent=cap(-cheer);
            v+=dissent*(.39f+.13f*motion-v);
            V start=shoulders+y*(s*width*.86f)-Up*.054f;
            V elbow=start+y*(s*(.046f+.046f*v))-x*(.097f+.124f*v)+Up*(v*.41f-.282f);
            V end=elbow-x*(.219f-.14f*v)+Up*(.02f+v*.256f+motion*.031f)-y*(s*.077f);
            end=end-x*(dissent*.16f)-Up*(dissent*(.094f+.087f*motion));
            limb(m,start+Up*.046f,elbow,.08f,.057f,robe,4);
            limb(m,elbow,end,.053f,.036f,skin,4);
            limb(m,end,end+(end-elbow)*.31f,.047f,.023f,skin,4);
        }
    }
};
inline bool aisle(int bay,int spot){return bay%5==0&&spot==0;}
inline void stadium(Mesh& m){
    Dice rng;
    m.size=0;
    m.rod({0,0,-.4f},{},25,25,0xd6aa71,100);
    for(int i=0;i<2600;i++){
        V x=dir(rng.roll()*Tau),p=x*(sqrtf(rng.roll())*15.5f);
        float s=.005f+sq(rng.roll())*.017f;
        m.rod(p-Up*.002f,p+Up*(s*.54f),s,s*.41f,shade(Stone,.7f+rng.roll()*.45f),5,x,.61f);
    }
    for(int i=0;i<52;i++){
        float angle=i*Tau/52;
        V out=dir(angle),side=out.right();
        auto pt=[&](float r,float z,float y=0){return out*r+side*y+Up*z;};
        auto slab=[&](float r,float z,float half,float h,Tint c){
            m.box(pt(r,z),out*half,side*(r*.062f),Up*h,c);
        };
        slab(16,1.18f,.4f,1.21f,shade(Stone,.72f+.15f*rng.roll()));
        for(int course=0;course<5;course++){
            for(int block=0;block<2;block++){
                V centre=pt(15.61f,.57f+.365f*course,(block-.5f)*.94f);
                m.box(centre,out*.065f,side*.461f,Up*.175f,shade(Stone,.77f+.17f*rng.roll()));
            }
        }
        if(i%4==1){
            for(int bar=-4;bar<=4;bar++){
                V gate=pt(15.49f,1.12f,bar*.195f);
                m.box(gate,out*.081f,side*.091f,Up*1.11f,shade(Leather,.6f+rng.roll()*.45f));
            }
            for(int bar=0;bar<3;bar++){
                V hinge=pt(15.383f,.27f+.81f*bar);
                m.box(hinge,out*.03f,side*.88f,Up*.057f,Iron);
                for(int stud=-3;stud<=3;stud++){
                    V centre=hinge+side*(stud*.226f);
                    m.rod(centre,centre-out*.058f,.035f,.021f,Brass,6,side);
                }
            }
        }
        slab(15.6f,.21f,.17f,.21f,Brass);
        slab(15.7f,2.39f,.24f,.09f,Linen);
        slab(15.65f,2.19f,.21f,.055f,Brass);
        if(i%2==0){
            V p=pt(15.47f,2.45f);
            m.box(p-Up*.58f,out*.04f,side*.56f,Up*.58f,Wine);
            m.tri(p-side*.56f-Up*1.16f,p-Up*1.65f,p+side*.56f-Up*1.16f,Wine);
            p=p-out*.05f-Up*.68f;
            m.quad(p+Up*.49f,p-side*.29f,p-Up*.49f,p+side*.29f,Gold);
            p=p-out*.008f;
            m.quad(p+Up*.38f,p-side*.19f,p-Up*.37f,p+side*.19f,Wine);
            m.rod(p,p-out*.035f,.108f,.077f,Gold,12,side);
            for(float sign:{-1.f,1.f}){
                V edge=p+side*(.51f*sign);
                m.box(edge+Up*.10f,out*.009f,side*.013f,Up*.57f,Gold);
                for(int leaf=0;leaf<6;leaf++){
                    float h=leaf*.119f-.39f;
                    V base=p+Up*h+side*(sign*(.355f-.11f*h*h));
                    m.tri(base,base+Up*.15f+side*(.11f*sign),base+Up*.104f,Gold);
                }
            }
        }
        for(int j=0;j<9;j++){
            float r=16.9f+j*.94f,z=2.1f+j*.49f;
            slab(r,z-.28f,.53f,.28f,shade(Stone,.68f+.16f*rng.roll()));
            for(int k=-2;k<=2;k++){
                if(!aisle(i,k))Seat(i,j,k).sit(m);
            }
        }
        for(int tier=0;tier<2;tier++){
            float z=6.38f+tier*4.5f;
            V mid=pt(26,z),pillar=mid+side*1.57f;
            m.rod(pillar,pillar+Up*4.3f,.39f,.3f,Stone,14);
            for(int flute=0;flute<7;flute++){
                V radial=dir(angle+Tau*(.25f+flute/12.f));
                m.rod(pillar+radial*.358f+Up*.21f,pillar+radial*.307f+Up*2.86f,.054f,.046f,Linen,6);
            }
            m.rod(pillar,pillar+Up*.36f,.54f,.42f,Linen,12);
            m.rod(pillar+Up*2.78f,pillar+Up*2.87f,.37f,.4f,Brass,12);
            m.rod(pillar+Up*2.88f,pillar+Up*3.12f,.39f,.48f,Linen,8);
            slab(26,z+.07f,.6f,.17f,Stone);
            slab(26,z+4.38f,.55f,.18f,Linen);
            slab(26,z+4.13f,.49f,.08f,Brass);
            // Recessed gallery behind the colonnade with a load-bearing
            // springer, keystone and dressed limestone cornice.
            slab(27.9f,z+.085f,1.61f,.154f,Stone);
            slab(27.4f,z+4.39f,1.42f,.19f,shade(Stone,.83f));
            slab(25.96f,z+4.04f,.51f,.052f,Stone);
            m.box(pt(26.35f,z+2.f,1.56f),out*.49f,side*.34f,Up*1.81f,shade(Stone,.79f));
            m.box(pt(25.65f,z+4.05f),out*.337f,side*.15f,Up*.29f,Linen);
            for(int dentil=-4;dentil<=4;dentil++){
                V stone=pt(25.51f,z+4.24f,.334f*dentil);
                m.box(stone,out*.134f,side*.098f,Up*.12f,shade(Stone,.88f));
            }
            if(i%4==1){
                float half=1.21f;
                for(int n=0;n<20;n++){
                    auto hem=[&](int u,float h){
                        float t=u/20.f;
                        return pt(25.91f+.086f*cosf(t*Tau*5),z+3.95f-h-.65f*sinf(t*Tau*.5f),
                                  half*(t*2.f-1));
                    };
                    m.quad(hem(n,0),hem(n+1,0),hem(n+1,.79f),hem(n,.79f),Wine);
                    m.quad(hem(n,.79f),hem(n+1,.79f),hem(n+1,.84f),hem(n,.84f),Brass);
                    V drop=hem(n,.84f);
                    m.rod(drop,drop-Up*.135f,.015f,.009f,Brass,5,side);
                }
            }
            for(int k=0;k<10;k++){
                auto arch=[&](int idx,float r){
                    float t=idx*Tau/20;
                    return mid+Up*2.91f+(side*cosf(t)+Up*sinf(t))*r;
                };
                V a=arch(k,1.18f),b=arch(k+1,1.18f),c=arch(k+1,1.63f),d=arch(k,1.63f);
                m.quad(a,b,c,d,shade(Stone,.82f+rng.roll()*.24f));
                V e=arch(k,1.29f)-out*.08f,h=arch(k+1,1.29f)-out*.08f;
                m.quad(a-out*.08f,b-out*.08f,h,e,Linen);
                m.quad(e,h,h+out*.09f,e+out*.09f,Brass);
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
            auto sail=[&](float u,float t){
                float h=15.5f-2.5f*t-.42f*sinf(t*Tau*.5f)-.19f*sinf(u*Tau*.5f);
                return mix(a,b,u)*(26-11*t)+Up*h;
            };
            for(int k=0;k<12;k++){
                float u=k/12.f,v=(k+1)/12.f;
                for(int n=0;n<5;n++){
                    float s=n/5.f,e=(n+1)/5.f;
                    m.quad(sail(s,u),sail(e,u),sail(e,v),sail(s,v),i%2?Wine:Linen);
                }
                m.rod(sail(0,u),sail(0,v),.026f,.026f,Leather,5,side);
            }
            V corner=sail(0,1);
            m.rod(corner,corner-Up*.46f,.042f,.076f,Brass,7,side);
            m.rod(corner,sail(1,1),.024f,.024f,Leather,6);
            m.rod(corner,pt(25.7f,17.35f),.022f,.022f,Leather,5);
            m.rod(pt(25.7f,15.15f),pt(25.7f,17.5f),.076f,.06f,Leather,7);
            m.rod(pt(25.7f,17.48f),pt(25.7f,17.75f),.105f,.012f,Brass,8);
        }
    }
}
inline void crowd(Mesh& m,const Game& g){
    for(int i=0;i<52*9*5;i+=8){
        int bay=i/45,spot=i%5-2;
        if(aisle(bay,spot))continue;
        int row=(i/5)%9;
        float delay=.09f+.022f*row+.13f*(1.f-cosf(bay*Tau/52-g.yaw));
        float pulse=cap((g.reactionAge-delay)*5.f);
        float mood=cap(g.cheer)*pulse*g.approval;
        Seat(bay,row,spot).arms(m,g.time,mood);
    }
}
// Victory flowers fly over the parapet in waves. Petals fold as the flowers
// tumble. Evaluate by elapsed game time to freeze on pause.
inline void tributes(Mesh& m,const Game& g){
    if(g.phase!=Reward&&g.phase!=Champion)return;
    Dice dice{unsigned(g.level*167+3517)};
    int count=g.phase==Champion?88:38;
    for(int i=0;i<count;i++){
        V outward=dir(Tau*(i+dice.roll())/count),across=outward.right();
        float delay=.035f+dice.roll()*.89f;
        float speed=9.4f+3.6f*dice.roll(),lift=3.11f+dice.roll()*2.5f;
        float t=fmaxf(0,g.wait-delay);
        float land=(lift+sqrtf(lift*lift+2*9.81f*2.96f))/9.81f;
        t=fminf(t,land);
        V at=outward*(16.2f-t*speed)+across*(t*(dice.roll()-.5f)*3.f);
        at.z=3.f+t*(lift-4.905f*t);
        float spin=t*9+i*7;
        float rest=cap((land-t)*12);
        V along=(outward*cosf(spin)+across*sinf(spin))*.151f;
        along.z=.14f*rest*cosf(spin*.71f);
        V base=at-along;
        base.z=fmaxf(base.z,.014f);
        m.rod(base,at,.0045f,.006f,0x385430,4,Up);
        V wing=cross(along,Up).unit()*.046f;
        for(float sign:{1.f,-1.f})m.tri(base+along*.21f,base+along*.59f,base+along*.73f+wing*sign,0x698345);
        Tint tint=i%5==0?0xffd483:i%3?0xc81a35:0xf9c5b2;
        for(int j=0;j<7;j++){
            float a=j*Tau/7+spin;
            V axis=dir(a),bend=axis.right()*.027f;
            V tip=at+axis*.068f+Up*(.015f+.033f*rest*sinf(a+spin));
            V mid=mix(at,tip,.65f);
            m.quad(at,mid+bend,tip,mid-bend,shade(tint,.72f+j*.065f));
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
    auto& parts=m.spans[hero?0:1];
    for(auto& part:parts)part={};
    const Stance pose=f.stance(time);
    float run=pose.run,wave=pose.wave,pain=pose.pain,kneel=pose.kneel;
    V x=pose.x,y=pose.y,z=pose.z,origin=pose.origin,hip=pose.hip,neck=pose.neck;
    WeaponPose weapon=weaponPose(f,pose);
    V spine=neck-hip;
    bool spear=f.weapon==Weapon::Spear;
    Tint accent=hero?Wine:spear?0x493677:0x146575,trim=tier?Gold:Brass;
    bool champion=f.rank==CrownStage;
    if(champion)accent=0x15192a;
    if(f.rank==4)accent=0x28634b;
    if(f.rank==5)accent=0x47272d;
    Tint metal=hero?(f.cuirass?Iron:0x78503a):champion?Brass:0x394958;
    if(champion || f.crest || f.cuirass)trim=Gold;
    Tint skin=hero?Skin:0x945031;
    if(f.flash>.12f)metal=0xff8555;
    for(float side=-1;side<=1;side+=2){
        V thigh=hip+y*(.127f*side);
        if(side<0?f.legLost:f.rightLegLost){
            m.rod(thigh,thigh-z*.28f+x*.12f,.132f,.087f,skin,12,y);
            m.rod(thigh-z*.28f+x*.12f,thigh-z*.31f+x*.12f,.088f,.07f,0x801423);
            continue;
        }
        V foot=origin+y*(side*.223f)+x*(side*(-.21f+.36f*run*wave))+
           z*(.075f+.16f*run*cap(side*cosf(f.step)));
        foot=mix(foot,origin+y*(side*.18f)-x*.25f+z*.07f,kneel);
        V knee=mix(mix(thigh,foot,.53f)+x*(.153f+.09f*run),origin+y*(side*.18f)+x*.21f+z*.09f,kneel);
        m.rod(thigh,mix(thigh,knee,.54f),.134f,.108f,skin,12,y);
        Span& shin=parts[side<0?Leg:RearLeg];
        shin.begin=m.size;
        m.rod(mix(thigh,knee,.54f),knee,.108f,.085f,skin,12,y);
        m.rod(knee,foot,.097f,.062f,Leather,12,y);
        m.rod(knee,mix(knee,foot,.82f),.104f,.074f,metal,12,y);
        m.band(knee,foot,.06f,.111f,trim);m.band(knee,foot,.78f,.082f,trim);
        m.rod(foot-x*.072f,foot+x*.192f,.078f,.083f,Leather,12,y,.77f);
        m.rod(foot+x*.192f,foot+x*.237f,.083f,.052f,Leather,12,y,.72f);
        m.box(foot+x*.067f-z*.054f,x*.153f,y*.077f,z*.017f,Black);
        for(int strap=0;strap<3;strap++){
            V band=foot+x*(.06f+strap*.048f);
            m.rod(band-x*.01f,band+x*.01f,.086f,.086f,strap==1?Brass:Black,12,y,.78f);
        }
        m.rod(knee+x*.046f-z*.065f,knee+x*.046f+z*.07f,.08f,.1f,Brass,8,y,.73f);
        shin.end=m.size;
    }
    m.rod(hip-z*.19f,hip+z*.06f,.304f,.212f,accent,18,y,.8f);
    for(int i=0;i<16;i++){
        float t=i*Tau/16;
        V r=x*cosf(t)+y*sinf(t),v=(y*cosf(t)-x*sinf(t))*.041f;
        V top=hip+r*.232f+z*.05f,bot=hip+r*(.329f+.023f*run*fabsf(wave))-z*(.231f+.023f*(i%2));
        m.rod(top+r*.008f,top+r*.018f,.012f,.011f,Gold,7,z);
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
    // The dorsal and chest inlays follow the cuirass profile.
    for(float sign:{-1.f,1.f}){
        V front=x*sign, medallion=hip+spine*.736f+front*.218f;
        m.rod(medallion,medallion+front*.022f,.079f,.068f,trim,16,y);
        m.rod(medallion+front*.023f,medallion+front*.036f,.048f,.035f,accent,10,y);
        for(float side:{-1.f,1.f}){
            for(int j=0;j<4;j++){
                V base=medallion+y*(side*.054f)+z*(j*.021f-.055f)+front*.006f;
                V tip=base+y*(side*(.105f+j*.017f))+z*(.038f+j*.022f)-front*(.027f+j*.012f);
                m.tri(base,tip,base+z*.02f,trim);
            }
        }
        for(int j=0;j<8;j++){
            float a=j*Tau/8;
            V stud=medallion+front*.024f+(y*cosf(a)+z*sinf(a))*.057f;
            m.rod(stud,stud+front*.006f,.006f,.004f,Gold,5,y);
        }
    }
    for(int j=0;j<20;j++){
        float a=Tau*j/20;
        V radial=x*(.76f*cosf(a))+y*sinf(a),buckle=hip+spine*.1f+radial*.234f;
        m.rod(buckle,buckle+radial*.012f,.014f,.012f,Gold,6,z);
    }
    if(f.cuirass || champion)for(int j=0;j<4;j++)torso(.27f+j*.10f,.285f+j*.10f,.238f+j*.013f,.24f+j*.013f,Gold);
    // Pleated mantle hanging from the shoulder pins.
    for(int i=0;i<18;i++){
        auto cloth=[&](int n,float u){
            float a=n/9.f-1;
            float ripple=.021f*sinf(4.6f*n+time*2+u*2);
            return neck-y*(a*(.256f+.07f*u))-z*(.061f+u*(.78f-.09f*a*a))
                -x*(.205f+u*(.225f+.13f*run)+ripple+.052f*u*sinf(time*4+a));
        };
        for(int k=0;k<9;k++){
            float u=k/9.f,v=(k+1)/9.f;
            m.quad(cloth(i,u),cloth(i+1,u),cloth(i+1,v),cloth(i,v),
                (i==0||i==17||k==7)?trim:shade(accent,.68f+.21f*sinf(i*2.f)));
        }
    }
    m.rod(neck-z*.04f,neck+z*.17f,.106f,.091f,skin,12,y);
    if(!f.headLost){
    parts[Head].begin=m.size;
    V head=neck+z*.19f+x*(.046f+pain*.04f);
    auto helmet=[&](float p,float q,float r,float s,Tint c){
        m.rod(head+z*p,head+z*q,r,s,c,20,y,1.12f);
    };
    helmet(-.133f,.055f,.098f,.144f,Black);helmet(.034f,.13f,.153f,.118f,metal);
    helmet(.13f,.164f,.118f,.042f,trim);helmet(.026f,.052f,.169f,.157f,trim);
    helmet(-.136f,-.119f,.107f,.121f,trim);
    helmet(.086f,.095f,.138f,.135f,trim);
    for(int i=0;i<12;i++){
        float a=Tau*i/12;
        V radial=x*(1.12f*cosf(a))+y*sinf(a),stud=head+radial*.153f+z*.041f;
        m.rod(stud,stud+radial*.019f,.009f,.007f,Gold,6,z);
    }
    for(float sign:{-1.f,1.f}){
        V brow=head+x*.143f+y*(.016f*sign);
        m.rod(brow,brow+y*(.082f*sign)+z*.017f-x*.03f,.009f,.011f,trim,7,z);
        for(int vent=0;vent<4;vent++){
            V base=brow+y*(sign*(.018f+vent*.017f))-z*.111f-x*(vent*.007f);
            m.rod(base,base+z*(.029f+vent*.007f),.005f,.006f,Black,6);
        }
        if(f.helm || champion){
            for(int j=0;j<7;j++){
                float t=.3f*j-.9f;
                V a=head+x*(.157f*sinf(t))+y*(sign*.166f*cosf(t))+z*.064f;
                m.rod(a,a+z*.075f-x*.041f,.009f,.027f,Gold,6,y,.45f);
            }
        }
    }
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
    parts[Head].end=m.size;
    }
    for(float s=-1;s<=1;s+=2){
        V shoulder=neck+y*(s*.309f)-z*.079f;
        m.rod(shoulder-z*.083f,shoulder+z*.031f,.15f,.14f,metal,12,y);
        m.rod(shoulder+z*.031f,shoulder+z*.105f,.14f,.062f,trim,16,y);
        for(int plate=0;plate<2;plate++){
            V rim=shoulder-z*(.026f+plate*.061f);
            m.rod(rim,rim+z*.042f,.159f,.145f,metal,16,y);
            m.rod(rim-z*.013f,rim,.161f,.16f,trim,16,y);
        }
        if(s<0?f.severed:f.disarmed){
            m.rod(shoulder-z*.09f,pose.armWound(s),.103f,.074f,0x721421,10);
            continue;
        }
        V hand=s<0?pose.shieldHand:weapon.hand;
        V blade=weapon.blade;
        V elbow=mix(shoulder,hand,.52f)+(y*s*.13f-x*.1f-z*.24f)*(1-.8f*pose.strike);
        m.rod(shoulder,mix(shoulder,elbow,.36f),.106f,.106f,skin,12);
        Span& arm=parts[s<0?Arm:SwordArm];
        arm.begin=m.size;
        m.rod(mix(shoulder,elbow,.36f),mix(shoulder,elbow,.68f),.106f,.109f,skin,12);
        m.rod(mix(shoulder,elbow,.68f),elbow,.109f,.076f,skin,12);
        m.band(shoulder,elbow,.4f,.109f,Leather,.037f);
        m.band(shoulder,elbow,.43f,.111f,trim,.009f);
        m.rod(elbow,hand,.089f,.055f,metal,12);
        m.band(elbow,hand,.13f,.09f,trim);m.band(elbow,hand,.88f,.066f,trim);
        m.rod(hand-z*.06f,hand+z*.065f,.061f,.069f,Leather);
        for(int i=0;i<4;i++){
            V knuckle=hand+z*(i*.028f-.042f)+x*.038f;
            m.rod(knuckle-y*.038f,knuckle+y*.038f,.022f,.019f,Leather,7,x);
        }
        arm.end=m.size;
        if(s>0){
            parts[Equipment].begin=m.size;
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
                V wide=cross(blade,y).unit()*(f.bladeRank?.074f:.061f);
                if(f.bladeRank)for(int mark=0;mark<f.bladeRank && mark<6;mark++){
                    V rune=start+blade*(.12f+mark*.059f);
                    m.rod(rune-y*.022f,rune+y*.022f,.013f,.013f,Gold,4,blade);
                }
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
    if(!f.disarmed)parts[Equipment].end=m.size;
    shieldMesh(m,f.severed?f.dropped.pose():pose.shield,accent,trim);
}
inline void atmosphere(Mesh& m,const Game& g,bool append=false){
    if(!append)m.size=0;
    crowd(m,g);
    tributes(m,g);
    // Floor marks use a fixed pool and remain where a moving foot or drop landed.
    for(const auto& mark:g.track){
        if(!mark.size){
            for(int i=0;i<30;i++)m.put({},Up,0);
            continue;
        }
        V x=mark.direction,y=x.right();
        float fade=cap(((mark.side?8.f:23.f)-mark.age)*.9f);
        float r=mark.size*fade;
        V center=mark.position+(mark.side?x*(.071f):V{});
        auto edge=[&](int j){
            float t=Tau*j/10;
            float radial=mark.side?.94f:1+.33f*sinf(5*t+center.x*27)+.26f*cosf(3*t);
            float half=mark.side?.414f+.066f*cosf(t):.71f;
            return center+(x*cosf(t)+y*(half*sinf(t)))*r*radial;
        };
        Tint c=mark.side?0x9d825c:shade(0x6e1915,.59f+.41f*cap(1.f-mark.age*.21f));
        for(int j=0;j<10;++j)m.tri(center,edge(j),edge(j+1),shade(c,.94f+.12f*sinf(j*2.2f)));
    }
    // Reserve a fixed triangle per particle. Keep the GPU buffers and indices
    // stable as individual sparks expire.
    for(auto& p:g.dust){
        if(p.life<=0){
            for(int i=0;i<3;i++)m.put({},Up,0);
            continue;
        }
        float s=p.size*cap(p.life*6);
        m.tri(p.p-Up*s,p.p+g.a.face.right()*s,p.p+Up*s+p.v*.014f,
              p.type==1?0xa31016:p.type?0xffdb72:0xf3cc8c);
    }
}
inline void moving(Mesh& m,const Game& g){
    m.size=0;
    gladiator(m,g.a,g.time,true,g.level-1);
    gladiator(m,g.b,g.time,false,g.level%2);
    atmosphere(m,g,true);
}
struct Camera {
    V eye,look;
    explicit Camera(const Game& g){
        V forward=g.forward(),side=forward.right();
        float pitch=.144f+g.elevation;
        V pivot=g.a.p+Up*1.18f;
        eye=pivot-forward*(3.19f*cosf(pitch))+Up*(3.19f*sinf(pitch))+side*.9f;
        look=pivot+forward*1.48f-Up*(1.48f*tanf(pitch));
        if(g.focused){
            float close=cap((4-(g.b.p-g.a.p).len())*.4f);
            eye=pivot-forward*(3.2f-close*1.19f)+side*(1.25f+close*1.24f)+Up*.52f;
            look=mix(g.a.p,g.b.p,.45f)+Up*1.1f;
        }
    }
};
// The aim target responds before the shoulder catches up. Keep acceleration
// independent of input sampling and never put the lens through the character.
struct ShoulderRig {
    V boom,focus;
    float lens=2.12f,bank=0;
    bool fresh=true;
    void frame(Camera& cam,const Game& g,float dt,bool steady){
        const Fighter& a=g.a;
        const V forward=g.forward(),side=forward.right(),pivot=a.p+Up*1.18f;
        float near=cap((6.4f-(a.p-g.b.p).len())*.22f);
        float pace=cap(a.speed/6.4f);
        float run=pace*(1.f-near*.68f);
        V eye=cam.eye+forward*(run*.51f)+side*(.19f*near)+Up*(run*.24f);
        V target=cam.look+forward*(run*.83f)+Up*(run*.17f);
        float zoom=2.12f-.36f*run+.17f*a.charging;
        bool snap=fresh||steady||(eye-boom).len()>9.f;
        auto ease=[&](float speed){return snap?1.f:1.f-expf(-speed*dt);};
        boom=mix(boom,eye,ease(g.focused?10.f:19.f));
        focus=mix(focus,target,ease(g.focused?13.f:30.f));
        lens+=(zoom-lens)*ease(6);
        bank+=(cap(dot(a.velocity,side)/6.4f,-1,1)*1.65f-bank)*ease(5);
        V arm=boom-pivot;
        if(arm.x*arm.x+arm.y*arm.y<4.f || dot(arm,forward)>0){
            boom=eye;
            focus=target;
        }
        boom.z=fmaxf(.46f,boom.z);
        fresh=false;
        float bounce=steady?0:pace*(a.dodge?0:1);
        float sway=sinf(a.step)*bounce,bob=cosf(a.step*2)*bounce;
        cam.eye=boom+side*(.027f*sway)+Up*(.019f*bob+g.shake*.19f*sinf(g.time*133));
        cam.look=focus+side*(.015f*sway)+Up*(.011f*bob+g.shake*.11f*sinf(g.time*97));
    }
};
}
