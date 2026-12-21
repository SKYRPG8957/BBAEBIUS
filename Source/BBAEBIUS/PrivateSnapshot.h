#pragma once
#include "Duel.h"

namespace Sand::Custom {
// One host-authored render sample. The receiver never resumes a simulation
// from this data. Unsent histories, solver state and inactive seats reset.
struct Snapshot {
    static constexpr int Capacity=16384;

private:
    static constexpr int Seats=20;
    static constexpr unsigned SeatsMask=(1u<<Seats)-1u;
    static constexpr unsigned Magic=0x33535042u; // "BPS3" on the wire
    static constexpr int HeaderBytes=42,SeatBytes=240;
    static_assert(HeaderBytes+Seats*SeatBytes<=Capacity);
    static int length(unsigned mask){
        int size=HeaderBytes;
        for(;mask;mask&=mask-1)size+=SeatBytes;
        return size;
    }

    // Encode from copies so both directions use precisely the same field list.
    // All quantities have explicit byte widths and little-endian order.
    struct Wire {
        const unsigned char* src;
        unsigned char* dst;
        int limit;
        int used=0;
        bool ok=true;

        unsigned number(unsigned value,int width){
            if(!ok||width>limit-used){ok=false;return 0;}
            if(src){
                value=0;
                for(int i=0;i<width;++i)value|=unsigned(src[used++])<<(8*i);
            }else{
                for(int i=0;i<width;++i)dst[used++]=static_cast<unsigned char>(value>>(8*i));
            }
            return value;
        }
        void require(bool valid){if(!valid)ok=false;}
        void id(unsigned& value){value=number(value,4);}
        void index(int& value,int low,int high,int width=1){
            if(!src)require(value>=low&&value<=high);
            const unsigned code=number(unsigned(value)-unsigned(low),width);
            if(code>unsigned(high-low)){ok=false;return;}
            value=low+int(code);
        }
        template<class Enum> void choice(Enum& value,Enum last){
            int key=int(value);
            index(key,0,int(last));
            if(ok)value=static_cast<Enum>(key);
        }
        template<class... Bits> void flags(Bits&... values){
            constexpr int n=sizeof...(values);
            static_assert(n>0&&n<=32);
            unsigned word=0,i=0;
            if(!src)((word|=unsigned(values)<<i++),...);
            word=number(word,(n+7)/8);
            if constexpr(n<32)require(word<(1u<<n));
            i=0;
            ((values=bool(word&(1u<<i++))),...);
        }
        // Check before converting. No floating point representation ever
        // crosses the network. Positive life/timer values must not become zero.
        void fixed(float& value,int width,float scale,int bias,unsigned top){
            unsigned code=0;
            if(!src){
                const double x=double(value)*scale+bias;
                if(!(x>=0&&x<=double(top)+.0001)){ok=false;return;}
                code=unsigned(x+.5);
                if(!bias&&value>0&&code==0)code=1;
            }
            code=number(code,width);
            if(code>top){ok=false;return;}
            value=float((double(code)-bias)/scale);
        }
        void unit(float& v){fixed(v,1,255,0,255);}
        void timer(float& v){fixed(v,2,1000,0,65535);}
        void longTime(float& v){fixed(v,2,100,0,65535);}
        void age(float& v){
            // A grounded survivor can be prone for the rest of a long round.
            // Only the first seconds affect the pose.
            if(!src&&std::isfinite(v)&&v>655.f)v=655.f;
            longTime(v);
        }
        void axis(V& v){
            for(float* p:{&v.x,&v.y,&v.z}){
                // A normalized vector may be a few ulps past one.
                if(!src&&*p>=-1.00001f&&*p<=1.00001f)*p=cap(*p,-1,1);
                fixed(*p,1,127,127,254);
            }
        }
        void vector(V& v){
            for(float* p:{&v.x,&v.y,&v.z})fixed(*p,2,128,32768,65535);
        }
        void header(unsigned mask,Climate& c,float& seconds){
            require(number(Magic,4)==Magic);
            require(number(mask,4)==mask);
            fixed(seconds,4,1000,0,604800000u);
            index(c.sky,0,Climate::Winter);
            index(c.forced,-1,Climate::Winter);
            flags(c.freshBolt);
            index(c.struck,0,int(SeatsMask),3);
            id(c.random.seed);
            for(float* v:{&c.rain,&c.snow,&c.water,&c.ice})fixed(*v,2,65535,0,65535);
            longTime(c.next);longTime(c.bolt);longTime(c.thunder);
            vector(c.impact);
        }
        void latest(Fighter& f){
            id(f.touchSerial);
            auto& t=f.touches[f.touchSerial%Fighter::TouchCount];
            if(!src)require(t.serial==f.touchSerial);
            t.serial=f.touchSerial;
            index(t.zone,Chest,Head);index(t.action,Slash,Net);
            flags(t.right,t.foot,t.detached,t.guarded,t.parried,t.finalBlow);
            unit(t.depth);unit(t.load);unit(t.protection);axis(t.incoming);
            auto& m=t.measured;
            index(m.zone,Chest,Head);index(m.bone,-1,254);
            flags(m.right,m.foot,m.shield);
            // 2 is the no-measurement sentinel. Never promote a pose estimate
            // into a measured blade contact by clamping it to the frame end.
            if(!src)require(m.time==2.f||m.valid());
            fixed(m.time,2,10000,0,20000);
            require(m.time==2.f||m.valid());
            unit(m.blade);
            fixed(m.velocity,2,64,0,65535);fixed(m.closing,2,64,0,65535);
            vector(m.point);axis(m.normal);vector(m.relative);
        }
        void seat(Fighter& f,int& sounds,int& lastHitBy){
            auto& g=f.gear;
            auto& t=f.trauma;
            auto& p=f.posture;
            auto& e=f.evade;
            index(sounds,0,StepDust|Clash|Hit|Roar|Gasp|Whoosh);
            index(lastHitBy,-1,Seats-1);
            index(f.slot,0,Seats-1);index(f.rank,0,5);
            choice(f.school,School::Slinger);index(f.weapon,0,1);
            choice(f.throwing,Throw::Stone);choice(f.cut,BladeLine::Last);
            index(f.held,0,Heavy);
            require(f.held==0||f.held==Light||f.held==Heavy);
            index(f.move,Slash,Net);
            for(int* z:{&f.target,&f.guardZone,&f.lastZone,&f.bleedingZone})index(*z,Chest,Head);
            index(f.lastSide,-1,1);
            flags(f.block,f.severed,f.headLost,f.legLost,f.bothLegsLost,
                  f.ankle,f.rightFoot,f.grounded,f.mounted,f.finisher,f.bleedRight,
                  f.edgeDriven,f.edgeClosed,e.roll,p.lead,p.landed,p.pose.right,
                  g.weaponBroken,g.shieldBroken,f.saddleAim.high,f.rightArmLost,f.rightLegFirst,
                  f.leftGrip,f.passing);
            vector(f.p);axis(f.face);axis(f.stride);axis(f.dashDir);axis(f.push);
            fixed(f.speed,2,256,0,65535);
            fixed(f.step,4,256,0,0xffffff00u);
            for(float* v:{&f.hp,&f.maxHp,&f.guard,&f.breath,&f.warmth})fixed(*v,2,64,0,65535);
            require(f.maxHp>0&&f.hp<=f.maxHp&&f.guard<=100&&f.breath<=100&&f.warmth<=100);
            unit(f.skill);unit(f.armor);
            fixed(f.power,2,256,0,65535);
            fixed(f.force,1,125,0,250);
            // A grip transfer owns the wind-up clock until both hands part.
            // 0..127 precedes the catch, 128..255 follows it.
            if(f.passing){
                unit(f.passPhase);
                f.passFromLeft=f.leftGrip!=(f.passPhase>=Fighter::Catch);
                require(f.weapon&&f.school==School::Open&&!f.block&&!f.severed&&!f.rightArmLost);
            }else unit(f.chamber);
            require(!f.leftGrip||(f.weapon&&f.school==School::Open&&!f.block));
            unit(f.charging);unit(f.armPain);unit(f.fall);
            // The saddle offset is unused during a foot thrust. Share the
            // existing byte so old clients retain the packet size and hit zone.
            if(!f.mounted&&f.cut==BladeLine::Point&&(f.held||f.move==Thrust))
                fixed(f.pointPitch,1,112,127,254);
            else fixed(f.saddleAim.lateral,1,20,127,254);
            id(f.swingSerial);
            for(float* v:{&f.wind,&f.swing,&f.maceHeld,&f.parry,&f.recoil,&f.shieldDelay,
                          &f.cool,&f.flash,&f.hitAge,&f.dodge,&e.duration,&e.elapsed,
                          &f.knock,&f.stun,&f.broken,&f.slow,&f.hop,&f.winded,&f.locked})
                timer(*v);
            require((f.swing<=.38f||f.wind>0)&&e.elapsed<=e.duration);
            longTime(f.root);age(f.collapse);
            vector(e.velocity);
            choice(p.phase,CombatStep::Phase::Recover);
            timer(p.height);
            for(float* v:{&p.raw,&p.duck,&p.pose.duck,&p.pose.slide,&p.pose.jump,
                          &p.pose.land,&p.pose.cower})unit(*v);

            choice(f.issuedPrimary,WeaponRemnant::Kind::Trident);
            choice(f.issuedBoard,School::Slinger);
            id(g.bout);g.owner=number(g.owner,1);require(g.owner<=Seats);
            id(g.weaponId);id(g.shieldId);
            unit(g.shieldWear);unit(g.weaponWear);
            choice(t.ending,Condition::Delayed);choice(t.kind,InjuryKind::Internal);
            index(t.orientation,0,4);
            t.evidence=number(t.evidence,1);require(t.evidence<=31);
            index(t.sequence,0,65535,2);index(f.launch,0,65535,2);
            for(float* v:{&t.strain,&t.grip,&t.limp,&t.dizzy,&t.fatigue,&t.shock,&t.low})unit(*v);
            fixed(t.kick,1,125,0,250);
            age(t.fallTime);timer(t.contact);timer(t.settle);timer(t.rise);
            require(t.contact==0||t.rise>0);
            vector(t.impulse);vector(t.arrival);
            fixed(f.bleed,2,100,0,65535);fixed(f.lung,2,100,0,65535);
            for(float* v:{&f.injury[Chest],&f.injury[Arm],&f.injury[Leg],&f.injury[Head],
                          &f.rightArmInjury,&f.remainingLegInjury})fixed(*v,2,128,0,65535);
            latest(f);
            // Append, preserving every prior offset. A nearly broken plate
            // must never round up to broken on the remote presentation.
            for(auto& wear:f.armorDamage)wear=static_cast<unsigned char>(number(wear,1));
            V exit=(f.passing||f.riposte)?f.returnRay:V{};
            axis(exit);
            if(src){
                const float length=exit.len();
                require(length==0||(length>.99f&&length<1.01f));
                f.returnRay=exit;
                f.riposte=!f.passing&&length>0;
            }
        }
    };

public:
    static int encode(unsigned char* dst,int capacity,const Fighter* fighters,const Climate& climate,
                      float seconds,unsigned mask,const int* sounds,const int* lastHitBy){
        if(!dst||!fighters||!sounds||!lastHitBy||capacity<=0||!mask||(mask&~SeatsMask))return 0;
        const int size=length(mask);
        if(size>capacity)return 0;
        Wire w{nullptr,dst,size};
        Climate sky=climate;
        w.header(mask,sky,seconds);
        for(int i=0;w.ok&&i<Seats;++i)if(mask&(1u<<i)){
            Fighter f=fighters[i];
            int cue=sounds[i],source=lastHitBy[i];
            w.seat(f,cue,source);
        }
        return w.ok&&w.used==size?size:0;
    }
    static bool decode(const unsigned char* src,int size,Fighter* fighters,Climate& climate,
                       float& seconds,unsigned expectedMask,int* sounds,int* lastHitBy){
        if(!src||!fighters||!sounds||!lastHitBy||size<=0||size>Capacity||
           !expectedMask||(expectedMask&~SeatsMask)||size!=length(expectedMask))return false;
        Wire w{src,nullptr,size};
        Climate sky{};
        float elapsed=0;
        w.header(expectedMask,sky,elapsed);
        if(!w.ok)return false;
        Fighter next[Seats]{};
        int cues[Seats]{},sources[Seats]{};
        for(int i=0;i<Seats;++i){
            sources[i]=-1;
            if(expectedMask&(1u<<i))w.seat(next[i],cues[i],sources[i]);
            if(!w.ok)return false;
        }
        if(w.used!=size)return false;
        for(int i=0;i<Seats;++i){
            fighters[i]=next[i];sounds[i]=cues[i];lastHitBy[i]=sources[i];
        }
        climate=sky;seconds=elapsed;
        return true;
    }
};
} // namespace Sand::Custom
