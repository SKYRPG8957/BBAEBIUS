#pragma once
// Include inside Sand after Contact.h, before Fighter. Unit axes and metres.
// The item state travels with the fighter, including when a team lane swaps.
struct GearStress {
    enum class Weapon { Sword, Mace, Pole, Net, Other };
    enum class Material { Wood, Metal, Bare };
    struct Frame {
        V origin{},x{1,0,0},y{0,1,0},z{0,0,1};
        V vector(V v)const{return {dot(v,x),dot(v,y),dot(v,z)};}
        V point(V p)const{return vector(p-origin);}
        bool valid()const{
            return fabsf(dot(x,x)-1)<.002f&&fabsf(dot(y,y)-1)<.002f&&
                fabsf(dot(z,z)-1)<.002f&&fabsf(dot(x,y))<.002f&&
                fabsf(dot(y,z))<.002f&&fabsf(dot(z,x))<.002f&&dot(cross(x,y),z)>.998f;
        }
    };
    // For a game-side sample, supply all vectors in the shield's local frame
    // (+Z outward, +X up). Do not substitute a requested zone for a contact.
    struct Input {
        unsigned bout=0,owner=0,victim=0,swing=0,weaponId=0,shieldId=0;
        Contact touch{};
        V hand{},tip{},cutAxis{};
        Weapon weapon=Weapon::Sword;
        School kit=School::Open;
        Material material=Material::Wood;
        bool parry=false;
    };
    struct Result {
        Contact local{};
        bool accepted=false,shieldBroke=false,weaponBroke=false;
        float energy=0,lever=0,sideLoad=0,rim=0;
        float dent=0,crack=0,ring=0,scrape=0,recoil=0;
    };

    unsigned bout=0,owner=0,weaponId=0,shieldId=0;
    float weaponWear=0,shieldWear=0;
    bool weaponBroken=false,shieldBroken=false;

    void equip(unsigned round,unsigned actor,unsigned primary,unsigned shield){
        if(round!=bout||actor!=owner)*this={};
        if(weaponId!=primary){weaponWear=0;weaponBroken=false;}
        if(shieldId!=shield){board={};shieldWear=0;shieldBroken=false;}
        bout=round;owner=actor;weaponId=primary;shieldId=shield;
    }

    static Weapon weaponFor(School kit,bool mace){
        if(kit==School::Slinger)return Weapon::Other;
        if(kit==School::Hoplomachus||kit==School::Retiarius)return Weapon::Pole;
        return kit==School::Open&&mace?Weapon::Mace:Weapon::Sword;
    }

    // StrikePath::Hit is declared after Duel.h. Accept C09a's confirmed guard
    // contact without importing the render rig or creating an include cycle.
    // Use the weapon's local Y for cutAxis, not the hand-to-tip long axis.
    template<class Hit>
    static Input measured(const Hit& h,const Frame& shield,V hand,V tip,V cutAxis,
                          Weapon weapon,School kit,unsigned primary,unsigned secondary,
                          Material material=Material::Wood){
        using Kind=decltype(h.kind);
        if(!shield.valid()||!h.touch.valid()||!h.touch.shield||
           (h.kind!=Kind::Guard&&h.kind!=Kind::Parry))return {};
        Input i;
        i.bout=h.bout;i.owner=h.owner;i.victim=h.victim;i.swing=h.swing;
        i.weaponId=primary;i.shieldId=secondary;
        i.touch=h.touch;
        i.touch.point=shield.point(h.touch.point);
        i.touch.normal=shield.vector(h.touch.normal);
        i.touch.relative=shield.vector(h.touch.relative);
        i.hand=shield.point(hand);i.tip=shield.point(tip);i.cutAxis=shield.vector(cutAxis);
        i.weapon=weapon;i.kit=kit;i.material=material;i.parry=h.kind==Kind::Parry;
        return i;
    }

