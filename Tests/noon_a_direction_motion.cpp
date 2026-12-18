#include "../Source/BBAEBIUS/Performance.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <initializer_list>
#include <iterator>

using namespace Sand;
using L=BladeLine;
using M=AttackMotion;

int main(int argc,char** argv){
    Performance bank;
    std::ifstream file(argc>1?argv[1]:"Content/Field/Movement.bin",std::ios::binary);
    if(file){
        std::vector<std::uint8_t> bytes(std::istreambuf_iterator<char>{file},{});
        assert(bank.load(bytes.data(),bytes.size()));
    }else assert(argc==1);
    const int clips[]={-1,13,10,12,14,11,13};
    const M::Line lines[]={M::Line::None,M::Line::Down,M::Line::RightCut,M::Line::Rise,
                            M::Line::Low,M::Line::LeftCut,M::Line::Point};
    int samples=0;
    for(int hz:{30,60,120,240})for(int i=1;i<=6;++i)for(bool mace:{false,true}){
        if(mace&&i==6)continue;
        const float dt=1.f/hz;
        Fighter f;f.face=dir(.87f);f.weapon=mace;
        f.held=i==6||mace?Heavy:Light;f.charging=.82f;f.chamber=1;f.cut=L(i);
        const auto prep=M::pose(f,1);
        assert(prep.clip==clips[i]&&prep.line==lines[i]);
        assert(prep.weight>.12f&&prep.phase>.1f);
        const auto held=PerformanceCue::actor(f,0,false,0);
        assert(held.clip==prep.clip&&held.attack==prep.line);
        f.start(mace?Smash:i==6?Thrust:Slash,.82f,false,L(i));
        auto pose=M::pose(f,0);
        assert(std::abs(pose.phase-prep.phase)<.0001f);
        assert((pose.axis-prep.axis).len()<.001f);
        float last=-1;int swept=0;
        while(f.swing>0){
            pose=M::pose(f,0);
            const auto cue=PerformanceCue::actor(f,1,false,.27f);
            assert(pose.line==lines[i]&&pose.clip==clips[i]);
            assert(cue.attack==pose.line&&cue.clip==pose.clip);
            assert(std::abs(pose.axis.len()-1.f)<.001f);
            assert(pose.phase+.0001f>=last&&pose.phase<=1);
            last=pose.phase;
            if(bank.ready()){
                Performance::Pose take;
                assert(bank.sample(pose.clip,pose.phase,take));
                for(const auto& q:take.rotation)for(float k:q)assert(std::isfinite(k));
                ++samples;
            }
            swept+=pose.window(f.swing,fmaxf(0,f.swing-dt)).valid();
            f.swing=fmaxf(0,f.swing-dt);
        }
        assert(swept>0);
        f.swing=.44f;
        const auto from=M::pose(f,0);
        f.swing=.32f;
        const auto to=M::pose(f,0);
        const float turn=dot(to.axis-from.axis,f.face.right());
        if(i==1)assert(to.axis.z<from.axis.z);
        if(i==2||i==3)assert(turn<-.35f);
        if(i==4||i==5)assert(turn>.35f);
        if(i==3)assert(to.axis.z>from.axis.z);
        if(i==4)assert(from.axis.z<-.4f);
        if(i==6)assert(std::abs(turn)<.01f);
        f.stun=.2f;f.interrupt();
        assert(M::pose(f,0).line==M::Line::None);
    }
    std::printf("A movement: 5 starts + point, 30..240 Hz, release continuity, BMC1 samples %d\n",samples);
}
