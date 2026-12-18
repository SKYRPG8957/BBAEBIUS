#include "../Source/BBAEBIUS/ImpactFlow.h"
#include "../Source/BBAEBIUS/BleedTrace.h"
#include "../Source/BBAEBIUS/StoryEntrance.h"
#include <algorithm>
#include <initializer_list>
#include <cstdio>
#include <cmath>
#include <cassert>
using namespace Sand;

namespace {
// Orthographic silhouette of one drop. Merge repeated projected vertices
// before measuring the perimeter, so internal caps cannot affect the score.
struct Shape { float area,roundness; };
Shape silhouette(const Vertex* data,V eye,int size=90){
    V u=cross(fabsf(eye.z)>.9f?V{1,0,0}:Up,eye).unit(),v=cross(eye,u);
    struct Point { float x,y; };
    assert(size==90||size==108);
    Point points[108],hull[216];
    for(int i=0;i<size;++i){
        const V r=data[i].p-data[0].p;
        points[i]={dot(r,u),dot(r,v)};
    }
    std::sort(points,points+size,[](Point a,Point b){
        return a.x<b.x || (a.x==b.x && a.y<b.y);
    });
    auto turn=[](Point a,Point b,Point c){
        return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
    };
    int n=0;
    for(int pass:{0,1}){
        const int base=n;
        for(int j=0;j<size;++j){
            Point p=points[pass?size-1-j:j];
            while(n>=base+2 && turn(hull[n-2],hull[n-1],p)<=0)--n;
            hull[n++]=p;
        }
        --n;
    }
    assert(n>=3);
    float twice=0,perimeter=0;
    for(int i=0;i<n;++i){
        Point a=hull[i],b=hull[(i+1)%n];
        twice+=a.x*b.y-b.x*a.y;
        perimeter+=hypotf(a.x-b.x,a.y-b.y);
    }
    return {twice*.5f,Tau*twice/(perimeter*perimeter)};
}

bool same(V a,V b){return a.x==b.x && a.y==b.y && a.z==b.z;}

// Weld by position. A closed surface pairs every edge in reverse order,
// including at the poles. Shared points must not split tint or normal.
void topology(const Mesh& m){
    assert(m.size==90);
    Vertex unique[17];
    int id[90],edge[17][17]={},count=0;
    for(int i=0;i<m.size;++i){
        const auto& v=m.data[i];
        assert(std::isfinite(v.p.len()) && fabsf(v.n.len()-1)<.00001f);
        int j=0;
        while(j<count && !same(v.p,unique[j].p))++j;
        if(j==count){
            assert(count<17);
            unique[count++]=v;
        }
        assert(same(v.n,unique[j].n) && v.color==unique[j].color);
        id[i]=j;
    }
    assert(count==17);
    for(int i=0;i<m.size;i+=3){
        const auto& a=m.data[i];
        const auto& b=m.data[i+1];
        const auto& c=m.data[i+2];
        assert(dot(cross(b.p-a.p,c.p-a.p),a.n+b.n+c.n)>0);
        for(int j=0;j<3;++j)++edge[id[i+j]][id[i+(j+1)%3]];
    }
    for(int i=0;i<count;++i)for(int j=0;j<count;++j)
        assert(edge[i][j]==edge[j][i] && edge[i][j]<=1);
}

void single(){
    Game g;
    ContactDrops drops;
    Mesh m;
    auto& p=g.dust[5];
    p.type=1;p.life=1;p.size=.012f;p.p={.25f,.5f,1.3f};
    for(V v:{V{},V{1.e-6f,0,0},Up*.12f,V{.3f,-.2f,0},V{1,2,3},V{0,0,-9},V{.00002f,0,7},V{12,0,0}}){
        p.v=v;
        drops.draw(m,g);
        topology(m);
        V axis=v.len()>.0001f?v.unit():Up;
        float nose=0,tail=0,r=0,score=1;
        for(int i=0;i<m.size;++i){
            V d=m.data[i].p-p.p;
            float axial=dot(d,axis);
            nose=fmaxf(nose,axial);tail=fmaxf(tail,-axial);
            r=fmaxf(r,(d-axis*axial).len());
        }
        for(V eye:{V{1,0,0},V{0,1,0},Up,V{149,127,16}.unit(),axis})
            score=fminf(score,silhouette(m.data,eye).roundness);
        const float ratio=(nose+tail)/(2*r);
        assert(nose>0 && fabsf(nose-r)<.000002f && r<=p.size*.63f+.000001f);
        assert(ratio>.999f && ratio<=1.451f && score>.85f);
        if(v.len()<.55f)assert(ratio<1.001f && score>.89f);
        if(v.len()>6)assert(ratio>1.3f && tail>nose);
        std::printf("speed %.3f m/s, axial ratio %.4f, minimum circularity %.5f\n",v.len(),ratio,score);
    }
    p.life=0;
    drops.draw(m,g);
    assert(m.size==3);
}

void capacity(){
    Game g;
    ContactDrops drops;
    Mesh m;
    for(auto& p:g.dust){p.type=1;p.life=1;p.size=.013f;p.v={0,0,1};}
    for(auto& mark:drops.marks)mark={{},{1,0,0},1,8,.01f,0};
    drops.draw(m,g);
    assert(m.size==360*90+96*27);
    const Vertex saved=m.data[90];
    float lo=1,hi=0;
    for(int i=0;i<360;++i){
        float r=0;
        for(int j=0;j<90;++j)r=fmaxf(r,m.data[i*90+j].p.z);
        lo=fminf(lo,r);hi=fmaxf(hi,r);
    }
    assert(hi<=g.dust[0].size*.63001f && hi>lo*1.12f);
    std::printf("full pool %d vertices, equal inputs span %.3f to %.3f mm\n",m.size,lo*1000,hi*1000);
    g.dust[0].type=2;
    drops.draw(m,g);
    assert(m.size==359*90+96*27);
    assert(same(m.data[0].p,saved.p) && same(m.data[0].n,saved.n) && m.data[0].color==saved.color);
}

// The D13 reference uses its actual two capped rods and the same Particle.
Shape previous(Mesh& m,const Particle& p,V eye){
    m.size=0;
    V axis=p.v.len()>.01f?p.v.unit():Up;
    float r=.63f*(p.size*cap(p.life*7));
    m.rod(p.p-axis*(r*(1+2*cap(p.v.len()*.16f))),p.p,0,r,0x73151b,5,{1,0,0});
    m.rod(p.p,p.p+axis*r,r,0,0x9a2421,5,{1,0,0});
    assert(m.size==90);
    return silhouette(m.data,eye);
}

V loc(const Fighter& f,int,bool right){
    return f.p+Up*(f.severed?1.43f:1.25f)+f.face.right()*(right?.24f:-.24f);
}

void replay(int hz){
    int peak=0,combined=0,live=0,observed=0,samples=0;
    double before=0,after=0,oldScore=0,newScore=0;
    Mesh old,repeat;
    Game g;g.field=true;g.climate.random.seed=1926;g.restart();
    g.level=1;g.climate.forced=Climate::Clear;
    g.round();g.yaw=Tau*.25f;g.think=95;g.climate.thunder=90;
    g.a.p={0,-.83f,0};g.b.p={0,.83f,0};
    g.a.face={0,1,0};g.b.face={0,-1,0};g.b.root=95;g.b.skill=.93f;
    ImpactFlow flow;
    Mesh m;
    ContactDrops drops;
    BleedTrace trace;
    trace.reset(g.boutId);
    const float dt=1.f/hz;
    for(int i=0;i<6*hz;++i){
        const int f=i*60/hz;
        if(i==(11*hz+30)/60||i==(88*hz+30)/60){g.b.target=Arm;g.b.start(Slash,1.f,true);}
        g.tick(dt,f>145&&f<164?Guard:0);
        for(auto& d:g.dust)if(d.hitOwner){
            if(d.type==1&&d.life>0)d.p=loc(d.hitOwner==1?g.a:g.b,d.hitZone,d.rightSide);
            d.hitOwner=0;
        }
        trace.align(drops,g,dt,0,[](const Fighter& who,const WoundMark& mark){return loc(who,mark.zone,mark.right);});
        flow.step(g,dt,0,loc);
        const float hp=g.a.hp,bleed=g.a.bleed,warmth=g.a.warmth;
        const unsigned rng=g.rng.seed,fx=g.effects.seed;
        drops.draw(m,g);
        int count=0,marks=0,nearby=0,large=0;
        float oldArea=0,newArea=0,oldRound=0,newRound=0;
        const float c=StoryEntrance::pulse(float(f),76.f,117.f,154.f,194.f);
        const V eye=V{287-138*c,108+19*c,28-12*c}.unit(),center=loc(g.a,Arm,false);
        auto close=[&](V pos){
            const V rel=pos-center;
            return (rel-eye*dot(eye,rel)).len()<.36f && fabsf(dot(eye,rel))<.6f;
        };
        for(const auto& p:g.dust)if(p.type==1&&p.life>0){
            const int start=count++*90;
            assert(start+90<=m.size);
            for(int j=0;j<90;++j){
                const auto& v=m.data[start+j];
                assert((v.p-p.p).len()<1.20f*p.size+.00001f);
                assert(fabsf(v.n.len()-1)<.00001f);
            }
            if(f<126||f>=198||p.size*cap(p.life*7)<.0002f)continue;
            if(!close(p.p))continue;
            if(.63f*p.size*cap(p.life*7)>.006f)++large;
            const Shape a=previous(old,p,eye),b=silhouette(m.data+start,eye);
            assert(b.roundness>.85f && b.area>0);
            ++nearby;
            oldArea+=a.area;newArea+=b.area;
            oldRound+=a.roundness;newRound+=b.roundness;
        }
        for(const auto& mark:drops.marks)if(mark.life>0 && mark.age>=0)++marks;
        assert(m.size==std::max(3,90*count+27*marks));
        assert(m.size<=34992);
        if(hz==60&&(f==133||f==164)){
            ++observed;
            // Isolate the second pass. Compare nominal radii before shaping
            // and score each projected bead without the tube or the stains.
            int beads=0,big=0;
            float beadRound=0;
            for(const auto& a:flow.arcs)if(a.age>=0 && a.width>0 && close(a.point(a.age))){
                old.size=0;
                ImpactFlow::bead(old,a);
                assert(old.size==108);
                beadRound+=silhouette(old.data,eye,old.size).roundness;
                ++beads;
                if(fmaxf(.00185f,a.width*(.42f+.18f*cap(1-a.age/.085f)))>.006f)++big;
            }
            assert(beads>0);
            std::printf("F%d above 6 mm: rods %d/%d, beads %d/%d (bead circularity %.5f)\n",
                f,large,nearby,big,beads,beadRound/beads);
            assert(nearby>0 && newRound>oldRound && newArea>oldArea*.85f && newArea<oldArea*1.15f);
            std::printf("Impact0_%d: %d near, round %.5f -> %.5f, summed area %.2f -> %.2f mm^2\n",
                f,nearby,oldRound/nearby,newRound/nearby,oldArea*1.e6f,newArea*1.e6f);
        }
        samples+=nearby;before+=oldArea;after+=newArea;oldScore+=oldRound;newScore+=newRound;
        for(int pass=1;pass<4;++pass){
            drops.draw(repeat,g);
            assert(m.size==repeat.size);
            for(int j=0;j<m.size;++j){
                const auto& a=m.data[j];
                const auto& b=repeat.data[j];
                assert(same(a.p,b.p) && same(a.n,b.n) && a.color==b.color);
            }
        }
        assert(g.a.hp==hp&&g.a.bleed==bleed&&g.a.warmth==warmth&&rng==g.rng.seed&&fx==g.effects.seed);
        live=std::max(live,count);peak=std::max(peak,m.size);
        flow.draw(m);
        combined=std::max(combined,m.size);
    }
    assert(observed==(hz==60?2:0) && samples>100 && flow.events==2 && g.a.severed);
    assert(newScore>oldScore+.08*samples && after>.90*before && after<1.10*before);
    std::printf("%d Hz: peak %d drops, %d contact / %d combined vertices, %d near, round %.5f -> %.5f, area %.2f%%\n",
        hz,live,peak,combined,samples,oldScore/samples,newScore/samples,100*after/before);
}
} // namespace

int main(){
    single();
    capacity();
    for(int hz:{30,60,120})replay(hz);
}
