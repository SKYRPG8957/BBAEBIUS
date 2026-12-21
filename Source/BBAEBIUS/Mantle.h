#pragma once
#include "Scene.h"

namespace Sand {
// World-space cloth, in metres. Lift comes from motion of the shoulders and
// the cloth resists stretch along warp, weft and bias. No gameplay state is
// derived from the solver.
struct Mantle {
    static constexpr int Width=18,Length=16;
    struct Thread { V p,previous,normal; };
    Thread grid[Length+1][Width+1]={};
    float stamp=-1;
    // The cap is the world-space top of the rear saddle bow. The rounded
    // envelope tapers away from the centre and follows the horse, not the rider.
    struct Bow {
        V top,forward;
        float setback(V p)const{
            V delta=p-top;
            float side=dot(delta,forward.right());
            float lateral=cap(1.f-16.f*side*side);
            float height=delta.z+.07f*(1-lateral);
            float above=cap((height-.016f)*6.f);
            float back=.024f-(1-lateral)*.084f-.23f*above*above;
            return cap(lateral*3)*cap((.224f-height)*14)*fmaxf(0,dot(delta,forward)+back);
        }
    } bow;
    V last;
    bool saddle=false;
    float seated=0;
    static void constrain(Thread& a,Thread& b,float length,float keep,bool fixed){
        V edge=b.p-a.p;
        float d=edge.len();
        if(d<.00001f)return;
        V delta=edge*((1.f-length/d)*keep*(fixed?1.f:.5f));
        if(!fixed)a.p=a.p+delta;
        b.p=b.p-delta;
    }
    template<class Frame,class Shoulder>
    void update(Mesh& cloth,const Frame& q,Shoulder shoulder,Tint fabric,Tint stitch,float time,bool riding=false){
        float elapsed=time-stamp;
        V travel=q.o-last;
        bool mount=saddle!=riding;
        bool reset=stamp<0||elapsed<0||elapsed>.18f||travel.len()>(mount?2.3f:.85f);
        if(!reset&&elapsed>0){
            // Carry the moving reference frame at gallop speed. Integrate just
            // the residual shoulder travel as free cloth motion.
            V carry=travel*(mount?1.f:cap(1.f-2.2f*elapsed/fmaxf(.0001f,travel.len())));
            if(carry.len()>0)for(auto& row:grid)for(auto& node:row){
                node.p=node.p+carry;
                node.previous=node.previous+carry;
            }
        }
        last=q.o;stamp=time;saddle=riding;
        seated=!riding?0.f:reset?1.f:cap(seated+elapsed*4.5f);
        V pin[Width+1];
        for(int i=0;i<=Width;i++){
            float u=float(i)/Width;
            pin[i]=shoulder(Tau*(.62f-.24f*u),.86f);
            if(reset){
                for(int j=0;j<=Length;j++){
                    float v=float(j)/Length;
                    V rest=q.at(-.268f-.015f*sinf(u*17),(.45f+.16f*v)*(u-.5f),.486f-v*.67f);
                    auto& node=grid[j][i];
                    node.p=node.previous=mix(pin[i],rest,cap(v*6));
                }
            }
        }
        int steps=reset?6:elapsed<=0?0:int(ceilf(cap(elapsed,0,.052f)*120));
        float dt=reset?1.f/120.f:steps?cap(elapsed,0,.052f)/steps:0;
        for(int step=0;step<steps;step++){
            for(int i=0;i<=Width;i++){
                auto& head=grid[0][i];
                head.p=head.previous=mix(head.p,pin[i],1.f/(steps-step));
            }
            for(int j=1;j<=Length;j++)for(int i=0;i<=Width;i++){
                auto& node=grid[j][i];
                V drift=node.p-node.previous;
                float dist=drift.len();
                drift=drift*(expf(-dt*4.1f)*fminf(1.f,dt*4.5f/fmaxf(dist,.0001f)));
                node.previous=node.p;
                float wave=sinf(time*4.f+node.p.y*3.2f-1.6f*node.p.x);
                V breeze=V{-1.41f,wave*1.19f,.36f*wave}-q.x*.51f;
                node.p=node.p+drift+(breeze-Up*9.81f)*(dt*dt);
            }
            for(int pass=0;pass<6;pass++)for(int j=1;j<=Length;j++){
                float weft=(.464f+.16f*j/Length)/Width;
                for(int k=0;k<=Width;k++){
                    int i=pass%2?k:Width-k;
                    auto& node=grid[j][i];
                    float warp=.0425f+.0026f*cosf(Tau*i/Width);
                    constrain(grid[j-1][i],node,warp,.95f,j==1);
                    if(i>0){
                        constrain(grid[j][i-1],node,weft,.78f,false);
                        constrain(grid[j-1][i-1],node,sqrtf(warp*warp+weft*weft),.45f,j==1);
                    }
                    if(i<Width)constrain(grid[j-1][i+1],node,sqrtf(warp*warp+weft*weft),.45f,j==1);
                    if(j>1)constrain(grid[j-2][i],node,warp*1.96f,.21f,j==2);
                    if(i>1)constrain(grid[j][i-2],node,weft*1.95f,.16f,false);
                    V offset=node.p-q.o;
                    float y=dot(offset,q.y),z=dot(offset,q.z);
                    float curve=.198f+.057f*cap((.59f-z)*6)-.053f*cap(y*y*11);
                    // Keep the fabric on the outside of the raised cantle.
                    if(riding)curve+=.205f*seated*cap((.46f-z)*5.f)*cap(1.32f-y*y*12.f);
                    float limit=-curve-.012f*cosf(i*1.15f+z*4);
                    if(z>-.36f&&fabsf(y)<.46f){
                        V correction=q.x*fmaxf(0,dot(offset,q.x)-limit);
                        node.p=node.p-correction;
                        if(riding)node.previous=node.previous-correction;
                    }
                    if(riding){
                        if(bow.forward.len()>.9f){
                            float separation=bow.setback(node.p)*seated;
                            V shift=bow.forward*separation;
                            node.p=node.p-shift;
                            node.previous=node.previous-shift;
                        }
                        // Saddle and horse's back approximate a convex ridge.
                        float back=cap((-dot(offset,q.x)-.14f)*4);
                        float clearance=q.o.z-.16f+.218f*back-.95f*y*y-.21f*(1.f-seated);
                        if(node.p.z<clearance){
                            node.p.z=clearance;
                            node.previous.z=fmaxf(node.previous.z,clearance);
                        }
                    }
                    node.p.z=fmaxf(node.p.z,.019f);
                }
            }
        }
        for(int j=0;j<=Length;j++)for(int i=0;i<=Width;i++){
            V w=grid[j][i==Width?i:i+1].p-grid[j][i?i-1:i].p;
            V l=grid[j==Length?j:j+1][i].p-grid[j?j-1:j][i].p;
            grid[j][i].normal=cross(w,l).unit();
        }
        for(int j=0;j<Length;j++)for(int i=0;i<Width;i++){
            Tint color=i==0||i==Width-1||j==Length-2?stitch:fabric;
            auto put=[&](int x,int y){
                const auto& node=grid[y][x];
                cloth.put(node.p,node.normal,color,float(x)/Width*1.45f,float(y)/Length*1.7f);
            };
            put(i,j);put(i+1,j);put(i+1,j+1);
            put(i,j);put(i+1,j+1);put(i,j+1);
        }
    }
};
}
