#include "../Source/BBAEBIUS/ArmorerGoods.h"
#include "../Source/BBAEBIUS/ArmoryVisit.h"
#include "../Source/BBAEBIUS/StoryEntrance.h"
#include "../Source/BBAEBIUS/BossEntrance.h"
#include <cassert>
#include <cstdio>
#define BBAEBIUS_VAULT_NATIVE
#include "../Source/BBAEBIUS/VaultCheck.inl"
using namespace Sand;
int main(){
    for(int target=2;target<=NoonLength;++target){
        Game g;Shop::Visit v;StoryEntrance gate;BossEntrance cast;
        SetUpRack(g,v,target);
        int out=0,live=0,shot=0;
        assert(g.purse.gold==45);
        for(int n=1;n<=930;++n){
            constexpr float dt=1.f/30;
            if(!out){
                float turn=0;int keys=RackKeys(n,turn);
                bool leaving=v.advance(g,dt,keys,turn);
                g.tick(dt,0);
                if(n==72)assert(v.rack&&v.rackId==Armorer::Sword);
                if(n==226)assert(v.rack&&g.purse.weapon==Armorer::Spear);
                if(n==388)assert(v.resting());
                if(n==524)assert(v.rested&&v.atDoor());
                if(leaving){
                    assert(g.leaveArmory());Shop::fitPlayer(g);
                    assert(gate.revisit(g));out=n;
                }
            }else if(gate.active())gate.advance(g,dt,false);
            else if(cast.active()||cast.present(g)){cast.advance(dt,false);shot+=cast.call;}
            else if(!live)live=n;
        }
        assert(out&&live&&shot==1&&gate.calls==1&&g.level==target&&g.purse.gold==45);
        printf("%d: door %d -> fight %d\n",target,out,live);
    }
}
