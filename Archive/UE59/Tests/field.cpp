#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace Sand;

int main(){
    // Same mounted campaign and guarded late rounds as ArenaVerify.
    for(int hz=30;hz<=120;hz*=2){
        Game G;G.field=true;G.climate.random.seed=1926;G.round();
        for(int i=0;i<240*hz;i++){
            int Keys=0;
            if(G.phase==Defeat||G.phase==Champion)break;
            if(G.phase==Fight){
                Keys=G.focused?0:Focus;
                if(G.a.target!=Head && !(G.prev&Aim))Keys|=Aim;
                if((G.b.p-G.a.p).len()>1.7f)Keys|=Sand::Forward;
                if(G.level>=4 && G.b.swing>.38f && G.b.swing<.54f && G.distance()<2.5f)Keys|=Guard;
                else if(G.distance()<3.2f&&G.a.freeToAct()&&!G.a.cool&&(G.level<4||G.b.swing<=.38f))Keys|=Light;
            }else if(G.phase==Reward&&G.wait>1.3f)Keys=One;
            G.tick(1.f/hz,Keys);
        }
        assert(G.phase==Champion);
        printf("%d %d wins %f seconds\n",hz,G.wins(),G.elapsed);
    }
    Trauma approach,retreat;
    approach.transfer({1,0},{1,0},{4,0},{-3,0},.5f,false);
    retreat.transfer({1,0},{1,0},{4,0},{3,0},.5f,false);
    assert(approach.kick>retreat.kick);
    Fighter net;
    net.receive(Net,Head,1,1);
    assert(net.root>0&&net.injury[Head]==0);
    Fighter finished,down;
    finished.hp=down.hp=1;
    finished.receive(Smash,Chest,1,1);
    down.receive(Smash,Chest,1,.01f);
    assert(finished.trauma.ending==Condition::Immediate);
    assert(down.trauma.ending==Condition::Incapacitated);
    for(int hz:{30,60,120}){
        Game g;
        g.level=4;g.field=true;g.climate.forced=Climate::Clear;g.round();
        g.yaw=g.horseYaw=0;g.a.p={-120,0};g.a.face={1,0};
        g.b.p={-57,68};g.b.root=99;g.think=99;
        int frames=0;
        while(g.a.p.x<119.99f && frames<20*hz){g.tick(1.f/hz,Forward);frames++;}
        float elapsed=float(frames)/hz;
        printf("Mounted 240 m at %d Hz %.4f s\n",hz,elapsed);
        assert(fabsf(elapsed-15)<.065f);
        g.tick(1.f/hz,Ride);assert(!g.a.mounted&&g.parkedHorse);
        for(int i=0;i<hz;++i)g.tick(1.f/hz,0);
        g.tick(1.f/hz,Ride);assert(g.a.mounted&&!g.parkedHorse);

        for(int right:{0,1})for(int senior:{0,1}){
            Fighter f;f.skill=senior?.91f:.15f;f.face={1,0};f.push={0,right?1.f:-1.f};
            f.loseFoot(right);assert(f.hp>0&&!f.freeToAct());
            assert(f.trauma.orientation==(right?3:4));
            for(int i=0;i<hz*5;i++)f.decay(1.f/hz);
            assert(f.crawling()==bool(senior));
            assert(f.freeToAct()==bool(senior));
            if(!senior)assert(f.trauma.ending==Condition::Incapacitated);
            else{
                f.start(Slash,.4f,false);
                assert(f.target==Leg);
                for(int i=0;i<hz*25;i++)f.decay(1.f/hz);
                assert(f.trauma.ending==Condition::Delayed);
            }
        }
        Fighter f;f.face={1,0};f.push={-1,0};f.receive(Trip,Leg,1,1);
        assert(f.trauma.orientation==2 && f.trauma.falling());
        float peak=0;
        for(int i=0;i<3*hz;++i){f.decay(1.f/hz);peak=fmaxf(peak,f.trauma.low);}
        assert(peak>.95f&&f.freeToAct()&&f.trauma.low==0);
    }
    for(int action=Slash;action<=Net;++action)for(int zone=Chest;zone<=Head;++zone){
        Fighter f;f.receive(action,zone,1,.2f);
        assert(f.hp>0&&f.trauma.ending==Condition::Active);
        Fighter weak;weak.hp=.1f;weak.receive(action,zone,1,1);
        if(action==Net)assert(weak.hp>0&&!weak.trauma.evidence);
        else assert(!weak.hp && !weak.freeToAct() && weak.trauma.ending!=Condition::Active);
    }
    Fighter shielded;shielded.block=true;shielded.receive(Slash,Arm,1,1);
    assert(!shielded.trauma.grip);
    Fighter strong;strong.skill=.95f;strong.hp=500;
    for(int i=0;i<4;i++)strong.receive(Slash,Leg,1,1);
    assert(strong.bothLegsLost&&strong.hp>0);
    for(int i=0;i<180;i++)strong.decay(1.f/60);
    assert(strong.crawling());
    for(int side:{0,1}){
        EdgeSample q={{0,-.23f,.1f},{1,-.23f,.1f},{{2,0,.11f},{2,0,.11f}}};
        q.feet[side]={.64f,0,.11f};
        auto r=q;r.base.y=r.tip.y=.25f;
        assert(sweptContact(q,r,.016f)==side);
        assert(sweptContact(q,q,.016f)==-1);
        r.feet[side].z=q.feet[side].z=.35f;
        assert(sweptContact(q,r,.016f)==-1);
    }
    Game m;m.field=true;m.round();
    m.climate.flash(m.a,m.b,m.b.p);
    assert(m.b.hp<m.b.maxHp&&m.a.hp==100&&m.b.trauma.falling());
    m.climate.flash(m.a,m.b,m.a.p);assert(m.a.hp==61&&m.a.trauma.falling());
    float speed[3],stop[3];
    for(int i=0;i<3;i++){
        Game g;g.field=true;g.climate.forced=i;g.round();g.b.root=99;
        for(int n=0;n<120;++n)g.tick(1.f/60,Forward);
        speed[i]=g.a.speed;V p=g.a.p;
        for(int n=0;n<60;++n)g.tick(1.f/60,0);
        stop[i]=(g.a.p-p).len();
    }
    assert(speed[1]<speed[0]&&stop[2]>stop[0]);
    puts("28 attack/zone combinations, recovery, swept edge, crawl, weather and restart OK");
}
