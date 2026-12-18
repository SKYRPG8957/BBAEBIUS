#pragma once
#include "Duel.h"
#include "StrikePath.h"
#include <cmath>

namespace Sand {

// One instance per unordered pair of touching colliders.
class SteelContact {
public:
	enum class Part { Sword, Spear, Rim, Armour };
	enum class Surface { Steel, Bronze, Wood, Hide };
	struct Side { Part part; Surface surface; V velocity; };
	struct Response {
		bool onset=false;
		V point{}, slideDirection{}, deflection{};
		float slide=0, bounce=0, vibration=0, sparks=0, hitSound=0, scrapeSound=0;
	};

	void reset() { *this=SteelContact{}; }

	// Also tick gaps between contacts, so brief solver jitter cannot retrigger a hit.
	Response separated(float dt) {
		elapse(dt);
		gap+=cap(dt,0,1);
		Response out;
		out.vibration=ring;
		return out;
	}

	// Normal points from B towards A. Each velocity is evaluated at the contact.
	Response touch(float dt,V point,V normal,Side a,Side b,float rain) {
		if(normal.len()<.0001f) return separated(dt);
		elapse(dt);
		Response out;
		out.vibration=ring;
		out.point=point;
		const V n=normal.unit(), relative=a.velocity-b.velocity;
		const float along=dot(relative,n);
		if(along>.02f) {
			gap+=cap(dt,0,1);
			return out;
		}
		const V tangent=relative-n*along;
		const float wet=cap(rain), closing=cap(-along/10), speed=cap(tangent.len()/9);
		const float hard=sqrtf(hardness(a.surface)*hardness(b.surface));
		const float edge=.5f*(shape(a.part)+shape(b.part));
		const bool metal=metallic(a.surface) && metallic(b.surface);
		out.slideDirection=tangent.unit();
		out.slide=cap(speed*(.62f+.26f*hard+.12f*wet)*(1-.42f*closing));
		out.scrapeSound=out.slide*(.28f+.52f*hard)*(1-.6f*wet);
		const float load=cap(.93f*closing+.27f*speed);
		const bool strike=closing>.018f || (speed>.06f && along<-.005f);
		if(strike && gap>=.045f) {
			out.onset=true;
			out.bounce=closing*hard*(1-.31f*speed)*(1-.12f*wet);
			out.deflection=n*out.bounce;
			out.hitSound=load*(.46f+.54f*hard)*(1-.29f*wet);
			if(metal) out.sparks=cap((load-.1f)*edge*(.43f+speed))*(1-.88f*wet);
			ring=fmaxf(ring,load*hard*edge*(1-.24f*wet));
			out.vibration=ring;
			gap=0;
		} else if(gap<.045f) gap=0;
		return out;
	}

private:
	float gap=1, ring=0;
	void elapse(float dt) {
		ring*=expf(-cap(dt,0,1)*24);
		if(ring<.0001f) ring=0;
	}
	static bool metallic(Surface s) { return s==Surface::Steel || s==Surface::Bronze; }
	static float hardness(Surface s) {
		switch(s) {
			case Surface::Steel: return 1;
			case Surface::Bronze: return .81f;
			case Surface::Wood: return .32f;
			case Surface::Hide: return .12f;
		}
		return 0;
	}
	static float shape(Part p) {
		switch(p) {
			case Part::Sword: return 1;
			case Part::Spear: return .91f;
			case Part::Rim: return .84f;
			case Part::Armour: return .67f;
		}
		return 0;
	}
};

// Game thread only. Bind one instance to a stable attacker, never a camera
// target. The event contains no references back into the damage simulation.
class StrikeFeedback {
public:
    enum class Kind { Body, Miss, Clash, Guard, Push };
    enum class Channel { Camera, Sound, Hand };
    struct Id { unsigned bout=0,owner=0,swing=0; };
    struct Event {
        Id id{};
        unsigned victim=0;
        Kind kind=Kind::Miss;
        V point{},handAxis{},cameraAxis{}; // world metres, then unit vectors
        float strength=0,camera=0,hand=0,volume=0,sparks=0,age=0;
        bool parried=false;
        bool blocked()const{return kind==Kind::Guard||kind==Kind::Clash;}
        // Return a world translation. No view rotation, input or clock change.
        V cameraShift(float seconds,unsigned viewer,float reduction)const{
            if(!(seconds>0&&seconds<span())||(viewer!=id.owner&&viewer!=victim))return {};
            const float wave=sinf(.5f*Tau*seconds/span());
            return cameraAxis*((viewer==id.owner?1.f:-1.f)*camera*sq(wave)*(1-cap(reduction)));
        }
        float span()const{return kind==Kind::Push?.16f:kind==Kind::Clash?.09f:.12f;}
    };

