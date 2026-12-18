#pragma once
#include "ArenaBus.h"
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
    int lastShop=-1;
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
        if(!initialized||bout!=g.boutId||space!=s){
            fled=g.mount.fled;spent[0]=spent[1]=sold=false;
            lastShop=-1;
        }
        context(g,s,paused,muted,musicGain,speechGain);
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
            case Shot::Prepare:cue="intro.prepare";break;
            case Shot::Rival:cue="intro.rival";break;
            case Shot::Minwoo:cue="intro.minwoo";break;
            default:break;
        }
        cut(int(which),cue);
    }
    void introduce(int level){
        if(space!=Space::Boss||step==level||input.paused)return;
        step=level;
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
    void merchant(const ShopVisit& v){
        if(space!=Space::Lodge||input.paused)return;
        const bool changed=lastShop!=int(v.stage);
        lastShop=int(v.stage);
        if(v.stage==ShopVisit::Approach&&changed)line("shop.greet",true);
        if(v.stage==ShopVisit::Withdraw||v.resting()){voices.stop();return;}
        if(v.cue==ShopVisit::Coins&&!sold){line("shop.sale",true);sold=true;}
        if(v.cue==ShopVisit::Refuse&&v.stage==ShopVisit::Inspect)line("shop.insufficient",true);
    }
    void contact(const Game& g){
        if(space!=Space::Fight||input.paused||king())return;
        if(g.mount.fled&&!fled){fled=true;line("horse.flee");return;}
        if(g.deflections){line("combat.parry");return;}
        if(g.contacts&~g.blocks){
            const bool hero=(g.contacts&~g.blocks&1)!=0;
            const auto& f=hero?g.a:g.b;
            if(f.hp<=0||f.headLost||f.mounted)return;
            static constexpr const char* injured[2][4]={
                {"hero.chest","hero.arm","hero.leg","hero.head"},
                {"rival.chest","rival.arm","rival.leg","rival.head"}
            };
            const int z=f.lastZone;
            if(z<0||z>3||!line(injured[hero?0:1][z]))line(hero?"hero.hit":"rival.hit");
        }else if(g.blocks)line("combat.block");
        else for(int i=0;i<2;++i){
            const auto& f=i?g.b:g.a;
            if(f.breath>42)spent[i]=false;
            if(!spent[i]&&f.breath<16&&f.hp>0&&!f.headLost){
                spent[i]=true;
                if(line(i?"rival.spent":"hero.spent"))break;
            }
        }
    }
    template<class Landing>
    void audience(const Spectacle& c,Landing&& playStone){
        if(input.paused)return;
        Spectacle::Event e;
        while(c.next(lastEvent,e)){
            if(e.bout!=bout)continue;
            if(e.kind==Reaction::Landing){playStone(e);continue;}
            if(space==Space::Result){
                if(e.kind==Reaction::Victory)choice("result.victory","crowd.cheer");
                else if(e.kind==Reaction::Defeat)choice("result.defeat","crowd.jeer");
                continue;
            }
            if(space!=Space::Fight||king())continue;
            switch(e.kind){
                case Reaction::King:urge(e.line);break;
                case Reaction::Jeer:line("crowd.jeer");break;
                case Reaction::Counter:choice("crowd.counter","crowd.cheer");break;
                case Reaction::Streak:choice("crowd.streak","crowd.cheer");break;
                case Reaction::Stone:line("crowd.throw");break;
                default:break;
            }
        }
    }
};
}
