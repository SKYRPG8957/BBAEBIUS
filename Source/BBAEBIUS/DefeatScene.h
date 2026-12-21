#pragma once
#include "LastBlow.h"

namespace Sand {
// A local presentation only. Nothing is replayed into combat, the save
// journal, the payment ledger or a network seat. Keep Chaos running.
struct DefeatScene {
    struct Trace {
        unsigned bout=0,swing=0,touch=0;
        int slot=-1,move=Slash,zone=Chest;
        float remaining=0,pitch=0;
        BladeLine cut=BladeLine::Free;
    } last;
    unsigned bout=0;
    float span=0;
    bool skipped=false;
    static constexpr float Reverse=1.18f,Fade=.36f;
    V line{},side{},body{};
    int take=0;
    float low[2]={};
    static const wchar_t* region(const Fighter::Touch& h){
        if(h.zone==Arm)return h.right?L"오른팔":L"왼팔";
        if(h.zone==Leg)return h.foot?(h.right?L"오른발":L"왼발"):(h.right?L"오른다리":L"왼다리");
        return h.zone==Head?L"머리":L"몸통";
    }
    static const wchar_t* blow(int move){
        return move==Thrust?L"찌르기":move==Slash?L"베기":move==Smash?L"내려찍기":
            move==Swing?L"후려치기":move==Bash?L"방패 밀기":L"타격";
    }
    static float fade(float t,float a,float b){return LastBlow::between(t,a,b);}
    void record(const Game& g,const Fighter& before,unsigned accepted){
        if(!(accepted&2u))return;
        last={};
        const Fighter& f=g.b;
        const Fighter& a=g.a;
        if(!g.traceMelee||g.phase!=Fight||g.trainingPell||g.card.teams()||a.hp>0||
           before.hp<=0||before.touchSerial==a.touchSerial||!f.swingSerial||
           f.swingSerial!=f.resolvedSwing||!f.edgeDriven||!f.swing||!f.wind||
           !LastBlow::grounded(f)||f.throwing!=Throw::None||f.move>Smash)return;
        const auto& h=a.touch(a.touchSerial);
        if(!h.finalBlow||h.straw||h.parried||h.guarded||h.depth<=0||
           !h.measured.valid()||h.serial!=a.touchSerial||h.action!=f.move)return;
        last={g.boutId,f.swingSerial,a.touchSerial,f.slot,f.move,h.zone,f.swing,f.pointPitch,f.cut};
    }
    void settle(const Game& g){
        const Trace receipt=last;
        *this={};
        if(g.phase!=Defeat||g.a.hp>0||!g.boutId||g.trainingPell||g.trainingRack||
           !g.field||!g.playerView||!g.extendedStory)return;
        bout=g.boutId;span=3.04f;
        if(receipt.swing&&receipt.bout==bout&&receipt.swing==g.b.swingSerial&&
           receipt.touch==g.a.touchSerial&&receipt.slot==g.b.slot&&
           g.a.trauma.ending!=Condition::Delayed&&LastBlow::grounded(g.b))last=receipt;
        line=g.b.p-g.a.p;line.z=0;
        line=line.len()>.12f?line.unit():g.forward();
        const V weapon=g.b.face.right()*(g.b.leftGrip?-1.f:1.f);
        side=line.right()*(dot(weapon,line.right())<0?-1.f:1.f);
    }
    bool owns(const Game& g)const{
        return bout&&bout==g.boutId&&g.phase==Defeat&&g.a.hp<=0;
    }
    bool playing(const Game& g)const{return owns(g)&&g.wait<span;}
    bool skip(const Game& g){
        if(!playing(g)||skipped)return false;
        skipped=true;span=fminf(span,g.wait+Fade);
        return true;
    }
    float black(const Game& g)const{return fade(g.wait,span-Fade,span);}
    LastBlow::Gesture pose(const Game& g,Fighter& actor)const{
        LastBlow::Gesture p;
        if(!owns(g)||actor.hp<=0)return p;
        // After a skip settle the hand instead of replaying the attack.
        const float t=playing(g)?g.wait:fmaxf(g.wait,3.04f);
        LastBlow::recover(actor,t);
        if(!LastBlow::grounded(actor))return p;
        // Carry the winning arm through the contact that was actually seen.
        // No phantom execution for a delayed collapse or a rider.
        if(last.swing&&t<.81f){
            actor.swing=last.remaining*(1-fade(t,-.08f,.81f));
            actor.cut=last.cut;actor.pointPitch=last.pitch;actor.move=last.move;
            const float impulse=fade(t,0,.26f)*(1-fade(t,.30f,.73f));
            p.bow=.11f*impulse;
            p.turn=impulse*(last.move==Thrust?.025f:last.cut==BladeLine::FromLeft?.16f:-.16f);
        }
        p.rest=fade(t,last.swing?.58f:.12f,1.42f);
        if(dot(actor.face,line)<-.12f){
            p.gaze=.44f*fade(t,.19f,1.02f)*(1-fade(t,1.76f,2.58f));
            p.look=cap(dot(actor.face.right(),line)*-.6f,-.39f,.39f)*p.gaze;
        }
        return p;
    }
    // Follow the simulated torso into the sand. Reverse once to ground
    // level, keeping the same screen side. An obstructed rail gives way.
    template<class Sweep> VictoryLens::Shot frame(const Game& g,V spine,V winner,float dt,Sweep&& sweep){
        const float t=g.wait;
        const bool result=!playing(g);
        const int next=result?3:t<Reverse?1:2;
        const bool edit=take!=next;
        if(!((spine-g.a.p).len()<10))spine=g.a.p+Up*(1.23f-.96f*g.a.fall);
        if(!((winner-g.b.p).len()<4))winner=g.b.p+Up*1.24f;
        body=take?mix(body,spine,1-expf(-15*cap(dt,0,.12f))):spine;
        take=next;
        V centre=body;
        centre.z=fmaxf(g.a.p.z+.18f,centre.z);
        const float range=(winner-centre).len();
        const bool near=g.b.hp>0&&range<4.7f;
        const float u=fade(t,0,Reverse),v=fade(t,Reverse,span);
        V aim{},offset{};
        float lens;
        if(result){
            // Leave the left third clear for the verdict. Look along the
            // duel, with the fallen actor in front of the victor.
            aim=near?mix(centre,winner,.54f):centre;
            const float back=near?2.77f+.25f*range:2.75f;
            offset=centre-aim+side*(near?1.19f:1.57f)-line*back;
            offset.z=centre.z+(near?.76f:1.07f)-aim.z;
            lens=near?52.f:46.f;
        }else if(next==1){
            const float weight=near?.39f-.24f*u:0.f;
            aim=mix(centre,winner,weight)+Up*(.09f-.04f*u);
            offset=side*(2.92f-.32f*u)+line*(-.86f+.46f*u)+Up*(.33f+.44f*u);
            lens=57.f-6.f*u;
        }else if(near){
            aim=mix(centre,winner,.59f+.21f*v);
            offset=centre-aim+side*(1.38f-.26f*v)-line*(1.86f+.32f*v);
            offset.z=g.a.p.z+.43f+.13f*v-aim.z;
            lens=55.f-10.f*v;
        }else{
            aim=centre;offset=side*1.44f-line*(1.6f+.41f*v)+Up*(.94f+.58f*v);
            lens=54.f-4.f*v;
        }
        V best=offset;
        float room=cap(sweep(aim,aim+best));
        if(room<.68f){
            for(V alt:{V{-offset.x,-offset.y,offset.z+.28f},Up*2.78f+side*.65f}){
                const float q=cap(sweep(aim,aim+alt));
                if(q>room){room=q;best=alt;}
                if(room>.98f)break;
            }
        }
        const V eye=aim+best*fmaxf(.01f,room);
        const float aperture=lens+12.f*(1-room);
        if(result){
            const V forward=aim-eye;
            const V pan=forward.right();
            if(pan.len()>.01f)
                aim=aim-pan.unit()*(forward.len()*.37f*tanf(aperture*.00872664626f));
        }
        return {eye,aim,aperture,edit};
    }
    // Muffle only the live arena bus. Narration, score and accessibility
    // levels are mixed afterwards, including when capturing a native take.
    void hush(const Game& g,short* stereo,int frames,bool quiet){
        if(!playing(g)||quiet||!stereo){low[0]=low[1]=0;return;}
        const float amount=fade(g.wait,.045f,.53f);
        if(amount<=0)return;
        const float gain=1-.49f*amount;
        for(int i=0;i<frames*2;++i){
            float& state=low[i&1];
            const float sample=stereo[i];
            state+=(sample-state)*.092f;
            stereo[i]=short(gain*(sample+(state-sample)*(.91f*amount)));
        }
    }
};
} // namespace Sand
