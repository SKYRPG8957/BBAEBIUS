#include "../Source/BBAEBIUS/FaceAnatomy.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <vector>

using namespace Sand;
using Vertex=std::array<float,5>;
static void check(const std::vector<Vertex>& vertices,int actor){
    auto read=[&](int i){auto p=vertices.at(i);return FacePoint{p[0],p[1],p[2]};};
    FaceAnatomy skull;
    skull.fit(read);
    for(auto& eye:skull.eyes){
        assert(eye.width>2.45&&eye.width<4.4);
        for(int col=0;col<=24;++col){
            double u=col/24.;
            FacePoint ceiling=eye.surface(u,1.),floor=eye.surface(u,0.);
            assert(ceiling.z>=floor.z-1.e-6);
            if(col==12)assert(ceiling.z-floor.z>.63);
            double prior=ceiling.z-floor.z;
            for(int i=0;i<=50;++i){
                double shut=i/50.,line=eye.line(u);
                auto upper=eye.surface(u,1.-(1.-line)*shut);
                auto lower=eye.surface(u,line*shut);
                const double opening=upper.z-lower.z;
                assert(opening>=-1.e-6&&opening<=prior+1.e-6);
                assert(std::isfinite(upper.x)&&std::isfinite(upper.y));
                if(i==50)assert(opening<1.e-6);
                prior=opening;
            }
        }
    }
    FacePose strain;
    strain.jawOpen=.72f;strain.cheek=.87f;strain.nose=.91f;strain.crease=.8f;
    auto pose=[&](int i){
        auto p=read(i);
        return skull.weights(p,i).drive(p,strain);
    };
    assert(pose(14).z<pose(13).z-.47);
    assert(pose(152).z<read(152).z-.4);
    for(size_t i=0;i<vertices.size();i++){
        auto d=pose(int(i))-read(int(i));
        assert(std::isfinite(d.x)&&std::isfinite(d.y)&&std::isfinite(d.z));
        assert(d.x*d.x+d.y*d.y+d.z*d.z<5.);
        if(i==468||i==473)assert(std::fabs(d.z)<.006);
    }
    std::printf("3D eyelids and jaw %d, %zu points. Lip separation %.3f cm\n",
            actor,vertices.size(),pose(13).z-pose(14).z);
}

int main(int argc,char** argv){
    if(argc==1){
        std::vector<Vertex> actor(478);
        actor[33]={8,5.5f,5};actor[133]={8.8f,2,5};
        actor[159]={9,4,5.8f};actor[145]={9,4,4.9f};actor[468]={9,4,5.3f};
        actor[263]={8,-5.5f,5};actor[362]={8.8f,-2,5};
        actor[386]={9,-4,5.8f};actor[374]={9,-4,4.9f};actor[473]={9,-4,5.3f};
        actor[13]={10,0,-3.1f};actor[14]={10,0,-3.11f};actor[152]={8,0,-8.3f};
        actor[4]={13,0,1.5f};
        check(actor,0);return 0;
    }
    std::ifstream bank(argv[1],std::ios::binary);
    assert(bank);
    for(int i=0;i<6;++i){
        std::uint32_t n=0,m=0;
        bank.read(reinterpret_cast<char*>(&n),4);
        bank.read(reinterpret_cast<char*>(&m),4);
        assert(n>478&&n<4096&&m>0&&m<8192);
        std::vector<Vertex> vertices(n);
        bank.read(reinterpret_cast<char*>(vertices.data()),std::streamsize(n*sizeof(Vertex)));
        bank.ignore(m*12);
        assert(bank);
        check(vertices,i);
    }
    assert(bank.peek()==std::char_traits<char>::eof());
}
