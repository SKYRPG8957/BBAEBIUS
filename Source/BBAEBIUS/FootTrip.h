#pragma once
#include "Duel.h"
#include "Footing.h"

// One world-space frame per game tick. A loose piece owns no combat state.
// A missing sample is a cut in the trajectory, never a sweep from the origin.
namespace Sand {
struct FootTrip {
    static constexpr int Actors=10, Parts=5, Count=Actors*Parts;
    enum Part { ShieldArm, LeftLeg, RightLeg, Skull, WeaponArm };
    enum class Reaction { None, Brush, Stumble, Fall };
    struct Piece {
        unsigned id=0;
        Segment axis{};
        float bottom=0,mass=0;
        static constexpr int Limit=4;
        Segment extra[Limit]{};
        int count=0;
        const Segment& section(int i)const{return i?extra[i-1]:axis;}
    };
    struct Pose {
        unsigned id=0;
        V root{},balance{};
        Segment sole[2]{};
        float load[2]{};
    };
    struct Frame {
        Pose poses[Actors]{};
        Piece pieces[Count]{};
    };
    struct Event {
        Reaction reaction=Reaction::None;
        int walker=0,foot=0,part=0;
        float time=2,loss=0;
        V point{},momentum{},travel{};
    };
    static int actor(const Game& g,const Fighter& f){
        return &f==&g.a?0:f.slot>=0&&f.slot<Actors-1?1+f.slot:-1;
    }
    static bool present(const Fighter& f,int part){
        switch(part){
            case ShieldArm:return f.severed;
            case WeaponArm:return f.rightArmLost;
            case LeftLeg:return f.lostLeg(false)||(f.ankle&&!f.rightFoot);
            case RightLeg:return f.lostLeg(true)||(f.ankle&&f.rightFoot);
            case Skull:return f.headLost;
            default:return false;
        }
    }
    static bool standing(const Fighter& f){
        return f.hp>0&&f.trauma.ending==Condition::Active&&!f.headLost&&!f.mounted&&
            !f.legLost&&!f.ankle&&!f.bothLegsLost&&!f.hop&&!f.launchHeight()&&
            !f.prone()&&!f.dodge&&!f.evading()&&!f.knock&&!f.trauma.falling();
    }
    static bool valid(V p){return std::isfinite(dot(p,p))&&dot(p,p)<1.e6f;}
    static bool valid(const Pose& p,float floor){
        if(!p.id||!valid(p.root)||!valid(p.balance)||fabsf(p.root.z-floor)>.04f||
           (p.balance-p.root).len()>1.95f||p.balance.z<floor+.30f)return false;
        for(int i=0;i<2;++i){
            const Segment& shoe=p.sole[i];
            const float l=(shoe.a-shoe.b).len();
            if(!(shoe.radius>=.025f&&shoe.radius<=.075f&&l>.06f&&l<.32f&&
                 p.load[i]>=0&&p.load[i]<=1&&(shoe.a-p.root).len()<1.55f&&
                 (shoe.b-p.root).len()<1.55f))return false;
        }
        return true;
    }
    static bool low(const Segment& r,float floor){
        const V center=r.at(.5f);
        return center.z>=floor&&center.z<=floor+.34f&&
            fminf(r.a.z,r.b.z)-r.radius<=floor+.085f;
    }
    static bool onFloor(const Piece& p,float floor){
        if(!p.id||p.count<0||p.count>Piece::Limit||
           !(p.mass>.25f&&p.mass<25.f&&fabsf(p.bottom-floor)<.033f))return false;
        bool supported=false;
        for(int j=0;j<=p.count;++j){
            const auto& r=p.section(j);
            if(!valid(r.a)||!valid(r.b)||!(r.radius>.02f&&r.radius<.17f&&
               (r.a-r.b).len()<1.15f&&(r.at(.5f)-p.axis.at(.5f)).len()<1.4f))return false;
            supported|=low(r,floor);
        }
        return supported;
    }

    struct Walk {
        Pose before{};
        Footing::Balance catchStep{};
        float delay=0;
    } legs[Actors]{};
    struct Rest {
        Piece before{};
        float age=0;
        unsigned occupied=0;
    } objects[Count]{};
    unsigned bout=0;
    float last=-1;

