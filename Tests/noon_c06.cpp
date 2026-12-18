#include "../Source/BBAEBIUS/RideDrive.h"
#include "../Source/BBAEBIUS/Terraces.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace Sand;
namespace {
using Pair=RidePair;
using Input=Pair::Input;
using Stop=Pair::Stop;
Game race(Series mode=Series::Classic,int level=4){
    Game g;g.series=mode;g.field=g.playerView=true;g.level=level;
    g.climate.forced=Climate::Clear;g.requestEntry=false;g.round();
    g.a.p={-14,0,0};g.b.p={14,0,0};
    g.a.face={1,0,0};g.b.face={-1,0,0};g.a.speed=g.b.speed=0;
    return g;
}
void pairing(){
    Pair state;
    auto g=race(Series::Story,7);
    assert(g.a.mounted);
    assert(state.bind(g)&&g.a.mounted&&g.b.mounted);
    assert(g.standing(true)==5&&g.standing(false)==5);
    RiderBalance a,b;
    for(const auto* rider:{&g.a,&g.b}){
        auto frame=RideDrive::snapshot(*rider,.05f,.5f,true);
        const SaddleMotion support{};
        const auto pose=frame.evaluate(rider==&g.a?a:b,&support);
        assert(frame.mounted&&frame.hp==rider->hp&&pose.contactWeight>0);
    }
    const float mounted=g.b.reach();g.b.mounted=false;
    assert(fabsf(mounted-g.b.reach()-1.03f)<.00001f);
    assert(!state.bind(g)&&!g.b.mounted); // no instant remount after an explicit release
    g.swapFocus(g.lanes[2]);int slot=g.b.slot;
    assert(slot!=0&&state.bind(g)&&g.b.mounted);
    g.b.ankle=true;assert(!state.bind(g)&&!g.b.mounted);
    g.b.ankle=false;assert(!state.bind(g));
    ++g.boutId;assert(state.bind(g)&&g.b.slot==slot);
    g.b.hp=0;assert(!state.bind(g)&&!g.b.mounted);
    for(int n=1;n<=10;++n){
        auto r=race(Series::Story,n);state.reset();
        assert(state.bind(r)==(n==7));assert(r.b.mounted==(n==7));
    }
    for(int n:{10,14,15,26}){
        auto r=race(Series::Infinite,n);state.reset();
        assert(state.bind(r)==(n>=15));
    }
    g=race(Series::Story,7);state.reset();
    g.b.p=g.a.p+V{1.8f,0};
    assert(!state.bind(g)&&state.waiting()&&!g.b.mounted);
    const auto before=g.b.p;
    assert(!state.tick(g,{}, {},1.f/60).b.owns&&(g.b.p-before).len()==0);
    g.b.p=g.a.p+V{5,0};
    assert(state.bind(g)&&!state.waiting());
    const auto old=g.b.slot;g.swapFocus(g.lanes[1]);assert(state.bind(g));
    for(const auto& lane:g.lanes)if(lane.rival.slot==old)assert(!lane.rival.mounted);
    g=race(Series::Story,8);state.reset();g.a.mounted=true;
    assert(!state.bind(g)&&!g.a.mounted&&!g.b.mounted);
}
void weather(){
    ArenaSurface surface;Climate sky;sky.rain=1;
    for(int n=0;n<8;n++)surface.advance(1,1,0);
    surface.stamp(2,0,ArenaSurface::Contact::Hoof);
    auto sample=[&](){return Pair::ground(sky,surface.sample(2,0),false);};
    const auto wet=sample();sky.rain=0;
    surface.advance(.1,0,0);const auto after=sample();
    assert(after.mud>.65f&&after.mud>=wet.mud-.01f);
    for(int n=0;n<10;++n)surface.advance(1,0,0);
    const auto damp=sample();
    for(int n=0;n<45;++n)surface.advance(1,0,0);
    const auto dry=sample();
    assert(after.mud>damp.mud&&damp.mud>dry.mud&&!dry.mud);
    assert(after.grip<damp.grip&&damp.grip<dry.grip&&dry.grip==1);
    sky.water=.9f;
    assert(Pair::ground(sky,{},false).mud>.55f&&Pair::ground(sky,{},true).mud==0);
    sky.ice=1;
    assert(Pair::ground(sky,{},false).grip<after.grip);
    std::printf("C06 residual mud %.3f -> %.3f -> %.3f at 0.1, 10.1, 55.1 s\n",after.mud,damp.mud,dry.mud);
}
float straight(int hz,const V* posts){
    Pair state;auto g=race();g.posts=posts;
    g.a.p={-120,0,0};g.b.p={57,-68,0};
    const float dt=1.f/hz;
    int n=0;
    while(n<20*hz&&g.a.p.x<119.99f){
        const auto v=state.tick(g,{{1,0},Game::Gallop},{},dt);
        assert(v.a.owns&&v.b.owns&&fabsf(g.a.p.y)<.0001f);
        assert(g.a.speed<=Game::Gallop+.0001f&&g.b.speed==0);
        ++n;
    }
    assert(fabsf(n*dt-15)<.065f&&g.a.p.x<=120.0001f);
    return dt*n;
}
struct Result {float end=0,stop=0,turn=0,velocity=0;};
Result course(int hz,float water,float ice=0){
    auto g=race();Pair s;
    g.a.p={-36,-26};g.b.p={36,26};g.climate.water=water;g.climate.ice=ice;
    const float dt=1.f/hz;
    Result out;
    auto go=[&](V face,float pace){
        const auto r=s.tick(g,{face,pace},{face*(-1),pace},dt);
        assert(r.a.owns&&r.b.owns&&!r.hit&&r.a.stop==Stop::None&&r.b.stop==Stop::None);
        assert((g.a.p+g.b.p).len()<.0002f&&(g.a.face+g.b.face).len()<.0001f);
        assert(fabsf(g.a.speed-g.b.speed)<.0001f&&g.a.speed>=0);
        assert(fabsf(dot(g.a.stride,g.a.face.right()))<.001f);
        assert(g.a.mounted&&g.b.mounted);
        if(g.a.speed>0)assert(fabsf(r.a.velocity.len()-g.a.speed)<.0001f);
    };
    for(int i=0;i<hz;++i)go({1,0,0},12);
    out.velocity=g.a.speed;out.end=g.a.p.x+36;
    auto save=s;auto fresh=g;
    const V where=g.a.p;
    int frames=0;
    while(g.a.speed>0&&frames++<hz*4)go({},0);
    assert(!g.a.speed&&frames<hz*4);
    out.stop=(g.a.p-where).len();
    const auto still=g.a.p;
    for(int i=0;i<hz;++i)go({},0);
    assert((g.a.p-still).len()==0);
    s=save;g=fresh;
    for(int i=0;i<hz/2;++i)go({0,1,0},12);
    out.turn=atan2f(g.a.face.y,g.a.face.x);
    assert(out.turn>0&&out.turn<=Tau*.25f);
    return out;
}
void meet(int hz,float angle){
    auto g=race();Pair s;
    const V line=dir(angle);
    g.a.p=line*(-14);g.b.p=line*14;g.a.face=line;g.b.face=line*(-1);
    const float dt=1.f/hz;
    int hits=0;
    for(int k=0;k<2*hz;++k){
        const V x=g.a.p,y=g.b.p;
        auto r=s.tick(g,{line,Game::Gallop},{line*(-1),Game::Gallop},dt);
        if(r.hit){
            ++hits;assert(r.closing>32&&r.seconds>=0&&r.seconds<=dt);
            assert(dot(r.normal,line)>.99f);
            assert(r.a.stop==Stop::Horse&&r.b.stop==Stop::Horse);
        }
        assert((g.a.p+g.b.p).len()<.0002f);
        assert((g.a.p-x).len()<dt*16.28f&&(g.b.p-y).len()<dt*16.28f);
        assert(Pair::gap(g.a,g.b)>-.0001f);
    }
    assert(hits==1&&!g.a.speed&&!g.b.speed);
    assert(fabsf(g.distance()-2*Mounted::nose)<.001f);
    for(int k=0;k<hz;++k){
        const auto r=s.tick(g,{line,-2},{line*(-1),-2},dt);
        assert(!r.hit);
    }
    assert(g.distance()>6);
    for(int k=0;k<hz;++k)if(s.tick(g,{line,8},{line*(-1),8},dt).hit)++hits;
    assert(hits==2); // separation rearms the pair
}
void walls(int hz,const V* posts){
    auto g=race();Pair state;g.a.p={79,79,0};
    const float dt=1.f/hz;const V aim=V{1,1,0}.unit();g.a.face=aim;
    Stop last=Stop::None;
    for(int k=0;k<2*hz;k++){
        auto r=state.tick(g,{aim,Game::Gallop},{},dt);
        if(r.a.stop!=Stop::None)last=r.a.stop;
        assert(g.a.p.len()+Mounted::nose<=ArenaStory::ForumArt::CameraEdge+.001f);
        assert(Pair::obstacle(g,g.a.p,g.a.face)==Stop::None);
    }
    assert(last==Stop::Wall&&!g.a.speed);
    const auto rest=g.a.p;
    for(int k=0;k<hz;++k)state.tick(g,{aim,-2},{},dt);
    assert((g.a.p-rest).len()>1.8f);
    g.posts=posts;g.a.p={79,79,0};g.a.speed=0;
    for(int k=0;k<hz;++k){
        auto st=state.tick(g,{aim,Game::Gallop},{},dt);
        if(st.a.stop!=Stop::None)last=st.a.stop;
    }
    assert(last==Stop::Pole&&!g.a.speed);
    for(int i=0;i<Game::PoleCount;++i){
        V p=posts[i];p.z=0;
        auto face=p.unit();
        assert(Pair::obstacle(g,p-face*1.62f,face)!=Stop::None);
    }
    auto bridge=race(Series::Story,8);
    assert(Pair::obstacle(bridge,{0,0,DeckZ},dir(0))==Stop::None);
    assert(Pair::obstacle(bridge,{0,DeckY-1,DeckZ},dir(Tau*.25f))==Stop::Bridge);
    assert(Pair::obstacle(bridge,{DeckX-1,0,DeckZ},dir(0))==Stop::Bridge);
    auto t=race(Series::Story,7);
    t.lanes[2].ally.p={-9,0,0};state.reset();
    for(int i=0;i<hz;++i){
        if(state.tick(t,{{1,0},Game::Gallop},{},dt).a.stop==Stop::Walker)last=Stop::Walker;
    }
    assert(last==Stop::Walker&&t.a.p.x<-10.8f);
}
void tactics(int hz){
    auto g=race();Pair s;assert(s.bind(g));
    float nearest=100;
    for(int k=0;k<6*hz;++k){
        auto guide=Pair::approach(g.b,g.a,1);
        s.tick(g,{},guide,1.f/hz);
        nearest=fminf(nearest,g.distance());
        assert(Pair::gap(g.a,g.b)>-.0001f);
    }
    assert(nearest<g.b.reach()&&nearest>1);
    auto before=g.b.p;g.b.knock=.1f;
    assert(!s.tick(g,{},{{1,0},8},.01f).b.owns&&!g.b.mounted);
    assert((before-g.b.p).len()==0);
}
void cameraAndParking(){
    auto g=race();Pair s;
    auto r=s.tick(g,{{1,0},10},{{-1,0},10},.1f);
    assert(r.a.owns&&r.b.owns);
    auto x=g.a.face,y=g.b.face;
    g.a.face={0,-1,0};g.b.face={0,1,0}; // camera and AI face the opponent this tick
    s.tick(g,{{0,-1},10},{{0,1},10},.01f);
    assert(dot(g.a.face,x)>.999f&&dot(g.b.face,y)>.999f);
    g.a.mounted=false;g.parkedHorse=true;g.parked={0,0};g.horseYaw=0;
    g.a.p={0,-4};g.b.p={7,0};g.b.speed=0;g.b.face={-1,0,0};
    bool blocked=false;s.reset();
    g.a.mounted=true;s.bind(g);g.a.mounted=false;
    for(int i=0;i<120;i++){
        r=s.tick(g,{},{{-1,0},12},1.f/60);
        if(r.b.stop==Stop::Horse)blocked=true;
    }
    assert(blocked&&g.b.p.x>=2*Mounted::nose-.001f&&g.b.speed==0);
}
void randomized(){
    Dice rng;
    for(int i=0;i<1500;i++){
        Pair state;
        auto g=race();
        const V line=dir(rng.roll()*Tau);
        g.a.p={};g.b.p=line*(1.15f+2.58f*rng.roll());
        g.a.face=dir(Tau*rng.roll());g.b.face=dir(Tau*rng.roll());
        g.a.speed=g.b.speed=Game::Gallop;g.a.stride=g.a.face;g.b.stride=g.b.face;
        if(!state.bind(g))continue;
        const auto x=g.a.p,y=g.b.p;
        auto step=state.tick(g,{line,Game::Gallop},{line*(-1),Game::Gallop},.1f);
        assert(step.a.owns&&step.b.owns&&Pair::gap(g.a,g.b)>-.0001f);
        assert((g.a.p-x).len()<1.63f&&(g.b.p-y).len()<1.63f);
        if(step.hit)assert(step.seconds>=0&&step.seconds<=.1f&&fabsf(step.normal.len()-1)<.001f);
    }
}
void limits(){
    auto g=race();Pair s;
    auto before=g.a.p;
    assert(!s.tick(g,{}, {},0).a.owns);
    assert(!s.tick(g,{}, {},.4f).a.owns);
    float nan=std::numeric_limits<float>::quiet_NaN();
    assert(!s.tick(g,{{nan,0},8},{},.01f).a.owns);
    assert((before-g.a.p).len()==0);
    auto r=s.tick(g,{{1,0},8},{},.1f);
    assert(r.a.owns&&r.a.distance>0);
    g.a.mounted=false;
    assert(!s.tick(g,{{1,0},8},{},.1f).a.owns);
    assert(g.b.mounted);
    g.a.mounted=true;g.a.speed=0;
    assert(s.tick(g,{}, {},.01f).a.owns&&!g.a.speed);
}
}
int main(){
    pairing();limits();weather();cameraAndParking();randomized();
    Mesh arena;V posts[Game::PoleCount]{};battlefield(arena,posts);
    for(int hz:{30,60,120}){
        const float time=straight(hz,posts);
        auto dry=course(hz,0),wet=course(hz,.85f),ice=course(hz,0,.9f);
        assert(dry.end>wet.end&&wet.end>ice.end);
        assert(dry.stop<2.1f&&wet.stop>dry.stop*1.35f&&ice.stop>wet.stop);
        assert(dry.turn>wet.turn&&wet.turn>ice.turn);
        for(float angle:{0.f,.57f,1.62f,3.09f})meet(hz,angle);
        walls(hz,posts);tactics(hz);
        std::printf("C06 %d Hz dry 240m %.3fs, stop dry/wet/ice %.3f/%.3f/%.3fm, half-second turn %.3f/%.3f/%.3frad\n",
            hz,time,dry.stop,wet.stop,ice.stop,dry.turn,wet.turn,ice.turn);
    }
}
