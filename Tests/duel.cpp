#include <initializer_list>
#include "../Source/BBAEBIUS/Scene.h"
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
static void prepareThrust(Game& g){
    g.think=10;
    g.a.p={0,0,0};
    g.b.p={2.05f,0,0};
    g.b.start(Thrust,.5f,true);
    assert(g.b.covers(g.b.projectedLine(g.a.p)));
    assert(!g.b.covers(g.b.projectedLine({-1,0,0})));
}
static void combatTiming(int fps){
    float dt=1.f/fps;
    Game g;
    prepareThrust(g);
    while(g.b.untilHit()>.1f)g.tick(dt,0);
    int deflections=0;
    for(int i=0;i<fps/4;i++){
        g.tick(dt,Guard);
        if(g.sounds&Deflect)deflections++;
    }
    assert(deflections==1 && g.a.hp==100 && !g.a.injury[Chest]);
    assert(near(g.a.guard,100-Rules[Thrust][0].guard*1.9f));
    assert(!g.b.swing && g.b.recoil && !g.b.freeToAct());
    assert(near(g.b.p.x,2.05f-.405f));
    Mesh m;moving(m,g);checkMesh(m);
    g.tick(dt,Light);
    for(int i=0;i<fps/4;i++)g.tick(dt,0);
    assert(g.b.recoil && g.b.hp<g.b.maxHp);
    for(int i=0;i<fps;i++)g.tick(dt,0);
    assert(g.b.freeToAct());

    g.round();prepareThrust(g);
    while(g.b.untilHit())g.tick(dt,Guard);
    assert(g.a.hp==100 && g.a.guard<100 && !g.b.recoil && (g.sounds&Clash));
    g.round();prepareThrust(g);
    g.a.guard=1;
    while(g.b.untilHit()>.1f)g.tick(dt,0);
    while(g.b.untilHit())g.tick(dt,Guard);
    assert(g.a.broken && !g.b.recoil && !(g.sounds&Deflect));

    g.round();prepareThrust(g);
    g.rotateView(Tau*.5f,0);
    assert(!Fighter::frontalHit(g.forward(),g.b.projectedLine(g.a.p)));
    while(g.b.untilHit()>.1f)g.tick(dt,0);
    while(g.b.untilHit())g.tick(dt,Guard);
    assert(g.a.hp<100 && g.a.guard==100 && !g.b.recoil);

    g.round();prepareThrust(g);
    while(g.b.untilHit())g.tick(dt,Right);
    assert(!g.b.covers(g.a.p-g.b.p) && near(g.b.face.x,-1));
    assert(g.a.hp==100 && !g.a.injury[Chest] && !(g.sounds&Hit));
    g.round();prepareThrust(g);
    while(g.b.untilHit())g.tick(dt,0);
    assert(g.a.hp<100 && g.a.injury[Chest]>0);

    g.round();g.think=10;
    int swings=0;
    for(int i=0;i<fps*4;i++){
        g.tick(dt,Heavy);
        if(g.sounds&Whoosh)swings++;
    }
    assert(swings==1 && !g.a.held && !g.a.swing && !g.a.charging);
    g.tick(dt,0);g.tick(dt,Heavy);g.tick(dt,0);
    assert(g.a.untilHit()>0 && g.a.move==Thrust);
    g.tick(dt,Aim|Focus);
    assert(g.a.target==Arm && g.a.attackZone==Chest);
    while(g.a.untilHit())g.tick(dt,0);
    assert(near(g.a.face.x,1) && !g.b.injury[Arm]);
}

int main(){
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
    Fighter f;
    f.dodge=.24f;assert(f.receive(Slash,Head,1,1)<0 && f.hp==100);
    f.dodge=0;f.block=true;f.guard=4;f.receive(Bash,Arm,1,1);
    assert(f.broken>0&&!f.block&&f.hp==100);
    puts("dodge and guard break OK");
    for(int fps: {30,60,120})combatTiming(fps);
    {
        Game duel;
        duel.a.p={};duel.b.p={1.5f,0,0};
        duel.think=10;
        duel.a.start(Slash,0,false);
        advance(duel,4);
        duel.b.guardInput(true,true);
        advance(duel,6);
        assert(duel.a.recoil && duel.b.hp==duel.b.maxHp);
        duel.b.guardInput(false,false);
        duel.b.guardInput(true,true);
        assert(duel.b.block && !duel.b.parry);
        duel.round();
        assert(!duel.a.recoil && !duel.b.rearm);
        duel.a.severed=true;duel.a.guardInput(true,true);
        assert(!duel.a.block && !duel.a.parry);
    }
    puts("committed attacks, sidestep, guard, deflection and counter at 30/60/120 Hz OK");
    {
        Mesh poses;
        Fighter actor;actor.face={1,0,0};
        for(int move: {Slash,Thrust,Swing,Smash,Bash,Trip}){
            actor.weapon=move==Swing || move==Smash;
            for(int zone: {Chest,Arm,Leg,Head}){
                actor.target=zone;actor.start(move,.7f,true);
                for(float remaining: {actor.wind*.55f,.075f,0.f,-.16f}){
                    actor.swing=Recovery+remaining;
                    poses.size=0;
                    gladiator(poses,actor,1,false,1);checkMesh(poses);
                }
            }
        }
    }
    puts("windup, lunge, contact and recovery meshes OK");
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
        Mesh m;advance(g,17);moving(m,g);checkMesh(m);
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
    Game g;
    advance(g,1,Aim);advance(g,1,0);advance(g,1,Aim);
    assert(g.a.target==Leg);
    g.round();
    for(int i=0;i<1500 && g.phase==Fight;i++){
        int attack=(g.a.held || (g.a.freeToAct() && !g.a.cool && !(g.prev&Heavy)))?Heavy:0;
        g.tick(1.f/60,attack|Forward|Focus);
    }
    assert(g.phase==Reward);
    advance(g,64);advance(g,1,One);assert(g.level==2&&g.a.power>1);
    advance(g,3000);assert(g.phase==Defeat);
    puts("button-driven duel, AI victory and stage transition OK");
    Mesh m;stadium(m);checkMesh(m);
    printf("arena: %d triangles, ",m.size/3);
    moving(m,g);checkMesh(m);
    printf("actors: %d triangles OK\n",m.size/3);
}
