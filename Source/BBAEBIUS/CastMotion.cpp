#ifndef BBAEBIUS_STRIDE_TEST
#include "CastMotion.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "Misc/CommandLine.h"
#include "ProceduralMeshComponent.h"
#include "TwoBoneIK.h"
#include "ArmClear.h"
#include "Sandal.inl"
#include "GroundPose.inl"
#include "LandingPose.h"
#include "CourtPerformance.h"
#include "PerformancePose.inl"

// Called on the game thread before the network load barrier is released.
void UCastMotion::PrimeMovement(){
    (void)FMeasuredPose::Library();
}

#endif
#include "HitMotion.h"
#include "BossEntrance.h"

// One clock for the authored UE take and its BMC1 overlay. Coordinates are
// world cm except for the rig-local pelvis. Each proxy owns its two anchors.
namespace Sand {
struct StrideWarp {
    struct Support {
        V pin{},offset{};
        bool down=false;
    } feet[2];
    V origin{},face{1,0,0},axis{1,0,0},filtered{},lag{};
    float cycle=0,dt=0,stop=0,speed=0,stride=1.f;
    bool seeded=false,live=false,reverse=false,haveHip=false;

    void step(bool enabled,V root,V forward,PerformanceCue& cue,float pace,float seconds){
        const bool gait=cue.clip==7||cue.clip==9;
        const bool braking=cue.clip<0&&pace<=.12f&&seeded&&stop<.18f;
        if(!enabled||(!gait&&!braking)||!(seconds>0&&seconds<=.1f)){
            *this={};return;
        }
        V delta=root-origin;delta.z=0;
        const float cm=delta.len();
        if(!seeded||cm>fmaxf(45.f,seconds*1050.f)){
            *this={};seeded=true;origin=root;axis=face=forward;
            cycle=cue.phase;return;
        }
        origin=root;face=forward;dt=seconds;live=true;
        stop=braking?stop+dt:0;
        // Measure displacement after the arena and wall constraints. A blocked
        // actor must not keep advancing at the requested run speed.
        speed=fminf(7.2f,.01f*cm/dt);
        if(gait&&cm>.001f){
            const V along=delta*(1/cm);
            const float alignment=dot(face,along);
            if(fabsf(alignment)>.26f)reverse=alignment<0;
            const V goal=along*(reverse?-1.f:1.f);
            const V blend=mix(axis,goal,1-expf(-21*dt));
            axis=blend.len()>.1f?blend.unit():goal;
            // 1.28 m/s walk, 3.28 jog, 6.44 sprint. Blend across clip
            // boundaries without restarting the supporting leg.
            stride=cap(.89f+.31f*speed,1.03f,2.96f);
            cycle+=(reverse?-1.f:1.f)*speed*dt/stride;
            cycle-=floorf(cycle);
        }
        if(gait)cue.phase=cycle;
    }
    V pelvis(V local){
        if(!live)return local;
        // The actor already follows the root. Retain the small weight shift
        // instead of replaying the capture's full horizontal surge twice.
        const float moving=cap(speed/2.f)*(1-cap(stop/.18f));
        local.x*=1-.68f*moving;
        local.z-=moving*2.8f;
        if(!haveHip){lag=filtered=local;haveHip=true;}
        // Two time-based poles attenuate the position seam between clips.
        const float gain=1-expf(-34*dt);
        lag=mix(lag,local,gain);
        filtered=mix(filtered,lag,gain);
        return filtered;
    }
    // A flat landing takes priority over stride length. Clamp in the
    // horizontal plane before IK so an unreachable pin does not lift a boot.
    static V reach(V delta,float length){
        const float horizontal=sqrtf(sq(delta.x)+sq(delta.y));
        const float allowed=sqrtf(fmaxf(0.f,sq(length)-sq(delta.z)));
        if(horizontal<=allowed)return delta;
        const float ratio=allowed/horizontal;
        return {delta.x*ratio,delta.y*ratio,cap(delta.z,-length,length)};
    }
    V correction(int side,V sole,float gap){
        if(!live)return {};
        Support& s=feet[side];
        const float sign=side?1.f:-1.f;
        const V across=face.right();
        const float x=dot(sole-origin,face);
        const float y=dot(sole-origin,across);
        const float fade=1-cap(stop/.18f);
        // Estimate the middle of support from clips 7 and 9. Blend towards
        // a constant-speed backswing only near the floor. Preserve the high
        // knee and the original toe rotation during the airborne arc.
        const float run=cap((speed-1.6f)*.5f);
        const float center=side?.21f-.11f*run:.78f-.15f*run;
        float u=cycle-center;
        u-=floorf(u+.5f);
        const float step=cap(-u*100*stride,-34.f,29.f);
        const float contact=Footing::smooth((10-gap)/8)*Footing::smooth((.45f-fabsf(u))/.15f);
        const float sideways=dot(axis,across);
        const float stagger=sideways*sign*15;
        const V track=axis*(x+(step-x)*contact)+face*stagger;
        const float lane=4-11*sq(sideways);
        V steer=(track-face*x)*(cap(speed/1.1f)*fade);
        // Retain separate foot lanes when facing a target during a strafe.
        steer=steer+across*(sign*fmaxf(0,lane-sign*(y+dot(steer,across))));
        const V nominal=sole+steer;
        if(gap>3.25f||stop>.07f)s.down=false;
        if(!s.down&&gap<1.65f&&stop==0){
            s.pin=nominal+s.offset;
            s.down=true;
        }
        if(s.down){
            V drift=s.pin-nominal;drift.z=0;
            const float range=cap(13.f+speed*2.2f,13.f,26.f);
            s.offset=drift*(range/fmaxf(range,drift.len()));
            s.pin=nominal+s.offset;
        }else s.offset=s.offset*expf(-30*dt);
        V offset=(steer+s.offset)*fade;
        offset=offset+across*(sign*fmaxf(0,lane-1-sign*(y+dot(offset,across))));
        return offset;
    }
};
// A held attack keeps its own take and contact time. Only the leg layer
// advances with ground displacement, including an NPC's short forward burst.
struct AttackSteps {
    StrideWarp travel;
    Footing::Foot contact[2];
    float weight=0,gait=0,returnTime=0;
    V previousHeel[2]{};
    bool history=false;
    bool fresh=false,launch=false,driving=false;
    // CP04 has no Stance field. On A's foot-action branch, its grounded
    // crouch, slide, jump and landing already own both knee targets.
    template<class Ground> static bool reserved(const Ground&,long){return false;}
    template<class Ground> static auto reserved(const Ground& frame,int)->decltype(frame.Stance.drop()>0){
        return frame.InAir||frame.Stance.jump>0||frame.Stance.drop()>0;
    }
    static bool strike(int take){return take>=4&&take<=6;}
    static float style(float speed){
        return cap((speed-1.25f)/1.45f)+cap((speed-3.25f)/1.5f);
    }
    static float phase(float x){return x-floorf(x);}
    float sample(int take)const{
        // Match the right support in the three source takes to one clock.
        return phase(travel.cycle+(take==1?.23f:take==2?.11f:.075f));
    }
    void step(bool grounded,const BodyReaction& body,int take,int previous,float blend,
              const StrideWarp& ordinary,V root,V face,float dt){
        fresh=launch=history=false;
        if(!grounded||!body.active||body.low||body.oneLeg||body.reaction.active||
           !body.support.usable[0].sole||!body.support.usable[1].sole||
           take<0||take>7||(previous>7&&blend<.999f)||!(dt>0&&dt<=.1f)){
            *this={};return;
        }
        const bool attacking=strike(take);
        returnTime=attacking?0.f:returnTime+dt;
        if(!attacking&&weight<=0){
            travel=ordinary;
            if(!travel.seeded){travel.seeded=true;travel.origin=root;travel.face=travel.axis=face;}
            gait=style(travel.speed);
            return;
        }
        const bool entering=weight<=0&&travel.live&&travel.speed>.12f;
        // Drive a private cue. Measured.Update and the blade still receive
        // the real attack clip, including its release window and return.
        PerformanceCue drive{7,travel.cycle,1.f};
        const float cycle=travel.cycle;
        travel.step(true,root,face,drive,1.f,dt);
        if(!travel.live){weight=0;return;}
        const float speed=travel.speed;
        if(speed>.055f){
            // Shorten cross-steps to keep the inside foot in its lane.
            if(dot(travel.axis,face)<-.26f)travel.axis=travel.axis*(-1);
            const float lateral=dot(travel.axis,face.right());
            travel.stride=fmaxf(speed/2.65f,travel.stride*(1.f-.34f*sq(lateral)));
            travel.cycle=phase(cycle+(travel.reverse?-1.f:1.f)*speed*dt/travel.stride);
        }
        driving=attacking&&speed>.58f;
        float target=attacking?Footing::smooth((speed-.055f)/.58f):0.f;
        // The ordinary take starts again at phase zero. Close the distance
        // to its supporting foot before dissolving the lower-body layer.
        if(!attacking&&weight>.99f&&returnTime<.55f&&speed>.58f&&
           take>=1&&take<=3&&ordinary.seeded){
            const float sign=travel.reverse?-1.f:1.f;
            const float delta=phase(sign*(ordinary.cycle-travel.cycle));
            if(delta>.04f&&delta<.95f){
                const float extra=fminf(delta,.48f*speed*dt/travel.stride);
                travel.cycle=phase(travel.cycle+sign*extra);
                travel.stride/=1.48f;
                target=1.f;
            }
        }
        fresh=weight<=0&&target>0;
        launch=fresh&&!entering;
        if(fresh){
            for(auto& sole:contact)sole={};
            for(auto& foot:travel.feet)foot={};
        }
        if(speed>.055f){
            gait=launch?style(speed):gait+(style(speed)-gait)*(1-expf(-17.f*dt));
        }
        if(entering&&fresh)weight=target;
        weight+=cap(target-weight,-dt*(attacking?9.f:6.f),dt*13.f);
    }
    float supportPhase(int side)const{
        const float u=travel.cycle-(side?.21f:.71f);
        return u-floorf(u+.5f);
    }
    // A short lunge can start several frames after the wind-up. Reuse the
    // last planted heel on launch, including the 1.9 cm heel-to-tread offset.
    void observe(V first,V second){
        previousHeel[0]=first;previousHeel[1]=second;history=true;
        if(!fresh)return;
        if(launch){
            const float lift=first.z-second.z;
            const int hold=fabsf(lift)>1.6f?int(lift>0):int(dot(second-first,travel.axis)>0);
            const float forward=dot(previousHeel[hold]-travel.origin,travel.axis);
            travel.cycle=phase((hold?.21f:.71f)-cap(forward/(travel.stride*100),-.10f,.18f));
        }
        for(int i=0;i<2;i++)if(fabsf(supportPhase(i))<.245f&&previousHeel[i].z<travel.origin.z+3.4f){
            auto& support=travel.feet[i];
            support.down=true;support.pin=previousHeel[i]+travel.face*1.9f;
            support.pin.z=travel.origin.z;
        }
    }
    V soften(int side,V heel)const{
        if(!history)return {};
        V delta=previousHeel[side]-heel;
        delta.z=0;
        const float limit=(480.f+155.f*travel.speed)*travel.dt;
        const float distance=delta.len();
        V offset=distance>limit?delta*(1-limit/distance):V{};
        // Even a sudden turn to face the strike must not swap the feet.
        if(driving){
            const V across=travel.face.right();
            const float sign=side?1.f:-1.f;
            const float lane=sign*dot(heel+offset-travel.origin,across);
            offset=offset+across*(sign*fmaxf(0,6.f-lane));
        }
        return offset;
    }
    // Keep a support foot under the actor through the short flight in a
    // run. Pressure on gravel is still resolved by Footing at the new point.
    float settle(int side,float gap)const{
        const float onGround=Footing::smooth((.345f-fabsf(supportPhase(side)))/.095f);
        return fmaxf(0.f,gap-.18f)*onGround;
    }
    // The heel and forefoot marks do not include the rolled edge of the
    // sandal. Check the lower edge of each row after blending both ankles.
    float soleAdjust(int side,float height,float rise,float bank,bool flat)const{
        using Sole=Footing::Sole;
        const int column=bank>0?0:Sole::Cols-1;
        float floor=1000;
        for(int row=0;row<Sole::Rows;row++){
            const float x=Sole::x(row),y=Sole::y(row,column,side?1.f:-1.f);
            floor=fminf(floor,height+x*rise+y*bank+Sole::curve(x));
        }
        if(floor<-.32f)return -.32f-floor;
        if(flat&&floor>1.25f&&fabsf(supportPhase(side))<=.25f)
            return -fminf(floor-1.25f,3.f*weight);
        return 0;
    }
    V steer(int side,V base,float gap){
        auto& s=travel.feet[side];
        const V across=travel.face.right();
        const float sign=side?1.f:-1.f;
        const float lateral=dot(travel.axis,across);
        const float x=dot(base-travel.origin,travel.face);
        const float u=supportPhase(side);
        const float step=cap(-u*travel.stride*100,-36.f,33.f);
        const float support=Footing::smooth((12-gap)/9)*Footing::smooth((.44f-fabsf(u))/.13f);
        const float forward=x+(step-x)*support;
        const V nominal=travel.origin+travel.axis*forward+across*(sign*(13+10*sq(lateral)))+
            travel.face*(sign*lateral*10.f);
        if(gap>3.5f)s.down=false;
        if(!s.down&&gap<1.9f){s.pin=nominal+s.offset;s.down=true;}
        if(s.down){
            const V drift=s.pin-nominal;
            s.offset=drift*(23.f/fmaxf(23.f,drift.len()));
            s.pin=nominal+s.offset;
        }else s.offset=s.offset*expf(-30*travel.dt);
        V end=nominal+s.offset;
        end=end+across*(sign*fmaxf(0,6.f-sign*dot(end-travel.origin,across)));
        return end-base;
    }
};
// Reuse the existing saddle, impact and recovery clocks. No live fighter
// access or separate fall timer is needed on the animation worker.
struct SaddleAction {
    bool wasSeated=false,ejected=false,lifted=false;
    int sequence=0;
    float strike=0,peel=0,twist=0,fold[2]={},reach[2]={};
    static float ease(float t){t=cap(t);return t*t*(3-2*t);}
    void step(const BodyReaction& body,float seat,float rootCm,float descent,
              int take,float phase,float brace,float recovery){
        strike=peel=twist=0;
        for(int i=0;i<2;++i)fold[i]=reach[i]=0;
        const bool leaving=wasSeated&&seat<=.5f;
        wasSeated=seat>.5f;
        if(!body.active||wasSeated||!body.low||!body.sequence){
            sequence=0;ejected=lifted=false;
            // Portrait24 slots Cut, Lunge, Heavy, with their authored
            // contact frames. The gait and rein arms stay free on idle.
            if(body.active&&wasSeated&&take>=4&&take<=6){
                const float impact=take==6?11.f/24:8.f/17;
                strike=ease((phase-.04f)/(impact-.04f))*ease((.89f-phase)/(.89f-impact))*(1-cap(brace));
            }
            return;
        }
        if(sequence!=body.sequence){
            sequence=body.sequence;ejected=leaving;lifted=false;
        }
        // A gallop throw lifts only the root. The ordinary knockdown stays
        // at sand height, and the bridge is 360 cm above this plane.
        if(!body.support.grounded&&rootCm>1&&rootCm<105)lifted=true;
        if(!landing()||body.support.grounded)return;
        const float side=body.support.orientation==4?-1.f:1.f;
        const float free=1-.68f*cap(recovery);
        peel=ejected?1-ease((descent-.02f)/.43f):0;
        for(int i=0;i<2;++i){
            const float bias=(i?1.f:-1.f)*side;
            const auto& limb=body.support.usable[i];
            const float load=cap(body.buckle[i]/.52f)*free;
            if(limb.knee)fold[i]=load*(.71f+.22f*bias);
            if(limb.palm)reach[i]=load*(.60f-.17f*bias);
        }
        twist=side*.5f*(fold[0]+fold[1]);
    }
    bool landing()const{return ejected||lifted;}
    // The recorded get-up uses a bare palm under the pelvis. Move the grip
    // of the held round shield, not the mesh. All positions are model cm.
    struct Lift {V bend{},wrist{};};
    bool shield(const BodyReaction& body,float capture,V shoulder,V elbow,V wrist,V grip,
                V pelvis,V chest,V knee,V boot,Lift& result)const{
        const auto& left=body.support.usable[0];
        if(!landing()||!body.active||!body.low||!body.shieldArm||!left.palm||!left.knee||
           !left.sole||body.leftHeight!=28.f||body.settled>0||!(capture>.05f))return false;
        const V out=V{.49f,-1,0}.unit(),across=out.right(); // Armory's unbraced normal
        const V safeGrip=grip+Up*fmaxf(0,42-grip.z);
        float push=0;
        auto clear=[&](V site,float margin){
            const auto delta=safeGrip-site;
            // 35 cm rim. Ease out the constraint as the rim passes a joint.
            const float radius=std::hypot(delta.z,dot(delta,across));
            push=fmaxf(push,(margin-dot(delta,out))*ease((35+margin+14-radius)/21));
        };
        clear(pelvis,24);clear(chest,26);clear(shoulder,8);clear(knee,19);clear(boot,15);
        const V shift=(safeGrip-grip+out*push)*ease((capture-.05f)/.60f);
        if(!(shift.len()>.01f))return false;
        const float range=(elbow-shoulder).len()+(wrist-elbow).len()-.3f;
        if(!(range>2&&range<170))return false;
        const V desired=wrist+shift;
        V target=desired;
        // Project the requested wrist into the two-link reach without
        // sacrificing ground or knee clearance on an extended arm.
        for(int i=0;i<4;++i){
            const V delta=target-shoulder;
            if(delta.len()<=range)break;
            target=shoulder+delta.unit()*range;
            if(i<3){
                target=target+out*fmaxf(0,dot(desired-target,out));
                target.z=fmaxf(target.z,fminf(desired.z,40-grip.z+wrist.z));
            }
        }
        // Transport the captured elbow pole with the shortest wrist arc.
        // Projecting the old pole onto the new bend plane flips the elbow
        // during the cross-body roll in the side landing take.
        const V old=(wrist-shoulder).unit(),aim=(target-shoulder).unit();
        const V axis=cross(old,aim);
        const float denominator=1+dot(old,aim);
        if(!(denominator>.001f&&old.len()>.9f&&aim.len()>.9f))return false;
        const V before=elbow-shoulder;
        const V bend=before+cross(axis,before)+cross(axis,cross(axis,before))*(1/denominator);
        result={shoulder+bend,target};
        return true;
    }
    // Sole coordinates in cm. The tread is linear across each row, so
    // its two outer vertices suffice even when the boot rolls on its side.
    static float bootLift(float bottom,float rise,float bank,float normal,float outside){
        using Shoe=Footing::Sole;
        float low=1000;
        for(int row=0;row<Shoe::Rows;++row){
            const float x=Shoe::x(row);
            const float y=Shoe::y(row,bank<0?Shoe::Cols-1:0,outside);
            low=fminf(low,bottom+x*rise+y*bank+Shoe::curve(x)*normal);
        }
        return cap(.25f-low,0,16);
    }
};

// Right arm only. The proxy receives the current cue directly, including a
// cancel, even if the captured overlay is still fading out or unavailable.
struct CrawlArm {
    V goal{}; // model-space centimetres
    bool active=false;
    static CrawlArm sample(const PerformanceCue& cue,bool grounded,bool shieldArm){
        if(!grounded||!cue.crawlStrike||!(cue.phase>=0&&cue.phase<=1)||
           (cue.attack!=AttackMotion::Line::Low&&cue.attack!=AttackMotion::Line::Point))return {};
        const float u=cue.phase;
        const V home{46.f,shieldArm?25.f:15.25f,12.f};
        const bool point=cue.attack==AttackMotion::Line::Point;
        const V wind=point?V{55,36,25}:V{62,8,27};
        const V release=point?V{91,21,24}:V{69,48,26};
        const float prepare=point?.185f:.24f,finish=point?.535f:.72f;
        const float t=smooth((u-prepare)/(finish-prepare));
        V path=mix(wind,release,t);
        if(!point)path=path+V{18,0,2}*(4*t*(1-t));
        path.x-=cap(cue.weak)*6+cap(cue.kick)*4;
        const float weight=smooth(u/prepare)*smooth((1-u)/(1-finish));
        return {mix(home,path,weight),true};
    }

