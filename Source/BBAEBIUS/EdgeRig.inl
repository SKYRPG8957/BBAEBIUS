#include "FallingBlade.h"
#include "StrikePath.h"
#include "Performance.h"
#include "CourtPerformance.h"
#include "BodyReaction.h"

namespace Sand {
#include "GearStress.h"
// One game-thread history per stable attacker/victim pair. A change of
// viewpoint invalidates the kinematics, never the consumed contact.
class MeasuredStrike {
public:
    struct Pose {
        StrikePath::Frame frame{};
        AttackMotion motion{};
        unsigned weaponId=0,bodyId=0,shieldId=0;
        float remaining=0,ground=0; // swing countdown in seconds, floor Z in world metres
        // The grip is the attached component pivot, not the wrist socket.
        GearStress::Frame grip{},shield{};
        GearStress::Weapon weapon=GearStress::Weapon::Other;
        School guardKit=School::Open;
    };
    // Match CourtAct::grip's 3 mm tolerance after socket transformation.
    // Allow another 0.1 mm for two float world-space conversions.
    static bool attached(V palm,V pivot){
        return (palm-pivot).len()<=.0031f;
    }
    static bool swinging(const Fighter& owner,const Fighter& victim){
        return &owner!=&victim&&bodyActive(victim)&&bodyAllows(owner,owner.move)&&
               owner.swing>0&&!owner.held&&!owner.charging&&!owner.stun&&
               owner.throwing==Throw::None&&owner.move!=Bash&&owner.move!=Net;
    }
    // The retained handle is a child of the original socket component.
    // The latter stays visible for tracking even after section 0 is hidden.
    template<class Part>
    static bool visibleFace(Part* item){
        if(!item||!item->IsVisible())return false;
        const auto* section=item->GetProcMeshSection(0);
        return section&&section->bSectionVisible&&section->ProcVertexBuffer.Num()>=3;
    }
    template<class Part>
    static Part* attachedEdge(Part* sword,Part* stub,bool broken){
        if(!broken)return visibleFace(sword)?sword:nullptr;
        if(!sword||!sword->IsVisible()||!visibleFace(stub)||stub->GetAttachParent()!=sword)return nullptr;
        return stub;
    }
    static void handShape(FallingBlade::Frame& frame,School kit,bool mace,bool broken,bool hammer=false){
        FallingBlade::weapon(frame,kit,mace,hammer&&!broken);
        WeaponRemnant::trim(frame,kit,mace,broken);
    }
    void reset(){*this=MeasuredStrike{};}
    // At the accepted sweep, before gearAt projects the contact into the
    // moving shield frame. World metres/second and outward unit normal.
    // takeGear consumes only the logical contact. Read before the next pose.
    V gearWorldVelocity{},gearWorldNormal{};
    void cut(){have=false;pending={};gearWorldVelocity={};gearWorldNormal={};}
    // Consume only after the gameplay side accepted this pair and pose.
    // Logical inventory IDs are independent of transient component IDs.
    GearStress::Input takeGear(std::uint64_t tick,unsigned primary,unsigned secondary,
                               GearStress::Material material=GearStress::Material::Wood){
        if(tick!=step||!have||!pending.touch.valid()||!primary||!secondary)return {};
        auto result=pending;pending={};
        result.weaponId=primary;result.shieldId=secondary;result.material=material;
        return result;
    }
    bool grounded()const{return stopped;}

