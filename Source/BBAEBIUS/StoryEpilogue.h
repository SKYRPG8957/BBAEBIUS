#pragma once
#include "ParadeDoor.h"
#include "Dubbing.h"
#include <cstdint>

namespace Sand {
// One instance per run. The original fight stays frozen under the insert.
// Coordinates are local metres except the death shot, which uses the arena.
struct StoryEpilogue {
    enum Shot {Fall,Summit,Drift,Pot,Supper,Plea,Release};
    struct Camera {V eye,aim;float lens;};
    struct Voice {const int16_t* mono=nullptr;int frames=0;};
    static constexpr int Rate=48000;
    static constexpr double Breath=.60,Whisper=13.15,Belch=17.45,End=21.5;
    unsigned bout=0;
    double time=0;
    bool live=false,won=false,held=false,voiceStart=false,returned=false;
    bool active()const{return live;}
    bool begin(const Game& g,bool pressed){
        if(live||g.series!=Series::Story||g.endless||g.wait<.85f||bout==g.boutId||
           !(g.phase==Defeat||(g.phase==Champion&&storyFinale(g.level))))return false;
        *this=StoryEpilogue{};
        bout=g.boutId;won=g.phase==Champion;held=pressed;live=true;
        return true;
    }
    double lineAt()const{return won?Whisper:Breath;}
    double lineEnd()const{return won?17.06:7.15;}
    double duration()const{return won?End:7.85;}
    void advance(const Game& g,float dt,bool skip,bool paused){
        voiceStart=false;
        const bool tap=skip&&!held;
        held=skip;
        if(!live||paused)return;
        if(tap||g.boutId!=bout||g.phase!=(won?Champion:Defeat)){live=false;return;}
        if(!(dt>0)||!std::isfinite(dt))return;
        double previous=time;
        time=fmin(duration(),time+dt);
        live=time<duration();
        voiceStart=live&&previous<lineAt()&&time>=lineAt();
    }
    // Only a fresh press on the results screen may enter the existing path.
    bool continueRun(Game& g,bool enter){
        const bool tap=enter&&!held;held=enter;
        if(!tap||live||!won||returned||bout!=g.boutId||g.phase!=Champion||
           g.series!=Series::Story||!storyFinale(g.level)||g.wait<.85f)return false;
        g.prev&=~ContinueRun;g.tick(1.f/120,ContinueRun);
        returned=g.series==Series::Infinite&&g.phase==Reward;
        return returned;
    }
    Shot shot()const{
        return !won?Fall:time<3.35?Summit:time<7.45?Drift:time<9.65?Pot:
            time<12.40?Supper:time<Belch?Plea:Release;
    }
    const wchar_t* subtitle()const{
        if(!live||time<lineAt()||time>=lineEnd())return nullptr;
        return won?L"배비우스야… 제발 나 좀 구해다오.":
            L"배비우스야, 여기서 쓰러지면 안 된단다. 더 높은 곳을 바라보렴.";
    }
    static float ease(float t){t=cap(t);return t*t*(3-2*t);}
    float phase(float start,float span)const{return ease((float(time)-start)/span);}
    float fade()const{
        if(!live)return 0;
        return 1-phase(0,.42f)+phase(float(duration())-.60f,.60f);
    }
    static constexpr V X{1,0,0},Y{0,1,0},Top{-6.9f,0,5.f},Bowl{0,0,.54f};
    static V flight(float u){
        u=cap(u);
        const V start=Top+V{.64f,-.12f,1.344f};
        return mix(start,Bowl,u)+V{.9f*sinf(Tau*.5f*u),.40f*sinf(Tau*u),1.24f*sinf(Tau*.5f*u)};
    }
    // Use the same side of the line as the live KO camera. A delayed
    // collapse may have no useful last push: prefer the last fall, then
    // residual travel, then the backward direction of the performer.
    static V impact(const Fighter& f){
        for(V p:{f.push,f.trauma.impulse,f.trauma.arrival,f.face*(-1)}){
            p.z=0;
            const float d=p.len();
            if(d>.10f&&d<1.e3f)return p*(1/d);
        }
        return {1,0,0};
    }
    // Call once per presentation frame *after* the existing ragdoll
    // activation and weapon release. Velocities in m/s are additive and
    // local to the named Chaos body. Never move a dropped item or root.
    struct LastMotion {
        unsigned applied=0;
        template<class Apply>
        bool release(const Game& g,bool simulating,bool paused,Apply apply){
            const Fighter& f=g.a;
            const auto cause=f.trauma.ending;
            if(paused||!simulating||!g.boutId||applied==g.boutId||
               g.series!=Series::Story||g.endless||g.phase!=Defeat||f.hp>0||
               !(g.wait>=0&&g.wait<.25f)||
               !(cause==Condition::Immediate||cause==Condition::Delayed))return false;
            applied=g.boutId;
            const V line=impact(f),side=line.right();
            const float sign=f.lastSide==1?1.f:f.lastSide==0?-1.f:
                dot(line,f.face.right())>0?1.f:-1.f;
            const float gain=cap(f.trauma.kick,.36f,1.62f)*
                (cause==Condition::Delayed?.43f:1.f)*(f.grounded?.32f:1.f);
            const V right=f.face.right().len()>.5f?f.face.right().unit():side;
            // A trailing knee and folding elbow break the mirrored pose.
            // No second chest impulse, no animation after the bodies settle.
            for(int i:{-1,1}){
                const bool left=i<0,near=i*sign>0;
                if(!f.lostArm(!left)){
                    V drop=right*(i*(near?.085f:.15f))-Up*(near?.48f:.24f);
                    apply(left?"lowerarm_l":"lowerarm_r",
                          (drop-line*(near?.11f:.26f))*gain);
                }
                if(f.lostLeg(!left)||(f.ankle&&left!=f.rightFoot))continue;
                const V fold=line*(near?-.31f:.09f)+right*(i*(near?.21f:.09f));
                apply(left?"calf_l":"calf_r",(fold-Up*(near?.06f:.16f))*gain);
            }
            return true;
        }
    };
    // Optional real-socket refinement for the host's smoothed Chaos
    // focus. Points are absolute metres, including the released props
    // still close to the actor. Keep a lower band for the subtitle.
    Camera follow(const Game& g,V focus,const V* points,int count)const{
        const Camera base=camera(g);
        if(won||!live||g.boutId!=bout||g.phase!=Defeat||!points||count<=0||
           !((focus-g.a.p).len()<15))return base;
        const V forward=(base.aim-base.eye).unit(),side=forward.right().unit();
        const V vertical=cross(forward,side);
        const float h=tanf(base.lens*Tau/720);
        const float upper=.89f*h*9/16,lower=.67f*h*9/16;
        float distance=(base.eye-base.aim).len(),top=.085f,bottom=-.085f;
        for(int i=0;i<count;i++){
            const V r=points[i]-focus;
            if(!(r.len()<2.4f))continue;
            const float d=dot(r,forward),y=dot(r,vertical);
            const float xFit=(fabsf(dot(r,side))+.085f)/(.89f*h);
            distance=fmaxf(distance,xFit-d);
            top=fmaxf(top,y+.085f-upper*d);
            bottom=fminf(bottom,y-.085f+lower*d);
        }
        // Translate along camera-up before pulling back. This costs
        // less depth near a wall than widening around the sternum alone.
        distance=fmaxf(distance,(top-bottom)/(upper+lower));
        const float offset=cap(0,top-distance*upper,bottom+distance*lower);
        const V aim=focus+vertical*offset;
        return {aim-forward*distance,aim,base.lens};
    }
    Camera camera(const Game& g)const{
        switch(shot()){
        case Fall:{
            const float u=phase(0,7.70f),settle=phase(0,1.26f);
            const V line=impact(g.a);
            const V focus=g.a.p+Up*.32f+line*(.13f*(1-settle));
            const V offset=line.right()*(2.94f+.35f*settle-.76f*u)+
                line*(-.52f+.19f*settle+.58f*u)+Up*(.79f+.36f*settle+1.92f*u);
            return {focus+offset,focus,60.f-3.f*u};
        }
        case Summit:{
            float u=phase(0,3.35f);
            return {Top+V{1.73f-.80f*u,-3.71f+1.23f*u,1.89f-.34f*u},Top+V{.20f+.16f*u,0,1.04f+.32f*u},56-6*u};
        }
        case Drift:{
            float u=phase(3.35f,4.1f);
            V focus=flight((float(time)-2.65f)/5.63f);
            return {focus+V{.36f-1.24f*u,-2.15f+u,.68f+.61f*u},focus,58-11*u};
        }
        case Pot:{
            const float u=phase(7.45f,2.20f);
            // Land over the near edge, then trade height for a clear
            // sightline along the spoon and back toward the diner.
            return {{-.72f+.15f*u,-.95f-.19f*u,1.43f-.33f*u},
                    Bowl+V{.12f*u,-.031f*u,.062f+.043f*u},51+3*u};
        }
        case Supper:return {{-.86f,-1.70f,1.04f},{.45f,0,.75f},56};
        case Plea:return {{-.45f,-1.48f,.97f},{.60f,0,.64f},45};
        case Release:{
            float u=phase(17.6f,3.55f);
            return {{-1.17f,-2.24f-1.85f*u,.82f+1.62f*u},{.58f,0,.96f+1.99f*u},53+8*u};
        }
        }
        return {};
    }

