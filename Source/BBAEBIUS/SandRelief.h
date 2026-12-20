#pragma once
#include <cmath>

// World centimetres, independent of the simulation RNG. The same low frequency
// surface is used by the sand vertices, the collision mesh and limb contacts.
// M_Harena adds its finer grain and temporary footprint impressions on top.
namespace Sand::Harena {
inline float ramp(float a,float b,float t){
    const float x=fmaxf(0,fminf(1,(t-a)/(b-a)));
    return x*x*(3-2*x);
}
inline float bed(float x,float y){
    const float d=x*x+y*y;
    if(d>=12200.f*12200.f)return 0;
    const float r=sqrtf(d);
    // Packed entrance lane between the gates. Small windrows gather along the
    // two shoulders, broken up by cross traffic in the middle of the arena.
    const float cross=y+41*sinf(x*.004f)+17*sinf((x+y)*.011f);
    const float track=fabsf(cross);
    const float wear=ramp(70,345,track);
    const float lip=ramp(165,270,track)*(1-ramp(270,450,track));
    const float wind=.0061f*x-.0093f*y+.81f*sinf(.0053f*y+.002f*x);
    const float broad=.84f*sinf(.0041f*x+.0036f*y)+.63f*sinf(wind)+
                      .47f*sinf(.0027f*x-.0068f*y+1.16f*sinf(.0037f*x));
    const float near=1-ramp(845,2930,r);
    const float small=near*(.34f*sinf(.027f*cross+wind)+
        .24f*sinf(.033f*x-.019f*y+1.22f*sinf(.014f*y))+
        .105f*sinf(.069f*x+.057f*y+.51f*sinf(.038f*cross)));
    const float banks=ramp(10080,11800,r)*(2.65f+.78f*sinf(.009f*x+.004f*y));
    return (1-ramp(11900,12200,r))*
        (broad*(.73f+.42f*wear)+small+lip*(1.38f+.46f*sinf(wind))+banks);
}
struct Gradient {float x,y;};
inline Gradient slope(float x,float y){
    return {(bed(x+3,y)-bed(x-3,y))/6,(bed(x,y+3)-bed(x,y-3))/6};
}
// Accumulations originate at the walls and the edges of the entrance lanes.
// Small clusters share an anchor, but never form a regularly spaced ring.
struct Fragment {float x,y,width,angle;};
template<class R,class Add> void fragments(R roll,bool loose,Add add){
    constexpr float turn=6.283185307f;
    const int groups=loose?89:328;
    for(int i=0;i<groups;++i){
        const float u=roll(),a=turn*roll(),v=roll();
        float x=0,y=0,scatter=0;
        if(u<.62f){
            const float radius=11732.f-970.f*v*v;
            x=radius*cosf(a);y=radius*sinf(a);scatter=55+71*roll();
        }else if(u<.84f){
            x=(roll()<.5f?-1.f:1.f)*(1230+10100*v);
            y=(roll()<.5f?-1.f:1.f)*(321+245*roll());
            scatter=47+85*roll();
        }else{
            const float radius=1460.f+9080.f*v;
            x=radius*cosf(a);y=radius*sinf(a);scatter=74+95*roll();
        }
        const int pieces=loose?1+int(roll()*3):3+int(roll()*8);
        for(int k=0;k<pieces;++k){
            const float b=roll()*turn,s=roll()*scatter;
            const float width=loose?5.7f+5.1f*roll():1.6f+6.1f*roll()*roll();
            add(Fragment{x+cosf(b)*s,y+sinf(b)*s,width,roll()*turn});
        }
    }
    // A few loose stones can still be nudged by a boot near the duelling
    // area. Keep spawn, the centre line and the practice dummy clear.
    for(int i=0;i<(loose?5:28);++i){
        const float x=1170*(2*roll()-1);
        const float side=i%2?1.f:-1.f;
        const float y=side*(376+624*roll());
        add(Fragment{x,y,loose?5.6f+2.4f*roll():1.6f+3.5f*roll(),roll()*turn});
    }
}
}
