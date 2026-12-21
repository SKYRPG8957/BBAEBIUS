#pragma once
#include "ArenaBus.h"
#include "BoutDialogue.h"
#include "ArmoryVisit.h"
#include "StoryEntrance.h"
#include "Terraces.h"

namespace Sand {
// Map authored actions to stable keys, independent of take names, language
// and speaker. A missing key is silent. Dialogue never advances the scene.
struct SceneVoices : ArenaBus {
    using Shot=StoryEntrance::Shot;
    using ShopVisit=Shop::Visit;
    using Reaction=Spectacle::Reaction;
    unsigned lastEvent=0;
    bool fled=false,spent[2]{},sold=false;
    int lastShop=-1,shownItem=-1;
    bool askPending=false,pitchPending=false;
    unsigned said=0,swings[2]{};
    float nextVoice=0;
    bool rolling=false,bolt=false;
    using Lines=BoutDialogue;
    using Role=Lines::Role;
    int lastCampaign=-1,lastMatch=0,stageBoss=0,heroBlocks=0,rivalBlocks=0;
    int merchantVisits=0,sameZone=0,previousZone=-1;
    unsigned moraleSerial=0,startedAgainst=0;
    unsigned long long played=0;
    bool welcomed=false,retry=false,hadSwing=false,ensnared=false;
    bool champion=false,storyFinal=false,spared=false;
    bool rematch=false,pendingWinner=false;
    float jeeredUntil=0;
    float visitNext=0,netFreeUntil=0;
    unsigned triedBoss=0;
    unsigned visits[NoonLength+1]{};
    int gateLevel=1;
    bool mountedIntro=false;
    static bool able(const Fighter& f){return f.hp>0&&!f.headLost&&!f.trauma.falling()&&!f.prone();}
    bool first(int bit,bool condition,const char* key){
        const auto mask=1ull<<bit;
        if(!condition||(played&mask)||!line(key))return false;
        played|=mask;return true;
    }
    bool phrase(const Game& g,bool attack){
        const auto part=Lines::role(stageBoss);
        const auto& p=g.a;
        const auto& f=g.b;
        const float range=g.distance(),t=g.roundTime;
        const bool safe=range>3.6f&&!p.swing&&!f.swing;
        if(!able(p)||!able(f))return false;
        if(safe&&t>.55f&&t<3.9f&&!g.a.mounted&&!p.touchSerial&&!f.touchSerial){
            if(first(0,true,Lines::meet(g,retry)))return true;
        }
        if(part==Role::Last){
            if(first(1,safe&&t>5.8f,"final.urn")||
               first(2,safe&&t>11.5f,"final.home")||
               first(3,t>15&&range>2.9f,"final.far")||
               first(4,g.climate.bolt>0,"final.storm")||
               first(5,f.hp<f.maxHp*.55f&&p.hp>0,"final.call"))return true;
        }
        if(part==Role::Hilarus){
            if(first(7,t<netFreeUntil,"net.free"))return true;
        }
        if(part==Role::Marcus){
            if(first(8,p.block&&t>4,"mentor.guard")||first(9,range<1.95f,"mentor.close")||
               first(10,dot(p.face,f.face)>.38f&&range<4.6f,"mentor.far"))return true;
        }
        if(part==Role::Celadus){
            if(first(11,range<2.15f&&t>3,"show.close")||first(12,safe&&t>8,"show.far"))return true;
        }
        if(part==Role::Urbicus&&first(13,p.injury[Leg]>.15f&&p.lastSide==0,"scout.leg"))return true;
        if(part==Role::Flamma&&first(14,p.block&&p.hasShield()&&!heroBlocks,"hammer.guard"))return true;
        if(first(15,p.mounted&&!g.b.mounted&&range<5.5f,"rival.rider")||
           first(16,g.b.bleed>.15f&&g.a.bleed>.15f,"hero.blood")||
           first(17,range<1.9f&&dot(p.face,f.face)>.3f,"crowd.flank")||
           first(18,p.gear.weaponBroken||f.gear.weaponBroken,"crowd.weapon")||
           first(19,!p.block&&p.canBlock()&&f.swing>.38f&&range<f.reach()+.4f,"crowd.guard")||
           first(20,sameZone>=3&&safe,"coach.repeat")||
           first(21,p.hp<p.maxHp*.6f&&p.canBlock()&&safe&&!heroBlocks&&g.level<=3,"coach.guard")||
           first(22,t>15&&safe&&g.contacts==0&&g.hits==0,"crowd.bet")||
           first(23,t>21&&range<1.4f&&!attack,"round.space")||
           first(24,p.rightArmInjury>.32f&&!p.gear.weaponBroken&&range<3,"rival.coach")||
           first(25,g.b.lastZone==Arm&&g.b.hitAge<2.7f&&g.b.injury[Arm]>.28f&&!g.b.severed,"hero.wrist"))
            return true;
        if(first(26,g.boutId>0&&t>9&&safe,"rival.dare"))return true;
        if(first(27,(played&(1ull<<26))&&range<4&&t>13,"hero.answer"))return true;
        if(first(28,(played&(1ull<<27))&&t>17&&range<4.8f,"rival.reply"))return true;
        return false;
    }
    // Only the current reaction can speak. A missed cue is never queued
    // across a new swing, victim, knockout or scene.
    void exchange(const Game& g){
        const bool strikeA=g.a.swingSerial!=swings[0]&&g.a.swing>0;
        const bool strikeB=g.b.swingSerial!=swings[1]&&g.b.swing>0;
        swings[0]=g.a.swingSerial;swings[1]=g.b.swingSerial;
        if(strikeA){
            sameZone=g.a.target==previousZone?sameZone+1:1;
            previousZone=g.a.target;startedAgainst=g.b.touchSerial;
        }
        const bool missed=hadSwing&&!g.a.swing&&g.a.cool>0&&g.b.touchSerial==startedAgainst&&
            !g.a.stun&&!g.a.broken&&!g.a.mounted;
        hadSwing=g.a.swing>0;
        const bool evade=!rolling&&g.a.dodge>0;
        const bool lightning=!bolt&&g.climate.bolt>0;
        if(ensnared&&!g.a.root)netFreeUntil=g.roundTime+1.25f;
        ensnared=g.a.root>0;rolling=g.a.dodge>0;bolt=g.climate.bolt>0;
        if(space!=Space::Fight||input.paused||g.phase!=Fight||king()||
           g.a.hp<=0||g.a.headLost||g.b.hp<=0||g.b.headLost||
           g.contacts||g.deflections||g.blocks)return;
        if(g.nerve.changes!=moraleSerial&&g.nerve.age>.12f){
            const bool fold=g.nerve.move==DuelNerve::Move::Fold;
            const bool flee=g.nerve.move==DuelNerve::Move::Flee;
            const bool bark=voices.active()&&voices.caption().event=="rival.hit";
            // A pain sound at contact used to consume the escape cue even
            // though the higher priority sound was still playing. Wait for
            // it to finish, or let a sustained reaction replace its tail.
            const bool tail=bark&&(fold||flee)&&g.nerve.age>.68f;
            if(!voices.active()||tail||(fold&&!bark)){
                moraleSerial=g.nerve.changes;
                // The mentor's farewell opens the next gate. He cannot say it
                // while still able to get up and continue this bout.
                if(line(fold?"rival.plead":Lines::nerves(g),fold||tail)){
                    nextVoice=g.time+3.35f;return;
                }
            }
        }
        if(voices.active()||g.time<nextVoice||g.nerve.move==DuelNerve::Move::Fold)return;
        auto once=[&](unsigned flag,bool on,const char* key){
            if(!on||(said&flag)||!line(key))return false;
            said|=flag;return true;
        };
        if(once(1,g.a.hp<g.a.maxHp*.16f,"hero.last")||
           once(2,g.a.warmth<89.f,"hero.cold")||
           once(4,g.a.bleed>.95f,"hero.bleed")||
           once(8,g.a.mounted,"ride.mount")||
           once(16,g.a.mounted&&g.a.speed>4.5f,"ride.run")||
           once(32,g.a.mounted&&g.a.speed>5.f&&g.elapsed>12.f,"crowd.ride")||
           once(64,g.a.prone()&&!g.a.mounted,"crowd.fall")||
           once(128,lightning,stageBoss==18?"final.storm":"crowd.storm")||
           once(256,stageBoss&&Lines::role(stageBoss)==Role::Hilarus&&g.b.trauma.falling(),"net.trip")||
           once(512,stageBoss&&g.a.root>0&&Lines::role(stageBoss)==Role::Hilarus,"net.caught")||
           once(1024,jeeredUntil>g.roundTime,"hero.jeered")){
            nextVoice=g.time+4.25f;return;
        }
        if((strikeA&&choice(Lines::swing(g,true),g.a.move==Thrust?"hero.thrust":"hero.strike"))||
           (strikeB&&choice(Lines::swing(g,false),"rival.strike"))||
           (evade&&line("hero.evade"))||(missed&&line("hero.whiff"))||phrase(g,strikeA||strikeB))
            nextVoice=g.time+3.5f;
    }
    float farewell(double time)const{
        if(space!=Space::Epilogue)return 0;
        const auto cue=voices.caption().event;
        const double start=cue=="ending.summit"?.52:cue=="ending.ash"?3.39:
                           cue=="ending.wind"?6.16:cue=="ending.sorry"?18.73:-1;
        return start<0?0:voices.articulation(float(time-start));
    }
    void finale(bool won,double time){
        if(!won||space!=Space::Epilogue||input.paused)return;
        // Use absolute film time. Skipped cues are never replayed together.
        const int frame=time<.52?0:time<3.39?1:time<6.16?2:time<9.1?3:time<17.45?4:time<18.73?5:time<20.68?6:7;
        static constexpr const char* keys[]={"","ending.summit","ending.ash","ending.wind","","","ending.sorry",""};
        // He's already at the top. Match the greeting and farewell to the
        // urn shots, leaving a half beat before the wind turns.
        cut(frame,keys[frame],frame==1?293u:frame==2?298u:0u);
    }
    static Space classify(const Game& g,bool title,const StoryEntrance& arrival,bool boss,bool ending,bool lodge){
        if(ending)return Space::Epilogue;
        if(title)return Space::Title;
        if(arrival.active())return arrival.court()?Space::Contract:Space::Arrival;
        if(boss)return Space::Boss;
        if(lodge)return Space::Lodge;
        if(g.phase!=Fight)return Space::Result;
        return g.entry.holding()?Space::Gate:Space::Fight;
    }
    void begin(const Game& g,Space s,bool paused,bool muted,int musicGain,int speechGain){
        const bool change=!initialized||bout!=g.boutId||space!=s;
        if(change){
            pendingWinner=false;
            fled=g.mount.fled;spent[0]=spent[1]=sold=false;
            lastShop=shownItem=-1;askPending=pitchPending=false;merchantVisits=0;visitNext=0;
            stageBoss=Lines::boss(g);gateLevel=g.level;mountedIntro=g.card.teams();
            rematch=false;
            if(s==Space::Boss&&stageBoss){
                const unsigned bit=1u<<stageBoss;
                rematch=(triedBoss&bit)!=0;
                triedBoss|=bit;
                ++visits[stageBoss];
            }
            if(s==Space::Fight){
                retry=lastCampaign==int(g.series)&&lastMatch==g.level;
                lastCampaign=int(g.series);lastMatch=g.level;
            }
            said=0;played=0;nextVoice=g.time;rolling=g.a.dodge>0;bolt=g.climate.bolt>0;
            swings[0]=g.a.swingSerial;swings[1]=g.b.swingSerial;
            hadSwing=false;ensnared=false;moraleSerial=g.nerve.changes;startedAgainst=g.b.touchSerial;
            heroBlocks=rivalBlocks=sameZone=0;previousZone=-1;netFreeUntil=jeeredUntil=0;
            spared=g.b.trauma.ending==Condition::Incapacitated&&!g.b.headLost;
            champion=g.phase==Champion;storyFinal=champion&&g.longStory();
        }
        context(g,s,paused,muted,musicGain,speechGain);
        if(!paused&&s==Space::Title&&!welcomed&&voices.count()){
            line("title.welcome");welcomed=true;
        }
        if(!paused&&s==Space::Gate&&step<0){
            step=(!g.playerView||g.entry.moving)?1:0;
            if(!g.playerView||g.entry.moving||!line("gate.call"))line("intro.gate");
        }else if(!paused&&s==Space::Gate&&step==0&&g.entry.moving){
            step=1;if(!voices.active())line("intro.gate");
        }
        if(!paused&&change&&s==Space::Fight&&g.series==Series::Story&&g.level==1&&
           !retry&&!g.roundTime&&!g.a.swing&&!g.b.swing&&!g.entry.enabled)
            line("story.start");
        // Use the same bank as live combat. Room changes swap the score,
        // without taking ownership of speech, crowd, horn or hit effects.
        switch(s){
        case Space::Title:input.scene=Cue::TitlePage;break;
        case Space::Contract:input.scene=Cue::Court;break;
        case Space::Arrival:case Space::Gate:input.scene=Cue::Procession;break;
        case Space::Boss:input.scene=Cue::Challenge;break;
        case Space::Lodge:input.scene=Cue::Armory;break;
        case Space::Epilogue:input.scene=g.phase==Champion?Cue::Summit:Cue::Lament;break;
        default:break;
        }
    }
    bool choice(std::string_view key,std::string_view fallback){
        return line(key)||line(fallback);
    }
    void entrance(Shot which){
        if(space!=Space::Contract&&space!=Space::Arrival)return;
        const char* cue="";
        switch(which){
            case Shot::King:cue="intro.king";break;
            case Shot::Oath:cue="intro.oath";break;
            case Shot::Prepare:
                cue=gateLevel<=1||gateLevel%5==3?"intro.prepare":
                    gateLevel%2?"intro.gate":"gate.call";break;
            case Shot::Horn:
                // The gate cue can have a longer subtitle than its 48 kHz take.
                // The horn is mixed separately. Let the caption finish.
                if(step==int(Shot::Prepare)&&voices.caption().duration>StoryEntrance::Call-StoryEntrance::Chamber){
                    step=int(which);return;
                }
                break;
            case Shot::Rival:cue="intro.rival";break;
            case Shot::Minwoo:cue="intro.minwoo";break;
            case Shot::Centre:cue="round.center";break;
            default:break;
        }
        cut(int(which),cue);
    }
    void introduce(int level){
        if(space!=Space::Boss||step==level||input.paused)return;
        step=level;
        if(!stageBoss&&level==gateLevel){
            if(mountedIntro&&line("rival.rider"))return;
            choice("rival.dare","intro.rival");return;
        }
        // Alternate the herald's call with different takes by this
        // character. Never let an endless wave index select a named boss.
        if(rematch&&visits[stageBoss]%3==2&&line(Lines::herald(stageBoss)))return;
        if(rematch&&visits[stageBoss]%3==0){
            const char* extra=stageBoss==2?"mentor.open":stageBoss==4?"show.open":
                stageBoss==6?"scout.far":stageBoss==8?"boss.13":stageBoss==11?"hammer.open":
                stageBoss==13?"boss.08":stageBoss==16?"boss.06":"final.open";
            if(line(extra))return;
        }
        const char* role=nullptr;
        switch(level){
            case 2:role="boss.02";break;
            case 4:role="boss.04";break;
            case 6:role="boss.06";break;
            case 8:role="boss.08";break;
            case 11:role="boss.11";break;
            case 13:role="boss.13";break;
            case 16:role="boss.16";break;
            case 18:role="boss.18";break;
        }
        if(!role||!line(role))line("boss.announce");
    }
    void merchant(const ShopVisit& v,const Armorer* purse=nullptr){
        if(v.rack||v.rackPan>0)return;
        if(space!=Space::Lodge||input.paused)return;
        const bool changed=lastShop!=int(v.stage);
        const int product=Armorer::shelf(v.display,v.form);
        lastShop=int(v.stage);
        if(purse&&v.stage==ShopVisit::Explore&&changed&&v.guide().target==ShopVisit::Guide::Arrive)
            line("shop.arrive",true);
        // These lines apply to the visit, independent of the selected item.
        // Let their audio and subtitle finish while the player browses.
        const auto speaking=voices.caption().event;
        const bool welcome=speaking=="shop.arrive"||speaking=="shop.greet"||
            speaking=="shop.origin"||speaking=="shop.written"||speaking=="shop.ask";
        if(v.stage==ShopVisit::Approach&&changed){
            askPending=pitchPending=purse!=nullptr;shownItem=product;
            ++merchantVisits;
            const auto greeting=merchantVisits>1?"shop.written":lastMatch==1?"shop.origin":"shop.greet";
            if(!welcome&&!line(greeting,true))line("shop.greet",true);
            visitNext=v.age+4.2f;
        }
        if(v.stage==ShopVisit::Withdraw&&v.sold&&
           (speaking=="shop.sale"||speaking.substr(0,10)=="shop.sale."))return;
        if(v.stage==ShopVisit::Withdraw||v.stage==ShopVisit::Depart){
            askPending=pitchPending=false;voices.stop();return;
        }
        if(v.resting()){
            if(changed&&v.stage==ShopVisit::Recline){
                voices.stop();first(33,true,"shop.rest");
            }
            return;
        }
        if(v.supplies&&v.stage==ShopVisit::Inspect){
            // Supplies are independent of the weapon order. Do not latch
            // sold, or quote a price from the weapon hidden below this tab.
            if(shownItem>=0){
                shownItem=-1;pitchPending=askPending=false;
                if(!welcome&&speaking.substr(0,9)!="shop.sale")voices.stop();
            }
            if(v.cue==ShopVisit::Coins&&speaking!="shop.sale"){
                voices.stop();line("shop.sale",true);
            }
            return;
        }
        const bool valid=purse&&Armorer::item(v.display);
        if(v.cue==ShopVisit::Coins&&(!sold||v.receipt==Armorer::Result::Bought||
                                         v.receipt==Armorer::Result::Tempered)){
            // A temper is not a second handover. Keep a line in progress
            // and let the hammer, receipt and coins confirm the work.
            if(v.receipt==Armorer::Result::Tempered){
                askPending=pitchPending=false;shownItem=product;
                if(speaking.substr(0,11)=="shop.short."||speaking=="shop.insufficient")voices.stop();
                return;
            }
            // The existing fitting line mentions adjusting straps and fits both helmets and cuirasses.
            static constexpr const char* sale[]={"shop.sale.0","shop.sale.1","shop.sale.2","","shop.sale.4","shop.sale.5","shop.sale.2"};
            static_assert(sizeof(sale)/sizeof(*sale)==Armorer::Count);
            // Never defer the confirmation or speak a stale offer after payment.
            askPending=pitchPending=false;shownItem=product;sold=true;visitNext=v.age+6.f;
            if(speaking.substr(0,9)=="shop.sale")return;
            voices.stop();
            if(!valid||!line(sale[v.display],true))line("shop.sale",true);
            return;
        }
        if(purse&&v.stage==ShopVisit::Exchange){
            if(v.catalog&&v.sold&&product==shownItem)return;
            if(!welcome)voices.stop();
            pitchPending=true;return;
        }
        if(v.cue==ShopVisit::Refuse&&v.stage==ShopVisit::Inspect){
            askPending=pitchPending=false;shownItem=product;
            const int need=purse&&valid?purse->quote(v.display,v.form)-purse->gold:0;
            if(v.receipt==Armorer::Result::Failed||(purse&&need<=0))return;
            const char* key=nullptr;
            switch(need){
                case 1:key="shop.short.1";break;
                case 2:key="shop.short.2";break;
                case 5:key="shop.short.5";break;
                case 11:key="shop.short.11";break;
                case 12:key="shop.short.12";break;
                case 22:key="shop.short.22";break;
                case 32:key="shop.short.32";break;
                case 35:key="shop.short.35";break;
                case 45:key="shop.short.45";break;
            }
            // Repeated interact taps refresh the UI, not the same recording.
            if(speaking==(key?key:"shop.insufficient"))return;
            voices.stop();
            if(!key||!line(key,true))line("shop.insufficient",true);
            return;
        }
        if(purse&&v.stage==ShopVisit::Inspect&&product!=shownItem){
            const bool familyChanged=shownItem<0||shownItem%Armorer::Count!=v.display;
            shownItem=product;
            // A catalog change never goes through Exchange. Cancel only a
            // price or description that is no longer true of the selection.
            const bool price=speaking.substr(0,11)=="shop.short."||speaking=="shop.insufficient";
            if(price||(!welcome&&familyChanged&&
               (speaking.substr(0,11)=="shop.pitch."||speaking=="shop.helm")))voices.stop();
            pitchPending|=familyChanged||price;
            return;
        }
        if(voices.active())return;
        if(askPending&&(v.stage==ShopVisit::Approach||v.stage==ShopVisit::Inspect)){askPending=false;if(line("shop.ask"))return;}
        if(valid&&pitchPending&&v.stage==ShopVisit::Inspect){
            static constexpr const char* pitch[]={"shop.pitch.0","shop.pitch.1","shop.pitch.2","","shop.pitch.4","shop.pitch.5","shop.helm"};
            static_assert(sizeof(pitch)/sizeof(*pitch)==Armorer::Count);
            pitchPending=false;if(line(pitch[v.display]))return;
        }
        if(voices.active()||v.age<visitNext)return;
        if(v.stage==ShopVisit::Inspect&&v.elapsed>1.05f){
            const bool sword=v.display==Armorer::Sword,plate=v.display==Armorer::Cuirass;
            if(first(34,sword,"shop.sword")||first(35,plate,"shop.armor"))visitNext=v.age+5.f;
        }else if(v.stage==ShopVisit::Explore&&v.elapsed>2.4f){
            if(first(37,!v.seen&&lastMatch>5,"shop.steps")||first(38,sold,"shop.water"))visitNext=v.age+5.f;
        }
    }
    void contact(const Game& g){
        if(space!=Space::Fight||input.paused||king())return;
        if(g.mount.fled&&!fled){fled=true;line("horse.flee");return;}
        if(g.deflections){
            const bool hero=(g.deflections&1)!=0;
            if(!line(hero?"hero.parry":"rival.parry"))choice(hero?"hero.guard":"rival.guard","combat.parry");
            return;
        }
        if(g.contacts&~g.blocks){
            const bool hero=(g.contacts&~g.blocks&1)!=0;
            const auto& f=hero?g.a:g.b;
            if(f.hp<=0||f.headLost||f.mounted)return;
            static constexpr const char* injured[2][4]={
                {"hero.chest","hero.arm","hero.leg","hero.head"},
                {"rival.chest","rival.arm","rival.leg","rival.head"}
            };
            const int z=f.lastZone;
            // Prioritise specific limb cues. Never turn a severed limb into
            // an instruction to stand on it. A spoken answer is one channel.
            const char* specific=Lines::wound(g,hero);
            if(f.severed&&z==Arm)line(hero?"hero.hit":"rival.arm");
            else if(z==Leg&&(f.legLost||f.ankle))line(hero?"hero.hit":"rival.leg");
            else if(!line(specific)&&(z<0||z>3||!line(injured[hero?0:1][z])))
                line(hero?"hero.hit":"rival.hit");
        }else if(g.blocks){
            const bool hero=(g.blocks&1)!=0;
            const int count=hero?++heroBlocks:++rivalBlocks;
            if(!line(Lines::guard(g,hero,count)))choice(hero?"hero.guard":"rival.guard","combat.block");
        }else for(int i=0;i<2;++i){
            const auto& f=i?g.b:g.a;
            if(f.breath>42)spent[i]=false;
            if(!spent[i]&&f.breath<16&&f.hp>0&&!f.headLost){
                spent[i]=true;
                if(line(i?"rival.spent":"hero.spent"))break;
            }
        }
    }
    float parting(const Game& g){
        if(input.paused||space!=Space::Result||g.b.hp>0||g.a.hp<=0||g.b.headLost)return 0;
        const auto source=Lines::role(stageBoss);
        const auto& last=g.b.touch(g.b.touchSerial);
        const bool point=last.serial?last.action==Thrust:g.a.move==Thrust;
        const char* key=nullptr;
        // A concession already has its own recording on the victory beat.
        if(spared&&(source==Role::Marcus||storyFinal))return 0;
        if(source==Role::Marcus&&point)key="mentor.last";
        if(source==Role::Celadus)key="show.last";
        if(source==Role::Hilarus)key="net.last";
        if(source==Role::Flamma)key="hammer.last";
        if(!key&&g.b.lastZone==Arm)key="rival.arm";
        if(!key&&g.b.lastZone==Leg)key="rival.leg";
        if(!key)key=spared||g.boutId%4==1?"rival.plead":"rival.wounded";
        if(!line(key,true)&&!line("rival.wounded",true))return 0;
        return voices.caption().duration;
    }
    template<class Landing>
    void audience(const Spectacle& c,Landing&& playStone,bool deferWinner=false){
        if(input.paused)return;
        Spectacle::Event e;
        while(c.next(lastEvent,e)){
            if(e.bout!=bout)continue;
            if(e.kind==Reaction::Landing){playStone(e);continue;}
            if(space==Space::Result){
                if(e.kind==Reaction::Victory)pendingWinner=true;
                else if(e.kind==Reaction::Defeat)choice("result.defeat","crowd.jeer");
                continue;
            }
            if(space!=Space::Fight||king())continue;
            switch(e.kind){
                case Reaction::King:urge(e.line);break;
                case Reaction::Jeer:line("crowd.jeer");jeeredUntil=e.at+5.5f;break;
                case Reaction::Counter:choice("crowd.counter","crowd.cheer");break;
                case Reaction::Streak:
                    if(!c.activeFlowers||!line("crowd.flower"))choice("crowd.streak","crowd.cheer");
                    break;
                case Reaction::Stone:line("crowd.throw");break;
                default:break;
            }
        }
        // Drain the event ring and keep the live stand reaction. Only the
        // spoken verdict waits for the fall, even across a pause.
        if(space==Space::Result&&pendingWinner&&!deferWinner){
            pendingWinner=false;
            const char* key=spared&&Lines::role(stageBoss)==Role::Marcus?"mentor.yield":
                storyFinal&&spared?"final.yield":
                champion?"champion":bout%3==0?"hero.win":"result.victory";
            if(!line(key))choice("result.victory","crowd.cheer");
        }
    }
};
}