    // Supply the entire attack, including preparation, after both rigs were
    // evaluated. Tick advances once per simulation step, not per render pass.
    bool sample(StrikePath::Action action,std::uint64_t tick,const Pose& now,float dt,StrikePath::Hit& hit){
        hit={};
        if(seen&&(action.bout<last.bout||(action.bout==last.bout&&
            (tick<=step||action.swing<last.swing))))return false;
        pending={};gearWorldVelocity={};gearWorldNormal={};
        const bool next=!seen||action.bout!=last.bout||action.swing!=last.swing;
        if(next)stopped=false;
        const bool adjacent=have&&!next&&tick==step+1&&action.owner==last.owner&&action.victim==last.victim;
        last=action;step=tick;seen=true;
        have=action.active&&action.owner!=action.victim&&!stopped&&dt>=.000001f&&dt<=.125f&&
             std::isfinite(action.power)&&valid(now);
        if(!have)return false;
        bool found=false;
        if(adjacent&&prior.weaponId==now.weaponId&&prior.bodyId==now.bodyId&&
           prior.shieldId==now.shieldId&&prior.frame.rig.level==now.frame.rig.level&&
           now.motion.line==prior.motion.line&&prior.remaining>now.remaining&&
           prior.remaining-now.remaining<=dt+.0001f){
            const auto span=now.motion.window(prior.remaining,now.remaining);
            if(span.valid()&&dt*(span.to-span.from)>=.000001f)
                found=trace(action,now,span,dt,hit);
        }
        if(found&&hit.touch.shield){
            pending=gearAt(prior,now,hit);
            if(pending.touch.valid()){
                gearWorldVelocity=hit.bladeVelocity;
                gearWorldNormal=hit.touch.normal;
            }
        }
        prior=now;
        return found;
    }
private:
    using Region=FallingBlade::Region;
    StrikePath path;
    GearStress::Input pending{};
    Pose prior{};
    StrikePath::Action last{};
    std::uint64_t step=0;
    bool seen=false,have=false,stopped=false;

