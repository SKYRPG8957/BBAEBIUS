#pragma once
#include <cstdint>

namespace Sand::Custom {
// Wire names are fixed length UTF-16 with canonical zero padding. No formatting
// tags, bidi control codes, layout escapes, split surrogates or console text.
struct Alias {
    static constexpr int Limit=8;
    std::uint16_t units[Limit]{};
    static constexpr bool accepts(unsigned c) {
        return (c>='0'&&c<='9')||(c>='A'&&c<='Z')||(c>='a'&&c<='z')||c=='_'||
               (c>=0xac00&&c<=0xd7a3);
    }
    bool valid()const{
        bool end=false;
        for(auto c:units){
            if(!c)end=true;
            else if(end||!accepts(c))return false;
        }
        return true;
    }
};

// A class trades durability against impact. Its weapon is always chosen
// separately so even two bans cannot make any class unavailable.
struct Champion {
    int health;
    int impact;
    int plate;
};
inline constexpr Champion Champions[]={{100,100,0},{91,110,0},{95,105,0},{108,93,0},{94,96,12},{102,98,0},{100,104,0}};
// Preserve the first six IDs on the wire. The protagonist leads the display list.
inline constexpr int Minwoo=6;
inline constexpr int ChampionCount=int(sizeof(Champions)/sizeof(Champions[0])),VariantCount=2;
constexpr bool validLoadout(int hero,int variant){
    return hero>=0&&hero<ChampionCount&&variant>=0&&variant<VariantCount;
}
} // namespace Sand::Custom
