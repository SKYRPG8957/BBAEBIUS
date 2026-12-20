#pragma once
#include "ArenaWear.h"

namespace Sand {
// Fitted around the portrait, in millimetres relative to the head socket.
// Only write metres to Mesh. Uncapped sections leave the head cavity open.
struct ArenaHelm {
    Mesh& m;
    School kit;
    bool champion;
    Tint shell,rim,fibre;
    int fringe=-1;
    static float ease(float x){x=cap(x);return x*x*(3-2*x);}
    static float wave(float t){return sinf(.5f*Tau*t);}
    static V radial(float a){return {cosf(a),sinf(a),0};}
    bool closed()const{return kit==School::Murmillo||kit==School::Secutor;}
    bool soft()const{return kit==School::Retiarius||kit==School::Slinger;}
    struct Point {V p,n;};
    void put(Point a,Tint c){m.put(a.p*.001f,a.n,c);}
    void tri(Point a,Point b,Point c,Tint col){
        const V n=cross(b.p-a.p,c.p-a.p);
        if(dot(n,a.n+b.n+c.n)<0){const Point tmp=b;b=c;c=tmp;}
        put(a,col);put(b,col);put(c,col);
    }
    void quad(Point a,Point b,Point c,Point d,Tint col){
        tri(a,b,c,col);tri(a,c,d,col);
    }
    void flat(V a,V b,V c,V d,Tint col){
        const V n=cross(c-a,d-b).unit();
        quad({a,n},{b,n},{c,n},{d,n},col);
    }
    template<class Path> void patch(int cols,int rows,Tint col,Path fn,float side=1){
        constexpr int maxColumns=96;
        if(cols<1||cols>maxColumns||rows<1)return;
        Point last[maxColumns+1];
        for(int j=0;j<=rows;++j){
            const float v=float(j)/rows;
            Point left{},prior{};
            for(int i=0;i<=cols;++i){
                const float u=float(i)/cols;
                const float e=.0025f;
                V du=fn(cap(u+e),v)-fn(cap(u-e),v),dv=fn(u,cap(v+e))-fn(u,cap(v-e));
                const Point p={fn(u,v),cross(du,dv).unit()*side};
                if(i&&j)quad(prior,last[i],p,left,col);
                if(j)prior=last[i];
                left=last[i]=p;
            }
        }
    }
    // Rolled borders, not capped cylinders between every pair of samples.
    template<class Path> void cord(int count,float radius,Tint col,Path fn,V guide=Up){
        constexpr int sides=6;
        Point prev[sides+1];
        for(int i=0;i<=count;++i){
            const float t=float(i)/count;
            const V p=fn(t),w=(fn(t+.001f)-fn(t-.001f)).unit();
            const V a=cross(guide,w).unit(),b=cross(w,a);
            Point start{},last{};
            for(int k=0;k<=sides;++k){
                const float q=Tau*k/sides;
                const V n=a*cosf(q)+b*sinf(q);
                const Point pt={p+n*radius,n};
                if(i&&k)quad(start,prev[k],pt,last,col);
                if(i)start=prev[k];
                prev[k]=last=pt;
            }
        }
    }
    void boss(V p,V n,float r,Tint col,int count=12){
        const V a=cross(fabsf(n.z)>.87f?V{1,0,0}:Up,n).unit(),b=cross(n,a);
        const Point centre={p+n*(.56f*r),n};
        Point edge{},end{};
        for(int k=0;k<=count;++k){
            const float t=Tau*k/count;
            const V d=a*cosf(t)+b*sinf(t);
            const Point u={p+d*r-n*(.24f*r),d},v={p+d*(.79f*r)+n*(.31f*r),(n+d*.77f).unit()};
            if(k){quad(edge,u,v,end,col);tri(end,v,centre,col);}
            edge=u;end=v;
        }
    }
    float brow(float a)const{return 87+8*cosf(a)-3*sq(sinf(a));}
    float peak()const{return soft()?181.f:kit==School::Secutor?204.f:191.f;}
    V crown(float a,float t,float offset=0)const{
        const float r=cosf(t*.25f*Tau),h=sinf(t*.25f*Tau);
        const float rib=kit==School::Secutor?0:(soft()?1.f:2.f)*sq(cosf(8*a+.5f*h))*wave(t)*r;
        const float z=brow(a)+(peak()-brow(a))*h;
        return {5+(135*r+rib+offset)*cosf(a),(110*r+rib+offset)*sinf(a),z};
    }
    void bowl(){
        constexpr int sectors=64;
        patch(sectors,9,shell,[&](float u,float v){return crown(Tau*u,.966f*v);});
        for(int i=0;i<sectors;++i){
            const Point top={{5,0,peak()},Up};
            tri({crown(Tau*i/sectors,.966f),Up},{crown(Tau*(i+1)/sectors,.966f),Up},top,shell);
        }
        // Compressed lining, a rolled lower lip and a belt of hammered bosses.
        patch(sectors,3,soft()?fibre:Leather,[&](float u,float v){
            return crown(Tau*u,0,1.4f+2*wave(v))+Up*(v*18-12);
        });
        for(float h:{-10.f,6.f})cord(sectors,soft()?1.8f:2.1f,soft()?Leather:rim,
            [&](float t){return crown(Tau*t,0,2)+Up*h;});
        if(!soft()&&kit!=School::Secutor){
            for(int i=0;i<16;++i){
                const float a=Tau*i/16;
                boss(crown(a,0,3.4f)-Up*2,radial(a),i%4?3.f:5.f,Gilt,10);
            }
        }
        if(soft()){
            const bool folded=kit==School::Slinger;
            // Uneven laps in the woven band. The lighter kit has no metal
            // cheek pieces. Wrap the crown higher on the slinger.
            for(int j=0;j<(folded?5:2);++j){
                const float k=folded?.117f:.09f;
                const Tint thread=folded?(j%2?0x956039:0x805039):shade(fibre,j?.80f:1.f);
                patch(64,4,thread,[&](float u,float v){
                    const float a=Tau*u;
                    const float q=.031f+k*(j+v)+(.023f+.008f*j)*sinf(2*a+.68f*j);
                    V p=crown(a,q,4);
                    const V n=(radial(a)*cosf(1.57f*q)+Up*sinf(1.57f*q));
                    return p+n*(1.1f*sinf(10*a+2*v)+3.8f*wave(v)+.9f*sinf(10*v));
                });
            }
            const float seam=folded?-1.08f:1.39f;
            const V clasp=crown(seam,.068f,7);
            boss(clasp,radial(seam),11,Leather,14);
            boss(clasp+radial(seam)*5,radial(seam),6,Brass,12);
            for(int i=0;i<2;++i){
                const float a=3.94f+.19f*i;
                patch(5,10,fibre,[&](float u,float v){
                    const float q=a+.19f*u+.06f*sinf(4*v+i);
                    return crown(q,0,10+13*v+3*wave(2*u))-Up*(v*(91+29*i)+7*wave(u));
                });
            }
            boss(crown(4,0,11)+Up*3,radial(4),13,Leather);
        }
    }
    V brim(float a,float t)const{
        const bool wide=kit==School::Murmillo;
        const float w=wide?1.f:kit==School::Hoplomachus?.79f:.62f;
        const float outer=50*w*t,fold=sinf(a)*sinf(a);
        V p=crown(a,0,-8+outer);
        p.z+=16-(7+9*fold)*t-10*t*t*(1-cosf(a))-(wide?8:4)*sq(t)*fold;
        return p;
    }
    void shelf(){
        if(soft()||kit==School::Secutor||kit==School::Open)return;
        for(int s:{-1,1}){
            patch(64,s==1?4:2,s==1?shell:Dark,[&](float u,float v){
                return brim(Tau*u,v)-Up*(s<0?3.8f:0);
            },float(-s));
        }
        cord(64,3.4f,rim,[&](float u){return brim(u*Tau,1)-Up*1.9f;});
        cord(64,1.4f,Brass,[&](float u){return brim(u*Tau,.74f)+Up*.25f;});
    }
    // Leading edge curves around the orbit and then under the cheekbone.
    // The upper hinge is set on the rolled brow. The back cups the ear.
    V cheek(float side,float u,float v,float d=0)const{
        const float l=.51f+.49f*ease((v-.26f)*2.05f)-.15f*ease((v-.77f)*5)+.10f*ease(1-7*v);
        const float r=2.04f+.15f*wave(v)-.64f*ease(1-3*v);
        const float a=side*(l+(r-l)*u);
        const float base=-49+32*u-8*wave(u);
        const float width=1-(.17f-.09f*u)*ease((.52f-v)*2);
        const float relief=(closed()?1:3)*wave(u)*wave(v)+d;
        return {5+(135*width+relief)*cosf(a),(110*width+relief)*sinf(a),
            base+(brow(a)+9-base)*v};
    }
    void cheeks(){
        if(soft())return;
        // Sweep the back edge into the nape instead of leaving a plate
        // suspended off either side of the head.
        auto tail=[&](float u,float v){
            const V p=cheek(1,1,v);
            const float f=(p.x-5)/135,g=p.y/110;
            const float start=atan2f(g,f),a=start+u*(Tau-2*start);
            const float k=wave(u),h=sq(1-v),r=sqrtf(f*f+g*g);
            const float flare=(1-r)*k+(.11f*h+.025f*wave(v))*k;
            return V{5+135*(r+flare)*cosf(a),110*(r+flare)*sinf(a),
                p.z+v*(brow(a)-brow(start))+h*10*k};
        };
        patch(28,14,shell,tail);
        cord(28,2.75f,kit==School::Secutor?shell:rim,[&](float u){return tail(u,0);});
        for(float s:{-1.f,1.f}){
            patch(14,14,shell,[&](float u,float v){return cheek(s,u,v);},s);
            if(kit==School::Secutor)continue;
            auto border=[&](float u,float v){return cheek(s,u,v,.6f);};
            cord(14,2.6f,rim,[&](float v){return border(0,v);},{0,s,0});
            cord(11,2.2f,rim,[&](float v){return border(1,v*.784f);},{0,s,0});
            const V pin=border(1,.784f);
            boss(pin,V{pin.x,pin.y,0}.unit(),7,rim,10);
            cord(14,2.6f,rim,[&](float u){return border(u,0);});
            patch(6,10,kit==School::Thraex?Brass:Dark,[&](float u,float v){
                return cheek(s,.13f+.62f*u,.09f+.52f*v,1+2*wave(v)*wave(u));
            },s);
            // Embossed lyre and rivets along the return.
            for(float bend:{-.24f,.24f})
                cord(10,1.45f,rim,[&](float v){
                    return cheek(s,.42f+bend*(.06f+.77f*wave(v)),.118f+.446f*v,3.3f);
                },{0,s,0});
            for(float v:{.13f,.35f,.58f}){
                const V p=cheek(s,.88f,v,.6f);
                boss(p,V{p.x,p.y,0}.unit(),3,rim,8);
            }
            const V p=cheek(s,.47f,.805f,0),n=V{p.x,p.y,0}.unit();
            boss(p,n,15,rim,20);boss(p+n*7,n,10,Dark);boss(p+n*11,n,6,champion?0x4c6657:Gilt);
        }
    }
    // Arc length and height on a convex face plate. Leave room in front
    // of the nose, pull in under the chin and bring the ends into the hinges.
    static V visor(float arc,float z,float lift=0){
        const float a=arc/115,low=ease((-z+4)/69);
        const float bridge=12*ease(1-fabsf(arc)/39)*ease((z+31)/33)*ease((96-z)/42);
        const float x=141+bridge-18*low+lift-5*ease((z-60)/42);
        const float orbit=8.1f*ease((z-6)/38)*ease((96-z)/34);
        return {x*cosf(a),(114-15*low+lift)*sinf(a),z+25*low*sq(arc/120)+orbit};
    }
    static Point face(float arc,float z,float lift=0){
        V da=visor(arc+.1f,z)-visor(arc-.1f,z),dz=visor(arc,z+.1f)-visor(arc,z-.1f);
        return {visor(arc,z,lift),cross(da,dz).unit()};
    }
    // Form each aperture through the surface, with a bevel, a dark cut
    // edge and a common outer sampling grid. No alpha masks or black dots.
    void aperture(float x,float z,int nx,int ny,float rx,float ry,bool eye){
        const int count=2*(nx+ny);
        Point prev[4];
        const float rise=eye?2.9f:1.2f;
        for(int i=0;i<=count;++i){
            const int k=i%(nx+ny);
            const float s=i>=nx+ny&&i<count?-1.f:1.f;
            const float u=s*(k<nx?2.f*k/nx-1:1);
            const float v=s*(k<nx?-1:2.f*(k-nx)/ny-1);
            const float length=sqrtf(u*u+v*v);
            const float a=x+rx*u/length,b=z+ry*v/length;
            const Point edge=face(x+3*nx*u,z+3*ny*v),lip=face(a,b,rise);
            const Point mid=face(x+(rx+rise)*u/length,z+(ry+rise)*v/length,.25f);
            const Point hole=face(a,b,-3.8f);
            if(i){
                quad(prev[0],edge,mid,prev[1],shell);
                quad(prev[1],mid,lip,prev[2],eye?(kit==School::Secutor?0x9d6737:rim):kit==School::Murmillo?Brass:shell);
                flat(prev[2].p,lip.p,hole.p,prev[3].p,Dark);
            }
            prev[0]=edge;prev[1]=mid;prev[2]=lip;prev[3]=hole;
        }
    }
    void mask(){
        if(!closed())return;
        const bool smooth=kit==School::Secutor;
        auto plate=[&](float x,float z,int nx,int ny){
            patch(nx,ny,shell,[&](float u,float v){return visor(x+6*nx*u,z+6*ny*v);});
        };
        plate(-120,78,40,4);
        for(int s:{-1,1}){
            aperture(36.f*s,51,12,9,smooth?21.f:28.f,smooth?20.5f:18.5f,true);
            plate(s>0?72.f:-120.f,24,8,9);
        }
        for(int j=0;j<3;++j)for(int i=0;i<10;++i){
            const float x=-108+24*i,z=12-24*j;
            if(smooth&&(fabsf(x)>39||j==0))plate(x-12,z-12,4,4);
            else{
                const float r=smooth?4.6f:8.f;
                aperture(x,z,4,4,r,r,false);
            }
        }
        plate(-120,-60,40,2);
        cord(40,2.65f,smooth?shell:rim,[&](float u){return visor(240*u-120,-60);});
        for(float s:{-1.f,1.f}){
            cord(22,2.4f,smooth?shell:rim,[&](float v){return visor(120*s,162*v-60);},{0,s,0});
            if(!smooth)for(float z:{38.f,63.f}){
                const Point p=face(99*s,z);
                boss(p.p,p.n,5,rim);
            }
        }
        if(!smooth){
            cord(17,2.f,rim,[&](float v){return visor(0,156*v-58,.2f);},{1,0,0});
            boss(visor(0,84,1),{1,0,0},10,rim);
        }
    }
    // Saddle of the crest follows the bowl. Only the heavy class carries
    // the tall fan. A secutor has a low, rounded ridge.
    void fin(){
        const bool tall=kit==School::Murmillo;
        const bool low=kit==School::Secutor;
        auto vane=[&](float u,float v,float s){
            const float q=.32f+2.43f*u,rise=wave(u);
            const float h=low?15+14*rise:tall?35+36*rise:19+38*rise;
            return V{5+129*cosf(q)+(low?0:12-50*u)*v,
                s*((low?7:15)-5*v+1.7f*wave(v)),86+(peak()-91)*sinf(q)+h*v};
        };
        for(float s:{-1.f,1.f}){
            patch(24,4,low?shell:Brass,[&](float u,float v){return vane(u,v,s);},s);
            if(low)continue;
            patch(24,3,champion?0x4c6657:Dark,[&](float u,float v){
                return vane(.064f+.875f*u,.17f+.67f*v,s)+V{0,s*1.4f,0};
            },s);
            for(int i=1;i<=5;++i){
                const V p=vane(i/6.f,.54f,s)+V{0,s,0};
                boss(p,{0,s,0},champion&&i==3?11.f:4.3f,rim,10);
            }
        }
        patch(24,4,low?shell:rim,[&](float u,float v){
            return vane(u,1,cosf(v*Tau*.5f))+Up*(4*wave(v));
        });
        for(float t:{0.f,1.f})
            patch(4,3,low?shell:rim,[&](float u,float v){return vane(t,v,2*u-1);},1-2*t);
        if(!tall)return;
        fringe=m.size;
        auto tuft=[&](float u,float v,float s){
            const float h=(champion?83:59)+12*wave(u)+3*sinf(147*u)*v;
            const V p=vane(u,.945f,s);
            return p+V{(8-69*u)*v,s*(2.5f*sinf(41*Tau*u+v)+v*(champion?11:4)),v*h};
        };
        for(float s:{-1.f,1.f}){
            for(int i=0;i<42;++i){
                patch(2,2,shade(fibre,i%4?.8f:1.12f),[&](float u,float v){
                    return tuft((i+u)/42,v,s);
                },s);
            }
        }
        patch(84,1,fibre,[&](float u,float v){return tuft(u,1,1-2*v);});
        for(float t:{0.f,1.f})
            patch(4,3,fibre,[&](float u,float v){return tuft(t,v,2*u-1);},1-2*t);
    }
    // A cast hooked beak with an inset eye on each side of the swept comb.
    void griffin(){
        struct Station {float x,z,width,h;};
        const Station profile[]={
            {-35,235,10,18},{-12,242,18,26},{12,254,24,35},
            {41,267,27,34},{61,267,24,32},{76,264,19,25},
            {96,265,17,16},{113,260,13,13},{123,251,9,10},
            {126,242,6,6},{123,233,2,2}};
        for(int i=0;i<10;++i){
            auto point=[&](int j,float a){
                const auto p=profile[j];
                return V{p.x,p.width*cosf(a),p.z+p.h*sinf(a)};
            };
            patch(18,2,i>=5?Gold:Brass,[&](float u,float v){
                return mix(point(i,Tau*u),point(i+1,Tau*u),v);
            });
        }
        for(float s:{-1.f,1.f}){
            boss({59,24*s,271},{0,s,0},9,Gilt);
            boss({59,27*s,271},{0,s,0},6,Dark);
            boss({60,30*s,272},{0,s,0},2.6f,Gold,8);
            cord(10,3.7f,Gilt,[&](float t){return V{27+53*t,(27-10*sq(t))*s,284+4*wave(t)-12*t};},{0,1,0});
            patch(6,8,rim,[&](float u,float v){
                return V{36-89*v+(u-.5f)*27*(1-.90f*v),s*(12+13*v+5*wave(u)),283+34*v+12*wave(v)};
            },-s);
            cord(12,3.6f,Gilt,[&](float t){return V{20-69*t,s*(18-5*t),239+45*t+14*wave(t)};},{0,1,0});
        }
    }
    void plume(float s){
        const V base={31,s*79,139};
        auto stem=[&](float v){return base+V{-115*v*v,44*s*v,157*v-23*v*v};};
        auto feather=[&](float u,float v){
            const float t=.16f+.84f*v;
            const float q=2*u-1;
            const float x=(23+3*sinf(71*v))*wave(v)+1.5f;
            return stem(t)+V{q*x,s*(5-6*fabsf(q)),q*x*t};
        };
        patch(8,18,fibre,feather,-s);
        cord(20,1.75f,Gilt,[&](float v){return feather(.5f,v);},{0,1,0});
        patch(14,4,Brass,[&](float u,float v){
            return stem(.24f*v)+V{cosf(Tau*u),sinf(Tau*u),0}*(7+3*v);
        });
        for(float v:{.12f,.22f})cord(14,2,rim,[&](float u){return stem(v)+radial(u*Tau)*10;});
    }
    void crest(){
        if(closed()||kit==School::Thraex)fin();
        if(kit==School::Thraex)griffin();
        if(kit==School::Hoplomachus){plume(-1);plume(1);}
    }
    // The old dominant-axis projection left a rectangular seam across
    // the dome. An azimuthal chart centred above the head has no wrap on
    // the worn surface. Leave the separate high crest on its planar chart.
    struct Chart {float u,v;V tangent;bool flip;};
    static Chart map(const Vertex& p){
        const V d=p.p-V{.005f,0,.048f};
        const float r=sqrtf(sq(d.x)+sq(d.y));
        const float k=.183f*(r>.000001f?atan2f(r,d.z)/r:1/fmaxf(d.z,.001f));
        const V axis=d.unit(),n=p.n;
        const V turn=(axis+Up)*(1/fmaxf(.00001f,1+axis.z));
        const V x=V{1,0,0}-turn*axis.x;
        V tangent=x-n*dot(x,n);
        if(tangent.len()<.001f)tangent=cross(V{0,1,0}-turn*axis.y,n);
        return {.48f+d.x*k,.48f+d.y*k,tangent.unit(),dot(n,axis)<0};
    }
    // Work in head space, in metres. The free tips bend towards the
    // back, leaving a thin compressed layer against the contact plane.
    // Evaluate from the rest pose every time so release is reversible.
    struct Tip { V p,n,t; };
    static Tip fold(Tip rest,V up,float plane){
        constexpr float contact=.003f,blend=.009f;
        const float depth=plane+contact-dot(rest.p,up);
        if(depth<=-blend)return rest;
        const float slip=cap(.5f+depth/(2*blend));
        const float amount=depth<blend?blend*slip*slip:depth;
        V back=V{-1,0,0}+up*up.x;
        if(back.len()<.10f)back=V{0,1,0}-up*up.y;
        const V move=up+back.unit()*.72f;
        // A small residual thickness keeps compressed triangles apart.
        const float k=.987f;
        const V p=rest.p+move*fmaxf(k*amount,depth-.0025f);
        const V t=rest.t-move*(k*slip*dot(rest.t,up));
        const V n=rest.n*(1-k*slip)+up*(k*slip*dot(rest.n,move));
        return {p,n.unit(),t.unit()};
    }
    // The local skinned face has a lower head socket than the cast portraits.
    // Centre the two apertures on its eye line, with extra room across the
    // temples. Extend the cheek plates down to the jaw below the nose.
    static void fitLocal(Mesh& mesh,int first){
        for(int i=first;i<mesh.size;++i){
            auto& v=mesh.data[i];
            const V p=v.p;
            const float below=fminf(0.f,p.z-.024f);
            const float dz=below<0?1.32f:1.f;
            // Flare behind the ears and roll the back skirt down into
            // the nape. Fade out before the eyes and crown, so the same
            // face opening remains clear when the head tips forward.
            const float ear=cap((.069f-p.x)/.102f),low=cap((.083f-p.z)/.051f);
            const float w=ease(ear)*ease(low);
            const float dx=-6*ear*(1-ear)*ease(low)/.102f;
            const float dh=-6*low*(1-low)*ease(ear)/.051f;
            const V flare={-.024f,.225f*p.y,-.019f};
            v.p=V{p.x*1.11f,p.y*1.09f,.067f+p.z+.32f*below}+flare*w;
            const V x=V{1.11f,0,0}+flare*dx;
            const V y={0,1.09f+.225f*w,0},z=V{0,0,dz}+flare*dh;
            v.n=(cross(y,z)*v.n.x+cross(z,x)*v.n.y+cross(x,y)*v.n.z).unit();
        }
    }
    static int make(Mesh& mesh,School school,int style,int gear,bool ally,int* start=nullptr,int stage=0){
        const int first=mesh.size;
        const bool issued=ArenaKit::active(gear);
        const auto dye=ArenaForge::colors(gear);
        if(issued)school=dye.helmet;
        else if(style<0){
            // The purchased shell is independent of the currently held weapon.
            switch(CampaignKit::read(gear).helm){
                case 1: school=School::Open;break;
                case 2: school=School::Hoplomachus;break;
                case 3: school=School::Murmillo;break;
                default:break;
            }
        }
        const bool chief=(gear&32)!=0&&!ally;
        const bool light=school==School::Retiarius||school==School::Slinger;
        const Tint cloth=ally?0x1e5961:school==School::Slinger?0x613523:Wine;
        const Tint base=light?0x523127:chief?0x4c6657:school==School::Hoplomachus?0x4c6657:
            school==School::Thraex?0x9d6737:style==4?Brass:Iron;
        ArenaHelm h{mesh,school,chief,base,chief?Gold:school==School::Thraex?Silver:Gilt,cloth};
        if(issued){h.shell=dye.plate;h.rim=dye.trim;h.fibre=dye.cloth;}
        h.bowl();
        if(stage<3){h.shelf();h.cheeks();h.mask();}
        ArenaWear::scar(mesh,ArenaWear::Crown,stage);
        const int count=mesh.size;
        if(stage<3){
            h.crest();
            if(issued&&ArenaKit::type(gear)==5)h.plume(1);
        }
        // The campaign cuirass also wears a helmet on the skinned hero.
        // Use the same eye line for the intact and damaged crown.
        if(style<0&&(issued||(gear&4)))fitLocal(mesh,first);
        if(start)*start=h.fringe;
        return count;
    }
};
} // namespace Sand
