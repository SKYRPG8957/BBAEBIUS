#pragma once
#include "Scene.h"
namespace Sand {
// Each cloth strip is fixed at its top edge. A travelling fold carries the edge embroidery.
inline void standards(Mesh& mesh,float clock,int begin=0,int end=48,bool far=false){
    mesh.size=0;
    for(int i=begin;i<end;i++){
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
        // Keep both rows of trim and the pointed hem. Share sample points
        // between adjoining cells instead of evaluating each four times.
        constexpr int cols[]={0,1,2,4,6,8,9,10,12,14,16,17,18};
        constexpr int rows[]={0,2,4,6,7,8,9,10,11,12,14,16,18,20,21,22};
        const int W=far?12:18,H=far?15:22;
        auto col=[&](int j){return far?cols[j]:j;};
        auto row=[&](int k){return far?rows[k]:k;};
        V sample[19][23];
        for(int j=0;j<=W;j++)for(int k=0;k<=H;k++)
            sample[j][k]=cloth(col(j)/9.f-1,row(k)/22.f);
        for(int j=0;j<W;j++)for(int k=0;k<H;k++){
            float x=(col(j)+col(j+1))/18.f-1,t=(row(k)+row(k+1))/44.f;
            bool edge=col(j)==1||col(j)==16||row(k)==20;
            float f=fabsf(x)+1.85f*fabsf(t-.428f);
            bool pattern=f>.36f&&f<.51f;
            Tint color=edge||pattern?0xb98749:shade(i%5==0?0x242a33:0x6b1320,.81f+.15f*cosf(j*2.1f));
            mesh.quad(sample[j][k],sample[j+1][k],sample[j+1][k+1],sample[j][k+1],color);
        }
        mesh.rod(anchor-side*1.55f,anchor+side*1.55f,.04f,.04f,Brass,10,Up);
    }
}
}
