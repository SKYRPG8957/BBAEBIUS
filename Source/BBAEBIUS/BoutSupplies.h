#pragma once

namespace Sand {
// Bought at the counter, packed for one match. Consumables never occupy a
// permanent armoury slot or spend the one equipment order for this visit.
struct BoutSupplies {
    enum Item { Resin, Strap, Wrap, Laces, Count };
    unsigned mask=0;
    static constexpr int price(int i){
        return i==Resin?40:i==Strap?55:i==Wrap?65:i==Laces?80:-1;
    }
    static constexpr bool valid(int i){return i>=0&&i<Count;}
    bool sane()const{return mask<(1u<<Count);}
    bool has(int i)const{return valid(i)&&(mask&(1u<<i));}
    bool pack(int i,int& gold){
        if(!valid(i)||has(i)||gold<price(i))return false;
        mask|=1u<<i;gold-=price(i);
        return true;
    }
    float grip()const{return has(Resin)?.80f:1.f;}
    float guard()const{return has(Strap)?.75f:1.f;}
    float bleed()const{return has(Wrap)?.70f:1.f;}
    float evade()const{return has(Laces)?10.f:14.f;}
};
} // namespace Sand
