#pragma once
#include "Duel.h"

namespace Sand {
// User choices persist over round changes. Target lock always stays optional.
struct CameraControl {
    float distance=375,shoulder=1;
    bool eyes=false;
    void input(bool toggle,bool swap,int wheel){
        if(toggle)eyes=!eyes;
        if(swap)shoulder=-shoulder;
        if(wheel>0){
            if(distance<=118)eyes=true;
            else if(!eyes)distance=cap(distance-34,118,555);
        }else if(wheel<0){
            if(eyes)eyes=false;
            else distance=cap(distance+34,118,555);
        }
    }
    // Fraction of a straight boom from a point inside the sand cylinder.
    // Solve the exact ray/cylinder intersection, including the ground plane.
    static float fraction(V from,V arm,float radius,float floor=.22f){
        float u=1;
        if(arm.z<0)u=cap((from.z-floor)/(-arm.z));
        from.z=arm.z=0;
        float length=dot(arm,arm);
        if(length>1.e-6f&&dot(from+arm*u,from+arm*u)>radius*radius){
            float c=dot(from,from)-radius*radius;
            float b=dot(from,arm);
            u=cap((-b+sqrtf(fmaxf(0,b*b-length*c)))/length,0,u);
        }
        return u;
    }
};
}
