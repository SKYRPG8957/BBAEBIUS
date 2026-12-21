#pragma once
#include "Duel.h"
#include "PrivateRoom.h"
#include "Performance.h"

namespace Sand::Custom {
struct Input {
    int keys=0;
    float yaw=0,elevation=0;
    BladeLine line=BladeLine::Free;
    bool freeLook=false,firstPerson=false,cancel=false;
    unsigned returnOf=0; // a request for an existing host swing, never a hit
};

// The host advances all seats together. No client-provided target, position,
// hit result or campaign progress participates in the simulation.
struct Battle {
    Fighter fighters[MaxPlayers]{};
    Climate climate{};
    BloodGround ground{};
    float time=0;
    int winner=-1;
    int sounds[MaxPlayers]{};
    int lastHitBy[MaxPlayers]{};

    void start(const Room& room){
        roundId=room.round;ground.reset(roundId);
        time=0;winner=-1;
        climate={};
        climate.random.seed^=roundId*2654435761u;
        climate.forced=room.weather>=0&&room.weather<=2?room.weather:Climate::Clear;
        climate.season(1);
        int count[2]{},index[2]{};
        for(const auto& s:room.seats)if(eligible(room,s))++count[s.team];
        for(int i=0;i<MaxPlayers;++i){
            const auto& s=room.seats[i];
            controls[i]={};
            sounds[i]=0;lastHitBy[i]=-1;
            Fighter& f=fighters[i];
            f=Fighter{};
            f.slot=i;
            if(!eligible(room,s)){f.hp=0;continue;}
            const float side=s.team?1.f:-1.f;
            // Line up in opposing pairs, filling both wings from the centre.
            // An odd team has a centre fighter. An even team straddles the axis.
            const int place=index[s.team]++;
            const float lane=(count[s.team]&1)?
                float((place+1)/2)*(place%2?-1.f:1.f):
                (float(place/2)+.5f)*(place%2?1.f:-1.f);
            f.p={side*6.f,2.4f*lane,0};
            f.face={-side,0,0};
            f.skill=.71f;
            const auto& role=Champions[s.hero];
            f.hp=f.maxHp=float(role.health);
            f.power=role.impact*.01f;
            f.armor=role.plate*.01f;
            f.bareHead=s.hero==Minwoo;
            f.weapon=s.weapon==1;
            f.school=s.weapon==2?School::Hoplomachus:School::Open;
            f.issuedPrimary=WeaponRemnant::profile(f.school,f.weapon!=0).kind;
            f.issuedBoard=f.school;
            const unsigned owner=unsigned(i)+1;
            f.gear.equip(roundId,owner,2*owner-1,2*owner);
            f.headClock.reset(roundId);
        }
    }

    int alive(const Room& room,int team)const{
        if(team!=0&&team!=1)return 0;
        int n=0;
        for(int i=0;i<MaxPlayers;++i)
            if(room.seats[i].team==team&&active(room,i))++n;
        return n;
    }
    int focus(const Room& room,int slot)const{
        return active(room,slot)?nearest(room,slot,false):-1;
    }

