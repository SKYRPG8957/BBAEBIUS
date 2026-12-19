#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <algorithm>

namespace Sand {
// Seven Footfalls. Dry 48 kHz stereo. One instance per music bus.
// The cue owns no files, heap storage, combat RNG, ducking or device clock.
struct BattleScore {
    static constexpr int Rate=48000, Eighth=15000, Step=Eighth/2;
    enum class Scene { Silent, Duel, Boss, Endless, Victory, Defeat, Memory, Ending,
                       TitlePage, Court, Procession, Armory, Challenge, Summit, Lament };
    struct Input {
        Scene scene=Scene::Silent;
        float distance=12,advantage=0;
        bool paused=false,muted=false;
    };
    enum Part { Cello,Bass,ShortBow,Viola,Harp,Kettle,Tenor,Hide };
    // Optional caller-owned BBS1 bank, little-endian PCM16 mono. Keep
    // it resident through the last note, detach before freeing. The four
    // header words are followed by 23 tracks in the order below.
    static constexpr int Tracks=23;
    static constexpr int trackFrames(int i){return (i>=9&&i<14)||i>=20?Rate:4*Rate;}
    static constexpr int BankWords=4+68*Rate;
    static constexpr int Channels=2;
    static constexpr int Limit=24;
    struct Sample {const std::int16_t* pcm=nullptr;int frames=0;};
    Sample samples[Tracks]{};
    static constexpr int First[8]={0,5,9,14,17,20,21,22};
    static constexpr int Last[8]={4,8,13,16,19,20,21,22};
    static constexpr float Pitch[Tracks]={
        36,43,50,57,64, 28,31,36,40, 36,43,50,57,64, 55,62,69,
        47.95f,54.93f,61.9f, 46.8f,41,43};
    static float bound(float x,float lo,float hi){return std::min(hi,std::max(lo,x));}
    static constexpr bool playing(Scene s){return s==Scene::Duel||s==Scene::Boss||s==Scene::Endless;}
    static constexpr int length(unsigned bar){return (bar&1?5:7)*Eighth;}
    // Spectral sketches, not a recording. A section is three differently
    // phased bows around one pitch. The table is built outside the callback.
    struct Timbres {
        static constexpr int N=1024;
        float wave[5][N+1]{};
        Timbres(){
            constexpr float partials[5][16]={
                {90,80,49,32,27,13,10,7,6,4,4,4,4,3,3,2},
                {44,90,49,46,35,20,12,17,12,10,7,8,6,6,9,5},
                {85,77,37,35,21,16,14,11,13,8,7,8,6,5,4,3},
                {72,92,70,36,34,14,23,17,8,7,7,5,5,4,3,3},
                {97,15,48,4,11,4,5,4,1,1,1,0,0,0,0,0}
            };
            for(int p=0;p<5;p++){
                double power=0;
                for(float a:partials[p])power+=a*a;
                const double scale=.23*std::sqrt(2/power);
                for(int h=0;h<16;h++)for(int i=0;i<N;i++)
                    wave[p][i]+=float(scale*partials[p][h]*std::sin(
                        (6.283185307179586/N)*i*(h+1)+h*h*1.27));
                wave[p][N]=wave[p][0];
            }
        }
        float read(Part p,double& phase,double step)const{
            const int i=int(phase);
            const float a=wave[p][i],b=wave[p][i+1];
            const float v=a+(b-a)*float(phase-i);
            phase+=step;
            if(phase>=N)phase-=N;
            return v;
        }
    };
    inline static const Timbres palette{};
    struct Osc {
        double s=0,c=1,ds=0,dc=1;
        void tune(double hz){
            const double a=6.283185307179586*hz/Rate;
            ds=std::sin(a);dc=std::cos(a);
        }
        float tick(){
            const double old=s;
            s=s*dc+c*ds;c=c*dc-old*ds;
            return float(s);
        }
    };
    struct Voice {
        Part part=Cello;
        int age=0,total=0,attack=0,release=0,cut=0;
        float gainL=0,gainR=0,env=1,decay=1,air=0;
        double step=1,offset=0,advance=0,center=0,low=0,high=0;
        std::uint32_t noise=1;
        Sample take{};
        Osc fundamental,partner,vibrato;
        float model(){
            noise=noise*1664525u+1013904223u;
            air+=.16f*(float(noise>>16)*(1.f/32768.f)-1-air);
            if(part>=Kettle){
                const float a=fundamental.tick(),b=partner.tick();
                const float skin=part==Kettle?.36f:.58f;
                const float attackNoise=std::max(0.f,1.f-age/2750.f);
                return .31f*(a+.58f*b+.47f*float(fundamental.c)*a+skin*air*(.17f+attackNoise));
            }
            const double wave=vibrato.tick();
            if(part==Harp)return palette.read(part,center,advance)+air*.017f;
            const double vibrate=(part==Bass?.0014:.0041)*wave;
            const float a=palette.read(part,center,advance*(1+vibrate));
            const float b=palette.read(part,low,advance*(.9946-vibrate*.5));
            const float c=palette.read(part,high,advance*(1.0053+vibrate*.17));
            const float tension=part==ShortBow?1.49f:.95f;
            return tension*(.62f*a+.44f*b+.42f*c+.027f*air)*float(1+.038*wave);
        }
        void mix(float& l,float& r){
            if(!total)return;
            if(age<0){++age;return;}
            const float up=std::min(1.f,float(age)/attack);
            const float down=std::min(1.f,float(total-age)/release);
            const float e=up*down;
            float wave;
            if(take.pcm){
                const int i=int(offset);
                if(i+1>=take.frames){total=0;return;}
                const float a=float(take.pcm[i]);
                wave=(a+(take.pcm[i+1]-a)*float(offset-i))*(1.f/32768);
                offset+=step;
            }else{
                wave=model()*env;
                env*=decay;
            }
            wave*=e*(2-e);
            if(cut){wave*=float(cut)/3840;if(!--cut)total=0;}
            l+=wave*gainL;r+=wave*gainR;
            if(++age>=total)total=0;
        }
    };
    Voice voices[Limit]{};
    Scene active=Scene::Silent;
    unsigned bar=0,seed=0,themeStart=0;
    int cursor=0,pressure=0,lead=0,peakVoices=0,dropped=0;
    bool finished=false;
    void reset(unsigned bout){
        for(auto& v:voices)v.total=0;
        active=Scene::Silent;
        bar=themeStart=0;seed=bout;cursor=pressure=lead=peakVoices=dropped=0;
        finished=false;
    }
    bool bind(const std::int16_t* data,std::size_t words){
        reset(seed);
        for(auto& s:samples)s={};
        if(!data||words!=BankWords||data[0]!=0x4242||data[1]!=0x3153||
           data[2]!=Tracks||data[3]!=Rate/1000)return false;
        int at=4;
        for(int i=0;i<Tracks;++i){
            const int n=trackFrames(i);
            if(n>BankWords-at)return false;
            samples[i]={data+at,n};at+=n;
        }
        return at==BankWords;
    }
    void strike(Part part,int key,int onset,int duration,float level,float pan){
        Voice* next=nullptr;int count=0;
        for(auto& v:voices){
            if(v.total)++count;
            else if(!next)next=&v;
        }
        if(!next){++dropped;return;}
        peakVoices=std::max(peakVoices,count+1);
        auto& v=*next;
        v=Voice{};v.part=part;
        const bool bow=part==Cello||part==Bass||part==Viola;
        const bool drum=part>=Kettle;
        // The first attack stays on the grid. Offbeats breathe by <=9 ms.
        const unsigned id=bar*2654435761u+seed*1013904223u+unsigned(key*307+onset*799+int(part)*3013);
        const int shift=onset?int((id>>5)%861)-430:0;
        v.age=-(onset*Step+shift);
        v.attack=bow?(part==Viola?4200:3220):part==Harp?165:drum?60:350;
        v.release=bow?(duration>5?18432:14400):part==Harp?14000:5480;
        v.total=duration*Step+v.release;
        int idx=First[part];
        for(int i=idx+1;i<=Last[part];++i)
            if(std::abs(key-Pitch[i])<std::abs(key-Pitch[idx]))idx=i;
        v.take=samples[idx];
        const double fine=(int((id>>9)%11)-5)*.007;
        v.step=std::exp2((key+fine-Pitch[idx])/12.);
        if(v.take.pcm)v.total=std::min(v.total,int((v.take.frames-2)/v.step));
        else{
            const double hz=440.*std::exp2((key-69+fine)/12.);
            v.advance=hz*Timbres::N/Rate;
            v.low=(id%479)+110;v.high=((id>>5)%541)+190;
            v.vibrato.tune(4.73+.13*(id%9));
            v.fundamental.tune(hz);
            v.partner.tune(hz*(drum?1.478:part==Harp?2.002:1.0048));
            v.decay=bow?1:std::exp(-(drum?8.9f:part==Harp?2.6f:5.9f)/Rate);
            v.noise=id;
        }
        const float human=.96f+.01f*float(id%9);
        v.gainL=level*human*std::sqrt(.5f-.5f*pan);
        v.gainR=level*human*std::sqrt(.5f+.5f*pan);
    }
    // Paired bars, 7/8 (3+2+2), then 5/8 (3+2). Each row lasts
    // 3.75 s. A rest is written as zero. The upper line starts on
    // D-A-Bb-E, and answers G-F-D across the shortened second bar.
    struct Pair {int bass,a,b,c,d,e,f,g;};
    static constexpr Pair book[]={
        {38,50,57,58,52,55,53,50},{34,53,57,62,60,58,53, 0},
        {31,50,55,57,58,62,60,57},{33,52,55,53,49,52, 0,45},
        {38,50,57,62,64,65,60,57},{36,55,60, 0,64,62,60,55},
        {34,53,58,60,62,57,53,50},{33,52, 0,49,52,57, 0, 0},
        {31,55,57,62,58,57,55,50},{38,53,57,65,64,62,57, 0},
        {36,52,55,60,62,64,60,55},{29,53,57,60, 0,65,64,60},
        {34,58,53,50,57,60,58,53},{31,55, 0,58,62,65,62,55},
        {33,57,60,64,67,65,64,60},{33,52,55, 0,49,52, 0, 0},
        {38,62,57,58,52,53,55,57},{36,60,64,67,62,64, 0,55},
        {34,58,62,65,57,60,58,53},{31,50,55,62,58,57,55, 0},
        {29,53,60,62,57,65, 0,64},{36,60,55,52,55,60,62,64},
        {33,57,64,62,60,57,55,52},{33,49, 0,52,57,55, 0, 0},
        {34,53,58,62,65,62,58,57},{36,55,60,64,67,64,60,55},
        {38,62,57,53,52,57, 0,50},{38,50, 0,57,58,62, 0, 0},
        {31,55,62,63,57,58,55,50},{34,53,58,60,62,65,62,58},
        {33,52,57,61,64,67,65,61},{38,62,57, 0,52,53, 0,50}
    };
    // The boss interrupts the rising fifth with a falling minor second.
    static constexpr Pair challenge[]={
        {38,62,63,58,57,53,52,50},{34,58,57,53,50,55,53, 0},
        {31,55,62,63,58,57,55,50},{33,57,58,52,49,52,55,57},
        {38,62,63,69,65,64,60,57},{36,60,62,67,64,60,57,55},
        {34,58,62,65,63,62,58,53},{33,52, 0,58,57,55,52,49}
    };
    // Sixteenth-note onsets per pair. Missing attacks lengthen the
    // previous bow, including pickups which cross the bar line.
    struct Rhythm {int ticks[7];};
    static constexpr Rhythm shapes[]={
        {{0,6,8,10, 0,4,6}},{{2,5,7,11, 1,-1,6}},
        {{0,-1,6,9, 2,5,7}},{{0,3,6,-1, 0,4,-1}},
        {{1,4,-1,8, 0,-1,4}},{{3,6,10,12, 2,4,7}},
        {{0,7,-1,11, 0,3,6}},{{0,-1,-1,10, 1,4,-1}}
    };
    static constexpr unsigned contour[]={
        0,2,1,3, 5,6,4,7, 4,1,5,6, 3,2,0,7,
        6,5,3,0, 7,2,4,1, 5,1,4,7, 0,6,2,3
    };
    void measure(const Input& in){
        active=in.scene;
        const bool boss=active==Scene::Boss;
        const bool endless=active==Scene::Endless;
        const bool answer=bar&1u;
        const unsigned period=bar/2,cycle=period/32;
        const unsigned index=(period+((cycle*3)%8)*4)%32;
        const int priorPressure=pressure;
        // Hysteresis on the bar line only, never on every audio callback.
        if(in.distance<3.60f)pressure=2;
        else if(in.distance>8.2f)pressure=0;
        else if(in.distance>4.45f&&in.distance<7.35f)pressure=1;
        else if(in.distance<=4.45f&&pressure<1)pressure=1;
        else if(in.distance>=7.35f&&pressure>1)pressure=1;
        if(in.advantage>.30f)lead=1;
        else if(in.advantage<-.30f)lead=-1;
        else if(in.advantage>-.14f&&in.advantage<.14f)lead=0;
        if(!boss&&!answer&&!priorPressure&&pressure)themeStart=period;
        const unsigned page=boss?index:(index+32-themeStart%32)%32;
        const auto& row=boss&&(period%16<8)?challenge[period%8]:book[page];
        const int root=row.bass;
        const bool close=pressure==2,quiet=!pressure&&!boss;
        const unsigned section=(period/4+cycle+seed%3)%8;
        const bool gap=answer&&(page%8==7||page%13==6);
        const bool bridge=endless&&(page==10||page==11||page==20||page==27);
        const int shape=contour[(page+cycle*5)%32];
        const int* ticks=shapes[shape].ticks;
        const int beats=answer?10:14;
        const float energy=boss?1.f:quiet?.58f:bridge?.72f:close?.90f:.76f;
        const bool high=lead>0||boss||section==3||section==6||bridge;
        const Part melody=high?Viola:Cello;
        const float solo=high?.153f:.167f;
        auto line=[&](int key,int tick,int span,float amp){
            if(key&&tick>=0)strike(melody,key+(high&&!boss&&row.a<=55?12:0),tick,span,energy*solo*amp,high?.30f:-.25f);
        };
        // Let low strings sustain across the short bar. The initial
        // eighths and the ends of phrases are deliberately unscored.
        if(!answer){
            strike(Bass,root,quiet?2:0,quiet?15:boss?19:17,energy*.140f,-.09f);
            if(quiet){
                line(row.a,4,9,.87f);
                if(period%3==1)strike(Harp,row.c?row.c:row.a,11,9,.059f,.41f);
                else if(row.b)strike(Harp,row.b+12,9,5,.044f,.49f);
            }else{
                line(row.a,ticks[0],ticks[1]<0?(shape==7?9:5):ticks[1]-ticks[0]-1,1.04f);
                line(row.b,ticks[1],ticks[2]<0?3:2,.84f);
                line(row.c,ticks[2],ticks[3]<0?6:2,.87f);
                line(row.d,ticks[3],14-ticks[3]+ticks[4],.91f);
            }
        }else if(!gap){
            if(quiet){
                if(period%3!=1)strike(Harp,row.e,1,7,.068f,.27f);
            }else{
                line(row.e,ticks[4],ticks[5]<0?4:2,.96f);
                line(row.f,ticks[5],ticks[6]<0?4:2,.81f);
                line(row.g,ticks[6],9-ticks[6],.94f);
            }
        }else if(!quiet&&row.e)strike(Harp,row.e+12,0,6,.070f,.32f);

        if(bridge&&!gap){
            if(!answer){
                strike(Harp,row.a+12,1,9,.078f,.55f);
                strike(Harp,root+19,5,8,.066f,-.32f);
            }else strike(ShortBow,root+12,6,2,.096f,-.14f);
        }else if(!quiet&&!gap){
            const int octave=root+12;
            if(answer&&lead<0)strike(Cello,octave,1,6,.101f,-.35f);
            if(!answer){
                // A common tone connects both bowings. Leave a full
                // release every fourth pair to expose footsteps.
                strike(Cello,root+7,2,period%4==3?10:18,high?.090f:.062f,-.38f);
                if(!high&&(section%2==0||close)){
                    const int third=root+(root==38||root==31?15:16);
                    strike(Viola,third+12,7,10,.059f,.36f);
                }
            }
            if(lead>0&&!answer)strike(Harp,row.a+12,3,5,.073f,.55f);
            if(close||boss||endless){
                const unsigned bow=(section+period+unsigned(lead+1)+2*unsigned(answer))%5;
                constexpr unsigned strokes[5]={0x0441,0x0510,0x1141,0x0448,0x0485};
                for(int i=0;i<beats;++i)if(strokes[bow]&(1u<<i)){
                    const int key=i==0?octave:i>=9?root+7:root;
                    strike(ShortBow,key,i,2,energy*(i?.106f:.147f),-.43f);
                }
            }else if(!answer)strike(ShortBow,octave,6,2,.090f,-.49f);

            // Skin and timpani share no hit triggers with the Foley bus.
            // Accents rotate over seven patterns independently of the tune.
            constexpr unsigned rhythm[7]={0x0401,0x0440,0x0089,0x0409,0x0841,0x0041,0x1009};
            const unsigned pattern=rhythm[(period+3*unsigned(answer)+cycle+unsigned(boss))%7];
            for(int i=0;i<beats;++i)if(pattern&(1u<<i)){
                if(!close&&!boss&&i!=0&&i!=6)continue;
                if(!i)strike(boss?Kettle:Hide,boss?root+12:40,0,4,energy*.221f,.03f);
                else strike(Tenor,40+int((bar+i)%4),i,2,energy*(boss?.161f:.122f),.39f);
            }
            if(boss&&(!answer||period%3))strike(Kettle,root+7,answer?6:10,4,.145f,-.23f);
            if(endless&&period%3==2&&!answer)strike(Harp,row.a+12,9,7,.067f,.52f);
        }
    }
    // West Gate. Six eighth notes to a bar at 96 bpm. The same falling
    // fourth changes hands between cello, viola and harp across locations.
    // Positions and holds below are in sixteenths, on the sample clock.
    static bool interlude(Scene scene){
        return scene>=Scene::TitlePage&&scene<=Scene::Lament;
    }
    void interludeBar(Scene scene){
        struct Phrase {int bass,third,fifth,a,b,c;};
        static constexpr Phrase page[]={
            {38,53,57,69,65,62},{34,50,53,65,62,60},{41,57,60,60,65,69},{36,52,55,67,64,60},
            {31,46,50,62,58,55},{38,53,57,57,62,65},{33,49,52,64,61,57},{33,49,52,61,64,69},
            {38,53,57,74,69,65},{41,57,60,69,72,69},{36,52,55,67,64,62},{34,50,53,65,62,58},
            {31,46,50,62,65,67},{33,49,52,69,64,61},{38,53,57,62,57,53},{38,53,57,57,62,0}};
        static constexpr int lodge[]={1,2,4,5,1,3,5,7,1,11,12,5,4,6,14,15};
        static constexpr int walk[]={4,5,7,6,4,1,6,7,8,10,11,9,4,6,14,7};
        const bool hearth=scene==Scene::Armory;
        const bool oath=scene==Scene::Court;
        const bool challenge=scene==Scene::Challenge;
        const bool step=scene==Scene::Procession||challenge;
        const bool end=scene==Scene::Summit||scene==Scene::Lament;
        const int i=int(bar%16);
        if(end&&(scene==Scene::Lament?bar>=4:bar>=11))return;
        // Let the last whisper, the gag and the horn keep their own air.
        if(scene==Scene::Summit&&(i==6||i==7||i==8))return;
        const int index=hearth?lodge[i]:step?walk[i]:scene==Scene::Lament?14-(i==1?3:0):
                        scene==Scene::Summit&&i>=9?i+5:i;
        const auto& r=page[index];
        const float level=end?.52f:oath?.46f:hearth?.70f:challenge?.92f:step?.66f:1.f;
        const bool answer=(bar/16)%2!=0;
        auto play=[&](Part instrument,int key,int onset,int hold,float gain,float pan){
            if(key>0)strike(instrument,key,onset,hold,gain*level,pan);
        };
        const bool rest=i%4==3;
        if(!hearth||!(i&1))play(Bass,r.bass,0,rest?7:11,.129f,-.13f);
        if(step){
            play(Kettle,r.bass+12,0,4,challenge?.204f:.137f,.07f);
            play(ShortBow,r.bass+12,0,3,.153f,-.33f);
            play(ShortBow,r.fifth,6,2,.108f,-.18f);
            if(!rest)play(ShortBow,r.third,9,2,.082f,.14f);
            if(challenge){
                play(Tenor,42,5,3,.109f,.39f);
                play(Hide,39,8,3,.135f,-.36f);
                play(Viola,r.a,1,7,.142f,.25f);
            }
            play(Cello,r.fifth,2,rest?4:9,.147f,-.26f);
            if(!rest)play(Viola,r.b,8,4,.093f,.39f);
            return;
        }
        if(hearth){
            play(Harp,r.third,0,6,.149f,.25f);
            play(Harp,r.fifth,3,5,.096f,-.28f);
            if(!rest)play(Harp,r.b,7,6,.119f,.45f);
            if((i&1)==0)play(Cello,r.a-12,2,11,.111f,-.35f);
            if(i%4==1)play(Viola,r.c,6,7,.081f,.32f);
            return;
        }
        if(oath||end){
            play(Cello,r.third,1,rest?6:12,.146f,-.29f);
            if(!rest)play(Viola,r.fifth,4,9,.091f,.34f);
            if((i&1)==0)play(Harp,r.a,6,8,.094f,.49f);
            if(oath&&i==4)play(Harp,50,3,7,.107f,-.31f);
            return;
        }
        if(i==0||i==8)play(Kettle,45,0,5,.117f,.05f);
        const bool high=((i/4)&1)==int(answer);
        play(high?Cello:Viola,high?r.third:r.fifth,1,rest?7:12,.105f,high?-.35f:.28f);
        auto melody=[&](int key,int at,int duration,float gain){
            if(key)play(high?Viola:Cello,key-(high?0:12),at,duration,gain,high?.27f:-.25f);
        };
        melody(r.a,0,rest?6:4,.174f);
        if(!rest||i==7)melody(r.b,5,2,.142f);
        if(!rest)melody(r.c,8,5,.159f);
        if(!rest||i==15)play(Harp,r.fifth+12,2,7,.091f,.53f);
        if(i%4==2)play(Harp,r.third+12,7,6,.075f,-.46f);
        if(i>=8&&i<=13){
            play(ShortBow,r.bass+12,0,2,.095f,-.39f);
            play(ShortBow,r.bass+7,6,2,.082f,-.35f);
        }
    }
    void cadence(Scene target){
        // Release ringing notes. A queued attack must never follow the KO.
        for(auto& v:voices)if(v.total){
            if(v.age<=0)v.total=0;
            else if(!v.cut)v.cut=3840;
        }
        active=target;bar=0;cursor=0;finished=false;
        if(target==Scene::Victory){
            strike(Bass,38,0,16,.146f,-.05f);
            strike(Cello,50,0,6,.145f,-.21f);
            strike(Viola,57,5,5,.134f,.22f);
            strike(Viola,62,10,10,.127f,.20f);
            strike(Harp,64,11,6,.071f,.48f);
            strike(Harp,69,14,11,.088f,-.35f);
            strike(Harp,76,17,5,.036f,.27f);
        }else if(target==Scene::Defeat){
            strike(Cello,53,0,4,.097f,-.31f);
            strike(Bass,38,2,8,.086f,-.07f);
            strike(Cello,50,5,7,.072f,.22f);
        }else if(target==Scene::Memory){
            strike(Harp,52,0,1,.038f,.12f);
        }
    }
    void render(std::int16_t* dry,int frames,const Input& in){
        if(!dry||frames<=0)return;
        if(in.scene==Scene::Silent||in.scene==Scene::Ending){
            if(active!=in.scene){reset(seed);active=in.scene;}
            std::fill_n(dry,std::size_t(frames)*2,std::int16_t(0));return;
        }
        if(in.paused){std::fill_n(dry,std::size_t(frames)*2,std::int16_t(0));return;}
        const bool suite=interlude(in.scene),live=playing(in.scene)||suite;
        if(suite&&active!=in.scene)cadence(in.scene);
        else if(!suite&&live&&!playing(active)){
            if(interlude(active))cadence(in.scene);
            else reset(seed);
            pressure=lead=0;themeStart=0;
        }else if(!live&&in.scene!=active)cadence(in.scene);
        for(int i=0;i<frames;++i){
            if(live&&cursor==0){
                if(suite)interludeBar(in.scene);
                else measure(in);
            }
            float left=0,right=0;
            if(!finished){
                for(auto& v:voices)if(v.total)v.mix(left,right);
                ++cursor;
                if(live&&cursor==(suite?12*Step:length(bar))){cursor=0;++bar;}
                if(!live&&cursor>=4*Rate)finished=true;
            }
            *dry++=in.muted?0:std::int16_t(32767*bound(left,-.96f,.96f));
            *dry++=in.muted?0:std::int16_t(32767*bound(right,-.96f,.96f));
        }
    }
};
} // namespace Sand
