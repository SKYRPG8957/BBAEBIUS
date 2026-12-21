#pragma once
#include "Duel.h"
#include <cmath>

namespace Sand {
// Resolve the original contact once, even when the combat clock runs several
// substeps or the player changes focus before the audio callback. Metres, s.
struct ImpactRoute {
    static constexpr int Bodies=10,Capacity=Bodies*Fighter::TouchCount+2;
    enum class Surface { Auto, Air, Wood, Metal, Armor, Flesh };
    static int owner(const Game& g,const Fighter& f){
        if(&f==&g.a)return 0;
        return f.slot>=0&&f.slot<Bodies-1?1+f.slot:-1;
    }
    struct Panel {
        Surface surface=Surface::Auto;
        unsigned bout=0,serial=0;
        float rim=0,ring=0,crack=0,scrape=0,recoil=0;
        bool shieldBroke=false,weaponBroke=false;
        V point{},normal{};
        bool fitted=false;
    };
    struct Panels {
        Panel items[Bodies][Fighter::TouchCount]{};
        // The gear controller owns material and breakage. Store no pointers
        // to inventory or actors. A fresh burst must name the same victim.
        template<class Result>
        bool set(const Game& g,const Fighter& victim,Surface surface,const Result& r,unsigned serial=0){
            if(!serial)serial=victim.touchSerial;
            const int id=owner(g,victim);
            if(!r.accepted||!serial||id<0||victim.touch(serial).serial!=serial)return false;
            items[id][serial%Fighter::TouchCount]={surface,g.boutId,serial,
                cap(r.rim),cap(r.ring),cap(r.crack),cap(r.scrape),cap(r.recoil),
                r.shieldBroke,r.weaponBroke};
            return true;
        }
        // Refine only presentation. The nine gameplay bands still own reach,
        // damage, shield wear and the continuous collision time.
        bool fit(const Game& g,const Fighter& victim,unsigned serial,V point,V normal,bool metal){
            const int id=owner(g,victim);
            if(id<0||!serial||!valid(point)||!valid(normal)||normal.len()<.9f)return false;
            auto& p=items[id][serial%Fighter::TouchCount];
            const auto& t=victim.touch(serial);
            if(p.fitted||p.bout!=g.boutId||p.serial!=serial||t.serial!=serial||
               !t.guarded||!t.measured.valid()||!t.measured.shield||
               !valid(t.measured.point)||(point-t.measured.point).len()>.26f)return false;
            p.fitted=true;p.point=point;p.normal=normal.unit();
            p.surface=metal?Surface::Metal:Surface::Wood;
            return true;
        }
        Panel get(int id,unsigned round,unsigned serial)const{
            if(id<0||id>=Bodies||!serial)return {};
            const auto& p=items[id][serial%Fighter::TouchCount];
            return p.serial==serial&&p.bout==round?p:Panel{};
        }
    };
    struct Pulse {
        Surface surface=Surface::Auto;
        Panel gear{};
        int body=0,action=Slash,zone=Chest;
        unsigned serial=0;
        V point{},direction{},normal{},relative{};
        float force=0,slide=0;
        bool guarded=false,parry=false,heavy=false,detached=false;
        bool breaks()const{return gear.shieldBroke||gear.weaponBroke;}
    };
    struct Batch {
        Pulse events[Capacity]{};
        int size=0;
        bool hit=false,block=false;
        void add(Pulse p){
            if(size==Capacity)return;
            events[size++]=p;
            if(p.surface!=Surface::Air){
                block|=p.guarded;hit|=!p.guarded;
            }
        }
    };
    static Surface surface(const Fighter& victim,const Fighter::Touch& t,const Panel& p){
        if(t.straw)return Surface::Wood;
        if(t.guarded){
            if(p.fitted)return p.surface;
            if(p.surface==Surface::Metal||p.rim>.67f)return Surface::Metal;
            return Surface::Wood;
        }
        if(t.measured.cover==Contact::Cover::Plate&&t.protection>=1.f&&!t.depth)return Surface::Armor;
        if(t.measured.cover==Contact::Cover::Skin)return Surface::Flesh;
        if(p.surface==Surface::Flesh||p.surface==Surface::Armor)return p.surface;
        // A breastplate does not wrap bare forearms or shins. Prefer the
        // equipment controller's explicit material whenever one is available.
        const bool helmet=t.zone==Head&&!victim.bareHead&&(victim.fittings.coat==3||victim.school==School::Murmillo||
            victim.school==School::Secutor||victim.school==School::Hoplomachus);
        return helmet||(t.zone==Chest&&t.protection>=.075f)?Surface::Armor:Surface::Flesh;
    }
    static bool valid(V v){return std::isfinite(dot(v,v));}
    static Pulse describe(int body,const Fighter& victim,const Fighter::Touch& t,Panel panel,float speed){
        const Contact& c=t.measured;
        const bool measured=c.valid()&&valid(c.point)&&valid(c.relative)&&std::isfinite(c.closing);
        Pulse p;
        p.body=body;p.gear=panel;p.serial=t.serial;
        p.surface=surface(victim,t,panel);
        p.guarded=t.guarded;p.parry=t.parried;p.detached=t.detached;
        p.zone=t.zone;p.action=t.action;
        const float altitude=t.zone==Head?1.66f:t.zone==Leg?(t.foot?.09f:.56f):1.24f;
        const float offset=(t.zone==Arm?.30f:t.zone==Leg?.14f:0)*(t.right?1.f:-1.f);
        p.point=measured?c.point:victim.p+Up*altitude+victim.face.right()*offset;
        if(!measured&&t.guarded)p.point=victim.p+Up*1.20f+victim.face*.39f-victim.face.right()*.24f;
        if(measured&&t.guarded&&c.shield&&valid(c.normal)){
            if(panel.fitted)p.point=panel.point;
            p.normal=panel.fitted?panel.normal:c.normal;
            p.relative=c.relative;
        }
        const V approach=measured?c.relative:t.incoming;
        p.direction=valid(approach)&&approach.len()>.01f?approach.unit():victim.face*(-1);
        const float total=measured?fmaxf(c.velocity,c.relative.len()):fmaxf(0,speed);
        const float closing=measured?cap(c.closing,0,total):total;
        const float scrape=measured?cap(1-closing/fmaxf(.1f,total)):0;
        p.slide=fmaxf(scrape,panel.scrape);
        p.force=cap(.10f+.40f*cap(closing/12.f)+.12f*cap(total/16.f)+
            .25f*t.load+.13f*fmaxf(t.depth,panel.recoil)+.09f*float(t.finalBlow));
        p.heavy=t.action==Smash||t.action==Swing||t.action==Bash||t.action==Trip||
            t.detached||t.finalBlow||p.force>.82f;
        return p;
    }
    unsigned bout=0,seen[Bodies]{},swing[Bodies]{};
    bool live=false;
    float stamp=-1;
    int legacy=0;
    void reset(){*this={};}
    Batch read(const Game& g,const Panels& panels){
        Batch batch;
        const bool cut=!live||g.boutId!=bout||g.time<stamp;
        if(cut){reset();bout=g.boutId;live=true;}
        if(g.time!=stamp)legacy=0;
        stamp=g.time;
        const int stale=legacy;
        legacy=g.contacts;
        auto scan=[&](const Fighter& victim){
            const int id=owner(g,victim),bit=g.voiceBit(victim);
            if(id<0)return;
            const int actor=bit==2?1:0;
            const auto last=victim.touchSerial;
            if(cut&&last&&g.roundTime>.25f)seen[id]=last-unsigned((g.contacts&bit)!=0);
            if(last<seen[id])seen[id]=0;
            const unsigned fresh=last-seen[id];
            const unsigned n=fresh<Fighter::TouchCount?fresh:Fighter::TouchCount;
            for(unsigned i=n;i>0;--i){
                const auto serial=last-i+1;
                const auto& t=victim.touch(serial);
                if(t.serial!=serial||!valid(victim.p))continue;
                const auto panel=panels.get(id,bout,serial);
                batch.add(describe(id,victim,t,panel,bit&&(g.contacts&bit)?g.strikeSpeed[actor]:0));
            }
            seen[id]=last;
            if(!last&&(g.contacts&bit)&&!(stale&bit)){
                // Older deterministic fixtures only expose the bit masks.
                Fighter::Touch t;
                t.action=(actor?g.a:g.b).move;t.zone=victim.lastZone;
                t.guarded=(g.blocks&bit)!=0;t.parried=(g.deflections&bit)!=0;
                t.protection=victim.armor;t.load=t.depth=cap(g.impact);
                batch.add(describe(id,victim,t,{},g.strikeSpeed[actor]));
            }
        };
        scan(g.a);scan(g.b);
        if(g.card.teams())for(const auto& lane:g.lanes){scan(lane.ally);scan(lane.rival);}
        for(int i=0;i<2;++i){
            const auto& f=i?g.b:g.a;
            const int id=owner(g,f);
            if(!(g.swishes&(1<<i))||id<0||!valid(f.p))continue;
            if(f.swingSerial&&swing[id]==f.swingSerial)continue;
            swing[id]=f.swingSerial;
            // A swing already accompanied by contact gets no extra whoosh.
            // A measured swing earlier than contact has only the air layer.
            if(g.contacts&(2>>i))continue;
            Pulse p;
            p.surface=Surface::Air;p.body=id;p.serial=f.swingSerial;p.action=f.move;
            p.force=cap(f.force);p.direction=f.face;
            p.point=f.p+f.face*.65f+Up*1.25f;
            p.heavy=f.move==Smash||f.move==Swing||f.move==Bash;
            batch.add(p);
        }
        return batch;
    }
};
} // namespace Sand