    // One call per host simulation tick (1/60 s), independent of draw rate.
    void step(const Room& room,const Input* inputs,float dt){
        for(int& event:sounds)event=0;
        if(room.stage!=Stage::Playing||room.round!=roundId||winner!=-1||
           !(dt>0&&dt<=.1f))return;
        for(int i=0;i<MaxPlayers;++i){
            auto& f=fighters[i];
            if(!room.seats[i].present){
                f.hp=0;f.interrupt();lastHitBy[i]=-1;
            }else if(bodyActive(f))f.decay(dt);
            if(!bodyActive(f)&&room.seats[i].present){
                f.interrupt();f.speed=0;f.posture={};
                f.fall=cap(f.fall+dt*1.38f);
            }
        }
        time+=dt;
        if(complete(room))return;
        // One shared adapter for the existing on-foot controls and rules.
        // Never call Game::update, which runs the campaign and its AI.
        Game game;
        game.playerView=game.field=true;
        game.boutId=roundId;
        weather(room,game,dt);
        game.climate=climate;
        game.ground=ground;game.ground.advance(dt,climate.rain);
        V before[MaxPlayers];
        float priorStep[MaxPlayers];
        for(int i=0;i<MaxPlayers;++i){
            before[i]=fighters[i].p;priorStep[i]=fighters[i].step;
        }
        for(int i=0;i<MaxPlayers;++i)if(active(room,i))
            moveSeat(room,i,inputs?inputs[i]:Input{},dt,game,before);
        separate(room,game);
        for(int i=0;i<MaxPlayers;++i)if(active(room,i))
            settleStride(i,before[i],priorStep[i],dt);
        // Commit all contacts from this same frame before applying damage.
        // Two lethal attacks crossing the contact threshold together can draw.
        ContactPlan strikes[MaxPlayers]{};
        for(int i=0;i<MaxPlayers;++i)if(active(room,i))
            strikes[i]=commit(room,i,dt);
        for(int i=0;i<MaxPlayers;++i){
            const auto& plan=strikes[i];
            if(plan.victim<0||!active(room,plan.victim))continue;
            auto& victim=fighters[plan.victim];
            game.clearAudioEvents();
            game.resolveCommittedMelee(fighters[i],victim,plan.toward,plan.edge.zone,plan.frontal,&plan.edge);
            if(game.sounds&(Hit|Clash)){
                sounds[plan.victim]|=game.sounds;
                lastHitBy[plan.victim]=i;
            }
        }
        for(int i=0;i<MaxPlayers;++i)if(room.seats[i].present)
            game.ground.collect(i,fighters[i],0,dt);
        ground=game.ground;
        complete(room);
    }

private:
    struct Controls {
        Game::FootTurn turn{};
        V travel{};
        float run=0,buffer=0;
        int previous=0,pending=0;
        BladeLine line=BladeLine::Free;
        unsigned returnOf=0;
    } controls[MaxPlayers]{};
    unsigned roundId=0;
    struct ContactPlan {
        int victim=-1;
        V toward{};
        bool frontal=false;
        Contact edge{};
    };

    static bool eligible(const Room& room,const Seat& s){
        return s.present&&(s.team==0||s.team==1)&&room.allowed(s.weapon)&&validLoadout(s.hero,s.variant);
    }
    bool active(const Room& room,int i)const{
        return i>=0&&i<MaxPlayers&&room.seats[i].present&&bodyActive(fighters[i]);
    }
    bool complete(const Room& room){
        const int a=alive(room,0),b=alive(room,1);
        if(a&&b)return false;
        winner=a?0:b?1:2;
        for(int i=0;i<MaxPlayers;++i)if(room.seats[i].present){
            auto& f=fighters[i];
            f.interrupt();f.speed=0;f.posture={};
            if(bodyActive(f))sounds[i]|=Roar;
        }
        return true;
    }
    // Focus may be behind the camera. A real swing only selects someone
    // inside the weapon's current reach and the same forward cone as Duel.
    int nearest(const Room& room,int slot,bool attack)const{
        const auto& f=fighters[slot];
        int best=-1;
        float best2=1.e12f;
        for(int i=0;i<MaxPlayers;++i){
            if(!active(room,i)||room.seats[i].team==room.seats[slot].team)continue;
            const auto& target=fighters[i];
            const V line=target.p-f.p;
            const float d2=dot(line,line);
            if(d2>=best2)continue;
            if(attack&&(d2>sq(f.strikeReach(target))||d2<1.e-8f||
               dot(line,f.face)<sqrtf(d2)*(f.move==Thrust?.74f:.39f)))continue;
            best=i;best2=d2;
        }
        return best;
    }

    void weather(const Room& room,Game& game,float dt){
        int living[MaxPlayers]{},n=0;
        for(int i=0;i<MaxPlayers;++i)if(active(room,i))living[n++]=i;
        // Climate has a two-person lightning API. Only choose the strike
        // point once, rotating the two possible direct targets across seats.
        const int first=int(climate.random.seed%unsigned(n));
        auto seat=[&](int j){return living[(first+j)%n];};
        climate.freshBolt=false;
        climate.update(dt,fighters[seat(0)],fighters[seat(1)]);
        if(!climate.freshBolt)return;
        int mask=0;
        game.b.hp=0;
        for(int k=0;k<n;k+=2){
            if(k)climate.flash(fighters[seat(k)],k+1<n?fighters[seat(k+1)]:game.b,climate.impact);
            for(int j=0;j<2&&k+j<n;++j)if(climate.struck&(1<<j)){
                const int at=seat(k+j);
                mask|=1<<at;lastHitBy[at]=-1;sounds[at]|=Hit;
            }
        }
        climate.struck=mask;
    }

