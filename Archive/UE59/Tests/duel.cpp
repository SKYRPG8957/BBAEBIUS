#include <initializer_list>
#include "../Source/BBAEBIUS/Scene.h"
#include "../Source/BBAEBIUS/ArenaAudio.h"
#include "../Source/BBAEBIUS/Standards.h"
#include "../Source/BBAEBIUS/Arms.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
static bool near(float x,float y){return fabsf(x-y)<.002f;}
static void advance(Game& g,int n,int buttons=0){while(n-->0)g.tick(1.f/60,buttons);}
static void checkMesh(const Mesh& m){
    assert(m.size>0 && m.size%3==0);
    for(int i=0;i<m.size;i++){
        auto v=m.data[i];
        assert(isfinite(v.p.len())&&isfinite(v.n.len()));
    }
}
int main(){
    {
        Mesh m;
        for(int i=0;i<5;i++){
            m.size=0;
            blade(m,i==1||i==4);buckler(m,i);helmet(m,i);
            checkMesh(m);
        }
        standards(m,0);checkMesh(m);int n=m.size;
        standards(m,2.2f);checkMesh(m);assert(m.size==n);
        puts("armour, swords, maces, shields and standard animation OK");
    }
    for(int i=0;i<7;i++){
        Fighter f;f.block=true;
        assert(f.receive(i,Chest,1,0)==0);
        assert(f.hp==100 && f.guard==100-Rules[i][0].guard);
        f.block=false;f.receive(i,Chest,1,0);
        assert(f.hp==100-Rules[i][1].hp);
        f.broken=1;f.receive(i,Chest,1,0);
        assert(f.hp==100-Rules[i][1].hp-Rules[i][2].hp);
    }
    puts("21 balance rows OK");
    {
        ArenaAudio audio;int16_t block[512];
        int peak=0;double squared=0;
        for(int i=0;i<500;++i){
            if(i%35==0)audio.trigger(Clash|Hit|Gasp|StepDust|Whoosh,1,i%70==0);
            audio.render(block,512,1.5f,i<100,i<400?Fight:Champion,false,false);
            for(int16_t sample:block){
                if(abs(sample)>peak)peak=abs(sample);
                squared+=sample*sample;
            }
        }
        assert(peak<31999 && peak>5000 && squared>1.e9);
        for(int i=0;i<12;++i)audio.render(block,512,0,false,Fight,false,true);
        for(auto sample:block)assert(sample==0);
        printf("audio peak %d, RMS %.1f and mute OK\n",peak,sqrt(squared/256000.));
    }
    Fighter f;
    f.dodge=.24f;assert(f.receive(Slash,Head,1,1)<0 && f.hp==100);
    f.dodge=0;f.block=true;f.guard=4;f.receive(Bash,Arm,1,1);
    assert(f.broken>0&&!f.block&&f.hp==100);
    puts("dodge and guard break OK");
    for(int fps: {30,60,120}){
        Game g;g.think=50;
        g.a.receive(Slash,Arm,1,1);assert(!g.a.severed);
        g.a.receive(Slash,Arm,1,1);assert(g.a.severed);
        float hp=g.a.hp;
        for(int i=0;i<fps;i++)g.tick(1.f/fps,Guard);
        assert(!g.a.block&&near(hp-g.a.hp,8)&&near(g.a.warmth,92.64f));
        assert(g.count>0);
        g.b.receive(Thrust,Chest,1,1);
        assert(g.b.lung==9);
        g.b.breath=.05f;
        g.tick(.02f,0);assert(g.phase==Reward);
        advance(g,61);advance(g,3,Two);
        assert(g.level==2 && g.upgrades[1]==1 && g.a.armor>.09f);
        assert(!g.a.severed&&g.a.warmth==100&&g.b.breath==100);
        g.a.receive(Slash,Leg,1,1);g.a.receive(Slash,Leg,1,1);
        assert(g.a.legLost&&g.a.hop>2);
        for(int i=0;i<fps;i++)g.tick(1.f/fps,Dodge);
        assert(!g.a.dodge&&g.phase==Fight);
        for(int i=0;i<fps*2;i++)g.tick(1.f/fps,0);
        assert(g.phase==Defeat && g.a.fall>0);
        advance(g,64);advance(g,1,Restart);
        assert(g.level==1&&!g.upgrades[1]&&!g.a.legLost);
        for(int i=0;i<3;i++)g.b.receive(Slash,Head,1,1);
        assert(g.b.headLost && g.b.hp==0);
        g.tick(.02f,0);assert(g.phase==Reward);
        Mesh m;advance(g,17);spray(m,g);checkMesh(m);
        g.round();g.a.hp=g.b.hp=0;
        g.tick(.02f,0);assert(g.phase==Defeat);
    }
    puts("injuries, collapse, reward and restart at 30/60/120 Hz OK");
    {
        Game camera;
        camera.think=10;
        camera.rotateView(Tau/4,.1f);
        advance(camera,6,Forward);
        assert(!camera.focused && near(camera.a.p.x,-1.65f) && camera.a.p.y>.33f);
        advance(camera,6,Focus);
        assert(camera.focused && dot(camera.forward(),(camera.b.p-camera.a.p).unit())>.999f);
        advance(camera,1);advance(camera,1,Focus);
        assert(!camera.focused);
        camera.round();
        assert(near(camera.yaw,0) && near(camera.elevation,0));
        camera.a.p={0,0,0};camera.b.p={-1.1f,0,0};
        camera.a.face=camera.b.face={1,0,0};
        camera.a.start(Slash,1,false);
        camera.strike(camera.a,camera.b,.32f);
        assert(camera.b.hp==camera.b.maxHp);
        camera.a.block=true;
        camera.b.start(Slash,1,false);
        camera.strike(camera.b,camera.a,.65f);
        assert(camera.a.hp<camera.a.maxHp && camera.a.guard==100);
    }
    puts("free camera, movement, focus and rear attack checks OK");
    for(int fps: {30,60,120}){
        Game run;
        for(int frame=0;frame<fps*100 && run.phase!=Champion;++frame){
            int buttons=0;
            if(run.phase==Reward){
                if(run.wait>.9f)buttons=One;
            }else{
                assert(run.phase==Fight);
                if(!run.focused)buttons|=Focus;
                if(run.a.target!=Head && !(run.prev&Aim))buttons|=Aim;
                if((run.b.p-run.a.p).len()>1.7f)buttons|=Forward;
                if(run.b.swing>.38f && run.b.swing<.54f && run.distance()<2.5f)buttons|=Guard;
                else if(run.a.freeToAct()&&!run.a.cool&&run.b.swing<=.38f)buttons|=Light;
            }
            run.tick(1.f/fps,buttons);
        }
        assert(run.phase==Champion && run.wins()==5 && run.upgrades[0]==4);
        advance(run,80,One);
        assert(run.phase==Champion);
        advance(run,1,ContinueRun);
        assert(run.phase==Reward && run.endless);
        advance(run,30,Three|Two|One);
        assert(run.level==6 && run.upgrades[0]==5 && !run.upgrades[1] && !run.upgrades[2]);
        advance(run,3600);
        assert(run.phase==Defeat && run.wins()==5);
        advance(run,1,Restart);
        assert(!run.endless && run.wins()==0 && run.hits==0 && run.elapsed<.02f);
    }
    puts("five wins, champion, endless, defeat and fresh run OK");
    {
        Game parry;
        parry.think=100;
        parry.b.p=parry.a.p+V{1.4f,0,0};
        parry.b.start(Slash,1,true);parry.b.swing=.4f;
        advance(parry,3,Guard);
        assert(parry.a.hp==100 && parry.a.guard==100 && parry.b.stun>0 && parry.parries==1);
        advance(parry,80,Guard);
        parry.b.start(Slash,1,true);parry.b.swing=.4f;
        advance(parry,3,Guard);
        assert(parry.a.hp==100 && parry.a.guard<100 && parry.parries==1);
        Game repeat;
        repeat.think=100;
        advance(repeat,180,Light|Focus);
        assert(!repeat.a.held && !repeat.a.swing && !repeat.a.charging && repeat.hits==1);
        repeat.a.bleed=8;repeat.a.hp=.01f;repeat.b.bleed=8;repeat.b.hp=.01f;
        advance(repeat,1);
        assert(repeat.phase==Defeat && !repeat.a.hp && !repeat.b.hp);
    }
    {
        Game buffer;buffer.think=30;buffer.a.cool=.12f;
        advance(buffer,1,Heavy);advance(buffer,10);
        assert(buffer.a.swing>0 && buffer.a.move==Thrust && !buffer.pendingAttack);
        advance(buffer,50);assert(!buffer.a.swing);
        buffer.a.cool=.12f;
        advance(buffer,1,Light);advance(buffer,8,Guard);advance(buffer,6);
        assert(!buffer.a.swing && !buffer.pendingAttack);
    }
    puts("parry timing, held attack, input queue and simultaneous bleed OK");
    for(int fps:{30,60,120}){
        Game v;v.veteran=true;v.restart();
        auto wait=[&](float seconds,int keys=0){
            for(int i=0;i<int(seconds*fps+.5f);i++)v.tick(1.f/fps,keys);
        };
        v.think=10;v.b.p=v.a.p+V{1.6f,0,0};
        wait(.12f,Focus|Light);wait(.8f);
        assert(v.hits==1 && v.exposed==Chest);
        wait(.1f,Light);wait(.25f);
        assert(v.parries==0 && v.countered>0 && v.a.stun>0 && v.hits==1);
        v.restart();v.think=10;v.b.p=v.a.p+V{1.6f,0,0};
        wait(.12f,Focus|Light);wait(.8f);
        wait(.1f,Light|Aim);wait(.25f);
        assert(v.hits==2 && v.exposed==Arm && !v.countered);
        v.b.severed=true;v.b.block=false;v.a.move=Slash;v.a.swing=.42f;
        assert(!v.reading());
    }
    puts("veteran read, changing target, missing shield OK");
    for(int who=0;who<2;who++){
        Game match;
        Fighter& victim=who?match.a:match.b;
        Fighter& attacker=who?match.b:match.a;
        victim.p=attacker.p+attacker.face*1.4f;
        victim.maxHp=victim.hp=500;
        victim.block=false;
        match.think=100;
        auto wound=[&](Zone target){
            attacker.target=target;
            attacker.start(Slash,1,false);match.strike(attacker,victim,.29f);
        };
        wound(Arm);wound(Arm);
        int base=who?0:4;
        assert(victim.severed && match.debris[base+3].active);
        advance(match,6);V hold=match.debris[base+3].p;
        wound(Arm);
        assert((match.debris[base+3].p-hold).len()==0);
        wound(Leg);wound(Leg);wound(Head);wound(Head);wound(Head);
        assert(victim.legLost && victim.headLost && victim.hp==0);
        advance(match,130);
        for(int k=0;k<4;k++){
            const auto& part=match.debris[base+k];
            assert(part.active && near(part.p.z,part.floor) && !part.spin);
        }
        Mesh remains;spray(remains,match);checkMesh(remains);
        match.round();
        for(auto& part:match.debris)assert(!part.active);
    }
    for(int who=0;who<2;++who){
        Game m;Fighter& f=who?m.b:m.a;
        f.hp=f.maxHp=500;
        for(int i=0;i<4;i++){
            f.receive(Slash,Leg,1,1);
            m.detach(f,{1,0,0});
            if(i==2)assert(f.hp>0 && f.legLost && !f.bothLegsLost);
        }
        assert(f.bothLegsLost && f.hp>0 && !f.hop && !f.freeToAct());
        assert(m.debris[8+who].active);
        advance(m,90);
        assert(m.phase==(who?Reward:Defeat));
        assert(near(m.debris[8+who].p.z,m.debris[8+who].floor));
    }
    puts("separate legs, detached parts for both fighters, gravity and reset OK");
    Game g;
    advance(g,1,Aim);advance(g,1,0);advance(g,1,Aim);
    assert(g.a.target==Leg);
    g.round();
    for(int i=0;i<1500 && g.phase==Fight;i++)g.tick(1.f/60,Forward|Focus|((i%94)<48?Heavy:0));
    assert(g.phase==Reward);
    advance(g,64);advance(g,1,One);assert(g.level==2&&g.a.power>1);
    advance(g,3000);assert(g.phase==Defeat);
    puts("button-driven duel, AI victory and stage transition OK");
    Mesh m;g.burst(g.a.p,2,100);
    assert(g.count>=100);
    spray(m,g);checkMesh(m);
    printf("impact particles: %d triangles OK\n",m.size/3);
}