    void reset(){*this=StrikeFeedback{};}
    bool begin(Id id){
        if(bound&&(current.owner!=id.owner||current.bout>id.bout||
           (current.bout==id.bout&&current.swing>=id.swing)))return false;
        if(bound&&current.bout!=id.bout)used=0;
        current=id;bound=open=true;count=0;
        return true;
    }
    bool cancel(Id id){
        if(!active(id))return false;
        open=false;
        return true;
    }
    bool contact(const StrikePath::Hit& h){
        const Id id{h.bout,h.owner,h.swing};
        const auto& t=h.touch;
        const bool parry=h.kind==StrikePath::Kind::Parry;
        const bool guard=parry||h.kind==StrikePath::Kind::Guard;
        if(!eligible(id,h.victim)||!t.valid()||h.kind==StrikePath::Kind::None||
           t.shield!=guard||!valid(t.point)||!direction(t.normal)||!valid(t.relative)||
           !(dot(t.relative,t.normal)<0)||!(h.force>0&&h.force<=1))return false;
        const V n=t.normal.unit(),tangent=t.relative-n*dot(t.relative,n);
        const V drag=tangent.len()>.04f?tangent.unit():V{};
        Event e;
        e.point=t.point;e.victim=h.victim;e.parried=parry;
        if(guard){
            e.kind=Kind::Guard;
            e.strength=(parry?1.f:.74f)*h.force;
            e.handAxis=(n+Up*(parry?.32f:.19f)-drag*.15f).unit();
            e.cameraAxis=(n+Up*.26f).unit();
            e.camera=.010f*e.strength;e.hand=e.strength;
        }else{
            e.kind=Kind::Body;
            e.strength=.93f*h.force;
            e.handAxis=(n-drag*.34f-Up*.08f).unit();
            e.cameraAxis=(n-Up*.17f-drag*.22f).unit();
            e.camera=.014f*e.strength;e.hand=.8f*e.strength;
        }
        e.volume=.18f+.77f*e.strength;
        return publish(e);
    }

    // One physical onset. For two active swings mark both pairs, then
    // publish once on the caller. A reversed callback cannot ring again.
    bool duel(Id id,StrikeFeedback& opposing,Id other,const SteelContact::Response& r,V normal){
        if(id.bout!=other.bout||!opposing.eligible(other,id.owner))return false;
        const int previous=count;
        const bool queued=clash(id,other.owner,r,normal);
        // A full queue can discard the cue, never turn the other swing into a miss.
        if(count!=previous)opposing.touched[opposing.count++]=id.owner;
        return queued;
    }
    bool clash(Id id,unsigned victim,const SteelContact::Response& r,V normal){
        if(!eligible(id,victim)||!r.onset||!valid(r.point)||!direction(normal)||
           !valid(r.slideDirection)||!(r.hitSound>0&&r.hitSound<=1)||
           !(r.bounce>=0&&r.bounce<=1)||!(r.sparks>=0&&r.sparks<=1))return false;
        const V n=normal.unit();
        V side=r.slideDirection-n*dot(r.slideDirection,n);
        if(side.len()<.001f)side=cross(fabsf(n.z)<.95f?Up:V{1,0,0},n);
        Event e;
        e.kind=Kind::Clash;e.point=r.point;e.victim=victim;
        e.strength=.62f*r.hitSound+.38f*r.bounce;
        e.handAxis=(n-side.unit()*.52f).unit();
        e.cameraAxis=(n+side.unit()*.35f).unit();
        e.camera=.009f*e.strength;e.hand=e.strength;
        e.sparks=r.sparks;e.volume=r.hitSound;
        return publish(e);
    }
    // Only on a confirmed shove/horse impact. Normal points back to owner.
    bool push(Id id,unsigned victim,V point,V normal,float closing){
        if(!eligible(id,victim)||!valid(point)||!direction(normal)||
           !(closing>0&&std::isfinite(closing)))return false;
        Event e;
        e.kind=Kind::Push;e.point=point;e.victim=victim;
        e.strength=.82f*cap(closing/5);
        e.handAxis=(normal.unit()-Up*.38f).unit();
        e.cameraAxis=(normal.unit()-Up*.32f).unit();
        e.camera=.013f*e.strength;e.hand=.48f*e.strength;
        e.volume=.22f+.62f*e.strength;
        return publish(e);
    }
    // Closing a real attack window may emit a miss. Never call on a cancel.
    bool finish(Id id,V tip,V velocity){
        if(!cancel(id)||count||!valid(tip)||!valid(velocity)||velocity.len()<.45f)return false;
        Event e;
        e.kind=Kind::Miss;e.point=tip;e.victim=id.owner;
        e.handAxis=e.cameraAxis=velocity.unit();
        e.strength=.24f*cap(velocity.len()/12);
        e.volume=.07f+.64f*e.strength;
        return publish(e);
    }

