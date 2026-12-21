#include <cstdio>
#include <initializer_list>
#include "FieldPilot.h"
static bool guardWindow(int hz, float lead){
    using namespace Sand;
    Game g;
    g.field=true;
    g.restart();
    g.a.p={0,0,0};
    g.b.p={1.4f,0,0};
    g.a.face={1,0,0};
    g.b.face={-1,0,0};
    g.focused=true;
    g.b.move=Slash;
    g.b.swing=.38f+lead;
    g.b.wind=.3f;
    g.b.cool=1;
    g.think=1;
    for(int i=0;i<hz/3;++i)g.tick(1.f/hz,Guard);
    if(lead<.145f)return g.parries==1&&g.perfect>0&&g.a.guard>=99&&g.b.stun>0;
    return !g.parries&&!g.perfect&&g.a.guard<99;
}
int main(){
    using namespace Sand;
    bool pass=true;
    for(int hz:{30,40,45,48,50,60,75,90,100,120,144,165,240}){
        Game g;
        g.field=true;
        g.climate.random.seed=1926;
        g.restart();
        bool crown=false,endless=false,lost=false;
        int counters=0;
        for(int frame=0;frame<hz*225;frame++){
            int keys=0;
            if(g.phase==Fight){
                if(lost)break;
                if(!endless)keys=fieldButtons(g);
            }else if(g.wait>1.3f){
                if(g.phase==Champion){crown=true;counters=g.parries;keys=ContinueRun;}
                else if(g.phase==Reward){endless=g.endless;keys=One;}
                else {lost=true;keys=Restart;}
            }
            g.tick(1.f/hz,keys);
        }
        bool windows=guardWindow(hz,.10f)&&guardWindow(hz,.22f);
        bool success=counters>0&&windows&&crown&&endless&&lost&&g.level==1&&g.phase==Fight&&!g.endless;
        printf("%d Hz window=%d crown=%d parries=%d endless=%d defeat=%d restart=%d %s\n",
               hz,windows,crown,counters,endless,lost,g.level==1,success?"PASS":"FAIL");
        pass&=success;
    }
    return pass?0:1;
}
