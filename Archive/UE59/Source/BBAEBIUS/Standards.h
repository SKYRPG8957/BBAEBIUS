#pragma once
#include "Scene.h"
namespace Sand {
// Each cloth strip is fixed at its top edge. A travelling fold carries the edge embroidery.
inline void standards(Mesh& mesh,float clock){
    mesh.size=0;
    for(int i=0;i<48;i++){
        float angle=i*Tau/48;
        V axis=dir(angle),side=axis.right();
        V anchor=axis*130.65f+Up*10.4f;
        float len=anchor.z>3?5.2f:1.36f;
        auto cloth=[&](float x,float t){
            float wave=sinf(5*x+clock*1.3f+i+t*4);
            float ripple=sinf(x*19+t*2+clock*.86f);
            float depth=.047f*ripple+t*(.185f*wave+.12f);
            float hem=.46f*x*x*t*t*t*t;
            return anchor-axis*depth+side*(x*1.26f+t*t*.15f*sinf(clock+i))+Up*(hem-len*t);
        };
        for(int j=0;j<18;j++)for(int k=0;k<22;k++){
            float x=j/9.f-1,t=k/22.f;
            bool edge=j==1||j==16||k==20;
            float f=fabsf(x+.055f)+1.85f*fabsf(t-.405f);
            bool pattern=f>.36f&&f<.51f;
            Tint color=edge||pattern?0xb98749:shade(i%5==0?0x242a33:0x6b1320,.81f+.15f*cosf(j*2.1f));
            mesh.quad(cloth(x,t),cloth(x+1/9.f,t),cloth(x+1/9.f,t+1/22.f),cloth(x,t+1/22.f),color);
        }
        mesh.rod(anchor-side*1.55f,anchor+side*1.55f,.04f,.04f,Brass,10,Up);
    }
}
}