    static bool finite(V p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
    static bool usable(Segment s){
        return finite(s.a)&&finite(s.b)&&s.radius>0&&s.radius<=1&&(s.b-s.a).len()<=3;
    }
    static bool valid(const Pose& p){
        const auto& r=p.frame.rig;
        if(!(p.remaining>0&&std::isfinite(p.remaining)&&std::isfinite(p.ground)&&finite(p.frame.hand))||
           p.motion.line==AttackMotion::Line::None||p.motion.line==AttackMotion::Line::Shield||
           !(p.motion.lead>0&&p.motion.follow>0&&p.motion.lead<1&&p.motion.follow<1)||
           r.extras<0||r.extras>2||r.count<1||r.count>24)return false;
        for(int i=0;i<=r.extras;++i)if(!usable(r.edge(i)))return false;
        for(int i=0;i<r.count;++i)if(!usable(r.body[i].axis))return false;
        return true;
    }
    static bool consecutive(Segment a,Segment b,float limit){
        return fabsf(a.radius-b.radius)<.0001f&&(b.a-a.a).len()<=limit&&(b.b-a.b).len()<=limit;
    }

    // Match C03's hand-centred spherical interpolation at a window cut.
    // Chords would shorten a polearm and miss a floor scrape between poses.
    struct Arc {
        V hand,delta,from,to;
        float angle=0,r=0,s=0,ground=0,rise=0,bend=0;
        bool init(const Pose& a,const Pose& b,V p,V q,float radius){
            hand=a.frame.hand;delta=b.frame.hand-hand;
            from=p-hand;to=q-b.frame.hand;r=from.len();s=to.len();
            if(!(r>.0001f&&s>.0001f&&r<=3&&s<=3))return false;
            angle=atan2f(cross(from,to).len(),dot(from,to));
            if(angle>2.94f)return false;
            ground=a.ground+radius;rise=b.ground-a.ground;
            bend=angle<.001f?0:angle*(angle*fmaxf(r,s)+2*fabsf(s-r));
            return true;
        }
        V at(float t)const{
            V v=angle<.001f?mix(from,to,t):
                (from.unit()*sinf((1-t)*angle)+to.unit()*sinf(t*angle))*
                (((1-t)*r+t*s)/sinf(angle));
            return hand+delta*t+v;
        }
        float gap(float t)const{return at(t).z-ground-rise*t;}
        bool floor(float lo,float hi,float a,float b)const{
            // Linear floor and hand motion. For the remaining rotating
            // offset the maximum deviation from a chord is |p''| dt짼/8.
            const float least=fminf(a,b),error=bend*sq(hi-lo)*.125f;
            if(least>.00002f+error)return false;
            if(least<=.00002f||error<.000005f)return true;
            const float mid=.5f*(lo+hi),z=gap(mid);
            return floor(lo,mid,a,z)||floor(mid,hi,z,b);
        }
        bool floor(float lo,float hi)const{return floor(lo,hi,gap(lo),gap(hi));}
    };

    // Relative rotation of two measured right-handed frames. Interpolating
    // all axes by the same shortest arc preserves their roll and orthogonality.
    static bool orientation(const GearStress::Frame& a,const GearStress::Frame& b,
                            float t,GearStress::Frame& out){
        if(!a.valid()||!b.valid()||!finite(a.origin)||!finite(b.origin))return false;
        const V twist=cross(a.x,b.x)+cross(a.y,b.y)+cross(a.z,b.z);
        const float sine=twist.len(),cosine=dot(a.x,b.x)+dot(a.y,b.y)+dot(a.z,b.z)-1;
        const float turn=atan2f(sine,cosine);
        if(turn>2.94f)return false; // same ambiguous half-turn bound as C03
        out=a;out.origin=mix(a.origin,b.origin,t);
        if(sine<.000001f)return true;
        const V axis=twist*(1/sine);
        const float c=cosf(turn*t),s=sinf(turn*t);
        auto rotate=[&](V v){return v*c+cross(axis,v)*s+axis*(dot(axis,v)*(1-c));};
        out.x=rotate(a.x);out.y=rotate(a.y);out.z=rotate(a.z);
        return out.valid();
    }

    static GearStress::Input gearAt(const Pose& a,const Pose& b,const StrikePath::Hit& h){
        if(a.weapon!=b.weapon||b.weapon==GearStress::Weapon::Other||
           a.guardKit!=b.guardKit||h.piece<0||h.piece>b.frame.rig.extras||
           !h.touch.valid())return {};
        const float u=h.touch.time; // already expanded from C04 to the entire pose tick
        GearStress::Frame grip,shield;
        if(!orientation(a.grip,b.grip,u,grip)||!orientation(a.shield,b.shield,u,shield))return {};
        const float r=(a.grip.origin-a.frame.hand).len(),s=(b.grip.origin-b.frame.hand).len();
        if(r>.18f||s>.18f)return {};
        if(r>.0001f||s>.0001f){
            Arc palm;
            if(!palm.init(a,b,a.grip.origin,b.grip.origin,0))return {};
            grip.origin=palm.at(u);
        }
        // The selected segment can be a curved sword's distal blade or a
        // trident prong. Follow its wrist arc instead of a shortened chord.
        Arc tip;
        if(!tip.init(a,b,a.frame.rig.edge(h.piece).b,b.frame.rig.edge(h.piece).b,0))return {};
        return GearStress::measured(h,shield,grip.origin,tip.at(u),grip.y,b.weapon,
                                    b.guardKit,b.weaponId,b.shieldId);
    }

    bool trace(const StrikePath::Action& action,const Pose& now,AttackMotion::Window span,
               float dt,StrikePath::Hit& hit){
        const auto& first=prior.frame.rig;
        const auto& lastRig=now.frame.rig;
        if(first.extras!=lastRig.extras||(prior.frame.hand-now.frame.hand).len()>1.85f)return false;
        StrikePath::Frame a{},b{};
        a.hand=mix(prior.frame.hand,now.frame.hand,span.from);
        b.hand=mix(prior.frame.hand,now.frame.hand,span.to);
        a.rig.extras=b.rig.extras=first.extras;
        Arc arcs[6];
        for(int i=0;i<=first.extras;++i){
            const auto old=first.edge(i),cur=lastRig.edge(i);
            auto& base=arcs[2*i];auto& tip=arcs[2*i+1];
            if(!consecutive(old,cur,3.05f)||fabsf((old.b-old.a).len()-(cur.b-cur.a).len())>.04f||
               !base.init(prior,now,old.a,cur.a,cur.radius)||!tip.init(prior,now,old.b,cur.b,cur.radius))
                return false;
            auto slice=[&](float t){return Segment{base.at(t),tip.at(t),cur.radius};};
            (i?a.rig.extra[i-1]:a.rig.blade)=slice(span.from);
            (i?b.rig.extra[i-1]:b.rig.blade)=slice(span.to);
        }
        if((action.guarding||action.pole)&&(prior.frame.haft.radius>0||now.frame.haft.radius>0)){
            const Segment old=prior.frame.haft,cur=now.frame.haft;
            Arc base,tip;
            if(!usable(old)||!usable(cur)||!consecutive(old,cur,3.05f)||
               !base.init(prior,now,old.a,cur.a,cur.radius)||!tip.init(prior,now,old.b,cur.b,cur.radius))
                return false;
            auto slice=[&](float t){return Segment{base.at(t),tip.at(t),cur.radius};};
            a.haft=slice(span.from);b.haft=slice(span.to);
        }
        // Bone IDs survive hidden limbs, removal of a region and reordering.
        // A new guard needs both samples before a body hit can be trusted.
        bool guard=false;
        for(int i=0;i<lastRig.count;++i){
            const auto& cur=lastRig.body[i];
            if(cur.shield&&!action.guarding)continue;
            const Region* old=nullptr;
            for(int k=0;k<first.count;++k){
                const auto& p=first.body[k];
                if(p.bone==cur.bone&&p.zone==cur.zone&&p.right==cur.right&&p.foot==cur.foot&&
                   p.shield==cur.shield){old=&p;break;}
            }
            if(!old||!consecutive(old->axis,cur.axis,1.65f)){
                if(cur.shield)return false;
                continue;
            }
            guard|=cur.shield;
            auto at=[&](float t){auto v=cur;v.axis=cur.axis.blend(old->axis,t);return v;};
            a.rig.body[a.rig.count++]=at(span.from);
            b.rig.body[b.rig.count++]=at(span.to);
        }
        if(action.guarding&&!guard)return false;
        const float duration=dt*(span.to-span.from);
        // On a tap the evaluated hand may still be drawing back during
        // the first live sample. Keep pose history and test the floor,
        // but don't spend the thrust on the back of a rim.
        const V edge=b.rig.blade.b-b.rig.blade.a;
        const bool drawing=action.pole&&action.thrust&&dot(b.hand-a.hand,edge.unit())<-.12f*duration;
        const bool found=!drawing&&path.sample(action,a,b,duration,hit);
        const float end=found?cap(span.from+hit.seconds/dt,span.from,span.to):span.to;
        for(int i=0;i<2*(1+first.extras);++i){
            if(arcs[i].floor(span.from,end)){
                stopped=true;hit={};return false;
            }
        }
        if(!found)return false;
        // Return first contact in the original simulation tick's time base.
        hit.touch.time=end;hit.seconds=end*dt;
        return true;
    }
};
} // namespace Sand

#ifndef BBAEBIUS_EDGE_TEST
#include "Pell.h"
// The old falling-weapon sampler and ordinary C03 attacks never share a latch.
struct FFallingWeapon {
    Sand::FallingBlade Sweep;
    Sand::MeasuredStrike Live;
    bool FallBroken=false;
    static bool ShieldVisible(FPerformer& Figure,const Sand::Fighter& Person){
        if(!Person.hasShield()||Figure.GroundShield.Released||!Figure.Shield||
           !Figure.Shield->IsVisible()||Figure.Shield->GetAttachParent()!=Figure.Skin)return false;
        if(Sand::MeasuredStrike::visibleFace(Figure.Shield))return true;
        // A dented board can present a painted replacement section.
        for(USceneComponent* Child:Figure.Shield->GetAttachChildren())
            if(Sand::MeasuredStrike::visibleFace(Cast<UProceduralMeshComponent>(Child)))return true;
        return false;
    }
    static Sand::V Point(FVector P){return {float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};}
    static Sand::GearStress::Frame Attachment(const UProceduralMeshComponent* Mesh){
        auto Axis=[](FVector D){return Sand::V{float(D.X),float(D.Y),float(D.Z)};};
        return {Point(Mesh->GetComponentLocation()),Axis(Mesh->GetForwardVector()),
                Axis(Mesh->GetRightVector()),Axis(Mesh->GetUpVector())};
    }
    static Sand::Segment Transform(const FTransform& Pose,Sand::Segment Part){
        return {Point(Pose.TransformPosition(WorldPoint(Part.a))),
                Point(Pose.TransformPosition(WorldPoint(Part.b))),Part.radius};
    }
    static void BraceWrist(Sand::Game& G,FPerformer& Attacker,FPerformer& Target,
                           const Sand::Fighter& Source,const Sand::Fighter& Victim){
        if(!Attacker.Pose||!Attacker.Skin||!Source.swing||!G.edgePair(Source,Victim)||
           Source.prone()||Source.knock||Source.gear.weaponBroken||Source.evading()||
           (!G.fallGuard(Victim)&&!(Source.edgeClosed&&Victim.recoil>0))||
           !ShieldVisible(Target,Victim)||G.distance()>2.4f)return;
        const auto& Skin=Attacker.Skin->GetComponentTransform();
        const auto& Board=Target.Shield->GetComponentTransform();
        auto Local=[](FVector V){return Sand::V{float(V.X),float(V.Y),float(V.Z)};};
        auto& Stop=Attacker.Pose->Cue.stop;
        Stop.outward=Local(Skin.InverseTransformVectorNoScale(Board.GetUnitAxis(EAxis::Z)));
        if(Stop.outward.x>=-.25f)return;
        auto Convert=[&](Sand::V V){return Local(Skin.InverseTransformPosition(Board.TransformPosition(WorldPoint(V))));};
        for(int I=0;I<9;++I){
            const auto Wall=Sand::FallingBlade::guard(Victim.boardSchool(),I);
            Stop.boards[I]={Convert(Wall.a),Convert(Wall.b),Wall.radius*100.f};
        }
    }
    static void Collect(Sand::FallingBlade::Frame& Frame,FPerformer& Attacker,
                        FPerformer& Target,const Sand::Fighter& Source,const Sand::Fighter& Victim,
                        bool ShieldHeld,bool Equipped=false,const Sand::V* Post=nullptr){
        const bool Mace=Equipped?Sand::BladeMount::mace(Attacker.Equipment,Attacker.Style):Source.weapon!=0;
        Sand::MeasuredStrike::handShape(Frame,Source.edgeSchool(),Mace,Source.gear.weaponBroken,Source.fittings.hand==2);
        const auto& Weapon=Attacker.Sword->GetComponentTransform();
        Frame.blade=Transform(Weapon,Frame.blade);
        for(int I=0;I<Frame.extras;++I)Frame.extra[I]=Transform(Weapon,Frame.extra[I]);
        if(Post){Sand::Pell::collect(Frame,*Post);return;}
        // Nine overlapping strips approximate the shield held by hand_l.
        // Distinct negative IDs let the sweep match each moving strip.
        if(ShieldHeld&&ShieldVisible(Target,Victim)){
            const auto& Shield=Target.Shield->GetComponentTransform();
            for(int I=0;I<9;++I){
                const auto Strip=Transform(Shield,Sand::FallingBlade::guard(Victim.boardSchool(),I));
                Frame.body[Frame.count++]={Strip,-2-I,Sand::Arm,false,false,true};
            }
        }
        // Impact.inl supplies 15 capsules. The world poses come from the
        // evaluated sockets, including the current foot placement and lean.
        auto* Skin=Target.Skin;
        auto* Rig=Skin->GetPhysicsAsset();
        if(!Rig)return;
        for(const auto& Body:Rig->SkeletalBodySetups){
            if(!Body||Body->AggGeom.SphylElems.IsEmpty()||Frame.count>=24)continue;
            FName Joint=Body->BoneName;
            int32 Index=Skin->GetBoneIndex(Joint);
            // A portrait retains the animated head socket and its collider.
            // Hiding only the underlying face does not remove the head.
            bool Portrait=Index==4&&Target.CastHead&&!Victim.headLost;
            if(Index<1||Index>18||(!Portrait&&Skin->IsBoneHiddenByName(Joint)))continue;
            bool Upper=(Index>=6&&Index<=8)||(Index>=13&&Index<=15);
            bool Lower=(Index>=9&&Index<=11)||Index>=16;
            bool R=Index>=6&&Index<=11;
            bool Foot=Index==11||Index==18;
            const int Zone=Index==4?Sand::Head:Upper?Sand::Arm:Lower?Sand::Leg:Sand::Chest;
            if(!Sand::Game::fallPartPresent(Victim,Zone,R,Foot))continue;
            const auto& Form=Body->AggGeom.SphylElems[0];
            FTransform World=Skin->GetSocketTransform(Joint);
            FVector Center=World.TransformPositionNoScale(Form.Center);
            FVector Half=World.TransformVectorNoScale(Form.Rotation.RotateVector(FVector::UpVector)*(.5*Form.Length));
            Frame.body[Frame.count++]={{Point(Center-Half),Point(Center+Half),float(Form.Radius*.01)},
                                       Index,Zone,R,Foot,false};
        }
    }

