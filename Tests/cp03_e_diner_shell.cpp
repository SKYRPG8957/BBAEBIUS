#define BBAEBIUS_SUPPER_MATH_ONLY
#include "../Source/BBAEBIUS/StoryEpilogueScene.inl"
#include <cassert>
#include <cstdio>
#include <memory>

using namespace Sand;
using namespace Sand::SupperAct;
namespace {
struct RayFace {float t=100;Tint color=0;};
RayFace first(const Mesh& mesh,V eye,V mark){
    const V ray=(mark-eye).unit();
    RayFace result;
    for(int i=0;i<mesh.size;i+=3){
        const auto* v=mesh.data+i;
        const V a=v[0].p,b=v[1].p-a,c=v[2].p-a;
        const V h=cross(ray,c),d=eye-a;
        const float det=dot(b,h);
        if(fabsf(det)<1.e-9f)continue;
        const float x=dot(d,h)/det;
        if(x<0||x>1)continue;
        const V n=cross(d,b);
        const float y=dot(ray,n)/det;
        if(y<0||x+y>1)continue;
        const float t=dot(c,n)/det;
        if(t>.01f&&t<result.t)result={t,v[0].color};
    }
    return result;
}

void valid(const Mesh& m){
    assert(m.size>0&&m.size%3==0);
    for(int i=0;i<m.size;i+=3){
        const auto* v=m.data+i;
        assert(cross(v[1].p-v[0].p,v[2].p-v[0].p).len()>1.e-10f);
        for(int j=0;j<3;++j){
            assert(std::isfinite(v[j].p.len()));
            assert(fabsf(v[j].n.len()-1)<.002f);
        }
    }
}
// A straight yoke and a pipe folded back through itself both satisfy the
// original skin and winding tests. Measure the cloth in the actor's frame.
struct FitProbe {
    float slope=1,fall=1,travel=1,fold=1,cover=1,spoon=1;
    int views=0,bites=0;
    void sample(const Film& f,const Cut& cut,const Wool& wool,const Mesh& mesh,const Grasp& hand){
        const auto& r=cut.body;
        Cut::Panel panel;
        cut.drape(panel,at(f));
        for(int side=0;side<2;++side){
            const int sign=side?1:-1;
            slope=fminf(slope,dot(panel.at(sign*Cut::Width/4,4).p-panel.at(0,4).p,r.up));
            for(int i=0;i<=5;++i)
                fall=fminf(fall,dot(panel.at(sign*i,3).p-panel.at(sign*i,5).p,r.up));
            const auto& a=r.arms[side];
            const V u=(a.elbow-a.shoulder).unit(),v=(a.wrist-a.elbow).unit();
            const auto& sleeve=wool.sleeves[side];
            float ridge=0,outer=-1;
            const int capStart=mesh.size-2*Wool::Sides*5*6;
            for(int i=0;i<Wool::Sides;++i){
                // The cap shares the moving root, including its lighting normal.
                const auto& seam=mesh.data[capStart+(side*Wool::Sides+i)*30];
                assert((seam.p-sleeve.at(i,0).p).len()<1.e-5f);
                assert(dot(seam.n,sleeve.at(i,0).normal)>.995f);
                const int root=Cut::Width*Cut::Rows+side*Wool::Length*Wool::Sides+i;
                assert(seam.color==mesh.data[root*6+5].color);
                // A bend must not squeeze the woven band to a point on
                // one side of the cuff or stretch it over the forearm.
                for(int j=Wool::Length-3;j<Wool::Length;++j){
                    const float step=dot(sleeve.at(i,j+1).p-sleeve.at(i,j).p,v);
                    assert(step>.018f&&step<.024f);
                }
                outer=fmaxf(outer,dot(sleeve.at(i,10).p-a.elbow,(u-v).unit()));
                for(int j=0;j<Wool::Length;++j){
                    const auto& p=sleeve.at(i,j);
                    const V next=sleeve.at(i,j+1).p;
                    const V along=mix(u,v,cap((j-6.5f)/6.f)).unit();
                    travel=fminf(travel,dot(next-p.p,along));
                    if(j>1&&j<=6)
                        ridge=fmaxf(ridge,dot(p.p*2-next-sleeve.at(i,j-1).p,p.normal));
                }
            }
            assert(outer>.02f);
            fold=fminf(fold,ridge);
        }
        if(f.shot()!=Film::Supper&&f.shot()!=Film::Plea)return;
        Game game;
        const V sternum=mix(r.arms[0].shoulder,r.arms[1].shoulder,.5f)-r.up*.086f;
        const V lip=r.head+V{-.105f,0,-.02f};
        for(bool side:{false,true}){
            const auto eye=inspect(f,game,r.head,side).eye;
            ++views;
            for(V q:{sternum,r.arms[0].shoulder,r.arms[1].shoulder,cut.knees[0],cut.knees[1]})
                cover=fminf(cover,(eye-q).len()-first(mesh,eye,q).t);
            if(f.time>=10.81&&f.time<=11.15){
                ++bites;
                for(V q:{lip,hand.tool.grip,hand.wrist+hand.palm()*.8f})
                    spoon=fminf(spoon,first(mesh,eye,q).t-(eye-q).len());
            }
        }
    }
    void check()const{
        std::printf("yoke %.2f mm, chest fall %.2f mm, sleeve advance %.2f mm, ridge %.2f mm, "
                    "coverage %.2f mm (%d views), spoon sight %.2f mm (%d bites)\n",
                    slope*1000,fall*1000,travel*1000,fold*1000,cover*1000,views,spoon*1000,bites);
        assert(slope>.034f&&fall>.058f&&travel>.001f&&fold>.006f);
        assert(views>170&&bites>=8&&cover>.02f&&spoon>.01f);
    }
};

// The non-hand vertices of each skin copy must stay inside its own
// cuff, independently of the other hand and its attachment chain.
void wrists(){
    constexpr int bones[]={-1,0,1,2,3,4,5,5,2,8,9,10,10,1,13,14,2,16};
    auto parent=[&](int i){return bones[i];};
    for(int w:{5,10})for(int i=0;i<18;++i){
        assert(belongs(i,w,parent)==(i>=w&&i<=w+2));
        assert(!belongs(i,5,parent)||!belongs(i,10,parent));
    }
    auto wool=std::make_unique<Wool>();
    Mesh m;
    FitProbe fit;
    float bend=0,reach=0,contact=1;
    for(int tick=0;tick<=120;++tick){
        Film f;f.won=f.live=true;f.time=9.65+tick*.0825;
        Cut cut;
        auto& rig=cut.body;
        rig.origin=stage({0,0,.42f});
        rig.head=stage({.10f,0,1.077f});
        rig.neck=stage({.06f,0,.955f});
        const auto pose=at(f);
        const V root=stage({.044f,.19f,.855f});
        const auto s=grasp(f,pose,rig.head+V{-.105f,0,-.02f},root,.310326f,.316305f);
        const auto r=solve(root,.310326f,.316305f,s.wrist,ElbowPole);
        const V left=stage({.044f,-.19f,.855f});
        rig.arms[0].shoulder=left;rig.arms[1]={root,r.mid,r.end};
        for(int j=0;j<2;++j)cut.knees[j]=stage({.41f,j?.213f:-.213f,.451f});
        cut.align();
        const auto hand=cut.support(f,pose,.31f,.316f);
        const auto l=solve(left,.31f,.316f,hand.wrist,Cut::LeftPole);
        rig.arms[0]={left,l.mid,l.end};
        assert(fabsf(dot(hand.x,hand.z))<1.e-4f);
        bend=fmaxf(bend,360/Tau*acosf(cap(dot((l.mid-l.end).unit(),hand.z),-1,1)));
        reach=fmaxf(reach,(l.end-hand.wrist).len());
        m.size=0;cut.wear(m,*wool,pose);
        valid(m);
        fit.sample(f,cut,*wool,m,s);
        if(tick%15==0){
            // Rebuild after a different pose. Sharing the panel with the
            // support hand must match an independent seek to this time.
            Cut::Panel panel;
            cut.drape(panel,pose);
            const auto replay=cut.support(f,panel,.31f,.316f);
            assert((hand.wrist-replay.wrist).len()<1.e-6f);
            Mesh other;
            sleeves(other,*wool,Wool::Rig{});
            other.size=0;
            cut.wear(other,*wool,panel);
            assert(m.size==other.size&&m.size<20000);
            for(int i=0;i<m.size;++i){
                assert((m.data[i].p-other.data[i].p).len()<1.e-6f);
                assert((m.data[i].n-other.data[i].n).len()<1.e-6f);
                assert(m.data[i].color==other.data[i].color);
            }
        }
        if(f.time<=12.8||(f.time>=13.62&&f.time<=18.23)){
            Game g;
            const auto eye=inspect(f,g,rig.head,false).eye;
            const V palm=l.end+hand.palm();
            contact=fminf(contact,first(m,eye,palm).t-(eye-palm).len());
        }
        assert((tuck(rig.arms[0])-tuck(rig.arms[1])).len()>.18f);
        m.size=0;cuff(m,*wool,rig);
        assert(m.size==2*Wool::Sides*5*6);
        for(int side=0;side<2;++side){
            const auto& arm=rig.arms[side];
            const V anchor=tuck(arm);
            const V axis=(arm.wrist-arm.elbow).unit();
            assert(dot(arm.wrist-anchor,axis)>.054f);
            for(int i=0;i<Wool::Sides;++i){
                const auto* rim=m.data+(side*Wool::Sides+i)*30;
                assert((rim[0].p-wool->sleeves[side].at(i,Wool::Length).p).len()<1.e-5f);
                const V inward=rim[24].p-anchor;
                assert((inward-axis*dot(inward,axis)).len()>.015f);
            }
            for(int a:{-1,1})for(int b:{-1,1})for(int c:{-1,1}){
                const V delta=V{1.8f*a,2.2f*b,2.6f*c}*InsideCuff;
                assert((anchor+delta-anchor).len()<.001f);
            }
        }
    }
    std::printf("left wrist %.2f deg, residual %.4f mm, palm to cloth sight margin %.2f mm\n",
        bend,1000*reach,1000*contact);
    assert(bend<30&&reach<.0001f&&contact>.001f);
    fit.check();
}
}
int main(){
    wrists();
    Mesh was,now;
    Film::buildSet(was);
    courtyard(now);
    valid(now);
    Film f;f.won=f.live=true;
    Game g;
    const V head=stage({.10f,0,1.077f});
    int rays=0,previous=0,covered=0,arches=0,visible=0;
    float furthest=0;
    for(double t:{9.65,10.81,14.35,17.41})for(bool side:{false,true})for(float aspect:{16.f/9,21.f/9}){
        f.time=t;
        const auto c=inspect(f,g,head,side);
        const V forward=(c.aim-c.eye).unit(),right=forward.right().unit(),up=cross(forward,right);
        const float lens=tanf(fov(c.lens,aspect)*Tau/720);
        int above=0,inside=0,keys=0;
        // Cast all the way to both frame edges. Only include rays with
        // the horizon or the sky at their far end, so the floor cannot pass.
        for(int col=-17;col<=17;++col)for(int row=-1;row<=12;++row){
            const V d=forward+(right*(col/17.f)+up*(row/(12*aspect)))*lens;
            if(d.z<0)continue;
            const RayFace h=first(now,c.eye,c.eye+d);
            previous+=first(was,c.eye,c.eye+d).t<7;
            ++above;inside+=h.t<7;
            furthest=fmaxf(furthest,h.t);
            keys+=h.color==0xdcc49e;
        }
        rays+=above;covered+=inside;arches+=keys;
        assert(above>80&&inside==above);
        assert(keys>0);
    }
    // Check the full camera move with the new opaque bays in place.
    for(int rate:{30,60,120})for(int i=0;i<Film::End*rate;++i){
        f.time=double(i)/rate;
        const auto c=inspect(f,g,head,false);
        V target=c.aim;
        if(f.shot()==Film::Drift)target=Film::flight(Film::drift(float(f.time)));
        if(f.shot()==Film::Supper||f.shot()==Film::Plea)target=head+V{-.105f,0,-.02f};
        assert(first(now,c.eye,target).t>(target-c.eye).len()+.05f);
        ++visible;
    }
    std::printf("arcade %d triangles, horizon %d -> %d/%d, max %.2f m, keystone %d, sightlines %d\n",
        now.size/3,previous,covered,rays,furthest,arches,visible);
    // Production coverage has deliberate inserts. Check the actual hero,
    // mouth, hand and ash focus inside the scope frame, including at 21:9.
    unsigned seen=0;
    for(int hz:{30,60,120}){
        Edit previousEdit{};
        for(int i=0;i<Film::End*hz;++i){
            f.time=double(i)/hz;
            const V lip=head+V{-.105f,0,-.02f};
            const auto shot=sequence(f,g,head,lip);
            assert(shot.beat!=Edit::Arena&&shot.aperture>1.6f&&shot.depth()>.55f);
            seen|=1u<<shot.beat;
            const auto& c=shot.camera;
            if(i&&previousEdit.beat==shot.beat){
                assert((previousEdit.camera.eye-c.eye).len()*hz<9);
                assert((previousEdit.camera.aim-c.aim).len()*hz<9);
            }
            previousEdit=shot;
            for(float aspect:{4.f/3,16.f/9,21.f/9}){
                const auto forward=(c.aim-c.eye).unit(),right=forward.right().unit();
                const auto half=shot.depth()*tanf(fov(c.lens,aspect)*Tau/720);
                const auto ray=shot.subject-c.eye;
                assert(fabsf(dot(ray,right))<.95f*half);
                if(fabsf(dot(ray,cross(forward,right)))>=.985f*half/fmaxf(2.32f,aspect)){
                    std::fprintf(stderr,"beat %d at %.3f aspect %.3f subject outside matte\n",
                                 int(shot.beat),f.time,aspect);
                    assert(false);
                }
            }
            if(hz==30){
                const float range=(shot.subject-c.eye).len();
                assert(first(now,c.eye,shot.subject).t>range);
                assert(first(was,c.eye,shot.subject).t>=range-.025f);
            }
        }
    }
    assert(seen==(1u<<(Edit::Sorry+1))-2);
    assert(Film::drift(5.35f)==0&&Film::drift(9.6f)==1);
    f.time=Film::Pour;
    assert(f.tilt()>.95f&&f.lift()>.98f);
    f.time=Film::Pour+Film::Span;
    assert(f.tilt()>.95f&&f.lift()>.98f);
    f.time=19.6;
    assert(!f.tilt()&&!f.lift());
    // The broth remains under the lip, floats above its base and retains
    // its topology on rewind. Spoon contact changes the actual surface.
    Mesh soup;
    int vertices=0;
    for(float t:{7.7f,8.74f,9.29f,9.51f,10.08f,14.4f,9.51f}){
        porridge(soup,t);valid(soup);
        if(!vertices)vertices=soup.size;
        assert(vertices==soup.size&&soup.size<35000);
        for(int k=0;k<soup.size;k++){
            const auto p=soup.data[k].p;
            assert(p.z>.531f&&p.z<.567f&&p.x*p.x+p.y*p.y<.256f*.256f);
        }
    }
    assert(surface(.122f,-.04f,9.47f)>surface(.122f,-.04f,9.13f)+.001f||
           surface(.122f,-.04f,9.53f)<surface(.122f,-.04f,9.13f)-.001f);
    const V launch=Film::flight(0);
    for(int i=0;i<=300;i++){
        const float u=float(i)/300;
        for(int w=0;w<7;w++){
            const V v=ash(u,2.3f*w,.15f*w,launch);
            assert(v.z>Film::Bowl.z-.001f);
            if(!i)assert((launch-v).len()<.0001f);
            if(i==300)assert((v-Film::Bowl).len()<.1f);
        }
    }
    // Device queues and cutscene capture split at different frame sizes.
    std::int16_t single[8192],split[8192];
    for(double at:{1.19,5.32,8.76,9.47,10.98,12.51,13.14,17.43,18.8,20.68}){
        const int start=int(at*Film::Rate);
        f.render(single,4096,start,{},false,false);
        for(int j=0;j<4096;j+=319)
            f.render(split+2*j,std::min(4096-j,319),start+j,{},false,false);
        for(int j=0;j<8192;j++){
            assert(single[j]==split[j]&&std::abs(int(single[j]))<31900);
            if(at==12.51||at==13.14)assert(single[j]==0);
        }
    }
    assert(previous<covered/2);
}