    // The host's posture simulation has no shield-local sweep. Charge and
    // facing load one guard sector, never inventing a measured point, speed
    // or bending force. Shared joints also feel strikes in other sectors.
    bool stanceBlock(GearStress& guard,unsigned serial,Weapon weapon,int sector,
                     float charge,float strength,float square){
        if(&guard==this||!bout||bout!=guard.bout||!owner||!guard.owner||owner==guard.owner||
           !serial||!weaponId||!guard.shieldId||weaponBroken||guard.shieldBroken||
           (weapon!=Weapon::Mace&&weapon!=Weapon::Sword&&weapon!=Weapon::Pole)||
           sector<0||sector>=6||!(charge>=.2f&&strength>0&&square>=.45f)||
           !firstContact(serial,guard.owner))return false;
        const float weight=weapon==Weapon::Mace?.43f:weapon==Weapon::Pole?.20f:.17f;
        const float dose=cap(weight*(.25f+.75f*cap(charge*1.2f))*cap(strength,0,1.3f)*cap(square),0,.38f);
        auto& guardBoard=guard.board;
        const float local=guardBoard.fatigue(guardBoard.sectors[sector],dose);
        guard.shieldWear=fmaxf(guard.shieldWear,cap(local+guardBoard.joints));
        if(guard.shieldWear>=1.f)guard.shieldBroken=true;
        return true;
    }

