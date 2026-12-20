#include "GladiatorGear.h"
#include "Performance.h"
#include "FallingBlade.h"
#include "CourtPerformance.h"
#include "BossEntrance.h"
#include "WoundSurface.h"

namespace Sand {
// World metres, local +Z along the weapon. The origin is the component
// attached to the active palm, including its authored socket offset.
struct BladeMount {
    V origin{},x{},z{};
    bool ready=false;
    static bool mace(int gear,int style){return ArenaKit::mace(gear,style);}
    static void inlay(Mesh& m,School kit,int gear,int style){
        // The shop keeps the upgrade bit on the selected weapon. A spear
        // already has its own gilt ferrules. The straight blade detailing
        // must not add a second crossguard or float beside another shape.
        if(CampaignKit::read(gear).hand||!(gear&1)||!(kit==School::Murmillo||kit==School::Secutor||
           (kit==School::Open&&!mace(gear,style))))return;
        ArenaForge::straight(m,true);
    }
    static AttackMotion motion(const Fighter& f,int style,const PerformanceCue& cue){
        // C02 slide cuts use Low. A stationary Trip and prone cuts share
        // that line but keep their own pitch.
        const bool slide=cue.attack==AttackMotion::Line::Low&&f.move!=Trip&&!f.prone();
        return AttackMotion::pose(f,style<0?0:style,slide,cue.kick);
    }
    V world(V p)const{return origin+x*p.x+cross(z,x)*p.y+z*p.z;}
    static constexpr float Palm=.048f+.005f;
    // BossEntrance::bind supplies a non-combat take. A normal walking cue has
    // mass, a combat cut has an attack line and a live guard has a guard take.
    template<class Pose>
    static float showcase(const Fighter& f,int style,const Pose& pose){
        using B=BossEntrance;
        const auto& cue=pose.Cue;
        if(style<0||f.swing||f.charging||f.throwing!=Throw::None||f.mounted||f.recoil||
           f.dodge||f.hp<=0||f.headLost||f.trauma.ending!=Condition::Active||f.stun||f.knock||
           f.broken||f.severed||f.prone()||f.trauma.falling()||
           cue.attack!=AttackMotion::Line::None||cue.guard.take>=0)return 0;
        const int now=pose.Current,prev=pose.Previous;
        if(now==B::Walk&&prev==B::Idle&&cue.clip==7&&cue.loop&&cue.mass==0)return 1;
        if(prev==B::Walk&&now==B::Guard&&f.block&&cue.clip<0&&
           fabsf(pose.Stride-.85f*(1-pose.Weight))<.00001f&&
           (fabsf(pose.GuardLift-15*pose.Weight)<.00001f||
            fabsf(pose.GuardLift+8*pose.Weight)<.00001f))return 1;
        if(prev==B::Walk&&!f.block&&((now==B::Cut&&(cue.clip==10||cue.clip==11))||
           (now==B::Lunge&&cue.clip==13)||(now==B::HeavyCut&&cue.clip==12)))return 1;
        // On return, bind raises Stride with the same .31 s ease as Mix.
        if(now==B::Idle&&prev>=B::Cut&&prev<=B::Guard&&cue.clip<0&&!f.block&&
           fabsf(pose.Stride-.85f*pose.Mix)<.00001f)return 1-cap(pose.Mix);
        return 0;
    }
    static BladeMount present(const Fighter& f,V pivot,V hand,V other,float weight,float stride){
        V front=f.face;
        const School kit=f.edgeSchool();
        if(!(weight>0&&weight<=1)||!std::isfinite(stride)||!finite(f.p)||!finite(pivot)||!finite(other)||
           !(hand.len()>.99f&&hand.len()<1.01f)||!(front.len()>.99f&&front.len()<1.01f)||
           fabsf(front.z)>.001f)return {};
        front=front.unit();
        hand=hand.unit();
        // ClaspR runs along wrist X. When the captured wrist rolls behind
        // the shoulder, keep the point in front without reversing the haft.
        FallingBlade::Frame local;
        FallingBlade::weapon(local,kit,f.weapon!=0);
        WeaponRemnant::trim(local,kit,f.weapon!=0,f.gear.weaponBroken);
        if(!(local.blade.radius>0))return {};
        const float grip=dot(pivot-f.p,front);
        float minimum=-.32f;
        for(int i=0;i<=local.extras;++i){
            const auto e=local.edge(i);
            minimum=fmaxf(minimum,(.10f+fabsf(e.b.y)+e.radius-grip)/e.b.z);
        }
        const float ahead=dot(hand,front);
        if(minimum>=1)return {};
        if(ahead<minimum){
            const V tangent=hand-front*ahead;
            hand=front*minimum+(tangent.len()>.001f?tangent.unit():Up)*sqrtf(1-sq(minimum));
        }
        const bool pole=kit==School::Hoplomachus||kit==School::Retiarius;
        const V idle=pole?front*.75f+front.right()*.3f+Up*.36f:
                          front*.8f+front.right()*.33f+Up*(-.47f+stride*.82f);
        BladeMount out;
        out.origin=pivot;out.z=mix(idle.unit(),hand,weight).unit();
        if(!out.align(front))return {};
        const V side=front.right();
        // Keep the idle roll reference until the blade nearly parallels
        // the actor's side. There the projected side becomes singular.
        const float across=dot(side,out.z);
        const V rest=(side-out.z*across).unit();
        out.x=mix(rest,out.x,cap((fabsf(across)-.85f)/.13f)).unit();
        if(!(out.x.len()>.99f)||!out.clear(local,other))return {};
        out.ready=true;
        return out;
    }
    // The two E07 lunges end at different phases of the same take.
    // Reach the shown point before the shorter of the two holds ends.
    template<class Pose>
    static float point(const Pose& pose,float show){
        if(!(show>0))return 0;
        if(pose.Current==BossEntrance::Lunge&&pose.Cue.clip==13)
            return BossEntrance::ease(pose.Cue.phase/.32f);
        return pose.Current==BossEntrance::Idle&&pose.Previous==BossEntrance::Lunge?show:0;
    }
    // Outside a live swing, follow the evaluated wrist into the ready pose.
    // A guard button can change in one tick. The left arm's existing brace
    // signal tracks the actual rise and lowering of the shield.
    static BladeMount carry(const Fighter& f,V pivot,V hand,V other,float show,float stride,float brace,
                            float pointWeight=0){
        if(f.swing||f.charging||f.mounted||f.prone()||f.severed||f.trauma.falling()||
           f.headLost||!(f.hp>0)||f.trauma.ending!=Condition::Active||
           f.throwing!=Throw::None||f.school==School::Slinger||
           !(show>=0&&show<=1&&brace>=0&&brace<=1&&stride>=0&&stride<=1&&
             pointWeight>=0&&pointWeight<=1))return {};
        const float lift=show>0?0:brace;
        const float rest=cap(stride+.85f*lift,0,.85f);
        // Run is the lightest steady ready pose (.48). Keep one third of
        // the neutral direction so the point still reads during a stride.
        const float held=(2.f/3)*cap(rest/.48f);
        const float follow=show+(1-show)*held;
        if(follow<=0)return {};
        auto out=present(f,pivot,hand,other,follow,rest);
        const bool lunge=pointWeight>0&&show>0&&
                         (f.school==School::Hoplomachus||f.school==School::Retiarius);
        if(!out.ready||(!lunge&&show>=1))return out;
        const V front=f.face.unit(),side=front.right();
        // A tap may have no held frame. Stay within the original ready-to-
        // attack arc (43 degrees for a sword) without touching a live sample.
        const bool pole=f.school==School::Hoplomachus||f.school==School::Retiarius;
        const V start=(pole?front*.75f+side*.30f+Up*.36f:
                            front*.80f+side*.33f-Up*.47f).unit();
        const float along=dot(start,out.z),limit=pole?.94f:.73f;
        if(show<1&&along<limit){
            V tangent=out.z-start*along;
            if(tangent.len()<.001f)tangent=cross(start,side);
            const V bounded=start*limit+tangent.unit()*sqrtf(1-sq(limit));
            out.z=mix(bounded,out.z,show).unit();
        }
        if(lunge){
            // Stop when the fingers can no longer follow. The arm, not an
            // independent rotation of the pole, supplies the remaining reach.
            const V aim=(front+Up*.12f+side*.04f).unit();
            const V toward=mix(out.z,aim,pointWeight).unit();
            const V wrist=hand.unit();
            const float ahead=dot(toward,wrist);
            if(ahead>=.8f)out.z=toward;
            else{
                const V tangent=toward-wrist*ahead;
                if(tangent.len()>.001f)out.z=wrist*.8f+tangent.unit()*.6f;
            }
        }else out.z=mix(out.z,(Up+front*.22f-side*.30f).unit(),lift*(.6f+.4f*lift)).unit();
        const V lateral=mix(out.x,side,lift);
        out.x=(lateral-out.z*dot(lateral,out.z)).unit();
        FallingBlade::Frame blade;
        FallingBlade::weapon(blade,f.edgeSchool(),f.weapon!=0);
        WeaponRemnant::trim(blade,f.edgeSchool(),f.weapon!=0,f.gear.weaponBroken);
        if(!(out.x.len()>.99f&&out.z.len()>.99f)||!out.clear(blade,other))return {};
        return out;
    }
    // The leading shin moves through the path of an ordinary standing wind-up.
    // Carry the point outside that knee until the actual hand has passed it.
    // No target or enemy data enters this calculation. World space in metres.
    static V passKnee(V front,V grip,V axis,const Segment& blade,const Segment* legs){
        if(!legs||!(blade.a.z>.03f&&blade.b.z>blade.a.z&&blade.radius>0))return axis;
        for(int i=0;i<2;++i){
            const auto& leg=legs[i];
            const float length=(leg.a-leg.b).len();
            if(!(length>.16f&&length<.80f&&leg.radius>0&&leg.radius<.15f))return axis;
        }
        const V side=front.right(),fromKnee=grip-legs[1].a;
        const float along=dot(fromKnee,front),across=dot(fromKnee,side);
        const auto ease=[](float v){v=cap(v);return v*v*(3-2*v);};
        // Approach one shin length before the close pass. Fade back
        // through the swing as the hand reaches a palm past the kneecap.
        const float radius=legs[1].radius+blade.radius;
        const float approach=ease((radius+.122f-along)/.27f)*ease((.25f-fromKnee.z)/.145f)*
            ease((.38f-fabsf(across))/.21f)*ease((across+.16f)/.18f);
        const float start=atan2f(dot(axis,side),dot(axis,front));
        const float pitch=sqrtf(fmaxf(0.f,1.f-sq(axis.z)));
        auto yaw=[&](float a){return (front*cosf(a)+side*sinf(a))*pitch+Up*axis.z;};
        auto clearBoth=[&](V d){
            const Segment steel{grip+d*blade.a.z,grip+d*blade.b.z,blade.radius};
            for(int i=0;i<2;++i)
                if(closest(steel,legs[i]).dist2<sq(steel.radius+legs[i].radius+.008f))return false;
            return true;
        };
        const float turn=start+approach*fmaxf(0.f,.22f-start);
        const V intended=turn==start?axis:yaw(turn);
        if(clearBoth(intended))return intended;
        // If the guard itself still crosses the knee, find the first clear
        // direction on the weapon side, without lowering the tip or altering reach.
        float lower=turn;
        for(int i=1;i<=16;++i){
            float upper=turn+.10f*i;
            if(upper>1.56f)break;
            if(clearBoth(yaw(upper))){
                for(int j=0;j<7;++j){
                    const float mid=(lower+upper)*.5f;
                    if(clearBoth(yaw(mid)))upper=mid;else lower=mid;
                }
                return yaw(upper);
            }
            lower=upper;
        }
        return axis;
    }
    // Only a live socket supplies the translation of the animation's palm.
    // A standalone authored pose keeps its own axis.
    static AttackMotion fromPalm(const Fighter& f,AttackMotion motion,V pivot){
        if(motion.line!=AttackMotion::Line::Point||f.mounted||f.prone()||
           !(f.swing>0&&f.wind>0)||f.gear.weaponBroken||
           (f.school!=School::Hoplomachus&&f.school!=School::Retiarius))return motion;
        const auto& stance=f.posture.pose;
        if(stance.duck+stance.slide+stance.jump+stance.land>0)return motion;
        const V front=V{f.face.x,f.face.y,0}.unit();
        if(!finite(pivot)||!finite(front)||front.len()<.99f)return motion;
        // A pole launched straight from the right palm runs past a narrow
        // torso. Roll the wrist inward until the centre of the actual head
        // crosses the fighter's sagittal plane. No victim or target bone
        // enters this solve. The point can still miss sideways or in close.
        const V side=front.right(),grip=pivot-f.p;
        const float shaft=f.edgeSchool()==School::Retiarius?1.60f:1.68f;
        // Leave a low hand on its authored line. Fade into a level
        // thrust only as the palm rises from hip to chest height.
        const float weight=CombatStep::ease((grip.z-.82f)/.24f)*
                           CombatStep::ease((f.wind+.38f-f.swing)/(.76f*f.wind))*
                           CombatStep::ease((f.swing-.11f)/.185f);
        const V offset=side*cap(-dot(grip,side)/shaft,-.36f,.36f)+Up*cap((1.24f-grip.z)/shaft,-.21f,.21f);
        const V line=front*sqrtf(1-dot(offset,offset))+offset;
        motion.axis=mix(motion.axis,line,weight*.96f).unit();
        return motion;
    }
    static BladeMount solve(const Fighter& f,const AttackMotion& motion,bool blunt,V pivot,V other,
                            const Segment* legs=nullptr){
        if(!f.armed()||f.passing||motion.line==AttackMotion::Line::None||motion.line==AttackMotion::Line::Shield||
           !finite(pivot)||(!f.lostArm(f.leftGrip)&&!finite(other))||!finite(motion.axis)||
           !(motion.axis.len()>.99f&&motion.axis.len()<1.01f))return {};
        const V look{f.face.x,f.face.y,0};
        const V front=look.len()>.001f?look.unit():V{1,0,0};
        FallingBlade::Frame local;
        FallingBlade::weapon(local,f.edgeSchool(),blunt,f.fittings.hand==2);
        WeaponRemnant::trim(local,f.edgeSchool(),blunt,f.gear.weaponBroken);
        if(!(local.blade.radius>0))return {};
        BladeMount out;
        out.origin=pivot;out.z=motion.axis.unit();
        if(f.mounted)out.z=flankCut(f,front,pivot,out.z,local);
        const auto& stance=f.posture.pose;
        const bool footwork=!f.mounted&&!f.prone()&&(stance.duck+stance.slide+stance.jump+stance.land>0);
        if(footwork)out.z=footCut(f,front,pivot,out.z,local,motion.line);
        if(footwork&&legs&&motion.line==AttackMotion::Line::Low&&(stance.duck+stance.slide>0))
            out.z=passKnee(front,pivot,out.z,local.blade,legs);
        const bool club=f.school==School::Open&&blunt&&!f.gear.weaponBroken;
        if(!f.lostArm(f.leftGrip)&&!out.avoid(local,other,front,club))return {};
        if(footwork)out.z=clearTip(f,blunt,pivot.z-f.p.z,out.z);
        if(!out.align(front))return {};
        if(club&&f.fittings.hand==2){
            // The broad poll is +Y in the forging. Turn it into the
            // stroke as the grip closes, then roll it home on recovery.
            const auto ray=DirectionInput::startAxis(f.cut);
            const bool straight=fabsf(ray.x)<.001f;
            const float roll=straight?(ray.y>0||f.move==Smash?(f.leftGrip?-1:1)*.5f*Tau:0.f)
                                     :atan2f(ray.x,-ray.y);
            const float wind=cap((f.wind+.38f-f.swing)/fmaxf(.06f,f.wind*.76f));
            const float enter=f.swing?fmaxf(wind,f.chamber):f.chamber;
            const float leave=f.swing?cap(f.swing/.185f):1.f;
            const float u=cap(enter*leave),angle=roll*u*u*(3.f-2.f*u);
            out.x=(out.x*cosf(angle)+cross(out.z,out.x)*sinf(angle)).unit();
        }
        if(!f.lostArm(f.leftGrip)&&!out.clear(local,other))return {};
        out.ready=true;
        return out;
    }
    // Change planes with the attacker's own wrist. No opponent, target zone
    // or damage input is read here. A sidestep can still evade the whole swing.
    static V footCut(const Fighter& f,V front,V pivot,V axis,const FallingBlade::Frame& local,
                     AttackMotion::Line line){
        const auto& stance=f.posture.pose;
        const bool low=line==AttackMotion::Line::Low;
        const bool high=line==AttackMotion::Line::Down;
        const bool point=line==AttackMotion::Line::Point&&f.move==Thrust&&f.swing>0&&f.wind>0&&
            !f.gear.weaponBroken&&(f.school==School::Hoplomachus||f.school==School::Retiarius);
        if(!low&&!high&&!point)return axis;
        const float amount=low||point?cap(stance.duck+stance.slide):stance.jump;
        if(amount<=0)return axis;
        const V side=front.right(),grip=pivot-f.p;
        const float span=fmaxf(.50f,local.edge(local.extras).b.z);
        float pitch=asinf(cap(axis.z,-1,1));
        float yaw=atan2f(dot(axis,side),dot(axis,front));
        if(point){
            // Lower the point from the moving hand, then roll the wrist up
            // on recovery. Only the stance and swing clock drive the pitch.
            // Keep the shaft's actual forward travel and the off-hand solve.
            const float elapsed=f.wind+AttackMotion::ContactAt-f.swing;
            const float dip=CombatStep::ease(elapsed/(.84f*f.wind))*CombatStep::ease((f.swing-.06f)/.28f);
            const float depth=asinf(cap((.085f-grip.z)/local.blade.b.z,-.72f,.15f));
            pitch+=amount*dip*(depth-pitch);
            const float along=fmaxf(.45f,local.blade.b.z*cosf(pitch));
            yaw-=amount*dip*cap(atan2f(dot(grip,side),along),-.36f,.36f);
            return ((front*cosf(yaw)+side*sinf(yaw))*cosf(pitch)+Up*sinf(pitch)).unit();
        }
        if(low){
            // The captured low sweep already bends the arm. Applying another
            // standing cut angle after dropping the pelvis buried the blade.
            const float contact=.44f-.09f*stance.slide;
            const float dip=asinf(cap((contact-grip.z)/(.88f*span),-.62f,.29f));
            pitch+=amount*(dip-pitch);
            // The initial Low pose carries a standing-cut pitch of -32 deg.
            // As the pelvis descends, tip down from the upright running grip
            // over 60 ms of chamber time. Leave released attacks unchanged.
            if(!f.swing&&f.held&&f.chamber<.40f){
                const float readyPitch=.085f+.12f*stance.duck;
                const float turn=CombatStep::ease(f.chamber/.40f);
                pitch=readyPitch+(pitch-readyPitch)*turn;
            }
        }
        // Cross the sagittal plane in front of the shoulder during the apex.
        const float weight=amount*(f.swing>0?cap(f.swing/.17f):cap(f.chamber));
        const float reach=fmaxf(.45f,.87f*span*cosf(pitch));
        yaw-=weight*cap(atan2f(dot(grip,side),reach),-.52f,.52f);
        return ((front*cosf(yaw)+side*sinf(yaw))*cosf(pitch)+Up*sinf(pitch)).unit();
    }
    // Keep the authored wind-up and recovery. Pass a downward strike on the
    // weapon side of the War Horse's jaw, not across the horse's neck.
    static V flankCut(const Fighter& f,V front,V pivot,V axis,const FallingBlade::Frame& local){
        if(!f.swing||!f.mounted||f.saddleAim.high)return axis;
        auto ease=[](float t){t=cap(t);return t*t*(3-2*t);};
        const V side=front.right(),grip=pivot-f.p;
        const float height=grip.z;
        const float t=AttackMotion::ContactAt-f.swing;
        const float down=ease((t+f.wind)/fmaxf(.01f,.8f*f.wind))*ease(f.swing/.20f);
        const float span=fmaxf(.50f,local.edge(local.extras).b.z);
        const float lower=cap(atan2f(1.45f-height,.90f*span),-.85f,-.16f);
        const float pitch=asinf(cap(axis.z,-1,1));
        const float dip=cap(pitch+down*(lower-.12f*pitch),-1.31f,1.31f);
        const float y=dot(grip,side);
        const float reach=fmaxf(.40f,1.73f-dot(grip,front));
        const float jaw=cap(atan2f(.30f-y,reach),-.46f,.70f);
        const float target=cap(atan2f(f.saddleAim.lateral-y,span),-.32f,.69f);
        const float yaw=atan2f(dot(axis,side),dot(axis,front))+target*down;
        const float turn=fminf(1.40f,jaw+.12f*log1pf(expf((yaw-jaw)/.12f)));
        return ((front*cosf(turn)+side*sinf(turn))*cosf(dip)+Up*sinf(dip)).unit();
    }
    // FRotationMatrix::MakeFromZX uses the vertical projection for the
    // local X axis. Test the equipped shield's actual Chaos support points
    // in centimetres. A tilt about the retained grip leaves its socket fixed.
    template<class Points>
    static float shieldTilt(float height,float pitch,const Points& hull){
        constexpr float limit=1.51f;
        if(height>70||pitch>=limit)return pitch;
        auto clears=[&](float a){
            const float vertical=cosf(a),outward=sinf(a);
            for(const auto& p:hull)
                if(height+float(p.X)*vertical+float(p.Z)*outward<1.6f)return false;
            return true;
        };
        if(clears(pitch))return pitch;
        float lo=pitch,hi=limit;
        for(int i=0;i<11;++i){
            const float mid=(lo+hi)*.5f;
            if(clears(mid))hi=mid;else lo=mid;
        }
        return hi;
    }
    // Do not drive the point through the floor while the owner stands up.
    static V clearTip(const Fighter& f,bool blunt,float height,V axis){
        FallingBlade::Frame shape;
        FallingBlade::weapon(shape,f.edgeSchool(),blunt);
        WeaponRemnant::trim(shape,f.edgeSchool(),blunt,f.gear.weaponBroken);
        if(!(shape.blade.radius>0))return axis;
        axis=axis.unit();
        float minimum=-1.f;
        for(int i=0;i<=shape.extras;++i){
            const auto edge=shape.edge(i);
            const float depth=.018f+edge.radius+fmaxf(fabsf(edge.a.y),fabsf(edge.b.y))-height;
            minimum=fmaxf(minimum,depth/(depth>0?edge.a.z:edge.b.z));
        }
        if(axis.z>=minimum)return axis;
        const V planar{axis.x,axis.y,0};
        const float tilt=cap(minimum,-.99f,.99f);
        return (planar.len()>.001f?planar.unit():f.face)*sqrtf(1-sq(tilt))+Up*tilt;
    }
private:
    static bool finite(V p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
    bool avoid(const FallingBlade::Frame& local,V other,V front,bool club){
        const V span=other-origin;
        const float d=span.len(),haft=Palm+(club?.025f:.021f)+.0001f;
        if(!(d>haft))return false;
        const V to=span*(1/d);
        float limit=sqrtf(1-sq(haft/d));
        // At axial distance t the wrist clears a section of radius r if
        // d*d + t*t - 2*d*t*cos(angle) >= r*r. Minimise the cosine bound
        // over each finite section. A wide head never extends to the grip.
        for(int i=0;i<=local.extras;++i){
            const auto e=local.edge(i);
            const float width=club?.137f:e.radius+fmaxf(fabsf(e.a.y),fabsf(e.b.y));
            const float r=Palm+width+.0001f;
            const float t=cap(sqrtf(fmaxf(0,d*d-r*r)),e.a.z,e.b.z);
            limit=fminf(limit,(d*d+t*t-r*r)/(2*d*t));
        }
        const float along=dot(z,to);
        if(along<=limit)return true;
        const float sine=sqrtf(1-sq(limit));
        V tangent=z-to*along;
        // A nearly centred thrust can pass from below the wrist to above
        // in one tick. Guide it around the sword side through the crossing.
        const V side=front.right();
        const V away=side-to*dot(side,to);
        const float depth=cap((along-limit)/fmaxf(.0001f,1-limit));
        tangent=tangent+away*(depth*sine);
        if(tangent.len()<.0001f)tangent=cross(fabsf(to.z)<.9f?Up:front,to);
        z=(to*limit+tangent.unit()*sine).unit();
        return true;
    }
    bool align(V front){
        // Carry the lateral axis by the shortest rotation from forward to
        // the cut. Projecting the old side onto a sideways cut can flip it.
        const V side=front.right();
        const float d=1+dot(front,z);
        if(!(d>.001f))return false;
        x=(side-(front+z)*(dot(side,z)/d)).unit();
        return finite(x)&&x.len()>.99f;
    }
    bool clear(const FallingBlade::Frame& local,V other)const{
        for(int i=0;i<=local.extras;++i){
            const auto e=local.edge(i);
            const Segment edge{world(e.a),world(e.b),e.radius};
            if(closest(edge,{other,other,0}).dist2<sq(Palm+e.radius))return false;
        }
        return true;
    }
};

// The sling handle remains socket-local. Only the cords and pouch orbit the
// eye. Reuse the authored triangles and put the pivot at the linen attachment.
struct SlingCast {
    static constexpr float Eye=.12f;
    static constexpr float Pouch=.675f-Eye;
    static void split(Mesh& grip,Mesh& cord){
        // sling() emits one leather handle followed by two linen runs,
        // each ending in half of the pouch. Split before adding trim.
        if(grip.size%3||cord.size||&grip==&cord)return;
        int first=0;
        while(first<grip.size&&grip.data[first].color!=Linen)first+=3;
        if(!first||first==grip.size)return;
        for(int i=first;i<grip.size;++i){
            const auto& v=grip.data[i];
            cord.put(v.p-Up*Eye,v.n,v.color);
        }
        grip.size=first;
    }
    // The stone leaves at .38 s remaining, when castMissile clears throwing.
    // Two Hermite arcs share the release velocity and stop at the same rest
    // angle. Never advance a second timer or consult the target position.
    static V direction(const Fighter& f){
        constexpr float tail=AttackMotion::ContactAt;
        const V look{f.face.x,f.face.y,0};
        const V front=look.len()>.001f&&std::isfinite(look.len())?look.unit():V{1,0,0};
        float angle=-1.45f;
        const bool winding=f.throwing==Throw::Stone;
        const bool released=f.throwing==Throw::None&&f.throwWait>=3.1f-tail&&
                            f.throwWait<=3.1f&&f.swing<=tail;
        if(f.school==School::Slinger&&f.move==Swing&&(winding||released)&&
           f.hp>0&&!f.headLost&&f.trauma.ending==Condition::Active&&!f.trauma.falling()&&
           f.wind>0&&std::isfinite(f.wind)&&f.swing>0&&std::isfinite(f.swing)){
            constexpr float release=-.75f*Tau+.21f;
            const float end=angle-Tau;
            const float speed=1.4f*Tau/(f.wind+tail);
            if(winding){
                const float u=cap((f.wind+tail-f.swing)/f.wind);
                angle+=(release-angle)*u*u*(3-2*u)+speed*f.wind*u*u*(1-u);
            }else{
                const float u=cap(1-f.swing/tail);
                angle=release+(end-release)*u*u*(3-2*u)-speed*tail*u*sq(1-u);
            }
        }
        return (front*cosf(angle)+Up*sinf(angle)+front.right()*.37f).unit();
    }
    // A visual launch has no authority over advanceMissile, the target or
    // the guard test. Keep the arc height and converge on the same endpoint.
    struct Flight {
        V start{},goal{},delta{};
        unsigned bout=0;
        float elapsed=-1;
        V offset(const Game& g,V pouch,bool attached){
            const auto& shot=g.missile;
            if(shot.type!=Throw::Stone||!(shot.flight>0&&shot.time>=0&&shot.time<shot.flight)){
                elapsed=-1;
                return {};
            }
            const bool first=elapsed<0||shot.time<elapsed||bout!=g.boutId||
                             (start-shot.start).len()>.0001f||(goal-shot.goal).len()>.0001f;
            if(first){
                start=shot.start;goal=shot.goal;bout=g.boutId;
                const V shift=pouch-start;
                delta=attached&&g.b.school==School::Slinger&&shot.time<=.05f&&
                      shift.len()<1.5f?shift:V{};
            }
            elapsed=shot.time;
            return delta*(1-shot.time/shot.flight);
        }
    };
};
// A loose branch keeps the last evaluated pose. Use a single root box
// with capsule children in the same body's local frame (metres).
struct LooseFit {
    using Frame=GearStress::Frame;
    static constexpr int Limit=4;
    Frame box{};
    V half{};
    Segment caps[Limit]{};
    int count=0;
    static V place(const Frame& f,V p){return f.origin+f.x*p.x+f.y*p.y+f.z*p.z;}
    static bool finite(V p){return std::isfinite(dot(p,p));}
    static bool dimensions(float x,float low,float high){return x>=low&&x<=high;}
    static LooseFit fit(Frame top,V bend,const Frame& end,bool arm,bool foot,bool right){
        LooseFit r;
        if(!top.valid()||!end.valid()||!finite(top.origin)||!finite(end.origin))return {};
        const float side=right?1.f:-1.f;
        if(foot){
            // Sole centre and toe direction relative to the actual ankle.
            r.box={place(top,{.059f,side*.010f,-.046f}),top.y,top.z,top.x};
            r.half={.066f,.071f,.121f};
            return r;
        }
        const V first=bend-top.origin,second=end.origin-bend;
        const float length=first.len();
        if(!dimensions(length,.16f,.65f)||!dimensions(second.len(),.14f,.65f))return {};
        const V z=first.unit();
        V x=arm?second:top.x;
        x=x-z*dot(x,z);
        if(x.len()<.015f){
            x=fabsf(dot(z,top.x))<.85f?top.x:top.y;
            x=x-z*dot(x,z);
        }
        x=x.unit();
        r.box={top.origin+first*.5f,x,cross(z,x),z};
        if(!r.box.valid())return {};
        r.half=arm?V{.086f,.086f,.5f*length+.043f}:V{.135f,.128f,.5f*length+.031f};
        auto add=[&](V a,V b,float radius){
            r.caps[r.count++]={r.box.point(a),r.box.point(b),radius};
        };
        auto distal=[&](V a,V b,float radius){add(place(end,a),place(end,b),radius);};
        const V axis=second.unit();
        if(arm){
            // The cuff reaches 7.7 cm. This rig has no finger bones.
            // Use the open hand's fitted palm, fingertips and thumb spans.
            add(bend+axis*.026f,end.origin-axis*.052f,.078f);
            distal({-.006f,.007f,-.053f},{.041f,.012f,-.061f},.038f);
            distal({-.010f,.035f,-.123f},{.034f,.036f,-.123f},.034f);
            distal({.037f,.018f,-.047f},{.075f,.052f,-.056f},.021f);
        }else{
            add(bend+axis*.036f,end.origin-axis*.069f,.096f);
            // Two offset rails sit under the sole edges. A third covers the instep.
            distal({-.017f,side*.019f,-.076f},{.135f,side*.038f,-.076f},.041f);
            distal({-.017f,-side*.012f,-.076f},{.135f,-side*.004f,-.076f},.041f);
            distal({-.005f,side*.004f,-.044f},{.098f,side*.013f,-.052f},.047f);
        }
        return r;
    }
    float bottom()const{
        float h=box.origin.z-fabsf(box.x.z)*half.x-fabsf(box.y.z)*half.y-fabsf(box.z.z)*half.z;
        for(int i=0;i<count;++i){
            const Segment& s=caps[i];
            h=fminf(h,fminf(place(box,s.a).z,place(box,s.b).z)-s.radius);
        }
        return h;
    }
};
// Once the torso no longer fills the shoulder, open the attached garment
// in the same plane used by the two socket faces. No live pose is edited.
struct LooseSleeve {
    // Soft cloth loses its shoulder support. Ease the excess fabric onto
    // the upper arm while retaining the original cuff and surface folds.
    // The axial, radial and tangent factors form the normal correction.
    static Vertex drape(Vertex v,V axis,bool trim=false){
        const float z=dot(v.p,axis);
        const V radial=v.p-axis*z;
        const float r=radial.len();
        if(r<.0001f)return v;
        const V u=radial*(1/r);
        const float span=fmaxf(0,r-.077f),back=fmaxf(0,-z-.023f);
        const float a=1/(1+span/.016f),b=1/(1+back/.020f);
        // The biceps widen under the cuff. Blend onto their envelope
        // without pulling the unsupported shoulder cap back outwards.
        const float t=cap((z-.055f)/.055f),height=trim?.0185f:.0175f;
        const float s=cap((z-.025f)/.03f);
        const float body=.074f*s*s*(3-2*s)+height*t*t*(3-2*t);
        const float raw=r-span*(1-a);
        const float delta=body-raw,root=sqrtf(delta*delta+.00000225f);
        const float w=.5f*(1+delta/root);
        const float scale=(raw+.5f*(delta+root))/r;
        const float slope=w*6*(.074f*s*(1-s)/.03f+height*t*(1-t)/.055f);
        const V axial=axis*dot(axis,v.n),across=u*dot(u,v.n);
        const V projected=across*(1/fmaxf(.0007f,(1-w)*a*a));
        v.p=radial*scale+axis*(z+back*(1-b));
        v.n=((v.n-axial-across)*(1/scale)+(axial-axis*(slope*dot(projected,u)))*(1/(b*b))+projected).unit();
        return v;
    }
    // The broad side is posteromedial in this upper-arm bind frame.
    // Take in the slack on the opposite side instead of inflating a
    // cylinder to the largest biceps radius, including inside the cuff.
    static Vertex tailor(Vertex v,V arm){
        const float z=dot(v.p,arm);
        const V radial=v.p-arm*z;
        if(radial.len()<.0001f)return v;
        const V u=radial.unit(),full{-.91f,.415f,0};
        const float across=dot(full,u),t=cap((across-.72f)/.245f);
        const float scale=.914f+.065f*t*t*(3-2*t);
        const V grad=(full-arm*dot(arm,full)-u*across)*(.065f*6*t*(1-t)/.245f);
        const V axial=arm*dot(v.n,arm);
        v.p=arm*z+radial*scale;
        v.n=(axial+(v.n-axial-grad*(dot(v.n,u)/scale))*(1/scale)).unit();
        return v;
    }
    // On the short manica a raised elbow can leave the whole inside
    // hem above the cut. Let that side slide down the arm under tension.
    // Keep the trim on the same surface and shear its normals with it.
    static Vertex unfold(Vertex v,V arm,V normal){
        const float t=cap((-v.p.z-.005f)/.035f);
        const float gain=t*t*(3-2*t),slope=6*t*(1-t)/.035f;
        const float along=-dot(arm,normal);
        const V bias=normal-Up*.15f;
        const float lift=dot(v.p,bias)+.003f;
        if(t<=0||lift<=0||along<.4f)return v;
        const V change=bias*gain-Up*(slope*lift);
        const float d=along+dot(change,arm);
        if(d<.02f)return v;
        v.p=v.p+arm*(gain*lift/along);
        v.n=(v.n-change*(dot(v.n,arm)/d)).unit();
        return v;
    }
    static constexpr float Seat=.0235f;
    // Intersect the actual detachable patch below its uneven rim, once
    // per separation. The visible lining follows this section even when
    // the arm rotates around the socket or its aspect ratio changes.
    struct Mouth {
        struct Segment { V a,b; };
        Segment edge[2*WoundSurface::Sides]{};
        int count=0;
        V normal{};
        float depth=0;
        bool sample(V n,V tangent,float radius){
            normal=n;depth=Seat-.155f*radius;count=0;
            if(tangent.len()==0){
                tangent=cross(n,fabsf(n.x)<.9f?V{1,0,0}:Up).unit();
            }
            Mesh patch;
            if(!WoundSurface::append(patch,n*Seat,n,tangent,Arm,0,false,radius,true,true))return false;
            for(int i=0;i<patch.size;i+=3){
                V hit[2];int used=0;
                for(int j=0;j<3;++j){
                    const V a=patch.data[i+j].p,b=patch.data[i+(j+1)%3].p;
                    const float s=dot(a,n)-depth,t=dot(b,n)-depth;
                    if((s<=0)!=(t<=0))hit[used++]=mix(a,b,s/(s-t));
                }
                if(used!=2)continue;
                if(count==2*WoundSurface::Sides)return false;
                edge[count++]={hit[0],hit[1]};
            }
            return count>=WoundSurface::Sides;
        }
        float reach(V u)const{
            const V side=cross(normal,u);
            float r=0;
            for(int i=0;i<count;++i){
                const auto& e=edge[i];
                const float a=dot(e.a,side),b=dot(e.b,side);
                if((a<=0)!=(b<=0))r=fmaxf(r,dot(mix(e.a,e.b,a/(a-b)),u));
            }
            return r;
        }
    };
    template<class Dress>
    static bool open(const Mesh& original,V outward,V arm,const Dress& cut,float radius,Mesh& loose,Mesh& collar,V tangent={}){
        if(loose.size||collar.size||&loose==&collar||original.size<3||original.size%3||
           !(outward.len()>.99f&&outward.len()<1.01f&&arm.len()>.99f&&arm.len()<1.01f&&
             radius>.04f&&radius<.09f))return false;
        // RivalDress emits the full fabric panel first, followed by the
        // scales and their rivets. Only the shoulder strap retains metal.
        int metal=original.size;
        if(cut.left){
            for(int i=0;i<original.size;i+=3)if(original.data[i].color==cut.plate){metal=i;break;}
            if(!metal||metal==original.size)return false;
        }
        const V normal=outward.unit();
        arm=arm.unit();
        Mouth mouth;
        if(!mouth.sample(normal,tangent,fminf(radius,WoundSurface::radius(Arm))))return false;
        // A small continuous variation keeps neighbouring triangles
        // on the same cut edge, including across the wrapped UV seam.
        auto plane=[&](V p,bool rigid){
            const float lift=dot(p,normal);
            const float d=rigid?Seat+.010f-lift:lift;
            return d-.003f-.0017f*sinf(115*p.x+90*p.y)-.0013f*cosf(141*p.y+54*p.z);
        };
        auto face=[](Mesh& output,Vertex a,Vertex b,Vertex c){
            const V direction=cross((b.p-a.p)*1000,(c.p-a.p)*1000);
            if(direction.len()<.0005f)return;
            auto put=[&](Vertex p){output.put(p.p,p.n,p.color);};
            put(a);
            if(dot(direction,a.n+b.n+c.n)<0){put(c);put(b);}else{put(b);put(c);}
        };
        auto strip=[&](Mesh& output,V n,V a,V b,V c,V d,Tint tint){
            auto tri=[&](V x,V y,V z){
                V axis=cross((y-x)*1000,(z-x)*1000).unit();
                if(dot(axis,n)<0)axis=axis*(-1);
                face(output,{x,axis,tint},{y,axis,tint},{z,axis,tint});
            };
            tri(a,b,c);tri(a,c,d);
        };
        const bool shortCuff=!cut.champion&&(cut.school==School::Thraex||cut.school==School::Retiarius);
        int borders=0;
        for(int i=0;i<original.size;i+=3){
            const bool rigid=i>=metal;
            Mesh& output=rigid?collar:loose;
            const V n=rigid?normal*(-1):normal;
            Vertex v[3],poly[4],edge[2];int points=0,cuts=0;
            for(int k=0;k<3;++k){
                v[k]=original.data[i+k];
                if(!rigid&&shortCuff)v[k]=unfold(v[k],arm,normal);
                if(!rigid)v[k]=tailor(drape(v[k],arm,v[k].color!=cut.cloth),arm);
            }
            for(int k=0;k<3;++k){
                const Vertex a=v[k],b=v[(k+1)%3];
                const float s=plane(a.p,rigid),t=plane(b.p,rigid);
                if(s<=0)poly[points++]=a;
                if((s<=0)==(t<=0))continue;
                const float u=s/(s-t);
                const Vertex p{mix(a.p,b.p,u),mix(a.n,b.n,u).unit(),a.color};
                edge[cuts++]=p;poly[points++]=p;
            }
            for(int k=2;k<points;++k)face(output,poly[0],poly[k-1],poly[k]);
            if(cuts!=2)continue;
            ++borders;
            const V a=edge[0].p,b=edge[1].p;
            const V x=(a-n*dot(a,n)).unit(),y=(b-n*dot(b,n)).unit();
            const V c=b-y*.004f-n*.003f,d=a-x*.004f-n*.003f;
            // Retain the plate finish on the cut lip. Only the fabric
            // edge turns under the recessed socket. Never cap its centre.
            strip(output,n,a,b,c,d,edge[0].color);
            if(rigid||edge[0].color!=cut.cloth)continue;
            // Roll the torn cloth inwards, catching the light on the
            // return. The last 2 mm tuck into the exposed wall. Varying
            // tension along the edge avoids a flat circular plug.
            auto roll=[&](V p,V u,V (&fold)[5]){
                const float r=mouth.reach(u);
                const float wrinkle=.0025f*sinf(12*u.x+9*u.y-5*u.z)+.0017f*cosf(7*u.z-11*u.y);
                const V end=u*r+n*mouth.depth;
                fold[0]=p;
                fold[1]=mix(p,end,.28f)+n*(wrinkle-.004f);
                fold[2]=mix(p,end,.68f)+n*(.001f-.55f*wrinkle);
                fold[3]=end+u*.0025f-n*(.001f-.23f*wrinkle);
                fold[4]=end-u*.002f;
                for(int j=1;j<5;++j)fold[j]=fold[j]+arm*fmaxf(0,-.048f-dot(fold[j],arm));
            };
            V l[5],r[5];roll(d,x,l);roll(c,y,r);
            constexpr float light[]={.70f,.85f,.74f,.54f};
            for(int j=0;j<4;++j)
                strip(output,n,l[j],r[j],r[j+1],l[j+1],shade(cut.cloth,light[j]));
        }
        return borders>0&&loose.size>0;
    }
};
} // namespace Sand

#ifndef BBAEBIUS_GRIP_TEST
#include "Caliga.h"
#include "Footing.h"

namespace Sand {
// Millimetres in the Littoral41 foot socket, X forward and +Y outboard
// for the right foot. Keep the moving sole, stirrup and ankle bind intact.
struct ArenaCaliga {
    Mesh& m;
    struct Point { V p,n; };
    static constexpr Tint Oak=0x542c20,Ox=0x653322,Umber=0x381d18,
        Back=0x291917,EdgeHide=0x935639,Wear=0xa76b43,Bed=0x79452a;
    static float ease(float t){t=cap(t);return t*t*(3-2*t);}
    static V unit(V x){return x*(1.f/fmaxf(1.e-10f,x.len()));}
    static V blend(V a,V b,float t){return a*(1-t)+b*t;}
    static V spline(V a,V b,V c,V d,float t){
        return b+((c-a)+((a*2-b*5+c*4-d)+(b*3-a-c*3+d)*t)*t)*(.5f*t);
    }
    template<int N> static V path(const V (&p)[N],float u){
        int i=int(u);
        if(i<0)i=0;
        if(i>=N-1)i=N-2;
        V a=i?p[i-1]:p[0]*2-p[1],d=i+2<N?p[i+2]:p[i+1]*2-p[i];
        return spline(a,p[i],p[i+1],d,u-i);
    }
    void vertex(Point a,Tint c){m.put(a.p*.001f,a.n,c);}
    void tri(Point a,Point b,Point c,Tint col){
        const V n=cross(b.p-a.p,c.p-a.p);
        if(dot(n,a.n+b.n+c.n)<0){const Point t=b;b=c;c=t;}
        vertex(a,col);vertex(b,col);vertex(c,col);
    }
    void quad(Point a,Point b,Point c,Point d,Tint col){
        tri(a,b,c,col);tri(a,c,d,col);
    }
    void flat(V a,V b,V c,V d,Tint col){
        const V n=unit(cross(c-a,d-b));
        quad({a,n},{b,n},{c,n},{d,n},col);
    }
    // Two skins and rolled shoulders on a strip. Varying width and bank
    // follow the last continuously, including on the cut, inside surface.
    template<class Patch> void strap(int segments,Patch surface,float thickness,Tint col,float facing=1.f){
        constexpr float widths[]={-.86f,0,.86f,.97f,1,1,.94f,-.94f,-1,-1,-.97f};
        constexpr float heights[]={1,1.065f,1,.89f,.68f,.16f,0,0,.16f,.68f,.89f};
        constexpr float sides[]={0,0,0,.46f,1,1,0,0,-1,-1,-.46f};
        constexpr float tops[]={1,1,1,.88f,.18f,-.14f,-1,-1,-.14f,.18f,.88f};
        constexpr int count=sizeof(widths)/sizeof(float);
        Point prev[count],row[count];
        for(int i=0;i<=segments;++i){
            float u=float(i)/segments;
            for(int k=0;k<count;++k){
                const float w=widths[k];
                const V p=surface(u,w);
                const V a=unit(surface(cap(u+.003f),w)-surface(cap(u-.003f),w));
                const V b=unit(surface(u,w+.01f)-surface(u,w-.01f));
                const V n=unit(cross(a,b))*facing;
                const V side=unit(b-a*dot(b,a));
                row[k]={p+n*(heights[k]*thickness),unit(n*tops[k]+side*sides[k])};
            }
            for(int k=0;k<count;++k){
                const int j=(k+1)%count;
                if(i)quad(prev[k],row[k],row[j],prev[j],
                    k<=1?col:k==6?Back:k==4||k==8?Umber:k==2||k==10?EdgeHide:Oak);
            }
            if(!i||i==segments){
                const V mid=blend(row[1].p,blend(row[6].p,row[7].p,.5f),.5f);
                const V n=unit(surface(u,0)-surface(i?.996f:.004f,0));
                for(int k=0;k<count;++k)tri({mid,n},{row[k].p,n},{row[(k+1)%count].p,n},Umber);
            }
            for(int k=0;k<count;++k)prev[k]=row[k];
        }
    }
    // Match the deformable tread's edges. The welt stops above its
    // maximum dent; there is no second rigid outsole under the toes.
    using Tread=Footing::Sole;
    static V ledge(int row,int side){
        const float x=Tread::x(row);
        const float y=Tread::y(row,side>0?Tread::Cols-1:0,1);
        return {10*x,10*y,-110+10*Tread::curve(x)};
    }
    static V outline(int j){
        constexpr int count=Tread::Rows*2;
        j=(j+count)%count;
        return j<Tread::Rows?ledge(j,-1):ledge(count-1-j,1);
    }
    static V rim(int j,int k){
        constexpr float out[]={.25f,.87f,1.14f,1.12f,.72f,1.08f,1.06f,.52f,-.90f};
        constexpr float rise[]={-3.6f,-3.24f,-2.73f,-1.89f,-1.38f,-.82f,1.18f,1.95f,2.26f};
        const V t=outline(j+1)-outline(j-1);
        const V lateral=unit({t.y,-t.x,0});
        return outline(j)+lateral*out[k]+Up*rise[k];
    }
    void welt(){
        constexpr Tint edge[]={Back,Umber,Oak,Wear,Umber,Ox,EdgeHide,Oak};
        constexpr int count=Tread::Rows*2;
        for(int j=0;j<count;++j){
            for(int k=0;k<8;++k){
                const V a=rim(j,k),b=rim(j+1,k),c=rim(j+1,k+1),d=rim(j,k+1);
                auto normal=[&](int i){
                    const V u=rim(i+1,k)-rim(i-1,k);
                    return unit(cross(u,rim(i,k+1)-rim(i,k)));
                };
                const V n=normal(j),o=normal(j+1);
                quad({a,n},{b,o},{c,o},{d,n},edge[k]);
            }
        }
        for(int j=0;j<Tread::Rows-1;++j){
            flat(rim(j,8),rim(j+1,8),rim(count-2-j,8),rim(count-1-j,8),Bed);
            flat(rim(j,0),rim(count-1-j,0),rim(count-2-j,0),rim(j+1,0),Back);
        }
    }
    // Curves run from the medial edge over the instep to the little toe.
    // The outboard side of this rig lies well outside an ankle-centred oval.
    static V arch(float row,float t){
        constexpr V last[][11]={
            {{8,-40,-109.5f},{8,-34.5f,-76},{21.5f,-35,-47.5f},{38.5f,-29.5f,-27},{57.5f,-18.5f,-17},{70,3,-17.5f},
             {60,25,-17.5f},{40.5f,39.5f,-26.5f},{23.5f,46,-47},{12,45,-77},{8,42.5f,-109}},
            {{53,-28,-109},{54,-21.5f,-75.5f},{61,-24.5f,-60},{71,-20,-47},{79,-11.5f,-37.5f},{85.5f,4,-37},
             {80,23.5f,-40.5f},{74.5f,37.5f,-51.5f},{64.5f,55.5f,-65},{57,63.5f,-84.5f},{52,64,-109}},
            {{94,-32,-109.5f},{95,-29,-85.5f},{96,-26.5f,-70.5f},{98.5f,-19.5f,-57.5f},{102,-9.5f,-50.5f},{104.5f,7,-53.5f},
             {104.5f,26.5f,-60.5f},{102.5f,48,-67.5f},{100.5f,64.5f,-73},{96.5f,69,-87},{94,70,-109.5f}},
            {{129,-28,-109.5f},{131,-20.5f,-87.5f},{131,-20,-78},{131,-16,-70},{132,-8,-65.5f},{133,2.5f,-66},
             {133,19,-68.5f},{131,35.5f,-76.5f},{129,51,-82},{130,64,-92},{129,70,-109.5f}}
        };
        const V crossSections[]={path(last[0],t),path(last[1],t),path(last[2],t),path(last[3],t)};
        return path(crossSections,row);
    }
    static V dock(float a){
        // Intersect an ankle ray with the welt and bury the stay end inside it.
        const V axis={-cosf(a),sinf(a),0},root={2,0,0};
        for(int j=0;j<2*Tread::Rows;++j){
            const V p=outline(j),q=outline(j+1),edge=q-p;
            const float w=cross(axis,edge).z;
            if(fabsf(w)<.00001f)continue;
            const float u=cross(p-root,axis).z/w;
            if(u>=-.001f&&u<=1.001f&&cross(p-root,edge).z/w>0)
                return blend(p,q,cap(u))-axis*3.65f;
        }
        return {-54,0,-109};
    }
    static V quarter(float a,float z){
        const float c=cosf(a),s=sinf(a);
        const float low=ease((-z-25)/44),side=ease((fabsf(a)-.80f)/.85f);
        const float back=expf(-sq((a+.145f)*2.35f));
        const float outer=ease((a-.8f)/.66f);
        const float heel=39.9f+low*1.7f+back*(11.f+low*2.1f);
        const float reach=44.3f+outer*.35f-low*(7.3f-8.f*outer);
        const float r=heel*(1-side)+reach*side;
        V p={2-r*c,r*s,z};
        if(z< -85){
            const V start=dock(a);
            const float weight=ease((-z-85)/22);
            p=blend(p,{start.x,start.y,z+(start.z+107.f)},weight);
        }
        return p;
    }
    void counter(){
        // Two curved heel stays joined by tapered ribs, with real openings.
        auto hem=[&](float u,float w){
            const float a=(u-.5f)*3.66f;
            return quarter(a,-21-7.2f*(1-cosf(a))+7*w);
        };
        strap(38,hem,3.f,Ox,-1);
        strap(38,[](float u,float w){
            const float a=(u-.5f)*3.66f;
            return quarter(a,-91.f+6*cosf(a)+11*w);
        },3.25f,Oak,-1);
        for(int i=-3;i<=3;++i){
            strap(10,[i](float u,float w){
                const float a=i*(.525f+.029f*u)+w*(i==0?.162f:.115f+.027f*u);
                const float end=-21-7.2f*(1-cosf(a));
                return quarter(a,-107.f*(1-u)+end*u)+V{-cosf(a),sinf(a),0}*1.8f;
            },3.2f,i==0?Ox:Oak);
        }
    }
    void straps(){
        for(int i=0;i<4;++i){
            strap(38,[i](float u,float w){
                const float v=u*10;
                const float width=(i==0?.215f:i==3?.19f:.17f)*(1+.24f*sinf(u*Tau*.5f));
                return arch(i+width*w,v);
            },2.8f,i==0||i==3?Ox:Oak,-1);
        }
    }
    // Each lace emerges through a brass eye, crosses the bridge, and
    // tucks behind the other run. Offsets follow the local leather normal.
    static Point bridge(float r,float t){
        const V s=arch(r+.01f,t)-arch(r-.01f,t);
        const V b=arch(r,t+.01f)-arch(r,t-.01f);
        return {arch(r,t),unit(cross(s,b))};
    }
    template<class Curve>
    void cord(int count,float radius,Tint color,Curve fn){
        constexpr int sides=6;
        Point last[sides],row[sides];
        for(int i=0;i<=count;++i){
            const float t=float(i)/count;
            const Point o=fn(t);
            const V d=unit(fn(cap(t+.006f)).p-fn(cap(t-.006f)).p);
            const V l=unit(cross(o.n,d)),u=unit(cross(d,l));
            for(int j=0;j<sides;++j){
                const float a=Tau*j/sides;
                const V n=l*cosf(a)+u*sinf(a);
                row[j]={o.p+n*radius,n};
            }
            for(int j=0;j<sides;++j){
                const int k=(j+1)%sides;
                if(i)quad(last[j],last[k],row[k],row[j],j<3?color:shade(color,.79f));
                if(!i||i==count){
                    const V n=d*(i?1.f:-1.f);
                    tri({o.p,n},{row[j].p,n},{row[k].p,n},Umber);
                }
            }
            for(int j=0;j<sides;++j)last[j]=row[j];
        }
    }
    void fitting(Point o,float size,bool eye=false){
        const V u=unit(cross(o.n,fabsf(o.n.z)<.82f?Up:V{1,0,0})),v=cross(o.n,u);
        auto ring=[&](int i,int k){
            const float a=Tau*i/10.f;
            const V r=u*cosf(a)+v*sinf(a);
            constexpr float radius[]={.79f,1.f,.84f,.53f,.43f};
            constexpr float height[]={-.18f,.07f,.31f,.39f,-.02f};
            return o.p+r*(size*radius[k])+o.n*(size*height[k]);
        };
        for(int i=0;i<10;++i){
            const int end=eye?4:3;
            for(int k=0;k<end;++k)flat(ring(i,k),ring(i+1,k),ring(i+1,k+1),ring(i,k+1),k==2?Gilt:k==1?Brass:Iron);
            tri({ring(i,end),o.n},{ring(i+1,end),o.n},
                {o.p+o.n*(eye?0:.42f*size),o.n},eye?Back:Brass);
        }
    }
    void ties(){
        for(int i=0;i<=3;++i)for(int s:{-1,1}){
            Point a=bridge(float(i),5+1.55f*s);
            a.p=a.p+a.n*2.9f;
            fitting(a,3.42f,true);
        }
        for(int i=0;i<3;++i)for(int s:{-1,1}){
            cord(15,1.56f,s==1?0xa36038:0x81442a,[i,s](float f){
                const float u=ease(f);
                const float t=5+s*1.55f*(1-2*f);
                Point q=bridge(i+u,t);
                const float crossing=4*f*(1-f);
                const float rise=2.42f+2.22f*ease(12*f*(1-f))+
                    (s==1?2.92f:-.42f)*sq(crossing);
                q.p=q.p+q.n*rise;return q;
            });
        }
    }
    // Tie the cut ends of the cuff into the highest instep strap.
    static V link(float s,float u,float w){
        const float a=s*1.735f;
        const Point tip=bridge(0,5+s*2.48f);
        const V base=quarter(a,-29.9f)+V{-cosf(a),sinf(a),0}*1.9f;
        const V out={0,s*3.65f,0};
        return blend(base,tip.p+tip.n*1.92f,u)+out*(4*u*(1-u))+Up*(4.8f*w);
    }
    void studs(){
        for(float s:{-1.f,1.f}){
            strap(8,[s](float u,float w){return link(s,u,w);},2.5f,Ox,-s);
            const V along=link(s,1,0)-link(s,.97f,0);
            const V n=unit(cross(along,Up))*(-s);
            fitting({link(s,.89f,0)+n*2.50f,n},2.48f);
        }
        for(int i=-3;i<=3;++i){
            const float a=i*.552f;
            const float z=-23.8f-7.2f*(1-cosf(a));
            const V n=unit(cross(Up,quarter(a+.01f,z)-quarter(a-.01f,z)));
            fitting({quarter(a,z)+V{-cosf(a),sinf(a),0}*1.8f+n*3.34f,n},i?2.4f:3.f);
        }
    }
    static void make(Mesh& mesh,bool left){
        const int first=mesh.size;
        ArenaCaliga shoe{mesh};
        shoe.welt();shoe.counter();shoe.straps();shoe.ties();shoe.studs();
        if(left)for(int i=first;i<mesh.size;i+=3){
            for(int j=0;j<3;++j){
                auto& v=mesh.data[i+j];v.p.y*=-1;v.n.y*=-1;
            }
            const Vertex t=mesh.data[i+1];mesh.data[i+1]=mesh.data[i+2];mesh.data[i+2]=t;
        }
    }
};
} // namespace Sand

#ifndef BBAEBIUS_CALIGA_GEOMETRY_ONLY
#include "Harness.h"
#include "ArenaWear.h"

namespace Sand {
// Fitted around the portrait, in millimetres relative to the head socket.
// Only write metres to Mesh. Uncapped sections leave the head cavity open.
struct ArenaHelm {
    Mesh& m;
    School kit;
    bool champion;
    Tint shell,rim,fibre;
    int fringe=-1;
    static float ease(float x){x=cap(x);return x*x*(3-2*x);}
    static float wave(float t){return sinf(.5f*Tau*t);}
    static V radial(float a){return {cosf(a),sinf(a),0};}
    bool closed()const{return kit==School::Murmillo||kit==School::Secutor;}
    bool soft()const{return kit==School::Retiarius||kit==School::Slinger;}
    struct Point {V p,n;};
    void put(Point a,Tint c){m.put(a.p*.001f,a.n,c);}
    void tri(Point a,Point b,Point c,Tint col){
        const V n=cross(b.p-a.p,c.p-a.p);
        if(dot(n,a.n+b.n+c.n)<0){const Point tmp=b;b=c;c=tmp;}
        put(a,col);put(b,col);put(c,col);
    }
    void quad(Point a,Point b,Point c,Point d,Tint col){
        tri(a,b,c,col);tri(a,c,d,col);
    }
    void flat(V a,V b,V c,V d,Tint col){
        const V n=cross(c-a,d-b).unit();
        quad({a,n},{b,n},{c,n},{d,n},col);
    }
    template<class Path> void patch(int cols,int rows,Tint col,Path fn,float side=1){
        constexpr int maxColumns=96;
        if(cols<1||cols>maxColumns||rows<1)return;
        Point last[maxColumns+1];
        for(int j=0;j<=rows;++j){
            const float v=float(j)/rows;
            Point left{},prior{};
            for(int i=0;i<=cols;++i){
                const float u=float(i)/cols;
                const float e=.0025f;
                V du=fn(cap(u+e),v)-fn(cap(u-e),v),dv=fn(u,cap(v+e))-fn(u,cap(v-e));
                const Point p={fn(u,v),cross(du,dv).unit()*side};
                if(i&&j)quad(prior,last[i],p,left,col);
                if(j)prior=last[i];
                left=last[i]=p;
            }
        }
    }
    // Rolled borders, not capped cylinders between every pair of samples.
    template<class Path> void cord(int count,float radius,Tint col,Path fn,V guide=Up){
        constexpr int sides=6;
        Point prev[sides+1];
        for(int i=0;i<=count;++i){
            const float t=float(i)/count;
            const V p=fn(t),w=(fn(t+.001f)-fn(t-.001f)).unit();
            const V a=cross(guide,w).unit(),b=cross(w,a);
            Point start{},last{};
            for(int k=0;k<=sides;++k){
                const float q=Tau*k/sides;
                const V n=a*cosf(q)+b*sinf(q);
                const Point pt={p+n*radius,n};
                if(i&&k)quad(start,prev[k],pt,last,col);
                if(i)start=prev[k];
                prev[k]=last=pt;
            }
        }
    }
    void boss(V p,V n,float r,Tint col,int count=12){
        const V a=cross(fabsf(n.z)>.87f?V{1,0,0}:Up,n).unit(),b=cross(n,a);
        const Point centre={p+n*(.56f*r),n};
        Point edge{},end{};
        for(int k=0;k<=count;++k){
            const float t=Tau*k/count;
            const V d=a*cosf(t)+b*sinf(t);
            const Point u={p+d*r-n*(.24f*r),d},v={p+d*(.79f*r)+n*(.31f*r),(n+d*.77f).unit()};
            if(k){quad(edge,u,v,end,col);tri(end,v,centre,col);}
            edge=u;end=v;
        }
    }
    float brow(float a)const{return 87+8*cosf(a)-3*sq(sinf(a));}
    float peak()const{return soft()?181.f:kit==School::Secutor?204.f:191.f;}
    V crown(float a,float t,float offset=0)const{
        const float r=cosf(t*.25f*Tau),h=sinf(t*.25f*Tau);
        const float rib=kit==School::Secutor?0:(soft()?1.f:2.f)*sq(cosf(8*a+.5f*h))*wave(t)*r;
        const float z=brow(a)+(peak()-brow(a))*h;
        return {5+(135*r+rib+offset)*cosf(a),(110*r+rib+offset)*sinf(a),z};
    }
    void bowl(){
        constexpr int sectors=64;
        patch(sectors,9,shell,[&](float u,float v){return crown(Tau*u,.966f*v);});
        for(int i=0;i<sectors;++i){
            const Point top={{5,0,peak()},Up};
            tri({crown(Tau*i/sectors,.966f),Up},{crown(Tau*(i+1)/sectors,.966f),Up},top,shell);
        }
        // Compressed lining, a rolled lower lip and a belt of hammered bosses.
        patch(sectors,3,soft()?fibre:Leather,[&](float u,float v){
            return crown(Tau*u,0,1.4f+2*wave(v))+Up*(v*18-12);
        });
        for(float h:{-10.f,6.f})cord(sectors,soft()?1.8f:2.1f,soft()?Leather:rim,
            [&](float t){return crown(Tau*t,0,2)+Up*h;});
        if(!soft()&&kit!=School::Secutor){
            for(int i=0;i<16;++i){
                const float a=Tau*i/16;
                boss(crown(a,0,3.4f)-Up*2,radial(a),i%4?3.f:5.f,Gilt,10);
            }
        }
        if(soft()){
            const bool folded=kit==School::Slinger;
            // Uneven laps in the woven band. The lighter kit has no metal
            // cheek pieces. Wrap the crown higher on the slinger.
            for(int j=0;j<(folded?5:2);++j){
                const float k=folded?.117f:.09f;
                const Tint thread=folded?(j%2?0x956039:0x805039):shade(fibre,j?.80f:1.f);
                patch(64,4,thread,[&](float u,float v){
                    const float a=Tau*u;
                    const float q=.031f+k*(j+v)+(.023f+.008f*j)*sinf(2*a+.68f*j);
                    V p=crown(a,q,4);
                    const V n=(radial(a)*cosf(1.57f*q)+Up*sinf(1.57f*q));
                    return p+n*(1.1f*sinf(10*a+2*v)+3.8f*wave(v)+.9f*sinf(10*v));
                });
            }
            const float seam=folded?-1.08f:1.39f;
            const V clasp=crown(seam,.068f,7);
            boss(clasp,radial(seam),11,Leather,14);
            boss(clasp+radial(seam)*5,radial(seam),6,Brass,12);
            for(int i=0;i<2;++i){
                const float a=3.94f+.19f*i;
                patch(5,10,fibre,[&](float u,float v){
                    const float q=a+.19f*u+.06f*sinf(4*v+i);
                    return crown(q,0,10+13*v+3*wave(2*u))-Up*(v*(91+29*i)+7*wave(u));
                });
            }
            boss(crown(4,0,11)+Up*3,radial(4),13,Leather);
        }
    }
    V brim(float a,float t)const{
        const bool wide=kit==School::Murmillo;
        const float w=wide?1.f:kit==School::Hoplomachus?.79f:.62f;
        const float outer=50*w*t,fold=sinf(a)*sinf(a);
        V p=crown(a,0,-8+outer);
        p.z+=16-(7+9*fold)*t-10*t*t*(1-cosf(a))-(wide?8:4)*sq(t)*fold;
        return p;
    }
    void shelf(){
        if(soft()||kit==School::Secutor||kit==School::Open)return;
        for(int s:{-1,1}){
            patch(64,s==1?4:2,s==1?shell:Dark,[&](float u,float v){
                return brim(Tau*u,v)-Up*(s<0?3.8f:0);
            },float(-s));
        }
        cord(64,3.4f,rim,[&](float u){return brim(u*Tau,1)-Up*1.9f;});
        cord(64,1.4f,Brass,[&](float u){return brim(u*Tau,.74f)+Up*.25f;});
    }
    // Leading edge curves around the orbit and then under the cheekbone.
    // The upper hinge is set on the rolled brow. The back cups the ear.
    V cheek(float side,float u,float v,float d=0)const{
        const float l=.51f+.49f*ease((v-.26f)*2.05f)-.15f*ease((v-.77f)*5)+.10f*ease(1-7*v);
        const float r=2.04f+.15f*wave(v)-.64f*ease(1-3*v);
        const float a=side*(l+(r-l)*u);
        const float base=-49+32*u-8*wave(u);
        const float width=1-(.17f-.09f*u)*ease((.52f-v)*2);
        const float relief=(closed()?1:3)*wave(u)*wave(v)+d;
        return {5+(135*width+relief)*cosf(a),(110*width+relief)*sinf(a),
            base+(brow(a)+9-base)*v};
    }
    void cheeks(){
        if(soft())return;
        // Sweep the back edge into the nape instead of leaving a plate
        // suspended off either side of the head.
        auto tail=[&](float u,float v){
            const V p=cheek(1,1,v);
            const float f=(p.x-5)/135,g=p.y/110;
            const float start=atan2f(g,f),a=start+u*(Tau-2*start);
            const float k=wave(u),h=sq(1-v),r=sqrtf(f*f+g*g);
            const float flare=(1-r)*k+(.11f*h+.025f*wave(v))*k;
            return V{5+135*(r+flare)*cosf(a),110*(r+flare)*sinf(a),
                p.z+v*(brow(a)-brow(start))+h*10*k};
        };
        patch(28,14,shell,tail);
        cord(28,2.75f,kit==School::Secutor?shell:rim,[&](float u){return tail(u,0);});
        for(float s:{-1.f,1.f}){
            patch(14,14,shell,[&](float u,float v){return cheek(s,u,v);},s);
            if(kit==School::Secutor)continue;
            auto border=[&](float u,float v){return cheek(s,u,v,.6f);};
            cord(14,2.6f,rim,[&](float v){return border(0,v);},{0,s,0});
            cord(11,2.2f,rim,[&](float v){return border(1,v*.784f);},{0,s,0});
            const V pin=border(1,.784f);
            boss(pin,V{pin.x,pin.y,0}.unit(),7,rim,10);
            cord(14,2.6f,rim,[&](float u){return border(u,0);});
            patch(6,10,kit==School::Thraex?Brass:Dark,[&](float u,float v){
                return cheek(s,.13f+.62f*u,.09f+.52f*v,1+2*wave(v)*wave(u));
            },s);
            // Embossed lyre and rivets along the return.
            for(float bend:{-.24f,.24f})
                cord(10,1.45f,rim,[&](float v){
                    return cheek(s,.42f+bend*(.06f+.77f*wave(v)),.118f+.446f*v,3.3f);
                },{0,s,0});
            for(float v:{.13f,.35f,.58f}){
                const V p=cheek(s,.88f,v,.6f);
                boss(p,V{p.x,p.y,0}.unit(),3,rim,8);
            }
            const V p=cheek(s,.47f,.805f,0),n=V{p.x,p.y,0}.unit();
            boss(p,n,15,rim,20);boss(p+n*7,n,10,Dark);boss(p+n*11,n,6,champion?0x4c6657:Gilt);
        }
    }
    // Arc length and height on a convex face plate. Leave room in front
    // of the nose, pull in under the chin and bring the ends into the hinges.
    static V visor(float arc,float z,float lift=0){
        const float a=arc/115,low=ease((-z+4)/69);
        const float bridge=12*ease(1-fabsf(arc)/39)*ease((z+31)/33)*ease((96-z)/42);
        const float x=141+bridge-18*low+lift-5*ease((z-60)/42);
        const float orbit=8.1f*ease((z-6)/38)*ease((96-z)/34);
        return {x*cosf(a),(114-15*low+lift)*sinf(a),z+25*low*sq(arc/120)+orbit};
    }
    static Point face(float arc,float z,float lift=0){
        V da=visor(arc+.1f,z)-visor(arc-.1f,z),dz=visor(arc,z+.1f)-visor(arc,z-.1f);
        return {visor(arc,z,lift),cross(da,dz).unit()};
    }
    // Form each aperture through the surface, with a bevel, a dark cut
    // edge and a common outer sampling grid. No alpha masks or black dots.
    void aperture(float x,float z,int nx,int ny,float rx,float ry,bool eye){
        const int count=2*(nx+ny);
        Point prev[4];
        const float rise=eye?2.9f:1.2f;
        for(int i=0;i<=count;++i){
            const int k=i%(nx+ny);
            const float s=i>=nx+ny&&i<count?-1.f:1.f;
            const float u=s*(k<nx?2.f*k/nx-1:1);
            const float v=s*(k<nx?-1:2.f*(k-nx)/ny-1);
            const float length=sqrtf(u*u+v*v);
            const float a=x+rx*u/length,b=z+ry*v/length;
            const Point edge=face(x+3*nx*u,z+3*ny*v),lip=face(a,b,rise);
            const Point mid=face(x+(rx+rise)*u/length,z+(ry+rise)*v/length,.25f);
            const Point hole=face(a,b,-3.8f);
            if(i){
                quad(prev[0],edge,mid,prev[1],shell);
                quad(prev[1],mid,lip,prev[2],eye?(kit==School::Secutor?0x9d6737:rim):kit==School::Murmillo?Brass:shell);
                flat(prev[2].p,lip.p,hole.p,prev[3].p,Dark);
            }
            prev[0]=edge;prev[1]=mid;prev[2]=lip;prev[3]=hole;
        }
    }
    void mask(){
        if(!closed())return;
        const bool smooth=kit==School::Secutor;
        auto plate=[&](float x,float z,int nx,int ny){
            patch(nx,ny,shell,[&](float u,float v){return visor(x+6*nx*u,z+6*ny*v);});
        };
        plate(-120,78,40,4);
        for(int s:{-1,1}){
            aperture(36.f*s,51,12,9,smooth?21.f:28.f,smooth?20.5f:18.5f,true);
            plate(s>0?72.f:-120.f,24,8,9);
        }
        for(int j=0;j<3;++j)for(int i=0;i<10;++i){
            const float x=-108+24*i,z=12-24*j;
            if(smooth&&(fabsf(x)>39||j==0))plate(x-12,z-12,4,4);
            else{
                const float r=smooth?4.6f:8.f;
                aperture(x,z,4,4,r,r,false);
            }
        }
        plate(-120,-60,40,2);
        cord(40,2.65f,smooth?shell:rim,[&](float u){return visor(240*u-120,-60);});
        for(float s:{-1.f,1.f}){
            cord(22,2.4f,smooth?shell:rim,[&](float v){return visor(120*s,162*v-60);},{0,s,0});
            if(!smooth)for(float z:{38.f,63.f}){
                const Point p=face(99*s,z);
                boss(p.p,p.n,5,rim);
            }
        }
        if(!smooth){
            cord(17,2.f,rim,[&](float v){return visor(0,156*v-58,.2f);},{1,0,0});
            boss(visor(0,84,1),{1,0,0},10,rim);
        }
    }
    // Saddle of the crest follows the bowl. Only the heavy class carries
    // the tall fan. A secutor has a low, rounded ridge.
    void fin(){
        const bool tall=kit==School::Murmillo;
        const bool low=kit==School::Secutor;
        auto vane=[&](float u,float v,float s){
            const float q=.32f+2.43f*u,rise=wave(u);
            const float h=low?15+14*rise:tall?35+36*rise:19+38*rise;
            return V{5+129*cosf(q)+(low?0:12-50*u)*v,
                s*((low?7:15)-5*v+1.7f*wave(v)),86+(peak()-91)*sinf(q)+h*v};
        };
        for(float s:{-1.f,1.f}){
            patch(24,4,low?shell:Brass,[&](float u,float v){return vane(u,v,s);},s);
            if(low)continue;
            patch(24,3,champion?0x4c6657:Dark,[&](float u,float v){
                return vane(.064f+.875f*u,.17f+.67f*v,s)+V{0,s*1.4f,0};
            },s);
            for(int i=1;i<=5;++i){
                const V p=vane(i/6.f,.54f,s)+V{0,s,0};
                boss(p,{0,s,0},champion&&i==3?11.f:4.3f,rim,10);
            }
        }
        patch(24,4,low?shell:rim,[&](float u,float v){
            return vane(u,1,cosf(v*Tau*.5f))+Up*(4*wave(v));
        });
        for(float t:{0.f,1.f})
            patch(4,3,low?shell:rim,[&](float u,float v){return vane(t,v,2*u-1);},1-2*t);
        if(!tall)return;
        fringe=m.size;
        auto tuft=[&](float u,float v,float s){
            const float h=(champion?83:59)+12*wave(u)+3*sinf(147*u)*v;
            const V p=vane(u,.945f,s);
            return p+V{(8-69*u)*v,s*(2.5f*sinf(41*Tau*u+v)+v*(champion?11:4)),v*h};
        };
        for(float s:{-1.f,1.f}){
            for(int i=0;i<42;++i){
                patch(2,2,shade(fibre,i%4?.8f:1.12f),[&](float u,float v){
                    return tuft((i+u)/42,v,s);
                },s);
            }
        }
        patch(84,1,fibre,[&](float u,float v){return tuft(u,1,1-2*v);});
        for(float t:{0.f,1.f})
            patch(4,3,fibre,[&](float u,float v){return tuft(t,v,2*u-1);},1-2*t);
    }
    // A cast hooked beak with an inset eye on each side of the swept comb.
    void griffin(){
        struct Station {float x,z,width,h;};
        const Station profile[]={
            {-35,235,10,18},{-12,242,18,26},{12,254,24,35},
            {41,267,27,34},{61,267,24,32},{76,264,19,25},
            {96,265,17,16},{113,260,13,13},{123,251,9,10},
            {126,242,6,6},{123,233,2,2}};
        for(int i=0;i<10;++i){
            auto point=[&](int j,float a){
                const auto p=profile[j];
                return V{p.x,p.width*cosf(a),p.z+p.h*sinf(a)};
            };
            patch(18,2,i>=5?Gold:Brass,[&](float u,float v){
                return mix(point(i,Tau*u),point(i+1,Tau*u),v);
            });
        }
        for(float s:{-1.f,1.f}){
            boss({59,24*s,271},{0,s,0},9,Gilt);
            boss({59,27*s,271},{0,s,0},6,Dark);
            boss({60,30*s,272},{0,s,0},2.6f,Gold,8);
            cord(10,3.7f,Gilt,[&](float t){return V{27+53*t,(27-10*sq(t))*s,284+4*wave(t)-12*t};},{0,1,0});
            patch(6,8,rim,[&](float u,float v){
                return V{36-89*v+(u-.5f)*27*(1-.90f*v),s*(12+13*v+5*wave(u)),283+34*v+12*wave(v)};
            },-s);
            cord(12,3.6f,Gilt,[&](float t){return V{20-69*t,s*(18-5*t),239+45*t+14*wave(t)};},{0,1,0});
        }
    }
    void plume(float s){
        const V base={31,s*79,139};
        auto stem=[&](float v){return base+V{-115*v*v,44*s*v,157*v-23*v*v};};
        auto feather=[&](float u,float v){
            const float t=.16f+.84f*v;
            const float q=2*u-1;
            const float x=(23+3*sinf(71*v))*wave(v)+1.5f;
            return stem(t)+V{q*x,s*(5-6*fabsf(q)),q*x*t};
        };
        patch(8,18,fibre,feather,-s);
        cord(20,1.75f,Gilt,[&](float v){return feather(.5f,v);},{0,1,0});
        patch(14,4,Brass,[&](float u,float v){
            return stem(.24f*v)+V{cosf(Tau*u),sinf(Tau*u),0}*(7+3*v);
        });
        for(float v:{.12f,.22f})cord(14,2,rim,[&](float u){return stem(v)+radial(u*Tau)*10;});
    }
    void crest(){
        if(closed()||kit==School::Thraex)fin();
        if(kit==School::Thraex)griffin();
        if(kit==School::Hoplomachus){plume(-1);plume(1);}
    }
    // The old dominant-axis projection left a rectangular seam across
    // the dome. An azimuthal chart centred above the head has no wrap on
    // the worn surface. Leave the separate high crest on its planar chart.
    struct Chart {float u,v;V tangent;bool flip;};
    static Chart map(const Vertex& p){
        const V d=p.p-V{.005f,0,.048f};
        const float r=sqrtf(sq(d.x)+sq(d.y));
        const float k=.183f*(r>.000001f?atan2f(r,d.z)/r:1/fmaxf(d.z,.001f));
        const V axis=d.unit(),n=p.n;
        const V turn=(axis+Up)*(1/fmaxf(.00001f,1+axis.z));
        const V x=V{1,0,0}-turn*axis.x;
        V tangent=x-n*dot(x,n);
        if(tangent.len()<.001f)tangent=cross(V{0,1,0}-turn*axis.y,n);
        return {.48f+d.x*k,.48f+d.y*k,tangent.unit(),dot(n,axis)<0};
    }
    // Work in head space, in metres. The free tips bend towards the
    // back, leaving a thin compressed layer against the contact plane.
    // Evaluate from the rest pose every time so release is reversible.
    struct Tip { V p,n,t; };
    static Tip fold(Tip rest,V up,float plane){
        constexpr float contact=.003f,blend=.009f;
        const float depth=plane+contact-dot(rest.p,up);
        if(depth<=-blend)return rest;
        const float slip=cap(.5f+depth/(2*blend));
        const float amount=depth<blend?blend*slip*slip:depth;
        V back=V{-1,0,0}+up*up.x;
        if(back.len()<.10f)back=V{0,1,0}-up*up.y;
        const V move=up+back.unit()*.72f;
        // A small residual thickness keeps compressed triangles apart.
        const float k=.987f;
        const V p=rest.p+move*fmaxf(k*amount,depth-.0025f);
        const V t=rest.t-move*(k*slip*dot(rest.t,up));
        const V n=rest.n*(1-k*slip)+up*(k*slip*dot(rest.n,move));
        return {p,n.unit(),t.unit()};
    }
    // The local skinned face has a lower head socket than the cast portraits.
    // Centre the two apertures on its eye line, with extra room across the
    // temples. Extend the cheek plates down to the jaw below the nose.
    static void fitLocal(Mesh& mesh,int first){
        for(int i=first;i<mesh.size;++i){
            auto& v=mesh.data[i];
            const V p=v.p;
            const float below=fminf(0.f,p.z-.024f);
            const float dz=below<0?1.32f:1.f;
            // Flare behind the ears and roll the back skirt down into
            // the nape. Fade out before the eyes and crown, so the same
            // face opening remains clear when the head tips forward.
            const float ear=cap((.069f-p.x)/.102f),low=cap((.083f-p.z)/.051f);
            const float w=ease(ear)*ease(low);
            const float dx=-6*ear*(1-ear)*ease(low)/.102f;
            const float dh=-6*low*(1-low)*ease(ear)/.051f;
            const V flare={-.024f,.225f*p.y,-.019f};
            v.p=V{p.x*1.11f,p.y*1.09f,.067f+p.z+.32f*below}+flare*w;
            const V x=V{1.11f,0,0}+flare*dx;
            const V y={0,1.09f+.225f*w,0},z=V{0,0,dz}+flare*dh;
            v.n=(cross(y,z)*v.n.x+cross(z,x)*v.n.y+cross(x,y)*v.n.z).unit();
        }
    }
    static int make(Mesh& mesh,School school,int style,int gear,bool ally,int* start=nullptr,int stage=0){
        const int first=mesh.size;
        const bool issued=ArenaKit::active(gear);
        const auto dye=ArenaForge::colors(gear);
        if(issued)school=dye.helmet;
        const bool chief=(gear&32)!=0&&!ally;
        const bool light=school==School::Retiarius||school==School::Slinger;
        const Tint cloth=ally?0x1e5961:school==School::Slinger?0x613523:Wine;
        const Tint base=light?0x523127:chief?0x4c6657:school==School::Hoplomachus?0x4c6657:
            school==School::Thraex?0x9d6737:style==4?Brass:Iron;
        ArenaHelm h{mesh,school,chief,base,chief?Gold:school==School::Thraex?Silver:Gilt,cloth};
        if(issued){h.shell=dye.plate;h.rim=dye.trim;h.fibre=dye.cloth;}
        h.bowl();
        if(stage<3){h.shelf();h.cheeks();h.mask();}
        ArenaWear::scar(mesh,ArenaWear::Crown,stage);
        const int count=mesh.size;
        if(stage<3){
            h.crest();
            if(issued&&ArenaKit::type(gear)==5)h.plume(1);
        }
        // The campaign cuirass also wears a helmet on the skinned hero.
        // Use the same eye line for the intact and damaged crown.
        if(style<0&&(issued||(gear&4)))fitLocal(mesh,first);
        if(start)*start=h.fringe;
        return count;
    }
};
} // namespace Sand

#ifndef BBAEBIUS_HELM_GEOMETRY_ONLY
#include "Serialization/MemoryReader.h"
#include "Portrait.inl"
#include "Components/BoxComponent.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicsEngine/SphylElem.h"
#include "CollisionQueryParams.h"
// A detached helmet follows the existing physics piece. Only partition
// the flexible tips when they actually reach a static surface. Worn
// helmets keep a single draw section and never trace the ground.
struct FHelmFringe {
    int32 Start=-1;
    bool Busy=false,Pressed=false;
    TArray<FProcMeshVertex> Rest;
    TArray<FVector> P,N;
    TArray<FProcMeshTangent> T;

