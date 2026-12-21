// Authoritative floor residue. All sizes and drying times are gameplay
// parameters. Do not infer damage, bleed or a new wound from a particle.
struct BloodGround {
    static constexpr int Capacity=32,Seats=20;
    static constexpr float MaxRadius=.47f;
    struct Patch {
        V center{},axis{};
        float area=0,water=0,age=0;
        unsigned grain=0;
        float radius()const{
            return sqrtf(area)*(.24f+.76f*cap(age*1.51f));
        }
        bool slippery()const{return water>.19f&&radius()>.125f;}
    } stains[Capacity]{};
    struct Track {
        unsigned seen=0;
        float seep=0,tail=0,inside=0,rest=0,skid=0;
        V along{};
    } feet[Seats]{};
    struct Falling {
        V center{},axis{};
        float area=0,delay=0;
    } runoff[Seats]{};
    unsigned bout=0,count=0,entries=0,slips=0;
    Dice die{197401u};
    void reset(unsigned id){
        *this=BloodGround{};
        bout=id;die.seed^=id*0x9e3779b9u;
    }
    void add(V p,V v,float area){
        if(!(area>0&&area<1&&p.len()<500.f&&v.len()<256.f))return;
        int vacancy=-1,cheapest=0,near=-1;
        float low=100,best=10;
        for(int i=0;i<Capacity;++i){
            const auto& s=stains[i];
            if(s.area<=0){vacancy=i;continue;}
            const auto d=p-s.center;
            const float q=dot(d,d);
            if(q<best&&q<sq(.136f+.55f*sqrtf(s.area))){
                near=i;best=q;
            }
            // Keep large, recent pools ahead of isolated old pinpricks.
            const float cost=(.015f+s.area)*(.68f+s.water)/(1+.035f*s.age);
            if(cost<low){low=cost;cheapest=i;}
        }
        v.z=0;
        const V axis=v.len()<.001f?V{1,0,0}:v.unit();
        if(near>=0){
            auto& s=stains[near];
            s.center=mix(s.center,p,fminf(.35f,area/(area+s.area)));
            s.area=fminf(sq(MaxRadius),s.area+area);
            s.water=cap(s.water+area*7.5f);
        }else{
            const int i=vacancy>=0?vacancy:cheapest;
            if(vacancy<0&&area<.01f&&stains[i].area>.032f&&stains[i].water>.22f)return;
            stains[i]={p,axis,fminf(sq(MaxRadius),area),1.f,0,(++count)*0x9e3779b9u^bout};
        }
    }
    void advance(float dt,float rain){
        if(!(dt>0&&dt<=.11f))return;
        const float rinse=cap(rain);
        for(auto& s:stains)if(s.area>0){
            s.age=fminf(600.f,s.age+dt);
            // The wet film recedes first. A dark soaked print stays for
            // the rest of a dry bout. Rain washes out even a dry stain.
            s.water=fmaxf(0,s.water-dt*(.019f+.020f*rinse));
            if(rinse>0){
                s.area*=expf(-dt*.113f*rinse);
                if(s.area<.000085f)s={};
            }
        }
        for(auto& r:runoff)if(r.area>0){
            r.delay-=dt;
            if(r.delay<=0){add(r.center,r.axis,r.area);r={};}
        }
        for(auto& s:feet){
            s.rest=fmaxf(0,s.rest-dt);
            s.skid=fmaxf(0,s.skid-dt);
            s.inside=fmaxf(0,s.inside-dt);
        }
    }
    void collect(int id,const Fighter& f,float floor,float dt){
        if(id<0||id>=Seats||!(f.p.len()<500)||!(dt>0&&dt<=.11f))return;
        auto& s=feet[id];
        if(f.touchSerial-s.seen>Fighter::TouchCount)s.seen=f.touchSerial-Fighter::TouchCount;
        while(s.seen!=f.touchSerial){
            const auto& h=f.touch(++s.seen);
            if(!h.serial||h.serial!=s.seen||h.guarded||h.straw||h.parried||h.measured.shield||
               !(h.depth>.018f&&h.depth<=1)||(!h.detached&&h.action!=Slash&&h.action!=Thrust))continue;
            if(f.p.z<floor-.18f)continue;
            const float side=h.right?1.f:-1.f;
            const bool measured=h.measured.valid()&&(h.measured.point-f.p).len()<3.3f;
            const V at=measured?h.measured.point:f.p+f.face*.105f+
                f.face.right()*(side*(h.zone==Arm?.35f:h.zone==Leg?.15f:0.f))+
                Up*(h.zone==Head?1.70f:h.zone==Leg?.59f:1.24f);
            const auto direction=measured?h.measured.normal:f.face;
            const V spill=V{direction.x,direction.y,0}.unit();
            const float flight=sqrtf(2.f*cap(at.z-floor,0,4)/9.81f);
            const float load=h.detached?1.f:h.depth*(1.f-.39f*cap(h.protection));
            V p=at+spill*(flight*(.20f+load*.31f))+f.stride*(cap(f.speed,0,4)*.12f*flight);
            p.z=floor;
            // The first heavy drops fall below the opening. A second hit
            // before they arrive adds volume but cannot postpone landing.
            auto& r=runoff[id];
            const float amount=sq(.046f+.14f*load+(h.detached?.072f:0));
            if(!r.area)r={p,spill,amount,flight};
            else if((r.center-p).len()<.36f)r.area=fminf(sq(MaxRadius),r.area+amount);
            else {add(r.center,r.axis,r.area);r={p,spill,amount,flight};}
            s.tail=fmaxf(s.tail,h.detached?3.25f:h.finalBlow?2.36f:load*1.1f);
            if(s.seep<=0)s.seep=flight;
        }
        s.tail=fmaxf(0,s.tail-dt);
        if(f.p.z<floor-.18f||(!s.tail&&(!f.hp||!f.bleed))){s.seep=0;return;}
        s.seep-=dt;
        if(s.seep>0)return;
        s.seep+=.235f;
        const auto& latest=f.touch(f.touchSerial);
        const int zone=latest.serial&&latest.depth>0?latest.zone:f.bleedingZone;
        const float opposite=(latest.serial?latest.right:f.bleedRight)?1.f:-1.f;
        const float lateral=zone==Arm?.255f:zone==Leg?.12f:0.f;
        const V side=f.face.right()*(opposite*lateral);
        V p=f.p+side+f.face*(f.hp>0?.105f:-.18f);
        p.z=floor;
        const float depth=cap(f.bleed*.33f+.19f*s.tail);
        add(p,f.speed>1?f.stride:f.face,sq(.033f+.050f*depth));
    }
    // One roll per entry, never per frame or per overlapping stain. A
    // short uncontrolled step carries the existing momentum without damage.
    bool skate(int id,Fighter& f,V& wish){
        if(id<0||id>=Seats||!count)return false;
        auto& s=feet[id];
        if(!f.hp||f.mounted||f.dodge||f.stun||f.knock||f.root||f.legLost||f.prone()||
           f.broken||f.posture.airborne()||f.sliding()||f.trauma.falling()){s.skid=0;return false;}
        if(s.skid>0){
            wish=mix(wish,s.along,cap(s.skid/.16f));
            return false;
        }
        if(s.rest>0)return false;
        float wet=0;
        for(const auto& p:stains)if(p.area>0&&p.slippery()){
            const V d=p.center-f.p;
            if(fabsf(d.z)<.115f&&d.x*d.x+d.y*d.y<sq(.92f*p.radius()))wet=fmaxf(wet,p.water);
        }
        if(!wet)return false;
        const bool entering=s.inside==0;
        s.inside=.24f;
        if(!entering||f.swing||f.held||f.block||f.speed<2.85f||f.stride.len()<.5f)return false;
        ++entries;
        const float turn=cap(1.f-dot(f.stride,wish.unit()));
        const float speed=cap((f.speed-2.85f)/2.1f);
        if(die.roll()>=wet*(.016f+.018f*speed+.016f*turn))return false;
        ++slips;
        s.rest=7.5f;s.skid=.21f;
        s.along=f.stride.unit()*cap(f.speed*.86f,2.f,4.2f);
        wish=s.along;
        f.cool=fmaxf(f.cool,.21f);
        f.breath=fmaxf(0,f.breath-3.f);
        f.recoil=fmaxf(f.recoil,.138f);
        return true;
    }
};
