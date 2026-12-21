#include <initializer_list>
#include "../Source/BBAEBIUS/Scene.h"
#include "../Source/BBAEBIUS/Panoply.h"
#include "../Scripts/Laurel.h"
#include "../Scripts/Collar.h"
#include <cassert>
#include "../Source/BBAEBIUS/ArenaAudio.h"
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
static V checkShieldDrop(int fps,bool hero){
    Game g;
    g.think=10;
    Fighter& attacker=hero?g.b:g.a;
    Fighter& defender=hero?g.a:g.b;
    attacker.p=attacker.face*(-.85f);
    defender.p=defender.face*(-.85f);
    attacker.target=Arm;
    attacker.start(Slash,1,hero);
    g.strike(attacker,defender,.7f);
    assert(!defender.severed && !defender.dropped.landed);
    defender.start(Bash,0,!hero);
    const ShieldPose held=defender.stance(g.time).shield;
    attacker.start(Slash,1,hero);
    g.strike(attacker,defender,.7f);
    const LooseShield& shield=defender.dropped;
    assert(defender.severed && !defender.swing && !defender.parry);
    assert(attacker.target==Leg && !defender.hasZone(Arm));
    assert((shield.p-held.centre).len()<.001f && dot(shield.forward,held.normal)>.999f);
    assert(dot(shield.velocity,attacker.face)>0);
    float hp=defender.hp,wound=defender.injury[Arm];
    assert(defender.receive(Slash,Arm,1,1)<0);
    assert(defender.hp==hp && defender.injury[Arm]==wound);
    defender.start(Bash,0,false);
    assert(!defender.swing);
    int landings=0;
    Mesh mesh;
    for(int i=0;i<fps*2;i++){
        g.tick(1.f/fps,hero?Guard:0);
        if(g.sounds&ShieldLand)landings++;
        assert(!defender.block && shield.p.z+.0001f>=shield.clearance());
        ShieldPose pose=shield.pose();
        assert(near(pose.normal.len(),1) && near(pose.top.len(),1) && near(dot(pose.top,pose.normal),0));
        mesh.size=0;
        shieldMesh(mesh,pose,Wine,Brass);checkMesh(mesh);
        for(int j=0;j<mesh.size;j++)assert(mesh.data[j].p.z>=-.0001f);
    }
    assert(landings==1 && shield.resting && near(shield.p.z,.09f));
    assert(near(defender.hp,hp-16.f));
    V rest=shield.p;
    defender.p={4,3,0};
    advance(g,12,hero?Shove:0);
    assert((shield.p-rest).len()==0 && !defender.swing);
    moving(mesh,g);checkMesh(mesh);
    g.round();
    assert(!defender.severed && !shield.landed && !shield.resting);
    return rest;
}
static void checkLostTargets(){
    Game g;
    g.think=10;
    g.a.receive(Slash,Arm,1,1);
    g.a.receive(Slash,Arm,1,1);
    g.update(1.f/120,Forward);
    assert(g.count==1 && (g.dust[0].p-g.a.stance(g.time).armWound()).len()<.001f);
    const V drop=g.dust[0].p;
    const unsigned decisions=g.rng.seed;
    advance(g,4,Right);
    assert(g.dust[0].p.z<drop.z && (g.dust[0].p-drop).len()<.075f);
    assert(g.rng.seed==decisions);
    g.round();g.think=10;
    for(int zone:{Arm,Leg}){
        g.b.receive(Slash,zone,1,1);
        g.b.receive(Slash,zone,1,1);
        assert(!g.b.hasZone(zone));
    }
    advance(g,1,Aim);
    assert(g.a.target==Head);
    advance(g,1);advance(g,1,Aim);
    assert(g.a.target==SwordArm);
    advance(g,1);advance(g,1,Aim);
    assert(g.a.target==RearLeg);
    advance(g,1);advance(g,1,Aim);
    assert(g.a.target==Chest);
    // The shield still falls if the same hit ends the fight.
    g.round();
    g.b.hp=25;
    for(int i=0;i<2;i++)g.b.receive(Slash,Arm,1,1);
    advance(g,120);
    assert(g.phase==Reward && g.b.dropped.resting);
    advance(g,3,One);
    assert(g.level==2 && !g.b.severed && !g.b.dropped.landed);
}
static void prepareThrust(Game& g){
    g.think=10;
    g.a.p={0,0,0};
    g.b.p={2.05f,0,0};
    g.b.start(Thrust,.5f,true);
    assert(g.b.covers(g.b.projectedLine(g.a.p)));
    assert(!g.b.covers(g.b.projectedLine({-1,0,0})));
}
static void checkSpear(int fps){
    Game g;
    float dt=1.f/fps;
    g.level=2;g.round();
    assert(g.b.weapon==Weapon::Mace);
    g.b.hp=0;
    advance(g,62);advance(g,1,Three);
    assert(g.level==3 && g.b.weapon==Weapon::Spear && g.a.hp==122);
    auto startAt=[&](float distance,int keys){
        g.a.p={};g.b.p={distance,0,0};
        g.think=0;
        g.tick(dt,keys);
    };
    startAt(3.1f,0);
    Fighter sword;sword.face=g.b.face;sword.start(Thrust,g.b.force,true);
    assert(g.b.spearThrust() && g.b.wind>sword.wind);
    assert(!sword.covers({-3.1f,0,0}) && g.b.covers({-3.1f,0,0}));
    assert(sword.covers({-1.5f,1,0}) && !g.b.covers({-1.5f,1,0}));
    while(g.b.untilHit())g.tick(dt,0);
    assert(g.a.hp<122);
    g.round();startAt(3.1f,Right);
    while(g.b.untilHit())g.tick(dt,Right);
    assert(g.a.hp==122 && !(g.sounds&Hit));
    g.round();startAt(3.1f,0);
    while(g.b.untilHit()>.1f)g.tick(dt,0);
    while(g.b.untilHit())g.tick(dt,Guard);
    assert(g.a.hp==122 && g.b.recoil);

    g.round();startAt(1.55f,0);
    assert(g.b.move==Bash && g.b.attackZone==Chest && g.b.reach()<1.5f);
    while(g.b.untilHit())g.tick(dt,0);
    assert(g.a.knock>0);
    for(int i=0;i<fps/4;i++)g.tick(dt,0);
    assert(g.a.p.x<-.7f);
    for(int i=0;i<fps*4 && !g.b.untilHit();i++)g.tick(dt,0);
    assert(g.b.untilHit() && g.b.spearThrust());

    g.round();startAt(1.55f,0);
    g.b.receive(Slash,Arm,1,1);g.b.receive(Slash,Arm,1,1);
    assert(g.b.severed && !g.b.swing);
    float old=g.b.p.x;
    g.tick(dt,0);
    assert(g.b.p.x>old);
    for(int i=0;i<fps*4 && !g.b.untilHit();i++)g.tick(dt,0);
    assert(g.b.untilHit() && g.b.spearThrust() && !g.b.block);
    Mesh m;moving(m,g);checkMesh(m);
    g.b.hp=0;advance(g,62);advance(g,1,One);
    assert(g.level==4 && g.b.weapon==Weapon::Sword && g.a.power>1);
    assert(enemyWeapon(6)==Weapon::Spear);
}
// Play the first rotation entirely through the same input bits as the UE host.
static void playRotation(int fps){
    Game g;
    for(int stage=1;stage<=3;stage++){
        assert(g.level==stage && g.b.weapon==enemyWeapon(stage));
        for(int i=0;i<fps*40 && g.phase==Fight;i++){
            int keys=Forward;
            if(i==0)keys|=Focus|Aim;
            if(i==2)keys|=Aim;
            if(g.a.held || (g.a.freeToAct() && !g.a.cool && !(g.prev&Light)))keys|=Light;
            g.tick(1.f/fps,keys);
        }
        assert(g.phase==Reward);
        for(int i=0;i<fps;i++)g.tick(1.f/fps,0);
        for(int i=0;i<3;i++)g.tick(1.f/fps,One);
        assert(g.upgrades[0]==stage && g.level==stage+1 && g.phase==Fight);
    }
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

static void championship(int fps){
    Game g;
    for(int stage=1;stage<=CrownStage;stage++){
        assert(g.level==stage);
        for(int i=0;i<fps*75 && g.phase==Fight;++i){
            int keys=Forward;
            if(!g.focused)keys|=Focus;
            if(g.a.target!=Head && !(g.prev&Aim))keys|=Aim;
            if(g.a.held || (g.a.freeToAct() && !g.a.cool && !(g.prev&Light)))keys|=Light;
            g.tick(1.f/fps,keys);
        }
        assert(g.phase==(stage==CrownStage?Champion:Reward));
        assert(g.victories()==stage && !g.b.hp && g.hits>=stage);
        advance(g,80);
        if(stage==CrownStage){
            Game encore=g;
            advance(encore,2,Restart);
            assert(encore.level==1 && !encore.hits && !encore.upgrades[0] && encore.victories()==0);
        }
        advance(g,10,One|Two|Three);
        assert(g.upgrades[0]==stage && !g.upgrades[1] && !g.upgrades[2]);
    }
    assert(g.level==7 && !g.enraged);
    advance(g,5400);
    assert(g.phase==Defeat && g.victories()==6);
    advance(g,1,Restart);
    assert(!g.hits && !g.parries && !g.victories() && g.level==1);
}
static void injuriesBothSides(int fps,bool hero){
    Game g;
    Fighter& f=hero?g.a:g.b;
    f.start(Thrust,.8f,!hero);
    for(int i=0;i<2;i++)f.receive(Slash,SwordArm,1,1);
    assert(f.disarmed && !f.swing && !f.held && !f.hasZone(SwordArm));
    assert(f.receive(Slash,SwordArm,1,1)==-1);
    f.start(Slash,1,!hero);
    assert(!f.swing);
    f.start(Bash,0,!hero);assert(f.swing);
    g.think=10;
    for(int i=0;i<fps;i++)g.tick(1.f/fps,Light);
    assert(!f.swing && f.warmth<100);
    g.round();g.think=10;
    for(int i=0;i<2;i++)f.receive(Slash,RearLeg,1,1);
    g.tick(1.f/fps,Dodge);
    assert(!f.dodge && f.rightLegLost && !f.legLost && f.hp);
    for(int i=0;i<2;i++)f.receive(Slash,Leg,1,1);
    assert(!f.hp && !f.hop);
    g.tick(1.f/fps,0);
    assert(g.phase==(hero?Defeat:Reward));
    Mesh m; moving(m,g);checkMesh(m);
    g.round();
    assert(!f.impaired() && !f.disarmed);
}
static void audioChecks(){
    ArenaAudio sound;
    {
        Game event;event.phase=Reward;event.wait=1.36f;event.cheer=2;
        Mesh m;
        tributes(m,event);checkMesh(m);
        int ordinary=m.size;
        event.phase=Champion;m.size=0;tributes(m,event);checkMesh(m);
        assert(m.size>ordinary);
        event.phase=Defeat;m.size=0;tributes(m,event);assert(!m.size);
        ArenaAudio cheer,boo;
        event.audience(1);event.reactionAge=.8f;
        for(int i=0;i<24000;i++)cheer.sample(event,10,false,false,false);
        event.audience(-1);event.reactionAge=.8f;
        for(int i=0;i<24000;i++)boo.sample(event,10,false,false,false);
        assert(cheer.response>.9f&&boo.response<-.9f);
        assert(cheer.chest.y!=boo.chest.y);
        event.round();assert(event.approval==0);
    }
    Game g;
    double energy=0;
    int peak=0;
    int events[]={StepDust,Hit,Deflect,Clash,ShieldLand,Whoosh,Gasp,Roar,Equip,Rally};
    for(int event:events){
        g.sounds=event;g.cheer=event==Roar?3:0;g.approval=1;g.enraged=event==Rally;
        g.phase=event==Roar?Champion:Fight;
        sound.trigger(g);
        for(int i=0;i<ArenaAudio::Rate;i++){
            int value=sound.sample(g,10,false,false,false);
            if(abs(value)>peak)peak=abs(value);
            energy+=double(value)*value;
        }
    }
    assert(!sound.clock && peak>5000 && peak<32767 && energy>1.e10);
    for(int i=0;i<4096;i++)sound.sample(g,10,true,false,false);
    assert(sound.sample(g,10,true,false,false)==0);
    printf("10s mono %d Hz audio, peak %d/32767, RMS %.1f and mute OK\n",ArenaAudio::Rate,peak,
        sqrt(energy/(10*ArenaAudio::Rate)));
}
static void contactChecks(){
    Game g;g.a.p={};g.b.p={1.68f,0,0};
    for(int action:{Slash,Thrust,Swing,Smash}){
        for(int zone=Chest;zone<ZoneCount;zone++){
            g.a.target=zone;g.a.start(action,1,false);
            V point{};
            assert(bladeContact(g.a,g.b,1,point));
            assert((point-zoneCentre(g.b,zone,1)).len()<.54f);
        }
    }
    g.a.start(Thrust,.5f,false);
    g.b.p={1.88f,1.21f,0};
    V point{};
    assert(g.a.covers(g.b.p) && !bladeContact(g.a,g.b,1,point));
    g.round();
    Mesh parts;moving(parts,g);
    for(int i:{0,1}){
        for(int zone=Arm;zone<=Equipment;++zone){
            Span span=parts.spans[i][zone];
            assert(span.end>span.begin && span.end<=parts.size && span.begin%3==0 && span.end%3==0);
        }
        Fighter& f=i?g.b:g.a;
        f.disarmed=true;f.severed=true;f.legLost=true;f.rightLegLost=true;f.headLost=true;
        moving(parts,g);
        for(int zone=Arm;zone<=Equipment;++zone)assert(parts.spans[i][zone].end==0);
    }
    g.level=CrownStage;g.round();assert(g.b.helm==4);
    for(int j=0;j<4;j++){
        g.b.receive(Slash,Head,1,1);
        assert(!g.b.headLost && g.b.helm==3-j);
    }
    g.b.hp=g.b.maxHp*.5f;g.tick(.02f,0);
    assert(g.enraged && (g.sounds&Rally));
    g.tick(.02f,0);assert(!(g.sounds&Rally));
    puts("weapon sweep, missed thrust, one-way part removal, helmet and boss phase OK");
}
// Exercise mixed keyboard transitions, overflow-sized frame delays and resets.
static void mixedInputs(){
    Dice dice{31337};
    Game g;
    int keys=0,results=0;
    Mesh mesh;
    for(int i=0;i<120000;i++){
        if(i%6==0)keys=int(dice.roll()*131072);
        if(g.phase!=Fight){
            keys=0;
            if(g.wait>1){
                ++results;
                keys=g.phase==Defeat?Restart:(One<<int(dice.roll()*3));
            }
        }
        const auto old=g.phase;
        const int wins=g.victories();
        g.rotateView(.09f*(dice.roll()-.5f),.03f*(dice.roll()-.5f));
        g.tick(i%103==0?.18f:(1.f/240)+dice.roll()*.028f,keys);
        assert(g.phase==Fight || g.phase==Reward || g.phase==Defeat || g.phase==Champion);
        if(old==Fight)assert(g.victories()==wins || g.victories()==wins+1);
        for(const Fighter* f:{&g.a,&g.b}){
            assert(f->p.len()<=10.001f && isfinite(f->face.len()));
            assert(f->hp>=0 && f->hp<=f->maxHp && f->breath>=0 && f->breath<=100);
            assert(f->guard>=0 && f->guard<=100 && f->target>=Chest && f->target<ZoneCount);
            if(f->severed)assert(!f->block && !f->parry);
            if(f->disarmed)assert(!f->held && (!f->swing || f->move==Bash));
            if(f->impaired())assert(!f->dodge);
            if(g.phase!=Fight)assert(!f->swing && !f->held && !f->block);
        }
        if(i%1501==0){moving(mesh,g);checkMesh(mesh);}
    }
    assert(results>15);
    printf("120000 mixed frames and %d result transitions OK\n",results);
}
static void checkShoulder(){
    for(int hz:{30,60,120}){
        Game g;g.think=10;
        g.a.p={-7,0,0};g.b.p={7,0,0};
        const float dt=1.f/hz;
        ShoulderRig follow;
        for(int i=0;i<hz;++i){
            g.tick(dt,Forward|Sprint);
            Camera c(g);follow.frame(c,g,dt,false);
            assert((c.eye-g.a.p).len()>2.f&&c.eye.z>=.44f);
        }
        assert(g.a.speed>6.39f&&follow.lens<1.88f);
        float before=g.a.p.x;
        for(int i=0;i<hz/2;i++){
            g.tick(dt,0);
            if(i==0)assert(g.a.speed>4);
            g.rotateView(dt*11,0);
            Camera c(g);follow.frame(c,g,dt,false);
            assert((c.eye-g.a.p).len()>2.f&&c.eye.z>=.44f);
        }
        float slide=g.a.p.x-before;
        assert(!g.a.running&&!g.a.speed&&slide>.47f&&slide<.66f);
        printf("sprint %d Hz, stop %.3f m, shoulder clear\n",hz,slide);
        g.tick(dt,Forward|Sprint);
        g.tick(dt,Guard);
        assert(!g.a.running&&g.a.block&&g.a.speed==0);
    }
}
static void checkMantle(){
    Mesh cloth;
    for(int hz:{30,60,120}){
        Mantle cape;
        Basis basis;
        float longest=0;
        auto shoulder=[&](float angle,float t){
            return basis.at((.13f+.117f*t)*cosf(angle),(.147f+.206f*t)*sinf(angle),.54f-.075f*t);
        };
        for(int n=0;n<=hz*3;++n){
            float time=float(n)/hz;
            V x=dir(.79f*sinf(time*3.1f));
            basis={{2.2f*fminf(time,1.38f),.46f*sinf(time*4),.91f},x,x.right(),Up};
            if(n>hz*2)basis.o.x+=4.f;
            cloth.size=0;
            cape.update(cloth,basis,shoulder,Wine,Brass,time);
            assert(cloth.size==Mantle::Length*Mantle::Width*6);
            for(int i=0;i<=Mantle::Width;i++){
                float angle=Tau*(.62f-.24f*float(i)/Mantle::Width);
                assert((cape.grid[0][i].p-shoulder(angle,.86f)).len()<.001f);
                for(int j=1;j<=Mantle::Length;j++){
                    V p=cape.grid[j][i].p;
                    assert(p.z>=.0189f&&isfinite(p.len()));
                    longest=fmaxf(longest,(p-cape.grid[j-1][i].p).len());
                }
            }
        }
        printf("mantle %d Hz max vertical edge %.3f m\n",hz,longest);
        assert(longest<.13f);
        checkMesh(cloth);
        longest=0;
        float drift=0;
        V oldHem;
        for(int n=0;n<=hz*4;n++){
            float time=float(n)/hz;
            bool ride=time>=.5f&&time<3.5f;
            float x=cap(time-.5f,0,3)*16.27f;
            basis={{x,.13f*sinf(5*time),.91f+(ride?.72f+.037f*cosf(12*time):0.f)},{1,0,0},{0,1,0},Up};
            cloth.size=0;
            cape.bow={V{x-.395f,.13f*sinf(5*time),1.916f+.064f*cosf(time*12)},basis.x};
            cape.update(cloth,basis,shoulder,Wine,Brass,time,ride);
            int start=cloth.size;
            laurel(cloth,cape,Brass,ride?1.f:0.f);
            assert(cloth.size-start==6*(2*(8*(4+7+6)+22+48+30)+9));
            checkMesh(cloth);
            for(int k=start;k<cloth.size;k+=3){
                const auto& a=cloth.data[k];
                const auto& b=cloth.data[k+1];
                const auto& c=cloth.data[k+2];
                assert((a.p-b.p).len()<.08f&&(b.p-c.p).len()<.08f);
            }
            for(int i=0;i<=Mantle::Width;i++)for(int j=1;j<=Mantle::Length;++j){
                V p=cape.grid[j][i].p;
                assert(isfinite(p.len()));
                longest=fmaxf(longest,(p-cape.grid[j-1][i].p).len());
            }
            if(ride&&time>.8f){
                for(auto& row:cape.grid)for(auto& node:row)
                    assert(cape.bow.setback(node.p)<.013f);
            }
            V hem=cape.grid[Mantle::Length][Mantle::Width/2].p-basis.o;
            if(n)drift=fmaxf(drift,(hem-oldHem).len());
            oldHem=hem;
        }
        printf("gallop %d Hz max seam %.3f m, max relative hem step %.3f m\n",hz,longest,drift);
        fflush(stdout);
        assert(longest<.08f&&drift<.12f);
    }
}
static void checkPerformerMounts(){
    V touch;
    assert(near(segmentDistance({0,0,0},{2,0,0},{1,-1,0},{1,1,0},touch),0)&&near(touch.x,1));
    assert(near(segmentDistance({0,0,0},{2,0,0},{1,1,0},{4,1,0},touch),1));
    assert(near(segmentDistance({0,0,0},{1,0,0},{3,0,0},{4,0,0},touch),2));
    assert(near(segmentDistance({0,0,0},{0,0,0},{0,0,2},{0,0,2},touch),2));
    Game combat;
    for(int k=0;k<40;++k)combat.emit({},{1,0,0},true);
    assert(combat.pulseCount==8&&combat.pulses[0].spark);
    combat.tick(0,0);assert(combat.pulseCount==0);
    Fighter& target=combat.b;
    Fighter& player=combat.a;
    player.p={};player.target=Head;player.start(Slash,1,false);player.swing=Recovery;
    target.p={1.52f,0,0};
    auto& capsule=target.sockets.region[Head];
    capsule={{0,0,1.52f},{0,0,1.77f},.12f};
    target.sockets.valid=true;
    assert(bladeContact(player,target,0,touch));
    capsule.a.y=capsule.b.y=2;
    assert(!bladeContact(player,target,0,touch));
    target.sockets.valid=true;
    target.sockets.shield={{-.38f,.29f,1.32f},{-1,0,0},Up};
    target.sockets.anchor[Arm]={0,.29f,1.35f};
    target.injury[Arm]=1;
    target.receive(Slash,Arm,1,1);
    assert(target.severed);
    assert((target.dropped.p-target.p-target.sockets.shield.centre).len()<.001f);
    combat.imprint({2,1,0},{1,0,0},.08f,1);
    combat.imprint({4,2,0},{1,0,0},.01f,0);
    combat.track[0].age=combat.track[1].age=7.99f;
    combat.phase=Reward;
    advance(combat,2);
    assert(!combat.track[0].size&&combat.track[1].size);
    for(int i=0;i<300;i++)combat.imprint({float(i),0,0},{1,0,0},.04f,0);
    assert(near(combat.track[(combat.cursor-1)%144].position.x,299));
    combat.round();
    for(const auto& mark:combat.track)assert(!mark.size);
    assert(combat.cursor==0&&!combat.b.sockets.valid);
    printf("skeletal shield mount, sand and blood persistence, ring buffer and reset OK\n");
}
static void checkCollar(){
    V shape[128][25],normals[128][25];
    Mesh trim;
    for(int frame=0;frame<80;frame++){
        const float time=frame*Tau/80;
        for(int i=0;i<128;i++)for(int j=0;j<=24;j++){
            const float a=i*Tau/128,t=j/24.f;
            const V radial={cosf(a),sinf(a),0};
            const float ridge=.009f*sinf(11*a+time);
            shape[i][j]=radial*(.11f+.18f*t+ridge)+Up*(.12f-.16f*t+.04f*t*sinf(a+time));
            normals[i][j]=(radial+Up).unit();
        }
        trim.size=0;
        collar(trim,shape,normals,Gold,Wine);
        checkMesh(trim);
        assert(trim.size==128*(6+7*12));
        for(int i=0;i<trim.size;i+=3){
            V a=trim.data[i].p,b=trim.data[i+1].p,c=trim.data[i+2].p;
            assert((a-b).len()<.052f&&(b-c).len()<.052f&&(c-a).len()<.052f);
            assert(cross(b-a,c-a).len()>1.e-9f);
        }
        for(int i=0;i<128;i++){
            int k=i*78+((i+1)/4)*48;
            assert((trim.data[k+1].p-shape[i][0]).len()<.00001f);
            assert((trim.data[k+2].p-shape[(i+1)%128][0]).len()<.00001f);
            assert(near(trim.data[k+7].n.len(),1.f));
        }
    }
}
int main(){
    checkCollar();
    checkShoulder();checkMantle();
    checkPerformerMounts();
    mixedInputs();
    contactChecks();
    audioChecks();
    for(int fps:{30,60,120}){
        championship(fps);
        injuriesBothSides(fps,true);injuriesBothSides(fps,false);
    }
    puts("six victories, crown, endless run, both arms and legs at 30/60/120 Hz OK");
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
            actor.weapon=move==Swing || move==Smash?Weapon::Mace:Weapon::Sword;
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
    for(int fps:{30,60,120}){
        checkSpear(fps);
        playRotation(fps);
    }
    puts("spear range, sidestep, parry, shove, disarm and stage progression at 30/60/120 Hz OK");
    for(bool hero:{true,false}){
        V rest=checkShieldDrop(30,hero);
        for(int fps:{60,120})assert((rest-checkShieldDrop(fps,hero)).len()<.002f);
    }
    checkLostTargets();
    puts("shield release, ground clearance, single impact and missing targets at 30/60/120 Hz OK");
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
    Panoply kit;
    KitPose rig{};
    rig.joint[1]={0,0,.87f};rig.joint[3]={0,0,1.41f};rig.joint[4]={.06f,0,1.53f};
    rig.nose={1,0,0};rig.crown=Up;
    for(int s:{-1,1}){
        int i=s<0?13:6;
        rig.joint[i]={0,.24f*s,1.34f};rig.joint[i+1]={-.04f,.3f*s,1.06f};rig.joint[i+2]={.09f,.33f*s,.78f};
        rig.joint[i+3]={0,.13f*s,.85f};rig.joint[i+4]={.06f,.16f*s,.48f};rig.joint[i+5]={.01f,.17f*s,.11f};
    }
    for(int rank=0;rank<7;rank++){
        Fighter opponent;
        opponent.rank=rank;opponent.weapon=enemyWeapon(rank+1);
        kit.reset();
        kit.body(rig,opponent,!rank,1);
        kit.arms(rig,opponent,!rank,1);
        checkMesh(kit.plate);checkMesh(kit.cloth);checkMesh(kit.leather);
        assert(kit.plate.size>3000);
        auto& weapon=kit.Weapons[rank?1:0];
        assert(weapon[0].end>weapon[0].begin&&weapon[0].end<=kit.plate.size);
        assert(weapon[1].end>weapon[1].begin&&weapon[1].end<=kit.leather.size);
        opponent.disarmed=true;
        kit.reset();kit.arms(rig,opponent,!rank,1);
        assert(!weapon[0].end&&!weapon[1].end);
    }
    Mesh m;stadium(m);checkMesh(m);
    printf("arena: %d triangles, ",m.size/3);
    moving(m,g);checkMesh(m);
    printf("actors: %d triangles OK\n",m.size/3);
}