    // 48 kHz stereo, indexed by absolute audio frame. No replay on render
    // boundaries. The host supplies an approved, resident mono take, if any.
    void render(int16_t* out,int frames,int first,Voice voice,bool mute,bool paused)const{
        // 17.06 * 48000 can round down to 818879.999... on binary64.
        const int start=int(lineAt()*Rate+.5),stop=int(lineEnd()*Rate+.5);
        for(int i=0;i<frames;i++){
            int sample=first+i;
            float t=float(sample)/Rate,value=0,pan=0;
            if(live&&!mute&&!paused&&sample>=0&&t<duration()){
                unsigned seed=unsigned(sample)*747796405u+2891336453u;
                seed=((seed>>((seed>>28)+4))^seed)*277803737u;
                float air=float(seed>>16)/32768.f-1;
                if(sample>=start&&sample<stop){
                    int j=sample-start;
                    if(voice.mono&&j<voice.frames){
                        const float edge=cap(fminf(float(j),float((stop-start<voice.frames?stop-start:voice.frames)-j))/240);
                        value=voice.mono[j]*(1.f/32768.f)*edge*(won?.75f:.86f);
                        if(won)value*=.94f+.06f*sinf(Tau*29*t);
                        value=Dubbing::level(value*32768.f)/32768.f;
                    }
                }else if(!won&&t<Breath){
                    value=.085f*sinf(Tau*64*t)*sinf(Tau*.5f*t/float(Breath));
                }else if(won&&t<9.65f){
                    float wind=.5f+.5f*sinf(2.79f*t+1.5f*sinf(1.9f*t));
                    value=(.018f*air+.038f*sinf(Tau*114*t+3*wind))*wind;
                    pan=.49f*sinf(.74f*t);
                    value*=1-ease((t-9.50f)/.15f);
                    if(t>7.55f){
                        float d=t-7.55f;
                        value+=.16f*expf(-5*d)*sinf(Tau*(305*d+142*d*d));
                    }
                }else if(won&&t>=9.65f&&t<12.3f){
                    float d=t-9.65f;
                    value=.105f*expf(-6*d)*(sinf(Tau*830*d)+.45f*sinf(Tau*1291*d));
                    if(d>1.16f&&d<1.70f)value+=.084f*sinf(Tau*(d-1.16f)/1.08f)*sinf(Tau*(182*d-27*d*d));
                }else if(won&&t>=Belch){
                    float d=t-float(Belch);
                    if(d<.72f){
                        float a=Tau*(118*d-42*d*d)+.55f*sinf(39*d);
                        value=.18f*sinf(Tau*.5f*d/.72f)*(sinf(a)+.53f*sinf(2*a)+.34f*sinf(3*a)+.17f*air);
                    }
                    for(int j=0;j<3;j++){
                        float u=d-.54f-.18f*j;
                        if(u>0)value+=.12f*expf(-1.55f*u)*sinf(Tau*(j==0?392:j==1?588:784)*u);
                    }
                }
                value*=cap(t*20)*cap(float(duration()-t)*3);
            }
            out[2*i]=int16_t(32000*cap(value*(1-pan),-1,1));
            out[2*i+1]=int16_t(32000*cap(value*(1+pan),-1,1));
        }
    }

