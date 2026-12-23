#pragma once
#include <algorithm>
#include <cmath>

namespace Sand {
// Keeps both arms outside the chest, the belly, the head and each other.
// Component space, centimetres, life-size skeleton. The hand goal comes first:
// it is only moved when it lies inside the body. After that the elbow swings
// about the line from shoulder to wrist until upper arm and forearm are free.
// Stateless and continuous, so a moving goal never makes the elbow snap.
struct ArmClear {
    struct P3 { float x=0,y=0,z=0;
        P3 operator+(P3 o)const{return {x+o.x,y+o.y,z+o.z};}
        P3 operator-(P3 o)const{return {x-o.x,y-o.y,z-o.z};}
        P3 operator*(float s)const{return {x*s,y*s,z*s};}
        float dot(P3 o)const{return x*o.x+y*o.y+z*o.z;}
        P3 cross(P3 o)const{return {y*o.z-z*o.y,z*o.x-x*o.z,x*o.y-y*o.x};}
        float len()const{return sqrtf(dot(*this));}
        P3 unit()const{const float l=len();return l>1e-6f?*this*(1/l):P3{0,0,1};} };
    struct Joint { P3 at,x,y,z;
        P3 in(P3 p)const{p=p-at;return {p.dot(x),p.dot(y),p.dot(z)};}
        P3 turn(P3 v)const{return x*v.x+y*v.y+z*v.z;} };
    struct Arm { P3 shoulder,elbow,wrist; };
    Joint hips,chest,skull;
    float broad=1,deep=1,limb=1;   // chest and arm girth of a heavier man
    static constexpr float Skin=.6f;

