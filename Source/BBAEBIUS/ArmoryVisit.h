#pragma once
#include "Duel.h"
#include "Market.h"
#include "SmithQuote.h"
#include "BbaLanguage.h"

namespace Sand::Shop {
// A visit may contain multiple quotes. Settlement and spending are separate:
// gold is awarded once, while the counter stays open until the player leaves.
struct Visit {
    enum Stage {Explore,Approach,Inspect,Exchange,Handover,Withdraw,Depart,Recline,Night,Dawn,Wake,SitUp};
    enum Cue {Quiet,Foot,Slide,Refuse,Coins,Take,Latch};
    Stage stage=Explore;
    Cue cue=Quiet;
    V position={-3.54f,0,0};
    float yaw=0,pitch=-.115f,pace=0,bob=0;
    // At the counter F leans over the actual tray. Pan from the pommel
    // toward the point without turning the player or affecting purchases.
    float inspectWeight=0,inspectPan=0;
    float detail()const{return ease(inspectWeight);}
    float age=0,elapsed=0,blend=0,reach=0,push=0,lift=0,denial=0,drawBack=1;
    int held=0,display=0,wanted=0;
    bool sold=false,seen=false,catalog=false;
    // Only acquired equipment appears over the smith's workbench. The
    // scenery remembers visibility, never money, ownership or an order.
    static constexpr int SlotCount=6;
    static constexpr int slots[SlotCount]={Armorer::Sword,Armorer::Mace,Armorer::Spear,Armorer::Cuirass,Armorer::Shield,Armorer::Helmet};
    static constexpr float peg(int id){
        return id==Armorer::Sword?-3.72f:id==Armorer::Mace?-3.36f:id==Armorer::Spear?-3.00f:
            id==Armorer::Cuirass?-2.46f:id==Armorer::Shield?-1.83f:id==Armorer::Helmet?-1.23f:-2.44f;
    }
    bool rack=false;
    unsigned rackMask=0;
    int rackId=-1,form=0,pendingForm=0;
    Armorer::Index shown{};
    int hover=Market::NoHit;
    bool supplies=false;
    int supply=0;
    int tab()const{return supplies?Market::PrepTab:Market::page(display);}
    using Result=Armorer::Result;
    Result receipt=Result::Idle;
    float receiptTime=0;
    int spent=0;
    bool shopping()const{return stage==Inspect&&catalog;}
    void clearNote(){receiptTime=0;denial=0;receipt=Result::Idle;spent=0;}
    // A failed temper consumes materials only. This local roll does not
    // advance the combat or climate streams. Resuming the same quote
    // preserves its outcome, including immediately after a failed attempt.
    static int appraisal(const Game& g,const Armorer::Offer& o){
        Dice die;
        die.seed=g.rng.seed^(o.bout*0x9e3779b9u)^(unsigned(o.item+1)*0x85ebca6bu)^
            (unsigned(o.balance)*0x27d4eb2du)^(unsigned(o.tier+1)*997u)^(unsigned(o.form)*41u);
        die.roll();die.roll();return int(100.f*die.roll());
    }
    // Do not turn the input that accepted a weapon into a second visit
    // before the seller has even drawn his hands back.
    bool canSpeak()const{return !sold||(catalog&&elapsed>=.55f);}
    bool prepare(Game& g){
        if(!shopping()||!supplies||bout!=g.boutId||g.phase!=Reward||g.wait<=.85f||
           g.purse.paidBout!=bout||g.trainingPell||g.trainingRack||
           !g.packed.pack(supply,g.purse.gold)){
            denial=1.3f;cue=Refuse;return false;
        }
        denial=0;cue=Coins;return true;
    }
    void show(int id,int model){
        if(!Armorer::item(id)||model<0||model>=Armorer::forms(id))return;
        if(id!=display||model!=form){cue=Slide;clearNote();}
        display=wanted=id;form=pendingForm=model;denial=0;
    }
    int sample()const{return Armorer::shelf(display,form);}
    bool wearing(const Armorer& p,int id,int model)const{
        return p.has(id,model)&&p.model(id)==model&&(!Armorer::primary(id)||p.weapon==id);
    }
    void cycleRack(const Armorer& p){
        if(!stored(rackId))return;
        const int current=shown[rackId];
        for(int step=1;step<Armorer::forms(rackId);++step){
            const int next=(current+step)%Armorer::forms(rackId);
            if(p.has(rackId,next)){shown[rackId]=static_cast<unsigned char>(next);cue=Slide;return;}
        }
    }
    float rackPan=0,rackX=peg(-1);
    bool atRack()const{
        return position.y<-.94f&&position.x>-3.82f&&dir(yaw).y<-.43f&&
            (sold||!atCounter());
    }
    bool stored(int id)const{return Armorer::item(id)&&(rackMask&(1u<<id));}
    void stock(const Armorer& purse){
        rackMask=0;shown=purse.models;
        for(int id:slots)if(purse.tier(id))rackMask|=1u<<id;
    }
    void browseRack(int step){
        int i=0;
        while(i<SlotCount&&slots[i]!=rackId)++i;
        if(i==SlotCount)i=step>0?SlotCount-1:0;
        for(int n=0;n<SlotCount;++n){
            i=(i+(step>0?1:SlotCount-1))%SlotCount;
            if(stored(slots[i])){rackId=slots[i];return;}
        }
        rackId=-1;
    }
    bool visitRack(Armorer& purse,float dt,int tap,int wheel,bool use){
        if(rack){
            if(tap&(Heavy|Back|Aim)){rack=false;cue=Slide;}
            else{
                const int step=!!(tap&(Right|TurnRight))-!!(tap&(Left|TurnLeft))+wheel;
                if(step){const int was=rackId;browseRack(step);if(was!=rackId)cue=Slide;}
                else if(catalog&&(tap&Forward))cycleRack(purse);
                else if(use&&stored(rackId)&&!wearing(purse,rackId,shown[rackId])&&
                        purse.wear(rackId,shown[rackId])){
                    cue=Take;
                }
            }
        }else if(rackPan==0&&((tap&Aim)||(use&&atRack()))){
            stock(purse);rackId=purse.weapon;
            if(!stored(rackId))browseRack(1);
            rackX=peg(rackId);rack=true;bob=0;cue=Slide;
        }else if(rackPan==0)return false;
        rackPan=cap(rackPan+(rack?1.f:-1.f)*dt/.46f);
        rackX+=(peg(rackId)-rackX)*(1.f-expf(-10.f*dt));
        return true;
    }
    // Opt in once the HUD and scene can both present the second page.
    void openCatalog(const Game& g){
        if(catalog)return;
        catalog=true;
        if(stage==Explore&&g.purse.weapon==Armorer::Spear)display=wanted=Armorer::Spear;
        form=pendingForm=g.purse.model(display);
    }
    static bool atLimit(const Armorer& p,int id){
        return p.tier(id)>=Armorer::limit(id);
    }
    void browse(int tap,int step){
        const bool extra=wanted>=Armorer::Shield;
        const int first=extra?Armorer::Shield:Armorer::Sword,count=extra?2:3;
        if(catalog&&(tap&Aim))wanted=extra?Armorer::Sword:Armorer::Shield;
        else if(tap&One)wanted=first;
        else if(tap&Two)wanted=first+1;
        else if(tap&Three)wanted=extra&&catalog?Armorer::Helmet:Armorer::Cuirass;
        else if(catalog){
            // One continuous counter. Q still jumps between the two old shelves.
            if(step>0)wanted=wanted==Armorer::Helmet?Armorer::Sword:wanted==Armorer::Cuirass?Armorer::Shield:wanted+1;
            else wanted=wanted==Armorer::Sword?Armorer::Helmet:wanted==Armorer::Shield?Armorer::Cuirass:wanted-1;
        }else wanted=first+(wanted-first+(step>0?1:count-1))%count;
    }
    unsigned bout=0;
    static float ease(float t){t=cap(t);return t*t*(3-2*t);}
    void begin(const Game& g,int keys){
        *this={};
        bout=g.boutId;held=keys;
        sold=g.purse.boughtBout==bout;stock(g.purse);
        display=wanted=g.purse.mace?1:0;
    }
    bool atCounter()const{
        return position.x>=-2.12f&&fabsf(position.y)<.99f&&
            dot(dir(yaw),(V{-.42f,0,0}-position).unit())>.54f&&fabsf(pitch)<1.06f;
    }
    bool atDoor()const{
        return fabsf(position.x+2.60f)<.83f&&position.y>=1.53f;
    }
    bool lodging=false,rested=false,departed=false;
    void enterRoom(const Game& g){lodging=g.series==Series::Story;}
    bool canRest()const{return lodging&&sold&&!rested;}
    bool atBed()const{
        return position.x<=-2.63f&&position.x>=-3.16f&&position.y>=.34f&&position.y<=1.5f;
    }
    bool resting()const{return stage>=Recline&&stage<=SitUp;}
    static constexpr float LieTime=1.35f,DarkTime=1.72f,DawnTime=1.20f,WakeTime=1.55f;
    float prone()const{
        if(stage==Recline||stage==SitUp)return ease(elapsed/LieTime);
        if(stage==Wake)return 1-ease((elapsed-.45f)/(WakeTime-.45f));
        return resting()?1.f:0.f;
    }
    float night()const{
        if(stage==Recline||stage==SitUp)return ease((elapsed-.44f)/.91f);
        if(stage==Night)return 1;
        return stage==Dawn?1-ease(elapsed/DawnTime):0;
    }
    float fade()const{
        if(stage==Depart)return ease(elapsed/.38f);
        if(stage==Recline||stage==SitUp)return .73f*ease((elapsed-.86f)/.49f);
        if(stage==Night)return .73f+.27f*ease(elapsed/.55f);
        if(stage==Dawn)return 1-.22f*ease(elapsed/DawnTime);
        if(stage==Wake)return .78f*(1-ease(elapsed/.48f));
        return 1-ease(age/.40f);
    }
    // One destination at a time. Return a hint for the HUD, never inject
    // a key into walk(). Angles match the player's input axes even while
    // the short entry camera is settling.
    struct Guide {
        enum Target {Hidden,Arrive,Rest,Exit};
        Target target=Hidden;
        int movement=0;
        const wchar_t* task=nullptr;
        const wchar_t* action=nullptr;
        const wchar_t* saving=nullptr;
        static const wchar_t* keys(int step){
            switch(step){
                case Forward:return L"W    앞으로";
                case Forward|Right:return L"W + D    오른쪽 앞으로";
                case Right:return L"D    오른쪽으로";
                case Back|Right:return L"S + D    오른쪽 뒤로";
                case Back:return L"S    뒤로";
                case Back|Left:return L"S + A    왼쪽 뒤로";
                case Left:return L"A    왼쪽으로";
                case Forward|Left:return L"W + A    왼쪽 앞으로";
            }
            return nullptr;
        }
        template<class Line> void draw(Line line)const{
            if(task)line(task,675,17,false);
            if(action)line(action,713,20,true);
            if(saving)line(saving,752,14,false);
        }
    };
    Guide guide(bool toBed=false)const{
        if(stage!=Explore||rack||rackPan>0)return {};
        const bool bed=toBed&&canRest();
        const auto target=bed?Guide::Rest:Guide::Exit;
        const wchar_t* save=L"Esc    진행 저장";
        if(!sold&&!seen&&!steering&&age<5.75f&&!atDoor()&&!atCounter())
            return {Guide::Arrive,0,L"검투사, 이리 와 봐.  쓸 만한 게 좀 있어.",
                L"창구에서 거래하거나 문으로 바로 나갈 수 있습니다.",save};
        if(bed&&atBed())return {target,0,L"원한다면 여기서 쉬어 가세요.",L"E    침대에 눕기",save};
        if(!bed&&atDoor())return {target,0,rested?L"아침이 밝았습니다.":sold?L"출정 준비가 끝났습니다.":L"구매 없이도 나갈 수 있습니다.",
            rested?L"E    출정":L"E    경기장으로",save};
        V goal=bed?V{-2.915f,.985f,0}:V{-2.60f,1.905f,0};
        // Approach the two collision corners from the clear aisle.
        if(position.x< -3.16f)goal={-2.86f,-.017f,0};
        else if(position.x> -1.73f&&position.y>1.43f)goal={-2.055f,1.37f,0};
        const V to=goal-position,f=dir(yaw);
        const float along=dot(to,f),across=dot(to,f.right());
        // Octants switch at 22.5 degrees from the nearest axis.
        const float threshold=.41421356f*fmaxf(fabsf(along),fabsf(across));
        int step=0;
        if(fabsf(along)>threshold)step|=along>0?Forward:Back;
        if(fabsf(across)>threshold)step|=across>0?Right:Left;
        const wchar_t* task=nullptr;
        if(bed)task=L"침대에서 휴식";
        else if(rested)task=L"출정할 문으로 이동";
        else if(atCounter()&&!sold)task=L"E    말 걸기     ·     구매 없이 나가려면 아래 방향으로 이동";
        else task=L"경기장으로 가는 문";
        return {target,step,task,Guide::keys(step),save};
    }
    struct RestSave {
        unsigned version,bout;
        int state;
        float time;
        V feet;
        float yaw,pitch;
        bool rested;
    };
    RestSave saveRest()const{return {1,bout,int(stage),elapsed,position,yaw,pitch,rested};}
    // Restore after the wallet. Only a settled story visit can own a night.
    bool restoreRest(const Game& g,const RestSave& s,int keys){
        if(g.phase!=Reward||g.series!=Series::Story||!s.bout||s.version!=1||
            s.bout!=g.boutId||g.purse.paidBout!=s.bout||g.purse.boughtBout!=s.bout||
            !(s.time>=0&&s.time<=86400)||!(fabsf(s.yaw)<=Tau)||
            !(s.pitch>=-1.20f&&s.pitch<=.9f)||s.feet.z!=0||
            !(s.feet.x>=-3.92f&&s.feet.x<=-1.355f&&s.feet.y>=-1.52f&&s.feet.y<=2.105f)||
            (s.feet.x< -3.16f&&s.feet.y>.12f)||(s.feet.x> -1.73f&&s.feet.y>1.67f))return false;
        Visit v;v.begin(g,keys);v.enterRoom(g);v.openCatalog(g);
        v.position=s.feet;v.yaw=s.yaw;v.pitch=s.pitch;v.rested=s.rested;v.age=4;v.seen=true;
        if(s.state!=Explore){
            if(s.rested||!v.atBed()||s.state<Recline||s.state>SitUp)return false;
            constexpr float duration[]={LieTime,DarkTime,DawnTime,WakeTime,LieTime};
            if(s.time>duration[s.state-Recline])return false;
            v.stage=Stage(s.state);v.elapsed=s.time;
        }
        *this=v;return true;
    }
    bool hasProduct()const{return !resting()&&!supplies&&lift<1&&
        (!sold||stage==Handover||(catalog&&stage>=Approach&&stage<=Withdraw));}
    float focus()const{return resting()?0.f:rackPan>0?ease(rackPan):blend;}
    // The camera owns the view during rest. Commit the final aim only on wake.
    struct View {
        V eye;
        float bearing,tilt;
        V forward()const{return dir(bearing)*cosf(tilt)+Up*sinf(tilt);}
        View toward(View other,float t)const{
            if(t<=0)return *this;
            if(t>=1)return other;
            const V start=forward(),end=other.forward(),origin=mix(eye,other.eye,t);
            const float d=dot(start,end);
            // Interpolate the actual view ray, so a turn past the zenith
            // cannot spin the visible room around the player's feet.
            const V delta=end.right()-start.right();
            const V nearAxis=start.right()+delta*cap(-dot(start.right(),delta)/fmaxf(.00001f,dot(delta,delta)));
            if(d>-.985f&&d<.9999f&&dot(nearAxis,nearAxis)>.020f){
                const float a=acosf(d);
                const V ray=start*sinf((1-t)*a)+end*sinf(t*a);
                return look(origin,origin+ray);
            }
            return {origin,bearing+t*remainderf(other.bearing-bearing,Tau),tilt+t*(other.tilt-tilt)};
        }
        static View look(V eye,V mark){
            const V d=mark-eye;
            return {eye,atan2f(d.y,d.x),atan2f(d.z,sqrtf(d.x*d.x+d.y*d.y))};
        }
    };
    static constexpr V Pillow{-3.83f,2.01f,.735f},Door{-2.60f,2.48f,1.22f};
    bool steering=false;
    float steerTime=0;
    View walkView()const{return {position+Up*(1.605f+.019f*bob),yaw,pitch};}
    View restView()const{
        const View stand=walkView();
        // The headboard is at +Y. Look down at the quilt first, then
        // roll away from the forge towards the west clerestory.
        const V seat=mix(position,V{-3.47f,1.45f,0},.49f)+Up*1.25f;
        const View lower=View::look(seat,{-3.83f,1.83f,.526f});
        const View ceiling={Pillow,-1.79f,1.364f};
        if(stage==Recline||stage==SitUp){
            // Settle the glance before sitting. Integrate a 60 ms ramp up
            // and 120 ms ramp down instead of snapping the yaw on E.
            const float t=cap(elapsed,0,.365f);
            const float look=(t<.06f?sq(t)/.12f:t<.245f?t-.03f:.275f-sq(.365f-t)/.24f)/.275f;
            const float sit=ease(elapsed/.612f);
            View glance=stand.toward(lower,look);
            glance.eye=mix(stand.eye,seat,sit);
            return glance.toward(ceiling,ease((elapsed-.55f)/(LieTime-.55f)));
        }
        if(stage==Night)return ceiling;
        const View daylight=View::look(Pillow,{-4.365f,1.42f,2.946f});
        if(stage==Dawn)return ceiling.toward(daylight,ease(elapsed/DawnTime));
        // Rise facing the exit. Cancelling instead retraces Recline.
        const View raised=View::look(mix(seat,stand.eye,.57f),Door);
        auto wake=daylight.toward(raised,ease((elapsed-.29f)/.74f));
        return wake.toward(View::look(stand.eye,Door),ease((elapsed-1.03f)/(WakeTime-1.03f)));
    }
    float registerView()const{
        if(!catalog||resting()||stage==Explore||stage==Depart)return 0;
        if(stage==Handover)return 1-ease(elapsed/.55f);
        if(stage==Exchange&&sold)return ease((elapsed-.25f)/.43f);
        return ease(reach);
    }
    View view()const{
        const auto stand=walkView();
        if(resting())return restView();
        if(stage==Explore&&rackPan>0)
            return stand.toward(View::look({rackX,-.49f,2.31f},{rackX,-2.32f,2.34f}),ease(rackPan));
        if(stage==Depart){
            const V near=position+Up*1.59f;
            // Iron ring on Exit.at(-.4,1.142) in ArmorerRoom.
            const V latch={-3,2.405f,1.08f};
            return stand.toward(View::look(mix(near,Door+Up*.34f,.24f),latch),ease(elapsed/.26f));
        }
        if(stage==Explore&&lodging&&!seen&&age<1.12f){
            const View entry={{-3.68f,-1.51f,1.69f},1.006f,-.225f};
            return entry.toward(stand,ease((age-.42f+steerTime*2.5f)/.70f));
        }
        if(blend<=0)return stand;
        // Follow the gift down over the counter as the hands approach.
        // Keep the upper edge of the frame inside the hatch during the lean.
        const auto at=View::look({-1.525f+.343f*push,0,1.655f+.728f*push},
                                 {-.25f-.577f*push,0,1.11f+(display==2?.064f:0)*reach});
        // Pull back to fit the whole weapon. The scene shifts the camera sideways
        // with the visible catalogue without rotating the blade.
        const auto wide=View::look({-2.41f,0,1.745f},{-.25f,0,1.17f+(display==2?.042f:0)});
        const auto normal=stand.toward(at.toward(wide,registerView()),blend);
        if(inspectWeight<=0)return normal;
        const V eye={-.695f,inspectPan-.075f,1.686f};
        const V mark={-.216f,inspectPan,1.117f};
        return normal.toward(View::look(eye,mark),detail());
    }
    V eye()const{return view().eye;}
    V direction()const{return view().forward();}
    // ArenaMode owns the light components and the audio device. Feed
    // absolute weights to the existing room lights and sheltered ambience.
    struct RoomMix {float highWindow,exit,hearth,shelter;};
    RoomMix atmosphere()const{
        const float dark=night();
        const float dawn=stage==Dawn?1-dark:stage==Wake?1-ease(elapsed/WakeTime):0;
        return {155-147*dark+48*dawn,215-203*dark-37*dawn,398-247*dark,
                .84f+.16f*dark-.17f*dawn};
    }
    void walk(float dt,int keys,float dx,float dy){
        if(dx||dy||(keys&(Forward|Back|Left|Right|TurnLeft|TurnRight)))steering=true;
        if(steering)steerTime=fminf(.5f,steerTime+dt);
        yaw=remainderf(yaw+dx+2.1f*dt*(!!(keys&TurnRight)-!!(keys&TurnLeft)),Tau);
        // ArenaMode supplies the duel's positive-down delta. Shop pitch is positive up.
        pitch=cap(pitch-dy,-1.20f,.9f);
        V f=dir(yaw);
        V move=f*float(!!(keys&Forward)-!!(keys&Back))+f.right()*float(!!(keys&Right)-!!(keys&Left));
        V old=position;
        position=position+move.unit()*(dt*(keys&Creep?.93f:2.05f));
        position.x=cap(position.x,-3.92f,-1.355f);
        position.y=cap(position.y,-1.52f,2.105f);
        if(position.x>-1.73f&&position.y>1.67f){
            if(old.x<=-1.73f)position.x=-1.73f;else position.y=1.67f;
        }
        if(position.x< -3.16f&&position.y>.12f){
            if(old.x>=-3.16f)position.x=-3.16f;else position.y=.12f;
        }
        float meters=(position-old).len(),before=pace;
        pace+=meters/.715f;
        if(int(pace)!=int(before))cue=Foot;
        bob+=(meters>.001f?sinf(pace*Tau)-bob:-bob)*cap(dt*16);
    }
    void next(Stage to){
        stage=to;elapsed=0;denial=0;
        // Also handles the QA cut from a fully extended display. A
        // partial camera blend, merchant hand or item must not survive.
        if(to==Recline||to==Depart||to==Explore){
            supplies=false;
            blend=reach=lift=push=bob=0;
            drawBack=1;wanted=display;
        }
    }
    // Return true only after the player used the exit. Settlement happens
    // in Game on victory and each order requires a new input at the counter.
    bool advance(Game& g,float dt,int keys,float dx=0,float dy=0,int wheel=0,int command=Market::NoHit){
        cue=Quiet;
        if(g.phase!=Reward||g.wait<=.85f||g.purse.paidBout!=g.boutId)return false;
        if(bout!=g.boutId)begin(g,keys);
        if(departed||!(dt>0)||!std::isfinite(dt))return false;
        int tap=keys&~held;held=keys;
        bool use=tap&(Shove|ContinueRun|Sand::Light);
        if(shopping()&&command!=Market::NoHit){
            // A click on a row only selects. A fresh click on the order seal pays.
            use=false;
            if(command==Market::Leave)tap=Back;
            else if(command==Market::Buy){keys&=~Dodge;use=true;}
            else if(command>=Market::FirstTab&&command<Market::FirstTab+Market::Tabs){
                const int page=command-Market::FirstTab;
                supplies=page==Market::PrepTab;
                clearNote();
                if(!supplies&&page!=Market::page(display)){
                    const int id=Market::family(page,0);
                    show(id,g.purse.model(id));
                }
            }else if(supplies){
                if(command>=Market::FirstSupply&&command<Market::FirstSupply+BoutSupplies::Count){
                    supply=command-Market::FirstSupply;denial=0;
                }
            }else if(command==Market::Improve){
                if(g.purse.has(display,form)&&!atLimit(g.purse,display)){keys|=Dodge;use=true;}
            }else if(command>=0&&command<Armorer::StockSize){
                const int id=command%Armorer::Count;
                if(Market::page(id)==Market::page(display))show(id,command/Armorer::Count);
            }
        }
        dt=cap(dt,0,.10f);age+=dt;elapsed+=dt;
        denial=fmaxf(0,denial-dt);
        receiptTime=fmaxf(0,receiptTime-dt);
        const bool close=stage==Inspect&&catalog&&hasProduct()&&
            Armorer::primary(display)&&(keys&Guard)&&!use&&
            !(tap&(Left|Right|Back|Heavy|Forward|Aim|One|Two|Three))&&!wheel;
        inspectWeight=cap(inspectWeight+dt*(close?3.35f:-4.6f));
        if(!inspectWeight)inspectPan=0;
        if(close&&std::isfinite(dx))inspectPan=cap(inspectPan+.67f*dx,-.435f,.435f);
        if(stage==Explore){
            if(visitRack(g.purse,dt,tap,wheel,use))return false;
            walk(dt,keys,dx,dy);
            // The merchant rests behind the opening until spoken to.
            if(canRest()&&atBed()&&(tap&Shove)){g.purse.cancel();next(Recline);}
            else if(use&&atDoor()){
                g.purse.cancel();next(Depart);cue=Latch;
            }
            else if(use&&atCounter()&&canSpeak()){
                supplies=false;clearNote();next(Approach);seen=true;cue=Slide;
            }
        }else if(resting()){
            if(stage==Recline&&(tap&(Heavy|Back))){
                stage=SitUp;elapsed=fmaxf(0,elapsed-dt);
            }else if(stage==SitUp){
                elapsed-=2*dt;
                if(elapsed<=0)next(Explore);
            }else if((tap&Jump)&&stage!=Wake){
                next(Wake);
            }else if(stage==Recline&&elapsed>=LieTime)next(Night);
            else if(stage==Night&&elapsed>=DarkTime)next(Dawn);
            else if(stage==Dawn&&elapsed>=DawnTime)next(Wake);
            else if(stage==Wake&&elapsed>=WakeTime){
                const View exitView=restView();
                yaw=exitView.bearing;pitch=exitView.tilt;
                rested=true;next(Explore);
            }
        }else if(stage==Approach){
            blend=ease(elapsed/.58f);
            reach=ease((elapsed-.1f)/.66f);
            if(reach>=1)next(Inspect);
        }else if(stage==Inspect||stage==Exchange){
            const int step=!!(tap&(Right|TurnRight))-!!(tap&(Left|TurnLeft))+wheel;
            if(tap&(Heavy|Back)){
                if(stage==Exchange){wanted=display;pendingForm=form;}
                g.purse.cancel();drawBack=reach;
                next(Withdraw);cue=Slide;
            }else if(shopping()&&supplies){
                if(tap&(One|Two|Three|Four)){
                    supply=(tap&One)?0:(tap&Two)?1:(tap&Three)?2:3;denial=0;
                }else if(step||(tap&Forward)){
                    supply=(supply+BoutSupplies::Count+(step<0?-1:1))%BoutSupplies::Count;
                    denial=0;cue=Slide;
                }else if(use)prepare(g);
            }else if(shopping()&&(tap&Four)){
                show(Armorer::Helmet,g.purse.model(Armorer::Helmet));
            }else if(step||(tap&(One|Two|Three))||(catalog&&(tap&(Aim|Forward)))){
                if(catalog&&(tap&Forward))pendingForm=(pendingForm+1)%Armorer::forms(wanted);
                else {browse(tap,step);pendingForm=g.purse.model(wanted);}
                denial=0;
                if(shopping())show(wanted,pendingForm);
                else if(stage==Inspect&&(display!=wanted||pendingForm!=form)){next(Exchange);cue=Slide;}
            }else if(stage==Inspect&&use){
                auto& p=g.purse;
                p.selected=display;
                const int tier=p.tier(display);
                const bool owned=p.has(display,form);
                if(owned&&!(keys&Dodge)){
                    if(!wearing(p,display,form)&&p.wear(display,form)){
                        clearNote();p.denied=0;cue=Slide;stock(p);
                        receipt=Result::Equipped;receiptTime=1.1f;
                    }
                }else if(catalog){
                    const auto bill=p.offer(bout,display,form);
                    receipt=p.commission(bill,g.upgrades,appraisal(g,bill));
                    spent=bill.balance-p.gold;receiptTime=2.2f;
                    if(receipt==Result::Bought||receipt==Result::Tempered){
                        stock(p);sold=true;cue=Coins;denial=0;
                        // Keep the counter, camera, selection and keyboard
                        // focus in place. A held interaction cannot pay again.
                        if(receipt==Result::Bought)next(Handover);
                    }else{cue=Refuse;denial=receipt==Result::Refused?1.65f:0.f;}
                }else if((!atLimit(p,display)||!owned)&&p.order(bout,display,tier+1,g.upgrades,form)){
                    sold=true;cue=Coins;next(Handover);
                }else{denial=1.65f;cue=Refuse;}
            }
            if(stage==Exchange){
                // Swap behind the wall. Queued browsing never substitutes
                // a product out in the open or accepts a trailing click.
                reach=ease(fabsf(elapsed-.34f)/.34f);
                if(catalog&&lift>=1){
                    push=ease(1-elapsed/.31f);
                    if(elapsed>=.30f){push=0;lift=0;}
                }
                if(elapsed>=.30f&&elapsed<=.4f){display=wanted;form=pendingForm;}
                if(elapsed>=.68f){
                    if(display==wanted&&form==pendingForm)next(Inspect);
                    else elapsed=0;
                }
            }
        }else if(stage==Handover){
            push=ease((elapsed-.12f)/.73f);
            if(!lift&&elapsed>.97f)cue=Take;
            lift=ease((elapsed-.97f)/.55f);
            if(catalog&&(tap&(Heavy|Back))){
                drawBack=reach;next(Withdraw);cue=Slide;
            }else if(catalog&&elapsed>=1.84f){
                g.purse.cancel();wanted=display;pendingForm=form;
                receiptTime=1.95f;next(Exchange);cue=Slide;
            }else if(!catalog&&elapsed>=1.84f){drawBack=1;next(Withdraw);cue=Slide;}
        }else if(stage==Withdraw){
            reach=drawBack*(1-ease(elapsed/.65f));
            blend=1-ease((elapsed-.12f)/.58f);
            if(elapsed>=.70f){g.purse.cancel();stock(g.purse);next(Explore);}
        }
        departed=stage==Depart&&elapsed>=.40f;
        return departed;
    }
};
} // namespace Sand::Shop