    // Faceted cutaway set, kept separate from the moving cast. Arch bays
    // face the street, the summit sits above the lip on the western side.
    static void oval(Mesh& m,V p,V r,Tint dye,int n=12){
        auto point=[&](int i,int j){
            float a=Tau*i/n,b=Tau*(j/12.f-.25f);
            return p+V{r.x*cosf(a)*cosf(b),r.y*sinf(a)*cosf(b),r.z*sinf(b)};
        };
        for(int i=0;i<n;i++)for(int j=0;j<6;j++){
            V a=point(i,j),b=point(i+1,j),c=point(i+1,j+1),d=point(i,j+1);
            if(j>0)Gatework::tri(m,a,b,c,dye);
            if(j<5)Gatework::tri(m,a,c,d,dye);
        }
    }
    static void buildSet(Mesh& m){
        m.size=0;
        Dice noise{};
        m.box({0,0,-.14f},X*60,Y*60,Up*.125f,0x60433a);
        for(int i=-11;i<15;i++)for(int j=-5;j<12;j++)
            m.box({.98f*i+.24f*(j&1),.65f*j,-.04f},X*.485f,Y*.32f,Up*.04f,
                shade(0xad7960,.71f+noise.roll()*.28f));
        for(int i=0;i<5;i++){
            V p=Top-Up*(5-i);
            Gatework::post(m,p,p+Up,2.33f-.22f*i,2.14f-.22f*i,shade(0x884e3c,.76f+.07f*i),12);
        }
        for(int j=0;j<3;j++)for(int i=-7;i<=6;i++){
            float x=i*2.65f,y=3.80f+.009f*x*x;
            V p={x,y,3.28f*j};
            Tint block=shade(0xd7b185,.83f+.16f*noise.roll());
            m.box(p+Up*1.65f+Y*.35f,X*1.36f,Y*.14f,Up*1.65f,0x372634);
            m.box(p+Up*2.42f,X*1.34f,Y*.12f,Up*.85f,block);
            for(int k=0;k<24;k++){
                auto arc=[&](int l,float r){
                    float a=Tau*.5f*l/24;
                    return p+V{cosf(a)*r,-.28f,1.57f+sinf(a)*r};
                };
                Gatework::tri(m,p+V{0,-.26f,1.57f},arc(k,.85f),arc(k+1,.85f),0x372634);
                Gatework::quad(m,arc(k,.85f),arc(k,1.07f),arc(k+1,1.07f),arc(k+1,.85f),
                    shade(block,k%2?.96f:1.055f));
            }
            for(float side:{-1.f,1.f}){
                m.box(p+X*(1.1f*side)+Up*.79f,X*.25f,Y*.29f,Up*.79f,block);
                m.box(p+X*(1.1f*side)+Up*1.55f,X*.29f,Y*.35f,Up*.075f,Stone);
            }
            m.box(p+Up*3.15f,X*1.36f,Y*.37f,Up*.125f,Stone);
            if(j==1&&i%2==0){
                V flag=p-Y*.49f+Up*2.98f;
                m.box(flag-Up*.87f,X*.39f,Y*.025f,Up*.86f,Wine);
                m.box(flag-Up*1.56f,X*.395f,Y*.029f,Up*.039f,Gold);
            }
        }
        for(int i=0;i<24;i++){
            V rock=Top+dir(i*Tau/24)*1.035f;
            oval(m,rock,{.14f,.21f,.045f+.075f*noise.roll()},shade(0xad7f64,.74f+.25f*noise.roll()),7);
        }
        // Three stones carry the cauldron. The food lies below the iron rim.
        for(int i=0;i<3;i++)oval(m,dir(Tau*i/3)*.185f+Up*.107f,{.12f,.12f,.11f},0x60555a);
        Gatework::post(m,Up*.18f,Up*.39f,.16f,.295f,0x3e3132,24);
        Gatework::post(m,Up*.39f,Up*.535f,.295f,.272f,0x39292e,24);
        Gatework::hoop(m,Up*.548f,X,Y,.271f,.019f,0x92653d,32,8);
        Gatework::post(m,Up*.536f,Up*.54f,.255f,.255f,0xd8a364,24);
        for(float side:{-1.f,1.f})
            Gatework::hoop(m,Up*.457f+Y*(.289f*side),Y,Up,.063f,.012f,Iron,14,6);
        for(int i=0;i<32;i++){
            V p=Up*.54f+dir(Tau*noise.roll())*(.23f*sqrtf(noise.roll()));
            oval(m,p,{.011f,.017f,.004f},i%3?0xf2d28b:0x9a734a,7);
        }
    }
    static void face(Mesh& m,V head,float sign,bool scarf){
        const Tint hair=scarf?0x5d4340:0x241825;
        const V front=X*sign;
        oval(m,head,{.122f,.105f,.149f},0xb77751);
        oval(m,head-front*.024f+Up*.063f,{.134f,.122f,.122f},hair);
        if(scarf){
            oval(m,head-Up*.094f+front*.054f,{.089f,.104f,.087f},hair);
            oval(m,head+Up*.11f,{.156f,.135f,.097f},0x665552);
        }else{
            Gatework::hoop(m,head+Up*.083f,X,Y,.124f,.017f,Wine,16,6);
            oval(m,head-front*.125f+Up*.106f,{.072f,.073f,.081f},hair);
        }
        for(float s:{-1.f,1.f}){
            oval(m,head+Y*(s*.102f),{.026f,.018f,.042f},Skin,8);
            V eye=head+front*.107f+Y*(s*.041f);
            oval(m,eye,{.01f,.016f,.007f},Black,8);
            Gatework::post(m,eye+Up*.018f,eye+Up*.027f+Y*(s*.036f)-front*.019f,.009f,.005f,hair,7);
        }
        oval(m,head+front*.118f-Up*.024f,{.023f,.018f,.032f},0xc78961,8);
        oval(m,head+front*(scarf?.14f:.11f)-Up*.063f,{.008f,.033f,.009f},0x4f2323,8);
    }
    static void reach(Mesh& m,V shoulder,V hand,Tint cloth){
        // Two equal links, elbow pole down and out from the chest.
        V axis=(hand-shoulder).unit(),pole={0,shoulder.y>0?.56f:-.56f,-1};
        V bend=(pole-axis*dot(pole,axis)).unit();
        V elbow=(shoulder+hand)*.5f+bend*sqrtf(fmaxf(0,.35f*.35f-.25f*sq((hand-shoulder).len())));
        Gatework::post(m,shoulder,elbow,.092f,.063f,cloth,12);
        oval(m,elbow,{.064f,.062f,.065f},cloth);
        Gatework::post(m,elbow,hand,.058f,.034f,0xb87953,12);
        oval(m,hand,{.054f,.043f,.056f},0xc4875e);
        for(int i=0;i<4;i++){
            V a=hand+Y*(.019f*i-.029f)-Up*.017f;
            Gatework::post(m,a,a+X*.038f-Up*.028f,.012f,.009f,0xb67850,7);
        }
    }

