#pragma once
#include "ArenaMix.h"
#include "ImpactRoute.h"

namespace Sand {
// One per ArenaMix. Schedules real takes directly on its existing channel
// strip, before the effects fader, chamber and limiter. No parallel PCM bus.
struct ImpactAcoustics {
    using Surface=ImpactRoute::Surface;
    using Pulse=ImpactRoute::Pulse;
    using Batch=ImpactRoute::Batch;
    static constexpr int Hz=CloseFoley::Rate,Reserve=4,MaxImpulses=6;
    static constexpr int ContactVoice=-3; // breathing uses 0/1; -2 is its release
    ImpactRoute route;
    ImpactRoute::Panels panels;
    unsigned variants[6]{};
    int lately[2]{-1,-1};
    struct Stats {int submitted=0,layers=0,dropped=0,split=0;} stats;
    struct Layer {
        int take=0,start=0,stop=0; // start in source ms, stop in output ms
        float amp=0,pitch=1,filter=1,delay=0;
    };
    struct Plan {
        Layer layers[7]{};
        int count=0;
        float pan=0,gain=0,delay=0;
        void add(int id,int start,int stop,float amplitude,float speed,float cutoff,float ms=0){
            if(count<7&&amplitude>.001f)layers[count++]={id,start,stop,amplitude,speed,cutoff,ms*.001f};
        }
    };
    // Heavier blows draw from the heavier end of a family, and neither of the
    // two takes heard last can return. Repeats are what made fights sound canned.
    int forged(CloseFoley::Family f,float force,unsigned n){
        const int reach=f.count>4?3:2;
        const int low=int(cap(force)*float(f.count-reach)+.5f);
        int id=f.first+low+int(n*5%unsigned(reach));
        for(int i=0;i<f.count&&(id==lately[0]||id==lately[1]);++i)
            id=f.first+(id-f.first+1)%f.count;
        lately[1]=lately[0];lately[0]=id;
        return id;
    }
    static int freeChannels(const ArenaMix& m){
        int n=0;for(const auto& v:m.voices)n+=v.id<0;return n;
    }
    static void silence(ArenaMix& m){
        // Fade already audible material on a scene cut. Never truncate a
        // performance, a footstep or the existing arena reflection buffer.
        for(auto& v:m.voices)if(v.id>=0&&v.mouth==ContactVoice){
            if(v.delay)v.id=-1;
            else v.mouth=-2;
        }
    }
    Plan plan(const Pulse& p,V ear,V right,bool speech,float trim){
        Plan a;
        const V rel=p.point-ear;
        const float distance=rel.len();
        if(!std::isfinite(distance)||distance>66)return a;
        a.pan=.84f*cap(dot(rel.unit(),right),-1,1);
        a.delay=distance/343.f;
        a.gain=trim*(speech?.73f:1.f)*(.60f+.52f*p.force)/(1+.21f*fmaxf(0,distance-1.8f));
        // Give the close attack its own short transient; speech and distant
        // team impacts keep their existing headroom and positioning.
        if(p.surface!=Surface::Air){
            const float body=p.surface==Surface::Flesh?.26f:.16f;
            a.gain*=1+body*(speech?.52f:1.f)*cap((8-distance)/4)*(1-.48f*p.slide);
        }
        const unsigned n=variants[unsigned(p.surface)]++;
        constexpr float tune[]={1.f,.918f,1.072f,.967f,1.12f,.87f,1.039f};
        const float pitch=tune[n%7]*(1.06f-.11f*p.force);
        const int cloth=12+int(n%4),metal=21+int(n%3);
        constexpr int folds[]={37,49,43,30};
        const float high=(speech?.58f:1.f)*(1-.47f*cap(distance/14));
        const float drag=p.slide;
        const float low=p.heavy?.70f:.91f;
        const float fracture=p.gear.crack;
        switch(p.surface){
        case Surface::Air:
            // The fast, softer air portion. 16/17 contain a metallic scrape.
            a.add(forged(p.heavy?CloseFoley::Heavy:CloseFoley::Light,p.force,n),0,520,p.heavy?.62f:.46f,
                  pitch*(p.action==Thrust?1.18f:1.f),.80f*high);
            a.add(cloth,folds[cloth-12],148,.067f,.83f*pitch,.29f,13);
            break;
        case Surface::Wood:{
            // Take 31 opens at 8 ms. Keep its leading hit under the board
            // knock, with the low flex following the bite of the edge.
            const bool both=p.gear.shieldBroke&&p.gear.weaponBroke;
            const float mass=p.heavy?.77f:.91f;
            a.add(forged(CloseFoley::Board,p.force*(p.heavy?1.f:.6f),n),0,520,.92f+.14f*fracture,.5f+.5f*pitch,.90f*high);
            a.add(31,7,126,.30f,pitch*mass,.34f,1);
            a.add(25,113,p.heavy?162:135,p.heavy?.48f:.31f,pitch*mass,.24f,3);
            // A double break needs all four remaining layers. Keep the
            // splinter and the snapped blade ahead of ornamental tails.
            if(both)break;
            if(p.parry)a.add(metal,0,155,.36f,pitch,.80f*high,4);
            else a.add(metal,0,123,.20f*p.gear.ring+.11f*p.gear.rim,pitch*.94f,.51f*high,4);
            a.add(cloth,folds[cloth-12],118,.085f+.16f*fracture,pitch,.44f,16);
            if(!p.breaks()&&drag>.10f)
                a.add(20,66,136,.38f*drag,pitch*.71f,.63f*high,7);
            break;
        }
        case Surface::Metal:{
            // The recorded dings start within 1 ms. The brighter second
            // take rings longer, so level it against the others. Return a
            // short rattle on the rebound, not a second full strike.
            const float level=metal==22?.86f:1.f;
            const float tone=p.parry?1.09f:p.heavy?.81f:.96f;
            const float ring=cap(.66f*p.gear.ring+.22f*p.force+.12f*p.parry);
            a.add(forged(CloseFoley::Steel,p.force*(p.heavy?1.f:.65f),n),0,430,.68f+.14f*ring,.5f+.5f*pitch*tone,.94f*high);
            a.add(metal,0,150,level*(.16f+.06f*ring),pitch*tone,.70f*high,2);
            a.add(25,113,p.heavy?164:134,p.heavy?.42f:.28f,pitch*(p.heavy?.77f:.92f),.25f,3);
            if(!p.breaks()){
                const float release=p.parry?22.f:p.heavy?42.f:32.f;
                a.add(26,30,99,(.09f+.20f*ring)*(1-.68f*drag),pitch*.89f,.76f*high,release);
                if(drag>.10f)a.add(20,66,141,.39f*drag,pitch*.88f,.78f*high,5);
                // Start past the other take's attack so sympathetic steel
                // rings without suggesting another damage event.
                if(ring>.35f||p.parry)
                    a.add(21+int((n+1)%3),17,137,(.07f+.16f*ring)*(1-.6f*drag),
                          pitch*(p.parry?.98f:.78f),.68f*high,release+2);
            }
            break;
        }
        case Surface::Armor:
            // A short plate chatter, distinct from a freely ringing shield.
            a.add(forged(CloseFoley::Plate,p.force*(p.heavy?1.f:.6f),n),0,540,.95f,.5f+.5f*pitch,.92f*high);
            a.add(26,30,98,.24f,pitch*.72f,.73f*high,1.5f);
            a.add(25,110,169,p.heavy?.47f:.31f,low*pitch,.25f,3);
            a.add(metal,0,102,.20f,pitch*.62f,.73f*high,6);
            a.add(27,97,305,.25f+.10f*drag,pitch*.87f,.73f*high,27);
            break;
        case Surface::Flesh:{
            // Give the edge cloth and yielding tissue, never a metal click.
            const bool limb=p.zone==Arm||p.zone==Leg;
            const bool point=p.action==Thrust;
            const bool blunt=p.action==Smash||p.action==Swing||p.action==Bash||p.action==Trip;
            const float weight=limb?.94f:p.zone==Head?1.08f:1.f;
            if(blunt){
                a.add(forged(CloseFoley::Maul,p.force,n),0,560,(p.heavy?1.04f:.86f)*weight,.55f+.45f*pitch,.90f*high);
                a.add(31,10,126,.26f,pitch*.72f,.48f);
                a.add(25,114,p.heavy?196:155,(p.heavy?.74f:.48f)*weight,pitch*low,.31f,3);
                a.add(cloth,folds[cloth-12],171,.26f,pitch*.79f,.51f,14);
            }else if(point){
                a.add(forged(CloseFoley::Cut,.25f*p.force,n),0,340,.80f*weight,1.08f*(.5f+.5f*pitch),.92f*high);
                a.add(13,49,115,.26f,pitch*1.12f,.64f);
                a.add(25,114,134,.46f*weight,pitch*1.12f,.39f,4);
                a.add(20,62,153,.29f,pitch*.86f,.57f*high,22);
            }else{
                // Alternate a tight rip with a dragging pass. The two long
                // recordings have a second edge at 150 and 193 ms.
                constexpr int takes[]={19,18,16,20,17};
                constexpr int at[]={57,42,146,63,194};
                const unsigned id=n%5;
                a.add(forged(CloseFoley::Cut,p.force*(p.heavy?1.f:.7f),n),0,430,(p.heavy?1.02f:.86f)*weight,.5f+.5f*pitch,.94f*high);
                a.add(cloth,folds[cloth-12],138,p.heavy?.30f:.24f,pitch*.90f,.51f);
                a.add(25,114,p.heavy?170:138,(p.heavy?.52f:.34f)*weight,pitch*.96f,.32f,3);
                a.add(takes[id],at[id],190,.20f+.12f*drag,pitch*(limb?1.03f:.83f),
                    .66f*high,id%2?2.f:9.f);
                if(p.heavy)a.add(6,1,85,.23f,pitch*.87f,.42f,1);
            }
            if(p.detached)a.add(15,29,203,.24f,.70f*pitch,.48f,23);
            break;
        }
        default:return a;
        }
        if(p.gear.shieldBroke&&p.surface==Surface::Wood){
            a.add(6,1,105,.49f,pitch*.80f,.63f,34);
            a.add(13,47,228,.39f,pitch*.63f,.49f,95);
        }
        if(p.gear.weaponBroke||(p.gear.shieldBroke&&p.surface!=Surface::Wood)){
            a.add(21+int((n+1)%3),0,211,.46f,pitch*1.17f,.77f*high,41);
            a.add(27,94,298,.29f,pitch*.81f,.67f*high,115);
        }
        return a;
    }
    void issue(ArenaMix& m,const Plan& a,int index,int& budget){
        const auto& layer=a.layers[index];
        const auto& source=m.takes[layer.take];
        const int start=layer.start*(Hz/1000);
        if(start>=source.frames-2||layer.amp*a.gain<.002f)return;
        if(!budget){++stats.dropped;return;}
        const float side=fabsf(a.pan);
        // Split the leading transients between the two ears. Keep the far
        // ear audible but shade its top end, with at most 0.49 ms of delay.
        const bool split=index<2&&side>.08f&&budget>=2;
        const int lag=split?int(Hz*.00058f*side+.5f):0;
        int ears=split?2:1;
        for(auto& v:m.voices){
            if(v.id>=0)continue;
            const bool left=!split||ears==2,right=!split||ears==1;
            const bool farEar=split&&(a.pan>0?left:right);
            const float l=left?sqrtf(1-a.pan):0.f,r=right?sqrtf(1+a.pan):0.f;
            const float gain=a.gain*layer.amp;
            const int delay=int(Hz*(a.delay+layer.delay)+.5f)+(farEar?lag:0);
            v={layer.take,float(start),layer.pitch,gain*l,gain*r,
                layer.filter*(farEar?1-.44f*side:1),0,delay,0,ContactVoice,1,layer.stop*(Hz/1000)};
            --budget;++m.issued;
            if(!--ears)break;
        }
        ++stats.layers;
        stats.split+=split;
    }
    void post(ArenaMix& m,const Batch& batch,V ear,V right,bool speech){
        if(!m.ready||!batch.size)return;
        Plan selected[MaxImpulses]{};
        int count=0;
        // Player and current opponent are visited before team lanes. Give
        // every selected contact its onset before spending channels on tails.
        const float trim=1.f/sqrtf(1+.44f*float(batch.size>MaxImpulses?MaxImpulses-1:batch.size-1));
        for(int i=0;i<batch.size&&count<MaxImpulses;++i){
            auto a=plan(batch.events[i],ear,right,speech,trim);
            if(a.count)selected[count++]=a;
        }
        stats.submitted=count;
        int budget=freeChannels(m)-Reserve;
        if(budget<0)budget=0;
        for(int n=0;n<7;++n)for(int i=0;i<count;++i)
            if(n<selected[i].count)issue(m,selected[i],n,budget);
    }
    // Rare event frames only. Mask the consumed families on a private
    // snapshot, leaving the original Game and its voice/caption consumers
    // intact. In particular do not attach the old +64 ms pant to every hit.
    static void residual(ArenaMix& m,const Game& game,const Batch& batch,bool transition){
        Game g=game;
        if(batch.hit||(g.contacts&~g.blocks))g.sounds&=~(Hit|Gasp);
        if(batch.block||(g.contacts&g.blocks))g.sounds&=~Clash;
        if(g.swishes)g.sounds&=~Whoosh;
        g.contacts=g.swishes=g.blocks=g.deflections=0;
        m.trigger(g,false,false,transition);
    }
    void trigger(ArenaMix& m,const Game& g,bool title,bool paused,bool transition,bool speech=false){
        stats={};
        if(paused)return;
        if(title||g.entry.holding()||!m.ready){
            if(route.live){silence(m);route.reset();panels={};}
            m.trigger(g,title,false,transition);
            return;
        }
        if(route.live&&route.bout!=g.boutId)silence(m);
        const auto batch=route.read(g,panels);
        if(!batch.size&&!g.swishes&&!g.contacts){
            m.trigger(g,false,false,transition);
            return;
        }
        residual(m,g,batch,transition);
        const auto head=g.a.p+Up*(g.a.mounted?2.65f:1.56f);
        const auto listener=m.field.live&&m.field.bout==g.boutId?m.field.lastEar:head;
        post(m,batch,listener,g.forward().right(),speech);
    }
};
} // namespace Sand
