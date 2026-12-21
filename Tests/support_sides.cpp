#include "RecoverySupport.h"
#include "Duel.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
int main(){
    for(int mask=0;mask<64;++mask){
        Fighter f;
        f.severed=mask&1;
        f.disarmed=mask&2;
        f.legLost=mask&4;
        f.legRight=mask&8;
        f.bothFeet=mask&16;
        f.bothLegsLost=mask&32;
        for(int ankle=0;ankle<3;++ankle){
            f.ankle=ankle>0;f.rightFoot=ankle==2;
            auto in=SupportInput::from(f);
            RecoverySupport r;
            for(int frame=0;frame<200;++frame){
                const auto pose=r.update(.016f,in);
                for(int j=0;j<2;++j){
                    assert(in.usable[j].palm!=f.missingArm(j==1));
                    assert(in.usable[j].knee!=f.missingLeg(j==1));
                    assert(in.usable[j].sole!=f.missingFoot(j==1));
                    if(f.missingArm(j==1))assert(pose.side[j].palm==0);
                    if(f.missingLeg(j==1))assert(pose.side[j].knee==0);
                    if(f.missingFoot(j==1))assert(pose.side[j].sole==0);
                }
                if(f.bothFeet||f.legLost||f.bothLegsLost||f.ankle)assert(pose.height==0);
            }
        }
    }
    puts("192 support scenarios passed");
}