    // Exact link lengths. Use the conventional outward elbow pole, then
    // rotate it on its feasible circle if that bend would be below the floor.
    bool solve(V shoulder,float a,float b,V& elbow,V& wrist)const{
        if(!active||!(a>=1&&a<100&&b>=1&&b<100))return false;
        const V offset=goal-shoulder;
        const float distance=offset.len();
        if(!(distance>.001f&&distance<500))return false;
        const float d=cap(distance,fabsf(a-b)+.1f,a+b-.15f);
        const V n=offset*(1/distance);
        const float x=(d*d+a*a-b*b)/(2*d);
        const V centre=shoulder+n*x;
        const float radius=sqrtf(fmaxf(0,a*a-x*x));
        const V preferred{-.46f,1,-.27f};
        V pole=preferred-n*dot(preferred,n);
        const V rise=Up-n*n.z;
        if(pole.len()<.001f)pole=rise;
        pole=pole.unit();
        if(centre.z+pole.z*radius<7.1f&&rise.len()>.001f&&radius>.001f){
            const V vertical=rise.unit();
            V side=pole-vertical*dot(pole,vertical);
            if(side.len()<.001f)side=cross(Up,n);
            const float up=cap((7.1f-centre.z)/(radius*rise.len()),-1,1);
            pole=vertical*up+side.unit()*sqrtf(fmaxf(0,1-up*up));
        }
        wrist=d==distance?goal:shoulder+n*d;
        elbow=centre+pole*radius;
        return true;
    }
private:
    static float smooth(float t){t=cap(t);return t*t*(3-2*t);}
};
// Pose->Takes uses EAct::Hurt (9), independent of the BMC1 clip IDs.
// Keep the original take when a flinch reaches full mix. On its way out,
// reconstruct the same weighted pose before blending to the new action.
struct HurtBlend {
    static constexpr int Hurt=9;
    int base=-1;
    float at=0,mask[18]{},lower=1;
    bool entering=false,leaving=false;

    void step(const HitMotion& hit,int current,int previous,float from,float mix,float dt,float phase){
        if(!hit.active||!(mix>=0&&mix<=1)||!(from>=0&&std::isfinite(from))||
           !(dt>=0&&dt<=.125f)||!(phase>=0&&phase<=1)){
            clear();return;
        }
        if(current==Hurt&&previous>=0&&previous<=7){
            const bool continuing=entering&&previous==base;
            base=previous;at=from;entering=true;leaving=false;
            // Interrupted cuts can end far from the guard. Start their
            // return sooner and spread it across the existing .36 s take.
            const bool cut=base>=4&&base<=6;
            const float start=cut?.10f:.42f;
            const float u=cap((phase-start)/(1-start));
            const float settle=u*(.4f+.6f*u*(3-2*u))*(cut?.88f:.90f);
            // Allow the shield to tilt first. Ease the reach over .24 s
            // instead of dragging a fully extended arm down in .12 s.
            auto ease=[](float x){x=cap(x);return x*x*(3-2*x);};
            const float hold=.85f*ease(u*(.25f+.75f*u));
            lower=hit.arm&&hit.side==0?ease(phase*1.5f)/fmaxf(.000001f,ease(phase*3)):1.f;
            for(int id=1;id<=18;++id){
                float target=hit.weight(id);
                // The other arm inherits the pelvis and spine rotations too.
                // Retain its own keys through the short recoil.
                if(hit.arm&&id==2)target*=.52f;
                const bool opposite=hit.arm&&((hit.side==0&&id>=5&&id<=8)||
                                               (hit.side==1&&id>=12&&id<=15));
                if(opposite)target*=.30f;
                if(id==1||(id>=9&&id<=11)||id>=16)target*=.43f;
                target*=cut?.33f:.70f;
                const bool protect=opposite||(hit.arm&&id<=2);
                target+=(1-target)*(protect?hold:settle);
                float& value=mask[id-1];
                value=continuing?value+cap(target-value,-dt*7,dt*7):target;
            }
        }else if(previous==Hurt&&current>=0&&current<=7&&base>=0&&mix<1){
            entering=false;leaving=true;
            lower=fminf(1,lower+dt*7);
        }else clear();
    }
    void clear(){base=-1;lower=1;entering=leaving=false;}
    float weight(int id)const{
        return base>=0&&id>=1&&id<=18?mask[id-1]:1.f;
    }
};

// All positions are component-space cm. Solve about the captured bend
// plane, without stretching a segment or changing the hand/sole rotation.
struct HitLimb {
    V joint{},end{};
    static V handOffset(const HitMotion::Hand& hand,int side,V wrist){
        const float room=cap((wrist.z-61.f)/18.f);
        return {-hand.back,(side?1.f:-1.f)*hand.out,
                -hand.down*(hand.down>0?room:1.f)};
    }
    bool solve(V original,V hinge,V tip,V root,V goal,V fallback,float bias=0){
        const V upper=hinge-original,lower=tip-hinge;
        const float a=upper.len(),b=lower.len(),span=(goal-root).len();
        if(!(a>1&&b>1&&a<150&&b<150&&span>.001f&&span<400))return false;
        const V line=(goal-root)*(1/span),was=(tip-original).unit();
        const float d=cap(span,fabsf(a-b)+.001f,a+b);
        const float x=(d*d+a*a-b*b)/(2*d);
        V pole=upper-was*dot(upper,was);
        pole=pole-line*dot(pole,line);
        V safe=fallback-line*dot(fallback,line);
        if(pole.len()<.05f)pole=safe;
        if(!(pole.len()>.001f))return false;
        const V bend=(pole.unit()+safe.unit()*cap(bias,0,.5f)).unit();
        joint=root+line*x+bend*sqrtf(fmaxf(0,a*a-x*x));
        end=root+line*d;
        return std::isfinite(joint.len())&&std::isfinite(end.len());
    }
};

// Component-space centimetres, as in Reach. Keep the socket's palm on the
// equipment pivot. Move the elbow only as far as the two link lengths allow.
struct GripFit {
    V joint{},end{},axis{},palm{};
    float sweep=0,roll=0;
    bool ready=false;
    static V turn(V v,V n,float a){
        const float c=cosf(a);
        return v*c+cross(n,v)*sinf(a)+n*(dot(n,v)*(1-c));
    }
    V apply(V v)const{return turn(turn(v,axis,sweep),palm,roll);}
    static float room(V palm,V offhand,V axis){
        // C08a/C09a take the opposite wrist as input. Include the hand
        // radius, the sica's bend, the widest head and the trident tines.
        const V d=offhand-palm;
        const float u=dot(d,axis);
        const auto gap=[&](float from,float to){return (d-axis*cap(u,from,to)).len();};
        const float clearance=fminf(fminf(gap(0,190)-10,gap(46,71)-17),
                                    fminf(gap(68,95)-35,gap(146,172)-21));
        // A palm radius under 10 cm and 1.48 rad of turn move the wrist by
        // at most 14.8*weight cm. Smoothstep(x) <= 1.125*x on [0,1].
        const float t=cap(clearance/20);
        return t*t*(3-2*t);
    }
    static GripFit place(V shoulder,V elbow,V wrist,V offset,V axis,float desired){
        const V upper=elbow-shoulder,lower=wrist-elbow,reach=wrist-shoulder;
        const float a=upper.len(),b=lower.len(),span=reach.len(),radius=offset.len();
        if(!(a>12&&a<52&&b>12&&b<52&&span>1&&span<=a+b+.001f&&
             radius>7&&radius<10&&axis.len()>.99f&&axis.len()<1.01f&&desired>0&&desired<=1.48f))return {};
        axis=axis.unit();
        const V old=reach.unit(),pole=upper-old*dot(upper,old),fore=lower.unit(),p=offset.unit();
        if(pole.len()<.01f)return {};
        const V side=pole.unit();
        const float minDot=fminf(.50f,dot(p,fore)-.001f);
        GripFit best{elbow,wrist,axis,p};
        const auto tryAngle=[&](float t){
            const V palm=turn(p,axis,t);
            const V end=wrist+offset-palm*radius;
            const float d=(end-shoulder).len();
            if(!(d>fabsf(a-b)+.01f&&d<a+b-.001f&&(end-wrist).len()<=radius))return false;
            const V dir=(end-shoulder).unit();
            const float den=1+dot(dir,old);
            if(den<.01f)return false;
            // Parallel transport the captured bend as the reach changes.
            const V bend=(side-(old+dir)*(dot(dir,side)/den)).unit();
            const float x=(a*a-b*b+d*d)/(2*d);
            const float r=sqrtf(fmaxf(0,a*a-x*x));
            const V arc=cross(dir,bend),start=shoulder+dir*x+bend*r;
            // Near the wrist limit use up to 3 cm of the remaining elbow
            // travel to reduce wrist flexion, on the same two-link circle.
            const float need=cap((minDot+.18f-dot(palm,(end-start).unit()))/.22f);
            const float travel=cap(6-(start-elbow).len(),0,3)*cap(t*2)*need;
            const float bias=cap(-dot(arc,palm)*1.8f,-1,1)*cap(travel/fmaxf(1,r),0,.4f);
            const V joint=shoulder+dir*x+(bend*cosf(bias)+arc*sinf(bias))*r;
            if(!((joint-elbow).len()<=6.f&&dot(palm,(end-joint).unit())>=minDot))return false;
            best={joint,end,axis,palm,t};
            return true;
        };
        if(!tryAngle(desired)){
            float lo=0,hi=desired;
            for(int i=0;i<8;++i){
                const float mid=(lo+hi)*.5f;
                if(tryAngle(mid))lo=mid;
                else hi=mid;
            }
        }
        best.ready=best.sweep>.0001f;
        return best;
    }
    static GripFit fit(V shoulder,V elbow,V wrist,V offset,V fingers,V target,float weight,bool braced=false){
        if(!(weight>0&&weight<=1&&fingers.len()>.99f&&fingers.len()<1.01f&&
             target.len()>.99f&&target.len()<1.01f))return {};
        const V fore=(wrist-elbow).unit(),p=offset.unit();
        fingers=fingers.unit();target=target.unit();
        const V across=cross(fingers,target);
        const float sine=across.len(),cosine=dot(fingers,target);
        if(!(sine>.0001f&&cosine>-.98f))return {};
        weight*=cap((cosine+.98f)/.12f);
        const V normal=across.unit();
        // A turn toward the haft leaves a free roll around it. Bias this
        // roll toward the forearm. It vanishes at a parallel projection.
        const float angle=atan2f(sine,cosine);
        const V aligned=turn(p,normal,angle);
        const V guide=mix(fore,p,.30f);
        const float along=dot(aligned,guide)-dot(aligned,target)*dot(guide,target);
        // Facing across the guard, spend more of the same angular budget
        // on forearm roll. Ease through zero even for opposite projections.
        const float opposed=braced?cap(-2*along):0,bound=1+.45f*opposed;
        const float rollToArm=atan2f(dot(target,cross(aligned,guide)),fmaxf(braced?.25f:.20f,along));
        const float twist=cap(rollToArm*(1+opposed),-bound,bound)*cap(angle*1.5f);
        const float sc=sinf(.5f*angle),cc=cosf(.5f*angle),st=sinf(.5f*twist),ct=cosf(.5f*twist);
        const V spin=normal*(sc*ct)+target*(st*cc)+cross(target,normal)*(st*sc);
        if(spin.len()<=.0001f)return {};
        const V axis=spin.unit();
        const float limit=1.48f*weight;
        const float desired=fminf(limit,2*atan2f(spin.len(),ct*cc)*weight);
        GripFit best=place(shoulder,elbow,wrist,offset,axis,desired);
        best.finish(fingers,target,weight,1.25f);
        return best;
    }
    // Roll about the palm radius leaves all three joint centres in place.
    void finish(V fingers,V target,float weight,float gain){
        if(!(palm.len()>.99f&&weight>0&&weight<=1&&gain>0&&sweep<=1.48f*weight))return;
        const float budget=fminf(1.48f*weight-sweep,.70f*weight);
        const V aim=turn(fingers,axis,sweep);
        roll=cap(gain*weight*dot(palm,cross(aim,target)),-budget,budget);
        ready=sweep+fabsf(roll)>.0001f;
    }
    // The palm is now fixed. The remaining degree of freedom is rotation
    // about shoulder -> wrist. Bring a flared elbow in without pulling the
    // shoulder inward or moving either end of the chain.
    void tuck(V shoulder,V elbow,V wrist,V offset,float side){
        const float a=(elbow-shoulder).len(),b=(wrist-elbow).len();
        if(!(a>12&&a<52&&b>12&&b<52&&offset.len()>7&&offset.len()<10))return;
        const V before=ready?joint:elbow,tip=ready?end:wrist,p=ready?palm:offset.unit();
        const float wide=cap((side*(before.y-shoulder.y)-10)/7);
        const float travel=cap(6-(before-elbow).len(),0,4.5f);
        if(!(wide*travel>.001f&&(tip-shoulder).len()>1))return;
        const V line=(tip-shoulder).unit(),base=shoulder+line*dot(line,before-shoulder);
        const V pole=before-base;
        if(pole.len()<.1f)return;
        const float pull=cap(-side*cross(line,pole.unit()).y*1.5f,-1,1);
        const float minDot=fminf(.5f,dot(p,(tip-before).unit())-.0001f);
        const float bias=cap(travel*wide*pull/pole.len(),-.30f,.30f);
        if(fabsf(bias)<=.001f)return;
        const auto canBend=[&](float t){
            const V next=base+turn(pole,line,bias*t);
            if(side*(next.y-before.y)>=0||dot(p,(tip-next).unit())<minDot)return false;
            if(!ready){axis=palm=p;end=tip;sweep=roll=0;}
            joint=next;ready=true;
            return true;
        };
        if(canBend(1))return;
        float lo=0,hi=1;
        for(int i=0;i<6;++i){
            const float mid=.5f*(lo+hi);
            if(canBend(mid))lo=mid;
            else hi=mid;
        }
    }
    static bool shortTower(float halfHeight){
        // towerShield(false) has a 49 cm half-height, 50.38 including the lip.
        return halfHeight>=49&&halfHeight<51;
    }
    // The palm and the wrist (including the anti-snag limit) are final.
    // Only swivel the elbow on the shoulder-to-wrist circle. Positive depth
    // runs from the grip towards the opponent, in component centimetres.
    void shelter(V shoulder,V elbow,V wrist,V offset,V normal,float halfHeight,V rimTravel={}){
        const V from=ready?joint:elbow,tip=ready?end:wrist;
        if(!(halfHeight>20&&halfHeight<65&&normal.len()>.99f&&normal.len()<1.01f&&
             offset.len()>7&&offset.len()<10))return;
        const V span=tip-shoulder,grip=wrist+offset;
        const float upper=(from-shoulder).len(),lower=(tip-from).len();
        if(!(span.len()>1&&upper>12&&upper<52&&lower>12&&lower<52))return;
        normal=normal.unit();
        // Harness::shieldArm has its widest band 38% down the forearm.
        // At radius 29 the back of a 35 cm round board leaves 7.2 cm,
        // the compressed parma 5 cm. The tall guard curls along its sides.
        const float band=.38f,outer=7.732f;
        const float back=halfHeight<30?5.f:halfHeight<42?7.2f:6.f;
        const float hand=dot(tip-grip,normal);
        // The elbow can reach the rim even when the cuff is well clear.
        // Round rim starts at 5 cm. The tower's 1.4 cm lip curls back
        // from 3 cm. Keep a 7 cm elbow envelope behind that edge.
        const float rim=halfHeight<42?5.f:1.6f;
        // Allow for a rolled rim and the brass strap fasteners. The round
        // board has a 5 mm rear rivet in addition to the curved wood.
        const float margin=halfHeight>=30&&halfHeight<42?.9f:.4f;
        // During guard release a moving side lip can reach the forearm one
        // update before the next pose. Only allow motion towards the arm to
        // tighten the existing plane, never relax the current clearance.
        // The 33 cm board meets a narrower section of skin (5.84 cm).
        const float travel=dot(from-grip,rimTravel);
        const float spare=7.f+margin-5.9f;
        float approach=cap(travel-spare,0,2.6f);
        if(shortTower(halfHeight)&&travel>0){
            // The 29.5 cm edge crosses 13-21% of the link from the elbow.
            // Use that section's travel for small turns to avoid lifting
            // the shoulder plates. On fast sweeps the cuff can hit the
            // panel too. Blend back to the full lever, keeping 2 mm in
            // reserve and bounding extra depth at 5 cm for slow frames.
            const float edge=dot((from-grip)*.83f+(tip-grip)*.17f,rimTravel);
            constexpr float bound=5.f;
            const float full=cap((travel-spare)/(bound-spare));
            approach=cap(edge+(travel-edge)*full-.2f,0,bound);
        }
        const float limit=fminf(rim-7.f-margin,(back-margin-outer-band*hand)/(1-band))-approach;
        const float depth=dot(from-grip,normal);
        if(!(depth>limit))return;
        const V line=span.unit(),base=shoulder+line*dot(line,from-shoulder);
        const V pole=from-base,side=cross(line,pole);
        const float x=dot(pole,normal),y=dot(side,normal);
        const float radius=sqrtf(x*x+y*y);
        if(!(radius>.1f))return;
        // Project the first contact with the back plane onto the circle.
        // Stop at the nearest reachable point for an extended arm.
        const float arc=atan2f(fabsf(y),-x);
        const float remaining=acosf(cap((dot(base-grip,normal)-limit)/radius,-1,1));
        const float turnBy=cap(arc-remaining,0,1.32f)*(y>0?-1.f:1.f);
        const V next=base+pole*cosf(turnBy)+side*sinf(turnBy);
        if(!(dot(next-from,normal)<-.0001f))return;
        if(!ready){axis=palm=offset.unit();end=tip;sweep=roll=0;}
        joint=next;ready=true;
    }
};
// The game thread owns the attached components. Only this small value crosses
// into Evaluate. The contact frame and the shield normal stay with Weapons.
struct MaceReach {
    float lift=0,twist=0,lean=0;
    V wrist{},axis{};
    static MaceReach sample(const PerformanceCue& cue){
        if(cue.attack!=AttackMotion::Line::Down||cue.crawlStrike||
           !(cue.maceDraw>0&&cue.maceDraw<=1&&cue.maceAxis.len()>.99f&&cue.maceAxis.len()<1.01f))return {};
        const float u=cue.maceDraw;
        // Wind from the chest. Lead with the elbow, drawing the wrist
        // inward only near the crown so the head passes outside the ear.
        return {u,.49f*u,-.134f*u,
                {24-23*u,51-13*u,157+19*u-4*cap(cue.weak)},cue.maceAxis.unit()};
    }
};
struct GripAim {
    V offset{},axis{};
    float weight=0;
    bool cutting=false,braced=false,guardReturn=false;
    V normal{};
    float halfHeight=0;
    V rimTravel{};
    bool walkingShield=false,raising=false;
    V carryFace{};
    // In the board's width/depth plane, test the nearest point on each
    // strip of towerShield(false). Mirror the other half. The four-layer
    // cap extends 18.8922 cm from the shoulder, the rim 1.4 cm from the
    // wood. The same allowance covers the rolled ends and brass straps.
    static bool clearCap(float across,float depth){
        if(depth>0)return false;
        const float y=fabsf(across),pitch=29.5f/8;
        float z=14.4f;
        for(int i=0;i<8;++i){
            const float next=14.4f-11.4f*sq((i+1)*.125f);
            const float dy=y-i*pitch,dz=depth-z,slope=next-z;
            const float f=cap((dy*pitch+dz*slope)/(sq(pitch)+sq(slope)));
            if(sq(dy-f*pitch)+sq(dz-f*slope)<sq(19.f+1.4f))return false;
            z=next;
        }
        return true;
    }
    // During approach the handle can bring the whole board inside the
    // shoulder plate even at constant yaw. Pivot the forearm about the
    // elbow, keeping the upper arm, hand orientation and socket offset.
    V carry(V shoulder,V elbow,V wrist,V grip)const{
        const V n=carryFace;
        const float reach=(wrist-grip).len();
        if(!(dot(n,n)>.99f&&reach>7&&reach<10))return {};
        const V fore=wrist-elbow,side=cross(n,Up);
        const float length=fore.len(),h=dot(fore,n);
        if(!(length>12&&length<52&&fabsf(h)<.96f*length))return {};
        const float across=dot(shoulder-grip,side),back=dot(shoulder-grip,n);
        // Preserve the elbow and cuff allowances from shelter as the guard
        // unwinds. The cuff is 38% of the way from the elbow to the wrist.
        const float rim=dot(elbow-grip,n)+5.8f;
        const float cuff=dot(elbow-grip,n)+.38f*h+2.14f;
        const float lower=fmaxf(0,fmaxf(rim,cuff));
        if(lower<=0&&clearCap(across,back))return {};
        const float span=sqrtf(sq(length)-sq(h));
        const V tangent=(fore-n*h)*(1/span);
        const float rate=dot(tangent,side);
        const float bound=length*sinf(fminf(1.38f,asinf(h/length)+.42f));
        float lo=fminf(bound,h+lower),hi=bound;
        // The wrist follows a circle. Update the lateral distance too so
        // the high part of the curved board can pass in front of the cap.
        for(int i=0;i<10&&hi-lo>.01f;++i){
            const float mid=.5f*(lo+hi);
            const float lateral=sqrtf(sq(length)-sq(mid))-span;
            if(clearCap(across-rate*lateral,back-(mid-h)))hi=mid;
            else lo=mid;
        }
        if(!(hi>h))return {};
        return n*(hi-h)+tangent*(sqrtf(sq(length)-sq(hi))-span);
    }
    void trackRim(const GripAim& last,int current,int previous,float blend,float brace,float dt){
        // A missing, changed or abruptly reoriented board breaks the arc.
        rimTravel={};
        carryFace={};
        if(walkingShield&&GripFit::shortTower(halfHeight)&&dt>0&&dt<=.05f&&brace>=0&&brace<=1){
            // The component still has the previous displayed yaw. Use
            // Performer's guard rates and the same facing as Weapons.
            auto face=[](float t){return V{.49f+.51f*t,-1.f+.85f*t,0}.unit();};
            if(dot(normal,face(brace))>.99f)carryFace=face(cap(brace+(raising?18.f:-6.f)*dt));
        }
        const bool compact=GripFit::shortTower(halfHeight)&&guardReturn&&last.braced;
        // BossEntrance::bind lowers the board with exactly 1 - Mix.
        // In live play, the guard and take blend have independent clocks.
        if(!(current==BossEntrance::Idle&&previous==BossEntrance::Guard&&dt>0&&dt<=.05f&&
             blend>0&&blend<1&&fabsf(brace-(1-blend))<.0001f&&
             (halfHeight>52||compact)&&fabsf(halfHeight-last.halfHeight)<.01f&&weight>0&&last.weight>0))return;
        const float cosine=dot(normal,last.normal);
        // Reflect the previous normal across the current one to advance
        // by its last observed angle in component space.
        if(!(cosine>.96f&&cosine<1))return;
        rimTravel=normal*(2*cosine-1)-last.normal;
        // Damp alternating frame intervals. Never carry a correction
        // across a reversal, a pause or a different board.
        if(compact&&dot(rimTravel,last.rimTravel)>0)
            rimTravel=rimTravel*.6f+last.rimTravel*.4f;
    }
    static GripAim read(V local,V direction,bool left,const PerformanceCue& cue,
                        int current,int previous,float blend,float stride){
        using B=BossEntrance;
        if(!(local.len()>7&&local.len()<10&&direction.len()>.99f&&direction.len()<1.01f&&
             current>=B::Idle&&current<=B::Guard&&blend>=0&&blend<=1&&stride>=0&&stride<=1)||
             cue.recovery()||cue.gesture()||cue.crawlStrike||(left&&cue.lostShieldArm))return {};
        GripAim result{local,direction.unit(),1};
        result.cutting=!left&&cue.attack!=AttackMotion::Line::None&&cue.attack!=AttackMotion::Line::Shield;
        result.braced=left&&cue.attack==AttackMotion::Line::None;
        result.walkingShield=result.braced&&cue.shield&&
            (cue.clip==7||cue.clip==9)&&current>=B::Walk&&current<=3;
        result.raising=cue.guard.moving;
        result.guardReturn=result.braced&&current==B::Idle&&previous==B::Guard&&
            cue.clip<0&&cue.guard.take<0&&fabsf(stride-.85f*blend)<.00001f;
        if(left||cue.attack!=AttackMotion::Line::None)return result;
        // Never feed the last wrist direction back into the same E07 take.
        // On a lunge the arm supplies the reach that the haft alone cannot.
        if(current==B::Walk&&previous==B::Idle&&cue.clip==7&&cue.loop&&cue.mass==0)return {local,result.axis,0};
        const V point=V{1,.04f,.12f}.unit();
        if(previous==B::Walk){
            if(current==B::Lunge&&cue.clip==13)return {local,point,B::ease(cue.phase/.32f)};
            if((current==B::Cut&&(cue.clip==10||cue.clip==11))||
               (current==B::HeavyCut&&cue.clip==12)||
               (current==B::Guard&&cue.clip<0&&cue.guard.take<0))return {local,result.axis,0};
        }
        if(current==B::Idle&&previous>=B::Cut&&previous<=B::Guard&&cue.clip<0&&
           fabsf(stride-.85f*blend)<.00001f){
            if(previous==B::Lunge)result.axis=mix(point,result.axis,blend).unit();
            else result.weight=blend;
        }
        return result;
    }
};
} // namespace Sand

