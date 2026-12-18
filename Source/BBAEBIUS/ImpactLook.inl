// Visual weights only. Scale and scatter do not feed hit rules, HP or AI.
struct ImpactLook {
    int zone=Chest,drops=0;
    float depth=0,scale=0,scatter=0;
    bool separated=false;
};
inline ImpactLook impactLook(int move,int zone,float depth,bool separated,float accumulated){
    ImpactLook look;
    look.depth=cap(depth);
    look.zone=zone;
    look.separated=separated;
    if(zone<Chest || zone>Head || !(depth>0) || (move!=Slash&&move!=Thrust))return look;
    constexpr float weight[]={.86f,.71f,.78f,1.f};
    const float prior=cap(accumulated-depth);
    const float visible=cap(weight[zone]*look.depth*(move==Slash?1.f:.53f)+.12f*prior);
    look.drops=separated?27:1+int(visible*21+.5f);
    look.scale=separated?.88f:.28f+.43f*visible;
    look.scatter=separated?.99f:.29f+.49f*visible;
    return look;
}

// One visual record per fighter. The renderer supplies the approved abdominal
// attachment's bone and footprint. With no asset there is no mesh request.
struct ImpactDetail {
    unsigned bout=0, lastHit=0, lastLanding=0;
    int bone=-1;
    V localPoint{}, localNormal{};
    float radius=0, cooldown=0;
    double life=0;

    void reset(unsigned newBout){
        *this={};
        bout=newBout;
    }

    bool attach(unsigned round,unsigned serial,const ImpactLook& look,
                const Contact& local,int approvedBone,float footprint){
        if(round!=bout || serial<=lastHit)return false;
        lastHit=serial;
        if(approvedBone<0 || local.bone!=approvedBone || !(footprint>0 && footprint<=.12f) ||
           !local.valid() || local.shield || local.zone!=Chest || look.zone!=Chest ||
           look.separated || !look.drops || !(look.depth>=.8f) ||
           !(local.point.len()<2) || !(fabsf(local.normal.len()-1)<.01f))return false;
        bone=approvedBone;
        localPoint=local.point;
        localNormal=local.normal.unit();
        radius=footprint;
        life=4;
        return true;
    }

    // Recheck the skinned surface in bone space every visible frame.
    bool visible(const Contact& skin,float jointClearance)const{
        return life>0 && skin.valid() && !skin.shield && skin.zone==Chest &&
               skin.bone==bone && jointClearance>=radius+.002f &&
               (skin.point-localPoint).len()<=.002f &&
               fabsf(skin.normal.len()-1)<.01f && dot(skin.normal,localNormal)>.90f;
    }

    void step(float dt){
        if(!(dt>0))return;
        life=life<=dt ? 0 : life-dt;
        cooldown=fmaxf(0,cooldown-dt);
    }

    // Feed CP01 FRollingStones::Spray once on actual ground contact. The
    // existing solver owns gravity, culling and drawing, including off camera.
    template<class Ground,class Grain,int Size>
    int land(unsigned round,unsigned serial,V point,V velocity,const Ground& floor,
             Grain (&spray)[Size],int& cursor){
        if(round!=bout || serial<=lastLanding)return 0;
        lastLanding=serial;
        if(cooldown>0 || cursor<0 || cursor>=Size || !(point.len()<1000) ||
           !(velocity.len()<1000) || floor.onDeck(point))return 0;
        V normal{};
        const float height=floor.support(point,normal,.008f);
        const float closing=-dot(velocity,normal);
        if(!(fabsf(point.z-height)<=.012f && closing>.35f))return 0;

        const float water=cap(floor.water);
        const float force=cap(closing/5);
        const int requested=2+int(6*force*(1-.5f*water));
        const int count=requested<Size ? requested : Size;
        const V slide=velocity+normal*closing;
        const V tangent=slide*(.14f/fmaxf(1,slide.len()*.25f));
        Dice scatter{serial ^ (round*1664525u)};
        point.z=height+.003f;
        for(int i=0;i<count;++i){
            const V side=dir(Tau*scatter.roll());
            const V spread=side-normal*dot(side,normal);
            const V lift=normal*((.4f+.7f*scatter.roll())*(1-.4f*water));
            const V speed=tangent+spread*(.12f+.48f*force)+lift;
            spray[cursor]={point,speed,.25f};
            cursor=(cursor+1)%Size;
        }
        cooldown=.12f;
        return count;
    }
};
