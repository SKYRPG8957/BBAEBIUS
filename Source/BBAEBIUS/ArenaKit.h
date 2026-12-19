#pragma once

namespace Sand {
// Local presentation only. Keep the old low equipment flags for existing
// grip, wound and camera code. Never alter the fighter's combat school.
struct ArenaKit {
    static constexpr int Minwoo=6, Count=7, Variants=2;
    static constexpr int pack(int gladiator,int weapon,int variant=0){
        if(gladiator<0||gladiator>=Count||weapon<0||weapon>2||variant<0||variant>=Variants)return 0;
        return ((gladiator+1)<<6)|(variant<<9)|(weapon==1?16:0)|2;
    }
    static constexpr bool active(int gear){return gear>=0&&((gear>>6)&7)>=1&&((gear>>6)&7)<=Count;}
    static constexpr int type(int gear){return active(gear)?((gear>>6)&7)-1:0;}
    static constexpr bool protagonist(int gear){return type(gear)==Minwoo;}
    static constexpr int variant(int gear){return active(gear)?(gear>>9)&1:0;}
    static constexpr bool mace(int gear,int style){return (gear&16)||(!active(gear)&&(style==1||style==4));}
};
} // namespace Sand
