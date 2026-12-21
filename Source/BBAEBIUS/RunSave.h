#pragma once
#include "RunFields.h"
#include <cstring>
#include <memory>
#include <type_traits>
#include <vector>

namespace Sand {
// A bounded, pointer-free snapshot. A record never supplies a file name,
// asset path, allocator size, function pointer or engine object. Two on-disk
// generations are used by the platform adapter. Decode is transactional.
struct RunSave {
    using Bytes=std::vector<std::uint8_t>;
    using Visit=Shop::Visit;
    static constexpr unsigned Version=4,MaxBytes=256*1024;
    struct Info {
        std::uint64_t sequence=0;
        Series series=Series::Story;
        int level=0,gold=0;
        bool room=false;
        StoryDifficulty difficulty=StoryDifficulty::Normal;
    };

    template<bool Reading> struct Archive {
        Bytes* out=nullptr;
        const std::uint8_t* in=nullptr;
        std::size_t left=0;
        bool ok=true;

        // Fixed-width, little-endian scalars. Range check before enum conversion.
        static constexpr StoryDifficulty last(StoryDifficulty){return StoryDifficulty::Hard;}
        static constexpr Series last(Series){return Series::Infinite;}
        static constexpr School last(School){return School::Slinger;}
        static constexpr Venue last(Venue){return Venue::Bridge;}
        static constexpr Throw last(Throw){return Throw::Stone;}
        static constexpr BladeLine last(BladeLine){return BladeLine::Last;}
        static constexpr ReadOpponent::Tactic last(ReadOpponent::Tactic){return ReadOpponent::Tactic::Feint;}
        static constexpr ReadOpponent::Defense last(ReadOpponent::Defense){return ReadOpponent::Defense::Dodge;}
        static constexpr HeadImpactClock::Phase last(HeadImpactClock::Phase){return HeadImpactClock::Phase::Closed;}
        static constexpr ActionTravel::Phase last(ActionTravel::Phase){return ActionTravel::Phase::Recover;}
        static constexpr DuelNerve::Temper last(DuelNerve::Temper){return DuelNerve::Temper::Patient;}
        static constexpr DuelNerve::Move last(DuelNerve::Move){return DuelNerve::Move::Riposte;}
        static constexpr Condition last(Condition){return Condition::Delayed;}
        static constexpr InjuryKind last(InjuryKind){return InjuryKind::Internal;}
        static constexpr WeaponRemnant::Kind last(WeaponRemnant::Kind){return WeaponRemnant::Kind::Trident;}
        static constexpr Game::Bill last(Game::Bill){return Game::Bill::Champion;}
        static constexpr Visit::Stage last(Visit::Stage){return Visit::SitUp;}

        template<class U> void bits(U& value){
            static_assert(std::is_unsigned_v<U>);
            if constexpr(Reading){
                if(left<sizeof(U)){ok=false;return;}
                value=0;
                for(unsigned i=0;i<sizeof(U);++i)value|=U(*in++)<<(8*i);
                left-=sizeof(U);
            }else{
                for(unsigned i=0;i<sizeof(U);++i)out->push_back(std::uint8_t(value>>(8*i)));
            }
        }
        template<class T,std::size_t N> void field(std::array<T,N>& a){for(auto& v:a)field(v);}
        template<class T> void field(T& v){
            if(!ok)return;
            if constexpr(std::is_array_v<T>){
                for(auto& x:v)field(x);
            }else if constexpr(std::is_enum_v<T>||std::is_same_v<T,bool>){
                std::uint8_t n=0;
                if constexpr(!Reading)n=static_cast<std::uint8_t>(v);
                bits(n);
                if constexpr(std::is_same_v<T,bool>){if(n>1)ok=false;}
                else if(n>static_cast<unsigned>(last(T{})))ok=false;
                if(ok&&Reading)v=static_cast<T>(n);
            }else if constexpr(std::is_arithmetic_v<T>){
                static_assert(sizeof(T)==1||sizeof(T)==4||sizeof(T)==8);
                using U=std::conditional_t<sizeof(T)==1,std::uint8_t,
                    std::conditional_t<sizeof(T)==4,std::uint32_t,std::uint64_t>>;
                U n=0;
                if constexpr(!Reading)std::memcpy(&n,&v,sizeof(n));
                bits(n);
                if constexpr(Reading)std::memcpy(&v,&n,sizeof(v));
                if constexpr(std::is_floating_point_v<T>)if(!std::isfinite(v)||std::abs(v)>1.e14)ok=false;
            }else RunFields::fields(*this,v);
        }
        template<class... T> void operator()(T&... v){(field(v),...);}
    };
    static bool safeFighter(const Fighter& f){
        if(f.slot<0||f.slot>9||f.rank<0||f.rank>5||f.p.len()>512||f.hp<0||f.maxHp<1||f.hp>f.maxHp+.1f||
           !RunFields::sane(f.gear)||f.fittings.hand<0||f.fittings.hand>3||
           f.fittings.coat<0||f.fittings.coat>3||f.fittings.board<0||f.fittings.board>3||
           f.fittings.helm<0||f.fittings.helm>3||f.weapon<0||f.weapon>1||
           f.target<Chest||f.target>Head||f.lastZone<Chest||f.lastZone>Head||
           f.bleedingZone<Chest||f.bleedingZone>Head||f.guardZone<Chest||f.guardZone>Head||
           f.move<Slash||f.move>Net||f.face.len()>1.01f||f.swing<0||f.swing>10||f.wind<0||f.wind>10)return false;
        for(int id=0;id<CutPlane::Count;++id){
            const auto& cut=f.cuts[id];
            if(!cut.sane(id))return false;
            if(!cut.bone)continue;
            if(id==CutPlane::Waist){if(f.hp>0)return false;}
            else if(id<CutPlane::LeftLeg){if(!f.lostArm(id==CutPlane::RightArm))return false;}
            else if(!f.lostLeg(id==CutPlane::RightLeg)&&!(f.ankle&&f.rightFoot==(id==CutPlane::RightLeg)))return false;
        }
        for(const auto& hit:f.touches)
            if(hit.zone<Chest||hit.zone>Head||hit.action<Slash||hit.action>Net||
               hit.measured.zone<Chest||hit.measured.zone>Head||hit.measured.bone<(hit.measured.shield?-32:-1)||hit.measured.bone>128||
               hit.measured.along< -1||hit.measured.along>1||hit.measured.plane.len()>1.001f)return false;
        return true;
    }
    static bool valid(const Game& g,const Visit& v){
        if(!g.packed.sane()||!g.a.supplies.sane()||(g.phase==Fight&&g.packed.mask)||
           std::abs(g.a.pointPitch)>1.1f||std::abs(g.b.pointPitch)>1.1f||
           g.b.wheel< -1||g.b.wheel>1||(g.b.wheel&&(!g.b.turningCut()||g.b.mounted))||
           g.practice.counterAt<0||g.practice.retreat<0||g.practice.reenter<0||g.practice.wheelAt<0||
           g.practice.plantUntil<0||g.practice.plantUntil>g.roundTime+2.1f)return false;
        if(g.difficulty>StoryDifficulty::Hard||g.practice.links<0||g.practice.links>2||
           g.practice.linkUntil<0||g.practice.resetUntil<0)return false;
        if(!g.boutId||g.boutId>=0xfffffff0u||g.level<1||g.level>100000000||
           g.trainingPell||g.trainingRack||g.scriptedOpponent||g.a.hp<=0||!RunFields::sane(g)||
           (g.phase!=Fight&&g.phase!=Reward)||g.climate.sky<0||g.climate.sky>Climate::Winter||
           g.climate.forced< -1||g.climate.forced>Climate::Winter||g.card.stage<1||g.card.stage>10||
           g.card.rank<1||g.card.rank>5||g.card.prestige<0||g.time<0||g.wait<0||
           g.a.headLost||g.b.slot>4||!safeFighter(g.a)||!safeFighter(g.b))return false;
        for(auto& lane:g.lanes)if(!safeFighter(lane.ally)||!safeFighter(lane.rival))return false;
        Armorer purse;
        int upgrades[3]={};
        if(!purse.restore(g.purse.save(),g.boutId,upgrades)||purse.mace!=g.purse.mace||
           g.purse.selected<0||g.purse.selected>=Armorer::Count)return false;
        for(int upgrade:g.upgrades)if(upgrade<0||upgrade>Armorer::MaxTier*3)return false;
        if(g.phase==Fight)return g.b.hp>0;
        if(!BoutSupplies::valid(v.supply)||(v.supplies&&(!v.catalog||
           (v.stage!=Visit::Approach&&v.stage!=Visit::Inspect&&v.stage!=Visit::Withdraw)))||
           (v.sold&&v.stage==Visit::Inspect&&!v.catalog))return false;
        if(g.purse.paidBout!=g.boutId||v.bout!=g.boutId||v.sold!=(g.purse.boughtBout==v.bout)||
           v.departed||v.stage==Visit::Depart||v.position.x< -3.93f||v.position.x> -1.34f||
           v.position.y< -1.54f||v.position.y>2.12f||v.position.z!=0||v.elapsed<0||
           g.purse.quote(v.display,v.form)<0||!Armorer::item(v.display)||
           g.purse.quote(v.wanted,v.pendingForm)<0||!Armorer::item(v.wanted)||
           (v.rackId!=-1&&!Armorer::item(v.rackId)))return false;
        for(int id:Visit::slots)if(v.shown[id]>=Armorer::forms(id))return false;
        return !v.resting()||(v.canRest()&&v.atBed());
    }
    // Corruption detection. Save data is local and is never used by multiplayer.
    static std::uint32_t digest(const std::uint8_t* p,std::size_t n){
        std::uint32_t h=2166136261u;
        for(std::size_t i=0;i<n;++i)h=(h^p[i])*16777619u;
        return h;
    }
    // Preserve the entire v1/v2 prefix, including optional room fields.
    template<class IO> static void extras(IO& io,Game& g,Visit& v){
        auto& p=g.practice;
        io(g.a.pointPitch,g.b.pointPitch,g.b.wheel,p.raised,p.retreat,p.reenter,p.counterAt,
           p.wheelAt,p.plantUntil,p.counter,g.packed.mask,g.a.supplies.mask);
        if(g.phase==Reward)io(v.supplies,v.supply);
    }
    // The encounter extension follows every v3 byte. Saves made before
    // first contact or a committed swing remain readable by v3 clients.
    static bool hasGround(const Game& g){
        if(g.ground.count||g.a.swing||g.a.touchSerial||g.b.touchSerial)return true;
        for(const auto& s:g.ground.runoff)if(s.area>0)return true;
        return false;
    }
    template<class IO> static void floorState(IO& io,Game& g){
        auto& b=g.ground;
        io(b.count,b.entries,b.slips,b.die.seed);
        for(auto& s:b.stains)io(s.center,s.axis,s.area,s.water,s.age,s.grain);
        for(auto& s:b.feet)io(s.seen,s.seep,s.tail,s.inside,s.rest,s.skid,s.along);
        for(auto& s:b.runoff)io(s.center,s.axis,s.area,s.delay);
        io(g.footTurn.sight,g.footTurn.pull,g.footTurn.arc,g.footTurn.stroke);
    }
    static bool safeGround(const Game& g){
        const auto& b=g.ground;
        if(b.slips>b.entries||g.footTurn.arc<0||g.footTurn.arc>1.241f||
           std::abs(g.footTurn.pull)>.461f||g.footTurn.sight.len()>1.01f)return false;
        auto validPoint=[&](V p,V axis,float area){
            return p.len()<500&&axis.len()<1.02f&&area>=0&&area<=sq(BloodGround::MaxRadius)&&
                (!area||(axis.z==0&&(p.z==0||(p.z==DeckZ&&g.card.bridge()))));
        };
        for(const auto& s:b.stains)if(!validPoint(s.center,s.axis,s.area)||s.water<0||s.water>1||
            s.age<0||s.age>600||(s.area>0&&!b.count))return false;
        for(const auto& s:b.feet)if(s.seep<0||s.seep>1||s.tail<0||s.tail>3.26f||
            s.inside<0||s.inside>.25f||s.rest<0||s.rest>7.51f||s.skid<0||s.skid>.22f||
            s.along.len()>4.21f)return false;
        for(const auto& s:b.runoff)if(!validPoint(s.center,s.axis,s.area)||s.delay<0||s.delay>1)return false;
        return true;
    }
    static Bytes encode(Game& g,Visit& v,std::uint64_t serial){
        if(!serial||!valid(g,v)||!safeGround(g))return {};
        const std::uint8_t version=hasGround(g)?Version:3;
        Bytes out{'B','B','R','S',version};
        out.reserve(65536);
        Archive<false> writer{&out};
        writer(serial,g);
        if(g.phase==Reward)writer(v);
        // Append after the optional shop. The original fight and shop layouts
        // stay byte-for-byte readable, including in-progress 1.1.4 saves.
        auto& p=g.practice;
        writer(g.difficulty,p.links,p.contactSwing,p.linkUntil,p.resetUntil);
        extras(writer,g,v);
        if(version>=4)floorState(writer,g);
        if(!writer.ok||out.size()+4>MaxBytes)return {};
        auto hash=digest(out.data(),out.size());
        writer(hash);
        return out;
    }
    static bool decode(const std::uint8_t* data,std::size_t size,Game& game,Visit& visit,Info& info){
        if(!data||size<18||size>MaxBytes||std::memcmp(data,"BBRS",4)||(data[4]<1||data[4]>Version))return false;
        std::uint32_t expected=0;
        Archive<true> footer{nullptr,data+size-4,4};
        footer(expected);
        if(expected!=digest(data,size-4))return false;
        std::uint64_t serial=0;
        auto state=std::make_unique<Game>();
        auto& g=*state;
        Visit v;
        Archive<true> reader{nullptr,data+5,size-9};
        reader(serial,g);
        if(g.phase==Reward)reader(v);
        if(data[4]>=2){
            auto& p=g.practice;
            reader(g.difficulty,p.links,p.contactSwing,p.linkUntil,p.resetUntil);
        }
        if(data[4]>=3)extras(reader,g,v);
        g.ground.reset(g.boutId);
        if(data[4]>=4)floorState(reader,g);
        else{
            // Do not spill an old wound again when loading an older journal.
            g.ground.feet[0].seen=g.a.touchSerial;
            for(int i=0;i<9;++i)if(const auto* f=g.bySlot(i))g.ground.feet[1+i].seen=f->touchSerial;
        }
        if(!safeGround(g))return false;
        g.restoreStoryRules();
        if(!reader.ok||reader.left||!serial||!valid(g,v))return false;
        g.a.fittings.helmetTier=g.purse.tier(Armorer::Helmet);
        g.a.fittings.shieldTier=g.purse.tier(Armorer::Shield);
        // New input edges and world references belong to the receiving session.
        g.posts=game.posts;g.horsePairContact=game.horsePairContact;g.mountedContact=game.mountedContact;
        g.a.held=0;g.a.charging=g.a.chamber=0;g.a.block=false;g.a.parry=0;
        if(g.phase==Reward){
            v.cue=Visit::Quiet;v.hover=Shop::Market::NoHit;
            v.rackMask=0;
            for(int id:Visit::slots)if(g.purse.tier(id))v.rackMask|=1u<<id;
        }
        game=g;visit=v;info={serial,g.series,g.level,g.purse.gold,g.phase==Reward,g.difficulty};
        return true;
    }
};
} // namespace Sand