    void moveSeat(const Room& room,int i,const Input& in,float dt,Game& game,const V* before){
        auto& c=controls[i];
        Fighter& f=game.a;
        f=fighters[i];
        game.clearAudioEvents();
        game.travel=c.travel;game.dashBuild=c.run;
        // Only the closest possible obstacle is needed for this short sweep.
        // The full crowd is separated below after all travel has completed.
        float distance2=1.e12f,body2=1.e12f;
        game.b.hp=0;
        for(int j=0;j<MaxPlayers;++j)if(j!=i&&active(room,j)){
            const auto& other=fighters[j];
            const V delta=before[j]-f.p;
            const float d2=dot(delta,delta);
            if(room.seats[j].team!=room.seats[i].team)distance2=fminf(distance2,d2);
            if(!other.prone()&&d2<body2){
                body2=d2;game.b.hp=1;game.b.p=before[j];
            }
        }
        int keys=in.keys&(Forward|Back|Left|Right|Light|Heavy|Guard|Shove|Dodge|Creep|Crouch|Jump|PassGrip);
        if(in.cancel){
            // Losing input focus is not a release gesture. Drop any uncommitted
            // strike and buffered tap, but let a committed swing finish.
            keys=0;c.buffer=0;c.pending=0;c.line=BladeLine::Free;
            f.held=0;f.charging=0;f.chamber=0;f.parry=0;f.block=false;
        }
        int tap=keys&~c.previous;c.previous=keys;
        const int ahead=!!(keys&Forward)-!!(keys&Back);
        const int across=!!(keys&Right)-!!(keys&Left);
        const V camera=std::isfinite(in.yaw)?dir(in.yaw):f.face;
        c.turn.guide(f,camera,dt,in.cancel||(in.freeLook&&!in.firstPerson)||!std::isfinite(in.yaw));
        const V view=c.turn.axes(f.face,camera,in.freeLook&&!in.firstPerson,ahead||across);
        V wish=(view*float(ahead)+view.right()*float(across)).unit();
        const bool moving=game.stepAction(dt,keys,wish,!in.firstPerson&&ahead<0);
        if(moving){keys&=~(Dodge|Guard|Shove);tap&=~(Dodge|Guard|Shove);}
        const bool aiming=f.held||(keys&(Light|Heavy|Guard|Shove));
        if(!in.firstPerson&&f.freeToAct()&&!f.root&&!moving&&!(tap&Dodge))c.turn.steer(f,wish,view,aiming,dt);
        else{
            c.turn.rate=0;
            if(!in.firstPerson&&f.swing)wish=c.turn.duringSwing(f,wish,c.travel);
            else if(f.freeToAct()&&(aiming||in.firstPerson))f.face=view;
        }
        f.guardZone=f.lowStrike()||in.elevation>.34f?Leg:in.elevation<-.09f?Head:Chest;
        const BladeLine line=in.line<=BladeLine::Last?in.line:BladeLine::Free;
        if((tap&PassGrip)&&!(keys&(Light|Heavy|Guard|Shove|Dodge|Crouch|Jump))&&f.beginPass()){
            c.buffer=0;c.pending=0;
        }
        const bool interrupt=in.cancel||in.freeLook||moving||
            (keys&(Light|Heavy|Guard|Dodge|Crouch|Jump|PassGrip|Shove));
        if(interrupt||!f.returnable()||f.swing<.033f||f.swing>.424f)c.returnOf=0;
        else{
            if(in.returnOf&&in.returnOf==f.swingSerial&&f.swing>=.052f&&
               line!=BladeLine::Free&&line==DirectionInput::opposite(f.cut))
                c.returnOf=in.returnOf;
            if(c.returnOf&&c.returnOf!=f.swingSerial)c.returnOf=0;
            if(c.returnOf&&f.swing<=.225f){
                const auto exit=AttackMotion::pose(f,0);
                if(exit.line!=AttackMotion::Line::None&&
                   f.returnStroke(DirectionInput::opposite(f.cut),exit.axis)){
                    c.buffer=0;c.pending=0;
                }
                c.returnOf=0;
            }
        }
        bool crowded=false;
        if(f.intactPole()&&(f.held==Light||(tap&Light)||c.pending==Light)){
            for(int j=0;j<MaxPlayers;++j)if(active(room,j)&&room.seats[j].team!=room.seats[i].team&&
                f.boundBy(before[j]-f.p)){crowded=true;break;}
        }
        actions(f,c,keys,tap,view,wish,line,dt,crowded,in.elevation);
        if(!moving){
            const bool running=!f.posture.duck&&wish.len()>.1f&&!f.block&&!f.swing&&!f.held&&
                !(keys&Creep)&&f.freeToAct()&&!f.root;
            game.dashBuild=cap(game.dashBuild+dt*(running?1.27f:-4.f));
            const float run=game.dashBuild;
            const float pace=(keys&Creep)||f.posture.duck>0?1.28f:3.28f+sq(run)*(3-2*run)*3.16f;
            const V change=wish*pace-game.travel;
            const float accel=(wish.len()<.1f||f.swing||distance2<sq(3.8f))?32.f:16.f;
            game.travel=game.travel+change.unit()*fminf(accel*climate.traction()*dt,change.len());
            if((!f.freeToAct()&&!f.swing)||f.root)game.travel={};
            game.walk(f,game.travel*(1-.162f*climate.water-.04f*climate.ice),dt,i);
        }
        game.limitArena(f);
        c.travel=game.travel;c.run=game.dashBuild;
        fighters[i]=f;
        sounds[i]|=game.sounds;
        if(f.lung&&int(time*2)!=int((time-dt)*2))sounds[i]|=Gasp;
    }