    void draw(Mesh& m)const{
        m.size=0;
        if(!live||!won)return;
        const float t=float(time);
        // Minwoo pours from a bronze urn. Both hands travel with the vessel.
        for(float side:{-1.f,1.f}){
            V foot=Top+V{side*.12f,side*.16f,.064f};
            V knee=mix(foot,Top+Up*.9f,.5f)+X*.095f;
            oval(m,foot+X*.044f,{.16f,.073f,.062f},Leather);
            Gatework::post(m,foot,knee,.056f,.087f,0x734334);
            Gatework::post(m,knee,Top+Y*(side*.082f)+Up*.90f,.086f,.092f,0xb07352);
        }
        Gatework::post(m,Top+Up*.72f,Top+Up*.97f,.267f,.185f,Wine,18);
        Gatework::post(m,Top+Up*.96f,Top+Up*1.45f,.168f,.237f,0x403139,18);
        for(float z:{.78f,.98f,1.07f,1.37f})
            Gatework::hoop(m,Top+Up*z,X,Y,z<.9f?.241f:.18f+.13f*(z-1),.014f,Brass,20,6);
        Gatework::post(m,Top+Up*1.43f,Top+Up*1.6f,.084f,.069f,Skin);
        face(m,Top+Up*1.67f+X*.035f,1,false);
        const float tip=phase(.53f,1.54f)-phase(3.74f,1.40f);
        V jar=Top+V{.425f+.033f*tip,0,1.19f+.21f*tip};
        V axis=X*sinf(1.82f*tip)+Up*cosf(1.82f*tip);
        V lip=jar+axis*.225f;
        oval(m,jar,{.143f,.135f,.159f},0x855339);
        Gatework::post(m,jar+axis*.08f,lip,.12f,.073f,0xbd8343,16);
        Gatework::hoop(m,lip,Y,cross(axis,Y),.077f,.016f,Gold,18,6);
        Gatework::post(m,lip,lip+axis*.002f,.062f,.062f,Black,16);
        for(float side:{-1.f,1.f})
            reach(m,Top+V{.084f,side*.207f,1.394f},jar+Y*(side*.142f),Wine);
        // The diner sits at the street edge. The spoon enters the porridge,
        // reaches the lips, lingers for the swallow and returns to the pot.
        const float lift=phase(9.65f,1.22f)-phase(11.48f,.85f);
        const float recoil=phase(17.37f,.20f)-phase(17.57f,.56f);
        const float breath=.007f*sinf(3*t);
        const V hip={.81f,0,.24f};
        V chest=hip+V{-.079f+.042f*recoil,0,.53f+breath};
        V head=chest+V{-.076f+.042f*recoil,0,.274f+.048f*recoil};
        constexpr Tint cloak=0x315355;
        for(float s:{-1.f,1.f}){
            V knee={.56f,.283f*s,.338f},foot={.393f,-.13f*s,.079f};
            Gatework::post(m,hip,knee,.14f,.091f,cloak);
            Gatework::post(m,knee,foot,.094f,.062f,0x563731);
            oval(m,foot,{.141f,.066f,.064f},Leather);
        }
        Gatework::post(m,hip-Up*.114f,chest,.245f,.207f,cloak,18);
        oval(m,hip+V{-.055f,0,.275f},{.245f+breath+.032f*recoil,.254f,.31f},0x506766);
        Gatework::post(m,chest,chest+Up*.193f,.097f,.070f,0x9e6744);
        face(m,head,-1,true);
        V spoon=mix(Bowl+V{.09f,0,.012f},head+V{-.169f,0,-.066f},lift)+Up*(.102f*sinf(Tau*.5f*lift));
        const float listen=phase(12.30f,.63f);
        V handle=spoon+V{.127f,-.16f,.076f-.12f*lift};
        V hand=mix(handle,V{.54f,-.194f,.428f+.025f*recoil},listen);
        reach(m,chest-Y*.19f,hand,cloak);
        reach(m,chest+Y*.19f,V{.488f,.099f,.53f},cloak);
        Gatework::post(m,spoon,handle+(handle-spoon)*.42f,.009f,.013f,0xa66639,9);
        oval(m,spoon,{.049f,.034f,.012f},0x875735);
        oval(m,spoon+Up*.011f,{.04f,.025f,.008f},t<11.23f?0xf9d587:0x75452a);

        // A tremor in the wool marks the voice without revealing the speaker.
        const float tremor=phase(13.14f,.29f)-phase(16.75f,.31f);
        for(int k=0;k<3;k++){
            const float wave=fmodf(.86f*t+k/3.f,1.f);
            const V seam=hip+V{-.054f,0,.261f+.076f*wave};
            Gatework::hoop(m,seam,X,Y,.256f-.007f*wave+breath+.032f*recoil,
                .004f,shade(0x506766,1.f+tremor*1.8f*(1-wave)),24,5);
        }
        // Closed octahedra rather than camera-facing cards. Stow inactive
        // grains inside the opaque urn to preserve the update topology.
        auto grain=[&](V p,float r,Tint dye){
            for(int k=0;k<4;k++){
                V a=p+dir(k*Tau/4)*r,b=p+dir((k+1)*Tau/4)*r;
                Gatework::tri(m,a,b,p+Up*r,dye);
                Gatework::tri(m,b,a,p-Up*r,dye);
            }
        };
        Dice rng{238};
        for(int i=0;i<168;i++){
            float seed=rng.roll(),a=Tau*rng.roll(),r=.006f+.009f*rng.roll();
            float u=(t-1.92f-1.59f*seed)/5.63f;
            V p=jar;
            if(u>=0&&u<1){
                float wave=sinf(Tau*.5f*u);
                p=flight(u)+dir(a+u*8)*(.128f*wave+.085f*seed*u)+Up*(.21f*wave*sinf(a+u*14));
            }
            grain(p,r,i%3?0xf5e4be:0xad9886);
        }
        for(int i=0;i<92;i++){
            float seed=rng.roll(),u=cap((t-17.54f-1.45f*seed)/2.43f);
            V p=jar;
            if(u>0&&u<1)p=head-X*.17f+Up*(3.1f*u-.05f)+
                dir(Tau*(seed*9.37f+u*1.25f))*(.57f*u)+X*(-.52f*sinf(u*3));
            grain(p,.009f+.018f*seed,i%2?Gold:0xfff5c3);
        }
    }
};
} // namespace Sand
