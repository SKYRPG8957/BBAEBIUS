#pragma once
#include "Scene.h"
#include "CrowdWave.h"

namespace Sand {
// Forum.inl leaves the middle three of five blocks open on every fifth span.
// Walk the usable arc inside this sector only. A 0.05-span margin at each
// aisle edge leaves room for both shoes, including the yaw and scale jitter.
inline double gallerySeatAngle(int sector,double fraction) {
    constexpr int spans=132, width=spans/CrowdWave::Sectors;
    static_assert(spans%CrowdWave::Sectors==0);
    const int first=sector*width;
    auto gap=[=](int i){return (i%spans)%5==0 ? .35 : 0.;};
    double usable=width-gap(first)-gap(first+width);
    for(int i=1;i<width;++i)usable-=2*gap(first+i);
    double p=gap(first)+fraction*usable;
    for(int i=1;i<width;++i){
        const double half=gap(first+i);
        if(p>=i-half)p+=2*half;
    }
    return (first+p)*double(Tau)/spans;
}

struct Spectacle {
    static constexpr int MaxFlowers = 96;
    static constexpr float FlowerLife = 2.3f;
    struct Flower { V start, end; float t=FlowerLife, spin=0; Tint c=0; };
    Flower flowers[MaxFlowers];
    int activeFlowers=0;
    CrowdWave wave;
    float cheer=0, boo=0;
    Dice dice; // Presentation only. Never consume a combat or weather roll.

    static int sector(V point) {
        const float angle=atan2f(point.y,point.x);
        const float positive=angle<0 ? angle+Tau : angle;
        return int(positive*CrowdWave::Sectors/Tau)%CrowdWave::Sectors;
    }

    // Call on a discrete parry, victory or tour cue, never on a held input.
    void applaud(V point, CrowdWave::Reach reach) {
        const int s=sector(point);
        wave.emit(CrowdWave::Cheer,s,0,reach);
        wave.emit(CrowdWave::Flowers,s,0,reach);
    }

    void step(const Game& g,float dt,bool title) {
        if (title) {
            if (!wasTitle) *this=Spectacle{};
            wasTitle=true;
            return;
        }
        if (wasTitle || g.roundTime<previous || (level && level!=g.level) ||
            (phase!=Fight && g.phase==Fight)) {
            *this=Spectacle{};
            parries=g.parries; // Game counts parries across consecutive duels.
        }
        previous=g.roundTime;
        level=g.level;
        dt=cap(dt,0,.1f); // Same simulation delta limit as Game::tick.
        for (auto& f:flowers) {
            if (f.t>=FlowerLife) continue;
            f.t+=dt;
            if (f.t>=FlowerLife) --activeFlowers;
        }

        using Reach=CrowdWave::Reach;
        const V middle=mix(g.a.p,g.b.p,.5f);
        if (g.phase==Fight) {
            since=g.roundTime>0 && g.distance()<7 ? since+dt : 0;
            if (g.sounds&Hit) {
                const bool hurt=g.a.flash>0;
                wave.emit(hurt ? CrowdWave::Boo : CrowdWave::Cheer,
                          sector(hurt ? g.a.p : g.b.p),0,Reach::Local,hurt ? .84f : .78f);
                since=0;
            }
            if (g.parries>parries) {
                applaud(g.a.p,Reach::Local);
                since=0;
            }
            if (since>=7) {
                wave.emit(CrowdWave::Boo,sector(middle),0,Reach::Local);
                since=0;
            }
            if (g.climate.bolt>bolt)
                wave.emit(CrowdWave::Rise,sector(g.climate.impact),0,Reach::Local);
        } else if (phase==Fight) {
            // Champion -> Reward is still the same victory.
            if (g.phase==Defeat) wave.emit(CrowdWave::Boo,sector(g.a.p),0,Reach::Whole);
            else applaud(middle,Reach::Whole);
        }
        phase=g.phase;
        parries=g.parries;
        bolt=g.climate.bolt;
        wave.step(dt,g.climate.rain,g.climate.snow);

        cheer=boo=0;
        for (int s=0;s<CrowdWave::Sectors;++s) {
            for (int t=0;t<CrowdWave::Tiers;++t) {
                const auto r=wave.at(s,t);
                cheer+=r.level[CrowdWave::Cheer];
                boo+=r.level[CrowdWave::Boo];
                // Fractional counts follow each arriving front, not the frame rate.
                const float toss=r.arrival[CrowdWave::Flowers];
                if (toss<=0) continue;
                credit+=toss*(phase==Fight ? 2.4f : .9f);
                const int count=int(credit);
                credit-=count;
                for (int i=0;i<count && activeFlowers<MaxFlowers;++i)
                    launch(phase==Fight ? g.a.p : middle,s,t);
            }
        }
        constexpr float cells=CrowdWave::Sectors*CrowdWave::Tiers;
        cheer/=cells;
        boo/=cells;
    }

private:
    int phase=Fight, level=0, parries=0;
    float previous=0, since=0, bolt=0, credit=.5f;
    bool wasTitle=false;

    void launch(V focus,int s,int t) {
        // Keep live throws intact. A full pool drops excess arrivals without a backlog.
        for (auto& f:flowers) {
            if (f.t<FlowerLife) continue;
            const float angle=Tau*(s+.15f+.7f*dice.roll())/CrowdWave::Sectors;
            V out=dir(angle);
            const V spread=dir(dice.roll()*Tau);
            const V scatter=spread*(.35f+dice.roll()*3.8f);
            if (focus.len()>105) {
                // The local section can reach the victor. Distant sections throw
                // towards their own rail rather than across the entire field.
                if (sector(focus)==s) out=focus.unit();
                const float side=dice.roll()*7-3.5f;
                f.start=out*(122.24f+t*1.85f)+out.right()*side+Up*(1.75f+1.15f*t+dice.roll()*.59f);
                if ((focus-f.start).len()>21) focus=out*115.f;
            } else {
                // Retain the existing short, off-camera arc for a central duel.
                const float offset=4+dice.roll()*5;
                f.start=focus+out*offset+Up*(4.2f+dice.roll()*3.6f);
            }
            constexpr Tint palette[]={0xc02438,0xf3bf88,0xe5cdac,0xa81b43,0xf89c3f};
            V landing=focus+scatter;
            if (landing.len()>Game::FieldRadius-.1f) landing=landing.unit()*(Game::FieldRadius-.1f);
            f.end=landing+Up*.047f;
            f.t=0;
            f.spin=dice.roll()*Tau;
            f.c=palette[activeFlowers%5];
            ++activeFlowers;
            return;
        }
    }

public:
    void petals(Mesh& m,float clock)const{
        m.size=0;
        for(auto& f:flowers){
            float u=cap(f.t*.87f);
            V C=mix(f.start,f.end,u)+Up*(u*(1-u)*5.4f);
            float spin=f.spin+cap(f.t,0,1.15f)*6;
            V X=dir(spin),Y=mix(X.right(),Up,sinf(clock*5+spin)*(1-u)*.93f);
            float r=f.t<FlowerLife?.067f:0;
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