    // Call after Weapons and socket refresh. No damage, target selection,
    // or extra FX here. The caller supplies stable IDs and the floor under
    // the blade, in world metres (not the rider's or jumper's root Z).
    bool Strike(Sand::Game& G,FPerformer& Cast,FPerformer& Other,
                const Sand::Fighter& Owner,const Sand::Fighter& Victim,
                Sand::StrikePath::Action Action,std::uint64_t Tick,float Dt,float GroundZ,
                Sand::StrikePath::Hit& Hit){
        Hit={};
        if(Action.bout!=G.boutId)return false;
        Sand::MeasuredStrike::Pose Sample;
        auto Skip=[&](){
            Action.active=false;
            return Live.sample(Action,Tick,Sample,Dt,Hit);
        };
        const bool AtPost=G.trainingPell && &Victim==&G.b;
        const FName MainHand=Owner.leftGrip?TEXT("hand_l"):TEXT("hand_r");
        const FName FreeHand=Owner.leftGrip?TEXT("hand_r"):TEXT("hand_l");
        if(!Action.active||!G.field||G.phase!=Sand::Fight||!Sand::MeasuredStrike::swinging(Owner,Victim)||
           Cast.Fallen||Cast.Kit!=Owner.school||Other.Kit!=Victim.school||
           (Cast.Equipment&8)||(Other.Equipment&8)||!Cast.Skin||!Cast.Pose||!Other.Skin||
           !Cast.Sword||!Cast.Sword->IsVisible()||Cast.Sword->GetAttachParent()!=Cast.Skin||
           Cast.Skin->GetOwner()->IsHidden()||(!AtPost&&Other.Skin->GetOwner()->IsHidden())||
           !Owner.armed()||Owner.passing||Cast.Sword->GetAttachSocketName()!=MainHand||
           !Cast.Skin->DoesSocketExist(MainHand)||Cast.Skin->IsBoneHiddenByName(MainHand)||
           Cast.Skin->IsBoneHiddenByName(Owner.leftGrip?TEXT("upperarm_l"):TEXT("upperarm_r"))||
           Cast.Skin->IsBoneHiddenByName(Owner.leftGrip?TEXT("lowerarm_l"):TEXT("lowerarm_r"))||
           (!Owner.lostArm(Owner.leftGrip)&&!Cast.Skin->DoesSocketExist(FreeHand)))return Skip();
        auto* EdgeMesh=Sand::MeasuredStrike::attachedEdge(Cast.Sword,Cast.WeaponView.GripPart(),Owner.gear.weaponBroken);
        if(!EdgeMesh)return Skip();
        Sample.remaining=Owner.swing;
        Sample.motion=HeldMotion(Cast,Owner);
        Sample.ground=GroundZ;
        const auto Hand=Cast.Skin->GetSocketTransform(MainHand);
        const auto Pivot=Point(Cast.Sword->GetComponentLocation());
        const auto Palm=Point(Hand.TransformPosition(WorldPoint(Sand::CourtAct::palm(Owner.leftGrip))));
        const auto Off=Owner.lostArm(Owner.leftGrip)?Sand::V{}:Point(Cast.Skin->GetSocketLocation(FreeHand));
        const auto Grip=FitHeldBlade(Owner,Sample.motion,
            Sand::BladeMount::mace(Cast.Equipment,Cast.Style),Pivot,Off,Cast.Skin);
        // Reject an old attachment or a skipped pose instead of fabricating
        // a blade from the requested direction. Use the evaluated mesh below.
        if(!Grip.ready||!Sand::MeasuredStrike::attached(Palm,Pivot)||
           !(Sand::dot(Grip.z,Point(Cast.Sword->GetUpVector()*100.))>=.9999f)||
           !(Sand::dot(Grip.x,Point(Cast.Sword->GetForwardVector()*100.))>=.9999f))return Skip();
        Sample.frame.hand=Point(Hand.GetLocation());
        Sample.frame.rig.level=G.level;
        Sample.weaponId=EdgeMesh->GetUniqueID();
        Sample.bodyId=Other.Skin->GetUniqueID();
        const bool Held=!AtPost&&ShieldVisible(Other,Victim)&&!G.shieldFor(Victim).active;
        if(Held&&Other.Shield){
            Sample.shieldId=Other.Shield->GetUniqueID();
            Sample.weapon=Sand::GearStress::weaponFor(Cast.Kit,Sand::BladeMount::mace(Cast.Equipment,Cast.Style));
            Sample.grip=Attachment(Cast.Sword);
            Sample.shield=Attachment(Other.Shield);
            Sample.guardKit=Victim.boardSchool();
        }
        Action.pole=Owner.intactPole()&&(Owner.move==Sand::Slash||Owner.move==Sand::Thrust);
        if(Action.pole||(Held&&!Owner.gear.weaponBroken)){
            const auto Shaft=Sand::FallingBlade::haft(Owner.edgeSchool(),Sample.weapon==Sand::GearStress::Weapon::Mace);
            if(Shaft.radius>0)Sample.frame.haft=Transform(Cast.Sword->GetComponentTransform(),Shaft);
        }
        Collect(Sample.frame.rig,Cast,Other,Owner,Victim,Held,true,AtPost?&Victim.p:nullptr);
        Action.guarding=Held&&G.fallGuard(Victim);
        Action.parry=Action.guarding&&Victim.parry>0;
        // An idle board still occupies space. Test it on the same time
        // line as the limbs, without granting a timed block.
        if(Held&&Action.pole&&G.polePanel(Owner,Victim))Action.guarding=true;
        Action.slide=Owner.sliding();
        Action.air=Owner.posture.airborne();
        Action.thrust=Sample.motion.line==Sand::AttackMotion::Line::Point;
#if !UE_BUILD_SHIPPING
        if(AtPost&&G.trainingRack&&Action.thrust&&Sample.remaining<.54f&&Sample.remaining>.25f&&
           FParse::Param(FCommandLine::Get(),TEXT("ArenaRackTest"))){
            const auto& PointLine=Sample.frame.rig.blade;
            const auto From=PointLine.a-Victim.p,To=PointLine.b-Victim.p;
            UE_LOG(LogTemp,Display,TEXT("RACK_POINT left=%.3f dist=%.2f a=(%.3f %.3f %.3f) b=(%.3f %.3f %.3f)"),
                Sample.remaining,G.distance(),From.x,From.y,From.z,To.x,To.y,To.z);
        }
#endif
#if !UE_BUILD_SHIPPING
        if(Action.pole&&Sample.remaining>.21f&&Sample.remaining<.58f&&
           FParse::Param(FCommandLine::Get(),TEXT("ArenaPoleDistances"))){
            float Wood=50.f,Metal=50.f;
            const auto& Shape=Sample.frame.rig;
            for(int I=0;I<Shape.count;++I){
                const auto& Region=Shape.body[I];
                if(Region.shield)continue;
                auto Gap=[&](Sand::Segment Edge){
                    return sqrtf(Sand::closest(Edge,Region.axis).dist2)-Edge.radius-Region.axis.radius;
                };
                Wood=FMath::Min(Wood,Gap(Sample.frame.haft));
                Metal=FMath::Min(Metal,Gap(Shape.blade));
            }
            UE_LOG(LogTemp,Display,TEXT("ARENA_SHAFT t=%.4f wood=%.4f metal=%.4f x=%.3f y=%.3f z=%.3f"),
                Sample.remaining,Wood,Metal,Sample.frame.haft.a.x,Sample.frame.haft.a.y,Sample.frame.haft.a.z);
        }
#endif
        if(!Live.sample(Action,Tick,Sample,Dt,Hit))return false;
        ToBindPose(Other,Hit.touch);
        return true;
    }