    static void actions(Fighter& f,Controls& c,int keys,int tap,V view,V wish,BladeLine line,float dt,bool crowded=false,float look=0){
        if((tap&Guard)&&f.freeToAct()&&f.canBlock()&&!f.held&&!f.cool){
            f.parry=.145f;f.cool=.33f;
        }
        if(!(keys&Guard))f.parry=0;
        c.buffer=fmaxf(0,c.buffer-dt);
        if((tap&(Light|Heavy))&&f.armed()&&!f.passing&&!f.held&&f.cool<=.16f){
            c.pending=(tap&Light)?Light:Heavy;c.buffer=.17f;c.line=line;
        }
        if(!f.armed()||f.passing||!c.buffer||f.stun||f.broken||f.knock||(keys&Guard)||(tap&(Dodge|Shove)))c.pending=0;
        f.block=(keys&Guard)&&f.freeToAct()&&f.canBlock()&&!f.held;
        if(!f.freeToAct())return;
        if((tap&Dodge)&&!f.ankle&&!f.locked&&!f.legLost&&!f.bothLegsLost&&f.breath>=14&&!f.root){
            f.beginEvade(wish.len()?wish:view*(-1),.32f,dt);f.breath-=14;
            f.block=false;f.held=0;f.charging=0;f.parry=0;
            return;
        }
        if(f.block||f.cool)return;
        if((tap&Shove)&&bodyAllows(f,Bash)){f.target=Chest;f.start(Bash,0,false);return;}
        if(!f.held&&c.pending){
            f.held=c.pending;c.pending=0;
            f.cut=f.intactPole()?f.poleLine(crowded,c.line):c.line;f.chamber=0;
        }
        if(!f.held)return;
        f.shortenPole(crowded,line);
        const int move=f.heldMove();
        if(!bodyAllows(f,move)){f.interrupt();return;}
        const bool low=f.lowStrike()||((keys&Crouch)&&Game::canLower(f)&&!f.posture.airborne());
        const auto next=f.intactPole()&&move==Thrust?BladeLine::Point:
            low?BladeLine::LowLeft:f.posture.airborne()?BladeLine::High:
            move==Thrust?BladeLine::Point:line==BladeLine::Free?f.cut:line;
        if(next!=f.cut)f.chamber=0;
        f.cut=next;f.chamber=cap(f.chamber+dt/.15f);
        if(move==Thrust)f.aimPoint(look);
        else f.pointPitch=0;
        f.target=f.prone()||low||next==BladeLine::LowLeft||next==BladeLine::LowRight?Leg:
            next==BladeLine::High?Head:move==Thrust?f.pointZone():
            next==BladeLine::FromLeft||next==BladeLine::FromRight?Arm:Chest;
        f.charging=cap(f.charging+dt*1.4f);
        if(!(keys&f.held)||f.charging>=1)f.start(move,f.charging,false,f.cut);
    }