#ifndef BBAEBIUS_STRIDE_TEST
void FTreadBinding::Set(USkeletalMeshComponent* Rider,USkeletalMeshComponent* Source,float Heading){
    check(IsInGameThread());
#if !UE_BUILD_SHIPPING
    // At the handoff to the next frame, compare the last evaluated boots in
    // component space to the exact tread samples seen by their worker.
    static const bool Inspect=FParse::Param(FCommandLine::Get(),TEXT("ArenaStoryCheck"))
        ||FParse::Param(FCommandLine::Get(),TEXT("ArenaTour"));
    if(Inspect&&Horse.IsValid()&&Rider&&!Rider->IsRunningParallelEvaluation()){
        const auto* Actor=Cast<UCastMotion>(Rider->GetAnimInstance());
        if(Actor&&Actor->Evaluated.Valid&&Actor->Seat>.5f){
            for(int I=0;I<2;++I){
                const auto Foot=Rider->GetSocketTransform(I?TEXT("foot_l"):TEXT("foot_r"),RTS_Component);
                const double Gap=(Foot.TransformPosition(FTreadPose::Ball())-Actor->Evaluated.Bearing[I]).Size();
                ++Samples;TotalGap+=Gap;MaxGap=FMath::Max(MaxGap,Gap);
            }
        }
        if(Samples&&(Samples%64==0||Source!=Horse.Get()))
            UE_LOG(LogTemp,Display,TEXT("ARENA_TREAD samples=%d mean_cm=%.3f max_cm=%.3f"),
                Samples,TotalGap/Samples,MaxGap);
    }
    if(Source!=Horse.Get()){Samples=0;TotalGap=MaxGap=0;}
#endif
    if(Source==Horse.Get())return;
    if(Horse.IsValid())Rider->RemoveTickPrerequisiteComponent(Horse.Get());
    Horse.Reset();
    Adjustable=false;
    if(!Source||!Source->GetSkeletalMeshAsset())return;
    for(int J=0;J<6;J++){
        int Index=Source->GetBoneIndex(Bones[J]);
        if(Index<0)return;
        Bind[J]=FTransform(Source->GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(Index)).Inverse();
    }
    Front=FRotator(0,Heading,0).Vector();
    Right=FVector::UpVector^Front;
    if(auto* Mounted=Cast<UCastMotion>(Source->GetAnimInstance()))Adjustable=Mounted->RaisedTack;
    Horse=Source;
    Rider->AddTickPrerequisiteComponent(Source);
}

FTreadPose FTreadBinding::Read(USkeletalMeshComponent* Rider)const{
    check(IsInGameThread());
    FTreadPose Result;
    Result.Adjustable=Adjustable;
    auto* Source=Horse.Get();
    if(!Source||!Rider)return Result;
    if(Source->IsRunningParallelEvaluation())Source->HandleExistingParallelEvaluationTask(true,true);
    // Mean skin weights and bearing surface of the steel treads, measured
    // from the rigged GLB. The horse has finished the current pose before
    // the rider's animation proxy snapshots both positions.
    const FTransform Local=Source->GetComponentTransform().GetRelativeTransform(Rider->GetComponentTransform());
    FTransform Skin[6];
    for(int J=0;J<6;J++)Skin[J]=Bind[J]*Source->GetSocketTransform(Bones[J],RTS_Component);
    auto Shift=[&](int Bone,Sand::RiderOffset P){
        const FVector Rest=Front*P.forward+Right*P.right+FVector::UpVector*P.up;
        const FVector Delta=Skin[Bone].TransformPosition(Rest)-Rest;
        return Sand::RiderOffset{float(Delta|Front),float(Delta|Right),float(Delta.Z)};
    };
    // Stable moves the component 72 cm plus the smoothed bounce.
    const float Bob=float(-Local.GetTranslation().Z-Sand::SaddleFit::Origin);
    Result.Support=Sand::SaddleMotion::warHorse(Bob,
        [&](auto P){return Shift(0,P);},[&](auto P){return Shift(1,P);});
    if(!Result.Support.valid())return FTreadPose{};
    for(int I=0;I<2;I++){
        const FVector Rest=Right*(I?-36.91:36.91)+Front*2.43+FVector::UpVector*Sand::SaddleFit::Tread;
        const int Joints[]={0,1,I?4:2,I?5:3};
        constexpr double Weights[]={.456,.5076,.0209,.0155};
        FVector Point(0,0,0);
        for(int K=0;K<4;K++)Point+=Skin[Joints[K]].TransformPosition(Rest)*Weights[K];
        Result.Bearing[I]=Local.TransformPosition(Point)+FVector::UpVector*Sand::SaddleFit::lift(Adjustable);
        if(Result.Bearing[I].ContainsNaN()||Result.Bearing[I].SizeSquared()>10000.)return FTreadPose{};
    }
    Result.Valid=true;
    return Result;
}