    static void ToBindPose(const FPerformer& Target,Sand::Contact& Hit){
        auto* Skin=Target.Skin;
        if(!Skin||Hit.shield||Hit.bone<1||Hit.bone>18||Hit.bone>=Skin->GetNumBones())return;
        FWornContact::Sample(Target,Hit);
        const auto Current=Skin->GetSocketTransform(Skin->GetBoneName(Hit.bone));
        const FTransform Rest(Skin->GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(Hit.bone));
        const auto Local=Current.InverseTransformVectorNoScale(WorldPoint(Hit.plane));
        Hit.plane=Point(Rest.TransformVectorNoScale(Local)).unit();
    }
    void Check(Sand::Game& G,FPerformer& Cast,FPerformer& Other,
               Sand::Fighter& Owner,Sand::Fighter& Victim,float Dt){
        const auto& Body=Owner.trauma;
        if(FallBroken!=Owner.gear.weaponBroken){
            FallBroken=Owner.gear.weaponBroken;
            Sweep.reset();
        }
        if(!G.fallWindow(Owner,Victim)||G.distance()>4.f||!Cast.Skin||!Other.Skin||
           !Sand::MeasuredStrike::attachedEdge(Cast.Sword,Cast.WeaponView.GripPart(),Owner.gear.weaponBroken)||
           !Cast.Sword||!Cast.Sword->IsVisible()||Cast.Sword->GetAttachParent()!=Cast.Skin||
           Cast.Skin->GetOwner()->IsHidden()||Other.Skin->GetOwner()->IsHidden()){
            Sweep.reset();
            return;
        }
        Sand::FallingBlade::Frame Frame;
        Frame.level=G.level;Frame.bout=G.boutId;
        Frame.sequence=Body.sequence;Frame.time=Body.fallTime;
        Collect(Frame,Cast,Other,Owner,Victim,G.fallGuard(Victim));
        Sand::Contact Touch;
        if(!Sweep.sample(Frame,Dt,Touch))return;
        ToBindPose(Other,Touch);
        if(G.fallHit(Owner,Victim,Touch)){
            UE_LOG(LogTemp,Display,TEXT("EDGE_CONTACT owner=%d side=%d phase=%d speed=%.2f closing=%.2f lost=%d zone=%d bone=%d guard=%d time=%.4f"),
                &Owner==&G.a?0:1,int(Touch.right),Body.sequence,Touch.velocity,Touch.closing,
                int(!Sand::Game::fallPartPresent(Victim,Touch.zone,Touch.right,Touch.foot)),
                Touch.zone,Touch.bone,int(Touch.shield),Touch.time);
        }
    }
};
#endif // BBAEBIUS_EDGE_TEST
