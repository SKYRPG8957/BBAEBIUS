#pragma once
#include "Duel.h"

namespace Sand {
// A finite, two-sided query in the local metre frame of one rigid part.
// The blade and the spray use the very same exposed triangles. Ignore UV
// seams and degenerate tips, accept shared edges once, keep the first face.
struct SurfaceHit {
    V point{},normal{};
    float at=2;
    int face=-1;
    bool intersect(V a,V b,V c,V start,V end,int which){
        const V ray=end-start,ab=b-a,ac=c-a,n=cross(ab,ac);
        const float det=dot(n,ray);
        if(!(fabsf(det)>1.e-12f))return false;
        const float t=dot(n,a-start)/det;
        if(!(t>=0&&t<=1&&t<at))return false;
        const V crossRay=cross(ray,start-a);
        const float u=dot(ac,crossRay)/det,v=-dot(ab,crossRay)/det;
        if(!(u>=-.00005f&&v>=-.00005f&&u+v<=1.00005f))return false;
        const float scale=dot(n,n);
        if(!(scale>1.e-20f))return false;
        at=t;point=mix(start,end,t);normal=n*((det>0?-1.f:1.f)/sqrtf(scale));face=which;
        return true;
    }
};
}
