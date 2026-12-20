#pragma once
#include "Performance.h"

namespace Sand {
// Play after Prologue and StoryEntrance, before the first simulation step.
// All animation, including the walk, lives on a presentation copy.
struct BossEntrance {
    // Performer.inl EAct, Portrait24 locomotion and Littoral41 weapon takes.
    enum Take {Idle=0,Walk=1,Cut=4,Lunge=5,HeavyCut=6,Guard=7};
    struct Plan {
        int level;
        const wchar_t* name;
        Take action;
        int steps;
        float tread,beat,turn,side,height,announce,hold,peak;
    };
    inline static constexpr Plan roster[]={
        {2,L"장방패의 마르쿠스 아틸리우스",Guard,3,.54f,.53f,-.41f, 1.38f,.72f,1.02f,1.34f,.76f},
        {4,L"곡검의 켈라두스",Cut,4,.52f,.39f,.58f,-1.46f,1.14f,.78f,1.14f,.61f},
        {6,L"창끝의 우르비쿠스",Lunge,3,.65f,.54f,-.31f,-1.78f,.89f,1.35f,1.32f,.55f},
        {8,L"교량의 파수꾼 힐라루스",Lunge,2,.49f,.64f,.27f,1.13f,1.69f,.65f,1.65f,.35f},
        {11,L"추격자 플람마",Guard,4,.62f,.43f,.38f,-1.21f,.81f,1.42f,1.27f,.53f},
        {13,L"그물의 힐라루스",Cut,3,.60f,.48f,-.68f,1.82f,1.42f,.94f,1.48f,.42f},
        {16,L"반격의 우르비쿠스",Cut,2,.56f,.51f,-.49f,-1.54f,1.16f,1.13f,1.56f,.83f},
        {18,L"최후의 방패 플람마",HeavyCut,4,.64f,.59f,.52f,1.71f,.56f,1.88f,1.81f,.69f}
    };
    // Values in the arena frame. The two shoulders stay distinguishable
    // as the weapon comes up. Feet stop at the real spawn point.
    struct Blocking {
        float pace,arc;           // positive pace gathers speed, arc in metres
        float ready,show;         // yaw at foot plant and at weapon display
        float gather,arrive;      // fractions of the action for set and extension
        float range,orbit,high;   // camera radius, yaw and height at display
        float lens,blend;
    };
    inline static constexpr Blocking shots[]={
        // Heavy shield, from the blind side to the raised rim.
        {-.26f, .18f,-.26f, .38f,.26f,.78f,4.17f,-.51f,1.09f,54,.97f},
        // Cut across the open side, following the curved blade.
        { .19f, .32f, .44f,-.46f,.18f,.86f,4.15f, .33f,1.48f,54,.62f},
        // A quick point past the camera, held at full extension.
        {-.10f,-.13f,-.40f, .09f,.22f,.68f,5.08f,-.46f,1.08f,55,.56f},
        // High, short trident probe down the bridge, inside both rails.
        {-.32f, .05f, .32f,-.20f,.37f,.88f,4.92f, .22f,1.97f,55,.48f},
        // Chase into a low guard. Keep the shield below the eyes.
        { .33f,-.21f, .49f,-.31f,.16f,.70f,4.21f, .51f, .91f,56,.77f},
        // Show the net side, then turn the trident across the chest.
        { .09f,-.37f,-.59f, .54f,.28f,.83f,4.95f,-.31f,1.66f,54,.47f},
        // Wait on the back foot before the reverse cut.
        {-.15f, .11f,-.34f, .55f,.44f,.94f,4.08f, .66f,1.24f,53,.59f},
        // A low approach and a slow overhead lift on the last beat.
        { .13f, .23f, .41f,-.13f,.32f,.95f,4.58f,-.28f, .77f,56,.66f}
    };
    static_assert(sizeof(roster)/sizeof(*roster)==sizeof(shots)/sizeof(*shots));
    const Blocking& shot()const{return shots[index];}
    struct View {Fighter rival;V eye,aim;float lens;};
    int index=0,footfalls=0;
    unsigned bout=0;
    double time=0;
    bool live=false,call=false,company=false;
    float voiceEnd=0;
    const wchar_t* challenger=nullptr;
    bool active()const{return live;}
    const Plan& plan()const{return roster[index];}
    const wchar_t* title()const{return challenger?challenger:plan().name;}
    float walkTime()const{return plan().steps*plan().beat;}
    float duration()const{return fmaxf(voiceEnd,walkTime()+plan().hold+.66f);}
    void speech(float seconds){
        if(live&&call&&std::isfinite(seconds)&&seconds>0)
            voiceEnd=float(time)+fminf(seconds,6.f)+.21f;
    }
    static float ease(float t){t=cap(t);return t*t*(3-2*t);}
    bool begin(const Game& g,bool originalPlaying){
        if(originalPlaying||live||g.endless||g.a.hp<=0||g.b.hp<=0||g.series!=Series::Story||g.phase!=Fight||g.roundTime!=0||
           !storyBoss(g.level)||g.boutId==bout||g.card.stage!=storyFixture(g.level).stage||
           g.card.bout!=2||g.b.school!=storyFixture(g.level).school||
           g.card.school!=g.b.school||g.card.venue!=storyFixture(g.level).venue||g.card.teams())return false;
        for(int i=0;i<int(sizeof(roster)/sizeof(roster[0]));i++){
            if(roster[i].level!=g.level)continue;
            *this=BossEntrance{};
            index=i;bout=g.boutId;live=true;
            return true;
        }
        return false;
    }
    // Keep both lines of the entrance card on the same school.
    struct SchoolTitle {const wchar_t* name;const wchar_t* inscription;};
    static constexpr SchoolTitle titleFor(School kind){
        switch(kind){
        case School::Murmillo:return {L"무르밀로",L"M V R M I L L O"};
        case School::Thraex:return {L"트라엑스",L"T H R A E X"};
        case School::Hoplomachus:return {L"호플로마쿠스",L"H O P L O M A C H V S"};
        case School::Retiarius:return {L"레티아리우스",L"R E T I A R I V S"};
        case School::Secutor:return {L"세쿠토르",L"S E C V T O R"};
        case School::Slinger:return {L"투석병",L"F V N D I T O R"};
        default:return {L"검투사",L"G L A D I A T O R"};
        }
    }
    static const wchar_t* school(School kind){return titleFor(kind).name;}
    // The full opening has its own first rival. Its caller marks that
    // bout seen. Subsequent opponents reuse the matching weapon performance.
    bool present(const Game& g){
        if(live||bout==g.boutId||!g.field||!g.playerView||g.phase!=Fight||
           g.a.hp<=0||g.b.hp<=0||g.roundTime!=0||g.entry.holding())return false;
        if(g.longStory()&&storyBoss(g.level))return begin(g,false);
        *this=BossEntrance{};bout=g.boutId;live=true;
        company=g.card.teams()||g.b.mounted;
        challenger=company?L"동문 기마대":school(g.b.school);
        switch(g.b.school){
        case School::Thraex:index=1;break;
        case School::Hoplomachus:index=2;break;
        case School::Retiarius:index=5;break;
        case School::Secutor:index=4;break;
        default:index=0;break;
        }
        return true;
    }
    void advance(float dt,bool skip,bool paused=false){
        call=false;footfalls=0;
        if(!live||paused)return;
        if(skip){live=false;return;}
        if(!(dt>0)||!std::isfinite(dt))return;
        const auto& p=plan();
        const double before=time;
        time=fmin(time+dt,duration());
        call=before<p.announce&&time>=p.announce;
        const float from=p.steps*travelAt(float(before)),to=p.steps*travel();
        if(!company)for(int i=0;i<p.steps;++i)footfalls+=from<i+.79f&&to>=i+.79f;
        live=time<duration();
    }
    static float blend(float a,float b,float u){return a+(b-a)*u;}
    // The plant event and the sampled Walk take share the same clock,
    // including the easing at both ends of the approach.
    float travelAt(float age)const{
        const float t=cap(age/walkTime()),r=.12f;
        const float u=t<r?t*t/(2*r*(1-r)):t>1-r?1-sq(1-t)/(2*r*(1-r)):(t-r*.5f)/(1-r);
        return u-shot().pace*u*(1-u);
    }
    float travel()const{return travelAt(float(time));}
    V offset(V forward,float u)const{
        return forward*((u-1)*plan().tread*plan().steps)+
            forward.right()*(shot().arc*sinf(Tau*.5f*u));
    }
    float extension(float u)const{
        // Settle the shoulder before extending, then hold the silhouette
        // while the camera moves. Never sample past this take's peak.
        const auto& b=shot();
        if(u<b.gather)return .18f*ease(u/b.gather);
        return .18f+.82f*ease((u-b.gather)/(b.arrive-b.gather));
    }
    float displayAt()const{return walkTime()+plan().hold*shot().arrive;}
    View frame(const Game& g)const{
        View v{g.b,{},g.b.p+Up*1.35f,52};
        if(!active())return v;
        auto& f=v.rival;
        if(company){
            // The live formation and the horse own their transforms.
            const float take=ease(float(time)/3.15f);
            v.eye=f.p+f.face*(6.7f-2.1f*take)+f.face.right()*(3.55f-1.75f*take)+Up*(1.2f+.45f*take);
            v.aim=f.p+Up*(f.mounted?1.96f:1.31f);
            v.lens=61-13*take;return v;
        }
        const auto& p=plan();
        const auto& b=shot();
        const float age=float(time),walk=travel(),u=(age-walkTime())/p.hold;
        const float pose=extension(u),exit=ease((age-walkTime()-p.hold)/.52f);
        const V forward=g.b.face,side=forward.right();
        const float turn=blend(blend(p.turn,b.ready,ease(walk)),b.show,pose)*(1-exit);
        f.p=g.b.p+offset(forward,walk);
        f.face=forward*cosf(turn)+side*sinf(turn);
        const float dt=1.f/240;
        const V delta=offset(forward,travelAt(age+dt))-offset(forward,travelAt(age-dt));
        f.stride=delta.len()>.00001f?delta.unit():forward;
        f.speed=age<walkTime()?delta.len()/(2*dt):0;
        f.step=walk*p.steps*Tau*.5f;
        f.block=p.action==Guard&&age>=walkTime()&&age-walkTime()<p.hold;
        // Pan around the hand the audience needs to see, not the rival's
        // turning body. The bridge stays high and the two polearms stay wide.
        const float approach=ease(age/displayAt());
        const float yaw=blend(atanf(p.side/3.65f),b.orbit,approach);
        const float span=blend(5.48f,b.range,approach)-.19f*exit;
        const float eye=blend(p.height,b.high,approach)+.11f*exit;
        v.eye=f.p+(forward*cosf(yaw)+side*sinf(yaw))*span+Up*eye;
        const float guard=p.action==Guard?(p.turn<0?.061f:.104f):0;
        const float shaft=f.school==School::Hoplomachus?.122f:0;
        const float look=blend(1.04f+shaft,1.31f+shaft-guard,approach)+.066f*exit;
        const bool pole=f.school==School::Retiarius||f.school==School::Hoplomachus;
        const float tip=(pole?.48f:.19f)*approach;
        v.aim=f.p+Up*look+side*(.26f*p.turn*(1-approach))+
            f.face*(tip*(1-.35f*exit))+f.face.right()*(.43f*tip);
        v.lens=blend(63.f,b.lens,approach)-2.f*exit;
        return v;
    }
    // Bind to the existing UCastMotion after Rival.Update. No attacks,
    // damage, AI changes or separate asset loads during the introduction.
    template<class Motion> bool bind(Motion& pose)const{
        if(!live||company)return false;
        const Plan& p=plan();
        const float beat=float(time)-walkTime();
        const bool walking=beat<0,returning=beat>=p.hold;
        const int take=walking?Walk:returning?Idle:p.action;
        const int previous=walking?Idle:returning?p.action:Walk;
        auto valid=[&](int i){
            if(!pose.Takes.IsValidIndex(i)||!pose.Takes[i])return false;
            const float seconds=pose.Takes[i]->GetPlayLength();
            return std::isfinite(seconds)&&seconds>0;
        };
        if(!valid(take)||!valid(previous))return false;
        const float t=walking?float(time):returning?beat-p.hold:beat;
        const float fraction=walking?fmodf(.5f*p.steps*travel(),1.f):
            returning?cap(t/pose.Takes[Idle]->GetPlayLength()):p.peak*extension(t/p.hold);
        pose.Previous=previous;pose.Current=take;
        pose.From=(walking?0:returning?p.peak:(p.steps%2)*.5f)*pose.Takes[previous]->GetPlayLength();
        pose.At=fraction*pose.Takes[take]->GetPlayLength();
        pose.Mix=ease(t/(returning?.31f:walking?.18f:.21f));
        const float weight=returning?1-pose.Mix:ease(beat/.23f);
        pose.Cue=PerformanceCue{};
        if(walking)pose.Cue={7,fraction,.76f,true};
        else if(!returning&&take!=Guard){
            const int id=take==Lunge?13:take==HeavyCut?12:p.turn>0?10:11;
            const float release=1-ease((beat-p.hold+.14f)/.14f);
            pose.Cue={id,fraction,shot().blend*weight*release};
        }
        pose.Weight=p.action==Guard?weight*(returning?1:shot().blend+
            (1-shot().blend)*ease((beat-p.hold+.20f)/.20f)):0;
        pose.GuardLift=pose.Weight*(p.turn<0?15.f:-8.f);
        pose.Stride=returning?.85f*pose.Mix:walking?.61f+.24f*ease((beat+.24f)/.24f):
            .85f*(1-(take==Guard?pose.Weight:weight));
        return true;
    }
};
} // namespace Sand
