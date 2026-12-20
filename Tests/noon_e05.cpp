#include "../Source/BBAEBIUS/ArmoryVisit.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace Sand;
using Shop::Visit;

int main(){
    for(int hz:{10,30,60,120})for(int skip:{0,1}){
        Game g;g.selectSeries(Series::Story);g.restart();
        float dt=1.f/hz;
        g.b.hp=0;for(int i=0;i<=hz;i++)g.tick(dt,0);
        Visit v;v.begin(g,0);v.enterRoom(g);
        int departures=0;
        auto run=[&](int keys,int count){
            for(int i=0;i<count;i++){
                departures+=v.advance(g,dt,keys);
                assert(v.position.x>=-3.16f||v.position.y<=.12f);
                assert(v.eye().z>=.70f&&fabsf(v.direction().len()-1)<.0005f);
                assert(v.fade()>=0&&v.fade()<=1);
            }
        };
        run(Forward,hz);run(Shove,hz);run(0,1);run(Shove,hz*3);
        assert(v.sold&&g.purse.gold==15);
        run(Back,hz/2);run(Right,hz);run(0,1);
        assert(v.atDoor()&&!departures&&v.stage==Visit::Explore);
        run(Left,hz/2);run(Back,hz);
        assert(v.atBed()&&v.position.x== -3.16f);
        run(Light,1);assert(v.stage==Visit::Explore);
        run(Shove,hz/2);assert(v.stage==Visit::Recline);
        auto eye=v.eye();run(Heavy,1);
        assert((eye-v.eye()).len()<.01f);run(0,hz*2);
        assert(!v.rested&&v.atBed());
        run(Shove,hz*2);assert(v.stage==Visit::Night&&v.eye().z<.8f);
        auto saved=v.saveRest();
        Visit resume;resume.begin(g,Shove);
        auto invalid=saved;invalid.bout++;
        assert(!resume.restoreRest(g,invalid,Shove));
        assert(resume.restoreRest(g,saved,Shove));
        assert((resume.eye()-v.eye()).len()<.001f);
        v=resume;
        if(skip)run(Jump,1);else run(0,2*hz);
        assert(v.stage==Visit::Dawn||v.stage==Visit::Wake);
        run(Shove,3*hz);
        assert(v.rested&&v.stage==Visit::Explore&&!departures);
        assert(v.restoreRest(g,v.saveRest(),Shove));
        assert(dot(v.direction(),(Visit::Door-v.eye()).unit())>.999f);
        run(Forward,hz);assert(v.atDoor());
        run(Shove,2*hz);
        assert(departures==1&&g.purse.gold==15);
        assert(g.leaveArmory()&&!g.leaveArmory()&&g.level==2&&g.purse.gold==15);
        assert(!v.restoreRest(g,saved,0));
        printf("%d Hz skip %d, cancel, resume, hold, 1 purchase, 1 departure OK\n",hz,skip);
    }
}
