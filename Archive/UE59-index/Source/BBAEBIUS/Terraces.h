#pragma once
#include "Scene.h"
namespace Sand {
struct Spectacle {
    struct Flower{V start,end;float t=2,spin=0;Tint c=0;};
    Flower flowers[96];
    float cheer=0,boo=0,previous=0,since=0,storm=0;
    int taken=0,thrown=0;
    Dice dice;
    void cast(V p,int n){
        for(int i=0;i<n;i++){
            auto& f=flowers[(thrown++)%96];
            V D=dir(dice.roll()*Tau);
            f.start=p+D*(4+dice.roll()*5)+Up*(4.2f+dice.roll()*3.6f);
            if(p.len()>105){
                V Out=p.unit();
                f.start=Out*122.2f+Out.right()*(dice.roll()*12-6)+Up*(1.75f+dice.roll()*.59f);
            }
            f.end=p+D*(.35f+dice.roll()*3.8f)+Up*.047f;f.t=0;
            f.spin=dice.roll()*Tau;
            Tint reds[]={0xc02438,0xf3bf88,0xe5cdac,0xa81b43,0xf89c3f};
            f.c=reds[i%5];
        }
    }
    void step(const Game& g,float dt,bool title){
        for(auto& f:flowers)f.t+=dt;
        if(title||g.roundTime<previous){
            boo=cheer=since=0;for(auto& f:flowers)f.t=3;
        }
        if(title)return;
        previous=g.roundTime;
        cheer=fmaxf(0,cheer-dt*.51f);boo=fmaxf(0,boo-dt*.44f);
        if(g.phase==Fight){
            since=g.distance()<7?since+dt:0;
            if(g.sounds&Hit){
                if(g.a.flash>0)boo=.84f;
                else cheer=.78f;
                since=0;
            }
            if(since>7){boo=1;since=0;}
            if(g.perfect>.66f&&(g.sounds&Clash)){cheer=1;cast(g.a.p,23);}
        }else if(g.wait<dt*1.1f && previous>0){
            if(g.phase==Defeat)boo=1;
            else {cheer=1;cast(mix(g.a.p,g.b.p,.5f),76);}
        }
    }
    void petals(Mesh& m,float clock)const{
        m.size=0;
        for(auto& f:flowers){
            float u=cap(f.t*.87f);
            V C=mix(f.start,f.end,u)+Up*(u*(1-u)*5.4f);
            float spin=f.spin+cap(f.t,0,1.15f)*6;
            V X=dir(spin),Y=mix(X.right(),Up,sinf(clock*5+spin)*(1-u)*.93f);
            float r=f.t<2.3f?.067f:0;
            m.tri(C-X*r,C+Y*(.22f*r),C+X*r,0x536337);
            for(int i=0;i<5;i++){
                float a=Tau*i/5;
                V P=X*cosf(a)+Y*sinf(a),S=X*sinf(a)-Y*cosf(a);
                m.quad(C,C+(P+S)*(.43f*r),C+P*r+Up*(.23f*r),C+(P-S)*(.43f*r),f.c);
            }
        }
    }
};
// Teams carry different standards. Each is visible on the approach and in peripheral vision.
inline void battlefield(Mesh& mesh){
    Dice d;
    for(int i=0;i<172;i++){
        float angle=Tau*i/172;
        V e=dir(angle),s=e.right();
        V p=e*(117.7f+d.roll()*1.7f);
        float h=2.8f+d.roll()*4.15f;
        mesh.rod(p,p+Up*h,.066f,.049f,Leather,8,s);
        mesh.rod(p+Up*h,p+Up*(h+.43f),.11f,.002f,Brass,8,s);
        if(i%3)continue;
        mesh.rod(p+Up*h-s*.81f,p+Up*h+s*.81f,.05f,.05f,Brass,6,Up);
        V q=p+Up*h;
        for(int j=0;j<12;j++){
            V top=q-Up*(j*.18f)-e*(.15f*sinf(i+j*.87f)),low=q-Up*((j+1)*.18f)-e*(.15f*sinf(i+(j+1)*.87f));
            mesh.quad(top-s*.68f,top+s*.68f,low+s*.68f,low-s*.68f,j==10?0xae8d53:i%2?0x711921:0x18343f);
        }
    }
    for(int i=0;i<1600;i++){
        auto A=dir(d.roll()*Tau);
        V P=A*(10+sqrtf(d.roll())*108);
        if(i%4==0){
            V Top=P+Up*(.34f+d.roll()*.37f)+A*(.28f*d.roll());
            mesh.rod(P,Top,.011f,.009f,Leather,4);
            mesh.tri(Top,Top-(Top-P)*.18f,Top+A.right()*.026f,0xddcfaa);
        }else if(i%11==0){
            mesh.rod(P,P+Up*.065f,.28f,.31f,i%2?Iron:Leather,14);
            mesh.rod(P+Up*.065f,P+Up*.083f,.31f,.30f,Brass,14);
            mesh.rod(P+Up*.083f,P+Up*.124f,.283f,.083f,i%2?0x5b2020:0x213133,14);
        }
    }
}
}
