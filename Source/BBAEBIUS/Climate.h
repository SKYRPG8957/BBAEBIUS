#pragma once
#include "Fighter.h"
namespace Sand {
struct Climate {
    Dice random;
    enum Sky{Clear,Storm,Winter};
    int sky=Clear,forced=-1;
    float rain=0,snow=0,water=0,ice=0,next=20,bolt=0,thunder=0;
    V impact;
    int struck=0;
    void season(int level){
        sky=forced>=0?forced:level%5==3?Winter:level%5==2||level%5==0?Storm:Clear;
        rain=sky==Storm?.68f:0; snow=sky==Winter?.62f:0;
        water=rain*.65f;ice=snow*.72f;next=14+random.roll()*12;
        bolt=thunder=0;struck=0;
    }
    void flash(Fighter& a,Fighter& b,V point){
        impact=point;bolt=.37f;thunder=.64f;
        Fighter* f[]={&a,&b};
        for(int i=0;i<2;i++){
            if((f[i]->p-point).len()<1.25f && f[i]->hp>0){
                f[i]->hp=fmaxf(0,f[i]->hp-39);
                f[i]->stun=1.4f;f[i]->flash=.19f;f[i]->interrupt();
                f[i]->lastZone=Chest;struck=i+1;
                f[i]->push=(f[i]->p-point).unit();
                if(f[i]->hp)f[i]->topple(.76f);
                else f[i]->finish(Condition::Incapacitated);
            }
        }
    }
    void update(float dt,Fighter& a,Fighter& b){
        bolt=fmaxf(0,bolt-dt);thunder=fmaxf(0,thunder-dt);
        next-=dt;
        if(next<0){
            next=14+random.roll()*16;
            if(forced<0)sky=sky==Winter?Winter:sky==Clear?Storm:Clear;
        }
        auto ease=[dt](float& value,bool up,float rise,float fall){value=cap(value+dt*(up?rise:-fall));};
        ease(rain,sky==Storm,.48f,.24f);
        ease(snow,sky==Winter,.38f,.13f);
        ease(water,rain>.22f,.129f,.028f);
        ease(ice,snow>.34f,.093f,.017f);
        if(rain>.64f && thunder<=0 && random.roll()<dt*.18f){
            // Most strikes fall harmlessly outside the fighting line.
            float r=random.roll();
            V Spot=r<.0025f?a.p:r<.005f?b.p:dir(random.roll()*Tau)*(32+random.roll()*83);
            flash(a,b,Spot);
        }
    }
};
}