    static Sand::V Vec(const FVector& A){return {float(A.X),float(A.Y),float(A.Z)};}
    static void Bind(UProceduralMeshComponent* Helm,USkeletalMeshComponent* Body,int32 First){
        if(First<0)return;
        auto State=MakeShared<FHelmFringe>();
        State->Start=First;
        TWeakObjectPtr<USkeletalMeshComponent> Wearer=Body;
        Helm->TransformUpdated.AddWeakLambda(Helm,[State,Wearer](
            USceneComponent* Part,EUpdateTransformFlags,ETeleportType){
            if(!IsInGameThread()||State->Busy||!Part->IsRegistered())return;
            auto* Parent=Part->GetAttachParent();
            if(!Parent||Parent==Wearer.Get()||!Parent->IsA<USkeletalMeshComponent>())return;
            TGuardValue<bool> Guard(State->Busy,true);
            State->Contact(CastChecked<UProceduralMeshComponent>(Part));
        });
    }
    void Contact(UProceduralMeshComponent* Helm){
        using namespace Sand;
        const auto& X=Helm->GetComponentTransform();
        UWorld* World=Helm->GetWorld();
        if(!World)return;
        FHitResult Hit;
        const FVector Anchor=X.GetLocation();
        const bool Land=World->LineTraceSingleByObjectType(Hit,Anchor,Anchor-FVector(0,0,44),
            FCollisionObjectQueryParams(ECC_WorldStatic))&&Hit.ImpactNormal.Z>.6;
        if(!Land&&!Pressed)return;
        const V Normal=Land?Vec(X.InverseTransformVectorNoScale(Hit.ImpactNormal)).unit():Up;
        const float Plane=Land?float((Hit.ImpactPoint-Anchor)|Hit.ImpactNormal)*.01f:-1;
        if(Rest.IsEmpty()){
            auto* Solid=Helm->GetProcMeshSection(0);
            if(!Solid||Helm->GetNumSections()!=1)return;
            const int32 End=Solid->ProcVertexBuffer.Num();
            if(Start<=0||Start>=End||Start%3||Solid->ProcIndexBuffer.Num()!=End)return;
            bool Touch=false;
            for(int32 I=Start;I<End;++I){
                const auto& Vertex=Solid->ProcVertexBuffer[I];
                if(dot(Vec(Vertex.Position),Normal)*.01f<Plane+.012f){Touch=true;break;}
            }
            if(!Touch)return;
            // ForgePart emits three independent vertices per triangle.
            // Move just the last complete triangles, retaining UV and colour.
            FProcMeshSection Brush;
            Brush.ProcIndexBuffer.Reserve(End-Start);
            for(int32 I=Start;I<End;++I){
                const int32 Id=Solid->ProcIndexBuffer[I];
                if(Id<Start||Id>=End)return;
                Brush.ProcIndexBuffer.Add(Id-Start);
            }
            Rest.Append(Solid->ProcVertexBuffer.GetData()+Start,End-Start);
            Brush.ProcVertexBuffer=Rest;
            for(const auto& Vertex:Rest)Brush.SectionLocalBox+=Vertex.Position;
            Solid->ProcVertexBuffer.SetNum(Start,EAllowShrinking::No);
            Solid->ProcIndexBuffer.SetNum(Start,EAllowShrinking::No);
            Helm->SetProcMeshSection(1,Brush);
            Helm->SetMaterial(1,Helm->GetMaterial(0));
        }
        P.Reset(Rest.Num());N.Reset(Rest.Num());T.Reset(Rest.Num());
        bool Moved=false;
        for(const auto& Vertex:Rest){
            const ArenaHelm::Tip Tip={Vec(Vertex.Position)*.01f,Vec(Vertex.Normal),Vec(Vertex.Tangent.TangentX)};
            const auto Current=ArenaHelm::fold(Tip,Normal,Plane);
            Moved|=dot(Tip.p,Normal)<Plane+.012f;
            P.Add(WorldPoint(Current.p));N.Add(WorldPoint(Current.n)*.01);
            T.Emplace(WorldPoint(Current.t)*.01,Vertex.Tangent.bFlipTangentY);
        }
        if(Moved||Pressed)Helm->UpdateMeshSection(1,P,N,TArray<FVector2D>(),TArray<FColor>(),T);
        Pressed=Moved;
    }
};

static void FillForgedSection(UProceduralMeshComponent* Item,FName Socket,const Sand::Mesh& Source,int32 HelmVertices,int32 Section=0){
    TArray<FVector> P,N;
    TArray<FColor> Colors;
    TArray<FVector2D> UV;
    TArray<FProcMeshTangent> Tangents;
    TArray<int32> Index;
    P.Reserve(Source.size);N.Reserve(Source.size);Colors.Reserve(Source.size);
    UV.Reserve(Source.size);Tangents.Reserve(Source.size);Index.Reserve(Source.size);
    const bool Shin=Socket==TEXT("calf_l")||Socket==TEXT("calf_r");
    for(int I=0;I<Source.size;I++){
        const auto& Vert=Source.data[I];
        P.Add(WorldPoint(Vert.p));N.Add(WorldPoint(Vert.n)*.01);
        FVector Normal=N.Last();
        if(I<HelmVertices){
            const auto Chart=Sand::ArenaHelm::map(Vert);
            UV.Emplace(Chart.u,Chart.v);
            Tangents.Emplace(WorldPoint(Chart.tangent)*.01,Chart.flip);
        }else{
            FVector Axis=FMath::Abs(Normal.Z)>.71?FVector::UpVector:FMath::Abs(Normal.Y)>.71?FVector::RightVector:FVector::ForwardVector;
            FVector X=Axis.Z==1?FVector::ForwardVector:(FVector::UpVector^Axis);
            FVector Y=Axis^X;
            UV.Emplace((P.Last()|X)/69.+.3,(P.Last()|Y)/69.+.2);
            Tangents.Emplace((X-Normal*(X|Normal)).GetSafeNormal(),(Normal|Axis)<0);
        }
        unsigned C=Vert.color;
        auto Linear=FLinearColor::FromSRGBColor(FColor(C>>16,(C>>8)&255,C&255));
        // Q1 varies the bronze shade per facet. Only the straps and lining
        // have fixed leather colours across its five finishes.
        const bool PlatedShin=Shin&&C!=0x623322&&C!=0x663320&&C!=0x762d22&&C!=0x3c2220&&C!=0x44302a;
        Linear.A=PlatedShin?.68f:C==Sand::Leather||C==Sand::Wine?.05f:C==Sand::Dark?.42f:
            (C==Sand::Gilt||C==Sand::Steel||C==Sand::Brass||C==Sand::Iron||C==Sand::Edge||
             C==Sand::Gold||C==Sand::Silver||C==0x4c6657||C==0xdca14b||C==0xd9a65c||C==0x556274||C==0x9d6737)?.79f:.03f;
        const float Alloy=Sand::ArenaForge::response(C);
        if(Alloy>=0&&I>=HelmVertices){
            Linear.A=Alloy;
            // Long fibres on haft and leather. Fine, close grain on metal.
            UV.Last().X*=Alloy>.2f?2.3:3.0;
            UV.Last().Y*=Alloy>.2f?1.15:.29;
        }
        Colors.Add(Linear.ToFColor(false));
        Index.Add(I%3==0?I:I%3==1?I+1:I-1);
    }
    Item->CreateMeshSection(Section,P,Index,N,UV,Colors,Tangents,false);
}
static UProceduralMeshComponent* ForgePart(USceneComponent* Parent,FName Socket,const Sand::Mesh& Source,int32 HelmVertices=0){
    auto* Item=NewObject<UProceduralMeshComponent>(Parent->GetOwner());
    Item->SetupAttachment(Parent,Socket);
    Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    FillForgedSection(Item,Socket,Source,HelmVertices);
    Item->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BBAEBIUS/Generated/M_Patina.M_Patina")));
    Item->RegisterComponent();
    return Item;
}
static UProceduralMeshComponent* ForgePiece(USkeletalMeshComponent* Parent,FName Socket,const Sand::Mesh& Source){
    return ForgePart(Parent,Socket,Source);
}
static UProceduralMeshComponent* ForumPiece(USceneComponent* Parent,const Sand::Mesh& Source){
    return ForgePart(Parent,NAME_None,Source);
}
static UProceduralMeshComponent* ForgeFieldPlate(USkeletalMeshComponent* Parent,const Sand::Mesh& M,
                                                      int Style,int Equipment,bool HeavyShell){
    using Layers=Sand::FieldCuirass;
    const FName Socket(TEXT("spine_01"));
    Layers Shell;
    if(!Shell.prepare(M,Style,Equipment,HeavyShell))return ForgePiece(Parent,Socket,M);
    auto* Item=NewObject<UProceduralMeshComponent>(Parent->GetOwner());
    Item->SetupAttachment(Parent,Socket);
    Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    auto* Finish=ArenaFinish(TEXT("M_Patina"));
    for(int I=0;I<Layers::Count;++I){
        FillForgedSection(Item,Socket,Shell.parts[I],0,I);
        Item->SetMaterial(I,Finish);
        Item->SetMeshSectionVisible(I,Layers::visible(I,0));
    }
    Item->RegisterComponent();
    return Item;
}
// One instance per arena. Call after Rival.Weapons, before the net wrapper.
struct FSlingFlight {
    Sand::SlingCast::Flight Arc;
    void Draw(Sand::Mesh& Mesh,const Sand::Game& Game,const FPerformer& Rival){
        Sand::flightGeometry(Mesh,Game);
        Sand::V Pouch{};
        bool Held=false;
        if(Game.missile.type==Sand::Throw::Stone&&Game.missile.time<=.05f&&
           Rival.Kit==Sand::School::Slinger&&!Rival.Fallen&&Rival.Skin&&Rival.Sword&&
           Rival.Sword->GetAttachParent()==Rival.Skin&&Rival.Sword->IsVisible()){
            for(const USceneComponent* Cord:Rival.Sword->GetAttachChildren()){
                if(!Cord||!Cord->ComponentHasTag(TEXT("ArenaSlingCord"))||!Cord->IsVisible())continue;
                const FVector P=Cord->GetComponentLocation()+Cord->GetUpVector()*(100.*Sand::SlingCast::Pouch);
                Pouch={float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};
                Held=true;break;
            }
        }
        const auto Shift=Arc.offset(Game,Pouch,Held);
        if(Shift.len()>0)for(int I=0;I<Mesh.size;++I)Mesh.data[I].p=Mesh.data[I].p+Shift;
    }
};
void FPerformer::Equip(){
    Sand::Mesh M;
    if(Equipment&8){
        // At court the portrait and the royal garments own the costume.
        // No gladiator harness, collision hull or invisible weapon mesh.
        Sword=ForgePiece(Skin,"hand_r",M);
        Shield=ForgePiece(Skin,"hand_l",M);
        Skin->HideBoneByName("head",PBO_None);
        CastHead=FPortrait::For(Style).Spawn(Skin);
        return;
    }
    const bool Issued=Sand::ArenaKit::active(Equipment);
    Sand::primaryGear(M,Kit,Sand::BladeMount::mace(Equipment,Style),Equipment,!Extra&&Style<0);
    Sand::Mesh Line;
    if(Kit==Sand::School::Slinger)Sand::SlingCast::split(M,Line);
    Sand::BladeMount::inlay(M,Kit,Equipment,Style);
    Sword=ForgePiece(Skin,"hand_r",M);
    Sword->SetRelativeLocation(WorldPoint(Sand::CourtAct::palm(false)));
    // Keep the original hand socket and the final upgrade geometry. The
    // background split reads a copy before M is reused for the off hand.
    if(!Extra&&Kit!=Sand::School::Slinger)
        WeaponView.Capture(M,Sword,Kit==Sand::School::Hoplomachus&&Sand::CampaignKit::read(Equipment).hand==2?Sand::School::Retiarius:Kit,Sand::BladeMount::mace(Equipment,Style));
    if(Line.size){
        Sword->SetRelativeRotation(FRotationMatrix::MakeFromZX(FVector::ForwardVector,FVector::RightVector).Rotator());
        auto* Cord=ForgePart(Sword,NAME_None,Line);
        Cord->ComponentTags.Add(TEXT("ArenaSlingCord"));
        Cord->SetRelativeLocation(WorldPoint(Sand::Up*Sand::SlingCast::Eye));
        Cord->SetAbsolute(false,true,false);
    }else if(!Extra&&Kit!=Sand::School::Slinger)Sword->ComponentTags.Add(TEXT("ArenaWeaponGrip"));
    M.size=0;
    const auto Fitted=Sand::CampaignKit::read(Equipment);
    const auto GuardKit=Fitted.shield(Kit);
    if(Issued)Sand::ArenaForge::board(M,Kit,Equipment,Ally);
    else if(Fitted.board>=2)Sand::ArenaForge::board(M,GuardKit,Sand::ArenaKit::pack(Fitted.board==2?2:3,0),false);
    else Sand::secondaryGear(M,GuardKit,Style,Extra);
    if(Ally){
        for(int I=0;I<M.size;++I){
            auto& Color=M.data[I].color;
            if(Color==Sand::Wine||Color==0x16434b)Color=0x175365;
        }
    }
    // Reserve a distinct hull-cache key for each fitted board. A portrait
    // is no longer a sufficient identifier when players can change kit.
    const int BoardShape=Issued?8192+Sand::ArenaKit::type(Equipment):Fitted.board?8224+Fitted.board:Style;
    if(Sand::usesShield(Kit))GroundShield.Fit(M,GuardKit,BoardShape,Extra);
    Shield=ForgePiece(Skin,"hand_l",M);
    // Both the tower and round meshes have their transverse grip at zero.
    // Set the palm before the first Hold, even when FitHand is unavailable.
    const bool HandGrip=!Extra&&Sand::usesShield(Kit);
    if(HandGrip)Shield->ComponentTags.Add(TEXT("ArenaShieldGrip"));
    Shield->SetRelativeLocation(HandGrip?WorldPoint(Sand::CourtAct::palm(true)):FVector(4,0,-5));
    if(HandGrip)ShieldView.Capture(M,Shield,GuardKit);
    if(Equipment&4){
        // The campaign helmet upgrade now includes an actual bowl and
        // articulated cheek guards. Keep the player's own head and sockets.
        M.size=0;
        const int32 Shell=Sand::ArenaHelm::make(M,Kit,Style,Equipment,Ally,&FringeStart);
        Helm=ForgePart(Skin,"head",M,Shell);
        Worn[Sand::ArenaWear::Crown]=Helm;
    }
    if((Style>=0||(Issued&&!Sand::ArenaKit::protagonist(Equipment)))&&!Extra){
        if(Style>=0){
            Skin->HideBoneByName("head",PBO_None);
            CastHead=FPortrait::For(Style).Spawn(Skin);
        }
        M.size=0;
        using namespace Sand;
        if(!(Equipment&4)){
            const int32 HelmVertices=ArenaHelm::make(M,Kit,Style,Equipment,Ally,&FringeStart);
            Helm=ForgePart(Skin,"head",M,HelmVertices);
            Worn[ArenaWear::Crown]=Helm;
        }
        Helm->SetAbsolute(false,false,true);
    }else if(Style>=0){
        M.size=0;Sand::helmet(M,Style);
        Helm=ForgePiece(Skin,"head",M);
        Helm->SetRelativeLocation({-2,0,5.9});
        Helm->SetRelativeScale3D({1.23,1.17,1.18});
    }
    if(!Extra){
        for(int I=0;I<2;++I){
            M.size=0;
            if(Skin->GetNumBones()==65)Sand::ArenaCaliga::make(M,I==0);
            else Sand::Harness::boot(M,I==0);
            ForgePiece(Skin,I?"foot_r":"foot_l",M);
        }
    }
    if(Style>=0&&!Extra){
        using namespace Sand;
        M.size=0;
        for(int K=0;K<6;++K){
            float W=.175f-.014f*K;
            V P=Up*(-.074f+.019f*K);
            M.rod(P,P+Up*.026f,W,W-.008f,K==0?Gilt:K%2?Leather:Dark,32,{0,1,0},.85f);
        }
        ForgePiece(Skin,"neck_01",M);
    }
    const bool HeavyShell=Style>=0?(Kit!=Sand::School::Retiarius&&Kit!=Sand::School::Slinger):(Equipment&2)!=0;
    if(!Extra){
        using Wear=Sand::ArenaWear;
        M.size=0;Wear::chest(M,Style,Equipment,HeavyShell,0);
        Worn[Wear::Breast]=FieldPlate?ForgeFieldPlate(Skin,M,Style,Equipment,HeavyShell):
            ForgePiece(Skin,"spine_01",M);
        if(!HeavyShell){
            M.size=0;Sand::Harness::crossbelt(M);
            ForgePiece(Skin,"spine_01",M);
        }
        Sand::Mesh LeftSkirt,RightSkirt;
        M.size=0;Sand::Harness::belt(M,LeftSkirt,RightSkirt,Style>=0);
        ForgePiece(Skin,"pelvis",M);
        ForgePiece(Skin,"thigh_l",LeftSkirt);
        ForgePiece(Skin,"thigh_r",RightSkirt);
        for(bool Right:{false,true}){
            M.size=0;Wear::greave(M,Style,Equipment,HeavyShell,Right,0);
            Worn[Right?Wear::RightLeg:Wear::LeftLeg]=ForgePiece(Skin,Right?"calf_r":"calf_l",M);
        }
        Sand::Mesh Lower;
        M.size=0;
        if(Wear::swordArm(M,Lower,Equipment,0)){
            ForgePiece(Skin,"upperarm_r",M);
            Worn[Wear::RightArm]=ForgePiece(Skin,"lowerarm_r",Lower);
        }
        M.size=0;Wear::offHand(M,Equipment,HeavyShell,0);
        Worn[Wear::LeftArm]=ForgePiece(Skin,"lowerarm_l",M);
    }
    if(!Issued&&Kit!=Sand::School::Open){
        M.size=0;
        // Contrasting upper-arm bands keep allies identifiable after target changes.
        for(float H:{-.072f,-.046f}){
            M.rod(Sand::Up*H,Sand::Up*(H+.023f),.114f,.112f,Ally?0x237587:0x9a2523,26);
        }
        ForgePiece(Skin,"upperarm_r",M);
    }
    if(HeavyShell&&Extra){
        // The more distant squad wears a simpler set of overlapping lames.
        using namespace Sand;
        M.size=0;
        for(int J=-2;J<7;J++){
            float H=.046f*J,W=.25f+.018f*sinf(J*.49f)+(J<1?.018f:0);
            V P=Up*H+V{.021f,0,0};
            M.rod(P,P+Up*.051f,W+.006f,W,Style%2?Steel:Iron,48,{0,1,0},.764f);
            M.rod(P,P+Up*.006f,W+.008f,W+.008f,Gilt,48,{0,1,0},.764f);
            for(float Sign:{-1.f,1.f}){
                V Rivet=P+V{W*.64f,W*Sign*.544f,.025f};
                M.rod(Rivet,Rivet+V{.012f,.003f*Sign,0},.008f,.006f,Gilt,10);
            }
        }
        ForgePiece(Skin,"spine_01",M);
        for(int J:{0,1}){
            M.size=0;
            V End={.103f,J?.02f:-.02f,-.25f};
            M.rod(End*.26f,End,.067f,.051f,Iron,32);
            M.band(End*.26f,End,.08f,.071f,Gilt,.014f);
            M.band(End*.26f,End,.92f,.056f,Gilt,.014f);
            ForgePiece(Skin,J?"lowerarm_r":"lowerarm_l",M);
            M.size=0;
            for(int K=0;K<3;K++){
                V P={0,J?.028f:-.028f,-.045f*K};
                M.rod(P,P+Up*.064f,.106f,.082f,K%2?Iron:Gilt,32);
            }
            ForgePiece(Skin,J?"upperarm_r":"upperarm_l",M);
        }
    }
}
// Never rebuild the actor or the animation instance on a damage transition.
// Regenerate from the original pattern, not a previously dented surface.
void FPerformer::RefreshArmor(const Sand::Fighter& F){
    using Wear=Sand::ArenaWear;
    for(int I=0;I<Wear::Count;++I){
        const int Stage=Wear::level(F,I);
        if(WornStage[I]==Stage)continue;
        WornStage[I]=Stage;
#if !UE_BUILD_SHIPPING
        const double T0=FPlatformTime::Seconds();
#endif
        auto* Part=Worn[I].Get();
        if(!Part||Part->GetAttachParent()!=Skin)continue;
        if(FieldPlate&&I==Wear::Breast&&Part->GetNumSections()==Sand::FieldCuirass::Count){
            for(int Layer=0;Layer<Sand::FieldCuirass::Count;++Layer)
                Part->SetMeshSectionVisible(Layer,Sand::FieldCuirass::visible(Layer,Stage));
            continue;
        }
        const bool HeavyShell=Style>=0?(Kit!=Sand::School::Retiarius&&Kit!=Sand::School::Slinger):(Equipment&2)!=0;
        Sand::Mesh Next;
        int32 Shell=0;
        switch(I){
        case Wear::Crown:
            Shell=Sand::ArenaHelm::make(Next,Kit,Style,Equipment,Ally,&FringeStart,Stage);
            break;
        case Wear::Breast:Wear::chest(Next,Style,Equipment,HeavyShell,Stage);break;
        case Wear::LeftArm:Wear::offHand(Next,Equipment,HeavyShell,Stage);break;
        case Wear::RightArm:{
            Sand::Mesh Upper;
            Wear::swordArm(Upper,Next,Equipment,Stage);
            break;
        }
        case Wear::LeftLeg:case Wear::RightLeg:Wear::greave(Next,Style,Equipment,HeavyShell,I==Wear::RightLeg,Stage);break;
        }
        if(Next.size){
            // CuirassContact section 1 contains refined triangles from the
            // previous shell. Their vertex IDs do not belong to this one.
            if(I==Wear::Breast&&Part->GetNumSections()>1)Part->ClearMeshSection(1);
#if !UE_BUILD_SHIPPING
            const double T1=FPlatformTime::Seconds();
#endif
            FillForgedSection(Part,Part->GetAttachSocketName(),Next,Shell);
#if !UE_BUILD_SHIPPING
            static const bool Measure=FParse::Param(FCommandLine::Get(),TEXT("RoomMeasure"));
            if(Measure)UE_LOG(LogTemp,Display,TEXT("ARENA_WEAR part=%d stage=%d n=%d generate=%.2f publish=%.2f"),I,Stage,Next.size,(T1-T0)*1000.,(FPlatformTime::Seconds()-T1)*1000.);
#endif
        }
    }
}
// The chamber, attached weapon and swept contact all use the evaluated legs.
static Sand::BladeMount FitHeldBlade(const Sand::Fighter& F,const Sand::AttackMotion& Motion,
                                    bool Blunt,Sand::V Grip,Sand::V Other,const USkeletalMeshComponent* Mesh){
    if(!Mesh||Motion.line!=Sand::AttackMotion::Line::Low||F.mounted||F.prone()||F.legLost||
       !(F.posture.pose.duck+F.posture.pose.slide>0))
        return Sand::BladeMount::solve(F,Mesh?Sand::BladeMount::fromPalm(F,Motion,Grip):Motion,Blunt,Grip,Other);
    auto Read=[&](FName Name){
        const FVector P=Mesh->GetSocketLocation(Name);
        return Sand::V{float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};
    };
    const Sand::Segment Legs[2]={
        {Read(TEXT("calf_l")),Read(TEXT("foot_l")),.065f},
        {Read(TEXT("calf_r")),Read(TEXT("foot_r")),.065f}
    };
    return Sand::BladeMount::solve(F,Motion,Blunt,Grip,Other,Legs);
}

void FPerformer::Weapons(const Sand::Fighter& F,const Sand::Fighter&,const Sand::Relic& Drop){
    const FVector Front=WorldPoint(F.face)*.01;
    const FVector Side=WorldPoint(F.face.right())*.01;
    const FVector Up=FVector::UpVector;
    const bool Pole=Kit==Sand::School::Retiarius||Kit==Sand::School::Hoplomachus;
    if(Kit==Sand::School::Retiarius&&!Drop.active)Shield->SetVisibility(F.throwWait<=0&&!F.severed);
    auto FollowParent=[](USceneComponent* Item){
        if(!Item||!Item->IsUsingAbsoluteRotation())return;
        const FQuat World=Item->GetComponentQuat();
        Item->SetAbsolute(false,false,false);
        Item->SetWorldRotation(World);
    };
    // On foot the wrist supplies position. Preserve the chosen world axes
    // if the skeletal pose evaluates later in the tick. Mounted poses and
    // loose equipment keep their own parent and rotation rules.
    auto SetHeldAxes=[&](UProceduralMeshComponent* Item){
        if(Extra||(Equipment&8)||Item->GetAttachParent()!=Skin)return;
        if(F.mounted)FollowParent(Item);
        else if(!Item->IsUsingAbsoluteRotation())Item->SetAbsolute(false,true,false);
    };
    // A whole shield is slung for the left-hand grip. Swing it around
    // the outside of the shoulder rather than through the chest. Attaching
    // to the trunk also keeps it independent of a subsequently lost arm.
    const auto Relay=Sand::GripRelay::read(F);
    if(!Extra&&!(Equipment&8)&&Kit==Sand::School::Open&&F.weapon){
        if(!Fallen&&F.armed()&&Sword->GetAttachParent()==Skin){
            const FName Socket=F.leftGrip?TEXT("hand_l"):TEXT("hand_r");
            if(Sword->GetAttachSocketName()!=Socket)
                Sword->AttachToComponent(Skin,FAttachmentTransformRules::KeepWorldTransform,Socket);
            Sword->SetRelativeLocation(WorldPoint(Sand::CourtAct::palm(F.leftGrip)));
        }
        if(!Fallen&&(!F.severed||F.slung())&&!F.gear.shieldBroken&&!Drop.active&&Shield->GetAttachParent()==Skin){
            const FName Socket=F.slung()?TEXT("spine_01"):TEXT("hand_l");
            if(Shield->GetAttachSocketName()!=Socket){
                Shield->AttachToComponent(Skin,FAttachmentTransformRules::KeepWorldTransform,Socket);
                if(!F.slung())Shield->SetRelativeLocation(WorldPoint(Sand::CourtAct::palm(true)));
            }
        }
    }
    // Only the owner of a fractured piece may release it.
    if(!Extra&&!(Equipment&8)){
        if(Sand::usesShield(Kit)){
            if(F.gear.shieldBroken&&Shield->GetAttachParent()==Skin)FollowParent(Shield);
            ShieldView.Step(GroundShield,F,Drop,F.gear,Sand::ArenaKit::active(Equipment));
        }
        WeaponView.Step(F.gear,F,Fallen||!F.armed());
    }
    if(Sand::usesShield(Kit)&&(Fallen||Drop.active)){
        if(Shield->GetAttachParent()==Skin)FollowParent(Shield);
        GroundShield.Drop(Shield,F,Drop);
    }
    if(Fallen||!F.armed()){
        auto Release=[&](UProceduralMeshComponent* Gear,FVector Half,float Center,double Spin){
            if(Gear->GetAttachParent()!=Skin)return;
            FollowParent(Gear);
            for(USceneComponent* Part:Gear->GetAttachChildren()){
                if(Part&&Part->ComponentHasTag(TEXT("ArenaSlingCord")))FollowParent(Part);
            }
            auto* Shape=NewObject<UBoxComponent>(Skin->GetOwner());
            Shape->SetWorldTransform(FTransform(Gear->GetComponentQuat(),Gear->GetComponentLocation()+Gear->GetUpVector()*Center));
            Shape->InitBoxExtent(Half);
            Shape->SetCollisionProfileName("PhysicsActor");
            Shape->SetCollisionResponseToAllChannels(ECR_Ignore);
            Shape->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
            Shape->RegisterComponent();
            Gear->AttachToComponent(Shape,FAttachmentTransformRules::KeepWorldTransform);
            Shape->SetSimulatePhysics(true);
            Shape->SetAngularDamping(2.4f);
            Shape->SetPhysicsLinearVelocity(Front*48+Side*Spin*92+Up*30);
            Shape->SetPhysicsAngularVelocityInDegrees(Side*230*Spin+Up*115);
        };
        if(!WeaponView.OwnsRelease())
            Release(Sword,Pole?FVector(5,10,126):FVector(4,7,65),Pole?64:47,F.leftGrip?-1:1);
        const bool Large=F.boardSchool()==Sand::School::Murmillo||F.boardSchool()==Sand::School::Secutor;
        if(Fallen&&!GroundShield.Released&&Shield->IsVisible())Release(Shield,Large?FVector(56,34,11):FVector(32,32,9),10,-1);
        if(Fallen)return;
    }
    if(!Drop.active&&!GroundShield.Released&&F.slung()&&
       !F.gear.shieldBroken&&Shield->GetAttachParent()==Skin){
        const double T=F.passing?Relay.sling:1.;
        const FVector Hand=Skin->GetSocketTransform(TEXT("hand_l")).TransformPosition(WorldPoint(Sand::CourtAct::palm(true)));
        const FTransform Torso=Skin->GetSocketTransform(TEXT("spine_01"));
        const FVector Back=Torso.TransformPosition(FVector(-15,0,15));
        const FVector BackNormal=Torso.TransformVectorNoScale(-FVector::ForwardVector).GetSafeNormal();
        const FVector BackUp=Torso.TransformVectorNoScale(FVector::UpVector).GetSafeNormal();
        const double Settle=Sand::GripRelay::ramp(.52f,1.f,float(T));
        const FVector Position=FMath::Lerp(Hand,Back,T)+(-Side*44.+Up*11.)*FMath::Sin(UE_DOUBLE_PI*T);
        const FVector Travel=Front*FMath::Cos(.99+T*(UE_DOUBLE_PI-.99))-Side*FMath::Sin(.99+T*(UE_DOUBLE_PI-.99));
        const FVector Normal=FMath::Lerp(Travel,BackNormal,Settle).GetSafeNormal();
        const FVector Top=FMath::Lerp(Up,BackUp,Settle).GetSafeNormal();
        SetHeldAxes(Shield);
        Shield->SetWorldLocationAndRotation(Position,FRotationMatrix::MakeFromZX(Normal,Top).Rotator());
        GroundShield.Hold(Shield);
    }else if(!Drop.active&&!GroundShield.Released&&!F.severed){
        FVector Dir=FMath::Lerp(Front*.49-Side,Front-Side*.15,double(Pose->Weight));
        if(Pose->Body.release>.001f)
            Dir=FMath::Lerp(Dir,Front*.10-Side-Up*(.48+.22*Pose->Body.sway),double(Pose->Body.release));
        if(F.block&&F.guardZone==Sand::Head)Dir+=Up*.24;
        if(F.block&&F.guardZone==Sand::Leg)Dir-=Up*.38;
        if((F.trauma.falling()||F.prone()||F.posture.pose.drop()>0)&&Sand::usesShield(Kit)&&!F.severed){
            const float Height=float(Shield->GetComponentLocation().Z)-F.p.z*100.f;
            const float Pitch=atan2f(float(Dir.Z),float(Dir.Size2D()));
            const float Lift=Sand::BladeMount::shieldTilt(Height,Pitch,GroundShield.Hull);
            if(Lift>Pitch)Dir=Dir.GetSafeNormal2D()*double(cosf(Lift))+Up*double(sinf(Lift));
        }
        if(Sand::usesShield(Kit))SetHeldAxes(Shield);
        Shield->SetWorldRotation(FRotationMatrix::MakeFromZX(Dir,Up).Rotator());
        GroundShield.Hold(Shield);
    }
    FVector Axis=Front*.8+Side*.33+Up*(-.47+Pose->Stride*.82);
    if(Pole)Axis=Front*.75+Side*.3+Up*.36;
    if(F.block)Axis=Up+Front*.22-Side*.3;
    if(F.charging)Axis=Front*(.8-F.charging)+Up*F.charging+Side*.54;
    if(!F.armed()||Sword->GetAttachParent()!=Skin)return;
    if(Relay.moving){
        auto Palm=[&](bool Left){
            const FName Name=Left?TEXT("hand_l"):TEXT("hand_r");
            const auto Hand=Skin->GetSocketTransform(Name);
            return Hand.TransformPosition(WorldPoint(Sand::CourtAct::palm(Left)));
        };
        const FVector LeftPalm=Palm(true),RightPalm=Palm(false);
        const double Alpha=Relay.fromLeft?1.-Relay.taken:Relay.taken;
        const auto Shaft=Front*Relay.axis.x+Side*Relay.axis.y+Up*Relay.axis.z;
        SetHeldAxes(Sword);
        Sword->SetWorldLocationAndRotation(FMath::Lerp(RightPalm,LeftPalm,Alpha),
            FRotationMatrix::MakeFromZX(Shaft,Side).Rotator());
        return;
    }
    if(F.leftGrip)Axis-=Side*(2.*FVector::DotProduct(Axis,Side));

    if(Kit==Sand::School::Slinger&&!(Equipment&8)){
        const FVector AxisCord=WorldPoint(Sand::SlingCast::direction(F))*.01;
        for(USceneComponent* Cord:Sword->GetAttachChildren()){
            if(Cord&&Cord->ComponentHasTag(TEXT("ArenaSlingCord"))){
                Cord->SetVisibility(Sword->IsVisible());
                Cord->SetWorldRotation(FRotationMatrix::MakeFromZX(AxisCord,Side).Rotator());
            }
        }
        return;
    }
    FVector Lateral=Side;
    auto Metres=[](FVector P){return Sand::V{float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};};
    const float Show=(Extra||(Equipment&8))?0.f:Sand::BladeMount::showcase(F,Style,*Pose);
    // Carry ignores charging. Use the same palm pivot and solve as release,
    // even when free aim has no separate directional preview.
    const bool RaisingMace=!F.swing&&F.charging>0&&Sand::AttackMotion::maceOverhead(F);
    if(!F.swing&&!RaisingMace&&!Extra&&!(Equipment&8)&&!F.severed&&!F.leftGrip&&
       Skin->DoesSocketExist(TEXT("hand_r"))&&Skin->DoesSocketExist(TEXT("hand_l"))){
        const auto Hand=Skin->GetSocketTransform(TEXT("hand_r")).TransformVectorNoScale(FVector::ForwardVector);
        const auto Grip=Sand::BladeMount::carry(F,Metres(Sword->GetComponentLocation()),
            {float(Hand.X),float(Hand.Y),float(Hand.Z)},Metres(Skin->GetSocketLocation(TEXT("hand_l"))),
            Show,Pose->Stride,Pose->Weight,Sand::BladeMount::point(*Pose,Show));
        if(Grip.ready){
            Axis=WorldPoint(Grip.z)*.01;
            Lateral=WorldPoint(Grip.x)*.01;
        }else if(Show>0){FollowParent(Sword);return;}
    }else if((F.swing>0||RaisingMace)&&!(Equipment&8)){
        const auto Motion=Sand::BladeMount::motion(F,Style,Pose->Cue);
        if(Motion.line!=Sand::AttackMotion::Line::None&&Motion.line!=Sand::AttackMotion::Line::Shield){
            const FName FreeHand=F.leftGrip?TEXT("hand_r"):TEXT("hand_l");
            if(!F.lostArm(F.leftGrip)&&!Skin->DoesSocketExist(FreeHand)){FollowParent(Sword);return;}
            const auto Other=F.lostArm(F.leftGrip)?Sand::V{}:Metres(Skin->GetSocketLocation(FreeHand));
            const auto Grip=FitHeldBlade(F,Motion,Sand::BladeMount::mace(Equipment,Style),
                                         Metres(Sword->GetComponentLocation()),Other,Skin);
            if(!Grip.ready){FollowParent(Sword);return;} // C09a skips this sample.
            Axis=WorldPoint(Grip.z)*.01;
            Lateral=WorldPoint(Grip.x)*.01;
        }
    }
    if(!F.swing&&(F.trauma.falling()||F.posture.pose.drop()>0)){
        if(F.trauma.falling()){
            double U=F.trauma.low;
            Axis=FMath::Lerp(Axis,Front*.93+Side*(.82-U*1.28)-Up*.12,U);
        }
        const auto Raised=Sand::BladeMount::clearTip(F,Sand::BladeMount::mace(Equipment,Style),
            Metres(Sword->GetComponentLocation()).z-F.p.z,{float(Axis.X),float(Axis.Y),float(Axis.Z)});
        Axis=WorldPoint(Raised)*.01;
    }
    SetHeldAxes(Sword);
    Sword->SetWorldRotation(FRotationMatrix::MakeFromZX(Axis,Lateral).Rotator());
}

// Assemble simple analytic shapes before registration. Never modify
// an archetype, a shared setup, or any live Chaos geometry.
struct FLooseFit {
    using Fit=Sand::LooseFit;
    static Sand::V Metres(FVector P){return {float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};}
    static Fit::Frame Pose(const FTransform& T){
        return {Metres(T.GetLocation()),Metres(T.GetUnitAxis(EAxis::X)*100.),
            Metres(T.GetUnitAxis(EAxis::Y)*100.),Metres(T.GetUnitAxis(EAxis::Z)*100.)};
    }
    static bool Install(UBoxComponent* Shape,const Fit& Plan,FTransform& Frame){
        if(!Shape||Shape->IsRegistered()||!(Plan.half.z>0))return false;
        Shape->InitBoxExtent(WorldPoint(Plan.half));
        auto* Setup=Shape->GetBodySetup();
        if(!Setup||Setup->GetOuter()!=Shape||Setup->AggGeom.BoxElems.Num()!=1||
           !Setup->AggGeom.SphylElems.IsEmpty())return false;
        Frame=FTransform(FRotationMatrix::MakeFromZX(WorldPoint(Plan.box.z),WorldPoint(Plan.box.x)).ToQuat(),
                         WorldPoint(Plan.box.origin));
        auto& Caps=Setup->AggGeom.SphylElems;
        Caps.Reserve(Plan.count);
        for(int I=0;I<Plan.count;++I){
            const auto& S=Plan.caps[I];
            FKSphylElem& E=Caps.AddDefaulted_GetRef();
            E.Center=WorldPoint((S.a+S.b)*.5f);
            E.Rotation=FRotationMatrix::MakeFromZ(WorldPoint(S.b-S.a)).Rotator();
            E.Radius=S.radius*100;E.Length=(S.b-S.a).len()*100;
        }
        return true;
    }
    // Read the same registered shapes for floor, foot and point tests.
    static Fit Read(UBoxComponent* Shape){
        Fit Result;
        Result.box=Pose(Shape->GetComponentTransform());
        Result.half=Metres(Shape->GetScaledBoxExtent());
        const auto* BI=Shape->GetBodyInstance();
        const auto* Setup=BI?BI->GetBodySetup():nullptr;
        if(!Setup||Setup->GetOuter()!=Shape)return Result;
        for(const auto& E:Setup->AggGeom.SphylElems){
            if(Result.count>=Fit::Limit)break;
            const FVector Span=E.GetTransform().GetUnitAxis(EAxis::Z)*(.5*E.Length);
            Result.caps[Result.count++]={Metres(E.Center-Span),Metres(E.Center+Span),E.Radius*.01f};
        }
        return Result;
    }
};

void FPerformer::Separate(FName Bone,Sand::V Push){
    const int32 Index=Skin->GetBoneIndex(Bone);
    if(Index!=4 && Index!=6 && Index!=9 && Index!=13 && Index!=11 && Index!=18 && Index!=16)return;
    const bool Crown=Index==4,IsArm=Index==13||Index==6;
    auto Bones=Skin->GetBoneSpaceTransforms();
    if(!Bones.IsValidIndex(Index))return;
    const FTransform Pivot=Skin->GetSocketTransform(Bone);
    // An unrelated injury must never move a previous stream to a different limb.
    const int Site=Crown?int(Sand::Head):Index==6?Sand::ImpactSite::RightArm:
        IsArm?int(Sand::Arm):(Index==9||Index==11)?Sand::ImpactSite::RightLeg:int(Sand::Leg);
    auto& Source=Wounds[Site];
    Source.Parent=Skin->GetParentBone(Bone);
    const auto SocketParent=Skin->GetSocketTransform(Source.Parent);
    const FName End=Index==6?"hand_r":IsArm?"hand_l":Index==9?"foot_r":"foot_l";
    FVector Link=Crown?Pivot.GetUnitAxis(EAxis::Z)*16:Skin->GetSocketLocation(End)-Pivot.GetLocation();
    if(Index==11||Index==18)Link=Pivot.GetUnitAxis(EAxis::X)*18;
    FVector Center=Pivot.GetLocation()+Link*.5;
    FTransform Frame(FRotationMatrix::MakeFromZ(Link).ToQuat(),Center);
    AActor* Owner=Skin->GetOwner();
    auto* Shape=NewObject<UBoxComponent>(Owner);
    // The hand/foot is the end of the whole limb. Use the first real
    // segment for the cut plane so that bent elbows do not tilt the socket.
    const bool IsAnkle=Index==11||Index==18;
    FVector Axis=Pivot.GetLocation()-SocketParent.GetLocation();
    if(!Crown&&!IsAnkle){
        const FName Next(Index==6?TEXT("lowerarm_r"):IsArm?TEXT("lowerarm_l"):Index==9?TEXT("calf_r"):TEXT("calf_l"));
        if(Skin->GetBoneIndex(Next)!=INDEX_NONE){
            const FVector Segment=Skin->GetSocketLocation(Next)-Pivot.GetLocation();
            // The humeral head sits inside the socket. Angle its exposed
            // rim partly towards the clavicle's lateral direction.
            Axis=IsArm?Segment.GetSafeNormal()*.61+Axis.GetSafeNormal()*.52:Segment;
        }
    }
    const bool Right=Index==6||Index==9||Index==11;
    const FName Bend(Index==6?TEXT("lowerarm_r"):IsArm?TEXT("lowerarm_l"):Right?TEXT("calf_r"):TEXT("calf_l"));
    bool Fitted=false;
    if(!Crown&&(IsAnkle||(Skin->GetBoneIndex(Bend)!=INDEX_NONE&&Skin->GetBoneIndex(End)!=INDEX_NONE))){
        const auto Base=FLooseFit::Pose(Pivot);
        const auto Tip=IsAnkle?Base:FLooseFit::Pose(Skin->GetSocketTransform(End));
        const auto Joint=IsAnkle?Base.origin:FLooseFit::Metres(Skin->GetSocketLocation(Bend));
        Fitted=FLooseFit::Install(Shape,Sand::LooseFit::fit(Base,Joint,Tip,IsArm,IsAnkle,Right),Frame);
    }
    if(!Fitted){
        const float Radius=Crown?13:IsArm?7:9;
        Shape->InitBoxExtent({Radius,Radius,Crown?14.:Link.Size()*.5+4});
    }
    Shape->SetWorldTransform(Frame);
    Source.Bind(SocketParent,Frame,Shape,Pivot.GetLocation(),Axis,IsAnkle);
    if(IsArm)Source.Offset=SocketParent.InverseTransformPosition(Pivot.GetLocation()-Axis.GetSafeNormal()*(Sand::LooseSleeve::Seat*100.));
    if(IsArm)Source.Part=Frame.InverseTransformPosition(SocketParent.TransformPosition(Source.Offset));
    Shape->SetCollisionProfileName("PhysicsActor");
    Shape->SetCollisionResponseToAllChannels(ECR_Ignore);
    Shape->SetCollisionObjectType(ECC_PhysicsBody);
    Shape->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
    Shape->SetCollisionResponseToChannel(ECC_PhysicsBody,ECR_Block);
    Shape->SetUseCCD(true);
    Shape->SetMaxDepenetrationVelocity(NAME_None,90.f);
    Shape->RegisterComponent();
    Shape->SetMassOverrideInKg(NAME_None,Crown?4.1f:IsArm?3.8f:Link.Size()<23?1.25f:8.8f);

    auto* Piece=NewObject<USkeletalMeshComponent>(Owner);
    Piece->SetupAttachment(Shape);
    Piece->SetRelativeTransform(Pivot.GetRelativeTransform(Frame));
    Piece->SetSkeletalMeshAsset(Skin->GetSkeletalMeshAsset());
    // Preserve the same skin and cloth instances on both sides of a break.
    for(int32 Slot=0;Slot<Skin->GetNumMaterials();++Slot)
        Piece->SetMaterial(Slot,Skin->GetMaterial(Slot));
    Piece->SetAnimInstanceClass(UCastMotion::StaticClass());
    Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Piece->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    Piece->SetVisibility(false);
    Piece->RegisterComponent();
    auto* Frozen=CastChecked<UCastMotion>(Piece->GetAnimInstance());
    Frozen->Snapshot=MoveTemp(Bones);
    Frozen->Branch=Index;
    Piece->TickAnimation(.001f,false);
    Piece->RefreshBoneTransforms();
    Piece->bPauseAnims=true;
    const int Cards=Piece->GetMaterialIndex("Locks");
    if(Cards>=0)for(int L=0;L<Piece->GetSkeletalMeshAsset()->GetLODNum();L++)
        Piece->ShowMaterialSection(Cards,Cards,false,L);
    if(Crown&&CastHead)Piece->HideBoneByName("head",PBO_None);
    Piece->SetVisibility(true);
    TArray<USceneComponent*> Items;
    Skin->GetChildrenComponents(false,Items);
    // Wear changes the number of vertices preceding the flexible plume.
    // Bind the final split only when the head is about to leave its socket.
    if(Crown&&Helm)FHelmFringe::Bind(Helm,Skin,FringeStart);
    for(auto* Item:Items){
        FName Socket=Item->GetAttachSocketName();
        if(Socket.IsNone()||Item==Sword||Item==Shield)continue;
        if(Socket==Bone || Skin->BoneIsChildOf(Socket,Bone)){
            Item->AttachToComponent(Piece,FAttachmentTransformRules::KeepRelativeTransform,Socket);
            if(IsArm&&Socket==Bone&&(Sand::ArenaKit::active(Equipment)||
               (CastHead&&Sand::RivalDress::applies(Style,Equipment,Extra,Ally)))&&
               Skin->GetNumBones()==65&&Skin->GetMaterialIndex(TEXT("Weave"))!=INDEX_NONE){
                auto* Panel=Cast<UProceduralMeshComponent>(Item);
                const auto* Section=Panel&&Panel->GetNumSections()==1?Panel->GetProcMeshSection(0):nullptr;
                if(Section&&Panel->GetRelativeTransform().Equals(FTransform::Identity,.0001)){
                    auto Cut=Sand::RivalDress::cut(Kit,Equipment);
                    Sand::Mesh Intact,Open,Collar;
                    Cut.shoulder(Intact,Right?1.f:-1.f);
                    if(Right)Cut.left=Cut.right; // panel layer count used by LooseSleeve
                    // Match the issued garment, not another accessory on
                    // the same socket. Leave unrecognised meshes untouched.
                    bool Matched=Section->ProcVertexBuffer.Num()==Intact.size;
                    for(int32 I=0;Matched&&I<Intact.size;I+=97)
                        Matched=Section->ProcVertexBuffer[I].Position.Equals(WorldPoint(Intact.data[I].p),.001);
                    const auto Facing=Pivot.InverseTransformVectorNoScale(-Axis.GetSafeNormal());
                    const auto Along=Pivot.InverseTransformVectorNoScale((Skin->GetSocketLocation(Bend)-Pivot.GetLocation()).GetSafeNormal());
                    const auto Seam=Pivot.InverseTransformVectorNoScale(Frame.TransformVectorNoScale(Source.PartAlong));
                    if(Matched&&Sand::LooseSleeve::open(Intact,FLooseFit::Metres(Facing*100.),
                        FLooseFit::Metres(Along*100.),Cut,Sand::WoundSurface::radius(Sand::Arm),Open,Collar,
                        FLooseFit::Metres(Seam*100.))){
                        // Match the donor's hidden vest section. Material
                        // instances transfer to the piece, visibility does not.
                        const int32 Vest=Skin->GetMaterialIndex(TEXT("Weave"));
                        for(int32 L=0;L<Piece->GetSkeletalMeshAsset()->GetLODNum();++L)
                            Piece->ShowMaterialSection(Vest,Vest,false,L);
                        FillForgedSection(Panel,Socket,Open,0);
                        if(Collar.size){
                            // Keep the surviving rigid fragment on the harness.
                            // Same owner, no collision, no weld and no new tick.
                            auto* Trim=ForgePiece(Skin,Source.Parent,Collar);
                            Trim->SetRelativeTransform(Pivot.GetRelativeTransform(SocketParent));
                        }
#if !UE_BUILD_SHIPPING
                        UE_LOG(LogTemp,Display,TEXT("LOOSE_SLEEVE part=%u layers=%d original=%d open=%d collar=%d"),
                            Shape->GetUniqueID(),Cut.left,Intact.size,Open.size,Collar.size);
#endif
                    }
                }
            }
            if(Item==Hair){Item->RemoveTickPrerequisiteComponent(Skin);Item->AddTickPrerequisiteComponent(Piece);}
        }
    }
    FVector Fwd=WorldPoint(Push).GetSafeNormal(),Side=FVector::UpVector^Fwd;
    Shape->SetSimulatePhysics(true);
    Shape->SetAngularDamping(2.6f);
#if !UE_BUILD_SHIPPING
    if(!Crown){
        const auto Bound=FLooseFit::Read(Shape);
        UE_LOG(LogTemp,Display,TEXT("LOOSE_FIT part=%u fit=%d capsules=%d mass=%.2f size_cm=(%.2f %.2f %.2f) low_cm=%.2f"),
            Shape->GetUniqueID(),int(Fitted),Bound.count,Shape->GetMass(),Bound.half.x*200,
            Bound.half.y*200,Bound.half.z*200,Bound.bottom()*100);
    }
#endif
    Shape->SetPhysicsLinearVelocity(Fwd*(Crown?178:113)+Side*(Right?(IsArm?33:92):IsArm?-33:-89)+FVector(0,0,69));
    Shape->SetPhysicsAngularVelocityInDegrees(Side*194+Fwd*76);
    ++Pieces;
    UE_LOG(LogTemp,Display,TEXT("SEPARATE bone=%s count=%d body=%d length=%.1f"),
        *Bone.ToString(),Pieces,Shape->IsSimulatingPhysics(),Link.Size());
}
#endif // BBAEBIUS_CALIGA_GEOMETRY_ONLY
#endif // BBAEBIUS_HELM_GEOMETRY_ONLY
#endif // BBAEBIUS_GRIP_TEST
