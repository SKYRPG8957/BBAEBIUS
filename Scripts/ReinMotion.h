#pragma once
#include <cmath>

namespace Sand {
// Critically damped rein pressure. Use the exact constant-goal step so the
// horse neither snaps at the melee boundary nor drifts at low frame rates.
struct ReinMotion {
    float amount=0,velocity=0;
    static float smooth(float t){
        if(t<=0)return 0;
        if(t>=1)return 1;
        return t*t*(3.f-2.f*t);
    }
    float update(float dt,float distance,float facing,float speed,bool riding){
        float demand=riding?smooth((4.4f-distance)/2.1f)*smooth((facing-.44f)/.46f)
                              *smooth((13.f-speed)/8.f):0;
        if(dt<=0)return amount;
        float k=demand>amount?16.f:10.f;
        float decay=std::exp(-k*dt);
        float start=amount-demand;
        float step=(velocity+k*start)*dt;
        amount=demand+decay*(start+step);
        velocity=decay*(velocity-k*step);
        if(amount<0){amount=0;velocity=0;}
        if(amount>1){amount=1;velocity=0;}
        return amount;
    }
};
}