struct FCastProxy final : FAnimInstanceProxy {
    TUniquePtr<FGroundPose> Footwork;
    Sand::BodyReaction Body;
    Sand::LandingMotion Landing;
    Sand::LandingPose SupportPose;
    FMeasuredPose Measured;
    Sand::StrideWarp Gait;
    Sand::AttackSteps Steps;
    UAnimSequence* StepTake[2]{};
    float StepTime[2]{},StepMix=0;
    Sand::CrawlArm LowArm;
    Sand::HurtBlend Hurt;
    Sand::GripAim WeaponHand,ShieldHand;
    Sand::WristStop GuardPlane;
    Sand::MaceReach Haul;
    Sand::SpearReach Spear;
    // Multiple evaluations in one update read the same prior rotation.
    // A missing grip or hitch breaks the history. 30 rad/s allows just
    // over the measured 26 deg guard transition in one 60 Hz frame.
    struct FGripHistory {
        FQuat Previous=FQuat::Identity,Current=FQuat::Identity;
        double Step=-1;
        bool Sampled=false;
        void Begin(float Dt){
            Previous=Current;
            Step=Sampled&&Dt>=0&&Dt<=.05f?30.*Dt:-1.;
            Sampled=false;
        }
    } WeaponHistory,ShieldHistory;
    UAnimSequence* HurtBase=nullptr;
    Sand::SaddleAction Saddle;
    FReinPose Rein;
    FTreadPose Treads;
    Sand::RiderBalance Balance;
    Sand::RiderPose Rider;
    int32 Branch=INDEX_NONE;
    TArray<FTransform> Frozen;
    UAnimSequence* A=nullptr;
    UAnimSequence* B=nullptr;
    UAnimSequence* GuardTake=nullptr;
    Sand::GuardStride ShieldStep;
    Sand::LastBlow::Gesture Coda;
    Sand::GripRelay Relay;
    float Oath=0,SealHand=0,SealLift=0;
    Sand::CollapseCue Collapse;
    Sand::CollapseSupport Support;
    TArray<FTransform> SupportedPose;
    // Snapshot only a real shield still gripped by the left hand. The
    // animation worker must never query a live or already released prop.
    struct FHeldBoard {
        FVector Palm{},Normal{};
        double Radius=0,Back=0;
        void Sample(USkeletalMeshComponent* Skin){
            if(Skin->IsBoneHiddenByName(TEXT("hand_l"))||Skin->IsBoneHiddenByName(TEXT("lowerarm_l"))||
               Skin->IsBoneHiddenByName(TEXT("upperarm_l")))return;
            for(const USceneComponent* Item:Skin->GetAttachChildren()){
                if(!Item||Item->GetAttachParent()!=Skin||!Item->IsVisible()||!Item->IsUsingAbsoluteRotation()||
                   Item->GetAttachSocketName()!=TEXT("hand_l")||
                   !Item->ComponentHasTag(TEXT("ArenaShieldGrip")))continue;
                const auto Bounds=Item->CalcBounds(FTransform::Identity);
                Palm=Item->GetRelativeLocation();
                Normal=Skin->GetComponentTransform().InverseTransformVectorNoScale(Item->GetUpVector());
                Radius=Bounds.BoxExtent.X;
                Back=FMath::Max(0.,Bounds.BoxExtent.Z-Bounds.Origin.Z);
                return;
            }
        }
    } Board;
    Sand::Physique Figure;
    FStagedPose Staged;
    UAnimSequence* StagedOver=nullptr;
    float Manner=0,Pace=0,Size=1;
    float TimeA=0,TimeB=0,T=0,Down=0,Brace=0,GuardLift=0,Ready=0,Seat=0,Lean=0,Crawl=0,Drag=0,Tilt=0,Labor=0,Flinch=0,Crowd=0,Beat=0;
    explicit FCastProxy(UAnimInstance* In):FAnimInstanceProxy(In){}
    virtual void PreUpdate(UAnimInstance* In,float Dt) override{
        FAnimInstanceProxy::PreUpdate(In,Dt);
        LowArm={};
        const auto PriorShield=ShieldHand;
        WeaponHand={};ShieldHand={};Haul={};Spear={};GuardPlane={};
        WeaponHistory.Begin(Dt);ShieldHistory.Begin(Dt);
        HurtBase=nullptr;
        auto* State=CastChecked<UCastMotion>(In);
        if(State->Branch!=INDEX_NONE){
            Support={};SupportedPose.Reset();
            Hurt.clear();Steps={};
            if(Branch!=State->Branch){Branch=State->Branch;Frozen=State->Snapshot;}
            return;
        }
        Staged=State->Staged;
        if(Staged.On){
            Support={};SupportedPose.Reset();Hurt.clear();Steps={};
            auto Take=[&](int32 I){return State->Takes.IsValidIndex(I)?State->Takes[I].Get():nullptr;};
            A=Take(Staged.A);B=Take(Staged.B);StagedOver=Take(Staged.Over);
            Figure=State->Figure;Size=float(In->GetSkelMeshComponent()->GetComponentScale().Z);
            return;
        }
        if(!State->Takes.IsValidIndex(State->Current)){
            Support={};SupportedPose.Reset();
            A=B=nullptr;Hurt.clear();Steps={};return;
        }
        Figure=State->Figure;Manner=State->Manner;Pace=State->Pace;Size=float(In->GetSkelMeshComponent()->GetComponentScale().Z);
        Body=State->Body;
        Coda=State->Coda;
        if(Relay.left!=State->Relay.left||State->Relay.moving)WeaponHistory=ShieldHistory={};
        Relay=State->Relay;
        Rein=State->Rein;
        Treads=State->Drive.mounted?State->Stirrups.Read(State->GetSkelMeshComponent()):FTreadPose{};
        Treads.Adjustable=State->Stirrups.Adjustable;
#if !UE_BUILD_SHIPPING
        State->Evaluated=Treads;
#endif
        Rider=State->Drive.evaluate(Balance,Treads.Valid?&Treads.Support:nullptr);
        Oath=State->Oath;SealHand=State->SealHand;SealLift=State->SealLift;
        auto Cue=State->Cue;
        GuardPlane=Cue.stop;
        auto* Skin=State->GetSkelMeshComponent();
        const auto Root=Skin->GetComponentLocation(),Forward=Skin->GetForwardVector();
        Gait.step(State->Ground.Active&&State->Ground.Shuffle&&State->Current<=3&&
            Skin->GetSkeletalMeshAsset()&&Skin->GetSkeletalMeshAsset()->GetRefSkeleton().GetNum()==65,
            {float(Root.X),float(Root.Y),float(Root.Z)}, {float(Forward.X),float(Forward.Y),0},
            Cue,State->Ground.Speed,Dt);
        // Read last frame's feet before Prepare clears the ground result.
        const bool CanStep=State->Ground.Active&&State->Ground.ShowSoles&&
            !Sand::AttackSteps::reserved(State->Ground,0)&&!State->Drive.mounted&&
            State->Seat<=0&&State->Crowd<=0&&State->Crawl<=0&&State->Oath<=0&&State->SealHand<=0&&
            !Cue.recovery()&&!Cue.crawlStrike&&!Cue.gesture()&&
            Skin->GetSkeletalMeshAsset()&&Skin->GetSkeletalMeshAsset()->GetRefSkeleton().GetNum()==65;
        Steps.step(CanStep,Body,State->Current,State->Previous,State->Mix,Gait,
            {float(Root.X),float(Root.Y),float(Root.Z)},{float(Forward.X),float(Forward.Y),0},Dt);
        if(Steps.weight>0&&Footwork&&Footwork->Result.Evaluated){
            const auto* Heel=Footwork->Result.Heel;
            Steps.observe({float(Heel[0].X),float(Heel[0].Y),float(Heel[0].Z)},
                        {float(Heel[1].X),float(Heel[1].Y),float(Heel[1].Z)});
        }
        StepTake[0]=StepTake[1]=nullptr;
        if(Steps.weight>0){
            const int Slow=Steps.gait<1.f?1:2;
            StepMix=Steps.gait-float(Slow-1);
            for(int I=0;I<2;++I){
                const int Id=Slow+I;
                if(I&&StepMix<=.001f)break;
                StepTake[I]=State->Takes.IsValidIndex(Id)?State->Takes[Id].Get():nullptr;
                if(StepTake[I])StepTime[I]=Steps.sample(Id)*StepTake[I]->GetPlayLength();
            }
        }
        Measured.Update(Cue,Dt);
        ShieldStep=State->Cue.guard;
        GuardTake=State->Takes.IsValidIndex(ShieldStep.take)?State->Takes[ShieldStep.take].Get():nullptr;
        if(State->Ground.ShowSoles&&!Footwork)Footwork=MakeUnique<FGroundPose>();
        if(Footwork)Footwork->Prepare(State->GetSkelMeshComponent(),State->Ground,Dt);
        A=State->Takes[State->Current];
        B=State->Takes.IsValidIndex(State->Previous)?State->Takes[State->Previous].Get():nullptr;
        Collapse=State->Collapse;
        Board={};
        if(!Relay.left&&!Relay.moving&&(State->Ground.Stance.drop()>.5f||Collapse.span>0))
            Board.Sample(Skin);
        TimeA=State->At;TimeB=State->From;T=State->Mix;Down=State->Down;Brace=State->Weight;GuardLift=State->GuardLift;Ready=State->Stride;Seat=State->Seat;Lean=State->Lean;Crawl=State->Crawl;Drag=State->Drag;Tilt=State->Tilt;Labor=State->Labor;Flinch=State->Flinch;Crowd=State->Crowd;Beat=State->Beat;
        if(A&&B&&StandingHit()){
            const float Phase=Sand::cap(TimeA/FMath::Max(.001f,A->GetPlayLength()));
            Hurt.step(Body.reaction,State->Current,State->Previous,TimeB,T,Dt,Phase);
            if(Hurt.leaving&&State->Takes.IsValidIndex(Hurt.base))
                HurtBase=State->Takes[Hurt.base].Get();
            if(Hurt.leaving&&!HurtBase)Hurt.clear();
        }else Hurt.clear();
        if(Gait.live&&Cue.move()){
            if(A)TimeA=Gait.cycle*A->GetPlayLength();
            if(B&&T<1&&State->Previous>=1&&State->Previous<=3)TimeB=Gait.cycle*B->GetPlayLength();
        }
        const float TakeSpan=A?A->GetPlayLength():0.f;
        Saddle.step(Body,Seat,float(Root.Z),Crawl,State->Current,
            TakeSpan>.001f?TimeA/TakeSpan:0.f,Brace,Measured.Recovery());
        SupportPose=Landing.sample(Body,Measured.Recovery());
        const float Free=1-Measured.Recovery();
        Crawl*=Free;Ready*=Free;Down*=Free;
        LowArm=Sand::CrawlArm::sample(Cue,Body.active&&Body.low&&Body.support.grounded&&
            Crawl>.5f&&Seat<=0&&SealHand<=0,Body.shieldArm);
        if(!Body.active||Body.low||Body.oneLeg||
           State->Drive.mounted||Seat>0||Crowd>0||Crawl>0||Oath>0||SealHand>0||
           (State->Current>Sand::BossEntrance::Guard&&State->Current!=Sand::HurtBlend::Hurt)||!Skin->GetSkeletalMeshAsset()||
           Skin->GetSkeletalMeshAsset()->GetRefSkeleton().GetNum()!=65)return;
        // A standing chest hit still carries the board. Preserve the hurt
        // take and both wrists. The struck shield arm keeps its own recoil.
        if(Relay.moving)return;
        const bool ElbowOnly=Body.reaction.active||Hurt.entering||Hurt.leaving||State->Current==Sand::HurtBlend::Hurt;
        if(ElbowOnly&&(Cue.recovery()||Cue.gesture()||Cue.crawlStrike||Cue.lostShieldArm||
           (Body.reaction.arm&&Body.reaction.side==0)))return;
        // Read the actual C12 attachments on the game thread. A hidden,
        // detached, flexibly mounted or untagged prop has no grip target.
        auto Point=[](FVector P){return Sand::V{float(P.X),float(P.Y),float(P.Z)};};
        for(const USceneComponent* Item:Skin->GetAttachChildren()){
            if(!Item||Item->GetAttachParent()!=Skin||!Item->IsVisible()||!Item->IsUsingAbsoluteRotation())continue;
            const FName Socket=Item->GetAttachSocketName();
            const bool OnLeft=Socket==TEXT("hand_l");
            const bool Left=OnLeft&&!Relay.left;
            if((!Left&&(ElbowOnly||Socket!=(Relay.left?TEXT("hand_l"):TEXT("hand_r"))))||
               !Item->ComponentHasTag(Left?TEXT("ArenaShieldGrip"):TEXT("ArenaWeaponGrip"))||
               (Left&&(!Body.shieldArm||Body.release>.001f))||SupportPose.side[OnLeft?0:1].reach>.001f||
               Skin->IsBoneHiddenByName(Socket)||Skin->IsBoneHiddenByName(OnLeft?TEXT("lowerarm_l"):TEXT("lowerarm_r"))||
               Skin->IsBoneHiddenByName(OnLeft?TEXT("upperarm_l"):TEXT("upperarm_r")))continue;
            const auto Along=Left?-Item->GetRightVector():Item->GetUpVector();
            const auto Axis=Skin->GetComponentTransform().InverseTransformVectorNoScale(Along);
            if(ElbowOnly)ShieldHand.offset=Point(Item->GetRelativeLocation());
            // A stopped spear slides *through* the fingers. Its shifted
            // mesh origin is no longer the grip to aim the wrist at.
            else (Left?ShieldHand:WeaponHand)=Sand::GripAim::read(
                State->PoleSlide&&!Left?Sand::CourtAct::palm(false)*100:Point(Item->GetRelativeLocation()),Point(Axis),
                Left,Cue,State->Current,State->Previous,State->Mix,State->Stride);
            if(!Left&&WeaponHand.cutting)Spear=Cue.spear;
            if(!Left&&WeaponHand.cutting&&Cue.maceAxis.len()>.99f){
                // This frame's authored direction prevents a one-tick wrist
                // lag. Never read or write the scene from the pose worker.
                WeaponHand.axis=Cue.maceAxis;
                Haul=Sand::MaceReach::sample(Cue);
            }
            if(Left&&ShieldHand.offset.len()>7){
                const auto Face=Skin->GetComponentTransform().InverseTransformVectorNoScale(Item->GetUpVector());
                ShieldHand.normal=Point(Face);
                ShieldHand.halfHeight=float(Item->CalcBounds(FTransform::Identity).BoxExtent.X);
                ShieldHand.trackRim(PriorShield,State->Current,State->Previous,State->Mix,State->Weight,Dt);
            }
        }
    }
    virtual void PostEvaluate(UAnimInstance* In) override{
        FAnimInstanceProxy::PostEvaluate(In);
        if(Footwork&&Branch==INDEX_NONE){
            Footwork->Finish(In->GetSkelMeshComponent());
            Footwork->Result.Support=Support;
            CastChecked<UCastMotion>(In)->GroundResult=Footwork->Result;
#if !UE_BUILD_SHIPPING
            static const bool InspectStride=FParse::Param(FCommandLine::Get(),TEXT("ArenaStrideCheck"));
            if(InspectStride&&Gait.live&&Footwork->Result.Evaluated){
                const auto& Result=Footwork->Result;
                UE_LOG(LogTemp,Display,TEXT("ARENA_STRIDE actor=%u dt=%.4f clip=%d phase=%.4f speed=%.3f hip=%.2f %.2f %.2f left=%.2f %.2f %.2f right=%.2f %.2f %.2f"),
                    uint32(In->GetUniqueID()),Gait.dt,Measured.Active.clip,Gait.cycle,Gait.speed,
                    Gait.filtered.x,Gait.filtered.y,Gait.filtered.z,
                    Result.Load[0],Result.Heel[0].X,Result.Heel[0].Y,Result.Load[1],Result.Heel[1].X,Result.Heel[1].Y);
            }
#endif
        }
    }
    static void Sample(FPoseContext& Pose,UAnimSequence* Seq,float Time){
        Pose.ResetToRefPose();
        FAnimationPoseData Data(Pose);
        Seq->GetAnimationPose(Data,FAnimExtractContext(double(Time),false));
    }
    // Two-link correction on the Portrait24 rig. Work in model space and retain
    // the authored wrist, finger and shoulder motion outside the guard window.
    static void Reach(FPoseContext& Out,int Root,FVector Goal,float Weight,float Side,
                      const Sand::CrawlArm* Stroke=nullptr,bool Overhand=false){
        if(Weight<=.001f || Out.Pose.GetNumBones()!=65)return;
        auto Local=[&](int I)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(I)];};
        FTransform Parent=Local(Root-1)*Local(2)*Local(1)*Local(0);
        FTransform Upper=Local(Root)*Parent, Lower=Local(Root+1)*Upper;
        FVector Shoulder=Upper.GetLocation(),Elbow=Lower.GetLocation();
        FVector Wrist=(Local(Root+2)*Lower).GetLocation();
        FVector Target=FMath::Lerp(Wrist,Goal,double(Weight));
        double A=(Elbow-Shoulder).Size(),B=(Wrist-Elbow).Size();
        if(A<1||B<1)return;
        FVector Bend,End;
        if(Stroke){
            Sand::V Joint,Grip;
            if(!Stroke->solve({float(Shoulder.X),float(Shoulder.Y),float(Shoulder.Z)},
                              float(A),float(B),Joint,Grip))return;
            Bend=FVector(Joint.x,Joint.y,Joint.z);
            End=FVector(Grip.x,Grip.y,Grip.z);
        }else{
            double D=FMath::Clamp((Target-Shoulder).Size(),FMath::Abs(A-B)+.1,A+B-.15);
            FVector Along=(Target-Shoulder).GetSafeNormal();
            double X=(D*D+A*A-B*B)/(2*D);
            FVector Pole=FVector::VectorPlaneProject(FVector(-.25,Side*.74,-1),Along).GetSafeNormal();
            if(Overhand){
                const FVector Start=FVector::VectorPlaneProject(Elbow-Shoulder,Along).GetSafeNormal();
                const FVector Ahead=FVector::VectorPlaneProject(FVector(.86,.62,-.27),Along).GetSafeNormal();
                const FVector ElbowPlane=FMath::Lerp(Start,Ahead,double(Weight));
                if(!ElbowPlane.IsNearlyZero())Pole=ElbowPlane.GetSafeNormal();
            }
            Bend=Shoulder+Along*X+Pole*FMath::Sqrt(FMath::Max(0.,A*A-X*X));
            End=Shoulder+Along*D;
        }
        auto Align=[](FTransform& Bone,FVector From,FVector To){
            Bone.SetRotation((FQuat::FindBetweenNormals(From.GetSafeNormal(),To.GetSafeNormal())*Bone.GetRotation()).GetNormalized());
        };
        Align(Upper,Elbow-Shoulder,Bend-Shoulder);
        Local(Root).SetRotation(Upper.GetRelativeTransform(Parent).GetRotation());
        Lower=Local(Root+1)*Upper;
        FVector Previous=(Local(Root+2)*Lower).GetLocation();
        Align(Lower,Previous-Lower.GetLocation(),End-Lower.GetLocation());
        Local(Root+1).SetRotation(Lower.GetRelativeTransform(Upper).GetRotation());
    }
    void RaiseMace(FPoseContext& Out)const{
        if(!(Haul.lift>.001f)||Out.Pose.GetNumBones()!=65)return;
        auto Bone=[&](int I)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(I)];};
        const auto Parent=Bone(1)*Bone(0);
        const auto Twist=FQuat(FVector::UpVector,Haul.twist)*FQuat(FVector::RightVector,Haul.lean);
        auto& Chest=Bone(2);
        const auto Basis=Parent.GetRotation();
        Chest.SetRotation((Basis.Inverse()*Twist*Basis*Chest.GetRotation()).GetNormalized());
        // Keep sight of the rival while the right shoulder winds back.
        const auto Root=(Chest*Parent).GetRotation();
        auto& Neck=Bone(3);
        const auto Look=FQuat::Slerp(FQuat::Identity,Twist.Inverse(),.76);
        Neck.SetRotation((Root.Inverse()*Look*Root*Neck.GetRotation()).GetNormalized());
        const auto& P=Haul.wrist;
        Reach(Out,6,FVector(P.x,P.y,P.z),Haul.lift,1,nullptr,true);
        const FTransform Lower=Bone(7)*Bone(6)*Bone(5)*Chest*Parent;
        const auto Hand=(Bone(8)*Lower).GetRotation();
        const auto& Aim=Haul.axis;
        const auto Swing=FQuat::FindBetweenNormals(Hand.GetForwardVector(),FVector(Aim.x,Aim.y,Aim.z));
        const auto Alignment=FQuat::Slerp(FQuat::Identity,Swing,double(Haul.lift));
        Bone(8).SetRotation((Lower.GetRotation().Inverse()*Alignment*Hand).GetNormalized());
    }
    static void SeatGrip(FPoseContext& Out,int Root,const Sand::GripAim& Aim,FGripHistory& History,
                         const Sand::GripAim* Blade=nullptr){
        if(!(Aim.offset.len()>7)||Out.Pose.GetNumBones()!=65)return;
        auto Local=[&](int Id)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(Id)];};
        auto Point=[](FVector P){return Sand::V{float(P.X),float(P.Y),float(P.Z)};};
        auto Vector=[](Sand::V P){return FVector(P.x,P.y,P.z);};
        const auto Chest=Local(2)*Local(1)*Local(0);
        const auto Parent=Local(Root-1)*Chest;
        const auto Arm=Local(Root)*Parent,Forearm=Local(Root+1)*Arm,Hand=Local(Root+2)*Forearm;
        const auto Shoulder=Arm.GetLocation(),Elbow=Forearm.GetLocation(),Wrist=Hand.GetLocation();
        const auto Offset=Vector(Aim.offset),Pivot=Hand.TransformPosition(Offset);
        float Weight=Aim.weight;
        if(Blade&&Blade->cutting){
            const auto Right=Local(8)*Local(7)*Local(6)*Local(5)*Chest;
            const auto Grip=Right.TransformPosition(Vector(Blade->offset));
            Weight*=Sand::GripFit::room(Point(Grip),Point(Wrist),Blade->axis);
        }
        const auto Fingers=Point(Hand.TransformVectorNoScale(FVector::ForwardVector));
        auto Fit=Sand::GripFit::fit(Point(Shoulder),Point(Elbow),Point(Wrist),Point(Pivot-Wrist),
            Fingers,Aim.axis,Weight,Aim.braced);
        const bool ElbowOnly=Root==13&&Aim.weight==0;
        History.Current=Hand.GetRotation();History.Sampled=!ElbowOnly;
        auto RotateHand=[&](const Sand::GripFit& Q){
            return (FQuat(Vector(Q.palm),Q.roll)*FQuat(Vector(Q.axis),Q.sweep)).GetNormalized();
        };
        if(History.Step>=0&&Fit.ready){
            const FQuat Want=RotateHand(Fit)*History.Current;
            const double Dot=FMath::Abs(History.Previous|Want);
            const double Angle=2.*FMath::Acos(FMath::Min(1.,Dot));
            if(Angle>History.Step&&Angle>.0001){
                // A rapid change of roll can coincide with a fast cut.
                // Re-solve the shorter arc to keep the held pivot fixed.
                const auto Goal=FQuat::Slerp(History.Previous,Want,History.Step/Angle).GetNormalized();
                const auto Delta=Goal*History.Current.Inverse();
                const Sand::V Axis=Point(FVector(Delta.X,Delta.Y,Delta.Z))*(Delta.W<0?-1.f:1.f);
                const float Turn=fminf(1.48f*Weight,2*atan2f(Axis.len(),fabsf(float(Delta.W))));
                auto Short=Sand::GripFit::place(Point(Shoulder),Point(Elbow),Point(Wrist),
                    Point(Pivot-Wrist),Axis.unit(),Turn);
                if(Short.ready){
                    Short.finish(Fingers,Point(Goal.RotateVector(FVector::ForwardVector)),Weight,1);
                    if(FMath::Abs(History.Previous|(RotateHand(Short)*History.Current))>Dot)Fit=Short;
                }
            }
        }
        if(!ElbowOnly)Fit.tuck(Point(Shoulder),Point(Elbow),Point(Wrist),Point(Pivot-Wrist),Root==13?-1.f:1.f);
        if(Root==13)
            Fit.shelter(Point(Shoulder),Point(Elbow),Point(Wrist),Point(Pivot-Wrist),
                        Aim.normal,Aim.halfHeight,Aim.rimTravel);
        if(!Fit.ready)return;
        const auto Shift=Root==13?Aim.carry(Point(Shoulder),Fit.joint,Fit.end,Point(Pivot)):Sand::V{};
        Fit.end=Fit.end+Shift;
        const auto NewUpper=(Vector(Fit.joint)-Shoulder).GetSafeNormal();
        const auto NewLower=(Vector(Fit.end)-Vector(Fit.joint)).GetSafeNormal();
        const auto DU=FQuat::FindBetweenNormals((Elbow-Shoulder).GetSafeNormal(),NewUpper);
        const auto DL=FQuat::FindBetweenNormals((Wrist-Elbow).GetSafeNormal(),NewLower);
        const auto DH=RotateHand(Fit);
        // Share pronation with the forearm about its new axis. This cannot
        // move the elbow, wrist or socket, even under a rotated pelvis.
        const FQuat Diff=DH*DL.Inverse();
        const double Spin=FMath::Clamp(2.*FMath::Atan2(NewLower|FVector(Diff.X,Diff.Y,Diff.Z),Diff.W),-1.04,1.04);
        const FQuat U=(DU*Arm.GetRotation()).GetNormalized();
        const FQuat L=(FQuat(NewLower,Spin)*DL*Forearm.GetRotation()).GetNormalized();
        const FQuat H=(DH*Hand.GetRotation()).GetNormalized();
        auto Upper=Local(Root),Lower=Local(Root+1),Tip=Local(Root+2);
        Upper.SetRotation((Parent.GetRotation().Inverse()*U).GetNormalized());
        Lower.SetRotation((U.Inverse()*L).GetNormalized());
        Tip.SetRotation((L.Inverse()*H).GetNormalized());
        // Commit all three local rotations together, only after checking
        // the actual socket transform, including scale, to 0.2 mm.
        const auto Check=Tip*(Lower*(Upper*Parent));
        if(!((Check.TransformPosition(Offset)-Pivot-Vector(Shift)).SizeSquared()<=.02*.02))return;
        Local(Root)=Upper;Local(Root+1)=Lower;Local(Root+2)=Tip;
        History.Current=H;
    }
    // Preserve the captured wrist/sole orientation in component space.
    // Use the lengths of the animated rig for both segments.
    static bool RecoilChain(FPoseContext& Out,int N,const FTransform& Before,
                            const FTransform& After,int Side,const Sand::HitMotion::Hand* Hand,
                            float KneeBias=0,Sand::V Offset={}){
        auto Local=[&](int Id)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(Id)];};
        auto Point=[](FVector P){return Sand::V{float(P.X),float(P.Y),float(P.Z)};};
        auto Vector=[](Sand::V P){return FVector(P.x,P.y,P.z);};
        const FTransform Original=Local(N)*Before,Mid=Local(N+1)*Original,Tip=Local(N+2)*Mid;
        FTransform Upper=Local(N)*After;
        const auto End=Point(Tip.GetLocation());
        const auto Shift=Hand?Sand::HitLimb::handOffset(*Hand,Side,End):Offset;
        if(Hand&&Shift.len()<.001f)return false;
        const float Sign=Side?1.f:-1.f;
        const Sand::V Pole=(Hand||N==6)?Sand::V{-.25f,Sign*.74f,-1}:Sand::V{1,Sign*.10f,0};
        Sand::HitLimb Fit;
        if(!Fit.solve(Point(Original.GetLocation()),Point(Mid.GetLocation()),End,
                      Point(Upper.GetLocation()),End+Shift,Pole,KneeBias))return false;
        auto Align=[](FTransform& Bone,FVector From,FVector To){
            const auto Delta=FQuat::FindBetweenNormals(From.GetSafeNormal(),To.GetSafeNormal());
            Bone.SetRotation((Delta*Bone.GetRotation()).GetNormalized());
        };
        Align(Upper,(Local(N+1)*Upper).GetLocation()-Upper.GetLocation(),
              Vector(Fit.joint)-Upper.GetLocation());
        FTransform Lower=Local(N+1)*Upper;
        Align(Lower,(Local(N+2)*Lower).GetLocation()-Lower.GetLocation(),
              Vector(Fit.end)-Lower.GetLocation());
        Local(N).SetRotation(Upper.GetRelativeTransform(After).GetRotation().GetNormalized());
        Local(N+1).SetRotation(Lower.GetRelativeTransform(Upper).GetRotation().GetNormalized());
        Local(N+2).SetRotation(Tip.GetRelativeTransform(Lower).GetRotation().GetNormalized());
        return true;
    }
    bool StandingHit()const{
        return Body.active&&Body.reaction.active&&!Body.low&&!Body.oneLeg&&
               Seat<=0&&Crawl<=0&&Crowd<=0&&Oath<=0&&SealHand<=0;
    }
    bool CanDip()const{
        const auto& Feet=Body.support.usable;
        return StandingHit()&&Body.reaction.sink>.001f&&Feet[0].knee&&Feet[1].knee&&
               Feet[0].sole&&Feet[1].sole;
    }
    void Recoil(FPoseContext& Out)const{
        if(!StandingHit())return;
        const auto& Hit=Body.reaction;
        auto Local=[&](int Id)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(Id)];};
        if(CanDip()){
            const FTransform Before=Local(1)*Local(0);
            FTransform After=Before;
            After.AddToTranslation(FVector(0,Hit.shift,-Hit.sink));
            After.SetRotation((FQuat(FVector::ForwardVector,Hit.hipRoll)*Before.GetRotation()).GetNormalized());
            // Commit the pelvis only if both legs have a usable bend plane.
            const FTransform Save[]={Local(9),Local(10),Local(11)};
            if(RecoilChain(Out,9,Before,After,1,nullptr,.35f*Body.buckle[1])){
                if(RecoilChain(Out,16,Before,After,0,nullptr,.35f*Body.buckle[0]))
                    Local(1)=After.GetRelativeTransform(Local(0));
                else for(int K=0;K<3;++K)Local(9+K)=Save[K];
            }
        }
        if(Hit.arm&&(Hit.side==0||Hit.side==1)){
            const int I=Hit.side;
            if((!I&&!Body.shieldArm)||SupportPose.side[I].reach>.001f)return;
            const int N=I?6:13;
            const FTransform Parent=Local(N-1)*Local(2)*Local(1)*Local(0);
            RecoilChain(Out,N,Parent,Parent,I,&Hit.hand[I]);
        }
    }
    // Keep the bend plane of the authored mounted pose. This solve is for
    // the bearing bar only. GroundPose handles the sand after dismounting.
    static void OnTread(FPoseContext& Out,int N,const FTransform& Stirrup){
        auto Local=[&](int I)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(I)];};
        const FTransform Parent=Local(1)*Local(0);
        FTransform Upper=Local(N)*Parent;
        FTransform Lower=Local(N+1)*Upper;
        const FTransform Ankle=Local(N+2)*Lower;
        FVector Hip=Upper.GetLocation(),Knee=Lower.GetLocation(),Foot=Ankle.GetLocation();
        const FVector Goal=Stirrup.GetLocation();
        double A=(Knee-Hip).Size(),B=(Foot-Knee).Size();
        if(A<2||B<2)return;
        const FVector Line=(Goal-Hip).GetSafeNormal();
        double D=FMath::Clamp((Goal-Hip).Size(),FMath::Abs(A-B)+.1,A+B-.05);
        double X=(D*D+A*A-B*B)/(2*D);
        FVector Pole=FVector::VectorPlaneProject(Knee-Hip,(Foot-Hip).GetSafeNormal());
        if(Pole.SizeSquared()<1.)Pole=Parent.GetUnitAxis(EAxis::X);
        Pole=FVector::VectorPlaneProject(Pole,Line).GetSafeNormal();
        if(Pole.IsNearlyZero())return;
        FVector Bend=Hip+Line*X+Pole*FMath::Sqrt(FMath::Max(0.,A*A-X*X));
        Upper.SetRotation((FQuat::FindBetweenNormals((Knee-Hip).GetSafeNormal(),(Bend-Hip).GetSafeNormal())*Upper.GetRotation()).GetNormalized());
        Local(N).SetRotation(Upper.GetRelativeTransform(Parent).GetRotation());
        Lower=Local(N+1)*Upper;
        FVector Source=(Local(N+2)*Lower).GetLocation()-Lower.GetLocation();
        FVector Dest=Hip+Line*D-Lower.GetLocation();
        Lower.SetRotation((FQuat::FindBetweenNormals(Source.GetSafeNormal(),Dest.GetSafeNormal())*Lower.GetRotation()).GetNormalized());
        Local(N+1).SetRotation(Lower.GetRelativeTransform(Upper).GetRotation());
        Local(N+2).SetRotation(Stirrup.GetRelativeTransform(Lower).GetRotation().GetNormalized());
    }
    // The combat pose (including the weight shift and grounded spine) stays
    // intact. Solve only the legs, from that pelvis to the moving take's soles.
    void StepAttack(FPoseContext& Out){
        if(Steps.weight<=0||!Footwork||!Footwork->Result.Evaluated||!StepTake[0]||
           Out.Pose.GetNumBones()!=65)return;
        using Index=FCompactPoseBoneIndex;
        FPoseContext Legs(Out);
        Sample(Legs,StepTake[0],StepTime[0]);
        if(StepTake[1]&&StepMix>0){
            FPoseContext Next(Out);
            Sample(Next,StepTake[1],StepTime[1]);
            for(int Id:{1,9,10,11,16,17,18}){
                FTransform Joint;
                Joint.Blend(Legs.Pose[Index(Id)],Next.Pose[Index(Id)],StepMix);
                Legs.Pose[Index(Id)]=Joint;
            }
        }
        const auto& World=Footwork->World;
        const auto& Patch=Footwork->Frame.Stones;
        const FTransform Hips=Out.Pose[Index(1)]*Out.Pose[Index(0)];
        const FTransform Moving=Legs.Pose[Index(1)]*Legs.Pose[Index(0)];
        for(int I=0;I<2;I++){
            const Index Upper(I?9:16),Lower(I?10:17),End(I?11:18);
            const auto Source=Legs.Pose[Upper]*Moving;
            const auto Shin=Legs.Pose[Lower]*Source;
            FTransform Goal=Legs.Pose[End]*Shin;
            auto& Leg=Footwork->Legs[I];
            const auto Base=Leg.Offset*Goal*World;
            const auto P=Base.GetLocation(),X=Base.GetUnitAxis(EAxis::X),Y=Base.GetUnitAxis(EAxis::Y);
            const float Z=float(P.Z-World.GetLocation().Z);
            const float Gap=Z+float(FMath::Min(-2.*X.Z,11.*X.Z));
            const float Settle=Steps.settle(I,Gap);
            const auto D=Steps.steer(I,{float(P.X),float(P.Y),float(P.Z)},Gap-Settle);
            auto& Sole=Steps.contact[I];
            Sole.step({float(P.X)+D.x,float(P.Y)+D.y,Z-Settle,float(X.X),float(X.Y),
                       float(X.Z),float(Y.Z),Leg.Sole.Outside},Patch,Footwork->Dt);
            Goal.AddToTranslation(World.InverseTransformVectorNoScale(FVector(D.x,D.y,Sole.lift-Settle)));
            Goal.SetRotation((FQuat(Footwork->Facing.GetForwardVector(),Sole.roll)*
                FQuat(Footwork->Facing.GetRightVector(),-Sole.pitch)*Goal.GetRotation()).GetNormalized());
            FTransform Thigh=Out.Pose[Upper]*Hips,Knee=Out.Pose[Lower]*Thigh,Foot=Out.Pose[End]*Knee;
            FTransform Mix;
            Mix.Blend(Foot,Goal,Steps.weight);
            if(Steps.travel.feet[I].down&&Steps.driving&&Steps.weight<1.f){
                auto Position=Goal.GetLocation();
                Position.Z=Mix.GetLocation().Z;
                Mix.SetLocation(Position);
            }
            const auto SolePose=Leg.Offset*Mix*World;
            const auto Heel=SolePose.TransformPosition(FVector(-1.9,0,0));
            const float Adjust=Steps.soleAdjust(I,float(SolePose.GetLocation().Z-World.GetLocation().Z),
                float(SolePose.GetUnitAxis(EAxis::X).Z),float(SolePose.GetUnitAxis(EAxis::Y).Z),Patch.count==0);
            const auto Ease=Steps.soften(I,{float(Heel.X),float(Heel.Y),float(Heel.Z)});
            Mix.AddToTranslation(World.InverseTransformVectorNoScale(FVector(Ease.x,Ease.y,Adjust)));
            const auto Span=Mix.GetLocation()-Thigh.GetLocation();
            const double Length=(Thigh.GetLocation()-Knee.GetLocation()).Size()+
                (Knee.GetLocation()-Foot.GetLocation()).Size();
            if(Length<1)continue;
            const auto Aim=Sand::StrideWarp::reach({float(Span.X),float(Span.Y),float(Span.Z)},float(Length-.12));
            const FVector Target=Thigh.GetLocation()+FVector(Aim.x,Aim.y,Aim.z);
            const auto Line=Span.GetSafeNormal();
            const auto From=FVector::VectorPlaneProject(Knee.GetLocation()-Thigh.GetLocation(),
                (Foot.GetLocation()-Thigh.GetLocation()).GetSafeNormal());
            const auto To=FVector::VectorPlaneProject(Shin.GetLocation()-Source.GetLocation(),
                ((Legs.Pose[End]*Shin).GetLocation()-Source.GetLocation()).GetSafeNormal());
            auto Pole=FVector::VectorPlaneProject(From+(To-From)*Steps.weight,Line);
            if(Pole.SizeSquared()<1.)Pole=Footwork->Facing.GetForwardVector();
            const auto Bend=Knee.GetLocation()+Pole.GetSafeNormal()*45.;
            AnimationCore::SolveTwoBoneIK(Thigh,Knee,Foot,Bend,Target,false,1.,1.);
            Foot.SetRotation(Mix.GetRotation());
            Out.Pose[Upper]=Thigh.GetRelativeTransform(Hips);
            Out.Pose[Lower]=Knee.GetRelativeTransform(Thigh);
            Out.Pose[End]=Foot.GetRelativeTransform(Knee);
            // The tread render and tracks consume the final solve. Leave
            // GroundPose's own Plant history for the ordinary take.
            const FTransform Tread=Leg.Offset*Foot*World;
            const double Side=I?1.:-1.;
            auto& Result=Footwork->Result;
            Result.Load[I]+=(Sole.load-Result.Load[I])*Steps.weight;
            Leg.Sole.Sample(Patch,Tread,World.GetLocation().Z,Result.Load[I]);
            Result.Forefoot[I]=Tread.TransformPosition(FVector(11,Side*2,0));
            Result.ToeBox[I]=Tread.TransformPosition(FVector(13.05,Side*1.7,3.9));
            Result.Heel[I]=Tread.TransformPosition(FVector(-1.9,0,0));
            Result.Dent[I]=0;
            for(float Depth:Leg.Sole.Dent)Result.Dent[I]=FMath::Max(Result.Dent[I],Depth);
        }
    }
    // Apply stride warping before the regular GroundPose pass. It still owns
    // gravel height, leather deformation, balance, and the final socket samples.
    void WarpStride(FCompactPose& Bones){
        if(!Gait.live||!Footwork||!Footwork->Bound||Bones.GetNumBones()!=65)return;
        using Index=FCompactPoseBoneIndex;
        const FTransform& World=Footwork->World;
        const FTransform Hips=Bones[Index(1)]*Bones[Index(0)];
        const auto Local=Hips.GetLocation();
        const auto P=Gait.pelvis({float(Local.X),float(Local.Y),float(Local.Z)});
        FTransform Shifted=Hips;
        Shifted.SetLocation(FVector(P.x,P.y,P.z));
        Bones[Index(1)]=Shifted.GetRelativeTransform(Bones[Index(0)]);
        for(int I=0;I<2;I++){
            const Index Upper(I?9:16),Lower(I?10:17),End(I?11:18);
            FTransform Thigh=Bones[Upper]*Hips,Knee=Bones[Lower]*Thigh,Foot=Bones[End]*Knee;
            const auto& Leg=Footwork->Legs[I];
            const FTransform Base=Leg.Offset*Foot*World;
            const FVector Origin=Base.GetLocation(),Toe=Base.GetUnitAxis(EAxis::X);
            const float Gap=float(Origin.Z-World.GetLocation().Z+FMath::Min(-2.*Toe.Z,11.*Toe.Z))-
                Footwork->Frame.Stones.height(float(Origin.X),float(Origin.Y));
            const auto D=Gait.correction(I,{float(Origin.X),float(Origin.Y),float(Origin.Z)},Gap);
            const FVector Wanted=Foot.GetLocation()+World.InverseTransformVectorNoScale(FVector(D.x,D.y,0));
            const FQuat Rotation=Foot.GetRotation();
            const FVector Line=(Foot.GetLocation()-Thigh.GetLocation()).GetSafeNormal();
            FVector Pole=FVector::VectorPlaneProject(Knee.GetLocation()-Thigh.GetLocation(),Line);
            if(Pole.SizeSquared()<1.)Pole=Footwork->Facing.GetForwardVector();
            const FVector Shift=Shifted.GetLocation()-Hips.GetLocation();
            Thigh.AddToTranslation(Shift);Knee.AddToTranslation(Shift);Foot.AddToTranslation(Shift);
            const FVector Span=Wanted-Thigh.GetLocation();
            const double Length=(Thigh.GetLocation()-Knee.GetLocation()).Size()+
                (Knee.GetLocation()-Foot.GetLocation()).Size();
            if(Length<1.)continue;
            const auto Aim=Sand::StrideWarp::reach({float(Span.X),float(Span.Y),float(Span.Z)},float(Length-.12));
            const FVector Goal=Thigh.GetLocation()+FVector(Aim.x,Aim.y,Aim.z);
            const FVector Bend=Knee.GetLocation()+Pole.GetSafeNormal()*45.;
            AnimationCore::SolveTwoBoneIK(Thigh,Knee,Foot,Bend,Goal,false,1.,1.);
            Foot.SetRotation(Rotation);
            Bones[Upper]=Thigh.GetRelativeTransform(Shifted);
            Bones[Lower]=Knee.GetRelativeTransform(Thigh);
            Bones[End]=Foot.GetRelativeTransform(Knee);
        }
    }
    void ClearKnee(FCompactPose& Bones){
        // In a deep crouch the leg can thread through a low shield. Keep
        // the grip in the palm and reach around the raised knee before
        // handing *both* colliders to Chaos, including on the last frame.
        if(Support.depth<=0||Board.Radius<=0||Bones.GetNumBones()!=65)return;
        auto Joint=[&](int I)->FTransform&{return Bones[FCompactPoseBoneIndex(I)];};
        const FTransform Hips=Joint(1)*Joint(0),Shoulder=Joint(12)*Joint(2)*Hips;
        FTransform Arm=Joint(13)*Shoulder,Elbow=Joint(14)*Arm,Hand=Joint(15)*Elbow;
        const auto Pivot=Hand.TransformPosition(Board.Palm);
        // Keep the existing grip height. Pitch is already controlled by
        // the ground clearance of the rim. Feeding pitch back into wrist
        // height otherwise makes the board rock every other frame.
        const auto N=Board.Normal.GetSafeNormal2D();
        if(N.IsNearlyZero())return;
        double Push=0;
        auto Avoid=[&](FVector P,double Radius){
            const FVector D=P-Pivot;
            const double Depth=D|N;
            const double Gap=Board.Radius+Radius-(D-N*Depth).Size();
            const double Edge=FMath::SmoothStep(0.,Radius,Gap);
            Push=FMath::Max(Push,(Depth+Board.Back+Radius+2.)*Edge);
        };
        const auto Knee=Joint(17)*Joint(16)*Hips;
        const auto Boot=Joint(18)*Knee;
        Avoid(Knee.GetLocation(),8.4);
        Avoid(.5*(Knee.GetLocation()+Boot.GetLocation()),6.5);
        Avoid(Boot.GetLocation(),5.2);
        if(Push<=.01)return;
        const auto Base=Arm.GetLocation();
        const auto Delta=Hand.GetLocation()-Base;
        const double Span=(Elbow.GetLocation()-Base).Size()+(Hand.GetLocation()-Elbow.GetLocation()).Size();
        const double Reach2D=FMath::Sqrt(FMath::Max(0.,Span*Span-Delta.Z*Delta.Z));
        const auto Target=Delta+N*(FMath::Min(Push,40.)*FMath::SmoothStep(0.f,14.f,Support.depth));
        const auto Aim=Base+Target.GetClampedToMaxSize2D(Reach2D);
        const auto Grip=Hand.GetRotation();
        const auto Pole=Elbow.GetLocation();
        AnimationCore::SolveTwoBoneIK(Arm,Elbow,Hand,Pole,Aim,false,1.,1.);
        Hand.SetRotation(Grip);
        Joint(13)=Arm.GetRelativeTransform(Shoulder);
        Joint(14)=Elbow.GetRelativeTransform(Arm);
        Joint(15)=Hand.GetRelativeTransform(Elbow);
    }
    void LastStep(FCompactPose& Bones){
        if(Bones.GetNumBones()!=65){Support={};SupportedPose.Reset();return;}
        auto Joint=[&](int I)->FTransform&{return Bones[FCompactPoseBoneIndex(I)];};
        const auto& C=Collapse;
        if(!C.span){
            if(!Footwork||!Footwork->Bound){Support={};SupportedPose.Reset();return;}
            const auto& Frame=Footwork->Frame;
            if(!Support.capture(Frame.Active&&!Frame.InAir,Frame.Stance)){SupportedPose.Reset();return;}
            // Sample after planting, reactions and hand IK. Never feed the
            // previous frame's additive collapse back into the next one.
            SupportedPose.SetNum(65);
            for(int I=0;I<65;++I)SupportedPose[I]=Joint(I);
            return;
        }
        if(SupportedPose.Num()==65)
            for(int I=0;I<65;++I)Joint(I)=SupportedPose[I];
        if(C.weight<=0)return;
        const FTransform Hips=Joint(1)*Joint(0);
        FTransform Lower=Hips;
        Lower.AddToTranslation(FVector(C.stagger,C.side,-Support.travel(C.drop)));
        // Fold both knees over the actual soles in the hurt take. The feet
        // remain planted until Chaos takes over from this evaluated pose.
        for(int I:{9,16}){
            FTransform Thigh=Joint(I)*Hips,Knee=Joint(I+1)*Thigh,Foot=Joint(I+2)*Knee;
            const auto Goal=Foot.GetLocation();
            FVector Bend=Knee.GetLocation()+FVector(45,I==9?12:-12,0);
            if(Support.depth>0){
                const FVector Root=Thigh.GetLocation();
                const FVector Pole=FVector::VectorPlaneProject(Knee.GetLocation()-Root,(Goal-Root).GetSafeNormal());
                if(Pole.SizeSquared()>.01)Bend=Knee.GetLocation()+45.*Pole.GetSafeNormal();
            }
            Thigh.SetLocation((Joint(I)*Lower).GetLocation());
            Knee.AddToTranslation(Lower.GetLocation()-Hips.GetLocation());
            Foot.AddToTranslation(Lower.GetLocation()-Hips.GetLocation());
            AnimationCore::SolveTwoBoneIK(Thigh,Knee,Foot,Bend,Goal,false,1.,1.);
            Joint(I)=Thigh.GetRelativeTransform(Lower);
            Joint(I+1)=Knee.GetRelativeTransform(Thigh);
            Joint(I+2)=Foot.GetRelativeTransform(Knee);
        }
        Joint(1)=Lower.GetRelativeTransform(Joint(0));
        auto Rotate=[&](int I,FVector Axis,float Angle){
            Joint(I).SetRotation((FQuat(Axis,Angle)*Joint(I).GetRotation()).GetNormalized());
        };
        Rotate(2,FVector::RightVector,C.bend);
        Rotate(2,FVector::UpVector,C.turn);
        Rotate(3,FVector::RightVector,C.head);
        Rotate(4,FVector::UpVector,-.7f*C.turn);
        for(int I:{6,13}){
            const float Sign=I==6?1.f:-1.f;
            Rotate(I,FVector::ForwardVector,-Sign*.30f*C.weight);
            Rotate(I+1,FVector::RightVector,-.44f*C.brace);
        }
    }
    // GroundPose suspends planting while knocked down. Correct only an
    // intruding sole on the way down and up. Preserve ankle rotation and
    // segment lengths, and leave the other leg and hip in the captured pose.
    void LandBoots(FCompactPose& Bones){
        if(!Saddle.landing()||!Footwork||!Footwork->Bound||Bones.GetNumBones()!=65)return;
        using Index=FCompactPoseBoneIndex;
        const auto& World=Footwork->World;
        const FTransform Hips=Bones[Index(1)]*Bones[Index(0)];
        for(int I=0;I<2;++I){
            if(!Body.support.usable[I].sole||!Body.support.usable[I].knee)continue;
            const Index Upper(I?9:16),Lower(I?10:17),End(I?11:18);
            FTransform Thigh=Bones[Upper]*Hips,Knee=Bones[Lower]*Thigh,Foot=Bones[End]*Knee;
            const FTransform Base=Footwork->Legs[I].Offset*Foot*World;
            const float Raise=Sand::SaddleAction::bootLift(float(Base.GetLocation().Z),
                float(Base.GetUnitAxis(EAxis::X).Z),float(Base.GetUnitAxis(EAxis::Y).Z),
                float(Base.GetUnitAxis(EAxis::Z).Z),I?1.f:-1.f);
            if(Raise<=.01f)continue;
            const auto Angle=Foot.GetRotation();
            const FVector Root=Thigh.GetLocation(),From=Foot.GetLocation()-Root;
            const double Range=(Knee.GetLocation()-Root).Size()+(Foot.GetLocation()-Knee.GetLocation()).Size()-.05;
            if(Range<1)continue;
            const FVector Want=From+World.InverseTransformVectorNoScale(FVector(0,0,Raise));
            const double Dz=FMath::Clamp(Want.Z,-Range,Range);
            const double Flat=FMath::Min(Want.Size2D(),FMath::Sqrt(FMath::Max(0.,Range*Range-Dz*Dz)));
            const FVector Goal=Root+Want.GetSafeNormal2D()*Flat+FVector(0,0,Dz);
            FVector Pole=FVector::VectorPlaneProject(Knee.GetLocation()-Root,From.GetSafeNormal());
            if(Pole.SizeSquared()<.01)Pole=FVector::UpVector;
            const FVector Bend=Knee.GetLocation()+Pole.GetSafeNormal()*45.;
            AnimationCore::SolveTwoBoneIK(Thigh,Knee,Foot,Bend,Goal,false,1.,1.);
            Foot.SetRotation(Angle);
            Bones[Upper]=Thigh.GetRelativeTransform(Hips);
            Bones[Lower]=Knee.GetRelativeTransform(Thigh);
            Bones[End]=Foot.GetRelativeTransform(Knee);
        }
    }
    void LandShield(FCompactPose& Bones)const{
        if(!Saddle.landing()||Bones.GetNumBones()!=65||Seat>0||Brace>.001f||SealHand>0)return;
        auto Local=[&](int I)->FTransform&{return Bones[FCompactPoseBoneIndex(I)];};
        auto Point=[](FVector P){return Sand::V{float(P.X),float(P.Y),float(P.Z)};};
        const FTransform Hip=Local(1)*Local(0),Chest=Local(2)*Hip,Parent=Local(12)*Chest;
        const FTransform Knee=Local(17)*Local(16)*Hip,Boot=Local(18)*Knee;
        FTransform Upper=Local(13)*Parent,Lower=Local(14)*Upper,Hand=Local(15)*Lower;
        const auto Palm=Sand::CourtAct::palm(true)*100;
        const auto Grip=Hand.TransformPosition(FVector(Palm.x,Palm.y,Palm.z));
        Sand::SaddleAction::Lift Fit;
        if(!Saddle.shield(Body,Measured.Recovery(),Point(Upper.GetLocation()),Point(Lower.GetLocation()),
            Point(Hand.GetLocation()),Point(Grip),Point(Hip.GetLocation()),Point(Chest.GetLocation()),
            Point(Knee.GetLocation()),Point(Boot.GetLocation()),Fit))return;
        const auto Angle=Hand.GetRotation();
        const FVector Bend(Fit.bend.x,Fit.bend.y,Fit.bend.z),Goal(Fit.wrist.x,Fit.wrist.y,Fit.wrist.z);
        AnimationCore::SolveTwoBoneIK(Upper,Lower,Hand,Bend,Goal,false,1.,1.);
        Hand.SetRotation(Angle);
        Local(13)=Upper.GetRelativeTransform(Parent);
        Local(14)=Lower.GetRelativeTransform(Upper);
        Local(15)=Hand.GetRelativeTransform(Lower);
    }
    // Retarget the live upper-body take to the receiving arm. Work on
    // component-space targets, leaving leg motion and root translation alone.
    void RelayHands(FPoseContext& Out)const{
        if((!Relay.left&&!Relay.moving)||Out.Pose.GetNumBones()!=65)return;
        auto Bone=[&](int I)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(I)];};
        const auto Chest=Bone(2)*Bone(1)*Bone(0);
        auto Parent=[&](int I){return Bone(I+1)*Bone(I)*Bone(I-1)*Chest;};
        const FTransform Right=Bone(8)*Parent(6),Left=Bone(15)*Parent(13);
        auto Mirror=[](FVector P){return FVector(P.X,-P.Y,P.Z);};
        auto MirrorRotation=[](FQuat Q){return FQuat(-Q.X,Q.Y,-Q.Z,Q.W);};
        for(int I:{6,13}){
            const bool IsLeft=I==13;
            const auto& Hand=IsLeft?Left:Right;
            const auto& Opposite=IsLeft?Right:Left;
            FVector End=Relay.left?Mirror(Opposite.GetLocation()):Hand.GetLocation();
            FQuat Facing=Relay.left?MirrorRotation(Opposite.GetRotation()):Hand.GetRotation();
            if(Relay.moving){
                const double Side=IsLeft?-1.:1.;
                const auto Target=Relay.palm(IsLeft);
                const FVector Grip(Target.x,Target.y,Target.z);
                const FVector Shaft(Relay.axis.x,Relay.axis.y,Relay.axis.z);
                const FQuat Closed=FRotationMatrix::MakeFromXZ(Shaft,FVector(.82,-Side*.49,-.25)).ToQuat();
                // The two hand bones carry opposite Y offsets. Rotate the
                // offset too, so both palm centres meet the same moving haft.
                const FVector Palm(1.3,-Side*4.4,-7.3);
                End=FMath::Lerp(End,Grip-Closed.RotateVector(Palm),double(Relay.meet));
                Facing=FQuat::Slerp(Facing,Closed,Relay.meet).GetNormalized();
            }
            const float Weight=Relay.left?1.f:Relay.meet;
            if(Weight<=.001f)continue;
            // End is already blended. Preserve wrist rotation after IK.
            Reach(Out,I,End,1,IsLeft?-1.f:1.f);
            Bone(I+2).SetRotation((Parent(I).GetRotation().Inverse()*Facing).GetNormalized());
        }
    }
    // Runs after every solver. Joint positions are kept exactly: a child
    // undoes its parent's section before it takes its own.
    void Fill(FCompactPose& Bones)const{
        if(Figure.plain||Bones.GetNumBones()!=65)return;
        const auto& Limits=Bones.GetBoneContainer();
        const double Life=1./FMath::Max(.5f,Size);
        auto Of=[&](int I){
            // Fingers and face joints follow the hand or the head they grow from.
            while(I>=Sand::Physique::Bones)I=Limits.GetParentBoneIndex(FCompactPoseBoneIndex(I)).GetInt();
            if(Sand::Physique::lifesize(I))return FVector(Life);
            const auto G=Figure.girth(I);
            return FVector(G.depth,G.width,1.);
        };
        for(int I=1;I<65;++I){
            const FCompactPoseBoneIndex Id(I);
            const int Parent=Limits.GetParentBoneIndex(Id).GetInt();
            const FVector Above=Parent>0?Of(Parent):FVector::OneVector;
            auto& Bone=Bones[Id];
            // A finger keeps its place on the resized palm.
            if(I<Sand::Physique::Bones)Bone.SetTranslation(Bone.GetTranslation()/Above);
            Bone.SetScale3D(Bone.GetScale3D()*Of(I)/Above);
        }
    }
    void Stand(FPoseContext& Out)const{
        if(Figure.plain||Manner<=.001f||Out.Pose.GetNumBones()!=65)return;
        auto Turn=[&](int Id,const FVector& Axis,float Angle){
            auto& Bone=Out.Pose[FCompactPoseBoneIndex(Id)];
            Bone.SetRotation((FQuat(Axis,Angle)*Bone.GetRotation()).GetNormalized());
        };
        // Heavy men roll their shoulders over the loaded leg. The eyes stay level.
        const float Roll=Figure.sway*Manner*FMath::Sin(Pace);
        Turn(2,FVector::RightVector,Figure.stoop*Manner);
        Turn(3,FVector::RightVector,-.72f*Figure.stoop*Manner);
        Turn(2,FVector::ForwardVector,Roll);
        Turn(3,FVector::ForwardVector,-.8f*Roll);
    }
    using FArm=Sand::ArmClear;
    static FArm::P3 Pt(const FVector& P){return {float(P.X),float(P.Y),float(P.Z)};}
    static FVector Pt(FArm::P3 P){return FVector(P.x,P.y,P.z);}
    // Chest, belly and head of the current pose, in component space.
    FArm Solid(FCompactPose& Bones,double Wrap)const{
        auto Bone=[&](int I)->FTransform&{return Bones[FCompactPoseBoneIndex(I)];};
        auto Of=[](const FTransform& T){return FArm::Joint{Pt(T.GetLocation()),Pt(T.GetUnitAxis(EAxis::X)),Pt(T.GetUnitAxis(EAxis::Y)),Pt(T.GetUnitAxis(EAxis::Z))};};
        const FTransform Hips=Bone(1)*Bone(0),Chest=Bone(2)*Hips,Skull=Bone(4)*Bone(3)*Chest;
        FArm Trunk;Trunk.hips=Of(Hips);Trunk.chest=Of(Chest);Trunk.skull=Of(Skull);
        Trunk.broad=float(Wrap)*(Figure.plain?1.f:Figure.chest);Trunk.deep=float(Wrap)*(Figure.plain?1.f:.45f*Figure.belly+.55f*Figure.chest);
        Trunk.limb=Figure.plain?1.f:.5f*(Figure.arm+Figure.fore);
        return Trunk;
    }
    // Lays a solved arm onto the bones and leaves the hand turned as it was.
    static void Lay(FCompactPose& Bones,int Root,const FArm::Arm& To){
        auto Bone=[&](int I)->FTransform&{return Bones[FCompactPoseBoneIndex(I)];};
        const FTransform Parent=Bone(Root-1)*Bone(2)*Bone(1)*Bone(0);
        FTransform Upper=Bone(Root)*Parent,Lower=Bone(Root+1)*Upper,Hand=Bone(Root+2)*Lower;
        const FQuat Held=Hand.GetRotation();
        auto Align=[](FTransform& Part,const FVector& From,const FVector& Goal){
            Part.SetRotation((FQuat::FindBetweenNormals(From.GetSafeNormal(),Goal.GetSafeNormal())*Part.GetRotation()).GetNormalized());
        };
        Align(Upper,Lower.GetLocation()-Upper.GetLocation(),Pt(To.elbow)-Upper.GetLocation());
        Bone(Root).SetRotation(Upper.GetRelativeTransform(Parent).GetRotation());
        Lower=Bone(Root+1)*Upper;Hand=Bone(Root+2)*Lower;
        Align(Lower,Hand.GetLocation()-Lower.GetLocation(),Pt(To.wrist)-Lower.GetLocation());
        Bone(Root+1).SetRotation(Lower.GetRelativeTransform(Upper).GetRotation());
        Bone(Root+2).SetRotation((Lower.GetRotation().Inverse()*Held).GetNormalized());
    }
    static FArm::Arm Limb(FCompactPose& Bones,int Root){
        auto Bone=[&](int I)->FTransform&{return Bones[FCompactPoseBoneIndex(I)];};
        const FTransform Upper=Bone(Root)*Bone(Root-1)*Bone(2)*Bone(1)*Bone(0),Lower=Bone(Root+1)*Upper,Hand=Bone(Root+2)*Lower;
        return {Pt(Upper.GetLocation()),Pt(Lower.GetLocation()),Pt(Hand.GetLocation())};
    }
    // In a bout the hands carry weapons and stay exactly where they are. Only
    // the elbows swing clear of the armour.
    void FreeElbows(FCompactPose& Bones)const{
        if(Bones.GetNumBones()!=65)return;
        const FArm Trunk=Solid(Bones,1.04);
        for(int Root:{6,13}){
            auto Arm=Limb(Bones,Root);
            if(Trunk.overlap(Arm)<=0)continue;
            Arm.elbow=Trunk.elbow(Arm);Lay(Bones,Root,Arm);
        }
    }
    void StageArms(FPoseContext& Out)const{
        const FArm Trunk=Solid(Out.Pose,1.);
        FArm::Arm Now[2]={Limb(Out.Pose,6),Limb(Out.Pose,13)};
        const FTransform Held=Out.Pose[FCompactPoseBoneIndex(2)]*Out.Pose[FCompactPoseBoneIndex(1)]*Out.Pose[FCompactPoseBoneIndex(0)];
        FArm::P3 Goal[2],Pole[2];
        for(int I=0;I<2;++I){
            Goal[I]=Now[I].wrist;Pole[I]=Now[I].elbow-Now[I].shoulder;
            if(Staged.HandWeight[I]>.001f){
                const FVector Aim=Staged.Clasped?Held.TransformPosition(Staged.Hand[I]):Staged.Hand[I];
                Goal[I]=Pt(FMath::Lerp(Pt(Now[I].wrist),Aim,double(Staged.HandWeight[I])));
                const FArm::P3 Hang{-.25f,I?-.74f:.74f,-1};
                Pole[I]=Pole[I].unit()*(1-Staged.HandWeight[I])+Hang*Staged.HandWeight[I];
            }
        }
        auto Solve=[&](int I,FArm::P3 Shift,const FArm::Arm* Other){
            const float A=(Now[I].elbow-Now[I].shoulder).len(),B=(Now[I].wrist-Now[I].elbow).len();
            return Trunk.solve(Now[I].shoulder,Goal[I]+Shift,Pole[I],A,B,Other);
        };
        FArm::P3 Shift;FArm::Arm Arm[2];
        for(int K=0;K<(Staged.Paired?8:1);++K){
            Arm[0]=Solve(0,Shift,nullptr);Arm[1]=Solve(1,Shift,&Arm[0]);
            // One haft: whatever stops one hand moves both.
            const auto R=Arm[0].wrist-(Goal[0]+Shift),L=Arm[1].wrist-(Goal[1]+Shift);
            if(R.len()<.15f&&L.len()<.15f)break;
            Shift=Shift+(R+L)*.6f;
        }
        for(int I=0;I<2;++I)Lay(Out.Pose,I?13:6,Arm[I]);
    }
    // Story scenes. The takes supply weight and fingers, the authored turns
    // supply intent, and the contacts are solved last so nothing slides.
    void Perform(FPoseContext& Out){
        Sample(Out,A,Staged.TimeA);
        if(B&&Staged.Mix<.999f){
            FPoseContext Old(Out);Sample(Old,B,Staged.TimeB);
            for(FCompactPoseBoneIndex Id:Out.Pose.ForEachBoneIndex()){
                FTransform Joint;Joint.Blend(Old.Pose[Id],Out.Pose[Id],Staged.Mix);Out.Pose[Id]=Joint;
            }
        }
        if(Out.Pose.GetNumBones()!=65)return;
        const auto& Bones=Out.Pose.GetBoneContainer();
        if(StagedOver&&Staged.Layer>.001f){
            FPoseContext Upper(Out);Sample(Upper,StagedOver,Staged.TimeOver);
            for(FCompactPoseBoneIndex Id:Out.Pose.ForEachBoneIndex()){
                auto Up=Id;
                while(Up.GetInt()>2)Up=Bones.GetParentBoneIndex(Up);
                if(Up.GetInt()!=2)continue;
                FTransform Joint;Joint.Blend(Out.Pose[Id],Upper.Pose[Id],Staged.Layer);Out.Pose[Id]=Joint;
            }
        }
        auto Bone=[&](int I)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(I)];};
        Bone(1).AddToTranslation(Staged.Hip);
        for(int I=1;I<19;++I)
            Bone(I).SetRotation((Staged.Turn[I]*Bone(I).GetRotation()).GetNormalized());
        for(int I=0;I<2;++I){
            if(Staged.FootWeight[I]>.001f){
                const int N=I?16:9;
                const FTransform Now=Bone(N+2)*Bone(N+1)*Bone(N)*Bone(1)*Bone(0);
                const FTransform Goal((Staged.Sole[I]*Now.GetRotation()).GetNormalized(),
                    FMath::Lerp(Now.GetLocation(),Staged.Foot[I],double(Staged.FootWeight[I])));
                OnTread(Out,N,Goal);
            }
        }
        StageArms(Out);
        for(int I=0;I<2;++I){
            if(Staged.PalmWeight[I]>.001f){
                const int N=I?13:6;
                const auto Arm=Bone(N+1)*Bone(N)*Bone(N-1)*Bone(2)*Bone(1)*Bone(0);
                Bone(N+2).SetRotation(FQuat::Slerp(Bone(N+2).GetRotation(),
                    Arm.GetRotation().Inverse()*(Staged.Clasped?(Bone(2)*Bone(1)*Bone(0)).GetRotation()*Staged.Palm[I]:Staged.Palm[I]),double(Staged.PalmWeight[I])).GetNormalized());
            }
        }
    }
    virtual bool Evaluate(FPoseContext& Out) override{
        const bool Done=Compose(Out);
        if(Branch==INDEX_NONE&&!Staged.On&&Done&&A)FreeElbows(Out.Pose);
        if(Branch==INDEX_NONE)Fill(Out.Pose);
        return Done;
    }
    bool Compose(FPoseContext& Out){
        if(Branch!=INDEX_NONE){
            Out.ResetToRefPose();
            if(Frozen.Num()!=Out.Pose.GetNumBones()||!Frozen.IsValidIndex(Branch))return true;
            // The same skin weights close around the branch pivot on the two
            // complementary meshes. Keep ancestor transforms at the pivot.
            for(FCompactPoseBoneIndex Bone:Out.Pose.ForEachBoneIndex())Out.Pose[Bone]=Frozen[Bone.GetInt()];
            if(!Branch)return true; // Whole frozen pose with complementary section masks.
            Out.Pose[FCompactPoseBoneIndex(0)]=FTransform(FQuat::Identity,FVector::ZeroVector,FVector(.0001));
            Out.Pose[FCompactPoseBoneIndex(1)]=FTransform::Identity;
            if(Branch==11||Branch==18){
                Out.Pose[FCompactPoseBoneIndex(Branch-1)]=FTransform::Identity;
                Out.Pose[FCompactPoseBoneIndex(Branch-2)]=FTransform::Identity;
            }
            if(Branch==4||Branch==6||Branch==13){
                Out.Pose[FCompactPoseBoneIndex(2)]=FTransform::Identity;
                Out.Pose[FCompactPoseBoneIndex(Branch-1)]=FTransform::Identity;
            }
            Out.Pose[FCompactPoseBoneIndex(Branch)]=FTransform(FQuat::Identity,FVector::ZeroVector,FVector(10000));
            return true;
        }
        if(!A){Out.ResetToRefPose();return true;}
        if(Staged.On){Perform(Out);return true;}
        Sample(Out,A,TimeA);
        const bool Weighted=Out.Pose.GetNumBones()==65&&Hurt.entering;
        if(B && (T<.999f||Weighted)){
            FPoseContext Old(Out); Sample(Old,B,TimeB);
            if(HurtBase&&Hurt.leaving&&Out.Pose.GetNumBones()==65){
                FPoseContext Prior(Out);Sample(Prior,HurtBase,Hurt.at);
                for(int Id=1;Id<=18;++Id){
                    const FCompactPoseBoneIndex Bone(Id);
                    FTransform Held;
                    Held.Blend(Prior.Pose[Bone],Old.Pose[Bone],Hurt.weight(Id));
                    Old.Pose[Bone]=Held;
                }
            }
            for(FCompactPoseBoneIndex Bone:Out.Pose.ForEachBoneIndex()){
                FTransform Tmp;
                const float Alpha=Weighted?T*Hurt.weight(Bone.GetInt()):T;
                Tmp.Blend(Old.Pose[Bone],Out.Pose[Bone],Alpha);
                Out.Pose[Bone]=Tmp;
            }
        }
        Measured.Apply(Out.Pose);
        // Restore the authored shield stance above the moving pelvis after
        // the gait capture. The hand target and hit response still run last.
        if(GuardTake&&ShieldStep.weight>0&&Out.Pose.GetNumBones()==65&&
           (A!=GuardTake||T<.999f||Measured.Alpha>.001f)){
            FPoseContext GuardPose(Out);
            Sample(GuardPose,GuardTake,ShieldStep.at);
            const auto& Bones=Out.Pose.GetBoneContainer();
            const auto Parent=[&](int Id){
                return Bones.GetParentBoneIndex(FCompactPoseBoneIndex(Id)).GetInt();
            };
            for(FCompactPoseBoneIndex Id:Out.Pose.ForEachBoneIndex()){
                if(!Sand::GuardStride::upper(Id.GetInt(),Parent))continue;
                FTransform Joint;
                Joint.Blend(Out.Pose[Id],GuardPose.Pose[Id],ShieldStep.weight);
                Out.Pose[Id]=Joint;
            }
        }
        // Only the horse sets neck indices. The proxy has its own copy,
        // so evaluation on animation threads never reads the live component.
        if(Rein.Tension>.0001f){
            const auto& Bones=Out.Pose.GetBoneContainer();
            for(int i=0;i<3;i++){
                if(Rein.Neck[i]==INDEX_NONE)continue;
                auto Joint=Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Rein.Neck[i]));
                if(Joint.GetInt()==INDEX_NONE)continue;
                FQuat Basis=FQuat::Identity;
                for(auto P=Bones.GetParentBoneIndex(Joint);P.GetInt()!=INDEX_NONE;P=Bones.GetParentBoneIndex(P))
                    Basis=Out.Pose[P].GetRotation()*Basis;
                // Distribute flexion from the withers toward the poll.
                const double Weight=Rein.Tension*(i==0?.26:i==1?.39:.35);
                FQuat Bend=FQuat(FVector::UpVector,-.51*Weight)*FQuat(Rein.LiftAxis,.146*Weight);
                auto& LocalJoint=Out.Pose[Joint];
                LocalJoint.SetRotation((Basis.Inverse()*Bend*Basis*LocalJoint.GetRotation()).GetNormalized());
            }
        }
        if(Ready>.001f){
            FVector WeaponGoal(31,36,103),ShieldGoal(36,-31,116);
            if(!Body.low&&!Body.oneLeg&&Seat<=0&&Crowd<=0&&Oath<=0&&SealHand<=0&&Brace<=.001f){
                const auto& H=Measured.Hips;
                const auto Offset=[&](bool Left){
                    const auto D=Measured.Active.carry(Left,Measured.Alpha,float(H.X),float(H.Y),float(H.Z));
                    return FVector(D.x,D.y,D.z);
                };
                WeaponGoal+=Offset(false);ShieldGoal+=Offset(true);
            }
            if(!Body.low)Reach(Out,6,WeaponGoal,Ready,1);
            if(!Body.low&&(!Body.active||Body.shieldArm))Reach(Out,13,ShieldGoal,Ready,-1);
        }
        if((!Body.active||Body.shieldArm)&&SupportPose.side[0].reach<=.001f)
            Reach(Out,13,FVector(46,-10,135+GuardLift),Brace,-1);
        if((Labor>0||Flinch>0) && Out.Pose.GetNumBones()==65){
            auto& Chest=Out.Pose[FCompactPoseBoneIndex(2)];
            auto& Neck=Out.Pose[FCompactPoseBoneIndex(3)];
            Chest.SetRotation(FQuat(FVector::RightVector,Labor*(.12+.052*Drag))*Chest.GetRotation());
            Neck.SetRotation(FQuat(FVector::ForwardVector,.19*Flinch*Drag)*Neck.GetRotation());
        }
        Stand(Out);
        // A short additive bow and a socket-space IK target for the signet.
        // The underlying spine, wrist rotation and fingers retain the team's idle take.
        if(Oath>0 && Out.Pose.GetNumBones()==65){
            for(int Id:{2,3}){
                auto& Bone=Out.Pose[FCompactPoseBoneIndex(Id)];
                Bone.SetRotation((FQuat(FVector::RightVector,(Id==2?.23:.21)*Oath)*Bone.GetRotation()).GetNormalized());
            }
            if(SealHand<=0)Reach(Out,6,FVector(23,4,121),Oath,1);
        }
        if(Crowd>0 && Out.Pose.GetNumBones()==65){
            float Clap=FMath::Abs(FMath::Sin(Beat*5.3f));
            float Lift=FMath::Max(Lean,.23f+.22f*FMath::Sin(Beat*1.4f));
            // Use procedural reaches only in the remaining gesture envelope.
            const float Gesture=FMath::Max(Lift,Labor)*Measured.Active.freeHands(Measured.Alpha);
            float Height=99+Lift*(80+14*Drag)+Labor*(16+12*Drag);
            float Gap=5+Clap*(19+Lean*17);
            Reach(Out,6,FVector(44+11*Labor*Drag,Gap,Height),Gesture,1);
            Reach(Out,13,FVector(43,-Gap,Height-28*Labor),Gesture,-1);
        }
        if(Crawl>0 && Out.Pose.GetNumBones()==65){
            auto& Hips=Out.Pose[FCompactPoseBoneIndex(1)];
            const FVector SupportCentre(0,SupportPose.shift,20.+SupportPose.lift);
            Hips.SetTranslation(FMath::Lerp(Hips.GetTranslation(),SupportCentre,double(Crawl)));
            Hips.SetRotation(FQuat(FVector(-FMath::Sin(Tilt),FMath::Cos(Tilt),0),1.32*Crawl)*Hips.GetRotation());
            auto Curl=[&](int Id,double Angle){
                auto& B=Out.Pose[FCompactPoseBoneIndex(Id)];
                B.SetRotation(FQuat(FVector::RightVector,Angle*Crawl)*B.GetRotation());
            };
            Curl(2,-.24);Curl(3,-.78);
            for(int I=0;I<2;++I){
                const int Thigh=I?9:16;
                const auto& Leg=SupportPose.side[I];
                if(!Body.support.usable[I].knee)continue;
                Curl(Thigh,Leg.thigh);Curl(Thigh+1,Leg.knee);
                if(Body.support.usable[I].sole)Curl(Thigh+2,Leg.ankle);
            }
        }
        if(Seat>0 && Out.Pose.GetNumBones()==65){
            auto& Hips=Out.Pose[FCompactPoseBoneIndex(1)];
            // Compose the pelvis and upper spine separately. The desired foot
            // location stays relative to the saddle, never the displaced hips.
            auto Offset=[](const Sand::RiderTarget& P){return FVector(P.forward,P.right,P.up);};
            auto TiltBy=[](const Sand::RiderTarget& P){
                return FQuat(FVector::ForwardVector,-P.bank)*FQuat(FVector::RightVector,P.pitch);
            };
            using Fit=Sand::SaddleFit;
            const FTransform SeatBase(FQuat::Identity,FVector(0,0,Fit::hip(Treads.Adjustable)));
            Hips.SetTranslation(SeatBase.GetTranslation()+Offset(Rider.pelvis));
            Hips.SetRotation(TiltBy(Rider.pelvis).GetNormalized());
            auto& Spine=Out.Pose[FCompactPoseBoneIndex(2)];
            const FQuat UpperTilt=FQuat(FVector::ForwardVector,-Treads.Support.bank)*
                FQuat(FVector::RightVector,Treads.Support.pitch*.64)*TiltBy(Rider.back)*FQuat(FVector::RightVector,.11);
            Spine.SetRotation((Hips.GetRotation().Inverse()*UpperTilt*Spine.GetRotation()).GetNormalized());
            for(int N:{9,16}){
                double Sign=N==9?1:-1;
                auto& Leg=Out.Pose[FCompactPoseBoneIndex(N)];
                auto& Knee=Out.Pose[FCompactPoseBoneIndex(N+1)];
                auto& Foot=Out.Pose[FCompactPoseBoneIndex(N+2)];
                FQuat Thigh=FQuat(FVector::ForwardVector,.84*Sign)*FQuat(FVector::RightVector,-.71);
                Leg.SetRotation(FQuat::Slerp(Leg.GetRotation(),Thigh,Seat));
                Knee.SetRotation(FQuat::Slerp(Knee.GetRotation(),Thigh.Inverse()*FQuat(FVector::RightVector,.44),Seat));
                Foot.SetRotation(FQuat::Slerp(Foot.GetRotation(),FQuat(FVector::RightVector,-.36),Seat));
                const auto& Goal=N==9?Rider.rightFoot:Rider.leftFoot;
                FTransform Stirrup=Foot*Knee*Leg*SeatBase;
                Stirrup.AddToTranslation(Offset(Goal));
                Stirrup.SetRotation((TiltBy(Goal)*Stirrup.GetRotation()).GetNormalized());
                Stirrup=Stirrup*Out.Pose[FCompactPoseBoneIndex(0)];
                if(Treads.Valid||Rider.contactWeight>0){
                    // The toe rests on the load-bearing bar. Retain the
                    // rider's ankle roll and pitch around this contact.
                    const FQuat Angle=FQuat(FVector::UpVector,.076*Sign)
                        *FQuat(FVector::RightVector,Fit::pitch(Treads.Adjustable))
                        *TiltBy(Goal);
                    const auto& Rest=N==9?Sand::SaddleMotion::rightRest:Sand::SaddleMotion::leftRest;
                    const FVector Held=FVector(Rest.forward,Rest.right,Fit::Tread-Fit::Origin+Fit::lift(Treads.Adjustable))+Offset(Goal);
                    const FVector Sole=Treads.Valid?Treads.Bearing[N==9?0:1]:Held;
                    const FTransform Target(Angle.GetNormalized(),Sole-Angle.RotateVector(FTreadPose::Ball()));
                    Stirrup.BlendWith(Target,Rider.contactWeight);
                }
                OnTread(Out,N,Stirrup);
            }
        }
        if(Down>0 && Out.Pose.GetNumBones()==65){
            // Share the same depth with the pre-existing symmetric limp.
            const float Dip=CanDip()?FMath::Max(0.f,Down-Body.reaction.sink/23):Down;
            Out.Pose[FCompactPoseBoneIndex(1)].AddToTranslation(FVector(0,0,-Dip*23));
            for(int N:{9,16}){
                if(Body.active&&!Body.support.usable[N==9?1:0].knee)continue;
                auto& Thigh=Out.Pose[FCompactPoseBoneIndex(N)];
                auto& Calf=Out.Pose[FCompactPoseBoneIndex(N+1)];
                Thigh.SetRotation(FQuat(FVector::RightVector,-.74*Dip)*Thigh.GetRotation());
                Calf.SetRotation(FQuat(FVector::RightVector,1.44*Dip)*Calf.GetRotation());
            }
        }
        if(Body.active&&Out.Pose.GetNumBones()==65){
            auto Twist=[&](int I,FVector Axis,float Angle){
                auto& Part=Out.Pose[FCompactPoseBoneIndex(I)];
                Part.SetRotation((FQuat(Axis,Angle)*Part.GetRotation()).GetNormalized());
            };
            auto& Hip=Out.Pose[FCompactPoseBoneIndex(1)];
            Hip.AddToTranslation(FVector(0,Body.oneLeg?6.:0.,(Body.hop*12-Body.drop)*(1-Crawl)*(1-Seat)));
            Twist(2,FVector::RightVector,Body.chestPitch);
            Twist(2,FVector::ForwardVector,Body.chestRoll+Body.shake);
            Twist(2,FVector::UpVector,Body.turn);
            Twist(3,FVector::RightVector,Body.head-Body.chestPitch*.37f);
            Twist(6,FVector::ForwardVector,-2*Body.shake);
            Twist(3,FVector::UpVector,.62f*Body.lookYaw);
            Twist(3,FVector::RightVector,.55f*Body.lookPitch);
            Twist(4,FVector::UpVector,.38f*Body.lookYaw);
            Twist(4,FVector::RightVector,.45f*Body.lookPitch);
            if(Body.release>.001f){
                Reach(Out,13,FVector(9+9*Body.sway,-41-5*Body.sway,79+3*Body.sway),Body.release*Hurt.lower,-1);
                Twist(15,FVector::ForwardVector,.24f*Body.release);
            }
            if(Body.oneLeg){
                Twist(9,FVector::RightVector,-.38f+.26f*Body.hop);
                Twist(10,FVector::RightVector,.77f-.53f*Body.hop);
                Twist(11,FVector::RightVector,-.39f+.27f*Body.hop);
                Twist(6,FVector::ForwardVector,.64f-.22f*Body.hop);
            }
            if(Saddle.strike>.001f){
                // The existing take supplies the wind-up. Extend outside the
                // mane, with the shield arm still beside the other rein.
                Twist(2,FVector::RightVector,.16f*Saddle.strike);
                Twist(2,FVector::ForwardVector,-.12f*Saddle.strike);
                Twist(3,FVector::RightVector,.075f*Saddle.strike);
                Reach(Out,6,FVector(98,41,123),.94f*Saddle.strike,1);
                if(Body.shieldArm)Reach(Out,13,FVector(39,-39,121),.57f*Saddle.strike,-1);
            }
            if(Saddle.landing()&&!Body.support.grounded){
                Twist(2,FVector::UpVector,.28f*Saddle.twist);
                Twist(3,FVector::RightVector,.19f*FMath::Abs(Saddle.twist));
                Twist(2,FVector::ForwardVector,-.23f*Saddle.twist);
                for(int I=0;I<2;++I){
                    const auto& Limb=Body.support.usable[I];
                    const int Leg=I?9:16;
                    const double Side=I?1.:-1.;
                    if(Limb.knee&&Saddle.peel>.001f){
                        // Release the stirrups over the first part of the
                        // existing fall instead of snapping both legs closed.
                        const auto PoseLeg=[&](int Id,FQuat Target){
                            auto& Joint=Out.Pose[FCompactPoseBoneIndex(Id)];
                            Joint.SetRotation(FQuat::Slerp(Joint.GetRotation(),Target,double(Saddle.peel)).GetNormalized());
                        };
                        const FQuat Mounted=FQuat(FVector::ForwardVector,.84*Side)*FQuat(FVector::RightVector,-.71);
                        PoseLeg(Leg,Mounted);
                        PoseLeg(Leg+1,Mounted.Inverse()*FQuat(FVector::RightVector,.44));
                        if(Limb.sole)PoseLeg(Leg+2,FQuat(FVector::RightVector,-.36));
                    }
                    if(Limb.knee){
                        const float Load=Saddle.fold[I]*(1-.66f*Saddle.peel);
                        Twist(Leg,FVector::RightVector,-.69f*Load);
                        Twist(Leg+1,FVector::RightVector,1.06f*Load);
                        if(Limb.sole)Twist(Leg+2,FVector::RightVector,-.27f*Load);
                    }
                    if(Saddle.reach[I]>.001f){
                        const FVector Goal=I?FVector(23,59,103):FVector(18,-53,123);
                        Reach(Out,I?6:13,Goal,Saddle.reach[I],I?1:-1);
                    }
                }
            }
            // One target per available arm, after torso and pelvis adjustments.
            for(int I=0;I<2;++I){
                if(I==1&&LowArm.active){
                    const auto& P=LowArm.goal;
                    Reach(Out,6,FVector(P.x,P.y,P.z),1,1,&LowArm);
                    continue;
                }
                const auto& Arm=SupportPose.side[I];
                if(Arm.reach<=.001f)continue;
                Reach(Out,I?6:13,FVector(Arm.wrist.x,Arm.wrist.y,Arm.wrist.z),Arm.reach,I?1:-1);
            }
            Recoil(Out);
        }
        WarpStride(Out.Pose);
        if(Footwork)Footwork->Apply(Out.Pose);
        StepAttack(Out);
        LandBoots(Out.Pose);
        LandShield(Out.Pose);
        if(SealHand>0&&Out.Pose.GetNumBones()==65){
            // ClaspR closes around local +X. Constrain the centre of that
            // grasp to the stamp, then express its rotation in forearm space.
            const FQuat Grip(FVector::RightVector,-UE_DOUBLE_PI*.5);
            const FVector Palm(1.3,-4.4,-7.3);
            const FVector Goal(42.3,9.1,103.69+SealLift);
            Reach(Out,6,Goal-Grip.RotateVector(Palm),SealHand,1);
            auto Bone=[&](int I)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(I)];};
            const auto Arm=Bone(7)*Bone(6)*Bone(5)*Bone(2)*Bone(1)*Bone(0);
            Bone(8).SetRotation(FQuat::Slerp(Bone(8).GetRotation(),Arm.GetRotation().Inverse()*Grip,
                double(SealHand)).GetNormalized());
        }
        // The killing take already supplied the swing. Lead the retreat with
        // the shoulder, delay the head, then guide the hand before grip IK.
        if((Coda.gaze>0||Coda.bow>0||Coda.reach>0)&&Out.Pose.GetNumBones()==65){
            auto TiltBone=[&](int Id,float Pitch,float Yaw){
                auto& Local=Out.Pose[FCompactPoseBoneIndex(Id)];
                const FQuat Delta=FQuat(FVector::UpVector,Yaw)*FQuat(FVector::RightVector,Pitch);
                Local.SetRotation((Delta*Local.GetRotation()).GetNormalized());
            };
            TiltBone(2,Coda.bow,Coda.turn);
            TiltBone(3,Coda.gaze*.64f,Coda.look*.61f-Coda.turn*.42f);
            TiltBone(4,Coda.gaze*.36f,Coda.look*.39f-Coda.turn*.31f);
            Reach(Out,6,FVector(Coda.wrist.x,Coda.wrist.y,Coda.wrist.z),Coda.reach,1);
        }
        RaiseMace(Out);
        if(Spear.weight>0&&Coda.reach<=0){
            if((FMath::Abs(Spear.turn)>.001f||FMath::Abs(Spear.lean)>.001f)&&Out.Pose.GetNumBones()==65){
                // Put the chest behind the point before solving the arm. The
                // wrist goal is in component space and does not follow it.
                auto Bone=[&](int I)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(I)];};
                const auto Parent=Bone(1)*Bone(0);
                const auto Twist=FQuat(FVector::UpVector,Spear.turn)*FQuat(FVector::RightVector,Spear.lean);
                auto& Chest=Bone(2);
                const auto Basis=Parent.GetRotation();
                Chest.SetRotation((Basis.Inverse()*Twist*Basis*Chest.GetRotation()).GetNormalized());
                // Keep the eyes on the rival through the whole turn.
                const auto Root=(Chest*Parent).GetRotation();
                auto& Neck=Bone(3);
                const auto Look=FQuat::Slerp(FQuat::Identity,Twist.Inverse(),.82);
                Neck.SetRotation((Root.Inverse()*Look*Root*Neck.GetRotation()).GetNormalized());
            }
            const auto& P=Spear.wrist;
            Reach(Out,6,FVector(P.x,P.y,P.z),Spear.weight,1);
        }
        RelayHands(Out);
        const int MainArm=Relay.left?13:6;
        if(WeaponHand.offset.len()>7&&GuardPlane.outward.x<-.25f&&Out.Pose.GetNumBones()==65){
            // Retract the real wrist with two-bone IK. Neither the attachment
            // offset nor the edge is teleported through the other actor.
            auto Bone=[&](int I)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(I)];};
            const auto Parent=Bone(MainArm-1)*Bone(2)*Bone(1)*Bone(0);
            const auto Hand=Bone(MainArm+2)*Bone(MainArm+1)*Bone(MainArm)*Parent;
            const auto& O=WeaponHand.offset;
            const auto P=Hand.TransformPosition(FVector(O.x,O.y,O.z));
            const auto Shift=GuardPlane.correction({float(P.X),float(P.Y),float(P.Z)});
            if(Shift.len()>.03f)RecoilChain(Out,MainArm,Parent,Parent,Relay.left?0:1,nullptr,.12f,Shift);
        }
        SeatGrip(Out,MainArm,WeaponHand,WeaponHistory);
        if(!Relay.left)SeatGrip(Out,13,ShieldHand,ShieldHistory,&WeaponHand);
        LastStep(Out.Pose);
        ClearKnee(Out.Pose);
        return true;
    }
};
FAnimInstanceProxy* UCastMotion::CreateAnimInstanceProxy(){return new FCastProxy(this);}
void UCastMotion::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy){delete static_cast<FCastProxy*>(Proxy);}
#endif