    // Call once for the actual block before dispatching the next swing. The
    // threshold-crossing impact is still guarded. No frame clock, RNG or HP.
    Result strike(GearStress& guard,const Input& i){
        const Contact& h=i.touch;
        if(&guard==this||owner==guard.owner||bout!=i.bout||guard.bout!=bout||
           i.owner!=owner||i.victim!=guard.owner||!weaponId||!guard.shieldId||
           i.weaponId!=weaponId||i.shieldId!=guard.shieldId||
           weaponBroken||guard.shieldBroken||!usesShield(i.kit)||
           (i.weapon!=Weapon::Sword&&i.weapon!=Weapon::Mace&&i.weapon!=Weapon::Pole)||
           (i.material!=Material::Wood&&i.material!=Material::Metal)||
           !h.valid()||!h.shield||!(h.blade>=0&&h.blade<=1)||
           !finite(h.point)||!finite(h.normal)||!finite(h.relative)||
           !finite(i.hand)||!finite(i.tip)||!finite(i.cutAxis))return {};
        const V shaft=i.tip-i.hand;
        const float length=shaft.len();
        if(!(length>.05f&&length<3.f&&h.normal.len()>.001f))return {};
        const V n=h.normal.unit();
        const float speed=h.relative.len(),closing=-dot(h.relative,n);
        const float edge=extent(i.kit,h.point);
        if(!(speed>.0001f&&closing>0&&edge<=1.18f&&fabsf(h.point.z)<.36f)||
           (h.point-i.hand).len()>length+.20f||!firstContact(i.swing,i.victim))return {};

        Result r;
        r.accepted=true;r.local=h;r.local.normal=n;
        r.local.closing=closing;r.local.velocity=speed;
        r.rim=cap((edge-.79f)/.14f);
        const float metal=i.material==Material::Metal?1.f:r.rim;
        const bool mace=i.weapon==Weapon::Mace;
        const float mass=mace?1.9f:i.weapon==Weapon::Sword?.95f:.78f;
        const float direct=cap(closing/speed);
        // Normal kinetic energy is a scale for game tuning. A successful
        // parry redirects most of the load before structural damage.
        r.energy=.5f*mass*sq(fminf(24.f,closing))*(i.parry?.18f:1.f);
        const float load=cap((r.energy-3.f)/79.f)*cap((direct-.16f)/.48f)*(i.parry?.35f:1.f);
        const float scrape=(h.relative+n*closing).len();
        r.scrape=cap(scrape/9.f)*(1-.74f*load);
        r.ring=cap(closing/12.f)*(.16f+.84f*metal)*(i.parry?.6f:1.f);
        r.recoil=cap(.85f*load+.15f*r.ring);
        if(load<=0)return r;

        // The grip supports the centre. The wooden face and its outer
        // reinforcement have different local fatigue and visible response.
        const float support=.42f+.58f*cap(edge);
        const bool heavy=!i.parry&&load>=.28f;
        float boardLoad=load;
        if(mace&&heavy){
            // Blend toward 1-(1-load)^3 for square blows. This raises board
            // fatigue at gameplay speeds without raising the single-hit cap
            // or feeding the amplification back into weapon fatigue.
            const float focus=cap((direct-.65f)/.30f)*cap((load-.28f)/.20f);
            boardLoad+=focus*load*(1.f-load)*(2.f-load);
        }
        const float dose=boardLoad*support*(1-.37f*metal)*(mace?.41f:.235f);
        // A broad, square mace impact can reopen adjacent cracks even if
        // the moving rim shifts by a few centimetres between swings.
        const float spread=mace&&heavy?.064f+.052f*cap((direct-.75f)/.20f):.064f;
        const float local=guard.board.deposit(h.point,dose,spread);
        const float wear=local+guard.board.joints;
        guard.shieldWear=fmaxf(guard.shieldWear,fminf(wear,heavy?1.f:.99f));
        r.dent=cap(load*support*(.52f+.26f*metal+.22f*local));
        r.crack=(1-metal)*cap((local-.38f)/.52f);
        if(heavy&&wear>=1.f)guard.shieldBroken=r.shieldBroke=true;

        // An unknown cutting plane is not evidence of a flat-side impact.
        // The flat normal has to oppose both motion and reaction. A straight
        // thrust, an aligned edge and a blow close to the hilt are different.
        const V axis=shaft.unit(),flat=cross(axis,i.cutAxis.unit());
        r.lever=cap(dot(h.point-i.hand,axis),0,length);
        if(i.weapon==Weapon::Sword&&heavy&&r.rim>.4f&&flat.len()>.3f){
            const V side=flat.unit();
            const float bent=cap((fabsf(dot(n,side))-.35f)/.58f);
            const float flatHit=cap((fabsf(dot(h.relative.unit(),side))-.45f)/.5f);
            const float reach=cap((r.lever-.24f)/.73f);
            r.sideLoad=r.rim*bent*flatHit*sq(reach)*cap((r.energy-24.f)/65.f);
            weaponWear=cap(weaponWear+.56f*sq(r.sideLoad)*(1+.42f*weaponWear));
            if(weaponWear>=1.f)weaponBroken=r.weaponBroke=true;
        }else if(heavy&&metal>.42f&&(mace||i.weapon==Weapon::Pole)){
            // A haft has no cutting plane. Only the transverse reaction at a
            // hard fitting and a matching transverse swing load the socket.
            // Axial thrusts and ordinary blows to the boards do not bend it.
            const float reaction=cross(axis,n).len();
            const float motion=cross(axis,h.relative.unit()).len();
            const float bend=cap((reaction-.50f)/.44f)*cap((motion-.50f)/.44f);
            const float leverage=mace?cap((r.lever-.53f)/.29f):cap((r.lever-1.08f)/.53f);
            const float severe=mace?cap((r.energy-83.f)/68.f):cap((r.energy-36.f)/50.f);
            r.sideLoad=cap((metal-.42f)/.54f)*bend*leverage*severe;
            const float fatigue=(mace?.26f:.31f)*sq(r.sideLoad)*(1+.5f*weaponWear);
            weaponWear=cap(weaponWear+fatigue);
            if(weaponWear>=1.f)weaponBroken=r.weaponBroke=true;
        }
        return r;
    }

private:
    friend struct RunFields;
    static bool finite(V v){return dot(v,v)<1.e12f;}
    static float extent(School kit,V p){
        if(kit==School::Murmillo)return fmaxf(fabsf(p.x)/.56f,fabsf(p.y)/.33f);
        if(kit==School::Secutor)return fmaxf(fabsf(p.x)/.49f,fabsf(p.y)/.295f);
        return sqrtf(sq(p.x)+sq(p.y))/(kit==School::Open?.35f:.252f);
    }
    // StrikePath permits one hit per victim, including multi-target swings.
    unsigned lastSwing=0,targets[16]{};
    int count=0;
    bool firstContact(unsigned swing,unsigned victim){
        if(swing<lastSwing)return false;
        if(swing>lastSwing){count=0;lastSwing=swing;}
        for(int n=0;n<count;++n)if(targets[n]==victim)return false;
        if(count==16)return false;
        targets[count++]=victim;return true;
    }
    struct Board {
        struct Spot {float x=0,y=0,wear=0;};
        Spot sites[16]{};
        float joints=0,sectors[6]{};
        float fatigue(float& local,float dose){
            local=cap(local+dose*(1+.40f*local));
            joints=cap(joints+.19f*dose);
            return local;
        }
        float deposit(V p,float dose,float spread){
            // Keep a bounded set of local marks. A dispersed barrage can
            // still fatigue the common joints if a weak mark is displaced.
            Spot* spot=nullptr;
            Spot* weakest=&sites[0];
            float nearest=sq(spread);
            for(auto& s:sites){
                const float d=sq(p.x-s.x)+sq(p.y-s.y);
                if(s.wear>0&&d<nearest){spot=&s;nearest=d;}
                if(s.wear<weakest->wear)weakest=&s;
            }
            if(!spot){spot=weakest;*spot={p.x,p.y,0};}
            return fatigue(spot->wear,dose);
        }
    } board;
};
