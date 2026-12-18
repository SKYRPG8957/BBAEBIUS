#define BBAEBIUS_SUPPER_MATH_ONLY
#include "../Source/BBAEBIUS/StoryEpilogueScene.inl"
#include <cassert>
#include <cstdio>
#include <memory>
#include <vector>

using namespace Sand;
using namespace Sand::SupperAct;

static V turn(V v,float pitch,float yaw){
    const V f=dir(yaw);
    return f*(v.x*cosf(pitch)+v.z*sinf(pitch))+f.right()*v.y+
        Up*(v.z*cosf(pitch)-v.x*sinf(pitch));
}
static float edgeMargin(Film::Camera c,V v,float aspect){
    const V f=(c.aim-c.eye).unit(),r=f.right().unit(),u=cross(f,r);
    const V d=v-c.eye;
    const float w=dot(d,f)*tanf(fov(c.lens,aspect)*Tau/720);
    assert(w>0);
    return 1-fmaxf(fabsf(dot(d,r)),aspect*fabsf(dot(d,u)))/w;
}
static float ray(V a,V b,V p){
    const V q=b-a;
    return (p-a-q*cap(dot(p-a,q)/dot(q,q))).len();
}
int main(){
    static_assert(DinerRole==3);
    Game g;
    Film f;
    f.won=f.live=true;
    auto cloth=std::make_unique<Wool>();
    Mesh fabric,tool;
    int count=0,touches=0,topology=0;
    float mismatch=0,angle=0,speed=0,margin=1,clear=1,rim=1,air=1,chest=0,hem=1;
    // No portrait, scan or private bind pose in this test. Sweep the
    // synthetic lip / chin heights independently of the skull transform.
    for(int hz:{30,60,120})for(int slow:{1,4})for(float size:{.91f,1.f,1.09f}){
        std::vector<V> path;
        const int n=hz*slow*12;
        V last{};
        for(int direction:{1,-1})for(int i=0;i<=n;++i){
            const int k=direction>0?i:n-i;
            f.time=8.25+double(k)/(hz*slow);
            const auto p=at(f);
            const Wool::Rig ref;
            auto local=[&](V v){return stage(Up*.59f+turn(v,p.lean,p.glance*.20f));};
            const V neck=local(ref.neck)+Up*(.0071f*p.swallow);
            const V head=neck+turn(ref.head-ref.neck,p.lean+(p.nod-p.lean)*.42f,p.glance*.70f);
            const V top=V{.105f,0,-.008f}*size,bottom=V{.108f,0,-.012f}*size;
            const CourtAct::Portrait shape{-.010f*size,-.056f*size};
            const V a=expression(13,top,shape,p),b=expression(14,bottom,shape,p);
            assert((a-top).len()<1e-6f&&b.z<=bottom.z);
            const V lip=head+turn(bite(a,b),p.nod,p.glance+Tau*.5f);
            const V shoulder=local(ref.arms[1].shoulder);
            const auto hand=grasp(f,p,lip,shoulder,.310326f,.316305f);
            const auto arm=solve(shoulder,.310326f,.316305f,hand.wrist,ElbowPole);
            const auto s=hand.tool;
            const V grip=arm.end+hand.palm();
            assert((grip-s.grip).len()<.0001f);
            assert(fabsf(dot(hand.x,hand.z))<.0001f&&dot(hand.x,s.axis)<-.999f);
            angle=fmaxf(angle,acosf(cap(dot((arm.mid-arm.end).unit(),hand.z),-1,1))*360/Tau);
            if(i)speed=fmaxf(speed,(last-grip).len()*hz*slow);
            last=grip;
            if(direction>0)path.push_back(grip);
            else assert((path[k]-grip).len()<.000001f);
            if(f.shot()==Film::Supper||f.shot()==Film::Plea){
                for(bool side:{false,true}){
                    auto view=inspect(f,g,head,side);
                    for(float ratio:{16.f/9,21.f/9,2560.f/1080})
                        for(V q:{head+Up*.172f,lip,grip,s.edge,Film::Bowl})
                            margin=fminf(margin,edgeMargin(view,q,ratio));
                    for(V q:{grip,arm.mid,arm.end,mix(arm.end,arm.mid,.5f)})
                        clear=fminf(clear,ray(view.eye,lip,q));
                }
            }
            if(f.time>=9.45&&f.time<=12.3){
                tool.size=0;
                utensil(tool,s,p.food,grip);
                float closest=1;
                for(int h=0;h<tool.size;++h){
                    const V q=tool.data[h].p;
                    closest=fminf(closest,(lip-q).len());
                    const float d=sqrtf(q.x*q.x+q.y*q.y);
                    if(d>.25f&&d<.293f)rim=fminf(rim,q.z-.567f);
                }
                if(f.time>=10.81&&f.time<=11.15){
                    mismatch=fmaxf(mismatch,closest);++touches;
                }
                if(f.time<10.41||f.time>11.51)air=fminf(air,closest);
            }
            if(hz==120&&slow==1&&direction==1&&size==1&&k%4==0){
                Cut cut;
                cut.body.origin=Seat+Up*.42f;
                cut.body.head=head;cut.body.neck=neck;
                cut.body.arms[1]={shoulder,arm.mid,arm.end};
                const V left=local(ref.arms[0].shoulder);
                auto other=solve(left,.310326f,.316305f,{.48f,.23f,.61f},{.28f,.79f,-1});
                cut.body.arms[0]={left,other.mid,other.end};
                cut.knees[0]={.356f,.213f,.469f};
                cut.knees[1]={.356f,-.213f,.469f};
                cut.align();
                fabric.size=0;cut.wear(fabric,*cloth,p);
                if(!topology)topology=fabric.size;
                assert(fabric.size==topology);
                for(int h=0;h<fabric.size;++h){
                    const auto& v=fabric.data[h];
                    assert(std::isfinite(v.p.len())&&fabsf(v.n.len()-1)<.002f);
                    if(h<12*Cut::Width*6)
                        chest=fmaxf(chest,(v.p-fabric.data[h-h%3+(h+1)%3].p).len());
                    if(h>=12*Cut::Width*6&&h<Cut::Width*Cut::Rows*6)
                        hem=fminf(hem,sqrtf(v.p.x*v.p.x+v.p.y*v.p.y));
                }
                // No uncovered strip between the cap and the sleeve.
                const int first=topology-2*Wool::Sides*5*6;
                for(int side=0;side<2;++side)for(int j=0;j<Wool::Sides;++j){
                    const int base=first+(side*Wool::Sides+j)*30;
                    assert((fabric.data[base].p-cloth->sleeves[side].at(j,0).p).len()<.00001f);
                }
            }
            ++count;
        }
    }
    std::printf("fits %d contacts %d mismatch %.4f mm wrist %.2f deg speed %.2f m/s margin %.3f "
        "clear %.3f m rim %.3f m away %.3f m chest %.3f m hem %.3f m cloth %d\n",
        count,touches,mismatch*1000,angle,speed,margin,clear,rim,air,chest,hem,topology);
    std::fflush(stdout);
    assert(touches>1000&&mismatch<.0001f&&angle<14&&speed<1.5f);
    assert(margin>.12f&&clear>.098f&&rim>.006f&&air>.05f);
    assert(chest<.115f&&hem>.296f&&topology<20000);
}
