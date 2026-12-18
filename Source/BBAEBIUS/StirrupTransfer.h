#pragma once
#include "StirrupFit.h"

namespace Sand {
// Coordinate the existing C05 clock with a pair of fully seated C15 targets.
// All positions are in cm relative to the parked horse (+X forward, +Y right).
// See Docs/Noon/C16.md. War Horse by vinish.dev, CC BY 4.0.
class StirrupTransfer {
public:
    using Fit=StirrupFit;
    using Clock=SaddleTransfer;
    struct Sample {
        V seat,grip,ground;              // the near handhold and standing origin
        Fit::Sample left,right;         // hip means the seated hip even while on foot
        float upper=31.03256f,lower=31.63052f; // shoulder to elbow, elbow to wrist
    };
    struct Foot {
        Fit::Pose tack;
        Fit::Frame boot;
        V hip,knee,ankle;
    };
    // Vertical support forces in multiples of the rider's weight.
    // These are distinct from the contact weights that lock the limbs.
    struct Load {
        float leftFloor=0,rightFloor=0,leftBar=0,rightBar=0,grip=0,saddle=0;
        float total()const{return leftFloor+rightFloor+leftBar+rightBar+grip+saddle;}
    };
    struct Arm {
        V shoulder,elbow,wrist;
        Fit::Frame hand; // X along the handle
    };
    enum class Status { Idle,Ready,Input,Tack,Leg,Fall,Grip };
    struct Step {
        Clock::Step motion;
        Foot left,right;
        Arm arm;
        Load load;
        Status status=Status::Idle;
    };
    // Slot 7, mirrored pommel edge. Each callback skins a bind-pose
    // point in horse space. Keep the Neck1 contribution while idling.
    template<class Spine,class Chest,class Neck>
    static V handhold(bool right,Spine spine,Chest chest,Neck neck){
        const V v{17.811085f,right?19.925272f:-19.925272f,172.371089f};
        return spine(v)*.30296788f+chest(v)*.60357061f+neck(v)*.09346151f;
    }
    // Local skin contact on the rider's closed hand (ClaspL/R = 1).
    static V contact(bool right){
        return {2.24598f,right?-5.36382f:5.36382f,-10.34073f};
    }
    bool active()const{return clock.active();}
    const Step& current()const{return last;}
    void reset(){*this=StirrupTransfer{};}
private:
    Clock clock;
    Step last{};
    Clock::Pose stand{};
    bool mirror=false,down=false;
    V floor{};
    static float ease(float t,float a,float b){
        const float u=cap((t-a)/(b-a));
        return u*u*(3-2*u);
    }
    static RiderOffset point(V v){return {v.x,v.y,v.z};}
    static V xyz(RiderOffset v){return {v.forward,v.right,v.up};}
    static V flip(V v){return {v.x,-v.y,v.z};}
    static Clock::Pose reflect(Clock::Pose p){
        const auto old=p;
        p.pelvis.right*=-1;p.hand.right*=-1;p.yaw*=-1;
        p.left=point(flip(xyz(old.right)));p.right=point(flip(xyz(old.left)));
        p.leftYaw=-old.rightYaw;p.rightYaw=-old.leftYaw;
        p.leftPitch=old.rightPitch;p.rightPitch=old.leftPitch;
        p.leftWeight=old.rightWeight;p.rightWeight=old.leftWeight;
        return p;
    }
    static bool usable(const V& v){
        return riderFinite(v.x)&&riderFinite(v.y)&&riderFinite(v.z)&&dot(v,v)<1.e6f;
    }
    static Status prepare(const Sample& s,bool right,Clock::Site& site,Step& out){
        if(!usable(s.seat)||!usable(s.grip)||!usable(s.ground)||
           s.left.right||!s.right.right||(s.ground.y>0)!=right||s.grip.y*s.ground.y<=0)return Status::Input;
        if(Fit::solve(s.left,out.left.tack)!=Fit::Status::Ready||
           Fit::solve(s.right,out.right.tack)!=Fit::Status::Ready)return Status::Tack;
        auto local=[&](V p){return point(right?flip(p):p);};
        site={local(s.seat),local(right?out.right.tack.plate:out.left.tack.plate),
              local(right?out.left.tack.plate:out.right.tack.plate),
              local(s.grip),local(s.ground),0,SaddleFit::pitch(true)};
        return Status::Ready;
    }
    static float heading(const Fit::Frame& f){
        return atan2f(f.forward.y,f.forward.x);
    }
    static float tilt(const Fit::Frame& f){
        return asinf(cap(-f.forward.z,-1.f,1.f));
    }
    static float wrap(float a){return atan2f(sinf(a),cosf(a));}
    static Fit::Frame axes(float yaw,float pitch,float roll=0){
        const V x=dir(yaw),y=x.right();
        const V up=x*sinf(pitch)+Up*cosf(pitch);
        const V front=cross(y,up);
        const V z=up*cosf(roll)-y*sinf(roll);
        return {front,cross(z,front),z};
    }
    static Fit::Frame blend(const Fit::Frame& a,const Fit::Frame& b,float t){
        if(t<=0)return a;
        if(t>=1)return b;
        const V front=mix(a.forward,b.forward,t).unit();
        const V up=cross(front,mix(a.right,b.right,t)).unit();
        return {front,cross(up,front),up};
    }
    // When the rider is beside the horse, the target boot and the prepared
    // iron move separately. Approach the plate from behind the heel.
    V approach(Foot& foot,const Sample& s,const Clock::Pose& p,float t,bool right)const{
        const auto& bar=foot.tack;
        const bool lead=right==mirror;
        const float side=right?1.f:-1.f;
        const float enter=lead?.525f:.86f,land=lead?.59f:.92f;
        const V gate=bar.plate-bar.boot.forward*(lead?16.8f:18.f)+bar.boot.up*1.4f;
        if(t>=land||(!lead&&t>=enter)){
            foot.boot=bar.boot;
            if(down&&t>.94f)return xyz(right?p.right:p.left);
            return mix(gate,bar.plate,ease(t,enter,land));
        }
        if(lead){
            const auto& rest=right?stand.right:stand.left;
            const float yaw=right?stand.rightYaw:stand.leftYaw;
            const float pitch=right?stand.rightPitch:stand.leftPitch;
            const float wind=ease(t,.275f,.45f);
            V ball=mix(xyz(rest),gate,wind);
            ball.y=rest.right+(gate.y-rest.right)*ease(t,.41f,enter);
            ball.z=rest.up+(gate.z-rest.up)*ease(t,.273f,enter);
            // Stay clear of the ground, then turn and point the toe down
            // during the lift. Straighten before the toe enters the arch.
            const float tip=.52f*ease(t,.286f,.38f)*(1-ease(t,.50f,.551f));
            const float roll=-side*.41f*ease(t,.29f,.365f)*(1-ease(t,.365f,.47f));
            const float turn=wrap(heading(bar.boot)-yaw)*ease(t,.275f,.455f);
            foot.boot=axes(yaw+turn,pitch+(tilt(bar.boot)-pitch)*wind+tip,roll);
            foot.boot=blend(foot.boot,bar.boot,ease(t,.524f,.556f));
            return mix(ball,bar.plate,ease(t,enter,land));
        }
        foot.boot=axes(right?p.rightYaw:p.leftYaw,right?p.rightPitch:p.leftPitch);
        V ball=xyz(right?p.right:p.left);
        // Clear the supporting leg, then pass over the croup on the C05 arc.
        ball.z+=3.4f*ease(t,.30f,.345f)*(1-ease(t,.345f,.455f));
        ball.x-=26*ease(t,.30f,.435f)*(1-ease(t,.50f,.61f));
        const float arc=10.f*ease(t,.536f,.66f)*(1-ease(t,.688f,.816f));
        if(t<.688f)return ball-Up*arc;
        const V over=s.seat+V{-50,side*(-54+108*ease(t,.536f,.816f)),27};
        const float lower=ease(t,.688f,enter);
        foot.boot=blend(foot.boot,bar.boot,lower);
        return mix(over,gate,lower)-Up*arc;
    }
    V direction(const Foot& foot,float t,float yaw,bool lead,float side)const{
        const V seated=foot.tack.saddleFront*.5f+V{0,side,0};
        // Splay both knees a little on the ground. The far knee sweeps
        // backwards, points up over the croup, then opens on the other side.
        if(lead){
            const V out=mix(dir(yaw+side*.32f),V{1,side*.22f,0},ease(t,.216f,.415f));
            return mix(out,seated,ease(t,.53f,.66f));
        }
        const float start=stand.yaw+side*.32f;
        const float arc=start+(-side*1.1f-start)*ease(t,.28f,.53f);
        V guide=mix(dir(arc),V{.2f,0,1},ease(t,.448f,.60f));
        guide=mix(guide,V{0,side,0},ease(t,.581f,.76f));
        return mix(guide,seated,ease(t,.79f,.932f));
    }
    bool leg(Step& step,const Sample& s,bool right)const{
        auto& foot=right?step.right:step.left;
        auto& p=step.motion.pose;
        const auto& rig=right?s.right:s.left;
        const float t=step.motion.progress;
        const bool lead=right==mirror;
        const V ball=approach(foot,s,p,t,right);
        const V sole{SaddleFit::Toe,0,-SaddleFit::Depth};
        foot.ankle=ball-foot.boot.rotate(sole);
        const V seat=rig.hip-s.seat,front=dir(p.yaw);
        foot.hip=xyz(p.pelvis)+front*seat.x+front.right()*seat.y+Up*seat.z;
        const V delta=foot.ankle-foot.hip;
        const float d=delta.len();
        if(d<11||d<fabsf(rig.thigh-rig.calf)+.1f||d>rig.thigh+rig.calf-.05f)return false;
        const V line=delta*(1/d);
        const V hint=direction(foot,t,p.yaw,lead,right?1.f:-1.f);
        const V pole=hint-line*dot(line,hint);
        if(dot(pole,pole)<.0001f)return false;
        const float v=(d*d+sq(rig.thigh)-sq(rig.calf))/(2*d);
        foot.knee=foot.hip+line*v+pole.unit()*sqrtf(fmaxf(0,sq(rig.thigh)-v*v));
        if(!lead&&t>.30f&&t<.86f){
            // Follow the shin in flight. Rotating about the ankle keeps
            // the two solved bone lengths unchanged.
            const V z=(foot.knee-foot.ankle).unit();
            const V y=cross(foot.hip-foot.knee,z).unit();
            const float w=ease(t,.31f,.38f)*(1-ease(t,.75f,.86f));
            foot.boot=blend(foot.boot,Fit::Frame{cross(y,z),y,z},w);
        }
        if(dot(foot.boot.up,foot.boot.up)<.999f||dot(foot.boot.forward,foot.boot.forward)<.999f)return false;
        (right?p.right:p.left)=point(foot.ankle+foot.boot.rotate(sole));
        (right?p.rightYaw:p.leftYaw)=heading(foot.boot);
        (right?p.rightPitch:p.leftPitch)=tilt(foot.boot);
        (right?p.rightWeight:p.leftWeight)=lead?ease(t,.59f,.625f):ease(t,.92f,.932f);
        return true;
    }
    // One continuous height curve for the lift and its reverse. The
    // acceleration of each quintic gives the required vertical force.
    bool support(Step& step,const Sample& s)const{
        auto& p=step.motion.pose;
        const float t=step.motion.progress;
        float force=1;
        auto rise=[&](float a,float b,float cm){
            const float u=cap((t-a)/(b-a));
            const float accel=60*u*(1-u)*(1-2*u)/sq((b-a)*Clock::Duration);
            force+=cm*accel/981.f;
            return cm*u*u*u*(10+u*(-15+6*u));
        };
        const float start=stand.pelvis.up;
        float z=start+rise(0,.24f,-4);
        z+=rise(.24f,.63f,s.seat.z+14-(start-4));
        z+=rise(.765f,.935f,-14);
        if(t<.94f)p.pelvis.up=z;
        if(force<=0)return false;
        const float air=ease(t,.255f,.30f);
        // Evaluate falling shares directly. Subtracting from one can
        // erase the first ground contact on a dismount at high rates.
        const float floorLoad=force*ease(t,.30f,.255f);
        const float first=floorLoad*.5f*ease(t,.255f,.14f);
        auto& load=step.load;
        load.grip=force*air*ease(t,.72f,.59f);
        load.saddle=force*.72f*p.seatWeight;
        const float bars=force*air*ease(t,.59f,.72f)-load.saddle;
        const float farBar=bars*.5f*ease(t,.92f,.932f);
        (mirror?load.rightFloor:load.leftFloor)=first;
        (mirror?load.leftFloor:load.rightFloor)=floorLoad-first;
        (mirror?load.rightBar:load.leftBar)=bars-farBar;
        (mirror?load.leftBar:load.rightBar)=farBar;
        return true;
    }
    bool hold(Step& step,const Sample& s)const{
        const auto& p=step.motion.pose;
        const float t=step.motion.progress,side=mirror?1.f:-1.f;
        if(!riderFinite(s.upper)||!riderFinite(s.lower)||s.upper<2||s.lower<2||s.upper>100||s.lower>100)
            return false;
        auto& arm=step.arm;
        const V forward=dir(p.yaw);
        const float sn=sinf(p.lean),cs=cosf(p.lean);
        arm.shoulder=xyz(p.pelvis)+forward*(.4f*cs+29.3f*sn)+forward.right()*(side*23.9f)
                     +Up*(17.4f-.4f*sn+29.3f*cs);
        // Orient the closed fingers around the upright grip. Keep a small
        // skin clearance, then open outwards before letting the wrist go.
        const float h=p.handWeight;
        arm.hand={Up,V{side,0,0},V{0,side,0}};
        const V pad=contact(mirror)+V{0,-side*.52f,-.86f}*.016f;
        arm.wrist=xyz(p.hand)-arm.hand.rotate(pad)*h;
        if(t>.905f)arm.wrist.y+=side*16*h*(1-h);
        const V span=arm.wrist-arm.shoulder;
        const float d=span.len();
        if(d<fabsf(s.upper-s.lower)+.1f||d>s.upper+s.lower-.15f)return false;
        const V line=span*(1/d);
        const float pull=.74f+.06f*step.load.grip;
        const V hint=forward*(-.25f+.75f*ease(t,.54f,.84f))+forward.right()*(side*pull)-Up;
        const V pole=hint-line*dot(line,hint);
        if(dot(pole,pole)<.0001f)return false;
        const float along=(sq(s.upper)-sq(s.lower)+d*d)/(2*d);
        arm.elbow=arm.shoulder+line*along+pole.unit()*sqrtf(fmaxf(0,sq(s.upper)-sq(along)));
        return true;
    }
    Status apply(Step& step,const Sample& s)const{
        auto& p=step.motion.pose;
        if(mirror)p=reflect(p);
        // Only the visible pelvis moves round the arch. C05 still owns
        // the hand, the elapsed time and all changes of mounted state.
        const float t=step.motion.progress;
        const float lift=ease(t,.26f,.48f);
        const float clear=ease(t,.30f,.40f)*(1-ease(t,.40f,.48f));
        p.pelvis.forward-=25*lift*(1-ease(t,.465f,.605f));
        p.pelvis.right+=(mirror?1:-1)*(14*lift*(1-ease(t,.5f,.643f))+9*clear);
        const float vault=ease(t,.35f,.56f)*(1-ease(t,.765f,.915f));
        p.lean+=.53f*vault;
        if(!support(step,s)||!hold(step,s))return Status::Grip;
        return leg(step,s,false)&&leg(step,s,true)?Status::Ready:Status::Leg;
    }
    Step release(Status status){
        clock.reset();
        last.status=status;
        last.load={};
        auto& m=last.motion;
        m.change=Clock::Change::Fall;m.mounted=false;m.cancelled=false;m.seconds=0;
        auto& p=m.pose;
        p.leftWeight=p.rightWeight=p.handWeight=p.seatWeight=0;
        return last;
    }
    static bool observedOk(const Clock::Pose& p,const Step& state,bool seated){
        if(!riderFinite(p.leftWeight)||!riderFinite(p.rightWeight)||
           !riderFinite(p.handWeight)||!riderFinite(p.seatWeight))return false;
        auto valid=[&](const Foot& foot,RiderOffset at,float yaw,float pitch){
            if(!seated)return fabsf(pitch)<.35f&&fabsf(wrap(yaw-p.yaw))<.65f;
            // An incompatible plate or orientation must be aligned before
            // starting the dismount, never teleported there in this call.
            return (xyz(at)-foot.tack.plate).len()<.1f&&
                fabsf(wrap(yaw-heading(foot.tack.boot)))<.005f&&
                fabsf(pitch-tilt(foot.tack.boot))<.005f;
        };
        return valid(state.left,p.left,p.leftYaw,p.leftPitch)&&
               valid(state.right,p.right,p.rightYaw,p.rightPitch);
    }
    static bool continuous(const Foot& a,const Foot& b,float dt){
        return (a.boot.forward-b.boot.forward).len()<.02f+15*dt&&
               (a.boot.up-b.boot.up).len()<.02f+15*dt&&
               (a.ankle-b.ankle).len()<.2f+460*dt&&
               (a.knee-b.knee).len()<.2f+560*dt&&
               (a.tack.plate-b.tack.plate).len()<.2f+155*dt;
    }
public:
    static bool nominal(const Sample& s,bool seated,Clock::Pose& pose){
        Step state;
        Clock::Site site;
        const bool right=s.ground.y>0;
        if(prepare(s,right,site,state)!=Status::Ready)return false;
        pose=seated?Clock::seated(site):Clock::standing(site);
        if(right)pose=reflect(pose);
        if(seated){
            pose.leftYaw=heading(s.left.boot);pose.rightYaw=heading(s.right.boot);
            pose.leftPitch=tilt(s.left.boot);pose.rightPitch=tilt(s.right.boot);
        }
        return true;
    }
    // Inspect speed and time by reference before passing either float
    // to the existing clock by value, even under fast math.
    Status begin(bool fromSeat,const Sample& s,Clock::Pose observed,const float& speedMps,bool clear){
        if(active())return Status::Input;
        reset();
        mirror=s.ground.y>0;
        down=fromSeat;
        floor=s.ground;
        Clock::Site site;
        Step step;
        const auto check=prepare(s,mirror,site,step);
        if(check!=Status::Ready)return check;
        if(!riderFinite(speedMps)||!observedOk(observed,step,down))return Status::Input;
        if(mirror)observed=reflect(observed);
        if(!clock.begin(down,site,observed,speedMps,clear))return Status::Input;
        stand=down?Clock::standing(site):observed;
        if(mirror)stand=reflect(stand);
        stand.yaw=wrap(stand.yaw);
        step.motion=clock.tick(site,0);
        step.status=apply(step,s);
        if(step.status!=Status::Ready){reset();return step.status;}
        last=step;
        return step.status;
    }
    Step tick(const Sample& s,const float& dt,bool cancel=false,bool knocked=false){
        if(!active())return {};
        if(knocked||!riderFinite(dt)||dt>.125f)return release(Status::Fall);
        if(dt<1.e-6f){
            last.motion.change=Clock::Change::None;
            last.motion.seconds=0;
            return last;
        }
        Clock::Site site;
        Step step;
        const auto check=prepare(s,mirror,site,step);
        if(check!=Status::Ready)return release(check);
        if((floor-s.ground).len()>.5f)return release(Status::Input);
        step.motion=clock.tick(site,dt,cancel);
        if(step.motion.change==Clock::Change::Fall)return release(Status::Fall);
        step.status=apply(step,s);
        if(step.status!=Status::Ready)return release(step.status);
        if(!continuous(last.left,step.left,dt)||!continuous(last.right,step.right,dt))
            return release(Status::Fall);
        step.motion.velocity=point((xyz(step.motion.pose.pelvis)-xyz(last.motion.pose.pelvis))*(1/dt));
        last=step;
        return last;
    }
};
} // namespace Sand
