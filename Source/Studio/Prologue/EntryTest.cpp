#include "Entry.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

int main(){
    using ArenaStory::Entry;
    for(int hz:{30,60,120}){
        Entry e;
        e.reset(true);
        float x=Entry::Start,y=0;
        float dt=1.f/hz;
        for(int i=0;i<30*hz;++i)e.tick(x,dt);
        assert(e.holding()&&!e.moving&&e.clock==0);
        float crossed=0;
        for(int i=0;i<hz*5;++i){
            float oldX=x,oldY=y;
            x+=dt*6.44f;
            y+=dt*2.f;
            e.collide(oldX,oldY,x,y);
            e.tick(x,dt);
            if(e.lift<2.3f)assert(x<=Entry::Door-.5f);
            if(x<Entry::Front)assert(std::abs(y)<Entry::Width);
            if(e.entered&&!crossed)crossed=(i+1)*dt;
        }
        assert(e.entered&&e.impacts==1&&e.links==17&&e.outside==1);
        assert(crossed>1.5f&&crossed<2.3f);
        assert(e.cameraFraction(-118,0,1.6f,-4,0,0)<.25f);
        e.reset(false);
        assert(!e.holding()&&!e.entered&&e.lift==0);
        e.tick(-106,dt);
        assert(!e.moving);
        std::printf("Entry %dHz clear=%.3fs\n",hz,crossed);
    }
}
