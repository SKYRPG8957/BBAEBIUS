#pragma once
#include "Scene.h"
namespace Sand{
constexpr Tint Gilt=0xcf9858,Edge=0xdce1dd,Steel=0x86939c,Dark=0x2d3030;
inline void blade(Mesh& m,bool mace){
    V y={0,1,0};
    m.rod(Up*-.156f,Up*.127f,.018f,.017f,Leather,24);
    for(int j=-7;j<6;j++)m.rod(Up*(j*.016f),Up*(j*.016f+.003f),.0186f,.019f,Dark,24);
    m.rod(Up*-.18f,Up*-.149f,.012f,.037f,Gilt,32);
    m.rod(Up*-.149f,Up*-.106f,.037f,.02f,Iron,32);
    m.rod(Up*-.11f,Up*-.098f,.024f,.024f,Gilt,32);
    if(mace){
        m.rod(Up*.1f,Up*.825f,.018f,.025f,Iron,24);
        m.rod(Up*.69f,Up*.936f,.043f,.039f,Gilt,24);
        for(int j=0;j<8;j++){
            V r=dir(j*Tau/8);
            m.quad(Up*.68f,Up*.798f+r*.125f,Up*.88f+r*.103f,Up*.95f,Steel);
            m.rod(Up*.798f+r*.125f,Up*.88f+r*.103f,.012f,.009f,Edge,8);
        }
        return;
    }
    m.rod(Up*.078f,Up*.117f,.025f,.043f,Gilt,32);
    for(float sign:{1.f,-1.f}){
        m.rod(Up*.112f,Up*.094f+y*sign*.124f,.025f,.009f,Iron,16,Up);
        m.rod(Up*.094f+y*sign*.108f,Up*.094f+y*sign*.128f,.014f,.009f,Gilt,16,Up);
    }
    // Diamond section, bevel and hollow fuller on each face.
    float h[]={.115f,.18f,.42f,.82f,.975f,1.14f};
    float w[]={.037f,.046f,.034f,.035f,.029f,.0002f};
    for(int i=1;i<6;i++)for(float sign:{1.f,-1.f})for(float side:{-1.f,1.f}){
        auto Point=[&](int j,float d,float x){return V{sign*x*w[j],side*w[j]*d,h[j]};};
        auto Strip=[&](float a,float b,float c,float d,Tint col){
            m.quad(Point(i-1,a,b),Point(i-1,c,d),Point(i,c,d),Point(i,a,b),col);
        };
        Strip(0,.15f,.18f,.24f,Iron);
        Strip(.18f,.24f,.84f,.08f,Steel);
        Strip(.84f,.08f,1,0,Edge);
    }
}
// Mounted spiculum with a faceted leaf, a wrapped grip and a socketed butt.
// Collision follows the actual iron blade. The ash haft is not a cutting edge.
constexpr float LanceRoot=1.16f,LanceTip=1.96f;
inline void lance(Mesh& m){
    V cross={1,0,0},thick={0,1,0};
    m.rod(Up*-.58f,Up*1.28f,.019f,.0155f,0x723c21,20);
    m.rod(Up*-.71f,Up*-.59f,.001f,.024f,Iron,18);
    m.rod(Up*-.59f,Up*-.54f,.024f,.021f,Gilt,18);
    m.rod(Up*-.21f,Up*.28f,.021f,.021f,Leather,18);
    for(int j=0;j<15;++j){
        float z=j*.03f-.183f;
        m.rod(Up*z,Up*(z+.004f),.0216f,.0216f,Dark,16);
    }
    for(float z:{-.225f,.28f,.94f,1.06f,1.13f})
        m.rod(Up*z,Up*(z+.022f),.023f,.021f,Gilt,22);
    m.rod(Up*1.15f,Up*1.35f,.025f,.016f,Steel,24);
    float station[]={LanceRoot,1.32f,1.49f,1.68f,1.84f,LanceTip};
    float radius[]={.016f,.039f,.062f,.044f,.027f,.0003f};
    for(int j=0;j<5;j++)for(float s:{-1.f,1.f})for(float face:{-1.f,1.f}){
        auto v=[&](int n,float w,float k){
            return Up*station[n]+cross*(s*w*radius[n])+thick*(face*k*radius[n]);
        };
        auto band=[&](float a,float b,float h,float k,Tint tone){
            m.quad(v(j,a,h),v(j,b,k),v(j+1,b,k),v(j+1,a,h),tone);
        };
        band(0,.24f,.37f,.18f,Iron);
        band(.24f,.85f,.18f,.055f,Steel);
        band(.85f,1,.055f,0,Edge);
    }
}
inline void buckler(Mesh& m,int style){
    Tint Dye[]={0x4c1610,0x1b2828,0x473922,0x3a1929,0x181a20,0x172b36};
    Tint Alloy=style<0?Steel:Gilt;
    m.rod(Up*.026f,Up*.07f,.333f,.342f,Dark,72);
    m.rod(Up*.068f,Up*.09f,.35f,.35f,Alloy,80);
    m.rod(Up*.09f,Up*.14f,.332f,.108f,Dye[style<0?5:style],88);
    m.rod(Up*.132f,Up*.15f,.128f,.123f,Alloy,56);
    m.rod(Up*.15f,Up*.182f,.104f,.068f,Iron,56);
    m.rod(Up*.182f,Up*.193f,.068f,.03f,Gilt,48);
    for(int i=0;i<40;i++){
        V r=dir(i*Tau/40),t=r.right();
        V rivet=r*.318f+Up*.093f;
        m.rod(rivet,rivet+Up*.007f,.007f,.004f,Gilt,10);
        if(i%5)continue;
        V o=r*.17f+Up*.128f;
        m.quad(o-t*.032f,r*.303f+Up*.099f,o+t*.032f,r*.127f+Up*.139f,Alloy);
        m.rod(o,o+Up*.008f,.009f,.005f,Edge,12);
    }
}
inline void helmet(Mesh& m,int style){
    Tint Base=style==4?Gilt:style%2?Steel:Iron;
    Tint Rim=style%2?Iron:Gilt;
    for(int j=0;j<13;j++){
        float a=j*.119f,b=(j+1)*.119f;
        m.rod(Up*(.058f+.141f*sinf(a)),Up*(.058f+.141f*sinf(b)),.143f*cosf(a),.143f*cosf(b),Base,48,{1,0,0},.88f);
    }
    m.rod(Up*.048f,Up*.062f,.15f,.154f,Rim,56,{1,0,0},.87f);
    m.rod(Up*.056f,Up*.069f,.173f,.158f,Base,56,{1,0,0},.87f);
    for(int i=0;i<48;i++){
        auto P=[](int k,float z){
            float a=k*Tau/48;
            return V{cosf(a)*.144f,sinf(a)*.123f,z};
        };
        float H=(i<6||i>=42)?.011f:.054f;
        float L=(i<8||i>=40)?-.084f:-.054f;
        m.quad(P(i,L),P(i+1,L),P(i+1,H),P(i,H),Base);
        m.rod(P(i,L),P(i+1,L),.004f,.004f,Rim,8);
        if(i%2==0)m.rod(P(i,-.02f),P(i,-.02f)*1.027f,.005f,.004f,Rim,8);
    }
    m.box({.144f,0,.01f},{.008f,0,0},{0,.011f,0},{0,0,.057f},Rim);
    if(style>=1){
        for(int i=0;i<92;i++){
            float a=i*.022f-.65f;
            V r={sinf(a),0,cosf(a)};
            m.rod(Up*.068f+r*.13f,Up*.068f+r*(.22f+.055f*(style==4)+.008f*sinf(i*59.f)),
                  .006f,.004f,style==3?Dark:Wine,6,{0,1,0},1.8f);
        }
    }
}
}
