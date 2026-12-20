#pragma once
#include "Performance.h"
#include "FallingBlade.h"

namespace Sand {
// The simulated piece keeps control of its pose, inertia and velocity. A
// bounded force and pressure couple act only on the immersed shaft.
struct PoleHook {
    using Frame=GearStress::Frame;
    static constexpr int RightLeg=4,RightArm=5,Capacity=4;
    struct Part {
        Frame box{};
        V half{},velocity{},spin{};
        float mass=0;
        unsigned id=0;
        int site=-1;
        bool ankle=false;
        static constexpr int Limit=4;
        Segment caps[Limit]{}; // local to box. One id for all five shapes.
        int count=0;
        Frame principal{};     // centre of mass and world principal axes
        V inertia{};           // kg m²
        float bottom()const{
            float h=box.origin.z-fabsf(box.x.z)*half.x-fabsf(box.y.z)*half.y-fabsf(box.z.z)*half.z;
            for(int i=0;i<count;++i){
                const auto& s=caps[i];
                h=fminf(h,fminf(world(box,s.a).z,world(box,s.b).z)-s.radius);
            }
            return h;
        }
        bool validShapes()const{
            if(count==0)return true;
            if(count<0||count>Limit||!principal.valid()||!((principal.origin-box.origin).len()<1.3f)||
               !(inertia.x>.00001f&&inertia.y>.00001f&&inertia.z>.00001f&&inertia.len()<12))return false;
            for(int i=0;i<count;++i){
                const auto& s=caps[i];
                if(!(s.radius>.005f&&s.radius<.20f&&s.a.len()<1.4f&&s.b.len()<1.4f&&
                     (s.b-s.a).len()>.001f))return false;
            }
            return true;
        }
        bool sameShapes(const Part& other)const{
            if(count!=other.count)return false;
            for(int i=0;i<count;++i){
                const auto& a=caps[i];const auto& b=other.caps[i];
                if((a.a-b.a).len()>.0005f||(a.b-b.b).len()>.0005f||
                   fabsf(a.radius-b.radius)>.0005f)return false;
            }
            return true;
        }
        bool inside(V p,int section)const{
            if(section<0||section>count)return false;
            if(section==0)return fabsf(p.x)<=half.x&&fabsf(p.y)<=half.y&&fabsf(p.z)<=half.z;
            const Segment& s=caps[section-1];
            return closest(s,{p,p,0}).dist2<=sq(s.radius);
        }
        int sectionAt(V p)const{
            for(int i=0;i<=count;++i)if(inside(p,i))return i;
            return -1;
        }
        bool inside(V p)const{return sectionAt(p)>=0;}
    };
    struct Sample {
        Frame grip{};
        AttackMotion motion{};
        unsigned bout=0,swing=0,weapon=0,mesh=0,source=0,target=0;
        School kit=School::Open;
        float remaining=0,floor=0;
        Part parts[Capacity]{};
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
        V moment{}; // angular impulse in kg m²/s
        float seated=0;
    };
    Sample prior{};
    V anchor{},bore{};
    unsigned held=0,pending=0,usedBout=0,usedSwing=0,usedSource=0;
    float age=0,depth=0;
    int tine=0,section=0;
    // The union of both end balls and the finite cylinder is convex.
    // Clip the real last 14 cm of shaft, never a bounding box over a bend.
    static float inCapsule(const Segment& s,V p,V d){
        const V v=s.b-s.a,z=v.unit(),q=p-s.a;
        const float along=dot(q,z),rate=dot(d,z);
        float first=.14f,last=0;
        auto interval=[&](V o,V u,float lo,float hi){
            const float a=dot(u,u),b=dot(o,u),c=dot(o,o)-sq(s.radius);
            if(a<1.e-10f){if(c>0)return;}
            else{
                const float disc=b*b-a*c;
                if(disc<0)return;
                const float root=sqrtf(disc);
                lo=fmaxf(lo,(b-root)/a);hi=fminf(hi,(b+root)/a);
            }
            if(hi>lo){first=fminf(first,lo);last=fmaxf(last,hi);}
        };
        interval(q,d,0,.14f);
        interval(p-s.b,d,0,.14f);
        float lo=0,hi=.14f;
        if(fabsf(rate)>.000001f){
            const float a=along/rate,b=(along-v.len())/rate;
            lo=fmaxf(lo,fminf(a,b));hi=fminf(hi,fmaxf(a,b));
        }else if(along<0||along>v.len())hi=0;
        interval(q-z*along,d-z*rate,lo,hi);
        return fmaxf(0,last-first);
    }
    // Restrict retained pressure to the material entered by this tine.
    static float immersed(const Part& part,V end,V axis,int section=0){
        const V p=part.box.point(end),d=part.box.vector(axis);
        if(section<0||section>part.count)return 0;
        if(section)return inCapsule(part.caps[section-1],p,d);
        float lo=0,hi=.14f;
        auto trim=[&](float at,float along,float radius){
            if(fabsf(along)<.00001f){if(fabsf(at)>radius)hi=0;return;}
            const float a=(at-radius)/along,b=(at+radius)/along;
            lo=fmaxf(lo,fminf(a,b));hi=fminf(hi,fmaxf(a,b));
        };
        trim(p.x,d.x,part.half.x);trim(p.y,d.y,part.half.y);trim(p.z,d.z,part.half.z);
        return fmaxf(0,hi-lo);
    }
    static bool pole(School kit){return kit==School::Hoplomachus||kit==School::Retiarius;}
    static bool loose(const Fighter& f,int site,bool ankle){
        if(site==Arm||site==RightArm)return !ankle&&f.lostArm(site==RightArm);
        if(site!=Leg&&site!=RightLeg)return false;
        if(ankle)return f.ankle&&f.rightFoot==(site==RightLeg);
        return f.lostLeg(site==RightLeg);
    }
    static bool eligible(const Fighter& f){
        return pole(f.school)&&f.hp>0&&!f.headLost&&!f.gear.weaponBroken&&
            f.move==Thrust&&f.swing>0&&f.swingSerial&&f.edgeDriven&&!f.edgeClosed&&
            !f.mounted&&!f.held&&!f.charging&&!f.stun&&!f.knock&&!f.broken&&!f.evading()&&
            !f.trauma.falling()&&f.throwing==Throw::None;
    }
    static bool finite(V v){return std::isfinite(dot(v,v));}
    static bool usable(const Part& p,float floor){
        return p.id&&(p.site==Arm||p.site==RightArm||p.site==Leg||p.site==RightLeg)&&p.mass>=.8f&&p.mass<=12&&
            p.box.valid()&&finite(p.box.origin)&&p.half.x>.02f&&p.half.y>.02f&&p.half.z>.02f&&
            p.half.len()<.8f&&p.velocity.len()<14&&p.spin.len()<28&&p.validShapes()&&p.bottom()>=floor-.018f;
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
    void release(){pending=held=0;age=depth=0;anchor=bore={};tine=section=0;}
    void cut(){release();prior={};} // preserve the spent swing through a pause
    Pull step(const Sample& now,float dt){
        const auto old=prior;
        if(!pole(now.kit)||!(dt>=.001f&&dt<=.0625f)||now.count<0||now.count>Capacity||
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
        bool caught=false;
        if(pending){
            const V tip=weapon.edge(tine).b;
            const V travel=world(now.grip,tip)-world(old.grip,tip);
            if(!window.valid()||dot(travel,now.grip.z)<.30f*dt||travel.len()>fminf(.45f,dt*14)){
                release();return {};
            }
            held=pending;pending=0;caught=true;
        }
        if(!held&&(spent||!window.valid()))return {};
        auto follows=[&](const Part& part){
            const auto* was=old.find(part.id);
            return usable(part,now.floor)&&was&&usable(*was,old.floor)&&was->site==part.site&&
                was->ankle==part.ankle&&part.sameShapes(*was)&&adjacent(was->box,part.box)&&
                (was->half-part.half).len()<.001f&&fabsf(was->mass-part.mass)<.01f;
        };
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
                            section=part.sectionAt(anchor);
                            bore=part.box.vector(now.grip.z);
                            depth=cap(dot(end-world(part.box,anchor),now.grip.z),0,.065f);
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
        const float previous=caught?0:depth;
        const float axial=dot(end-point,now.grip.z);
        if(age<.06f)depth=cap(axial,depth,.093f);
        int touching=0;
        for(int i=0;i<=7;++i)
            touching+=part->inside(part->box.point(end-now.grip.z*(i*.02f)),section);
        if(!touching){release();return {};}
        // A shallow crossing is not yet pinned. Keep only its material
        // coordinate for the next advancing sample in this attack window.
        if(caught&&axial<.008f){
            if(axial<=0){release();return {};}
            pending=held;held=0;return {};
        }
        const V localPin=tip-Up*depth;
        const V target=world(now.grip,localPin);
        const V travel=target-world(old.grip,tip-Up*previous);
        const V speed=travel*(1/dt),error=target-point;
        const Frame& massFrame=part->count?part->principal:part->box;
        const V lever=point-massFrame.origin;
        const V relative=speed-(part->velocity+cross(part->spin,lever));
        const float mass=part->mass;
        age+=dt;
        const float maximum=.273f-.008f*mass+(tine?.046f:0);
        const float gripTime=.048f+(maximum-.048f)*cap((depth-.012f)/.04f);
        if(age>gripTime||travel.len()>.45f||speed.len()>14||relative.len()>13||
           error.len()>.145f||target.z<now.floor+.012f||
           (part->bottom()<now.floor+.016f&&(error.z<-.004f||speed.z<-.08f))){
            release();return {};
        }
        // The shaft supports an increasing fraction of the load as it
        // enters. Keep the original displacement check at the entry too.
        const float seated=cap(fminf(axial,immersed(*part,end,now.grip.z,section)),0,depth);
        if(section&&caught&&seated<.008f){release();return {};}
        const float load=cap((seated-.008f)/.034f);
        const float distance=seated*.70f*load;
        const V local=anchor+bore*distance;
        if(!part->inside(local,section)){release();return {};}
        const V support=world(part->box,local);
        const V offset=target+now.grip.z*distance-support;
        const V move=speed+(now.grip.z-old.grip.z)*(distance/dt);
        const V arm=support-massFrame.origin;
        const V drift=move-(part->velocity+cross(part->spin,arm));
        if(offset.len()>.145f||drift.len()>13){release();return {};}
        // Implicit spring, including effective mass at the loaded point.
        const float damping=86.f*sqrtf(mass)+3500.f*dt;
        const V drive=offset*3500.f+(drift+Up*(9.81f*dt))*damping;
        const V torque=massFrame.vector(cross(arm,drive.unit()));
        const V h=part->half;
        const V inertia=part->count?part->inertia:
            V{sq(h.y)+sq(h.z),sq(h.z)+sq(h.x),sq(h.x)+sq(h.y)}*(mass/3);
        const float spin=sq(torque.x)/inertia.x+sq(torque.y)/inertia.y+sq(torque.z)/inertia.z;
        const float effective=1/(1/mass+spin);
        const float gain=dt/(1+dt*damping/effective);
        const float limit=fminf(470.f,mass*83.f)*dt;
        V impulse=drive.unit()*fminf(drive.len()*gain,limit*(1-.32f*load));
        if(part->bottom()<now.floor+.016f)impulse.z=fmaxf(0,impulse.z);
        // Predict rotation from the point impulse before damping yaw and
        // pitch across the shaft. Keep the free pendulum motion about it.
        const V momentum=massFrame.vector(cross(arm,impulse));
        const V omega=massFrame.vector(part->spin)+V{momentum.x/inertia.x,momentum.y/inertia.y,momentum.z/inertia.z};
        const V axis=massFrame.vector(part->box.x*bore.x+part->box.y*bore.y+part->box.z*bore.z);
        const V desired=massFrame.vector(cross(old.grip.z,now.grip.z))*(1/dt)+
                        cross(axis,massFrame.vector(now.grip.z))*14.f;
        const V relativeSpin=desired-omega;
        const V drag=relativeSpin-axis*dot(relativeSpin,axis);
        V couple=V{drag.x*inertia.x,drag.y*inertia.y,drag.z*inertia.z}*(1-expf(-dt*40*load));
        couple=couple-axis*dot(couple,axis);
        // Two opposing transverse forces share the remaining impulse
        // budget. Their maximum separation is the submerged length.
        const float available=fmaxf(0,limit-impulse.len())*.5f*seated;
        if(couple.len()>available)couple=couple.unit()*available;
        const V moment=massFrame.x*couple.x+massFrame.y*couple.y+massFrame.z*couple.z;
        return {held,support,impulse,caught,moment,seated};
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
            UBoxComponent* Bodies[Hook::Capacity]{};
            for(int I=0;I<Sand::ImpactSite::Count&&Now.count<Hook::Capacity;++I){
                const auto& Wound=Victim.Wounds[I];
                if(Wound.Parent.IsNone()||!Hook::loose(B,I,Wound.Ankle))continue;
                auto* Body=Cast<UBoxComponent>(Wound.Loose.Get());
                if(!Body||Body->GetOwner()!=Victim.Skin->GetOwner()||!Body->IsRegistered()||
                   !Body->IsSimulatingPhysics()||Body->GetAttachParent()||
                   Body->GetCollisionResponseToChannel(ECC_WorldStatic)!=ECR_Block||
                   (Grace>0&&Body==Settling.Get()))continue;
                auto& Part=Now.parts[Now.count];
                Part.id=Body->GetUniqueID();Part.site=I;Part.ankle=Wound.Ankle;
                static_assert(Hook::Part::Limit==FLooseFit::Fit::Limit);
                const auto Shape=FLooseFit::Read(Body);
                Part.half=Shape.half;Part.box=Shape.box;Part.count=Shape.count;
                for(int J=0;J<Shape.count;++J)Part.caps[J]=Shape.caps[J];
                if(Part.count){
                    const auto* BI=Body->GetBodyInstance();
                    if(!BI)continue;
                    Part.principal=FLooseFit::Pose(BI->GetMassSpaceToWorldSpace());
                    Part.inertia=FLooseFit::Metres(BI->GetBodyInertiaTensor()*.01);
                }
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
                    UE_LOG(LogTemp,Display,TEXT("POLE_HOOK catch part=%u swing=%u tine=%d mass=%.2f section=%d"),
                        Pull.id,Now.swing,State.tine,Now.parts[I].mass,State.section);
#endif
                }
                Body->AddImpulseAtLocation(WorldPoint(Pull.impulse),WorldPoint(Pull.point));
                // kg m²/s -> kg cm²/s. Chaos applies its own inertia tensor.
                if(Pull.moment.len()>.000001f)
                    Body->AddAngularImpulseInRadians(WorldPoint(Pull.moment)*100.);
#if !UE_BUILD_SHIPPING
                if(FParse::Param(FCommandLine::Get(),TEXT("ArenaPoleCheck")))
                    UE_LOG(LogTemp,Display,TEXT("POLE_HOOK_LOAD part=%u age_ms=%.1f depth_mm=%.1f seated_mm=%.1f spin=%.2f"),
                        Pull.id,State.age*1000,State.depth*1000,Pull.seated*1000,Now.parts[I].spin.len());
#endif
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