    static V flat(V p){p.z=0;return p;}
    static bool continuous(Segment a,Segment b,float dt,float limit){
        return (a.a-b.a).len()<dt*limit+.012f&&(a.b-b.b).len()<dt*limit+.012f;
    }
    // A new shape or a discontinuity in any of its endpoints breaks
    // the trajectory for the entire body, including its 64 ms rest timer.
    static bool continuous(const Piece& a,const Piece& b,float dt){
        if(a.id!=b.id||a.count!=b.count)return false;
        for(int j=0;j<=b.count;++j){
            const auto& old=a.section(j);
            const auto& now=b.section(j);
            if(fabsf(old.radius-now.radius)>.0005f||!continuous(old,now,dt,7.f)||
               fabsf(old.at(.5f).z-now.at(.5f).z)>dt*.90f)return false;
        }
        return true;
    }
    // The opposed foot's load and the centre projected ahead of its heel
    // separate a glancing toe tap from arresting a committed step.
    static Event assess(const Pose& old,const Pose& now,int foot,const Piece& part,
                        const Contact& hit,float dt,float wet,float frost){
        Event result;
        if(!hit.valid()||hit.closing<.23f||!valid(hit.relative))return result;
        const V velocity=flat(now.root-old.root)*(1/dt);
        const float pace=velocity.len();
        if(!(pace>.25f&&pace<=10.5f))return result;
        const V travel=velocity.unit();
        const float advance=dot(hit.relative,travel);
        const float descent=fmaxf(0,-hit.relative.z);
        if(advance<.18f&&descent<.35f)return result;
        const int brace=1-foot;
        const float t=hit.time;
        const V pivot=mix(old.sole[brace].at(.36f),now.sole[brace].at(.36f),t);
        const V balance=mix(old.balance,now.balance,t);
        const float braced=old.load[brace]+(now.load[brace]-old.load[brace])*t;
        const float carried=cap((dot(balance-pivot,travel)+pace*.072f)/.52f);
        const float normal=cap((hit.closing-.23f)/3.8f);
        const float burden=cap((part.mass/(part.mass+2.55f))/.60f);
        const float cant=cap(.20f*wet+.30f*frost,0,.34f);
        const float paceLoad=cap((pace-.52f)/4.05f);
        const float loss=cap(paceLoad*(.26f+.74f*normal)*(.43f+.57f*burden)*
            (.53f+.34f*carried+.13f*(1-braced)+cant));
        // A heel dragged backwards or a passing object alone cannot fell a runner.
        const float drive=cap((advance+.43f*descent)/1.45f);
        const float score=loss*drive;
        result.reaction=score>.60f?Reaction::Fall:score>.164f?Reaction::Stumble:Reaction::Brush;
        result.foot=foot;
        result.time=t;
        result.point=hit.point;
        result.travel=travel;
        result.loss=score;
        // Reduced mass limits the impulse. Apply at the measured point in
        // the Chaos adapter, which also provides the angular response.
        const float speed=fminf(2.65f,hit.closing*(2.55f/(part.mass+2.55f)));
        const V away=flat(hit.normal)*(-1);
        const V direct=dot(away,travel)>.10f?mix(travel,away,.64f).unit():travel;
        result.momentum=direct*(speed*part.mass);
        return result;
    }

    void respond(Game& game,Fighter& f,Walk& state,const Event& e){
        const float side=e.foot==0?-1.f:1.f;
        state.delay=e.reaction==Reaction::Brush?.16f:.38f;
        if(e.reaction==Reaction::Fall){
            state.catchStep={};
            f.push=e.travel;
            f.topple(.35f+.53f*e.loss);
            state.before={};
        }else{
            auto& s=state.catchStep;
            s.sideVelocity+=side*(.45f+2.4f*e.loss);
            s.twistVelocity-=side*(.58f+3.f*e.loss);
            s.backVelocity-=.75f+3.25f*e.loss;
            s.stepVelocity+=side*(42.f+132.f*e.loss);
            if(e.reaction==Reaction::Brush)return;
            f.interrupt();
            f.stun=fmaxf(f.stun,.075f+.16f*e.loss);
            f.slow=fmaxf(f.slow,.18f+.22f*e.loss);
        }
        if(&f==&game.a){
            game.pendingAttack=0;
            game.bufferTime=0;
        }
    }

