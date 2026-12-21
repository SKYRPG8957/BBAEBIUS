// Compile against the field workspace's Source/BBAEBIUS include directory.
// No engine assets are needed for the movement and timing checks.
#include <cstdio>
#include <initializer_list>
#include <cmath>
#include "Duel.h"
int main(){
    using namespace Sand;
    bool passed=true;
    for(int level:{4,5})for(int condition:{Climate::Clear,Climate::Storm,Climate::Winter}){
        for(int hz:{30,60,120}){
            Game game;
            game.field=true;
            game.level=level;
            game.climate.forced=condition;
            game.round();
            if(!game.a.mounted)return 2;
            const V axis=game.forward();
            game.a.p=axis*(-game.radius());
            const float dt=1.f/hz;
            int frames=0;
            float high=0;
            while(frames<25*hz && dot(game.a.p,axis)<game.radius()-.001f){
                // Clear the measurement line. Keep ordinary terrain, input,
                // acceleration, turning, weather and stamina code active.
                game.b.p=axis.right()*100.f;
                game.tick(dt,Forward);
                high=fmaxf(game.a.speed,high);
                ++frames;
            }
            const float seconds=frames*dt;
            bool clear=condition==Climate::Clear;
            bool ok=game.a.mounted && (clear?fabsf(seconds-15.f)<.5f:seconds>=15.f&&seconds<25.f);
            const char* weather=clear?"clear":condition==Climate::Storm?"storm":"winter";
            passed&=ok;
            printf("level=%d %s hz=%d distance=%.2fm peak=%.3fm/s duration=%.3fs %s\n",
                level,weather,hz,game.radius()+dot(game.a.p,axis),high,seconds,ok?"OK":"CHECK");
        }
    }
    return passed?0:1;
}
