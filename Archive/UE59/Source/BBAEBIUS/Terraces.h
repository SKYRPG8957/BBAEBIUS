#pragma once
#include "Scene.h"
#include "CrowdWave.h"
namespace Sand {
struct Spectacle {
    using Wave=CrowdWave;
    using Reach=Wave::Reach;
    using Cell=Wave::Response;
    struct Flower{V start,end;float t=8,span=1,spin=0;Tint c=0;};
    Flower flowers[160];
    Wave wave;
    float cheer=0,boo=0,previous=0,since=0,storm=0;
    int thrown=0,lastPhase=Fight,lastLevel=-1;
    Dice dice;
    V attention;

    static int sector(V p){
        float angle=atan2f(p.y,p.x);
        if(angle<0)angle+=Tau;
        return int(angle*Wave::Sectors/Tau)%Wave::Sectors;
    }
    void celebrate(V p,Reach reach=Reach::Whole){
        attention=p;
        wave.emit(Wave::Cheer,sector(p),0,reach);
        wave.emit(Wave::Flowers,sector(p),0,reach);
        wave.emit(Wave::Rise,sector(p),0,reach,.85f);
    }
    void castFrom(int arc,float strength){
        // A throw begins at the podium and falls short if the duel is far
        // from the rail. Flower range and airborne time stay coupled.
        int count=1+int(strength*5);
        for(int i=0;i<count;++i){
            auto& f=flowers[(thrown++)%160];
            float angle=(arc+.1f+dice.roll()*.8f)*Tau/Wave::Sectors;
            if(sector(attention)==arc&&attention.len()>102)
                angle=atan2f(attention.y,attention.x)+(dice.roll()-.5f)*.131f;
            V out=dir(angle);
            f.start=out*122.83f+Up*(1.69f+dice.roll()*.52f);
            V target=attention-out*122.83f;
            float distance=cap(target.len()+dice.roll()*4-2,4,9.5f+7*dice.roll());
            V path=mix(out*(-1),target.unit(),cap(1.1f-target.len()*.016f)).unit();
            f.end=out*122.83f+path*distance+out.right()*(dice.roll()*2-1)+Up*.027f;
            f.span=.87f+.039f*distance+dice.roll()*.22f;
            f.t=-dice.roll()*.21f;
            f.spin=dice.roll()*Tau;
            constexpr Tint dyes[]={0xce1536,0xffc488,0xfce4c5,0xa71a43,0xff9d24};
            f.c=dyes[(i+arc)%5];
        }
    }
    void step(const Game& g,float dt,bool title){
        if(title||g.roundTime<previous||lastLevel!=g.level){
            boo=cheer=since=storm=0;
            wave.reset();
            for(auto& f:flowers)f.t=8;
            lastPhase=Fight;lastLevel=g.level;
        }
        previous=g.roundTime;
        if(title||!(dt>0))return;
        for(auto& f:flowers)f.t+=dt;
        if(g.climate.bolt>storm+.01f)
            wave.emit(Wave::Rise,sector(g.climate.impact),0,Reach::Local);
        storm=g.climate.bolt;
        if(g.phase==Fight){
            since=g.distance()<7?since+dt:0;
            if(g.sounds&Hit){
                const bool hurt=g.a.flash>0;
                int arc=sector(hurt?g.a.p:g.b.p);
                wave.emit(hurt?Wave::Boo:Wave::Cheer,arc,0,Reach::Local,.86f);
                if(g.impact>.46f)wave.emit(Wave::Rise,arc,0,Reach::Local,.83f);
                since=0;
            }
            if(since>7){
                wave.emit(Wave::Boo,sector(g.a.p),2,Reach::Whole);
                since=0;
            }
            if(g.perfect>.66f&&(g.sounds&Clash))celebrate(g.a.p,Reach::Local);
        }else if(lastPhase==Fight){
            if(g.phase==Defeat)wave.emit(Wave::Boo,sector(g.a.p),1,Reach::Whole);
            else celebrate(mix(g.a.p,g.b.p,.5f));
        }
        lastPhase=g.phase;
        wave.step(dt,g.climate.rain,g.climate.snow);
        float uproar=0,jeers=0;
        for(int s=0;s<Wave::Sectors;++s){
            for(int tier=0;tier<Wave::Tiers;++tier){
                const Cell cell=wave.at(s,tier);
                uproar+=cell.level[Wave::Cheer];
                jeers+=cell.level[Wave::Boo];
                if(!tier&&cell.arrival[Wave::Flowers]>.18f)castFrom(s,cell.arrival[Wave::Flowers]);
            }
        }
        // Mix the whole bowl with the section closest to the listener.
        const float center=cap(1-g.a.p.len()/126);
        const auto local=wave.at(sector(g.a.p),0);
        constexpr float rooms=float(Wave::Sectors*Wave::Tiers);
        cheer=cap(1.95f*sqrtf(uproar/rooms)+.48f*local.level[Wave::Cheer]*(1-center));
        boo=cap(1.88f*sqrtf(jeers/rooms)+.48f*local.level[Wave::Boo]*(1-center));
    }
    void petals(Mesh& m,float clock)const{
        m.size=0;
        for(auto& f:flowers){
            float u=cap(f.t/f.span);
            V C=mix(f.start,f.end,u)+Up*(u*(1-u)*4.905f*sq(f.span));
            float spin=f.spin+cap(f.t,0,f.span)*6;
            V X=dir(spin),Y=mix(X.right(),Up,sinf(clock*5+spin)*(1-u)*.93f);
            float r=f.t<0?0:.073f*cap((f.span+3.3f-f.t)*2.4f);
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
