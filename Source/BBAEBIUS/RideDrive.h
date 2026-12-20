#pragma once
#include "RiderBalance.h"
#include "MountedContact.h"
#include "ArenaSurface.h"

namespace Sand {
// Components are measured in centimetres on the Studio War Horse and the
// 65-bone rider. GroundPose's leather sole extends below the old bare foot.
struct SaddleFit {
    static constexpr float Shortening=11.25f;
    static constexpr float Origin=72.f, Tread=82.4f;
    static constexpr float Toe=9.25f, Depth=12.48f;
    // Earlier Studio packs have fixed leathers. Sit a little lower and
    // rotate the boot onto the original bar without stretching the leg.
    static float hip(bool adjustable){return adjustable?100.7f:98.4f;}
    static float pitch(bool adjustable){return adjustable?.047f:.38f;}
    static float lift(bool adjustable){return adjustable?Shortening:0.f;}
};

// A frame of game input. Evaluate only after the horse animation has
// finished so the pelvis and both boots see the very same contact sample.
struct RideDrive {
    struct Direction {float x=0,y=0;};
    Direction face,stride;
    float hp=0,dt=0,speed=0,phase=0;
    bool mounted=false,reset=false;
    static RideDrive snapshot(const Fighter& f,float seconds,float cycle,bool newRider){
        return {{f.face.x,f.face.y},{f.stride.x,f.stride.y},f.hp,seconds,f.speed,cycle,
                f.mounted&&f.hp>0&&!f.ankle&&!f.legLost&&!f.bothLegsLost&&!f.knock,newRider};
    }
    RiderPose evaluate(RiderBalance& body,const SaddleMotion* support=nullptr)const{
        if(reset)body.reset();
        return body.follow(*this,dt,phase,support);
    }
};

// One solver for the two principal horses. Fighter positions are in metres,
// heading is independent of the camera, and only the game thread writes back.
class RidePair {
public:
    struct Input {
        V heading{};                  // desired horizontal nose direction
        float pace=0;                 // m/s, negative backs up
        ArenaSurface::Sample soil{};  // previous completed surface sample
    };
    using Ground=Game::MountGround;
    enum class Stop { None,Wall,Pole,Bridge,Walker,Horse };
    struct Motion {
        bool owns=false;
        Stop stop=Stop::None;
        V velocity{};
        float distance=0,seconds=0; // metres travelled, time to first obstruction
    };
    struct Step {
        Motion a{},b{};
        bool hit=false; // one fresh horse contact per encounter, no damage here
        float closing=0,seconds=0;
        V normal{};     // from a towards b
    };
    void reset(){*this=RidePair{};}
    bool waiting()const{return awaiting;}
    // Call once after round setup and each focus exchange. Never remount a
    // released rider just because the other one is still in the saddle.
    bool bind(Game& game){
        if(!game.horseUnlocked()||game.card.bridge()){
            game.a.mounted=game.b.mounted=false;
            reset();return false;
        }
        if(!ready||bout!=game.boutId||rival!=game.b.slot){
            if(ready&&bout==game.boutId&&game.card.teams()){
                for(auto& lane:game.lanes)
                    if(lane.rival.slot==rival)lane.rival.mounted=false;
            }
            if(!ready||bout!=game.boutId)heroNose={};
            rivalNose={};
            ready=true;bout=game.boutId;rival=game.b.slot;touching=false;
            game.b.mounted=false;
            awaiting=game.a.mounted&&eligible(game.a)&&eligible(game.b);
        }
        if(!eligible(game.b)){game.b.mounted=false;awaiting=false;}
        if(!eligible(game.a))game.a.mounted=false;
        // A newly selected walker may already be inside the future horse
        // hull. Keep the current position and wait for a free footprint.
        if(awaiting&&game.a.mounted){
            V axis;
            Body next=body(game.b);
            next.ridden=true;
            if(obstacle(game,next.p,next.front)==Stop::None&&
               separate(body(game.a,heroNose),next,axis)>.001f){
                game.b.mounted=true;awaiting=false;
            }
        }
        if(!game.a.mounted)heroNose={};
        if(!game.b.mounted)rivalNose={};
        return game.a.mounted&&game.b.mounted;
    }
    static Ground ground(const Climate& sky,const ArenaSurface::Sample& soil,bool deck){
        // Water and ice already have persistence in Climate/ArenaSurface.
        // Never advance a shared surface a second time for the opponent.
        return Game::mountGround(fmaxf(sky.water,soil.water),fmaxf(sky.ice,soil.ice),
                                 soil.depthMm(),soil.traction,deck);
    }
    // Aim beside the opposing shoulder: two nose-to-nose horses stop beyond
    // sword reach. Only observed positions and facing enter this approach.
    static Input approach(const Fighter& rider,const Fighter& other,float flank){
        V to=other.p-rider.p;to.z=0;
        const float d=to.len();
        const V side=other.face.right().unit()*(flank<0?-1.f:1.f);
        const V toward=(to+side*2.14f).unit();
        const bool back=d<1.78f;
        return {back?to.unit():toward,back?-1.7f:cap((d-2.4f)*1.45f,1.6f,13.f)};
    }
    // Check the same caps as the measured War Horse and the actual arena
    // doorway. A bridge card stays on foot even when an old save says mounted.
    static Stop obstacle(const Game& game,V p,V facing){
        p.z=0;
        if(game.card.bridge()){
            for(auto part:Mounted::parts)for(float end:{part.start,part.end}){
                const V q=p+facing*end;
                if(fabsf(q.x)+part.radius>DeckX||fabsf(q.y)+part.radius>DeckY)return Stop::Bridge;
            }
            return Stop::None;
        }
        if(p.len()>game.radius())return Stop::Wall;
        if(p.len()+Mounted::nose>=Game::PoleBand){
            for(auto part:Mounted::parts)for(float end:{part.start,part.end}){
                const V q=p+facing*end;
                if(q.len()+part.radius>Mounted::portal().wall(q,part.radius))return Stop::Wall;
            }
            if(game.posts)for(int i=0;i<Game::PoleCount;i++)
                if(Mounted::separate(p,facing,game.posts[i],Mounted::pole,true).len()>0)return Stop::Pole;
        }
        if(game.parkedHorse&&!game.a.mounted){
            V axis;
            const Body parked{game.parked,dir(game.horseYaw),0,true};
            if(separate({p,facing,0,true},parked,axis)<0)return Stop::Horse;
        }
        if(game.card.teams())for(const auto& lane:game.lanes)
            for(const Fighter* f:{&lane.ally,&lane.rival})
                if(f->hp>0&&!f->prone()&&Mounted::separate(p,facing,f->p,Mounted::walker,true).len()>0)
                    return Stop::Walker;
        return Stop::None;
    }
    // Live actors have already moved by one 90 Hz substep. Project the
    // actual three capsules instead of giving both horses a second stride.
    static void clearance(Game& game){
        auto& a=game.a;auto& b=game.b;
        if(!game.enemyHorseVisible())return;
        V& center=b.mounted?b.p:game.enemyPark;
        const V front=b.mounted?b.face:dir(game.enemyYaw);
        if(!b.mounted&&game.opposing.escapeAge<.55f)return;
        for(int i=0;i<5;++i){
            const V before=center;
            if(game.card.teams())for(auto& lane:game.lanes)
                for(Fighter* walker:{&lane.ally,&lane.rival})if(walker->hp>0&&!walker->prone())
                    center=center-Mounted::separate(center,front,walker->p,Mounted::walker,true);
            if(!a.mounted&&game.horseObstacle()){
                V axis;
                const float gap=separate({game.parked,dir(game.horseYaw),0,true},{center,front,0,true},axis);
                if(gap<0)center=center-axis*gap;
            }
            if(!b.mounted&&b.hp>0&&!b.prone())
                b.p=b.p+Mounted::separate(center,front,b.p,Mounted::walker,false);
            if(a.hp>0&&!a.prone()&&!a.trauma.falling()){
                V axis;
                const float room=separate(body(a),{center,front,0,true},axis);
                if(room<0){
                    if(axis.len()<.1f)axis=front.right();
                    const float carry=b.mounted?.5f:1.f;
                    a.p=a.p+axis*(room*carry);
                    center=center-axis*(room*(1-carry));
                    game.limitArena(a);
                }
            }
            Mounted::perimeter(game,center,front,b.mounted);
            if((center-before).len()<.00001f)break;
        }
    }
    static float gap(const Fighter& a,const Fighter& b){
        V axis;return separate(body(a),body(b),axis);
    }
    Step tick(Game& game,const Input& first,const Input& second,float dt){
        Step out;
        if(!riderFinite(dt)||dt<=0||dt>.1f||game.phase!=Fight||
           !valid(game.a,first)||!valid(game.b,second))return out;
        bind(game);
        Body a=body(game.a,heroNose),b=body(game.b,rivalNose);
        out.a.owns=a.ridden;out.b.owns=b.ridden;
        if(!a.ridden&&!b.ridden){touching=false;return out;}
        const Ground x=ground(game.climate,first.soil,false),y=ground(game.climate,second.soil,false);
        const int count=int(fmaxf(1,std::ceil(dt*180-.00001f)));
        const float h=dt/count;
        for(int i=0;i<count;++i){
            const float at=i*h;
            Body u=advance(game,game.a,a,first,x,h,at,out.a);
            Body v=advance(game,game.b,b,second,y,h,at,out.b);
            if(game.a.hp>0&&game.b.hp>0)resolve(a,b,u,v,h,at,out);
            out.a.distance+=(u.p-a.p).len();out.b.distance+=(v.p-b.p).len();
            a=u;b=v;
        }
        publish(game.a,a,out.a);publish(game.b,b,out.b);
        if(a.ridden){game.horseYaw=atan2f(a.front.y,a.front.x);heroNose=a.front;}
        if(b.ridden)rivalNose=b.front;
        return out;
    }

private:
    struct Body {V p,front;float speed;bool ridden;};
    unsigned bout=0;
    int rival=-1;
    V heroNose{},rivalNose{};
    bool ready=false,touching=false,awaiting=false;
    static bool eligible(const Fighter& f){
        return f.hp>0&&!f.ankle&&!f.headLost&&!f.legLost&&!f.bothLegsLost&&!f.knock&&!f.trauma.falling();
    }
    static bool valid(const Fighter& f,const Input& c){
        return riderFinite(f.p.x)&&riderFinite(f.p.y)&&riderFinite(f.p.z)&&riderFinite(f.speed)&&
               riderFinite(f.face.x)&&riderFinite(f.face.y)&&riderFinite(c.heading.x)&&
               riderFinite(c.heading.y)&&riderFinite(c.pace);
    }
    static Body body(const Fighter& f,V nose={}){
        // AI and lock-on may steer the rider's gaze before this call. Keep
        // the horse on its own continuous heading until an actual release.
        const V heading=nose.len()>.5f?nose:V{f.face.x,f.face.y,0};
        const V forward=heading.len()>.001f?heading.unit():V{1,0,0};
        const float sign=dot(f.stride,forward)<0?-1.f:1.f;
        return {f.p,forward,f.mounted?cap(f.speed*sign,-2.25f,Game::Gallop):0.f,f.mounted};
    }
    static void publish(Fighter& f,const Body& b,Motion& motion){
        if(!motion.owns)return;
        f.p=b.p;f.face=b.front;f.speed=fabsf(b.speed);
        f.stride=b.front*(b.speed<0?-1.f:1.f);
        f.step+=3.45f*motion.distance;
        motion.velocity=b.front*b.speed;
    }
    static Body between(const Body& a,const Body& b,float u){
        return {mix(a.p,b.p,u),mix(a.front,b.front,u).unit(),a.speed+(b.speed-a.speed)*u,a.ridden};
    }
    static void stop(Motion& out,Stop obstacle,float seconds){
        if(out.owns&&out.stop==Stop::None){out.stop=obstacle;out.seconds=seconds;}
    }
    static Body advance(const Game& game,const Fighter& f,const Body& b,const Input& in,
                        Ground ground,float dt,float at,Motion& out){
        if(!b.ridden)return b;
        const auto motion=Game::rideMotion(f,b.front,b.speed,in.heading,in.pace,ground,dt);
        Body next{b.p+(b.front+motion.front).unit()*motion.distance,motion.front,motion.speed,true};
        const auto block=obstacle(game,next.p,next.front);
        if(block==Stop::None)return next;
        float lo=0,hi=1;
        for(int i=0;i<14;i++){
            const float mid=(lo+hi)*.5f;
            const Body test=between(b,next,mid);
            if(obstacle(game,test.p,test.front)==Stop::None)lo=mid;
            else hi=mid;
        }
        stop(out,block,at+lo*dt);
        Body safe=between(b,next,lo);
        safe.speed=0;return safe;
    }
    static Segment hull(const Body& b,int i){
        if(!b.ridden)return {b.p,b.p,Mounted::walker};
        const auto part=Mounted::parts[i];
        return {b.p+b.front*part.start,b.p+b.front*part.end,part.radius};
    }
    static float separate(const Body& a,const Body& b,V& normal){
        const V line=b.p-a.p;
        normal=line.unit();
        if(line.len()>4)return line.len()-2*Mounted::nose;
        float best=100;
        for(int i=0;i<(a.ridden?3:1);++i)for(int j=0;j<(b.ridden?3:1);++j){
            const Segment x=hull(a,i),y=hull(b,j);
            const auto nearPair=closest(x,y);
            const float gap=sqrtf(nearPair.dist2)-x.radius-y.radius;
            if(gap>=best)continue;
            best=gap;
            const V axis=y.at(nearPair.v)-x.at(nearPair.u);
            if(axis.len()>.0001f)normal=axis.unit();
        }
        return best;
    }
    void resolve(const Body& a,const Body& b,Body& u,Body& v,float dt,float at,Step& out){
        V n;
        const float start=separate(a,b,n);
        if(start>.045f)touching=false;
        if(start>.30f)return;
        const float end=separate(u,v,n);
        if(end>.00015f||end>=start)return;
        // Resolve both positions at one common time; never push a rider
        // sideways through the other horse or through the nearest rail.
        float lo=0,hi=1;
        for(int i=0;i<14;i++){
            const float mid=(lo+hi)*.5f;
            if(separate(between(a,u,mid),between(b,v,mid),n)>.00015f)lo=mid;
            else hi=mid;
        }
        auto x=between(a,u,lo),y=between(b,v,lo);
        separate(x,y,n);
        const float seconds=at+lo*dt;
        const auto kind=a.ridden&&b.ridden?Stop::Horse:Stop::Walker;
        if(!touching&&kind==Stop::Horse&&!out.hit){
            out.hit=true;out.normal=n;out.seconds=seconds;
            out.closing=fmaxf(0,dot(u.front*u.speed-v.front*v.speed,n));
        }
        touching=true;
        stop(out.a,kind,seconds);stop(out.b,kind,seconds);
        x.speed=y.speed=0;u=x;v=y;
    }
};
} // namespace Sand
