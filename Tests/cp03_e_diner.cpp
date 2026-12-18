#define BBAEBIUS_SUPPER_MATH_ONLY
#include "../Source/BBAEBIUS/StoryEpilogueScene.inl"
#include <cassert>
#include <cstdio>
#include <memory>
#include <vector>

using namespace Sand;
using namespace Sand::SupperAct;

static V pitch(V v,float a){
    return {v.x*cosf(a)+v.z*sinf(a),v.y,v.z*cosf(a)-v.x*sinf(a)};
}
static float margin(Film::Camera c,float aspect,V p){
    const V forward=(c.aim-c.eye).unit(),side=forward.right().unit();
    const V vertical=cross(forward,side);
    const float width=dot(p-c.eye,forward)*tanf(fov(c.lens,aspect)*Tau/720);
    assert(width>0);
    return 1-fmaxf(fabsf(dot(side,p-c.eye)/width),fabsf(aspect*dot(vertical,p-c.eye)/width));
}
static void finiteMesh(const Mesh& m){
    assert(m.size>0&&m.size%3==0);
    for(int i=0;i<m.size;++i){
        const auto& v=m.data[i];
        assert(std::isfinite(v.p.len())&&std::isfinite(v.n.len()));
        assert(v.n.len()>.99f&&v.n.len()<1.01f);
    }
}
int main(){
    Game g;
    Film f;
    f.live=f.won=true;
    Mesh vessel;
    ewer(vessel);
    finiteMesh(vessel);
    assert(vessel.size<15000);
    for(int i=0;i<=100;i++){
        const float a=1.82f*i/100;
        const V pivot=CourtAct::palm(false);
        for(int k=0;k<2;k++){
            const V p=pivot+pitch(Film::X*(k?.061f:-.061f),a);
            assert(fabsf((p-pivot).len()-.061f)<.00001f);
        }
        const V lip=Film::Top+V{.36f,-.14f,1.38f}+pitch(Up*.225f,a);
        assert((ash(0,a,.31f,lip)-lip).len()<.00001f);
        assert((ash(1,a,.99f,lip)-Film::Bowl).len()<.10f);
    }
    for(V target:{V{},V{.03f,0,0},V{.7f,0,0},V{0,0,2},V{0,.33f,-.13f}}){
        const auto arm=solve({},.31f,.27f,target,Up);
        assert(fabsf(arm.mid.len()-.31f)<.0001f&&fabsf((arm.end-arm.mid).len()-.27f)<.0001f);
    }
    auto cloth=std::make_unique<Court::RoyalCloth>();
    Mesh mesh;
    int topology=0;
    float worstGrip=0,minMargin=1,lipError=0,highestStep=0,rimClear=1,before=1;
    const Court::RoyalCloth::Rig reference;
    for(int hz:{30,60,120})for(int speed:{1,4}){
        int count=0,touch=0;
        std::vector<V> palms;
        for(int direction:{1,-1}){
            V last{};
            const int n=hz*speed*13;
            for(int k=0;k<=n;++k){
                int index=direction>0?k:n-k;
                f.time=8.25+double(index)/(hz*speed);
                const auto p=at(f);
                assert(p.jaw>=0&&p.jaw<=1&&p.blink>=0&&p.blink<=1);
                const V base{0,0,.59f};
                const V head=stage(base+pitch(reference.head,p.lean)+Up*(.0071f*p.swallow));
                const V jaw=pitch({.1125f,0,-.0155f-.0084f*p.jaw},p.nod);
                const V lip=head+V{-jaw.x,-jaw.y,jaw.z};
                const auto s=spoon(f,p,lip);
                const V shoulder=stage(base+pitch(reference.arms[1].shoulder,p.lean));
                const auto arm=solve(shoulder,.310f,.315f,s.wrist(),{.17f,-.8f,-1});
                const V actual=arm.end+s.palm();
                const float grip=(actual-s.grip).len();
                worstGrip=fmaxf(worstGrip,grip);
                assert(fabsf(dot(s.handZ(),s.axis))<.0001f);
                assert((stage(actor(s.wrist()))-s.wrist()).len()<.0001f);
                if(k)highestStep=fmaxf(highestStep,(last-actual).len()*hz*speed);
                last=actual;
                if(direction>0)palms.push_back(actual);
                else assert((actual-palms[index]).len()<.000001f);
                if(f.time>=9.57&&f.time<9.65){
                    assert(s.edge.z<Film::Bowl.z&&s.edge.len()>.50f);
                    ++count;
                }
                if(f.time>=10.81&&f.time<=11.15){
                    assert(p.jaw>.065f);
                    lipError=fmaxf(lipError,(s.edge+(actual-s.grip)-lip).len());
                    ++touch;
                }
                if(f.shot()==Film::Plea)
                    before=fminf(before,margin(f.camera(g),16.f/9,head+Up*.17f));
                if(f.shot()==Film::Plea||f.shot()==Film::Supper||
                   (f.shot()==Film::Release&&f.time<=18.35)){
                    auto shot=frame(f,g,head);
                    for(float aspect:{16.f/9,21.f/9,2560.f/1080})
                        for(V q:{head+Up*.17f,lip,actual,s.edge,V{.51f,.04f,.48f}})
                            minMargin=fminf(minMargin,margin(shot,aspect,q));
                }
                if(hz==120&&speed==1&&k%5==0){
                    mesh.size=0;
                    utensil(mesh,s,p.food,actual);
                    for(int j=0;j<mesh.size;++j){
                        V q=mesh.data[j].p;
                        const float r=sqrtf(q.x*q.x+q.y*q.y);
                        if(r>.251f&&r<.292f)rimClear=fminf(rimClear,q.z-.567f);
                    }
                    auto rig=reference;
                    rig.arms[1]={shoulder,arm.mid,arm.end};
                    sleeves(mesh,*cloth,rig);
                    grains(mesh,float(f.time),Film::flight(0),lip);
                    finiteMesh(mesh);
                    if(!topology)topology=mesh.size;
                    assert(topology==mesh.size);
                }
            }
        }
        assert(touch>0&&count>0);
    }
    f.time=11.31;assert(at(f).swallow>.98f);
    f.time=14.3;assert(at(f).belly>.08f);
    f.time=17.60;assert(at(f).belch>.96f);
    f.time=18.60;assert(at(f).breath>.55f);
    std::printf("Diner 30/60/120 Hz, normal/quarter, forward/reverse: grip %.3f mm, edge %.3f mm, "
        "margin %.3f -> %.3f, rim %.1f mm, speed %.2f m/s, %d vertices\n",
        worstGrip*1000,lipError*1000,before,minMargin,rimClear*1000,highestStep,topology);
    std::fflush(stdout);
    assert(worstGrip<.003f&&lipError<.0005f);
    assert(minMargin>.12f&&minMargin>before+.05f&&rimClear>.001f&&highestStep<2.5f);
}