    int pending()const{return used;}
    unsigned overflow()const{return dropped;}
    // Tick once before sampling new hits. Leave stopped while paused.
    void advance(float dt){
        if(!(dt>0&&std::isfinite(dt)))return;
        int keep=0;
        for(int i=0;i<used;++i){
            slots[i].event.age+=dt;
            if(slots[i].event.age<.18f)slots[keep++]=slots[i];
        }
        used=keep;
    }
    bool take(Channel channel,Event& out){
        if(unsigned(channel)>unsigned(Channel::Hand))return false;
        const unsigned bit=1u<<unsigned(channel);
        for(int i=0;i<used;++i){
            auto& slot=slots[i];
            if(slot.read&bit)continue;
            out=slot.event;slot.read|=bit;
            if(slot.read==7){
                --used;
                for(int j=i;j<used;++j)slots[j]=slots[j+1];
            }
            return true;
        }
        return false;
    }

    // Optional Sound consumer for the existing CloseFoley/ArenaMix bank.
    // Layered voices share the same point, age and consumption bit.
    template<class Mixer>
    bool play(Mixer& mix,V ear,V listenerRight,Event& e){
        if(!valid(ear)||!direction(listenerRight)||!take(Channel::Sound,e))return false;
        if(!mix.ready){
            mix.bed.trigger(e.blocked()?Sand::Clash:e.kind==Kind::Miss?Whoosh:Hit,e.strength,false);
            return true;
        }
        const V delta=e.point-ear;
        const float d=delta.len(),pan=.88f*dot(delta.unit(),listenerRight.unit());
        const float gain=e.volume/(1+.32f*fmaxf(0,d-1));
        const float delay=cap(d/343.f-e.age,0,.18f);
        switch(e.kind){
            case Kind::Miss:
                mix.play(16,2,gain,pan,.8f+1.6f*e.strength,delay);
                break;
            case Kind::Clash:
                mix.play(18,3,gain*.58f,pan,1.08f,delay,.97f);
                mix.play(26,2,gain*.15f,pan,1.f,delay+.021f);
                break;
            case Kind::Guard:
                mix.play(21,3,gain*.42f,pan,e.parried?1.06f:.81f,delay);
                mix.play(25,1,gain*.36f,pan,.77f,delay+.004f,.6f);
                if(e.parried)mix.play(18,3,gain*.31f,pan,1.1f,delay);
                break;
            case Kind::Body:
                mix.play(24,1,gain*.49f,pan,.94f,delay,.92f,-1,145);
                mix.play(25,1,gain*.36f,pan,.88f,delay+.006f,.7f);
                mix.play(12,4,gain*.14f,pan,.9f,delay+.016f);
                break;
            case Kind::Push:
                mix.play(25,1,gain*.47f,pan,.68f,delay,.34f);
                mix.play(12,4,gain*.27f,pan,.73f,delay+.013f,.62f);
                break;
        }
        return true;
    }
private:
    static constexpr int Targets=16,Capacity=2*Targets;
    struct Slot {Event event{};unsigned read=0;};
    Slot slots[Capacity]{};
    Id current{};
    unsigned touched[Targets]{},dropped=0;
    int used=0,count=0;
    bool bound=false,open=false;
    static bool valid(V v){return std::isfinite(dot(v,v));}
    static bool direction(V v){return valid(v)&&dot(v,v)>.000001f;}
    bool active(Id id)const{
        return open&&id.bout==current.bout&&id.owner==current.owner&&id.swing==current.swing;
    }
    bool eligible(Id id,unsigned victim)const{
        if(!active(id)||victim==id.owner||count==Targets)return false;
        for(int i=0;i<count;++i)if(touched[i]==victim)return false;
        return true;
    }
    bool publish(Event e){
        if(e.kind!=Kind::Miss)touched[count++]=e.victim;
        if(used==Capacity){++dropped;return false;}
        e.id=current;
        slots[used++]={e,0};
        return true;
    }
};

} // namespace Sand
