#include "StoryEpilogue.h"
#include "FacePerformance.h"
#include "CourtPerformance.h"
#include "RoyalCloth.h"
#include "ArmorerRoom.h"

// Absolute film time, metres, +Z up. Neither scrubbing nor an extra draw
// at the same time may advance a constraint, a blink or a grain of ash.
namespace Sand::SupperAct {
using Film=StoryEpilogue;
constexpr V Seat{.754f,0,0};
inline V stage(V p){return Seat+V{-p.x,-p.y,p.z};}
inline V actor(V p){return {Seat.x-p.x,-p.y,p.z};}
struct Pose {
    float lift,swallow,heed,belch,breath,belly,blink,jaw,lean,nod,glance,food;
};
inline Pose at(const Film& f){
    auto ramp=[&](float t,float d){return f.phase(t,d);};
    auto accent=[&](float t,float attack,float release){
        return ramp(t,attack)-ramp(t+attack,release);
    };
    const float t=float(f.time);
    const float lift=ramp(9.65f,1.16f)-ramp(11.15f,1.07f);
    const float swallow=accent(11.13f,.18f,.34f),heed=ramp(13.15f,.53f)-ramp(16.98f,.43f);
    const float belch=accent(float(Film::Belch)-.08f,.23f,.57f);
    const float breath=.17f*sinf(2.95f*t)+.74f*accent(18.05f,.55f,1.21f);
    const float belly=heed*(.55f+.27f*sinf(t*11.5f)+.18f*sinf(t*17.1f));
    const float blink=accent(8.77f,.07f,.115f)+accent(11.19f,.065f,.14f)+
        accent(13.35f,.075f,.13f)+accent(15.92f,.06f,.14f)+accent(17.52f,.061f,.2f);
    const float jaw=.032f+.32f*(ramp(10.45f,.32f)-ramp(10.98f,.22f))+
        .72f*belch+.057f*breath;
    return {lift,swallow,heed,belch,breath,belly,blink,jaw,
        .16f-.065f*lift+.089f*heed-.21f*belch-.036f*breath,
        .37f-.255f*lift-.13f*swallow+.2f*heed-.60f*belch-.051f*breath,
        .08f*lift-.16f*heed+.065f*accent(14.02f,.45f,.56f),
        ramp(9.57f,.16f)-ramp(10.88f,.22f)};
}

// Two links keep their measured lengths. Any unreachable socket leaves
// an explicit residual. The utensil always follows the actual hand.
struct Chain {V mid,end;};
inline Chain solve(V root,float a,float b,V goal,V pole){
    V d=goal-root;
    V u=d.len()>.0001f?d.unit():Film::X;
    const float r=cap(d.len(),fabsf(a-b)+.001f,a+b-.001f);
    const float x=(r*r+a*a-b*b)*.5f/r;
    V v=pole-u*dot(pole,u);
    if(v.len()<.001f)v=cross(u,fabsf(u.z)<.9f?Up:Film::Y);
    return {root+u*x+v.unit()*sqrtf(fmaxf(.0f,a*a-x*x)),root+u*r};
}
struct Spoon {
    V edge,flat,axis,grip;
    V wrist()const{
        // ClaspR closes across local X, as on the signet. Point -Z
        // down the forearm and keep the thumb above the handle.
        return grip-palm();
    }
    V handZ()const{
        V z={.88f,.12f,.42f};
        return (z-axis*dot(axis,z)).unit();
    }
    V palm()const{
        const V p=CourtAct::palm(false),z=handZ();
        return axis*p.x+cross(z,axis)*p.y+z*p.z;
    }
};
inline Spoon spoon(const Film& f,const Pose& p,V lip){
    const float u=p.lift;
    const float dip=f.phase(9.07f,.49f),park=f.phase(11.80f,.54f);
    const V base{.108f+.035f*(1-dip),-.035f,.531f+.073f*(1-dip)+.051f*park};
    V edge=mix(base,lip,u)+Up*(.105f*sinf(Tau*.5f*u));
    const V axis=mix({.665f,-.52f,.54f},{-.63f,-.76f,-.135f},u).unit();
    const V flat=V{axis.x,axis.y,-.078f*u}.unit();
    return {edge,flat,axis,edge+flat*.071f+axis*.169f};
}
inline void utensil(Mesh& m,Spoon s,float food,V actual){
    const V center=s.edge+s.flat*.036f+(actual-s.grip);
    const V side=s.flat.right().unit(),normal=cross(s.flat,side);
    const auto rim=[&](int i,float scale,float depth){
        const float a=Tau*i/24;
        return center+(s.flat*(.036f*cosf(a))+side*(.025f*sinf(a)))*scale+normal*depth;
    };
    for(int i=0;i<24;++i){
        const V a=rim(i,1,0),b=rim(i+1,1,0);
        const V c=rim(i,.72f,-.0085f),d=rim(i+1,.72f,-.0085f);
        Gatework::quad(m,a,b,d,c,0x997049);
        Gatework::tri(m,c,d,center-normal*.014f,0x835639);
        Gatework::tri(m,b,a,center-normal*.018f,0x543621);
        // A spent spoon shows the inside of the bowl.
        const float radius=.35f+.53f*food,level=-.017f+.015f*food;
        Gatework::tri(m,rim(i,radius,level),rim(i+1,radius,level),
              center+normal*(.006f*food+level),0xe4b87c);
    }
    const V neck=actual-s.axis*.169f;
    Gatework::post(m,neck-s.axis*.005f,actual+s.axis*.051f,.005f,.009f,0x835439,12);
    for(float x:{.039f,.047f})Gatework::post(m,actual+s.axis*x,actual+s.axis*(x+.003f),.0095f,.0095f,Brass,12);
}
inline Film::Camera frame(const Film& f,const Game& g,V head){
    const V chest=mix(head,V{.63f,0,.51f},.49f);
    switch(f.shot()){
        case Film::Supper:return {{-.92f,-1.67f,1.16f},mix(chest,Film::Bowl,.24f)+Up*.062f,54};
        case Film::Plea:return {{-.55f,-1.57f,1.14f},chest+Up*.045f,53};
        case Film::Release:{
            auto c=f.camera(g);
            const float u=f.phase(18.31f,2.94f);
            c.aim=mix(chest+Up*.045f,V{.56f,0,2.90f},u);
            return c;
        }
        default:return f.camera(g);
    }
}
inline float fov(float lens,float aspect){
    return 720.f/Tau*atanf(tanf(lens*Tau/720.f)*cap(aspect*9/16,1,2));
}

// Hand-local bronze ewer. The pivot goes through the grip, 20 cm
// from the body of the vessel. The signet pose maps hand +X to up.
inline void ewer(Mesh& m){
    constexpr V x{1,0,0},y{0,1,0},z{0,0,1};
    struct Profile {float height,radius;Tint tone;};
    constexpr Profile rows[]={{-.155f,.053f,0x68412d},{-.145f,.085f,Brass},
        {-.129f,.086f,0x805137},{-.103f,.114f,0x88543b},{-.055f,.134f,0x925c40},
        {0,.142f,0x935e43},{.038f,.138f,0x935e43},{.078f,.122f,0x845238},
        {.110f,.095f,0x845238},{.137f,.072f,Brass},{.153f,.067f,0x7d5033},
        {.192f,.064f,0x805137},{.208f,.070f,Brass},{.221f,.078f,Brass},
        {.225f,.073f,Gold},{.224f,.061f,0x633819},{.193f,.055f,0x462d22},
        {.136f,.057f,Black}};
    const V center=y*(-.20f);
    for(int k=0;k<17;++k)for(int i=0;i<44;i++){
        auto vertex=[&](int row,int index){
            const float a=Tau*index/44;
            const V radial=y*cosf(a)+z*sinf(a);
            const auto& p=rows[row];
            const auto& lo=rows[row?row-1:row];
            const auto& hi=rows[row<17?row+1:row];
            m.put(center+x*p.height+radial*p.radius,
                (radial*(hi.height-lo.height)-x*(hi.radius-lo.radius)).unit(),rows[k].tone);
        };
        vertex(k,i);vertex(k,i+1);vertex(k+1,i);
        vertex(k+1,i);vertex(k,i+1);vertex(k+1,i+1);
    }
    Gatework::post(m,center-x*.156f,center-x*.153f,.053f,.053f,Iron,40);
    Gatework::post(m,center+x*.133f,center+x*.136f,.061f,.061f,Black,40);
    for(float sign:{-1.f,1.f}){
        V prev{};
        for(int k=0;k<=12;k++){
            float a=Tau*k/48;
            V p=x*(sign*(.056f+.042f*sinf(a)))-y*(.108f*(1-cosf(a)));
            if(k)Gatework::post(m,prev,p,.011f,.011f,Brass,10);
            prev=p;
        }
    }
    // Inlaid laurel sprigs sit on the real surface of the urn, not on
    // the palm. Keep the dark centre band and the bronze rims distinct.
    for(float sign:{-1.f,1.f}){
        Gatework::hoop(m,center+x*(.026f*sign),y,z,.1404f,.0029f,Gold,44,5);
        Gatework::hoop(m,center+x*(.029f*sign),y,z,.1406f,.00125f,Brass,44,4);
    }
    for(int i=0;i<26;i++){
        const float a=Tau*i/26;
        auto leaf=[&](float h,float du,float r){
            return center+x*h+(y*cosf(a+du)+z*sinf(a+du))*r;
        };
        for(float sign:{-1.f,1.f}){
            const V stem=leaf(0,-.085f,.143f),tip=leaf(sign*.021f,.086f,.1416f);
            const V rib=leaf(sign*.013f,.008f,.145f);
            const V A=leaf(sign*.0063f,.034f,.143f),B=leaf(sign*.017f,-.018f,.143f);
            Gatework::tri(m,stem,A,rib,0xae7c3a);
            Gatework::tri(m,stem,rib,B,0xdbad65);
            Gatework::tri(m,tip,B,rib,0xd6a562);
            Gatework::tri(m,tip,rib,A,0x97733a);
        }
    }
    Gatework::post(m,x*(-.061f),x*.061f,.013f,.013f,0x542f22,16);
}
inline V ash(float u,float a,float seed,V lip){
    const float wave=sinf(Tau*.5f*u);
    // Keep the plume attached to the poured lip, then release each wisp.
    // Near the pot wind dies behind the rim. The landing remains scattered.
    const float eddy=seed+.21f*sinf(5*a+11*u);
    return Film::flight(u)+(lip-Film::flight(0))*(1-Film::ease(u/.117f))+
        dir(a+u*(2.8f+2.7f*seed))*(wave*(.049f+.285f*eddy)+.089f*seed*u)+
        Up*(.18f*wave*sinf(2*a+u*9));
}
inline void grains(Mesh& m,float t,V lip,V mouth){
    const V hidden=Film::Bowl-Up*.17f;
    auto grain=[&](V p,float r,Tint dye){
        for(int k=0;k<4;k++){
            V a=p+dir(k*Tau/4)*r,b=p+dir((k+1)*Tau/4)*r;
            Gatework::tri(m,a,b,p+Up*r,dye);
            Gatework::tri(m,b,a,p-Up*r,dye);
        }
    };
    Dice rng{238};
    for(int i=0;i<592;i++){
        const float seed=rng.roll(),a=Tau*rng.roll(),mass=rng.roll();
        const float u=(t-Film::Pour-Film::Span*seed)/(Film::Travel+.24f*(.5f-mass));
        const float r=.00088f+.00247f*mass*mass;
        const V p=u>=0&&u<1?ash(u,a,seed,lip):hidden;
        grain(p,r,i%8==0?0xf5e4be:i%3?0xb9ada3:0x887d75);
    }
    for(int i=0;i<86;i++){
        const float seed=rng.roll(),a=Tau*rng.roll();
        const float u=cap((t-17.53f-.52f*seed)/(2.2f-.38f*seed));
        V p=hidden;
        if(u>0&&u<1)p=mouth+Up*(3.28f*u)+dir(a+u*7.4f)*(.33f*u+.031f)-
            Film::X*(.61f*sinf(u*3));
        grain(p,.0012f+.0037f*seed,i%2?0xf3bd5b:0xffefc2);
    }
    // Eddies in the coals under the pot, masked by the iron foot.
    for(int i=0;i<31;i++){
        const float seed=rng.roll();
        const float u=fmodf(t*(.61f+.31f*seed)+rng.roll(),1.f);
        const float a=Tau*rng.roll()+.21f*u;
        grain(dir(a)*(.156f+.094f*seed+.043f*u)+Up*(.066f+.175f*u),
              .0021f+.0018f*seed,i%3?0xa14d25:0xedbb68);
    }
}
// A small moving patch of broth gets its own finish. Every ripple displaces
// the actual surface and the barley floating on it. The ash arrives first;
// the second disturbance is centred under the bowl of the spoon.
inline float surface(float x,float y,float time){
    const float r=sqrtf(x*x+y*y);
    const float edge=Film::ease((r-.226f)/.029f);
    float z=.5452f+.00046f*sinf(71*x+2.17f*time)*cosf(48*y-3.23f*time);
    auto ring=[&](V p,float at,float strength){
        const float age=time-at;
        if(age<0||age>1.19f)return;
        const float distance=(V{x,y,0}-p).len();
        const float delta=distance-age*.22f;
        z+=strength*Film::ease(age/.056f)*(1-Film::ease(age/1.19f))*
            cosf(delta*129)*expf(-delta*delta*287);
    };
    ring({-.031f,-.02f,0},8.72f,.0024f);
    ring({.021f,.045f,0},9.04f,.0015f);
    ring({.122f,-.04f,0},9.41f,.0043f);
    ring({.119f,-.041f,0},9.75f,.0036f);
    return z*(1-edge)+.5467f*edge;
}
inline void porridge(Mesh& m,float time){
    m.size=0;
    constexpr int Segments=84,Rows=26;
    struct Point{V p,n;Tint color;};
    Point row[2][Segments];
    auto put=[&](const Point& p){m.put(p.p,p.n,p.color);};
    for(int j=0;j<=Rows;j++){
        auto& bank=row[j%2];
        const float r=.255f*j/Rows;
        for(int i=0;i<Segments;++i){
            const auto xy=dir(Tau*i/Segments)*r;
            const float x=xy.x,y=xy.y;
            const float z=surface(x,y,time),h=.003f;
            const float slopeX=surface(x-h,y,time)-surface(x+h,y,time);
            const float slopeY=surface(x,y-h,time)-surface(x,y+h,time);
            const float g=.90f+.063f*sinf(63*x+21*y+.76f*time)*cosf(55*y-.39f*time)+
                          .043f*cosf(82*y+2.7f*sinf(47*x))+.054f*sinf(106*y-64*x+time);
            bank[i]={{x,y,z},V{slopeX,slopeY,2*h}.unit(),shade(0xb67f4c,g)};
        }
        if(!j)continue;
        const auto& prev=row[1-j%2];
        for(int i=0;i<Segments;++i){
            int k=(i+1)%Segments;
            put(prev[i]);put(bank[i]);put(bank[k]);
            if(j>1){put(prev[i]);put(bank[k]);put(prev[k]);}
        }
    }
    Dice rng{8213};
    for(int i=0;i<191;i++){
        const float r=.237f*sqrtf(rng.roll());
        const float a=rng.roll()*Tau+.019f*sinf(2.34f*time+12*r);
        V p=dir(a)*r;
        p.z=surface(p.x,p.y,time)-.00055f;
        const float w=.0021f+.0044f*rng.roll();
        if(i%7){
            // Only the crown of a grain ever breaks the surface.
            const auto longAxis=dir(a*3.2f),shortAxis=longAxis.right();
            const Tint barley=i%4?0xd2a467u:0x86512fu;
            auto capPoint=[&](int n,float scale,float h){
                const float angle=Tau*(n%7)/7;
                const auto planar=longAxis*(1.36f*cosf(angle))+shortAxis*sinf(angle);
                return p+planar*(w*scale)+Up*(w*h);
            };
            for(int k=0;k<7;k++){
                const auto a0=capPoint(k,1,-.16f),b0=capPoint(k+1,1,-.16f);
                const auto a1=capPoint(k,.69f,.32f),b1=capPoint(k+1,.69f,.32f);
                Gatework::quad(m,a0,b0,b1,a1,barley);
                Gatework::tri(m,a1,b1,p+Up*(.47f*w),barley);
            }
        }else{
            const V vein=dir(2.3f*a),width=vein.right()*w*.75f;
            const V tip=vein*(1.74f*w);
            p.z+=.0014f;
            Gatework::quad(m,p-tip,p-width,p+tip,p+width,i%3?0x6b723e:0x9d7136);
        }
    }
}

// Reuse the fitted shoulder-to-cuff pattern without integrating the court
// mantle. Sleeve goals are a pure function of this frame's posed bones.
using Wool=Court::RoyalCloth;
constexpr Tint Madder=0x8b8e82,Binding=0x694536,Thread=0xb99660;
// Shared vertices on each side of a fold need the same dye. Sample
// concavity on the loom, leaving sharp colour changes only at the trim.
template<int W,int H,class Dye>
inline void weave(Mesh& m,Wool::Panel<W,H>& panel,Dye dye){
    int start=m.size;
    panel.surface(m,Wool::Rig{},dye,false);
    std::array<float,W*(H+1)> wash;
    for(int j=0;j<=H;++j)for(int i=0;i<W;++i){
        const auto& v=panel.at(i,j);
        const V across=panel.at(i-1,j).p+panel.at(i+1,j).p-v.p*2;
        const V along=j&&j<H?panel.at(i,j-1).p+panel.at(i,j+1).p-v.p*2:V{};
        const float hollow=cap(dot(across+along*.52f,v.normal)*27.f,-.25f,1);
        wash[panel.id(i,j)]=.963f-.13f*hollow+.026f*sinf(Tau*7*i/W+.41f*j);
    }
    auto colour=[&](int i,int j){
        auto& v=m.data[start++];
        v.color=shade(v.color,wash[panel.id(i,j)]);
    };
    for(int j=0;j<H;++j)for(int i=0;i<W;++i){
        colour(i,j+1);colour(i+1,j+1);colour(i+1,j);
        colour(i,j+1);colour(i+1,j);colour(i,j);
    }
}
// Narrow woven borders sit on the actual edges of the moving panels.
// Offset by one millimetre so a thread never shares depth with its base.
template<int W,int H>
inline void piping(Mesh& m,const Wool::Panel<W,H>& panel,int x,int y,
                   int dx,int dy,int across,int down,Tint dye,float fraction){
    auto point=[&](int i,int j,float u){
        const auto& a=panel.at(i,j);
        const auto& b=panel.at(i+across,j+down);
        const V n=mix(a.normal,b.normal,u).unit();
        return Vertex{mix(a.p,b.p,u)+n*.0012f,n,dye};
    };
    const auto a=point(x,y,0),b=point(x+dx,y+dy,0);
    const auto c=point(x+dx,y+dy,fraction),d=point(x,y,fraction);
    const bool reverse=dot(cross(b.p-a.p,d.p-a.p),a.n)<0;
    auto put=[&](Vertex v){m.put(v.p,v.n,v.color);};
    put(a);put(reverse?d:b);put(c);put(a);put(c);put(reverse?b:d);
}
// A fillet between the two bones keeps the inside of a flexed sleeve
// from turning back on itself. Transport the warp from the shoulder
// around that arc, so the weave stays put as the hand lifts the spoon.
inline V sleeveRoot(const Wool::Rig& rig,int arm){
    const auto& a=rig.arms[arm];
    return a.shoulder+(a.elbow-a.shoulder).unit()*.045f+rig.side*(arm?.017f:-.017f);
}
inline void sleeves(Mesh& m,Wool& cloth,const Wool::Rig& rig){
    const int first=m.size;
    for(int arm=0;arm<2;++arm){
        cloth.sleeveGoals(rig,arm,false);
        auto& sleeve=cloth.sleeves[arm];
        const auto& a=rig.arms[arm];
        const V upper=(a.elbow-a.shoulder).unit(),lower=(a.wrist-a.elbow).unit();
        const float cosine=cap(dot(upper,lower),-.9999f,1.f),bend=acosf(cosine);
        const float halfAngle=tanf(.5f*bend);
        const float reach=fminf((a.elbow-a.shoulder).len(),(a.wrist-a.elbow).len());
        const V start=sleeveRoot(rig,arm),end=mix(a.elbow,a.wrist,.94f);
        const V inside=bend<.001f?(sleeve.at(0,0).goal-a.shoulder).unit():(lower-upper*cosine).unit();
        for(int i=0;i<Wool::Sides;++i){
            const V root=(sleeve.at(i,0).goal-a.shoulder).unit();
            const float inner=dot(root,inside),angle=Tau*i/Wool::Sides;
            // Follow the elbow closely on the outside, gathering the
            // longer inside fibres before they can cross at the joint.
            const float setback=cap((.034f+.076f*cap(inner))*halfAngle,.15f*reach,.60f*reach);
            const float radius=setback/fmaxf(.001f,halfAngle);
            const V entry=a.elbow-upper*setback,exit=a.elbow+lower*setback;
            for(int j=0;j<=Wool::Length;++j){
                auto& node=sleeve.at(i,j);
                const float t=j/float(Wool::Length),u=cap((j-7)/6.f);
                const float sn=sinf(bend*u),cs=cosf(bend*u);
                const V fold=inside*cs-upper*sn,axis=upper*cs+inside*sn;
                const V radial=root+(fold-inside)*inner;
                // Keep the three courses of the cuff square to the wrist.
                // Only the loose forearm cloth can gather above them.
                const V band=end-lower*.063f;
                const V centre=j<7?mix(start,entry,j/7.f):j>=17?mix(band,end,(j-17)/3.f):
                    j>13?mix(exit,band,(j-13)/4.f):bend<.01f?mix(entry,exit,u):
                    entry+upper*(radius*sn)+inside*(radius*(1-cs));
                const V rest=t<=.5f?mix(a.shoulder,a.elbow,2*t):mix(a.elbow,a.wrist,1.88f*(t-.5f));
                const float base=(node.goal-rest).len();
                const float joint=cap(1-fabsf(float(j-10))*.16f),loose=cap((17-j)*.5f);
                const float bunch=cap(1-fabsf(j-15.1f)*.53f);
                const float roll=sinf(2.05f*j+1.93f*cosf(angle+.4f)+arm*.8f);
                const float pleat=.006f*sinf(5*angle+3.2f*t+arm)+.003f*cosf(8*angle-j*.57f);
                const float dart=expf(-sq((j-4-1.5f*sinf(angle+arm))*.97f));
                const float width=j>=17?.0535f+.003f*(20-j)+.001f*sinf(5*angle):
                    base*.89f+.002f+loose*(pleat*(1-joint*.7f)+
                    .0075f*roll*(joint*cap(inner+.42f)+bunch)+.008f*bunch-.010f*dart-.006f*joint);
                const V slack=(Up-axis*axis.z)*(.008f*joint+.006f*bunch);
                const float easeIn=cap(1-j/3.f);
                const float relief=cap(dot(radial,rig.side)*(arm?-1.f:1.f));
                node.p=centre+radial*(width-easeIn*(.004f+.009f*relief))-slack;
            }
        }
        // Relax the sawtooth edge of compressed folds without moving
        // the shoulder or the woven cuff. Use unfiltered neighbours.
        for(int i=0;i<Wool::Sides;++i){
            V prev=sleeve.at(i,0).p;
            for(int j=1;j<17;++j){
                V& q=sleeve.at(i,j).p;
                const V raw=q;
                q=mix(q,mix(prev,sleeve.at(i,j+1).p,.5f),j<6?.16f:.33f);
                prev=raw;
            }
        }
        weave(m,sleeve,[](int,int row){
            return row==18?0x8e6654u:row>=17?Binding:Madder;
        });
    }
    for(int i=first;i<m.size;++i)m.data[i].n=m.data[i].n.unit();
}

// The projected face uses the team's 478-point topology. Animate the
// inner lip rims separately, then read the same vertices sent to the GPU.
constexpr int DinerRole=3;
inline V expression(int i,V rest,const CourtAct::Portrait& shape,const Pose& p){
    float weight=shape.weight(rest);
    switch(i){
        case 13:case 82:case 312:case 12:case 37:case 267:weight=0;break;
        case 14:case 87:case 317:case 15:case 84:case 314:weight=1;break;
    }
    return rest+CourtAct::Portrait::travel*(weight*p.jaw);
}
inline V bite(V upper,V lower){return mix(upper,lower,.56f);}

struct Grasp {
    Spoon tool;
    V x,z,wrist;
    V palm()const{
        const auto p=CourtAct::palm(false);
        return x*p.x+cross(z,x)*p.y+z*p.z;
    }
};
constexpr V ElbowPole{.17f,-.8f,-1};
inline Grasp grasp(const Film& f,const Pose& p,V lip,V root,float a,float b){
    // Thumb towards the spoon bowl. As it clears the cauldron, roll
    // from a steep scoop into a level bite. Measure the arm after the
    // chest turn. Solve handle and forearm together, without frame history.
    const float u=p.lift,bend=sinf(u*Tau*.5f);
    const V guide=V{.065f-.81f*u,-.38f-.22f*u-.31f*bend,.92f-.94f*u-.153f*bend}.unit();
    Grasp r{spoon(f,p,lip),{},{},{}};
    auto& s=r.tool;
    // Bring the spent spoon back with the torso before the belch.
    s.edge=s.edge+V{.112f,-.092f,.054f}*f.phase(11.74f,.67f);
    r.wrist=s.edge+guide*.20f;
    for(int i=0;i<10;++i){
        auto arm=solve(root,a,b,r.wrist,ElbowPole);
        const V back=(arm.mid-arm.end).unit();
        s.axis=(guide-back*(.70f*dot(guide,back))).unit();
        s.flat=V{s.axis.x,s.axis.y,-.078f*u}.unit();
        s.grip=s.edge+s.flat*.071f+s.axis*.169f;
        r.x=s.axis*(-1);
        r.z=(back-r.x*dot(r.x,back)).unit();
        r.wrist=s.grip-r.palm();
    }
    return r;
}
inline Film::Camera inspect(const Film& f,const Game& g,V head,bool side){
    auto c=frame(f,g,head);
    if(f.shot()==Film::Supper||f.shot()==Film::Plea){
        // Keep the spoon arm on the far side. The alternate angle looks
        // across the lips, clear of the handle, without turning the actor.
        c.eye=side?V{-.065f,1.93f,1.015f}:V{-1.51f,.89f,1.097f};
        c.aim.z+=f.shot()==Film::Supper?.073f:.039f;
    }else if(f.shot()==Film::Release)c.eye.y=-c.eye.y;
    return c;
}

// Production edit. The reference wides above are also available to the
// wardrobe, contact and rig probes. A cut has a stable identity at any FPS.
// Focus measures depth along the optical axis, independent of aspect.
struct Edit {
    enum Beat { Arena, Greeting, Farewell, Gust, Crossing, Broth, Bite, Listen,
                Stomach, Realize, Escape, Sorry };
    Beat beat;
    Film::Camera camera;
    V subject;
    float aperture;
    float depth()const{return dot((camera.aim-camera.eye).unit(),subject-camera.eye);}
};
inline Edit sequence(const Film& f,const Game& g,V head,V lip){
    const V top=Film::Top,eyes=top+V{.07f,0,1.69f};
    const float t=float(f.time);
    if(!f.won){
        const auto c=f.camera(g);
        return {Edit::Arena,c,c.aim,4};
    }
    if(t<2.96f){
        const float u=f.phase(-.26f,3.93f);
        const V focus=top+V{.14f,-.04f,1.18f+.27f*u};
        return {Edit::Greeting,{top+V{2.87f-.67f*u,-3.71f+1.89f*u,1.73f-.11f*u},
                focus,51-8*u},eyes,2.15f};
    }
    if(t<5.93f){
        const float u=f.phase(2.81f,3.71f),v=f.phase(4.19f,1.44f);
        const V neck=top+V{.425f+.17f*v,-.11f,1.395f+.16f*(1-v)};
        const V aim=top+V{.24f+.29f*u,-.070f,1.55f-.226f*u};
        return {Edit::Farewell,{top+V{1.10f-.44f*u,-1.42f+.28f*u,1.55f-.085f*u},
                aim,45-5*u},mix(eyes,neck,f.phase(3.28f,1.02f)),2.6f};
    }
    if(t<6.95f){
        const float u=f.phase(5.84f,1.63f);
        return {Edit::Gust,{top+V{1.13f+.17f*u,-.82f+.26f*u,1.63f+.22f*u},
                eyes+V{.05f+.07f*u,0,-.043f},37+2*u},eyes,2.24f};
    }
    if(t<8.23f){
        const float u=f.phase(6.76f,1.72f);
        const V q=Film::flight(Film::drift(t));
        return {Edit::Crossing,{q+V{-.29f-.78f*u,-1.84f+.88f*u,.50f+1.05f*u},
                q+V{.09f,0,-.06f},55-7*u},q,3.7f};
    }
    if(t<10.17f){
        const float u=f.phase(8.13f,2.29f),spoon=f.phase(9.44f,.74f);
        const V q=Film::Bowl+V{.02f+.094f*spoon,0,.069f+.14f*spoon};
        return {Edit::Broth,{{-.32f-.20f*u,.33f+.41f*u,1.66f-.46f*u},q,49-7*u},q,2.9f};
    }
    if(t<12.12f){
        const float u=f.phase(10.f,2.77f);
        return {Edit::Bite,{{-.30f+.17f*u,1.21f-.22f*u,1.099f+.044f*u},
            mix(V{.438f,0,.96f},V{.55f,0,1.056f},f.phase(10.13f,.74f)),40-4*u},lip,3.1f};
    }
    if(t<13.83f){
        const float u=f.phase(12.12f,2);
        Film::Camera c={{-1.43f+.17f*u,1.02f,1.096f},mix(head,V{.63f,0,.51f},.49f)+Up*.084f,52.f};
        return {Edit::Listen,c,head,2.5f};
    }
    if(t<15.47f){
        const float u=f.phase(13.69f,2.13f);
        const V q={.508f,.061f,.671f-.053f*u};
        return {Edit::Stomach,{{-.358f+.17f*u,1.012f-.21f*u,.922f-.135f*u},q,37},q,2.6f};
    }
    if(t<17.73f){
        const float u=f.phase(15.42f,2.3f),up=f.phase(17.25f,.49f);
        const V target={.562f+.096f*up,0,1.008f+.11f*up};
        return {Edit::Realize,{{-.68f+.23f*u,.59f-.125f*u,1.017f+.094f*u},
                target,36+7*up},mix(head,lip,.57f),2.24f};
    }
    if(t<19.03f){
        const float u=f.phase(17.57f,1.73f);
        const V q={.35f-.27f*u,0,1.04f+1.16f*u};
        return {Edit::Escape,{{-.48f-.23f*u,1.70f+.85f*u,1.073f+.23f*u},q,48+9*u},q,3.9f};
    }
    const float u=f.phase(18.94f,2.74f);
    return {Edit::Sorry,{top+V{1.41f+.64f*u,-1.31f-1.35f*u,1.632f+.55f*u},
        top+V{.15f,0,1.49f-.24f*u},39+6*u},eyes,2.82f};
}

// One skinned instance per cuff. The other hand must not share its
// collapse point, or skin triangles can bridge across the entire chest.
constexpr float InsideCuff=.0001f;
inline V tuck(const Wool::Arm& arm){return mix(arm.wrist,arm.elbow,.205f);}
template<class Parent> inline bool belongs(int bone,int wrist,Parent parent){
    for(int i=bone;i>=0;i=parent(i))if(i==wrist)return true;
    return false;
}
inline void cuff(Mesh& m,Wool& wool,const Wool::Rig& rig){
    for(int arm=0;arm<2;++arm){
        const auto& a=rig.arms[arm];
        const V axis=(a.wrist-a.elbow).unit(),center=mix(a.elbow,a.wrist,.94f);
        auto loop=[&](int i,int k){
            const auto raw=wool.sleeves[arm].at(i,Wool::Length).p;
            const auto n=(raw-center).unit();
            if(k==0)return raw;
            if(k==1)return a.wrist+axis*.005f+n*.052f;
            if(k==2)return a.wrist+axis*.014f+n*.049f;
            if(k==3)return a.wrist+axis*.016f+n*.033f;
            return tuck(a)+n*.019f;
        };
        for(int i=0;i<Wool::Sides;++i){
            for(int j=0;j<4;++j){
                const V radial=loop(i,0)-center;
                const V normal=j==3?radial*(-1):j==2?axis:radial;
                Court::patch(m,loop(i,j),loop(i+1,j),loop(i+1,j+1),loop(i,j+1),
                    normal,j==1?Thread:j==3?0x36251cu:Binding);
            }
            Court::patch(m,loop(i,4),loop(i+1,4),loop(i+1,4)-axis*.007f,loop(i,4)-axis*.007f,
                center-loop(i,0),0x312016);
        }
    }
}

// Cut the front over both raised thighs. The back ends at the seat.
// The shoulder line, neck, pelvis and knees all come from this pose.
struct Cut {
    Wool::Rig body;
    V knees[2];
    static constexpr int Width=64,Rows=20;
    void align(){
        body.side=(body.arms[1].shoulder-body.arms[0].shoulder).unit();
        body.front=cross(body.side,body.neck-body.origin).unit();
        body.up=cross(body.front,body.side);
    }
    static float square(float x){return x*(1.50f-.50f*x*x);}
    using Panel=Wool::Panel<Width,Rows>;
    void drape(Panel& panel,const Pose& p)const{
        const auto& r=body;
        const V mid=mix(r.arms[0].shoulder,r.arms[1].shoulder,.5f);
        const V lap=mix(knees[0],knees[1],.5f);
        const float span=(knees[0]-knees[1]).len()*.5f+.126f;
        const float shoulder=(r.arms[0].shoulder-r.arms[1].shoulder).len()*.5f;
        const float breath=.009f*p.belly+.012f*p.belch+.006f*p.breath;
        // A continuous loom from the neckline to the hem. Use one ring
        // per station so a loose front never grows a pointed centre seam.
        for(int i=0;i<Width;++i){
            const float a=Tau*i/Width,c=cosf(a),s=sinf(a);
            const float fold=.009f*sinf(11*a+.53f)+.004f*sinf(20*a);
            const V radial=r.front*c+r.side*s;
            const float frontArc=cap(c),pull=s>0?p.lift:p.heed;
            const float raised=sq(s)*pull;
            // From the clavicle to the underarm the front descends much
            // sooner than the shoulder seam. Pull the cloth toward the
            // active arm instead of moving the whole neck opening.
            auto row=[&](int j,V center,float depth,float width,float gather){
                // Keep the two woven bands about a hand's breadth from
                // the centre as the cut widens from the neck to the ribs.
                const float turn=j==3?.415f:j==4?.172f:j==5?.070f:0;
                const float theta=a+turn*sinf(2*a),x=cosf(theta),y=sinf(theta);
                const float fall=cap((j-3)/7.f);
                const float bias=(1-fall)*pull*s;
                const float warp=theta+.12f*bias+.13f*fall*sinf(3*a+.7f);
                const float pleats=.011f*cosf(9*warp-1.1f)+.0075f*sinf(16*warp+1.2f*fall);
                const float biasLine=j-9.6f+5.9f*fabsf(y)-.84f*raised;
                const float crease=frontArc*cap((j-3)*.5f)*(.008f*expf(-sq(biasLine+1.f))-
                    .015f*expf(-sq(1.3f*biasLine))+.007f*expf(-sq(biasLine-1.f)));
                const float ridge=(pleats+crease)*gather;
                panel.at(i,j).p=center+r.front*(depth*(x+.25f*(square(x)-x))+ridge*x)+
                    r.side*(width*y+ridge*y*.64f)+r.up*((.013f*raised+ridge*.6f)*(1-fall)
                    +.019f*sq(y)*cap(1-.42f*fabsf(j-4.2f)));
            };
            const V opening=r.neck+r.up*(.021f-.024f*c)+r.front*(.006f+.067f*c)+r.side*(.071f*s);
            panel.at(i,0).p=opening-r.up*.014f-radial*.003f;
            panel.at(i,1).p=opening;
            panel.at(i,2).p=opening+radial*.014f+r.up*.002f;
            row(3,mid+r.up*(.063f-.033f*frontArc),.107f,shoulder*.66f,.31f);
            row(4,mid+r.up*(.041f-.057f*frontArc),.135f,shoulder*.84f,.56f);
            row(5,mid+r.up*(.006f-.066f*frontArc),.144f,shoulder+.004f,.78f);
            row(6,mid-r.up*(.042f+.048f*frontArc),.151f,shoulder+.021f,.95f);
            row(7,mid-r.up*(.100f+.023f*frontArc),.157f,shoulder+.014f,1);
            row(8,mix(mid,r.origin,.35f),.162f+breath*.55f,.222f,1);
            row(9,mix(mid,r.origin,.47f),.161f+breath,.213f,.79f);
            row(10,mix(mid,r.origin,.53f),.167f+breath,.213f,.25f);
            row(11,mix(mid,r.origin,.57f),.179f+breath,.226f,.64f);
            const V hip=r.origin;
            const V forward=(lap-hip-Up*(lap.z-hip.z)).unit(),across=forward.right();
            const float front=cap(c*1.33f),acrossLegs=square(s);
            const V back=hip+forward*(.181f*c)+across*(.254f*s);
            const V knee=lap+across*(span*acrossLegs)+forward*(.016f*c+.043f*sq(acrossLegs));
            // Let the lap sag between the knees, with longer folds below.
            const float valley=.037f*front*expf(-sq(acrossLegs*3.4f));
            const V hem=mix(back,knee,front)-forward*(.008f*front+valley);
            const V waist=panel.at(i,11).p;
            V lapel=mix(waist,hem,.265f);
            lapel.z=waist.z-.051f+.019f*front;
            const float drape=.116f-.038f*sq(acrossLegs)+fold-valley;
            panel.at(i,12).p=lapel;
            panel.at(i,13).p=mix(hem,lapel,.35f)+Up*(drape*.74f);
            panel.at(i,14).p=hem+Up*(drape-.013f);
            panel.at(i,15).p=hem+Up*(drape-.065f)+radial*.017f;
            panel.at(i,16).p=hem+Up*(drape-.142f)+radial*.029f;
            panel.at(i,17).p=hem+Up*(drape-.158f)+radial*.031f;
            // Let the hem hang beyond the seated knees and stool.
            const V edge={hem.x,hem.y,.068f+.009f*sinf(3*a)+fold};
            panel.at(i,18).p=mix(panel.at(i,17).p,edge,.55f)+radial*(.011f+fold);
            panel.at(i,19).p=edge+Up*.023f+radial*(.023f+fold);
            panel.at(i,20).p=edge+radial*(.022f+fold);
        }
        // Fair the inside and outside edges through the turn at the
        // clavicle. The trim and the base then follow one continuous seam.
        for(int sign:{-1,1})for(int end:{0,Width/2}){
            const int step=end?-1:1;
            auto point=[&](int i,int j)->V&{return panel.at(sign*(end+step*i),j).p;};
            for(int i=5;i<=7;++i){
                const int top=i==5?3:4;
                for(int j=9;j>=top;--j){
                    const V above=j==top?point(i+1,j):point(i,j-1);
                    V& q=point(i,j);
                    q=mix(q,mix(above,point(i,j+1),.5f),j==top?.66f:.45f);
                    q=q-r.side*(sign*.009f*cap((7-j)/3.f));
                }
            }
        }
    }
    struct Support {
        V x,z,wrist;
        V palm()const{
            const auto p=CourtAct::palm(true);
            return x*p.x+cross(z,x)*p.y+z*p.z;
        }
    };
    static constexpr V LeftPole{.28f,.79f,-1};
    Support support(const Film& f,const Pose& p,float a,float b)const{
        Panel panel;
        drape(panel,p);
        return support(f,panel,a,b);
    }
    Support support(const Film& f,const Panel& panel,float a,float b)const{
        // Touch the drape, not the knee joint inside it. Move across
        // the tunic with the breath, lifting over the edge of the belt.
        const float u=f.phase(12.80f,.82f)-f.phase(18.23f,.86f);
        const V root=body.arms[0].shoulder;
        const V thigh=panel.at(-5,13).p,belly=panel.at(-2,10).p;
        const V outward=mix(Up,body.front,u).unit();
        const V goal=mix(thigh,belly,u)+outward*(.005f+.061f*sinf(u*Tau*.5f));
        Support hand{{},{},goal};
        for(int i=0;i<9;++i){
            const auto l=solve(root,a,b,hand.wrist,LeftPole);
            const V back=(l.mid-l.end).unit();
            hand.x=cross(back,outward).unit();
            hand.z=(back-outward*(dot(outward,back)*.59f)).unit();
            hand.wrist=goal-hand.palm();
        }
        return hand;
    }
    void wear(Mesh& m,Wool& cloth,const Pose& p)const{
        Panel panel;
        drape(panel,p);
        wear(m,cloth,panel);
    }
    void wear(Mesh& m,Wool& cloth,Panel& panel)const{
        const auto& r=body;
        const V mid=mix(r.arms[0].shoulder,r.arms[1].shoulder,.5f);
        const int start=m.size;
        weave(m,panel,[](int i,int j){
            const int warp=i<Width/2?i:Width-1-i;
            const int edge=warp<Width/4?warp:Width/2-1-warp;
            const bool clavi=(j==3&&edge>=5)||(j>=4&&j<10&&edge>=5&&edge<=6);
            const Tint dye=j<=1||j==10||j==19||clavi?Binding:Madder;
            return dye;
        });
        const int sleeveStart=m.size;
        sleeves(m,cloth,r);
        cuff(m,cloth,r);
        // The clavi cross the shoulder outside the neck opening. Stitch
        // along the same columns and rings as the bands on the base.
        for(int sign:{-1,1}){
            for(int i=5;i<27;++i)
                piping(m,panel,sign*i,3,sign,0,0,1,Thread,.065f);
            for(int i=7;i<25;++i)
                piping(m,panel,sign*i,4,sign,0,0,-1,Thread,.065f);
            for(int j=3;j<10;++j)for(int i:{5,27})
                piping(m,panel,sign*i,j,0,1,sign*(i==5?1:-1),0,Thread,.15f);
            for(int j=4;j<10;++j)for(int i:{7,25})
                piping(m,panel,sign*i,j,0,1,sign*(i==7?-1:1),0,Thread,.15f);
        }
        for(int i=0;i<Width;++i){
            piping(m,panel,i,1,1,0,0,1,Thread,.28f);
            piping(m,panel,i,10,1,0,0,1,Thread,.11f);
        }
        for(const auto& sleeve:cloth.sleeves)for(int i=0;i<Wool::Sides;++i){
            piping(m,sleeve,i,17,1,0,0,1,Thread,.15f);
            piping(m,sleeve,i,18,1,0,0,1,Thread,.13f);
            piping(m,sleeve,i,19,1,0,0,-1,Thread,.13f);
            // Small lozenges worked between the two rows of edging.
            auto thread=[&](float u,float v){
                const auto& a=sleeve.at(i,18);
                const auto& b=sleeve.at(i+1,18);
                const auto& c=sleeve.at(i+1,19);
                const auto& d=sleeve.at(i,19);
                const V n=mix(mix(a.normal,b.normal,u),mix(d.normal,c.normal,u),v).unit();
                const V p=mix(mix(a.p,b.p,u),mix(d.p,c.p,u),v)+n*.0016f;
                m.put(p,n,Thread);
            };
            thread(.19f,.5f);thread(.50f,.81f);thread(.81f,.5f);
            thread(.19f,.5f);thread(.81f,.5f);thread(.50f,.19f);
        }
        // Fold the sleeve caps into the yoke. Each outer vertex is the
        // actual sleeve root, including at the maximum elbow flexion.
        for(int arm=0;arm<2;++arm){
            const V joint=r.arms[arm].shoulder;
            auto& sleeve=cloth.sleeves[arm];
            const V axis=(r.arms[arm].elbow-joint).unit();
            const V seamCentre=sleeveRoot(r,arm);
            Wool::Panel<Wool::Sides,5> capPanel;
            for(int i=0;i<Wool::Sides;++i){
                const V seam=sleeve.at(i,0).p,radial=seam-seamCentre;
                const V control=seam+(seam-sleeve.at(i,1).p)*1.3f;
                const V crown=mix(joint,mid,.34f)-axis*.052f+radial*.67f;
                const V inset=mix(joint,mid,.42f)-r.up*.037f+radial*.30f;
                for(int j=0;j<=5;++j){
                    const float u=j*.2f,v=1-u;
                    capPanel.at(i,j).p=seam*(v*v*v)+control*(3*u*v*v)+crown*(3*u*u*v)+inset*(u*u*u);
                }
            }
            for(int i=0;i<Wool::Sides;++i){
                capPanel.at(i,0).normal=sleeve.at(i,0).normal;
                for(int j=1;j<=5;++j){
                    const V across=capPanel.at(i+1,j).p-capPanel.at(i-1,j).p;
                    const V along=capPanel.at(i,j<5?j+1:5).p-capPanel.at(i,j-1).p;
                    capPanel.at(i,j).normal=cross(across,along).unit();
                }
            }
            auto put=[&](int i,int j){
                const auto& n=capPanel.at(i,j);
                const int root=sleeveStart+(arm*Wool::Length*Wool::Sides+i%Wool::Sides)*6+5;
                const Tint dye=j?shade(Madder,.962f+.026f*sinf(i*Tau*7/Wool::Sides+.26f*j)):m.data[root].color;
                m.put(n.p,n.normal,dye);
            };
            for(int i=0;i<Wool::Sides;++i)for(int j=0;j<5;++j){
                put(i,j);put(i+1,j);put(i+1,j+1);
                put(i,j);put(i+1,j+1);put(i,j+1);
            }
        }
        for(int i=start;i<m.size;++i)m.data[i].n=m.data[i].n.unit();
    }
};

// The old colonnade is on the camera side of the diner. Continue it
// around the lane, beyond the actor, without crossing the flight of ash.
inline void courtyard(Mesh& m){
    using Plane=Shop::Interior::Plane;
    constexpr V X{1,0,0},Y{0,1,0};
    Shop::Interior::ShopRoom set{m};
    auto bay=[&](const Plane& p,int index){
        constexpr float spring=1.133f,r=.573f,w=.142f,half=.89f;
        // Recessed shutters stand behind the reveal, with a worn sill.
        set.slab(p,0,2.58f,half*2,5.2f,-.305f,.042f,0x382831);
        for(int i=-4;i<=4;++i){
            set.slab(p,i*.123f,.91f,.121f,1.82f,-.243f,.036f,
                shade(index%2?0x504239u:0x49362eu,.84f+.11f*cosf(i*4.9f)));
        }
        for(float z:{.29f,1.33f})set.slab(p,0,z,1.13f,.051f,-.207f,.029f,0x2d2224);
        for(float side:{-1.f,1.f}){
            // A deep jamb and a low plinth below the reused stone arch.
            set.slab(p,side*(r+w*.5f),(spring-.017f)*.5f,w,spring-.017f,-.258f,.268f,0x7a5943);
            set.slab(p,side*(half+r+w)*.5f,.971f,half-r-w,1.942f,-.222f,.22f,0x956b51);
            for(int j=0;j<4;++j){
                set.slab(p,side*(r+w*.5f),.128f+.256f*j,w+.015f,.251f,0,.104f,
                    shade(0xbe926au,.85f+.047f*j));
            }
            set.slab(p,side*(r+w*.5f),.102f,w+.113f,.202f,.007f,.158f,0x856347);
        }
        for(int k=0;k<22;++k){
            auto stone=[&](int i,float radius,float depth){
                const float a=Tau*.5f*i/22;
                return p.at(radius*cosf(a),spring+radius*sinf(a),depth);
            };
            const V a=stone(k,r,-.21f),b=stone(k+1,r,-.21f);
            Court::patch(m,a,b,stone(k+1,r,.006f),stone(k,r,.006f),
                p.origin+Up*spring-a,0x77503b);
            auto fill=[&](int i){return p.at((r+w)*cosf(Tau*.5f*i/22),1.942f);};
            Court::patch(m,stone(k,r+w,0),stone(k+1,r+w,0),fill(k+1),fill(k),p.front(),0x986f53);
        }
        set.arch(p,spring,r,w,11);
        set.slab(p,0,.17f,1.14f,.34f,-.137f,.136f,0x73533b);
        set.slab(p,0,.36f,1.18f,.068f,-.15f,.235f,0x9b7650);
        set.slab(p,0,2.04f,1.78f,.193f,-.17f,.27f,0x71503b);
        set.slab(p,0,3.66f,1.78f,3.08f,-.167f,.169f,0x967254);
        for(int j=0;j<7;++j)set.course(p,-half,half,2.142f+j*.407f,2.549f+j*.407f,.71f,
            j==1?0x93573bu:0xb68c65u);
        if(index%2==0){
            set.jar(p.at(-.28f,.394f,-.04f),.79f,0x9d593a,true);
            set.jar(p.at(.025f,.394f,-.045f),.58f,0x835134,false);
            set.jar(p.at(.29f,.394f,-.045f),.69f,0x805e40,true);
        }else{
            for(int i=-4;i<=4;++i){
                const float h=.68f+.022f*cosf(i*3.1f);
                set.slab(p,i*.099f,.396f+h*.5f,.099f,h,-.098f,.026f+.012f*cosf(i*2.f),
                    shade(0x694034,.83f+.093f*cosf(i*3.2f)));
            }
            set.slab(p,0,1.11f,.98f,.045f,-.12f,.093f,0x50311e);
        }
    };
    for(int i=-2;i<=2;++i){
        if(i>-2)bay({{2.63f,-.68f+1.78f*i,0},Y*(-1),Up},i+2);
        if(i<2)bay({{1.12f+1.78f*i,-2.33f,0},X*(-1),Up},i+5);
    }
    // A low hearth bench, water jars and woven rushes break up the
    // floor grid. Reuse the shop's pottery and the cast's metalwork.
    for(float x:{-.61f,.53f})for(float y:{-1.94f,-1.59f})
        set.box({x,y,.173f},.063f,.069f,.346f,0x523323);
    set.box({-.04f,-1.765f,.351f},1.336f,.47f,.052f,0x794b2c);
    set.jar({-.45f,-1.77f,.377f},1.32f,0xa85f38,false);
    set.jar({-.062f,-1.79f,.377f},.76f,0x825139,true);
    set.jar({1.70f,-.90f,0},1.66f,0x98543b,true);
    set.jar({1.93f,-.47f,0},1.10f,0x805941,false);
    for(int j=0;j<24;++j){
        V base={1.49f,-.21f+.042f*j,.007f};
        set.box(base,.82f,.042f,.010f,shade(j%9==1?0x644436u:0x9c7850u,.87f+.07f*sinf(1.9f*j)));
    }
}
} // namespace Sand::SupperAct

