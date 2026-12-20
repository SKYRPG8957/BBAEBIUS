#pragma once
#include "ImpactRoute.h"
#include "Performance.h"
#include "SteelContact.h"

namespace Sand {
// Presentation only. The committed attack can briefly resist the contact;
// the opponent, collision clock, input and world time continue uninterrupted.
struct ImpactCadence {
    struct Hold {
        unsigned serial=0;
        int clip=-1,take=-1;
        float age=0,at=0,phase=0,span=0,force=0;
        bool guard=false;
        static bool committed(const Fighter& f){
            return f.edgeClosed&&f.swing>0&&f.hp>0&&!f.mounted&&!f.headLost&&!f.prone()&&!f.evading();
        }
        template<class Pose>
        void begin(const Fighter& f,const Pose* pose,const ImpactRoute::Pulse& p,bool first){
            if(!pose||!committed(f)||f.swing<.16f||!f.swingSerial||
               pose->Cue.attack==AttackMotion::Line::None)return;
            serial=f.swingSerial;take=pose->Current;clip=pose->Cue.clip;
            age=0;at=pose->At;phase=pose->Cue.phase;guard=p.guarded;
            force=cap(p.force+.11f*p.guarded+.14f*p.breaks());
            const float hold=.009f+.019f*force+.005f*p.heavy+.004f*p.guarded;
            span=hold*(first?.62f:1.f);
        }
        template<class Pose>
        void follow(const Fighter& f,Pose* pose){
            if(!serial)return;
            if(!pose||!committed(f)||f.swingSerial!=serial||pose->Current!=take||pose->Cue.clip!=clip||
               pose->Cue.attack==AttackMotion::Line::None||age>=.15f||pose->At<at||pose->Cue.phase<phase){
                *this={};return;
            }
            if(age<=0)return;
            // Retain 12% of the motion through the squeeze. Pay the small
            // delay back on the same clip, smoothly and without rewinding it.
            const float t=cap((age-span)/(.15f-span));
            const float lag=.88f*fminf(age,span)*(1-t*t*(3-2*t));
            const float u=cap(1-lag/age);
            pose->At=at+(pose->At-at)*u;
            pose->Cue.phase=phase+(pose->Cue.phase-phase)*u;
            pose->Cue.kick=fmaxf(pose->Cue.kick,AttackMotion::rebound(age,force,guard));
        }
    };
    // The wrist has already advanced past the exact sweep time on the
    // contact frame. Stop the held edge at the measured point, then let
    // it glance off the nearest free side of the board. No second strike.
    struct Deflection {
        using Frame=GearStress::Frame;
        unsigned serial=0,weapon=0,shield=0;
        int slot=-1;
        float age=0,dt=0,force=0,bounce=0,slide=0,ring=0;
        V point{},normal{},tangent{},last{},start{},arm{};
        bool parry=false;
        static bool standing(const Fighter& f){
            return f.hp>0&&!f.headLost&&!f.mounted&&!f.prone()&&!f.evading()&&!f.trauma.falling();
        }
        bool active(const Game& g,const Fighter& a,const Fighter& b)const{
            return serial&&age<.29f&&a.swingSerial==serial&&a.edgeDriven&&a.edgeClosed&&
                (a.swing>0||(parry&&a.stun>0))&&g.b.slot==slot&&g.edgePair(a,b)&&
                a.gear.weaponId==weapon&&b.gear.shieldId==shield&&
                !a.gear.weaponBroken&&b.hasShield()&&standing(a)&&standing(b);
        }
        void begin(const Game& g,const Fighter& a,const Fighter& b,const ImpactRoute::Pulse& p,
                   const Contact& c,float seconds){
            *this={};
            if(!p.guarded||!c.valid()||!c.shield||!(c.closing>0)||p.breaks()||!ImpactRoute::valid(c.point)||
               !ImpactRoute::valid(c.relative)||!ImpactRoute::valid(c.normal)||c.normal.len()<.5f)return;
            serial=a.swingSerial;slot=g.b.slot;parry=p.parry;
            weapon=a.gear.weaponId;shield=b.gear.shieldId;
            if(!active(g,a,b)){reset();return;}
            using Part=SteelContact::Part;
            using Material=SteelContact::Surface;
            const bool metal=p.surface==ImpactRoute::Surface::Metal;
            const bool pole=a.school==School::Hoplomachus||a.school==School::Retiarius;
            const auto r=SteelContact{}.touch(seconds,c.point,c.normal,
                {pole?Part::Spear:Part::Sword,Material::Steel,c.relative},
                {Part::Rim,metal?Material::Bronze:Material::Wood,{}},g.climate.rain);
            dt=seconds;point=c.point;normal=c.normal.unit();tangent=r.slideDirection;
            force=cap(.72f*p.force+.23f*p.gear.recoil+.18f*parry);
            bounce=cap(r.bounce+.18f*parry);ring=r.vibration;
            slide=fmaxf(r.slide,p.slide);
        }
        void reset(){*this={};}
        static Frame turn(Frame f,V z){
            // Parallel transport avoids a half-turn of the edge on lateral cuts.
            const float d=1+dot(f.z,z);
            if(d>.001f){
                f.x=(f.x-(f.z+z)*(dot(f.x,z)/d)).unit();
                f.y=cross(z,f.x);f.z=z;
            }
            return f;
        }
        static Segment world(const Frame& f,Segment s){
            auto at=[&](V q){return f.origin+f.x*q.x+f.y*q.y+f.z*q.z;};
            return {at(s.a),at(s.b),s.radius};
        }
        // A wind-up or recovery may brush a raised board outside the damage
        // window. Keep the grip and the board fixed. Move only an overlapping
        // weapon, even as the timed rebound expires. Never create
        // a guard, wear or a second hit from this cosmetic adjustment.
        static bool nearGuard(const Game& g,const Fighter& a,const Fighter& b){
            return !g.trainingPell&&g.edgePair(a,b)&&a.swing>0&&a.edgeDriven&&
                !a.gear.weaponBroken&&b.guarding(true)&&standing(a)&&standing(b)&&g.distance()<3.3f;
        }
        static bool nearest(const Fighter& a,const Fighter& b,bool mace,V off,const Frame& blade,
                            const Frame& tilted,const FallingBlade::Frame& shape,V aim,V last,
                            V& best,bool approach){
            const auto haft=FallingBlade::haft(a.edgeSchool(),mace);
            const bool heavy=mace&&a.school==School::Open;
            Segment strips[9];
            for(int i=0;i<9;++i)strips[i]=world(tilted,FallingBlade::guard(b.boardSchool(),i));
            if(approach){
                bool overlaps=false;
                for(int i=0;i<=shape.extras+int(haft.radius>0)&&!overlaps;++i){
                    const auto edge=world(blade,i>shape.extras?haft:shape.edge(i));
                    for(const auto& s:strips)
                        if(closest(edge,s).dist2<sq(edge.radius+s.radius)){overlaps=true;break;}
                }
                if(!overlaps)return false;
            }
            auto clears=[&](V z){
                if(!(dot(z,blade.z)>-.8f&&z.len()>.999f))return false;
                const Frame candidate=turn(blade,z);
                const Segment hand{off,off,0};
                if(!a.severed&&closest({blade.origin,blade.origin+z*shape.blade.b.z,0},hand).dist2<
                   sq(heavy?.079f:.075f))return false;
                for(int i=0;i<=shape.extras+int(haft.radius>0);++i){
                    const Segment edge=world(candidate,i>shape.extras?haft:shape.edge(i));
                    if(fminf(edge.a.z,edge.b.z)<a.p.z+edge.radius+.012f)return false;
                    if(!a.severed&&closest(edge,hand).dist2<sq(.054f+edge.radius))return false;
                    for(const auto& s:strips)
                        if(closest(edge,s).dist2<sq(edge.radius+s.radius+.001f))return false;
                }
                return true;
            };
            best=aim;
            if(!clears(aim)){
                // Bounded search around the wrist. A point projected onto an
                // infinite plane would reject a legitimate slide past the rim.
                const V x=cross(fabsf(aim.z)<.92f?Up:V{1,0,0},aim).unit();
                const V y=cross(aim,x);
                float cost=100;
                for(int i=0;i<12;++i){
                    const float angle=i*(Tau/12);
                    const V side=x*cosf(angle)+y*sinf(angle);
                    auto at=[&](float t){return aim*cosf(t)+side*sinf(t);};
                    for(int j=1;j<=(approach?9:13);++j){
                        float hi=j*.12f,lo=hi-.12f;
                        if(lo*lo>=cost)break;
                        if(!clears(at(hi)))continue;
                        for(int k=0;k<4;++k){
                            const float mid=(lo+hi)*.5f;
                            if(clears(at(mid)))hi=mid;else lo=mid;
                        }
                        const V candidate=at(hi);
                        const float score=hi*hi+.36f*sq((candidate-last).len());
                        if(score<cost){best=candidate;cost=score;}
                        break;
                    }
                }
                if(cost==100)return false;
            }
            return true;
        }
        static bool brush(const Game& g,const Fighter& a,const Fighter& b,bool mace,V off,
                          Frame& blade,const Frame& board){
            if(!nearGuard(g,a,b)||!blade.valid()||!board.valid()||!ImpactRoute::valid(blade.origin)||
               !ImpactRoute::valid(board.origin)||(!a.severed&&!ImpactRoute::valid(off)))return false;
            FallingBlade::Frame shape;
            FallingBlade::weapon(shape,a.edgeSchool(),mace,a.fittings.hand==2);
            V best{};
            if(!shape.blade.radius||!nearest(a,b,mace,off,blade,board,shape,blade.z,blade.z,best,true))
                return false;
            blade=turn(blade,best);
            return true;
        }
        bool solve(const Game& g,const Fighter& a,const Fighter& b,bool mace,V off,Frame& blade,Frame& board){
            if(!active(g,a,b)||!(dt>0&&dt<=.125f)||!blade.valid()||!board.valid()||!ImpactRoute::valid(blade.origin)||
               !ImpactRoute::valid(board.origin)||(!a.severed&&!ImpactRoute::valid(off)))return false;
            FallingBlade::Frame shape;
            const auto kit=a.edgeSchool();
            FallingBlade::weapon(shape,kit,mace,a.fittings.hand==2);
            if(!shape.blade.radius)return false;
            const bool heavy=mace&&a.school==School::Open;
            const float pulse=AttackMotion::rebound(age,1,true);
            const float tremor=age<.175f?ring*expf(-age*27)*sinf(Tau*12*age):0;
            if(last.len()<.5f){
                const V offset=point-board.origin;
                if(offset.len()>.83f)return false;
                arm=(offset-board.z*dot(offset,board.z))*(1.f/.35f);
                start=(point+normal*shape.blade.radius-blade.origin).unit();
                if(start.len()<.99f)return false;
                last=start;
            }
            // A central hit still loads the wrist just below the boss.
            const V lever=arm+board.x*.13f;
            const V torque=lever*(1/fmaxf(1,lever.len()));
            const float tilt=(heavy?.132f:.094f)*force*pulse+.022f*tremor;
            const Frame tilted=turn(board,(board.z+torque*tilt).unit());
            // Keep the first pressure on the contact. Glancing cuts travel
            // along the rim, a square hit lifts and returns toward the wrist.
            const float u=cap((age-.012f)/.143f);
            const float rebound=pulse*(.045f+.19f*bounce)*(heavy?.59f:1.f)+.013f*tremor;
            const V kick=(normal+Up*.67f)*rebound+tangent*(.24f*pulse*slide);
            V aim=(mix(start,blade.z,u*u*(3-2*u))+kick).unit();
            if(aim.len()<.99f)aim=blade.z;
            const V travel=aim-last;
            const float reach=dt*(heavy?10.f:14.f);
            if(travel.len()>reach)aim=(last+travel.unit()*reach).unit();
            if(aim.len()<.99f)return false;
            V best{};
            if(!nearest(a,b,mace,off,blade,tilted,shape,aim,last,best,false))return false;
            if(age>=.175f&&dot(best,blade.z)>.999999f)return false;
            blade=turn(blade,best);board=tilted;last=best;
            return true;
        }
    };
    Deflection guards[2]{};
#if defined(UE_BUILD_SHIPPING)
    // After the normal and falling edge passes. Weapons() supplies fresh
    // socket transforms before the next sample. Never rotate a loose prop.
    template<class Edge,class Grip,class Actor>
    void apply(const Game& g,Actor& hero,Actor& rival){
        auto show=[&](Deflection& recoil,const Fighter& a,const Fighter& b,Actor& source,Actor& target){
            if(!recoil.serial&&!Deflection::nearGuard(g,a,b))return;
            auto* sword=source.Sword;
            auto* board=target.Shield;
            if(!source.Skin||!target.Skin||!sword||sword->GetAttachParent()!=source.Skin||
               !sword->IsVisible()||!sword->IsUsingAbsoluteRotation()||!Edge::ShieldVisible(target,b)||
               !board->IsUsingAbsoluteRotation()||(!a.severed&&!source.Skin->DoesSocketExist(TEXT("hand_l")))){
                recoil.reset();return;
            }
            auto blade=Edge::Attachment(sword),shield=Edge::Attachment(board);
            const V off=a.severed?V{}:Edge::Point(source.Skin->GetSocketLocation(TEXT("hand_l")));
            const bool mace=Grip::mace(source.Equipment,source.Style);
            if(recoil.serial&&!recoil.solve(g,a,b,mace,off,blade,shield))recoil.reset();
            if(!recoil.serial&&!Deflection::brush(g,a,b,mace,off,blade,shield))return;
            auto orient=[](auto* item,const GearStress::Frame& f){
                auto axis=[](V v){return FVector(v.x,v.y,v.z);};
                item->SetWorldRotation(FRotationMatrix::MakeFromZX(axis(f.z),axis(f.x)).ToQuat());
            };
            orient(sword,blade);
            if(recoil.serial)orient(board,shield);
        };
        show(guards[0],g.a,g.b,hero,rival);
        show(guards[1],g.b,g.a,rival,hero);
    }
#endif
    Hold wind[2]{};
    ImpactRoute contact;
    V shift{},direction{};
    float elapsed=0,duration=0,weight=0;
    int mode=-1;
    bool received=false;
    void reset(){*this={};}
    static float limit(int camera,bool riding){
        return camera==1?.0032f:riding?.0055f:camera==3?.012f:.009f;
    }
    template<class Pose>
    void step(const Game& g,float dt,int camera,bool live,V blade,Pose* hero,Pose* other,
              const ImpactRoute::Panels& gear,float reduction=0){
        if(!live||!g.playerView||!g.field||g.phase!=Fight||g.entry.holding()||
           g.a.hp<=0||g.b.hp<=0||!(dt>0&&dt<=.125f)){
            reset();return;
        }
        const int selected=g.firstView?1:camera;
        if(mode!=selected||contact.bout!=g.boutId||g.time<contact.stamp){
            reset();mode=selected;
        }
        for(auto& w:wind)w.age+=dt;
        for(int i=0;i<2;++i){
            auto& r=guards[i];
            if(!r.serial)continue;
            r.dt=dt;r.age+=dt;
            if(!r.active(g,i?g.b:g.a,i?g.a:g.b))r.reset();
        }
        elapsed+=dt;
        float strongest=0;
        const auto batch=contact.read(g,gear);
        for(int i=0;i<batch.size;++i){
            const auto& p=batch.events[i];
            if(p.surface==ImpactRoute::Surface::Air)continue;
            const bool hurt=p.body==0;
            if((!hurt&&p.body!=ImpactRoute::owner(g,g.b))||!(g.contacts&(hurt?1:2)))continue;
            const Fighter& actor=hurt?g.b:g.a;
            const auto& victim=hurt?g.a:g.b;
            // A measured sweep has already closed. Never move a live blade
            // into a different line, or hold a fall, evade, walk or next swing.
            const auto& measured=victim.touch(p.serial).measured;
            if(p.serial&&measured.valid()){
                wind[hurt?1:0].begin(actor,hurt?other:hero,p,selected==1);
                guards[hurt?1:0].begin(g,actor,victim,p,measured,dt);
            }
            const float strength=cap((p.force+.14f*p.parry+.18f*p.breaks())*(1-.4f*p.slide));
            if(strength<=strongest)continue;
            strongest=weight=strength;
            received=hurt;elapsed=0;
            duration=p.parry?.088f:p.heavy?.131f:.109f;
            direction=(p.direction*(hurt?1.f:-1.f)-Up*(hurt?.10f:.16f)).unit();
        }
        wind[0].follow(g.a,hero);
        wind[1].follow(g.b,other);
        if(g.freeLook||reduction>=1){shift={};duration=0;return;}
        V wanted{};
        const float ceiling=limit(selected,g.a.mounted)*(1-cap(reduction));
        if(elapsed<duration){
            const float pulse=sq(sinf(.5f*Tau*elapsed/duration));
            // Reuse the swept edge axis. Do not add its translation twice
            // or amplify a simultaneous incoming/outgoing pair.
            V axis=direction;
            if(ImpactRoute::valid(blade)&&blade.len()>.0001f&&dot(blade,axis)>0)
                axis=mix(axis,blade.unit(),.72f).unit();
            // Third person already has MotionComfort for hits on Minwoo.
            const float overlap=received&&selected!=1?1-.84f*cap(g.a.flash*5):1.f;
            wanted=axis*(pulse*weight*ceiling*overlap);
        }
        const V travel=wanted-shift;
        const float stepMax=ceiling*dt*32;
        shift=shift+(travel.len()>stepMax?travel.unit()*stepMax:travel);
        if(shift.len()>ceiling)shift=shift.unit()*ceiling;
        if(shift.len()<.00001f)shift={};
    }
    // Eye, aim and the sweep endpoints are in world metres. Sweep returns
    // the unobstructed fraction. Apply the result equally to Eye and Aim.
    template<class Sweep>
    V place(const Game& g,V eye,V aim,bool selecting,Sweep&& sweep)const{
        if(!ImpactRoute::valid(eye)||!ImpactRoute::valid(aim)||shift.len()<.00001f||
           g.freeLook||!g.playerView||g.phase!=Fight||g.entry.holding())return {};
        const V ray=(aim-eye).unit();
        if(ray.len()<.99f)return {};
        const V along=ray*dot(shift,ray);
        V across=shift-along;
        const V focus=g.b.p+Up*(g.b.prone()?.45f:1.22f);
        const float depth=fmaxf(.27f,dot(focus-eye,ray));
        // About 2.5 pixels at 1600x900/80 deg. A raised shield or a
        // captured pointer keeps an even narrower envelope.
        const float lateral=depth*(selecting?.00036f:g.a.block?.00084f:.0025f);
        if(across.len()>lateral)across=across.unit()*lateral;
        const V move=along+across;
        if(move.len()<.00001f)return {};
        const V end=eye+move;
        if(end.z<.20f||hypotf(end.x,end.y)>g.radius()+.55f)return {};
        const float room=sweep(eye,end);
        return std::isfinite(room)?move*cap(room):V{};
    }
};
} // namespace Sand
