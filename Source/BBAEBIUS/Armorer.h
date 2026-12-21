#pragma once
#include <array>

namespace Sand {
// One ledger per run. ID 3 stays the existing no-purchase command.
// The starter blade and shield are loaned and do not confer ownership.
struct Armorer {
    enum Item { Sword, Mace, Cuirass, Pass, Shield, Spear, Helmet, Count };
    static constexpr int MaxGold=9999999, MaxTier=10000;
    static constexpr int Forms=4, StockSize=Forms*Count;
    static constexpr int forms(int id){return id==Sword||id==Mace||id==Spear?Forms:3;}
    static constexpr int shelf(int id,int model){return id+Count*model;}
    using Index=std::array<unsigned char,Count>;
    struct Save {
        unsigned version=1,paid=0,bought=0;
        int gold=0,earned=0,weapon=-1;
        std::array<int,Count> levels{};
        Index masks{},models{};
    };
    Index masks{},models{};
    int gold=0,earned=0,selected=Pass;
    bool mace=false; // CP01 animation and combat readers
    float denied=0;
    unsigned paidBout=0,boughtBout=0;
    int weapon=-1;
    std::array<int,Count> levels{};

    static bool item(int id){return id>=0&&id<Count&&id!=Pass;}
    static bool primary(int id){return id==Sword||id==Mace||id==Spear;}
    int tier(int id)const{return item(id)?levels[id]:0;}
    int price(int id)const{
        return quote(id,0);
    }
    int model(int id)const{return item(id)?models[id]:0;}
    unsigned owned(int id)const{return tier(id)?(masks[id]?unsigned(masks[id]):1u):0u;}
    bool has(int id,int form)const{return form>=0&&form<forms(id)&&bool(owned(id)&(1u<<form));}
    bool wear(int id,int form){
        if(!has(id,form))return false;
        models[id]=static_cast<unsigned char>(form);
        return !primary(id)||equip(id);
    }
    int quote(int id,int form)const{
        constexpr int priceList[Forms][Count]={{85,145,75,0,95,135,65},
                                             {105,155,70,0,65,150,95},
                                             {90,170,160,0,110,165,150},
                                             {95,100,-1,-1,-1,100,-1}};
        return form>=0&&form<forms(id)&&id>=0&&id<Count?priceList[form][id]:-1;
    }
    bool afford(int id)const{return price(id)>=0&&gold>=price(id);}
    bool equip(int id){
        if(!primary(id)||!tier(id))return false;
        weapon=id;
        mace=id==Mace;
        return true;
    }
    void cancel(){selected=Pass;denied=0;}
    void settle(unsigned bout,int level,bool team){
        if(bout<=paidBout)return;
        paidBout=bout;
        const int progress=level>11?10:level>1?level-1:0;
        earned=100+progress*8+(team?40:0);
        gold=gold>MaxGold-earned?MaxGold:gold+earned;
        cancel();
    }
    // The classic reward shortcut also advances the round. The walk-in
    // shop can instead commission more work with fresh, priced requests.
    bool order(unsigned bout,int id,int wanted,int (&upgrades)[3],int form=0){
        if(boughtBout==bout){denied=1.35f;return false;}
        return deliver(bout,id,wanted,upgrades,form);
    }
    enum class Result { Idle, Refused, Bought, Equipped, Tempered, Failed };
    struct Offer {
        unsigned bout=0;
        int item=-1,form=-1,tier=0,balance=0,price=-1,success=0,fee=0;
        bool improve=false;
    };
    static constexpr int limit(int id){
        return id==Shield?4:id==Helmet?8:MaxTier;
    }
    Offer offer(unsigned bout,int id,int form)const{
        const int rank=tier(id),cost=quote(id,form);
        const bool upgrade=has(id,form);
        const int odds=!upgrade||rank<=1?100:rank==2?85:rank==3?70:rank==4?60:rank==5?50:45;
        return {bout,id,form,rank,gold,cost,odds,odds==100?0:(cost+3)/4,upgrade};
    }
    Result commission(Offer request,int (&upgrades)[3],int roll){
        const auto o=offer(request.bout,request.item,request.form);
        if(!o.bout||o.bout!=paidBout||!item(o.item)||o.price<1||o.price>gold||
           o.tier!=request.tier||o.price!=request.price||o.balance!=request.balance||
           o.improve!=request.improve||o.success!=request.success||o.fee!=request.fee||
           (o.improve&&o.tier>=limit(o.item))||o.tier>=MaxTier||roll<0||roll>=100){
            denied=1.35f;return Result::Refused;
        }
        if(o.improve&&roll>=o.success){
            // Only the material fee is spent. Keep all prior work and the
            // previous loadout, including if this form was not equipped.
            gold-=o.fee;denied=0;
            return Result::Failed;
        }
        if(!deliver(o.bout,o.item,o.tier+1,upgrades,o.form))return Result::Refused;
        return o.improve?Result::Tempered:Result::Bought;
    }
private:
    bool deliver(unsigned bout,int id,int wanted,int (&upgrades)[3],int form){
        const int cost=quote(id,form);
        const bool valid=id==Pass?wanted==0:
            item(id)&&wanted==tier(id)+1&&wanted<=MaxTier;
        if(!bout||paidBout!=bout||!valid||cost<0||gold<cost||(id==Pass&&form!=0)){
            denied=1.35f;return false;
        }
        boughtBout=bout;
        gold-=cost;
        if(id!=Pass){
            masks[id]=static_cast<unsigned char>(owned(id)|(1u<<form));
            models[id]=static_cast<unsigned char>(form);
            levels[id]=wanted;
            if(primary(id)){equip(id);++upgrades[0];}
            else if(id==Cuirass)++upgrades[1];
        }
        denied=0;
        return true;
    }
public:
    // The original reward controls explicitly advance one tier per victory.
    bool buy(unsigned bout,int (&upgrades)[3]){
        return order(bout,selected,selected==Pass?0:tier(selected)+1,upgrades);
    }
    Save save()const{
        Save data{3,paidBout,boughtBout,gold,earned,weapon,levels,masks,models};
        for(int id=0;id<Count;++id)data.masks[id]=static_cast<unsigned char>(owned(id));
        return data;
    }
    bool restore(const Save& data,unsigned currentBout,int (&upgrades)[3]){
        if((data.version<1||data.version>3)||data.paid>currentBout||data.bought>data.paid||
           data.gold<0||data.gold>MaxGold||data.earned<0||data.earned>220||
           data.levels[Pass]!=0)return false;
        int total=0;
        for(int n:data.levels){
            if(n<0||n>MaxTier)return false;
            total+=n;
        }
        if((data.version<3&&unsigned(total)>data.bought)||(total&&!data.bought))return false;
        const int arms=data.levels[Sword]+data.levels[Mace]+data.levels[Spear];
        Armorer next;
        next.levels=data.levels;
        if(data.version>=2){
            for(int id=0;id<Count;++id){
                const int mask=data.masks[id],form=data.models[id];
                const int copies=(mask&1)+((mask>>1)&1)+((mask>>2)&1)+((mask>>3)&1);
                if(form>=forms(id)||mask>=(1<<forms(id))||copies>next.tier(id))return false;
                if(next.tier(id)?!(mask&(1<<form)):bool(mask||form))return false;
            }
            next.masks=data.masks;next.models=data.models;
        }
        if(arms?!next.equip(data.weapon):data.weapon!=-1)return false;
        next.gold=data.gold;next.earned=data.earned;
        next.paidBout=data.paid;next.boughtBout=data.bought;
        *this=next;
        upgrades[0]=arms;
        upgrades[1]=tier(Cuirass);
        // upgrades[2] belongs to the campaign, not to the merchant.
        return true;
    }
};
} // namespace Sand
