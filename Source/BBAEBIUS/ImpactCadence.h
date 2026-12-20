#pragma once
#include "ImpactRoute.h"
#include "Performance.h"
#include "SteelContact.h"

namespace Sand {
// Presentation only. No second trace, damage event or input lock on contact.
struct ImpactCadence {
    // One envelope per committed contact. Its clock uses real seconds, so
    // the dip cannot prolong itself; the caller never dilates a network game.
    struct Accent {
        float age=0,span=0,press=0,lens=0;
        void begin(float weight,bool first,bool heavy,bool parry,bool broken,bool received){
            age=0;
            const float load=cap(weight+(broken?.17f:parry?.09f:0.f));
            span=(.019f+.026f*load+.013f*heavy+.007f*parry)*(first?.79f:1.f);
            press=cap(.19f+.45f*load+.07f*heavy+.07f*parry,0,.78f);
            lens=(first?.52f:received?1.03f:1.58f)*load*(parry?.67f:1.f);
        }
        float fov()const{
            if(span<=0)return 0;
            const float t=cap(age/.165f);
            const float hit=cap(t/.19f),release=cap((t-.19f)/.81f);
            return lens*hit*(1-release*release*(3-2*release));
        }
        float advance(float seconds){
            if(span<=0||!std::isfinite(seconds)||seconds<=0){*this={};return 1;}
            // Integrate instead of rounding a short stop up to a whole frame.
            auto attack=[](float t){
                t=cap(t);
                if(t<=.36f)return t;
                const float u=(t-.36f)/.64f;
                return .36f+.64f*(u-u*u*u+.5f*u*u*u*u);
            };
            const float lost=(attack((age+seconds)/span)-attack(age/span))*span;
            age+=seconds;
            const float pace=1.f-press*cap(lost/seconds);
            if(age>=.165f)*this={};
            return pace;
        }
    } accent;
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
        bool parry=false,shaft=false;
        static bool standing(const Fighter& f){
            return f.hp>0&&!f.headLost&&!f.mounted&&!f.prone()&&!f.evading()&&!f.trauma.falling();
        }
        bool active(const Game& g,const Fighter& a,const Fighter& b)const{
            // The pressure pulse fades before the wrist has finished the
            // recovery. Keep the pole on its entry side until that swing ends.
            const bool returning=a.intactPole()&&a.swing>0&&age<.56f;
            return serial&&(age<.29f||returning)&&a.swingSerial==serial&&a.edgeDriven&&a.edgeClosed&&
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
            // The routed contact describes this blow, even if another
            // impact has already advanced the defender's touch serial.
            shaft=pole&&p.action==Swing;
            const auto r=SteelContact{}.touch(seconds,c.point,c.normal,
                {pole?Part::Spear:Part::Sword,shaft?Material::Wood:Material::Steel,c.relative},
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
                !a.gear.weaponBroken&&(b.guarding(true)||(a.intactPole()&&b.hasShield()))&&
                standing(a)&&standing(b)&&g.distance()<3.3f;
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
                if(!a.lostArm(a.leftGrip)&&closest({blade.origin,blade.origin+z*shape.blade.b.z,0},hand).dist2<
                   sq(heavy?.079f:.075f))return false;
                for(int i=0;i<=shape.extras+int(haft.radius>0);++i){
                    const Segment edge=world(candidate,i>shape.extras?haft:shape.edge(i));
                    if(fminf(edge.a.z,edge.b.z)<a.p.z+edge.radius+.012f)return false;
                    if(!a.lostArm(a.leftGrip)&&closest(edge,hand).dist2<sq(.054f+edge.radius))return false;
                    for(const auto& s:strips)
                        if(closest(edge,s).dist2<sq(edge.radius+s.radius+.001f))return false;
                }
                return true;
            };
            return around(clears,aim,last,best,approach);
        }
        template<class Clears>
        static bool around(const Clears& clears,V aim,V last,V& best,bool approach){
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
               !ImpactRoute::valid(board.origin)||(!a.lostArm(a.leftGrip)&&!ImpactRoute::valid(off)))return false;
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
               !ImpactRoute::valid(board.origin)||(!a.lostArm(a.leftGrip)&&!ImpactRoute::valid(off)))return false;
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
                const float radius=shaft?FallingBlade::haft(kit,false).radius:shape.blade.radius;
                start=(point+normal*radius-blade.origin).unit();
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
            if(!a.intactPole()&&age>=.175f&&dot(best,blade.z)>.999999f)return false;
            blade=turn(blade,best);board=tilted;last=best;
            return true;
        }
    };
    Deflection guards[2]{};
    // After a measured body impact only. Keep the grip at the live palm,
    // swing the head back toward its entry side and search the real capsules
    // for the closest clear angle. This never feeds a hit into the next tick.
    struct BluntStop {
        using Frame=GearStress::Frame;
        using Rig=FallingBlade::Frame;
        unsigned swing=0,owner=0;
        int slot=-1;
        float age=0,dt=0,energy=0;
        V point{},outward{},entry{},last{};
        bool shaft=false;
        bool active(const Game& g,const Fighter& f,const Fighter& t)const{
            const bool eligible=shaft?f.intactPole()&&(f.move==Thrust||f.move==Slash):
                f.weapon&&f.school==School::Open&&(f.move==Swing||f.move==Smash);
            // A hand can still be returning around the opponent's forearm
            // after damage has stopped. Carry only the rendered angle, never
            // the strike window, into idle. Any new input takes precedence.
            const bool returning=shaft&&f.resolvedSwing==swing&&!f.held&&!f.block&&
                !f.returnDenied&&!f.stun&&!f.knock&&entry.len()>.5f;
            return swing&&swing==f.swingSerial&&slot==g.b.slot&&g.edgePair(f,t)&&eligible&&
                f.gear.weaponId==owner&&!f.gear.weaponBroken&&(f.swing>0||returning)&&f.edgeClosed&&f.edgeDriven&&
                !f.passing&&Deflection::standing(f)&&t.hp>0&&!t.headLost&&age<.52f;
        }
        void begin(const Game& g,const Fighter& f,const Fighter& t,const Contact& c,float step){
            *this={};
            if(!c.valid()||c.shield||!(c.closing>0)||!ImpactRoute::valid(c.point)||
               !ImpactRoute::valid(c.normal)||!ImpactRoute::valid(c.relative)||c.normal.len()<.5f)return;
            swing=f.swingSerial;owner=f.gear.weaponId;slot=g.b.slot;
            shaft=f.intactPole()&&t.touchSerial&&t.touch(t.touchSerial).action==Swing;
            if(!active(g,f,t)){*this={};return;}
            point=c.point;dt=step;energy=cap(c.closing/10.f);
            outward=(c.normal.unit()-c.relative.unit()*.78f).unit();
        }
        static float gap(const Frame& f,const Rig& shape,const Rig& body,School kit=School::Open){
            float best=10;
            for(int i=0;i<=shape.extras+1;++i){
                const Segment part=Deflection::world(f,i>shape.extras?
                    FallingBlade::haft(kit,true):shape.edge(i));
                for(int k=0;k<body.count;++k){
                    const Segment limb=body.body[k].axis;
                    const float d2=closest(part,limb).dist2;
                    if(best+limb.radius+part.radius>0&&d2<sq(best+limb.radius+part.radius))
                        best=sqrtf(d2)-limb.radius-part.radius;
                }
            }
            return best;
        }
        bool solve(const Fighter& f,V off,Frame& blade,const Rig& shape,const Rig& body){
            if(!blade.valid()||!ImpactRoute::valid(blade.origin)||!body.count||
               (!f.lostArm(f.leftGrip)&&!ImpactRoute::valid(off))||!(dt>0&&dt<=.125f))return false;
            if(entry.len()<.5f){
                const float radius=shaft?FallingBlade::haft(f.edgeSchool(),false).radius:shape.blade.radius;
                entry=(point+outward*radius-blade.origin).unit();
                if(entry.len()<.99f||dot(entry,blade.z)<.18f)return false;
                last=entry;
            }
            // Increasing lateral relief, then recovery. The point is a
            // direction at impact, never an anchor dragging a moving rival.
            const float t=cap((age-.035f)/.185f),ease=t*t*(3-2*t);
            const float pulse=sinf(3.141593f*cap(age/.23f));
            const V kick=outward*((.21f+.13f*energy)*pulse);
            V aim=(mix(entry,blade.z,ease)+kick).unit();
            const V delta=aim-last;
            const float limit=dt*(shaft&&f.swing<=0?12.f:9.f);
            if(delta.len()>limit)aim=(last+delta.unit()*limit).unit();
            if(aim.len()<.99f)return false;
            auto clear=[&](V z){
                if(dot(z,blade.z)<-.88f||dot(z,f.face)<-.75f)return false;
                const Frame trial=Deflection::turn(blade,z);
                if(!trial.valid())return false;
                for(int i=0;i<=shape.extras+1;++i){
                    const auto edge=Deflection::world(trial,i>shape.extras?
                        FallingBlade::haft(f.edgeSchool(),true):shape.edge(i));
                    if(fminf(edge.a.z,edge.b.z)<f.p.z+edge.radius+.005f)return false;
                    if(!f.lostArm(f.leftGrip)&&closest(edge,{off,off,0}).dist2<sq(.054f+edge.radius))return false;
                    for(int k=0;k<body.count;++k){
                        const Segment limb=body.body[k].axis;
                        if(closest(edge,limb).dist2<sq(edge.radius+limb.radius+.002f))return false;
                    }
                }
                return true;
            };
            V best{};
            if(!Deflection::around(clear,aim,last,best,false))return false;
            blade=Deflection::turn(blade,best);
            last=best;
            return true;
        }
    };
    BluntStop checks[2]{};
    // A thrust against an intact cuirass can outlast the measured sweep by
    // several frames. Absorb the follow-through in the arm and let the pole
    // slide axially through the palm. No sideways aiming or second trace.
    struct PointStop {
        unsigned swing=0,bout=0,weapon=0;
        int slot=-1;
        V mark{},axis{};
        float give=0,age=0,slip=0;
        bool active(const Game& g,const Fighter& f,const Fighter& target)const{
            return swing&&swing==f.swingSerial&&bout==g.boutId&&weapon==f.gear.weaponId&&
                   slot==g.b.slot&&g.edgePair(f,target)&&f.intactPole()&&f.move==Thrust&&
                   f.edgeClosed&&f.edgeDriven&&f.swing>0&&!f.stun&&Deflection::standing(f)&&
                   target.hp>0&&!target.headLost&&age<.36f;
        }
        void begin(const Game& g,const Fighter& f,const Fighter& target,
                   V shell,V aim,bool plate){
            *this={};
            const auto& hit=target.touch(target.touchSerial);
            if(!target.touchSerial||hit.serial!=target.touchSerial||hit.action!=Thrust||
               hit.zone!=Chest||hit.guarded||hit.parried||!hit.measured.valid()||
               hit.measured.shield||hit.measured.zone!=Chest||!(hit.depth>0)||
               !ImpactRoute::valid(shell)||!ImpactRoute::valid(aim)||
               fabsf(dot(aim,aim)-1.f)>.01f)return;
            swing=f.swingSerial;bout=g.boutId;weapon=f.gear.weaponId;slot=g.b.slot;
            if(!active(g,f,target)){*this={};return;}
            mark=shell;axis=aim;
            give=plate?.029f+.037f*cap(hit.depth):.058f+.074f*cap(hit.depth);
        }
        // World metres for the pole, component centimetres for the next
        // wrist pose. The stop stays at the original contact, not attached
        // to an opponent recoiling away from the blade.
        float follow(const Game& g,const Fighter& f,const Fighter& target,
                     V tip,V aim,float dt,SpearReach& reach){
            if(!active(g,f,target)||!(dt>0&&dt<=.125f)||!ImpactRoute::valid(tip)||
               !ImpactRoute::valid(aim)||fabsf(dot(aim,aim)-1.f)>.01f){
                *this={};return 0;
            }
            const auto delta=tip-mark;
            const float along=dot(delta,aim);
            const float drift=(delta-aim*along).len();
            const float load=cap((.31f-drift)/.13f)*cap((dot(axis,aim)-.82f)/.14f);
            const float free=CombatStep::ease((f.swing-.03f)/.13f)*CombatStep::ease((.35f-age)/.13f);
            // Clear the shell before the captured hand rises on recovery.
            // Otherwise the tip carves a second line up the chest badge.
            const float stop=give-(give+.09f)*CombatStep::ease(age/.047f);
            // Return to the palm at a rate in metres per second. Never
            // overshoot zero or compound the release fade every frame.
            slip=cap(fmaxf(slip-2.8f*dt,(along-stop)*load*free),0.f,.58f*free);
            age+=dt;
            const float flex=CombatStep::ease(age/.05f)*(1-CombatStep::ease((age-.064f)/.134f));
            if(reach.weight>0)
                reach.wrist.x-=fminf(fmaxf(0.f,reach.wrist.x-8.f),32.f*flex*load*free);
            return slip;
        }
    } points[2]{};
    float headBefore[2]={9999,9999},headAfter[2]={9999,9999};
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
               !board->IsUsingAbsoluteRotation()||(!a.lostArm(a.leftGrip)&&!source.Skin->DoesSocketExist(a.leftGrip?TEXT("hand_r"):TEXT("hand_l")))){
                recoil.reset();return;
            }
            auto blade=Edge::Attachment(sword),shield=Edge::Attachment(board);
            const V off=a.lostArm(a.leftGrip)?V{}:Edge::Point(source.Skin->GetSocketLocation(a.leftGrip?TEXT("hand_r"):TEXT("hand_l")));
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
        auto stop=[&](int i,const Fighter& f,const Fighter& t,Actor& source,Actor& target){
            headBefore[i]=headAfter[i]=9999.f;
            auto& recoil=checks[i];
            auto* sword=source.Sword;
            if(!recoil.active(g,f,t)||!source.Skin||!target.Skin||!sword||
               sword->GetAttachParent()!=source.Skin||!sword->IsVisible()||!sword->IsUsingAbsoluteRotation())return;
            const auto hand=f.leftGrip?TEXT("hand_r"):TEXT("hand_l");
            const V off=f.lostArm(f.leftGrip)?V{}:Edge::Point(source.Skin->GetSocketLocation(hand));
            auto blade=Edge::Attachment(sword);
            FallingBlade::Frame body,shape;
            Edge::Collect(body,source,target,f,t,t.block||recoil.shaft,true);
            FallingBlade::weapon(shape,f.edgeSchool(),true,f.fittings.hand==2);
            headBefore[i]=headAfter[i]=1000*BluntStop::gap(blade,shape,body,f.edgeSchool());
            if(!recoil.solve(f,off,blade,shape,body))return;
            headAfter[i]=1000*BluntStop::gap(blade,shape,body,f.edgeSchool());
            auto axis=[](V v){return FVector(v.x,v.y,v.z);};
            sword->SetWorldRotation(FRotationMatrix::MakeFromZX(axis(blade.z),axis(blade.x)).ToQuat());
        };
        stop(0,g.a,g.b,hero,rival);
        stop(1,g.b,g.a,rival,hero);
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
        return camera==1?.0036f:riding?.0072f:camera==3?.017f:.013f;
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
            auto& club=checks[i];
            if(club.swing){
                club.dt=dt;club.age+=dt;
                if(!club.active(g,i?g.b:g.a,i?g.a:g.b))club={};
            }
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
                checks[hurt?1:0].begin(g,actor,victim,measured,dt);
            }
            const float strength=cap((p.force+.14f*p.parry+.18f*p.breaks())*(1-.4f*p.slide));
            if(strength<=strongest)continue;
            strongest=weight=strength;
            received=hurt;elapsed=0;
            if(!g.freeLook&&reduction<1)
                accent.begin(weight*(1-cap(reduction)),selected==1,p.heavy,p.parry,p.breaks(),hurt);
            duration=p.parry?.088f:p.heavy?.131f:.109f;
            direction=(p.direction*(hurt?1.f:-1.f)-Up*(hurt?.10f:.16f)).unit();
        }
        wind[0].follow(g.a,hero);
        wind[1].follow(g.b,other);
        if(g.freeLook||reduction>=1){accent={};shift={};duration=0;return;}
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