    void reset(){*this={};}
    template<class Emit>
    void step(Game& g,const Frame& scene,float dt,Emit&& emit){
        if(g.phase!=Fight||g.entry.holding()||!(dt>=.0001f&&dt<=.10f)||
           !std::isfinite(g.roundTime)){reset();return;}
        if(g.boutId!=bout||g.roundTime<last){reset();bout=g.boutId;}
        if(last==g.roundTime)return;
        last=g.roundTime;
        const float floor=g.card.bridge()?DeckZ:0;
        // Stable body slots, not current focus or render order.
        Fighter* people[Actors]{};
        people[0]=&g.a;
        auto add=[&](Fighter& f){
            const int id=actor(g,f);
            if(id>0)people[id]=&f;
        };
        add(g.b);
        if(g.card.teams())for(auto& lane:g.lanes){add(lane.ally);add(lane.rival);}
        for(int i=0;i<Count;++i){
            const Piece& p=scene.pieces[i];
            Rest& o=objects[i];
            if(!people[i/Parts]||!present(*people[i/Parts],i%Parts)||!onFloor(p,floor)){
                o={};continue;
            }
            if(!continuous(o.before,p,dt)){
                o={};o.before=p;continue;
            }
            o.age=fminf(1,o.age+dt);
        }
        for(int i=0;i<Actors;++i){
            Walk& w=legs[i];
            w.delay=fmaxf(0,w.delay-dt);
            const Pose& current=scene.poses[i];
            if(!people[i]||!standing(*people[i])||!valid(current,floor)){
                w.before={};w.catchStep={};continue;
            }
            w.catchStep.advance(dt,false);
            if(current.id!=w.before.id||(current.root-w.before.root).len()>dt*10.5f+.01f||
               !continuous(w.before.sole[0],current.sole[0],dt,28.f)||
               !continuous(w.before.sole[1],current.sole[1],dt,28.f)){
                w.before=current;w.catchStep={};
                for(auto& o:objects)o.occupied&=~(1u<<i);
                continue;
            }
            Event first;
            for(int j=0;j<Count;++j){
                Rest& object=objects[j];
                if(!object.before.id)continue;
                const Piece& piece=scene.pieces[j];
                const unsigned bit=1u<<i;
                bool touching=false;
                const bool held=!!(object.occupied&bit);
                // Test the actual low sections, never the chord over a
                // bent joint. Both feet share one occupancy bit per body.
                for(int k=0;k<=piece.count;++k){
                    const auto& axis=piece.section(k);
                    const auto& before=object.before.section(k);
                    if(!low(axis,floor)||(axis.at(.5f)-current.root).len()>2.55f)continue;
                    for(int f=0;f<2;++f){
                        const auto& shoe=current.sole[f];
                        const auto& prev=w.before.sole[f];
                        const float radius=shoe.radius+axis.radius;
                        touching|=closest(shoe,axis).dist2<sq(radius+(held?.035f:0.f));
                        if(held||object.age<.064f||w.delay>0||!low(before,floor)||
                           closest(prev,before).dist2<=sq(radius))continue;
                        Contact hit;
                        if(!sweepPair(prev,shoe,before,axis,dt,hit))continue;
                        Event candidate=assess(w.before,current,f,piece,hit,dt,g.climate.water,g.climate.ice);
                        if(candidate.reaction==Reaction::None)continue;
                        if(candidate.time<first.time){
                            first=candidate;first.walker=i;first.part=j;
                        }
                    }
                }
                if(touching)object.occupied|=bit;
                else object.occupied&=~bit;
            }
            w.before=current;
            if(first.reaction!=Reaction::None){
                respond(g,*people[i],w,first);
                emit(first);
            }
        }
        for(int i=0;i<Count;++i)if(objects[i].before.id)objects[i].before=scene.pieces[i];
    }
};
} // namespace Sand