    void separate(const Room& room,Game& game){
        constexpr float space=1.04f;
        for(int pass=0;pass<4;++pass){
            bool overlap=false;
            for(int i=0;i<MaxPlayers;++i)if(active(room,i)){
                auto& a=fighters[i];
                for(int j=i+1;j<MaxPlayers;++j)if(active(room,j)){
                    auto& b=fighters[j];
                    const V line=b.p-a.p;
                    const float d2=dot(line,line);
                    if(d2>=sq(space-.0001f))continue;
                    const float d=sqrtf(d2);
                    const V axis=d>.0001f?line*(1/d):V{1,0,0};
                    const V push=axis*((space-d)*.5f);
                    a.p=a.p-push;b.p=b.p+push;
                    game.limitArena(a);game.limitArena(b);
                    overlap=true;
                }
            }
            if(!overlap)break;
        }
    }

    // Game::walk accumulates an intended stride before crowd separation.
    // Do not run in place or play footsteps while pinned against a rival.
    // Exclude the other body's shove from the distance walked under power.
    void settleStride(int i,V from,float previous,float dt){
        auto& f=fighters[i];
        if(f.step<=previous||f.speed<=.05f)return;
        const float walked=cap(dot(f.p-from,f.stride),0.f,f.speed*dt);
        if(walked+.0001f>=f.speed*dt)return;
        f.speed=walked/dt;
        f.step=previous+walked*3.45f;
        if(int(previous*2/Tau)==int(f.step*2/Tau))sounds[i]&=~StepDust;
        if(f.speed<.05f){
            controls[i].run=0;
            controls[i].travel={};
        }
    }

    ContactPlan commit(const Room& room,int i,float dt){
        auto& f=fighters[i];
        // This mode resolves once at the host's contact crossing. Mark the
        // active edge for the same return checks as the on-foot solo duel.
        if(f.swing&&!f.edgeClosed&&f.move!=Bash)f.edgeDriven=true;
        const float before=f.swing;
        f.swing=fmaxf(0,before-dt);
        if(before<=.38f||f.swing>.38f||f.edgeClosed)return {};
        f.edgeClosed=true;
        if(!bodyAllows(f,f.move)||f.stun){f.interrupt();return {};}
        sounds[i]|=Whoosh;
        const int j=nearest(room,i,true);
        if(j<0||fighters[j].dodge>.08f)return {};
        const auto& target=fighters[j];
        const V toward=(target.p-f.p).unit();
        // Duck under a high cut or jump over a sweep. A shield deliberately
        // raised high leaves the shins exposed, and vice versa.
        if((f.target==Head&&(target.prone()||target.lowStrike()))||
           (f.target==Leg&&target.posture.height>.5f))return {};
        const bool frontal=dot(target.face,toward)<-.25f&&
            !(target.guardZone==Head&&f.target==Leg)&&!(target.guardZone==Leg&&f.target==Head);
        // These are host stance estimates, not skeletal sweeps. Leave the
        // contact time invalid so measured-contact consumers can tell.
        Contact side;
        side.zone=f.target;
        const float lateral=DirectionInput::axis(f.cut).x;
        const V approach=f.face.right()*lateral-toward;
        side.right=dot(target.face.right(),approach)>0;
        if(!Game::fallPartPresent(target,side.zone,side.right,false))return {};
        side.cover=(side.zone==Head&&target.bareHead)||target.armorBroken(side.zone,side.right)?
            Contact::Cover::Skin:Contact::Cover::Plate;
        side.point=target.p-toward*.19f+Up*(side.zone==Head?1.74f:side.zone==Leg?.61f:1.28f);
        if(side.zone==Arm||side.zone==Leg)
            side.point=side.point+target.face.right()*((side.right?1.f:-1.f)*(side.zone==Arm?.3f:.14f));
        return {j,toward,frontal,side};
    }
};
} // namespace Sand::Custom
