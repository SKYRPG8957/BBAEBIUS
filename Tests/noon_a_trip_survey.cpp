#include "../Source/BBAEBIUS/FootTrip.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
using namespace Sand;
namespace {
struct Sample {
    FootTrip::Pose foot;
    FootTrip::Piece arm;
    float wet=0,ice=0;
    int index=0,read=0;
};
using Run=std::vector<Sample>;
FootTrip::Pose offset(FootTrip::Pose p,V delta){
    p.root=p.root+delta;p.balance=p.balance+delta;
    for(auto& foot:p.sole){foot.a=foot.a+delta;foot.b=foot.b+delta;}
    return p;
}
void vector3(std::istream& in,V& p){in>>p.x>>p.y>>p.z;}
void segment(std::istream& in,Segment& s){vector3(in,s.a);vector3(in,s.b);in>>s.radius;}
void parse(std::istream& stream,Run (&runs)[4]){
    std::string line;
    while(std::getline(stream,line)){
        const auto pos=line.find("TRIP_SAMPLE "),sec=line.find("TRIP_SHAPE ");
        if(pos==std::string::npos&&sec==std::string::npos)continue;
        const bool head=pos!=std::string::npos;
        std::istringstream in(line.substr(head?pos+12:sec+11));
        int c,n;
        in>>c>>n;assert(in&&c>=0&&c<4);
        auto& run=runs[c];
        if(head){
            auto& s=run.emplace_back();
            s.index=n;s.arm.id=1;s.foot.id=2;
            vector3(in,s.foot.root);vector3(in,s.foot.balance);
            in>>s.foot.load[0]>>s.foot.load[1];
            for(auto& f:s.foot.sole)segment(in,f);
            in>>s.wet>>s.ice>>s.arm.mass>>s.arm.bottom>>s.arm.count;
            assert(in&&s.arm.count>=0&&s.arm.count<=4);
        }else{
            int k;in>>k;
            assert(in&&!run.empty()&&run.back().index==n);
            auto& s=run.back();
            assert(k==s.read&&k<=s.arm.count);
            segment(in,k?s.arm.extra[k-1]:s.arm.axis);
            assert(in);++s.read;
        }
    }
}
float replay(const Run& run,V delta,bool own){
    Game g;
    g.series=Series::Story;g.level=8;g.round();
    g.field=true;g.playerView=true;g.a.mounted=g.b.mounted=false;
    assert(g.card.bridge());
    auto& donor=own?g.a:g.b;donor.severed=true;
    const int slot=FootTrip::actor(g,donor)*FootTrip::Parts;
    assert(slot>=0&&slot<FootTrip::Count);
    FootTrip solver;
    FootTrip::Frame frame;
    for(const auto& s:run){
        assert(s.read==s.arm.count+1);
        g.roundTime=s.index/60.f;g.climate.water=s.wet;g.climate.ice=s.ice;
        frame.poses[0]=offset(s.foot,delta);
        frame.pieces[slot]=s.arm;
        g.a.p=frame.poses[0].root;
        float score=-1;
        solver.step(g,frame,1.f/60,[&](const FootTrip::Event& e){score=e.loss;});
        if(score>=0)return score;
    }
    return -1;
}
}
int main(int argc,char** argv){
    Run runs[4];
    std::istringstream demo("TRIP_SAMPLE 2 224 1 2 3 0 0 4 .6 .4 0 0 0 1 0 0 .04 0 1 0 1 1 0 .04 0 0 3.8 3.6 0\n"
                            "TRIP_SHAPE 2 224 0 4 5 6 5 5 6 .07\n");
    parse(demo,runs);
    assert(runs[2].size()==1&&runs[2][0].read==1);
    auto shifted=offset(runs[2][0].foot,{.1f,-.21f,0});
    assert(shifted.root.x==1.1f&&shifted.sole[0].a.y==-.21f&&shifted.balance.z==4.f);
    assert(runs[2][0].foot.sole[0].a.y==0.f&&runs[2][0].arm.axis.a.x==4.f);
    if(argc==1){puts("bridge replay input and isolation OK");return 0;}
    runs[2].clear();std::ifstream file(argv[1]);assert(file.good());
    parse(file,runs);
    for(int c:{2,3}){
        assert(runs[c].size()>20);
        std::printf("case %d recorded %zu original %.4f\n",c,runs[c].size(),replay(runs[c],{},c==2));
        for(int d=340;d<=420;d+=2)for(int lane=-30;lane<=30;lane+=2){
            const V diff{(420-d)*.01f,(lane-11)*.01f,0};
            std::printf("%d %d %d %.4f\n",c,d,lane,replay(runs[c],diff,c==2));
        }
    }
}
