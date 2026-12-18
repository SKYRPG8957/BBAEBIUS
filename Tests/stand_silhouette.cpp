#include "../Source/BBAEBIUS/Terraces.h"
#include "../Source/BBAEBIUS/StandSilhouette.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <vector>

namespace {
using S=Sand::StandSilhouette;
using Box=S::Box;
using Pose=S::Pose;
using Levels=std::array<float,4>;
constexpr double tau=6.28318530717958647692;
constexpr float eps=.00001f;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"line %d: %s\n",__LINE__,#x);std::abort();}}while(false)

struct Stats {
    int samples=0,before=0,after=0,front=0,side=0,large=0,adjusted=0;
    double sum=0;
    float peak=0;
    void record(const S::Seat& cell,const Pose& p,const S::Correction& c){
        ++samples;
        large+=c.tooLarge!=0;
        bool hit=false,over=false,row=false,column=false;
        for(int i=0;i<S::Parts;++i){
            const auto& b=p.part[i];const auto& a=cell.bounds;const auto d=c.offset[i];
            row|=b.x0<a.x0-eps||b.x1>a.x1+eps;
            column|=b.y0<a.y0-eps||b.y1>a.y1+eps;
            bool left=b.x0+d.x<a.x0-eps||b.x1+d.x>a.x1+eps||
                      b.y0+d.y<a.y0-eps||b.y1+d.y>a.y1+eps;
            CHECK(!left||(c.tooLarge&(1u<<i)));
            over|=left;
            float length=std::hypot(d.x,d.y);
            if(length>eps){++adjusted;sum+=length;peak=std::max(peak,length);}
        }
        hit=row||column;
        before+=hit;after+=over;front+=row;side+=column;
    }
    void report(const char* name)const{
        CHECK(samples>0);
        std::printf("%-11s %d poses, %d -> %d (radial %d, lateral %d), oversize %d, "
                    "%d moved, mean %.2f max %.2f cm\n",name,samples,before,after,front,side,
                    large,adjusted,adjusted?100*sum/adjusted:0.,100*peak);
    }
};
struct Arm { float x,y,z,dx,dy,dz; };
struct Actor {
    int sector,row,slot;
    double angle,lower=0,upper=0;
    float phase,yaw,scale,width,height,materialYaw;
    Arm arms[2]{};
    S::Seat cell{};
};
struct XY {float x,y;};
Box unite(Box a,Box b){
    return {std::min(a.x0,b.x0),std::max(a.x1,b.x1),std::min(a.y0,b.y0),std::max(a.y1,b.y1)};
}
float unit(float t){return std::clamp(t,0.f,1.f);}

// Reproduce the CP4 fixture at e6ce9a6 (12 x 38 per sector). Production
// uses AudienceSeats::galleryAngle and 42 rows; see noon_a_cp4.cpp.
double legacyGalleryAngle(int sector,double fraction) {
    constexpr int spans=132, width=spans/Sand::CrowdWave::Sectors;
    static_assert(spans%Sand::CrowdWave::Sectors==0);
    const int first=sector*width;
    auto gap=[=](int i){return (i%spans)%5==0 ? .35 : 0.;};
    double usable=width-gap(first)-gap(first+width);
    for(int i=1;i<width;++i)usable-=2*gap(first+i);
    double p=gap(first)+fraction*usable;
    for(int i=1;i<width;++i){
        const double half=gap(first+i);
        if(p>=i-half)p+=2*half;
    }
    return (first+p)*double(Sand::Tau)/spans;
}

// Follow FGallery::Build/Person without drawing into the combat RNG.
// MSVC may evaluate FVector constructor arguments right-to-left. The
// two orders change the forearm shape but consume identical random draws.
std::vector<Actor> seats(bool reverse){
    Sand::Dice d;
    std::vector<Actor> people;
    for(int s=0;s<S::Sectors;++s)for(int r=0;r<S::Rows;++r)for(int i=0;i<S::Seats;++i){
        double slot=i+(r%2)*.43+d.roll()*.21;
        double layout=Sand::Tau*(s*38+slot)/836.;
        if(d.roll()<.21f||std::abs(std::sin(layout*13))<.13)continue;
        Actor a{};a.sector=s;a.row=r;a.slot=i;
        a.angle=legacyGalleryAngle(s,slot/38.);
        const float packed=float(std::floor(a.angle*1000.)+d.roll()*.99);
        a.phase=(packed-std::floor(packed))*6.283185f;
        a.materialYaw=std::floor(packed)*.001f-float(a.angle);
        a.yaw=(43*d.roll()-21)*float(tau/360.);
        a.scale=.865f+d.roll()*.225f;
        for(int j=0;j<6;++j)d.roll(); // portrait, robe x2, sash, flesh, hair
        a.width=.18f+.05f*d.roll();a.height=1.27f+.10f*d.roll();
        for(int j=0;j<2;++j){
            float sign=j?1.f:-1.f;
            float lift=d.roll(),u=d.roll(),v=d.roll(),w=d.roll(),y=d.roll();
            if(reverse){std::swap(u,v);std::swap(w,y);}
            a.arms[j]={.08f+.16f*u,sign*(a.width+.05f+.08f*v),a.height-.28f+.26f*lift,
                       .08f+.16f*w,sign*(-.19f+.18f*y),lift>.64f?.21f:lift>.29f?.06f:-.18f};
        }
        people.push_back(a);
    }
    std::sort(people.begin(),people.end(),[](const Actor& a,const Actor& b){
        return a.row==b.row?a.angle<b.angle:a.row<b.row;
    });
    for(size_t start=0,end;start<people.size();start=end){
        for(end=start+1;end<people.size()&&people[end].row==people[start].row;++end){}
        for(size_t j=start;j<end;++j){
            Actor& a=people[j];
            a.lower=people[j==start?end-1:j-1].angle;
            a.upper=people[j+1==end?start:j+1].angle;
            a.cell=S::gallery(a.sector,a.row,a.slot,a.angle,a.lower,a.upper);
            CHECK(a.cell.id==(a.sector*12+a.row)*38+a.slot);
        }
    }
    return people;
}

// Sample the horizontal part of BuildGallery.py's WPO at the joint rings.
// The solver consumes evaluated bounds, never these test-only estimates.
Pose galleryPose(const Actor& a,float t,Levels wave){
    Pose p;
    float phase=a.phase,j=phase+t*(2.3f+.3f*phase);
    float sway=std::sin(j)*.023f+std::cos(j*.41f+phase)*.01f;
    float lift=std::max(0.f,std::sin(phase*2+t*6));
    float cheer=unit(wave[0]*1.5f-.42f*std::abs(std::sin(phase)));
    float boo=unit(wave[1]*1.6f-.55f*lift),toss=wave[2]*(.75f+.25f*std::cos(phase));
    const float co=std::cos(a.yaw),si=std::sin(a.yaw);
    const float c=std::cos(a.materialYaw),s=std::sin(a.materialYaw);
    auto sample=[&](float x,float y,float z,float flex,float radius){
        float u=unit((z-.07f)/.95f),rise=wave[3]*u*u*(3-2*u)*(.9f+.1f*std::sin(phase));
        float amp=std::abs(flex),hand=std::max(0.f,amp-1.f);
        float dx=(.04f+.08f*boo)*hand*std::sin(j+phase)+amp*boo*.04f+
                 (flex>0?hand*toss*.25f:0)+rise*.04f;
        float dy=-sway*amp+std::copysign(hand*(.08f*lift+.09f*cheer),flex);
        return Box::around(a.scale*(co*x-si*y)+c*dx-s*dy,
                           a.scale*(si*x+co*y)+s*dx+c*dy,
                           radius*a.scale,radius*a.scale);
    };
    p.part[S::Torso]=unite(sample(0,0,.39f,0,1.20f*a.width),
                           sample(0,0,a.height,.83f,1.12f*a.width));
    p.part[S::Head]=unite(sample(.02f,0,a.height+.22f,1,.115f),
                          sample(-.03f,0,a.height+.29f,1,.101f));
    for(int i=0;i<2;++i){
        float sign=i?1.f:-1.f;
        const Arm& b=a.arms[i];
        p.part[S::Torso]=unite(p.part[S::Torso],sample(0,sign*a.width,a.height-.03f,.81f*sign,.094f));
        const auto sleeve=sample(.5f*b.x,.5f*(sign*a.width+b.y),
                                 .5f*(a.height-.03f+b.z),1.075f*sign,.102f);
        p.part[S::LeftElbow+i]=unite(sleeve,sample(b.x,b.y,b.z,1.34f*sign,.06f));
        XY h{b.x+b.dx,b.y+b.dy};
        float f=.09f/std::sqrt(b.dx*b.dx+b.dy*b.dy+b.dz*b.dz);
        p.part[S::LeftHand+i]=unite(sample(h.x,h.y,b.z+b.dz,1.9f*sign,.045f),
            sample(h.x+b.dx*f,h.y+b.dy*f,b.z+b.dz+b.dz*f,2*sign,.02f));
    }
    return p;
}

// Independent world check: corners of each legal box must stay inside the
// circular row and on the correct side of both bisectors and stair edges.
void geometry(const Actor& a){
    const auto& b=a.cell.bounds;
    double r=123.+.74*a.row;
    for(float x:{b.x0,b.x1})for(float y:{b.y0,b.y1}){
        double radius=std::hypot(r-x,y),delta=std::atan2(-y,r-x);
        CHECK(radius<r+.37&&radius>r-.37);
        double lower=std::remainder(a.angle-a.lower,tau);
        double upper=std::remainder(a.upper-a.angle,tau);
        CHECK(delta>-.5*lower&&delta<.5*upper);
        for(int s=0;s<132;s+=5)
            CHECK(std::abs(std::remainder(a.angle+delta-s*tau/132.,tau))>.30*tau/132.);
    }
}
void contracts(){
    const auto seat=S::front(-1);
    CHECK(seat.id==S::front(839).id&&seat.id==S::front(-841).id);
    CHECK(S::front(0).id!=S::front(28).id&&S::front(0).id==S::FrontBase);
    CHECK(S::gallery(22,0,0,0,1,2).id<0);
    CHECK(S::gallery(0,0,0,0,tau-.01,.01).id<0); // stair
    CHECK(S::gallery(0,0,0,.1,.1,.2).id<0);
    const float nan=std::numeric_limits<float>::quiet_NaN();
    CHECK(S::gallery(0,0,0,.1,nan,.2).id<0);
    CHECK(S::gallery(0,0,0,.1,.12,.08).id<0);
    CHECK(S::fromLayout(0,123,.3,.3,nan,.01).id<0);
    CHECK(S::fromLayout(0,123,.3,.3,0,.01).id<0);
    CHECK(S::fromLayout(0,123,.3,.003,.01,.01).id<0);
    // A caller-supplied physical ID and jittered origin must survive cache construction.
    auto varied=S::fromLayout(28765,124.795,.415,.325,.003,.004);
    CHECK(varied.id==28765&&std::abs(varied.bounds.x1-.409f)<eps);
    CHECK(varied.bounds.x0>-.325f&&-varied.bounds.y0<varied.bounds.y1);
    Pose p{};
    auto idle=S::solve(seat,p,80,false);
    CHECK(idle.valid&&idle.tooLarge==0);
    for(auto d:idle.offset)CHECK(!d.x&&!d.y);
    p.part[S::Head].x0=nan;
    CHECK(!S::solve(seat,p,4,false).valid);
    p.part[S::Head]=Box::around(0,0,.1f,1.f);
    CHECK(S::solve(seat,p,10,false).tooLarge==(1u<<S::Head));
    CHECK(!S::solve(seat,p,nan,false).valid);
    p={};p.part[S::LeftHand]=Box::around(.3f,.39f,.05f,.05f);
    auto prev=S::solve(seat,p,0,false);
    for(int i=1;i<=900;++i){
        auto next=S::solve(seat,p,float(i)*.1f,false);
        CHECK(std::abs(next.offset[S::LeftHand].y-prev.offset[S::LeftHand].y)<.0001f);
        prev=next;
    }
    CHECK(prev.offset[S::LeftHand].y<0);
    p.part[S::RightHand]=Box::around(.44f,-.65f,.05f,.05f);
    auto split=S::solve(seat,p,3,true);
    CHECK(split.valid&&split.clapSplit&&!split.tooLarge);
    CHECK(split.offset[S::LeftHand].x==split.offset[S::RightHand].x);
    CHECK(split.offset[S::LeftHand].y!=split.offset[S::RightHand].y);
    CHECK(!S::solve(seat,p,3,false).clapSplit);
    CHECK(!S::solve(seat,p,-1,false).valid);
    CHECK(!S::solve({},p,1,true).valid);
}

// FrontRow.inl and CastMotion.cpp hand targets. Elbows are estimates
// pending actual post-IK skeletal bounds from the host.
Pose frontPose(int seat,float clock,double playerAngle,float distance,Levels l){
    int i=(seat+840)%28;
    float scale=.91f+.026f*(i%7);
    float beat=clock*(.83f+.047f*(i%8))+i*3.17f;
    float drag=std::sin(beat*6.7f);
    float labor=unit(l[1]*1.24f)*(.69f+.31f*std::cos(beat*4.3f));
    float joy=unit(l[0]*1.5f)*(.46f+.54f*unit(.5f+.5f*std::sin(beat*4.1f)));
    float lean=std::max({joy,l[2],.72f*l[3]});
    float gap=.05f+std::abs(std::sin(beat*5.3f))*(.19f+lean*.17f);
    double angle=playerAngle-seat*tau/840.,x=122.24-distance*std::cos(angle),y=-distance*std::sin(angle);
    double yaw=std::atan2(.48*y,.52*std::hypot(x,y)+.48*x);
    auto box=[&](float f,float r,float radius){
        return Box::around(float(scale*(f*std::cos(yaw)-r*std::sin(yaw))),
            float(scale*(r*std::cos(yaw)+f*std::sin(yaw))),radius*scale,radius*scale);
    };
    Pose p;
    p.part[S::Torso]=box(0,0,.326f);
    p.part[S::Head]=box(.05f,0,.115f);
    p.part[S::LeftElbow]=box(.22f,-.35f,.068f);
    p.part[S::RightElbow]=box(.22f,.35f,.068f);
    p.part[S::LeftHand]=box(.43f,-gap,.055f);
    p.part[S::RightHand]=box(.44f+.11f*labor*drag,gap,.055f);
    return p;
}

// Compare each pair of people once, using the separating axes of the
// two rotated joint boxes, independent of the solver's local seat limits.
struct Sample {
    double angle,radius;
    int row;
    Pose before,after;
};
Sample sample(double angle,int row,Pose p,const S::Correction& c){
    CHECK(c.valid&&!c.tooLarge);
    Sample a{angle,row<0?122.24:123.+.74*row,row,p,p};
    for(int i=0;i<S::Parts;++i){
        auto& b=a.after.part[i];auto d=c.offset[i];
        b.x0+=d.x;b.x1+=d.x;b.y0+=d.y;b.y1+=d.y;
    }
    for(auto pose:{&a.before,&a.after})for(auto b:pose->part){
        double x=std::max(std::abs(b.x0),std::abs(b.x1)),y=std::max(std::abs(b.y0),std::abs(b.y1));
        CHECK(x*x+y*y<1.5*1.5); // Validates the sweep distance used below.
    }
    return a;
}
struct Pairs {
    int checked=0,before=0,after=0;
    void add(const Sample& a,const Sample& b,double angle){
        ++checked;
        double c=std::cos(angle),s=std::sin(angle),u=std::abs(c),v=std::abs(s);
        auto overlaps=[&](const Pose& p,const Pose& q){
            for(auto l:p.part)for(auto r:q.part){
                double x=b.radius-.5*(r.x0+r.x1),y=.5*(r.y0+r.y1);
                double dx=a.radius-x*c-y*s-.5*(l.x0+l.x1),dy=y*c-x*s-.5*(l.y0+l.y1);
                double w=.5*(l.x1-l.x0),h=.5*(l.y1-l.y0);
                double m=.5*(r.x1-r.x0),n=.5*(r.y1-r.y0);
                if(std::abs(dx)<w+m*u+n*v&&std::abs(dy)<h+m*v+n*u&&
                   std::abs(dx*c+dy*s)<m+w*u+h*v&&std::abs(dy*c-dx*s)<n+w*v+h*u)return true;
            }
            return false;
        };
        before+=overlaps(a.before,b.before);
        after+=overlaps(a.after,b.after);
    }
};
void reactions(const std::vector<Actor>& actors){
    using Wave=Sand::CrowdWave;
    Sand::Game g;
    g.a.p={116,-1};g.b.p={116,1};
    Sand::Spectacle show;
    Pairs same,rows,rail;
    int simultaneous=0;
    for(int k=0;k<120;++k){
        // Rival hit, hero hit, parry and nearby lightning at the 21/0 seam.
        g.roundTime=1+k/60.f;
        // Spectacle consumes the round's contact history, not audio flags.
        if(k==0)g.contact(g.b);
        if(k==12)g.contact(g.a);
        if(k==18)++g.roundParries;
        if(k==25){g.climate.bolt=.4f;g.climate.impact=g.a.p;}
        show.step(g,1.f/60,false);
        if(k%10)continue;
        std::vector<Sample> frame;
        frame.reserve(actors.size()+28);
        for(const auto& a:actors){
            auto l=show.wave.at(a.sector,Wave::tierForRow(a.row)).level;
            if(l[0]>0&&l[1]>0&&l[2]>0&&l[3]>0)++simultaneous;
            auto p=galleryPose(a,k/60.f,l);
            frame.push_back(sample(a.angle,a.row,p,S::solve(a.cell,p,124,false)));
        }
        double theta=std::atan2(g.a.p.y,g.a.p.x);
        int center=int(std::round(theta*840/tau));
        for(int seat=center-14;seat<center+14;++seat){
            int i=(seat+840)%840;
            auto l=show.wave.at(i*Wave::Sectors/840,0).level;
            auto p=frontPose(seat,k/60.f,theta,g.a.p.len(),l);
            frame.push_back(sample(i*tau/840,-1,p,S::solve(S::front(seat),p,6,true)));
        }
        std::sort(frame.begin(),frame.end(),[](const Sample& a,const Sample& b){return a.angle<b.angle;});
        // Chord at 0.026 rad exceeds 3 m even on the innermost row.
        for(size_t i=0;i<frame.size();++i)for(size_t j=i+1;j<i+frame.size();++j){
            const Sample& a=frame[i];const Sample& b=frame[j%frame.size()];
            double d=b.angle-a.angle+(j>=frame.size()?tau:0);
            if(d>.026)break;
            if(std::abs(a.row-b.row)>1)continue;
            auto& pairs=a.row==-1||b.row==-1?rail:a.row==b.row?same:rows;
            pairs.add(a,b,d);
        }
    }
    CHECK(simultaneous&&same.before&&rows.before&&rail.before);
    std::printf("Joint footprints (12 frames, %d simultaneous reactions)\n",simultaneous);
    for(const Pairs* p:{&same,&rows,&rail}){
        CHECK(!p->after);
        std::printf("%s: %d pairs, %d -> %d\n",p==&same?"same row":p==&rows?"next row":"rail",p->checked,p->before,p->after);
    }
}

void front(){
    Stats stats;
    int pairs=0;
    for(int center:{-420,-1,0,1,400,420,839,840})for(int tick=0;tick<72;++tick){
        bool used[28]={};
        for(int seat=center-14;seat<center+14;++seat){
            int i=(seat%28+28)%28;
            CHECK(!used[i]);used[i]=true;
            auto cell=S::front(seat);
            auto p=frontPose(seat,tick/30.f,center*tau/840,113,{1,tick>=36?1.f:0.f,0,0});
            auto c=S::solve(cell,p,9,true);
            CHECK(c.valid&&c.id==cell.id&&!c.tooLarge);
            const auto& l=c.offset[S::LeftHand];const auto& r=c.offset[S::RightHand];
            auto joined=unite(p.part[S::LeftHand],p.part[S::RightHand]);
            if(joined.y1-joined.y0<cell.bounds.y1-cell.bounds.y0-eps){
                CHECK(!c.clapSplit&&l.x==r.x&&l.y==r.y);
                if(l.y!=0)++pairs;
            }
            stats.record(cell,p,c);
        }
    }
    CHECK(pairs>0&&stats.before>0&&!stats.after);
    stats.report("front");
    std::printf("Clap pairs moved together: %d\n",pairs);
}

void gallery(){
    Stats all,first,middle,last,stairs,overlap;
    auto actors=seats(true);
    auto other=seats(false);
    reactions(actors);
    CHECK(actors.size()==other.size()&&actors.size()==7317);
    std::array<bool,S::FrontBase> seen{};
    for(size_t i=0;i<actors.size();++i){
        const auto& a=actors[i];geometry(a);
        CHECK(!seen[a.cell.id]&&a.cell.id==other[i].cell.id&&a.angle==other[i].angle);
        seen[a.cell.id]=true;
        bool aisle=false;
        for(int s=0;s<132;s+=5)
            if(std::abs(std::remainder(a.angle-s*tau/132.,tau))<.47*tau/132.)aisle=true;
        for(int mode=0;mode<5;++mode)for(int k=0;k<12;++k){
            constexpr Levels cues[]={{0,0,0,0},{1,0,0,0},{0,1,0,0},{0,0,0,1},{.9f,.8f,1,1}};
            auto p=galleryPose(k%2?a:other[i],.1875f*k,cues[mode]);
            auto c=S::solve(a.cell,p,123.f+.74f*a.row,false);
            CHECK(c.valid&&c.id==a.cell.id);
            all.record(a.cell,p,c);
            if(a.slot==0)first.record(a.cell,p,c);
            if(a.slot==18||a.slot==19)middle.record(a.cell,p,c);
            if(a.slot==37)last.record(a.cell,p,c);
            if(aisle)stairs.record(a.cell,p,c);
            if(mode==4)overlap.record(a.cell,p,c);
        }
    }
    for(const auto& sample:{all,first,middle,last,stairs,overlap}){
        CHECK(sample.before>0&&!sample.large&&!sample.after);
    }
    std::printf("%zu persistent seats\n",actors.size());
    all.report("all");first.report("first");middle.report("middle");last.report("last");
    stairs.report("aisles");overlap.report("combined");

    // Far camera: cost of the correction pass alone with cached seat limits
    // and evaluated poses; no shader, drawing or capture time in this number.
    std::vector<Pose> input;
    for(const auto& a:actors)input.push_back(galleryPose(a,1.42f,{.9f,.8f,1.f,1.f}));
    std::vector<S::Correction> result(input.size());
    double checksum=0;
    std::vector<double> ms;
    for(int i=-10;i<180;++i){
        auto start=std::chrono::steady_clock::now();
        for(size_t j=0;j<actors.size();++j)
            result[j]=S::solve(actors[j].cell,input[j],123.f+.74f*actors[j].row,false);
        auto end=std::chrono::steady_clock::now();
        for(const auto& c:result)
            for(auto d:c.offset)checksum+=std::abs(d.x)+std::abs(d.y);
        if(i>=0)ms.push_back(std::chrono::duration<double,std::milli>(end-start).count());
    }
    std::sort(ms.begin(),ms.end());
    CHECK(checksum>0);
    std::printf("Far %zu frames, median %.4f ms, p95 %.4f ms, sum %.3f\n",ms.size(),ms[90],ms[170],checksum);
}
}
int main(){contracts();front();gallery();}
