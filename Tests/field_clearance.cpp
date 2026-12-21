#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include "Duel.h"
#include "ReinMotion.h"

int main(){
    using namespace Sand;
    int samples=0;
    for(int hz:{24,30,60,120,240})for(int level:{1,4,5}){
        ReinMotion reins;
        for(int step=0;step<hz;++step)reins.update(1.f/hz,1.68f,1,0,true);
        assert(reins.amount>.999f);
        for(int step=0;step<hz;++step)reins.update(1.f/hz,1.68f,1,0,false);
        assert(reins.amount<.001f);
        float prev=1.f;
        for(int deg=0;deg<=180;deg++){
            Game game;
            game.field=true;
            game.level=level;
            game.climate.forced=Climate::Clear;
            game.round();
            game.a.p={0,0,0};
            game.b.p=dir(Tau*deg/360.f)*.97f;
            game.a.face={1,0,0};
            game.focused=false;
            game.b.root=1;
            game.think=20;
            game.tick(1.f/hz,0);
            float d=game.distance();
            if(level==1)assert(fabsf(d-1.04f)<.002f);
            else{
                assert(fabsf(d-1.68f)<.002f);
                ReinMotion pose;
                for(int k=0;k<hz;++k)pose.update(1.f/hz,d,dot(game.a.face,game.b.p.unit()),0,true);
                if(deg==0)assert(pose.amount>.999f);
                if(deg>=90)assert(pose.amount<.001f);
                assert(pose.amount<=prev+.0001f);
                prev=pose.amount;
            }

            ++samples;
        }
    }
    printf("Mounted forward, flank and on-foot clearance: %d samples passed\n",samples);
}
