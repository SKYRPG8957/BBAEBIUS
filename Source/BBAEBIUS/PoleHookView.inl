#pragma once
#include "Performance.h"
#include "FallingBlade.h"

namespace Sand {
// The simulated piece keeps control of its pose, inertia and velocity. A
// short-lived pin applies one bounded impulse at a material point in metres.
struct PoleHook {
    using Frame=GearStress::Frame;
    static constexpr int RightLeg=4;
    struct Part {
        Frame box{};
        V half{},velocity{},spin{};
        float mass=0;
        unsigned id=0;
        int site=-1;
        bool ankle=false;
        float bottom()const{
            return box.origin.z-fabsf(box.x.z)*half.x-fabsf(box.y.z)*half.y-fabsf(box.z.z)*half.z;
        }
        bool inside(V p)const{
            return fabsf(p.x)<=half.x&&fabsf(p.y)<=half.y&&fabsf(p.z)<=half.z;
        }
    };
    struct Sample {
        Frame grip{};
        AttackMotion motion{};
        unsigned bout=0,swing=0,weapon=0,mesh=0,source=0,target=0;
        School kit=School::Open;
        float remaining=0,floor=0;
        Part parts[3]{};
        int count=0;
        bool same(const Sample& p)const{
            return bout==p.bout&&swing==p.swing&&source==p.source&&target==p.target&&
                weapon==p.weapon&&mesh==p.mesh&&kit==p.kit;
        }
        const Part* find(unsigned id)const{
            for(int i=0;i<count;++i)if(parts[i].id==id)return parts+i;
            return nullptr;
        }
    };
    struct Pull {
        unsigned id=0;
        V point{},impulse{};  // world metres, kg m/s
        bool caught=false;
    };
    Sample prior{};
    V anchor{};
    unsigned held=0,usedBout=0,usedSwing=0,usedSource=0;
    float age=0,depth=0;
    int tine=0;
    static bool pole(School kit){return kit==School::Hoplomachus||kit==School::Retiarius;}
    static bool loose(const Fighter& f,int site,bool ankle){
        if(site==Arm)return !ankle&&f.severed;
        if(site!=Leg&&site!=RightLeg)return false;
        if(ankle)return f.ankle&&f.rightFoot==(site==RightLeg);
        return site==RightLeg?f.bothLegsLost:f.legLost;
    }
    static bool eligible(const Fighter& f){
        return pole(f.school)&&f.hp>0&&!f.headLost&&!f.gear.weaponBroken&&
            f.move==Thrust&&f.swing>0&&f.swingSerial&&f.edgeDriven&&!f.edgeClosed&&
            !f.mounted&&!f.held&&!f.charging&&!f.stun&&!f.knock&&!f.broken&&!f.evading()&&
            !f.trauma.falling()&&f.throwing==Throw::None;
    }
    static bool finite(V v){return std::isfinite(dot(v,v));}
    static bool usable(const Part& p,float floor){
        return p.id&&(p.site==Arm||p.site==Leg||p.site==RightLeg)&&p.mass>=.8f&&p.mass<=12&&
            p.box.valid()&&finite(p.box.origin)&&p.half.x>.02f&&p.half.y>.02f&&p.half.z>.02f&&
            p.half.len()<.8f&&p.velocity.len()<14&&p.spin.len()<28&&p.bottom()>=floor-.018f;
    }
    static V world(const Frame& f,V p){return f.origin+f.x*p.x+f.y*p.y+f.z*p.z;}
    // Discard discontinuous poses before interpolation. Use the moving
    // box, not its swept AABB, and keep each tine at its actual length.
    static Frame pose(const Frame& a,const Frame& b,float t){
        const V z=mix(a.z,b.z,t).unit(),y=cross(z,mix(a.x,b.x,t)).unit();
        return {mix(a.origin,b.origin,t),cross(y,z),y,z};
    }
    static bool adjacent(const Frame& a,const Frame& b){
        return (a.origin-b.origin).len()<.43f&&dot(a.x,b.x)>.78f&&dot(a.z,b.z)>.78f;
    }
    void release(){held=0;age=depth=0;anchor={};tine=0;}
    void cut(){release();prior={};} // preserve the spent swing through a pause
    Pull step(const Sample& now,float dt){
        const auto old=prior;
        if(!pole(now.kit)||!(dt>=.001f&&dt<=.0625f)||now.count<0||now.count>3||
           !now.bout||!now.swing||!now.weapon||!now.mesh||!now.source||!now.target||
           now.source==now.target||!now.grip.valid()||!finite(now.grip.origin)||
           now.motion.line!=AttackMotion::Line::Point||!(now.remaining>0&&now.remaining<2)||
           !(now.motion.lead>0&&now.motion.lead<1&&now.motion.follow>0&&now.motion.follow<1)||
           !std::isfinite(now.floor)){cut();return {};}
        prior=now;
        const float elapsed=old.remaining-now.remaining;
        if(!now.same(old)||!adjacent(old.grip,now.grip)||!(elapsed>0&&elapsed<=dt+.001f)||
           fabsf(old.floor-now.floor)>.01f){release();return {};}
        FallingBlade::Frame weapon;
        FallingBlade::weapon(weapon,now.kit,false);
        for(int i=0;i<=weapon.extras;++i){
            const V tip=weapon.edge(i).b;
            if(fminf(world(old.grip,tip).z,world(now.grip,tip).z)<now.floor+.008f){
                release();return {};
            }
        }
        const auto window=now.motion.window(old.remaining,now.remaining);
        const bool spent=usedBout==now.bout&&usedSwing==now.swing&&usedSource==now.source;
        if(!held&&(spent||!window.valid()))return {};
        auto follows=[&](const Part& part){
            const auto* was=old.find(part.id);
            return usable(part,now.floor)&&was&&usable(*was,old.floor)&&was->site==part.site&&
                was->ankle==part.ankle&&adjacent(was->box,part.box)&&
                (was->half-part.half).len()<.001f&&fabsf(was->mass-part.mass)<.01f;
        };
        bool caught=false;
        if(!held){
            float earliest=2;
            for(int k=0;k<=weapon.extras;++k){
                const V tip=weapon.edge(k).b;
                const V end=world(now.grip,tip),start=world(old.grip,tip);
                const V travel=end-start;
                if(travel.len()>fminf(.45f,dt*14)||dot(travel,now.grip.z)<.30f*dt)continue;
                for(int i=0;i<now.count;++i){
                    const Part& part=now.parts[i];
                    if(!follows(part))continue;
                    const Frame& was=old.find(part.id)->box;
                    const V delta=part.box.point(end)-was.point(start);
                    const float forward=dot(delta,part.box.vector(now.grip.z));
                    if(forward<.25f*dt||forward<.42f*delta.len()||delta.len()>dt*16)continue;
                    auto local=[&](float t){
                        return pose(was,part.box,t).point(world(pose(old.grip,now.grip,t),tip));
                    };
                    if(part.inside(local(window.from)))continue; // never hook from rest or on exit
                    const int steps=int(cap(2+delta.len()/.012f,2,80));
                    float lo=window.from;
                    for(int j=1;j<=steps;++j){
                        float hi=window.from+(window.to-window.from)*float(j)/steps;
                        if(!part.inside(local(hi))){lo=hi;continue;}
                        for(int n=0;n<6;++n){
                            const float mid=.5f*(lo+hi);
                            if(part.inside(local(mid)))hi=mid;else lo=mid;
                        }
                        if(hi<earliest){
                            earliest=hi;held=part.id;tine=k;anchor=local(hi);
                            depth=cap(dot(end-world(part.box,anchor),now.grip.z),.008f,.065f);
                        }
                        break;
                    }
                }
            }
            if(!held)return {};
            caught=true;usedBout=now.bout;usedSwing=now.swing;usedSource=now.source;
        }
        const auto* part=now.find(held);
        if(!part||!follows(*part)){release();return {};}
        const V tip=weapon.edge(tine).b;
        const V point=world(part->box,anchor),end=world(now.grip,tip);
        // Let the point run in only as far as the real forward travel
        // warrants. Lose a piece as soon as the last 14 cm clear it.
        const float previous=depth;
        if(age<.06f)depth=cap(dot(end-point,now.grip.z)+.010f,depth,.093f);
        bool touching=false;
        for(int i=0;i<=7;++i)
            touching|=part->inside(part->box.point(end-now.grip.z*(i*.02f)));
        if(!touching){release();return {};}
        const V localPin=tip-Up*depth;
        const V target=world(now.grip,localPin);
        const V travel=target-world(old.grip,tip-Up*previous);
        const V speed=travel*(1/dt),error=target-point;
        const V lever=point-part->box.origin;
        const V relative=speed-(part->velocity+cross(part->spin,lever));
        const float mass=part->mass;
        age+=dt;
        const float gripTime=.273f-.008f*mass+(tine?.046f:0);
        if(age>gripTime||travel.len()>.45f||speed.len()>14||relative.len()>13||
           error.len()>.145f||target.z<now.floor+.012f||
           (part->bottom()<now.floor+.016f&&(error.z<-.004f||speed.z<-.08f))){
            release();return {};
        }
        // Implicit spring at the contact. An off-centre pull has less
        // effective mass and produces torque. Gravity swings the free end.
        const float damping=86.f*sqrtf(mass)+4900.f*dt;
        const V drive=error*4900.f+(relative+Up*(9.81f*dt))*damping;
        const V torque=cross(anchor,part->box.vector(drive.unit()));
        const V h=part->half;
        const float spin=3*(sq(torque.x)/(sq(h.y)+sq(h.z))+sq(torque.y)/(sq(h.x)+sq(h.z))+
                            sq(torque.z)/(sq(h.x)+sq(h.y)));
        const float effective=mass/(1+spin);
        const float gain=dt/(1+dt*damping/effective);
        const float limit=fminf(470.f,mass*83.f)*dt;
        V impulse=drive.unit()*fminf(drive.len()*gain,limit);
        if(part->bottom()<now.floor+.016f)impulse.z=fmaxf(0,impulse.z);
        return {held,point,impulse,caught};
    }
};
} // namespace Sand