#if !defined(BBAEBIUS_SUPPER_MATH_ONLY)
#if defined(WITH_ENGINE) && WITH_ENGINE
#include "AnimationRuntime.h"
#include "Components/PoseableMeshComponent.h"
#if !UE_BUILD_SHIPPING
#include "Rendering/SkeletalMeshRenderData.h"
#include "SkeletalRenderPublic.h"
#endif

// Keep this poseable copy separate from the champion. Its head is the
// team's projected cast portrait on the sampled, unscaled skull frame.
struct FEpilogueDiner {
    using V=Sand::V;
    UPoseableMeshComponent *Body=nullptr,*LeftHand=nullptr;
    USkeletalMesh* Model=nullptr;
    UProceduralMeshComponent* Face=nullptr;
    TUniquePtr<FCombatThroat> Join;
    TArray<FVector> Points,Normals;
    struct Tuft {int a,b,c;float x,y,u,v;};
    std::vector<Tuft> Tufts;
    Sand::Dice Random{381};
    TUniquePtr<Sand::Court::RoyalCloth> Cloth;
    TArray<FTransform> Neutral;
    TMap<FName,float> Curves;
    static V M(const FVector& p){return {float(.01*p.X),float(.01*p.Y),float(.01*p.Z)};}
    bool Bind(AActor* Owner,USceneComponent* Root){
        Model=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Headland/Cast/Littoral41/SK_Minwoo.SK_Minwoo"));
        if(!Model)return false;
        const auto& Ref=Model->GetRefSkeleton();
        for(FName Name:{FName("pelvis"),FName("spine_01"),FName("neck_01"),FName("head"),
                FName("upperarm_r"),FName("lowerarm_r"),FName("hand_r"),FName("upperarm_l"),
                FName("lowerarm_l"),FName("hand_l"),FName("thigh_l"),FName("calf_l"),FName("foot_l"),
                FName("thigh_r"),FName("calf_r"),FName("foot_r")})
            if(Ref.FindBoneIndex(Name)==INDEX_NONE)return false;
        Body=NewObject<UPoseableMeshComponent>(Owner);
        Body->SetupAttachment(Root);
        Body->SetRelativeLocationAndRotation(WorldPoint(Sand::SupperAct::Seat),FRotator(0,180,0));
        Body->SetSkinnedAssetAndUpdate(Model);
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetForcedLOD(1);
        Body->SetBoundsScale(1.55f);
        Body->RegisterComponent();
        // Sample the idle once. Restore it before solving each film time.
        if(auto* Idle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Headland/Cast/Portrait24/A_Minwoo_idle.A_Minwoo_idle"))){
            auto* Sample=NewObject<USkeletalMeshComponent>(Owner);
            Sample->SetupAttachment(Root);
            Sample->SetVisibility(false);
            Sample->SetCastShadow(false);
            Sample->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Sample->SetSkeletalMeshAsset(Model);
            Sample->RegisterComponent();
            Sample->PlayAnimation(Idle,false);
            Sample->SetPosition(.42f,false);
            Sample->TickAnimation(0,false);
            Sample->RefreshBoneTransforms();
            Body->CopyPoseFromSkeletalComponent(Sample);
            Sample->DestroyComponent();
        }
        Neutral=Body->BoneSpaceTransforms;
        if(Neutral.Num()!=Ref.GetNum())return false;
        if(!FPaths::FileExists(FPaths::ProjectContentDir()/TEXT("Field/Heads.bin")))return false;
        const auto& Rest=FPortrait::For(Sand::SupperAct::DinerRole);
        auto* Material=FPortrait::Surface();
        if(!Material||Rest.Points.Num()<478)return false;
        // Skin is shared by the torso, knees and hands in this asset.
        // Keep one isolated wrist subtree per copy, not two full bodies.
        const int Skin=Body->GetMaterialIndex(TEXT("Skin"));
        const int Nails=Body->GetMaterialIndex(TEXT("Nails"));
        if(Skin==INDEX_NONE)return false;
        LeftHand=NewObject<UPoseableMeshComponent>(Owner);
        LeftHand->SetupAttachment(Root);
        LeftHand->SetRelativeLocationAndRotation(WorldPoint(Sand::SupperAct::Seat),FRotator(0,180,0));
        LeftHand->SetSkinnedAssetAndUpdate(Model);
        LeftHand->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        LeftHand->SetForcedLOD(1);
        LeftHand->SetBoundsScale(1.55f);
        LeftHand->RegisterComponent();
        auto* SkinShade=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BBAEBIUS/Generated/M_SkinShade.M_SkinShade"));
        for(auto* Part:{Body,LeftHand}){
            for(int I=0;I<Part->GetNumMaterials();++I)if(I!=Skin&&I!=Nails)
                for(int L=0;L<Model->GetLODNum();++L)Part->ShowMaterialSection(I,I,false,L);
            if(SkinShade)if(auto* Dye=Part->CreateDynamicMaterialInstance(Skin,SkinShade))
                Dye->SetVectorParameterValue(TEXT("Variation"),FLinearColor(.64f,.43f,.37f));
        }
        Face=NewObject<UProceduralMeshComponent>(Owner);
        Face->SetupAttachment(Body);
        Face->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Face->SetMaterial(0,Material);
        Points=Rest.Points;
        Normals=Rest.Normals;
        Face->CreateMeshSection(0,Points,Rest.Indices,Normals,Rest.Tex,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
        Face->RegisterComponent();
        // Pin to the same neck profile as the combat cast. Poseable bodies
        // supply both transforms here, without an extra world tick delegate.
        Join=MakeUnique<FCombatThroat>();
        if(!Join->Bind(Face))return false;
        Sand::Court::Head Cap;
        for(int I=0;I<Rest.Indices.Num();I+=3){
            const int A=Rest.Indices[I],B=Rest.Indices[I+1],C=Rest.Indices[I+2];
            const V a=M(Points[A]),b=M(Points[B]),c=M(Points[C]);
            Cap.face.push_back({a,b,c});
            // Fit short salt-and-pepper tufts to the lower cheeks and
            // chin triangles. Their barycentric roots travel with the jaw.
            const int count=int(Sand::cross(b-a,c-a).len()*57000);
            for(int K=0;K<count;++K){
                float x=Random.roll(),y=Random.roll();
                if(x+y>1){x=1-x;y=1-y;}
                const V q=a+(b-a)*x+(c-a)*y;
                const float z=q.z-M(Points[14]).z;
                if(q.x<.026f||z<-.068f||z>-.020f+.044f*Sand::cap((fabsf(q.y)-.031f)*27))continue;
                Tufts.push_back({A,B,C,x,y,Random.roll(),Random.roll()});
            }
        }
        Sand::Mesh Hair;
        Cap.hair(Hair);
        for(int I=0;I<Hair.size;++I){
            auto& v=Hair.data[I];
            const float grey=Sand::cap((fabsf(v.p.y)-.042f)*28.f)*Sand::cap((.108f-v.p.z)*16.f);
            v.color=Sand::shade(v.color,1.03f+.89f*grey);
        }
        ForumPiece(Face,Hair);
        Cloth=MakeUnique<Sand::Court::RoyalCloth>();
        return true;
    }
    // Recompose only the chain being solved. Local rotations keep every
    // child (fingers, cuffs, head) on the same hierarchy.
    FTransform Bone(FName Name)const{
        const auto& Ref=Model->GetRefSkeleton();
        int32 I=Body->GetBoneIndex(Name);
        FTransform T=Body->BoneSpaceTransforms[I];
        for(I=Ref.GetParentIndex(I);I!=INDEX_NONE;I=Ref.GetParentIndex(I))
            T=T*Body->BoneSpaceTransforms[I];
        return T;
    }
    void Put(FName Name,FTransform CS){
        int32 I=Body->GetBoneIndex(Name);
        const FName Parent=Body->GetParentBone(Name);
        Body->BoneSpaceTransforms[I]=Parent.IsNone()?CS:CS.GetRelativeTransform(Bone(Parent));
    }
    void Turn(FName Name,double Pitch,double Yaw){
        auto T=Bone(Name);
        T.SetRotation((FQuat(FVector::UpVector,Yaw)*FQuat(FVector::RightVector,Pitch)*
                       T.GetRotation()).GetNormalized());
        Put(Name,T);
    }
    void Limb(FName Upper,FName Lower,FName End,V goal,V pole,FQuat orientation){
        using namespace Sand::SupperAct;
        FTransform a=Bone(Upper),b=Bone(Lower),c=Bone(End);
        const V root=M(a.GetLocation()),mid=M(b.GetLocation()),tip=M(c.GetLocation());
        const auto ik=solve(root,(mid-root).len(),(tip-mid).len(),goal,pole);
        auto swing=[&](FName Name,FTransform T,V from,V to){
            FQuat delta=FQuat::FindBetweenNormals(WorldPoint(from.unit())*.01,WorldPoint(to.unit())*.01);
            T.SetRotation((delta*T.GetRotation()).GetNormalized());
            Put(Name,T);
        };
        swing(Upper,a,mid-root,ik.mid-root);
        b=Bone(Lower);
        swing(Lower,b,M(Bone(End).GetLocation()-b.GetLocation()),ik.end-ik.mid);
        c=Bone(End);
        c.SetRotation(orientation);
        Put(End,c);
    }
    V Portrait(const FTransform& Skull,const FTransform& Neck,const Sand::SupperAct::Pose& p,Sand::Mesh& m){
        const auto& Rest=FPortrait::For(Sand::SupperAct::DinerRole);
        const Sand::CourtAct::Portrait Shape{float((Rest.Points[13].Z+Rest.Points[14].Z)*.005),
            float(Rest.Points[152].Z*.01)};
        Face->SetRelativeTransform(Skull);
        for(int I=0;I<Points.Num();++I){
            const V P=M(Rest.Points[I]),N=M(Rest.Normals[I]*100.);
            Points[I]=WorldPoint(Sand::SupperAct::expression(I,P,Shape,p));
            Normals[I]=(Rest.Normals[I]+WorldPoint(Shape.normalDelta(P,N))*(.01*p.jaw)).GetSafeNormal();
        }
        auto Close=[&](int A,int B){
            const FVector delta=(Rest.Points[B]-Rest.Points[A])*double(p.blink);
            Points[A]+=delta*.78;
            Points[B]=Points[B]-delta*.20;
        };
        Close(160,144);Close(159,145);Close(158,153);Close(157,154);
        Close(387,373);Close(386,374);Close(385,380);Close(384,381);
        Face->UpdateMeshSection(0,Points,Normals,Rest.Tex,TArray<FColor>(),TArray<FProcMeshTangent>());
        using Profile=Sand::Court::Throat;
        auto& Pts=Join->Points;
        auto& Ns=Join->Normals;
        auto Vertex=[&](int I){return M(Points[I]);};
        // Fit neck_01 into the portrait in its unscaled frame, before
        // collapsing the original head. Both ends follow the actual pose.
        for(int I=0;I<Profile::Sides;++I){
            const float Angle=Sand::Tau*I/Profile::Sides;
            const auto Jaw=Join->Pins.ring[I].sample(Vertex);
            const V Base=M(Skull.InverseTransformPositionNoScale(
                Neck.TransformPositionNoScale(WorldPoint(Sand::CastNeck::collar(I)))));
            for(int J=0;J<=Profile::Rows;++J)
                Pts[Profile::offset(I,J)]=WorldPoint(Profile::section(Jaw,Base,Sand::dir(Angle),Angle,float(J)/Profile::Rows));
        }
        for(int I=0;I<Profile::Sides;++I)for(int J=0;J<=Profile::Rows;++J){
            const auto Across=Pts[Profile::offset(I+1,J)]-Pts[Profile::offset(I-1,J)];
            const auto Vertical=Pts[Profile::offset(I,J?J-1:0)]-Pts[Profile::offset(I,J<Profile::Rows?J+1:J)];
            Ns[Profile::offset(I,J)]=(Across^Vertical).GetSafeNormal();
        }
        if(!Face->GetProcMeshSection(1)){
            Face->SetMaterial(1,Face->GetMaterial(0));
            Face->CreateMeshSection(1,Pts,Join->Triangles,Ns,Join->UV,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
        }else Face->UpdateMeshSection(1,Pts,Ns,Join->UV,TArray<FColor>(),TArray<FProcMeshTangent>());
        auto here=[&](V v){return Sand::SupperAct::stage(M(Skull.TransformPosition(WorldPoint(v))));};
        for(const auto& h:Tufts){
            const V a=Vertex(h.a),q=a+(Vertex(h.b)-a)*h.x+(Vertex(h.c)-a)*h.y;
            const V n=(q-Sand::Court::Centre).unit(),t=Sand::cross(Sand::Up,n).unit();
            const V tip=q+n*(.002f+.003f*h.u)-Sand::Up*(.004f+.008f*h.u)+t*(.002f*(h.v-.5f));
            Sand::Gatework::tri(m,here(q-t*.0013f),here(tip),here(q+t*.0013f),
                Sand::shade(h.v<.22f?0x918478u:0x443730u,.85f+.31f*h.u));
        }
        return here(Sand::SupperAct::bite(Vertex(13),Vertex(14)));
    }
    void Isolate(UPoseableMeshComponent* Part,FName Hand,const FTransform& Real,V center){
        const auto& Ref=Model->GetRefSkeleton();
        const int Wrist=Part->GetBoneIndex(Hand);
        FTransform Anchor;
        Anchor.SetLocation(WorldPoint(Sand::SupperAct::actor(center)));
        Anchor.SetScale3D(FVector(Sand::SupperAct::InsideCuff));
        auto& Pose=Part->BoneSpaceTransforms;
        auto Parent=[&](int bone){return Ref.GetParentIndex(bone);};
        // Restore the wrist in component space. Its descendants retain
        // their original parent-relative transforms and finger morphs.
        // Everything else is identity under the same tiny root frame.
        for(int I=0;I<Pose.Num();++I){
            if(I==Wrist)Pose[I]=Real.GetRelativeTransform(Anchor);
            else if(!Sand::SupperAct::belongs(I,Wrist,Parent))
                Pose[I]=Parent(I)==INDEX_NONE?Anchor:FTransform();
        }
        Part->ActiveMorphTargets.Reset();
        Part->MorphTargetWeights.Reset();
        FAnimationRuntime::AppendActiveMorphTargets(Model,Curves,Part->ActiveMorphTargets,Part->MorphTargetWeights);
        Part->RefreshBoneTransforms();
    }
#if !UE_BUILD_SHIPPING
    unsigned Probed=0;
    void InspectVertices(UPoseableMeshComponent* Part,FName Hand,V center,int side,double time){
        using namespace Sand::SupperAct;
        const auto& Ref=Model->GetRefSkeleton();
        const int Wrist=Part->GetBoneIndex(Hand);
        const auto& Transforms=Part->GetComponentSpaceTransforms();
        if(Transforms.Num()!=Ref.GetNum())return;
        const auto Bounds=Model->GetImportedBounds();
        // Enclose every non-hand influence, even if a cooked vertex
        // buffer is GPU-only. Linear skinning preserves this convex hull.
        float hull=0;
        for(int I=0;I<Ref.GetNum();++I){
            if(belongs(I,Wrist,[&](int J){return Ref.GetParentIndex(J);}))continue;
            const auto BindPose=FTransform(Model->GetComposedRefPoseMatrix(I));
            for(int K=0;K<8;++K){
                const FVector Sign(K&1?1.:-1.,K&2?1.:-1.,K&4?1.:-1.);
                const FVector Corner=Bounds.Origin+Bounds.BoxExtent*Sign;
                const auto P=Transforms[I].TransformPosition(BindPose.InverseTransformPosition(Corner));
                hull=fmaxf(hull,(stage(M(P))-center).len());
            }
        }
        int total=0,inside=0,outside=0;
        float farthest=0;
        const auto* Data=Model->GetResourceForRendering();
        if(Data&&!Model->HasPendingInitOrStreaming()&&Data->LODRenderData.Num()&&Data->PendingFirstLODIdx==0){
            const auto& LOD=Data->LODRenderData[0];
            const auto& Positions=LOD.StaticVertexBuffers.PositionVertexBuffer;
            const auto* Weights=LOD.GetSkinWeightVertexBuffer();
            if(Positions.GetAllowCPUAccess()&&Positions.GetVertexData()&&Weights&&
               Weights->GetNeedsCPUAccess()&&Weights->GetNumVertices()==Positions.GetNumVertices()){
                // A synchronous CPU fetch includes the actual finger
                // morphs. Run only at two explicit QA poses, never in play.
                TArray<FFinalSkinVertex> Vertices;
                const V palm=stage(M(Transforms[Wrist].GetLocation()));
                Part->GetCPUSkinnedVertices(Vertices,0);
                for(const auto& Vertex:Vertices){
                    const auto P=stage(M(FVector(Vertex.Position)));
                    ++total;
                    if((P-center).len()<=.001f)++inside;
                    const float reach=(P-palm).len();
                    if(!std::isfinite(reach)||reach>.255f)++outside;
                    farthest=fmaxf(farthest,reach);
                }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("E_DINER_OUTLINE t=%.3f arm=%d nonhand_hull_mm=%.3f cpu_vertices=%d tucked=%d max_wrist_mm=%.2f over_255mm=%d"),
            time,side,hull*1000.,total,inside,farthest*1000.,outside);
        if(outside||hull>.001f)UE_LOG(LogTemp,Warning,TEXT("E_DINER_OUTLINE unexpected skin beyond cuff or hand."));
        if(!total)UE_LOG(LogTemp,Warning,TEXT("E_DINER_OUTLINE CPU vertices unavailable. Check editor LOD0 with Allow CPU Access."));
    }
#endif
    void Perform(const Sand::StoryEpilogue& f,Sand::Mesh& m,Sand::Mesh& tunic,V& head,V& lip){
        using namespace Sand::SupperAct;
        const Pose p=at(f);
        Body->BoneSpaceTransforms=Neutral;
        auto Hip=Bone(TEXT("pelvis"));
        Hip.SetLocation(FVector(0,0,42));
        Put(TEXT("pelvis"),Hip);
        for(int side:{-1,1}){
            FName Foot=side>0?TEXT("foot_r"):TEXT("foot_l");
            auto sole=FTransform(Model->GetComposedRefPoseMatrix(Body->GetBoneIndex(Foot)));
            Limb(side>0?TEXT("thigh_r"):TEXT("thigh_l"),side>0?TEXT("calf_r"):TEXT("calf_l"),
                Foot,{.315f,.25f*side,float(sole.GetLocation().Z*.01)},
                {.93f,.2f*side,.65f},sole.GetRotation());
        }
        Turn(TEXT("spine_01"),p.lean,p.glance*.2);
        Turn(TEXT("neck_01"),(p.nod-p.lean)*.42,p.glance*.5);
        auto Neck=Bone(TEXT("neck_01"));
        Neck.AddToTranslation(FVector(.33,0,.71)*p.swallow);
        Put(TEXT("neck_01"),Neck);
        Turn(TEXT("head"),(p.nod-p.lean)*.58,p.glance*.3);
        const auto Skull=Bone(TEXT("head"));
        head=stage(M(Skull.GetLocation()));
        lip=Portrait(Skull,Neck,p,m);
        auto joint=[&](FName Name){return stage(M(Bone(Name).GetLocation()));};
        const V Shoulder=joint(TEXT("upperarm_r")),Elbow=joint(TEXT("lowerarm_r"));
        const auto grip=grasp(f,p,lip,Shoulder,(Elbow-Shoulder).len(),(joint(TEXT("hand_r"))-Elbow).len());
        const Spoon& s=grip.tool;
        auto facing=[](V v){return FVector(-v.x,-v.y,v.z);};
        const FQuat R=FRotationMatrix::MakeFromXZ(facing(grip.x),facing(grip.z)).ToQuat();
        Limb(TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r"),Sand::SupperAct::actor(grip.wrist),
             {-ElbowPole.x,-ElbowPole.y,ElbowPole.z},R);
        Curves.Add(TEXT("ClaspR"),1.f);
        Curves.Add(TEXT("FoldR"),.86f);
        Curves.Add(TEXT("ClaspL"),.13f);
        Curves.Add(TEXT("FoldL"),.23f);
        Cut cut;
        auto& rig=cut.body;
        rig.origin=joint(TEXT("pelvis"));
        rig.neck=joint(TEXT("neck_01"));
        rig.head=head;
        for(int i=0;i<2;++i){
            rig.arms[i]={joint(i?"upperarm_r":"upperarm_l"),joint(i?"lowerarm_r":"lowerarm_l"),
                         joint(i?"hand_r":"hand_l")};
            cut.knees[i]=joint(i?"calf_r":"calf_l");
        }
        cut.align();
        auto& bare=rig.arms[0];
        // The hand and the rendered tunic use the very same lap.
        Cut::Panel panel;
        cut.drape(panel,p);
        const auto hold=cut.support(f,panel,(bare.shoulder-bare.elbow).len(),(bare.wrist-bare.elbow).len());
        const auto pole=Cut::LeftPole;
        const FQuat L=FRotationMatrix::MakeFromXZ(facing(hold.x),facing(hold.z)).ToQuat();
        Limb(TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l"),
             Sand::SupperAct::actor(hold.wrist),{-pole.x,-pole.y,pole.z},L);
        bare.elbow=joint(TEXT("lowerarm_l"));bare.wrist=joint(TEXT("hand_l"));
        const FTransform Left=Bone(TEXT("hand_l")),Right=Bone(TEXT("hand_r"));
        LeftHand->BoneSpaceTransforms=Body->BoneSpaceTransforms;
        Isolate(LeftHand,TEXT("hand_l"),Left,tuck(rig.arms[0]));
        Isolate(Body,TEXT("hand_r"),Right,tuck(rig.arms[1]));
        const auto Hand=Body->GetSocketTransform(TEXT("hand_r"),RTS_Component);
        const V actual=stage(M(Hand.TransformPosition(WorldPoint(Sand::CourtAct::palm(false)))));
        utensil(m,s,p.food,actual);
        cut.wear(tunic,*Cloth,panel);
#if !UE_BUILD_SHIPPING
        // The stock Supper capture is taken just after the spoon has
        // separated. Keep an additional image inside the contact window.
        if(!(Probed&4u)&&f.time>=10.81&&f.time<=11.15&&
           FParse::Param(FCommandLine::Get(),TEXT("ArenaDinerProbe"))&&
           FParse::Param(FCommandLine::Get(),TEXT("ArenaNoonCheck"))){
            Probed|=4u;
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("CP06DinerBite.png"),false,false);
            UE_LOG(LogTemp,Display,TEXT("E_DINER_BITE t=%.3f"),f.time);
        }
        const unsigned Key=f.time>=14.05?2u:f.time>=10.79?1u:0u;
        if(Key&&!(Probed&Key)&&FParse::Param(FCommandLine::Get(),TEXT("ArenaDinerProbe"))){
            Probed|=Key;
            InspectVertices(LeftHand,TEXT("hand_l"),tuck(rig.arms[0]),0,f.time);
            InspectVertices(Body,TEXT("hand_r"),tuck(rig.arms[1]),1,f.time);
        }
#endif
#if !UE_BUILD_SHIPPING
        if(FParse::Param(FCommandLine::Get(),TEXT("ArenaNoonCheck"))&&f.time>=9.50&&f.time<=12.30)
            UE_LOG(LogTemp,Display,TEXT("E_DINER t=%.3f portrait=%d lip_vertices=13,14 grip_mm=%.2f lip_mm=%.2f wrist_deg=%.2f side=%d"),
                f.time,DinerRole,1000.*(actual-s.grip).len(),1000.*(s.edge+(actual-s.grip)-lip).len(),
                360.*acosf(Sand::cap(Sand::dot((rig.arms[1].elbow-rig.arms[1].wrist).unit(),grip.z),-1,1))/Sand::Tau,
                int(FParse::Param(FCommandLine::Get(),TEXT("ArenaDinerSide"))));
#endif
    }
};
#endif
// Include next to ArmoryScene.inl. The host owns the existing Upload buffers,
// which are reused after the ordinary arena update on the game thread.
struct FStoryEpilogueScene {
    AActor* Set=nullptr;
    UProceduralMeshComponent* Figures=nullptr;
    Sand::Mesh Moving;
    unsigned Bout=0;
    static FVector Origin(){return FVector(0,0,-15200);}
    // A vacant, dedicated FPerformer supplied by the host. The gameplay
    // hero (including his physics, wounds and gear) never changes owner.
    FPerformer* Lead=nullptr;
    Sand::FacePerformance Expression;
    double LastTime=0;
#if defined(WITH_ENGINE) && WITH_ENGINE
    FEpilogueDiner Diner;
    Sand::Mesh Tunic,Broth;
    TWeakObjectPtr<UCameraComponent> Graded;
    // Reuse the arena ember material as fine, back-lit dust. The larger
    // fragments are solid geometry in section 0 and still occlude here.
    struct FVeil {
        TArray<FVector> Point,Normal;
        TArray<FVector2D> UV;
        TArray<FColor> Tint;
        TArray<int32> Triangles;
        void Draw(UProceduralMeshComponent* Part,const Sand::StoryEpilogue& Film,
                  const Sand::StoryEpilogue::Camera& Shot,Sand::V Launch,Sand::V Lips){
            using Story=Sand::StoryEpilogue;
            const float t=float(Film.time);
            const auto* Section=Part->GetProcMeshSection(2);
            const bool First=!Section||Section->ProcVertexBuffer.IsEmpty();
            const bool Flying=t>=Story::Pour&&t<9.56f,Leaving=t>=17.53f&&t<19.03f;
            const bool Steam=t>=7.81f&&t<13.89f;
            if(!Flying&&!Leaving&&!Steam){
                if(!First)Part->SetMeshSectionVisible(2,false);
                return;
            }
            const auto View=(Shot.aim-Shot.eye).unit();
            const FVector X=WorldPoint(View.right().unit());
            const FVector Y=WorldPoint(Sand::cross(View,View.right().unit()));
            Point.Reset();Tint.Reset();
            if(First){Triangles.Reset();Normal.Reset();UV.Reset();}
            auto Wisp=[&](Sand::V Position,float Width,FColor Color){
                const int I=Point.Num();
                if(First){
                    for(int J:{0,2,1,0,3,2})Triangles.Add(I+J);
                    UV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
                    for(int J=0;J<4;J++)Normal.Add(FVector::UpVector);
                }
                const FVector P=WorldPoint(Position),H=X*Width,V=Y*Width;
                Point.Append({P-H-V,P+H-V,P+H+V,P-H+V});
                for(int J=0;J<4;J++)Tint.Add(Color);
            };
            Sand::Dice Random{614};
            for(int I=0;I<208;I++){
                const float Seed=Random.roll(),A=Sand::Tau*Random.roll(),Mass=Random.roll();
                const float Phase=Flying?(t-Story::Pour-Story::Span*Seed)/(Story::Travel+.18f*(.5f-Mass)):
                    (t-17.53f-.46f*Seed)/(2.13f-.26f*Mass);
                const float U=Sand::cap(Phase);
                const float Fade=Sand::cap(U*13)*Sand::cap((1-U)*10);
                const auto P=Flying?Sand::SupperAct::ash(U,A,Seed,Launch):
                    Lips+Sand::Up*(3.22f*U)+Sand::dir(A+U*7.4f)*((.071f+.27f*Mass)*U+.02f)-
                    Story::X*(.62f*sinf(U*3));
                const float Air=sinf(U*3.141593f);
                const float Size=Flying?(.0043f+.0061f*Mass+.0070f*Air):(.005f+.016f*Mass);
                const float Light=Fade*(.54f+.46f*sinf(A+t*5))*(Flying?.56f:.82f);
                Wisp(P,Size*Fade,FColor(uint8(247*Light),uint8((Flying?182:149)*Light),
                    uint8((Flying?110:49)*Light),uint8(133*Light)));
            }
            // Fine steam rises and dissipates before it reaches the diner.
            for(int I=0;I<42;I++){
                const float Seed=Random.roll(),A=Sand::Tau*Random.roll();
                const float Age=fmodf(t*(.53f+.28f*Seed)+Random.roll(),1.f);
                const float Rise=Steam?Sand::cap(Age*6)*Sand::cap((1-Age)*2):0;
                const auto Base=Story::Bowl+Sand::dir(A)*(.157f*Seed);
                const auto P=Base+Sand::Up*(.036f+Age*.274f)+
                    Sand::V{-.057f*Age,.021f*sinf(4*Age+A+t),0};
                Wisp(P,.057f+.056f*Age,FColor(uint8(20*Rise),uint8(19*Rise),uint8(18*Rise),0));
            }
            if(First){
                Part->CreateMeshSection(2,Point,Triangles,Normal,UV,Tint,TArray<FProcMeshTangent>(),false);
                Part->SetMaterial(2,LoadObject<UMaterialInterface>(nullptr,
                    TEXT("/Game/BBAEBIUS/Generated/M_Cinders.M_Cinders")));
            }else{
                Part->SetMeshSectionVisible(2,true);
                Part->UpdateMeshSection(2,Point,Normal,UV,Tint,TArray<FProcMeshTangent>());
            }
        }
    } Veil;
    TOptional<FPostProcessSettings> PreviousLook;
    int PreviousBeat=-1;
    UPointLightComponent* Hearth=nullptr;
    // Unroll the body's and arms' grids once. The host leaves supplied
    // UVs intact on subsequent updates to a fixed-size section.
    template<class Runtime>
    void Dress(Runtime& Host){
        using namespace Sand::SupperAct;
        const bool first=!Figures->GetProcMeshSection(1);
        Host.Upload(Figures,1,Tunic);
        if(!first)return;
        if(auto* cloth=ArenaFinish(TEXT("M_ClothShade"))){
            auto* dye=UMaterialInstanceDynamic::Create(cloth,Figures);
            dye->SetVectorParameterValue(TEXT("Variation"),FLinearColor(3.3f,3.2f,3.2f));
            Figures->SetMaterial(1,dye);
        }else if(auto* flat=ArenaFinish(TEXT("M_ArenaVertex")))Figures->SetMaterial(1,flat);
        TArray<FVector2D> uv;
        uv.Reserve(Tunic.size);
        auto grid=[&](int cols,int rows,float width,float length){
            auto put=[&](int i,int j){uv.Emplace(width*i/cols,length*j/rows);};
            for(int j=0;j<rows;++j)for(int i=0;i<cols;++i){
                put(i,j+1);put(i+1,j+1);put(i+1,j);
                put(i,j+1);put(i+1,j);put(i,j);
            }
        };
        grid(Cut::Width,Cut::Rows,1.5f,1.25f);
        for(int i=0;i<2;++i)grid(Wool::Sides,Wool::Length,.5f,.68f);
        // Short courses and diamonds use a local repeat. Never project
        // from the first pose, which can be any frame after a seek.
        auto tile=[&](float u,float v,float w,float h){
            uv.Emplace(u,v);uv.Emplace(u+w,v);uv.Emplace(u+w,v+h);
            uv.Emplace(u,v);uv.Emplace(u+w,v+h);uv.Emplace(u,v+h);
        };
        const int capStart=Tunic.size-2*Wool::Sides*5*6;
        while(uv.Num()<capStart)tile(0,0,.024f,.009f);
        for(int arm=0;arm<2;++arm)for(int i=0;i<Wool::Sides;++i)for(int j=0;j<5;++j)
            tile(i*.50f/Wool::Sides,-j*.028f,.50f/Wool::Sides,-.028f);
        check(uv.Num()==Tunic.size);
        Figures->UpdateMeshSection(1,Host.Points,Host.Normals,uv,Host.Colors,TArray<FProcMeshTangent>());
    }
    UProceduralMeshComponent* Jug=nullptr;
#endif
    void Close(){
#if defined(WITH_ENGINE) && WITH_ENGINE
        Diner=FEpilogueDiner{};
        Jug=nullptr;Tunic.size=Broth.size=0;
        if(auto* Camera=Graded.Get();Camera&&PreviousLook.IsSet()){
            Camera->PostProcessSettings=PreviousLook.GetValue();
        }
        PreviousLook.Reset();PreviousBeat=-1;Hearth=nullptr;
        Graded.Reset();
#endif
        if(Lead){
            if(Lead->Skin)Lead->Skin->GetOwner()->Destroy();
            *Lead=FPerformer{};
            Lead=nullptr;LastTime=0;Expression.reset(0);
        }
        if(Set)Set->Destroy();
        Set=nullptr;Figures=nullptr;Bout=0;Moving.size=0;
    }
    bool Build(UWorld* World){
        Set=World->SpawnActor<AActor>();
        if(!Set){Close();return false;}
        auto* Root=NewObject<USceneComponent>(Set);
        Set->SetRootComponent(Root);
        Root->RegisterComponent();
        Root->SetWorldLocation(Origin());
        Sand::Mesh StaticSet;
        Sand::StoryEpilogue::buildSet(StaticSet);
#if defined(WITH_ENGINE) && WITH_ENGINE
        Sand::SupperAct::courtyard(StaticSet);
#endif
        const auto Seat=Sand::SupperAct::Seat;
        StaticSet.rod(Seat+Sand::Up*.264f,Seat+Sand::Up*.30f,.224f,.223f,0x634735,32);
        for(float x:{-.139f,.139f})for(float y:{-.128f,.128f}){
            Sand::V P=Seat+Sand::V{x,y,0};
            StaticSet.rod(P,P+Sand::Up*.27f,.026f,.032f,0x4b3026,10);
        }
        if(!ForumPiece(Root,StaticSet)){Close();return false;}
#if defined(WITH_ENGINE) && WITH_ENGINE
        if(!Diner.Bind(Set,Root)){
            UE_LOG(LogTemp,Warning,TEXT("E_DINER missing Headland rig, keeping subtitles and set"));
            if(Diner.LeftHand)Diner.LeftHand->DestroyComponent();
            if(Diner.Face)Diner.Face->DestroyComponent();
            if(Diner.Body)Diner.Body->DestroyComponent();
            Diner=FEpilogueDiner{};
            Lead=nullptr;
        }
#endif
        auto Lamp=[&](FVector Position,FLinearColor Tint,float Lumens,float Radius,float Size,bool Shadow){
            auto* L=NewObject<UPointLightComponent>(Set);
            L->SetupAttachment(Root);
            L->SetRelativeLocation(Position);
            L->SetIntensityUnits(ELightUnits::Lumens);
            L->SetLightColor(Tint);
            L->SetIntensity(Lumens);
            L->SetAttenuationRadius(Radius);
            L->SetSourceRadius(Size);
            L->SetCastShadows(Shadow);
            L->RegisterComponent();return L;
        };
        // A warm grazing edge on the bronze against a cool arcade. The
        // street below is lit by the last sunlight and the hearth.
        Lamp(FVector(-785,125,765),FLinearColor(1,.54f,.25f),2210,620,54,true);
        Lamp(FVector(-497,-121,701),FLinearColor(1,.80f,.63f),1150,492,74,true);
#if defined(WITH_ENGINE) && WITH_ENGINE
        Lamp(FVector(121,-119,196),FLinearColor(1,.58f,.26f),810,346,44,true);
        Lamp(FVector(-63,134,176),FLinearColor(.79f,.87f,1),501,361,61,false);
        Hearth=Lamp(FVector(19,10,34),FLinearColor(1,.47f,.171f),55,182,20,false);
#endif
        Lamp(FVector(-286,254,572),FLinearColor(.39f,.54f,1),2340,1342,143,false);
        return true;
    }
    void PoseLead(UWorld* World,const Sand::StoryEpilogue& Film,float Speech){
        using Story=Sand::StoryEpilogue;
        const float Delta=Sand::cap(float(Film.time-LastTime),0,.10f);
        LastTime=Film.time;
        const float Follow=Film.phase(5.65f,.59f)-Film.phase(18.82f,1.07f);
        const float Surprise=Film.phase(5.91f,.21f)-Film.phase(6.43f,.61f);
        const float Apology=Film.phase(19.39f,.76f);
        Sand::Fighter Stand;
        Stand.p=Story::Top-Sand::Up*152.f;
        Stand.face=Sand::dir(-.07f+.23f*Follow+.15f*Surprise-.084f*Apology);
        Lead->Update(World,Stand,-1,float(Film.time),Delta,true,0);
        if(Lead->Sword)Lead->Sword->SetVisibility(false,true);
        if(Lead->Shield)Lead->Shield->SetVisibility(false,true);
        // CastMotion's signet constraint places the right grasp at
        // (42.3, 9.1, 103.69+SealLift) cm. Pivot the urn about that palm.
        Lead->Pose->Oath=.52f-.30f*Follow+.27f*Apology;
        Lead->Pose->SealHand=1;
        Lead->Pose->SealLift=15.31f+21*Film.lift()-5.6f*Apology;
        Sand::FaceInput Look;
        Look.lookUp=-.55f+.28f*Follow+.46f*Surprise-.36f*Apology;
        Look.lookRight=.16f*Follow;
        Look.effort=.12f+.43f*Surprise+.19f*Apology;
        const auto Face=Expression.update(Delta,Look);
        Lead->Skin->SetMorphTarget(TEXT("BlinkL"),Face.blinkL);
        Lead->Skin->SetMorphTarget(TEXT("BlinkR"),Face.blinkR);
        Lead->Skin->SetMorphTarget(TEXT("ActCrease"),Face.crease);
        Lead->Skin->SetMorphTarget(TEXT("JawOpen"),Sand::cap(Face.jawOpen+.70f*Speech+.17f*Surprise));
        Lead->Skin->SetMorphTarget(TEXT("ActCheek"),Face.cheek);
        Lead->Skin->SetMorphTarget(TEXT("ActNose"),Face.nose);
        Lead->Skin->SetMorphTarget(TEXT("ClaspR"),1);
        Lead->Skin->SetMorphTarget(TEXT("ClaspL"),0);

#if defined(WITH_ENGINE) && WITH_ENGINE
        if(!Jug){
            Sand::Mesh Pot;
            Sand::SupperAct::ewer(Pot);
            Jug=ForgePart(Lead->Skin,TEXT("hand_r"),Pot);
        }
        // Keep the pivot on the real hand during tick latency, jumps and
        // holds. Only the rotation changes relative to its grasp.
        Jug->SetRelativeLocationAndRotation(WorldPoint(Sand::CourtAct::palm(false)),
            FQuat(FVector::RightVector,1.82*Film.tilt()));
#endif
    }
    template<class Runtime>
    bool Frame(UWorld* World,AArenaView* View,Runtime& Host,const Sand::Game& G,
               const Sand::StoryEpilogue& Film,float Aspect=16.f/9,FPerformer* Vacant=nullptr){
        if(!Film.active()||!World||!View||G.boutId!=Film.bout){Close();return false;}
        if(Set&&(!Film.won||Bout!=Film.bout))Close();
        auto Launch=Sand::StoryEpilogue::flight(0);
        Sand::V Head{.63f,0,1.08f},Lip=Head+Sand::V{-.115f,0,-.018f};
        if(Film.won){
            if(!Set&&Vacant&&!Vacant->Skin&&!Vacant->Extra)Lead=Vacant;
            if(!Set){
                if(!Build(World))return false;
                Bout=Film.bout;
            }
            // No legacy stand-in mesh in the live scene. The static set,
            // rig, jug and moving section each have exactly one owner.
            Moving.size=0;
            float Speech=0;
#if defined(WITH_ENGINE) && WITH_ENGINE
            Speech=Host.Track.farewell(Film.time);
            if(Hearth)Hearth->SetIntensity(31.f+5.f*sinf(8.4f*float(Film.time))+
                                         4.f*sinf(21.f*float(Film.time)));
#endif
            if(Lead)PoseLead(World,Film,Speech);
#if defined(WITH_ENGINE) && WITH_ENGINE
            if(Jug)Launch=FEpilogueDiner::M(Jug->GetComponentTransform().TransformPosition(
                FVector(22.5,-20,0))-Origin());
            Tunic.size=0;
            if(Diner.Body)Diner.Perform(Film,Moving,Tunic,Head,Lip);
#endif
            Sand::SupperAct::grains(Moving,float(Film.time),Launch,Lip);
            if(!Figures){
                Figures=ForumPiece(Set->GetRootComponent(),Moving);
                if(!Figures){Close();return false;}
            }else Host.Upload(Figures,0,Moving);
#if defined(WITH_ENGINE) && WITH_ENGINE
            if(Tunic.size)Dress(Host);
            const bool Cook=Film.time>=6.7&&Film.time<19.05;
            const bool Plated=Figures->GetProcMeshSection(3)!=nullptr;
            if(Cook){
                Sand::SupperAct::porridge(Broth,float(Film.time));
                Host.Upload(Figures,3,Broth);
                if(!Plated)Figures->SetMaterial(3,ArenaFinish(TEXT("M_ArenaVertex")));
            }
            if(Plated||Cook)Figures->SetMeshSectionVisible(3,Cook);
#endif
        }
        bool Side=false;
#if defined(WITH_ENGINE) && WITH_ENGINE && !UE_BUILD_SHIPPING
        Side=FParse::Param(FCommandLine::Get(),TEXT("ArenaDinerSide"));
#endif
        const auto Cut=Sand::SupperAct::sequence(Film,G,Head,Lip);
        auto Shot=Side?Sand::SupperAct::inspect(Film,G,Head,Side):Cut.camera;
#if defined(WITH_ENGINE) && WITH_ENGINE && !UE_BUILD_SHIPPING
        if(Film.won&&(Film.shot()==Sand::StoryEpilogue::Supper||Film.shot()==Sand::StoryEpilogue::Plea)&&
           FParse::Param(FCommandLine::Get(),TEXT("ArenaDinerWide"))){
            Shot.eye={-1.92f,-.50f,1.38f};Shot.aim={.45f,0,.62f};Shot.lens=55;
        }
#endif
        FVector Eye=WorldPoint(Shot.eye);
        if(Film.won)Eye=Origin()+Eye;
        auto* Camera=View->GetCameraComponent();
        Camera->SetFieldOfView(Sand::SupperAct::fov(Shot.lens,Aspect));
        auto& Post=Camera->PostProcessSettings;
#if defined(WITH_ENGINE) && WITH_ENGINE
        if(!Graded.IsValid()){
            Graded=Camera;
            PreviousLook.Emplace(Post);
        }
        if(Film.won){
            Veil.Draw(Figures,Film,Shot,Launch,Lip);
            const bool fast=Host.Graphics.Preset==Host.Graphics.Fast||Host.Graphics.IsLite();
            const bool street=Cut.beat>=Sand::SupperAct::Edit::Broth&&Cut.beat<=Sand::SupperAct::Edit::Escape;
            const auto& Original=PreviousLook.GetValue();
            Post.bOverride_ColorContrast=true;
            Post.ColorContrast=Original.ColorContrast;
            Post.ColorContrast.W+=(fast?.052f:.163f);
            Post.bOverride_ColorSaturation=true;
            Post.ColorSaturation=FVector4(1.02f,1.f,.98f,street?.86f:.84f);
            Post.AutoExposureBias=(fast?-.15f:-.34f)-(street?.022f:.52f);
            Post.bOverride_DepthOfFieldSensorWidth=true;
            Post.bOverride_DepthOfFieldMinFstop=true;
            Post.DepthOfFieldSensorWidth=36.f;
            Post.DepthOfFieldMinFstop=1.4f;
            Post.DepthOfFieldFocalDistance=FMath::Max(20.f,Cut.depth()*100);
            Post.DepthOfFieldFstop=Cut.aperture;
        }else Post.AutoExposureBias=.19f;
#else
        Post.AutoExposureBias=Film.won?-.42f:.19f;
#endif
        Post.VignetteIntensity=Film.won?.45f:.60f;
        View->GateOffset=FVector2D::ZeroVector;
#if defined(WITH_ENGINE) && WITH_ENGINE
        PlaceArenaCamera(World->GetFirstPlayerController(),View,Eye,WorldPoint(Shot.aim-Shot.eye).Rotation(),
                         PreviousBeat!=int(Cut.beat));
        PreviousBeat=int(Cut.beat);
#else
        View->SetActorLocationAndRotation(Eye,WorldPoint(Shot.aim-Shot.eye).Rotation());
#endif
        return true;
    }
    // Bind the existing DrawHUD rectangle and Korean typeface callbacks.
    template<class Shade,class Text>
    void Caption(const Sand::StoryEpilogue& Film,Shade darken,Text line)const{
        if(!Film.active())return;
        if(Film.fade()>0)darken(Film.fade());
        if(const auto* Words=Film.subtitle())line(Words);
    }
};
#endif