    static float mix(float a,float b,float t){return a+(b-a)*t;}
    static float step(float a,float b,float x){x=std::min(1.f,std::max(0.f,(x-a)/(b-a)));return x*x*(3-2*x);}
    // Signed distance to an upright ellipse, first order, with its outward normal.
    static float ring(float x,float y,float a,float b,P3& n){
        const float u=x/a,v=y/b,f=sqrtf(u*u+v*v);
        if(f<1e-3f){n={1,0,0};return -std::min(a,b);}
        n=P3{x/(a*a*f),y/(b*b*f),0};
        const float g=n.len();n=n*(1/g);
        return std::max((f-1)/g,-std::min(a,b));
    }
    // Slices measured on the hero's skin. A clothed chest is close to an ellipse.
    float chestAt(P3 p,P3& n)const{
        const P3 q=chest.in(p);
        const float high=step(12,34,q.z),front=mix(17.f,13.6f,high)*deep,side=mix(20.5f,13.f,high)*broad;
        P3 k;float d=ring(q.x-mix(2.4f,-.8f,high),q.y,front,side,k);
        const float above=q.z-36,below=-q.z-6;
        if(above>0){d=sqrtf(std::max(0.f,d)*std::max(0.f,d)+above*above);k=(k*std::max(0.f,ring(q.x,q.y,front,side,k))+P3{0,0,above}).unit();}
        if(below>0)d=std::max(d,below);
        n=chest.turn(k);return d;
    }
    float bellyAt(P3 p,P3& n)const{
        const P3 q=hips.in(p);P3 k;
        float d=ring(q.x-2.5f,q.y,16.5f*deep,21.f*broad,k);
        const float out=std::max(q.z-20,-q.z-16);
        if(out>0)d=std::max(d,out);
        n=hips.turn(k);return d;
    }
    float headAt(P3 p,P3& n)const{
        const P3 q=skull.in(p)-P3{-2.2f,0,10.5f};
        constexpr float A=16.2f,B=14.4f,C=18.5f;
        const float f=sqrtf(q.x*q.x/(A*A)+q.y*q.y/(B*B)+q.z*q.z/(C*C));
        if(f<1e-3f){n=skull.x;return -B;}
        const P3 g{q.x/(A*A*f),q.y/(B*B*f),q.z/(C*C*f)};
        const float l=g.len();n=skull.turn(g*(1/l));return std::max((f-1)/l,-B);
    }
    // Nearest solid and the way out of it.
    float gap(P3 p,P3& n)const{
        P3 a,b,c;const float d=chestAt(p,a),e=bellyAt(p,b),f=headAt(p,c);
        if(d<=e&&d<=f){n=a;return d;}
        if(e<=f){n=b;return e;}
        n=c;return f;
    }
    float gap(P3 p)const{P3 n;return gap(p,n);}
    static float apart(P3 p,P3 a,P3 b){
        const P3 d=b-a;const float t=std::min(1.f,std::max(0.f,(p-a).dot(d)/std::max(1e-4f,d.dot(d))));
        return (p-a-d*t).len();
    }
    // Overlap of one arm in centimetres. The flesh beside the armpit always
    // touches the chest, so the upper third of the arm does not count.
    float overlap(const Arm& a,const Arm* other=nullptr)const{
        float worst=0;
        each(a,[&](P3 p,float r,float w){
            float deep2=(r-gap(p))*w;
            if(other)deep2=std::max(deep2,(r+4.f*limb-apart(p,other->elbow,other->wrist))*w);
            worst=std::max(worst,deep2);
        });
        return worst;
    }
    template<class F> void each(const Arm& a,F f)const{
        for(float t:{.55f,.75f,.92f})f(a.shoulder+(a.elbow-a.shoulder)*t,mix(5.6f,4.6f,t)*limb,step(.35f,.8f,t));
        for(float t:{.12f,.32f,.52f,.72f,.92f})f(a.elbow+(a.wrist-a.elbow)*t,mix(4.7f,3.0f,t)*limb,1.f);
    }
    // Moves a hand goal out of the body. Returns the shift.
    P3 lift(P3 wrist,float room)const{
        const P3 start=wrist;
        // A buried hand comes out in front, never through the back.
        for(int k=0;k<12;++k){
            P3 n;const float d=gap(wrist,n);if(d>=room)break;
            if(d<0)n=(n+chest.x*1.2f).unit();
            wrist=wrist+n*(room-d);
        }
        return wrist-start;
    }
    P3 elbow(const Arm& a,const Arm* other=nullptr)const{
        const float A=(a.elbow-a.shoulder).len(),B=(a.wrist-a.elbow).len();
        const P3 run=a.wrist-a.shoulder;const float D=run.len();
        if(D<1||A<1||B<1)return a.elbow;
        const P3 along=run*(1/D);
        const float X=(D*D+A*A-B*B)/(2*D),H=sqrtf(std::max(0.f,A*A-X*X));
        if(H<.4f)return a.elbow;
        const P3 centre=a.shoulder+along*X;
        P3 u=a.elbow-centre;u=u-along*u.dot(along);
        if(u.len()<1e-3f)return a.elbow;
        u=u.unit();const P3 v=along.cross(u);
        constexpr int N=48;
        float cost[N],best=1e9f;
        for(int i=0;i<N;++i){
            const float T=6.2831853f*i/N;
            const Arm trial{a.shoulder,centre+(u*cosf(T)+v*sinf(T))*H,a.wrist};
            float c=1.1f*(1-cosf(T));
            each(trial,[&](P3 p,float r,float w){
                float d=std::max(0.f,r+Skin-gap(p))*w;c+=d*d;
                if(other){d=std::max(0.f,r+4.f*limb-apart(p,other->elbow,other->wrist))*w;c+=d*d;}
            });
            cost[i]=c;best=std::min(best,c);
        }
        // A soft minimum keeps the elbow path smooth while the arm moves.
        P3 way;const float heat=.35f+.10f*best;
        for(int i=0;i<N;++i){
            const float T=6.2831853f*i/N,w=expf(-(cost[i]-best)/heat);
            way=way+(u*cosf(T)+v*sinf(T))*w;
        }
        if(way.len()<1e-4f)return a.elbow;
        // Untouched when nothing is near, so authored elbows survive.
        const float need=step(-.6f,1.f,overlap(a,other));
        const P3 to=way.unit();P3 dir=u*(1-need)+to*need;
        if(dir.len()<.2f)dir=to;
        return centre+dir.unit()*H;
    }
    static Arm bend(P3 shoulder,P3 wrist,P3 pole,float A,float B){
        const P3 d=wrist-shoulder;const float D=std::min(A+B-.3f,std::max(fabsf(A-B)+.1f,d.len()));
        const P3 n=d.unit();const float X=(D*D+A*A-B*B)/(2*D);
        pole=pole-n*pole.dot(n);
        return {shoulder,shoulder+n*X+pole.unit()*sqrtf(std::max(0.f,A*A-X*X)),shoulder+n*D};
    }
    // Full solve for a hand that may give way. An arm stretched across the
    // chest has no free elbow, so the hand eases forward by what is missing.
    Arm solve(P3 shoulder,P3 wrist,P3 pole,float A,float B,const Arm* other=nullptr)const{
        wrist=wrist+lift(wrist,3.8f*limb);
        Arm a;
        for(int k=0;k<9;++k){
            a=bend(shoulder,wrist,pole,A,B);a.elbow=elbow(a,other);
            P3 push;float worst=0;
            each(a,[&](P3 p,float r,float w){P3 n;const float d=(r-gap(p,n))*w;if(d>0){push=push+n*d;worst=std::max(worst,d);}});
            if(worst<.4f||k==8)break;
            // Out of the body and back towards the own shoulder.
            const P3 home=(shoulder-a.wrist).unit();
            wrist=a.wrist+(push.unit()+home*.45f).unit()*(worst*.8f);
        }
        return a;
    }
};
}