#if defined(UE_BUILD_SHIPPING)
struct FPoleHookView {
    using Hook=Sand::PoleHook;
    static_assert(Hook::RightLeg==Sand::ImpactSite::RightLeg);
    struct FLane {
        Hook State;
        TWeakObjectPtr<UBoxComponent> Pinned,Settling;
        float Grace=0;
        bool Held(const USceneComponent* Body)const{
            return Body&&(Pinned.Get()==Body||(Grace>0&&Settling.Get()==Body));
        }
        void Release(){
            if(auto* Body=Pinned.Get()){
                // Chaos kept CCD, gravity and both velocities throughout.
                // Stopping the impulse is the handoff. No detach or re-kick.
                Settling=Body;Grace=.08f;
#if !UE_BUILD_SHIPPING
                UE_LOG(LogTemp,Display,TEXT("POLE_HOOK release part=%u speed_cmps=%.1f"),
                    Body->GetUniqueID(),Body->GetPhysicsLinearVelocity().Size());
#endif
            }
            Pinned.Reset();
        }
        void Cut(){State.cut();Release();}
        void Step(const Sand::Game& G,const Sand::Fighter& A,const Sand::Fighter& B,
                  FPerformer& Wielder,FPerformer& Victim,float Dt){
            auto* Tool=Wielder.Sword;
            auto* Skin=Wielder.Skin;
            if(!Hook::eligible(A)||!A.gear.weaponId||A.gear.bout!=G.boutId||B.gear.bout!=G.boutId||
               A.school!=Wielder.Kit||Wielder.Fallen||
               !Skin||!Wielder.Pose||!Tool||!Victim.Skin||Victim.Fallen||Victim.Kit!=B.school||
               !Skin->IsVisible()||!Victim.Skin->IsVisible()||Skin->GetOwner()->IsHidden()||
               Victim.Skin->GetOwner()->IsHidden()||Tool->GetAttachParent()!=Skin||
               Tool->GetAttachSocketName()!=TEXT("hand_r")||Skin->IsBoneHiddenByName(TEXT("hand_r"))||
               !Tool->IsUsingAbsoluteRotation()||!Sand::MeasuredStrike::visibleFace(Tool)){
                Cut();return;
            }
            Hook::Sample Now;
            Now.grip=FFallingWeapon::Attachment(Tool);
            Now.motion=Sand::BladeMount::motion(A,Wielder.Style,Wielder.Pose->Cue);
            Now.kit=A.school;Now.remaining=A.swing;Now.bout=G.boutId;Now.swing=A.swingSerial;
            Now.source=A.gear.owner;Now.target=B.gear.owner;
            Now.weapon=A.gear.weaponId;Now.mesh=Tool->GetUniqueID();
            Now.floor=G.card.bridge()?Sand::DeckZ:0.f;
            UBoxComponent* Bodies[3]{};
            for(int I=0;I<Sand::ImpactSite::Count&&Now.count<3;++I){
                const auto& Wound=Victim.Wounds[I];
                if(Wound.Parent.IsNone()||!Hook::loose(B,I,Wound.Ankle))continue;
                auto* Body=Cast<UBoxComponent>(Wound.Loose.Get());
                if(!Body||Body->GetOwner()!=Victim.Skin->GetOwner()||!Body->IsRegistered()||
                   !Body->IsSimulatingPhysics()||Body->GetAttachParent()||
                   Body->GetCollisionResponseToChannel(ECC_WorldStatic)!=ECR_Block||
                   (Grace>0&&Body==Settling.Get()))continue;
                auto& Part=Now.parts[Now.count];
                Part.id=Body->GetUniqueID();Part.site=I;Part.ankle=Wound.Ankle;
                Part.half=FFallingWeapon::Point(Body->GetScaledBoxExtent());
                Part.box={FFallingWeapon::Point(Body->GetComponentLocation()),
                    FFallingWeapon::Point(Body->GetForwardVector()*100.),
                    FFallingWeapon::Point(Body->GetRightVector()*100.),
                    FFallingWeapon::Point(Body->GetUpVector()*100.)};
                Part.mass=Body->GetMass();
                Part.velocity=FFallingWeapon::Point(Body->GetPhysicsLinearVelocity());
                Part.spin=FFallingWeapon::Point(Body->GetPhysicsAngularVelocityInRadians()*100.);
                Bodies[Now.count++]=Body;
            }
            const auto Pull=State.step(Now,Dt);
            if(!Pull.id){Release();return;}
            for(int I=0;I<Now.count;++I)if(Pull.id==Now.parts[I].id){
                auto* Body=Bodies[I];
                if(!Pull.caught&&Pinned.Get()!=Body){Cut();return;}
                if(Pull.caught){
                    Pinned=Body;
                    Body->WakeAllRigidBodies();
#if !UE_BUILD_SHIPPING
                    UE_LOG(LogTemp,Display,TEXT("POLE_HOOK catch part=%u swing=%u tine=%d mass=%.2f"),
                        Pull.id,Now.swing,State.tine,Now.parts[I].mass);
#endif
                }
                Body->AddImpulseAtLocation(WorldPoint(Pull.impulse),WorldPoint(Pull.point));
                return;
            }
            Cut();
        }
    } Lanes[2];
    bool Held(const USceneComponent* Body)const{return Lanes[0].Held(Body)||Lanes[1].Held(Body);}
    void Step(const Sand::Game& G,FPerformer& Hero,FPerformer& Rival,float Dt,bool Live){
        for(auto& Lane:Lanes)if(Lane.Grace>0&&Dt>0)Lane.Grace-=Dt;
        if(!Live||G.phase!=Sand::Fight||!G.field||G.entry.holding()||G.a.hp<=0||G.b.hp<=0||
           G.a.mounted||G.b.mounted||!(Dt>=.001f&&Dt<=.0625f)){
            for(auto& Lane:Lanes)Lane.Cut();
            return;
        }
        Lanes[0].Step(G,G.a,G.b,Hero,Rival,Dt);
        Lanes[1].Step(G,G.b,G.a,Rival,Hero,Dt);
    }
};
#endif
