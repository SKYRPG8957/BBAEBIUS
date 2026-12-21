#pragma once
#include "Armorer.h"
#include "BoutSupplies.h"

namespace Sand::Shop {
// Shared by the canvas and the pointer. Everything is in the centred 1440 x 810 frame.
struct Market {
    using A=Armorer;
    static constexpr int PrepTab=3,Tabs=4;
    enum { NoHit=-1, Buy=A::StockSize, Improve, Leave, FirstTab, FirstSupply=FirstTab+Tabs };
    struct Rect {
        float x,y,w,h;
        bool contains(float mx,float my)const{
            return mx>=x-w*.5f&&mx<x+w*.5f&&my>=y-h*.5f&&my<y+h*.5f;
        }
    };
    static constexpr int page(int item){
        return item==A::Helmet?2:item==A::Shield||item==A::Cuirass?1:0;
    }
    static constexpr int count(int tab){return 3-tab;}
    static constexpr int family(int tab,int col){
        return tab==2?A::Helmet:tab==1?(col?A::Shield:A::Cuirass):
            col==0?A::Sword:col==1?A::Mace:A::Spear;
    }
    static constexpr Rect tab(int i){return {139.f+i*172.f,134,168,60};}
    static constexpr Rect service(int i){return {396,239.f+i*87.f,686,81};}
    static constexpr Rect cell(int tabIndex,int col,int row){
        const float width=690.f/count(tabIndex);
        return {53+(col+.5f)*width,249.f+row*(tabIndex?111.f:87.f),width-12,tabIndex?97.f:79.f};
    }
    static constexpr Rect Order{1112,654,340,58},Upgrade{1112,714,340,48},Back{144,735,186,50};
    static int hit(int item,float x,float y,bool supplies=false){
        for(int i=0;i<Tabs;++i)if(tab(i).contains(x,y))return FirstTab+i;
        if(supplies){
            for(int i=0;i<BoutSupplies::Count;++i)if(service(i).contains(x,y))return FirstSupply+i;
            return Order.contains(x,y)?Buy:Back.contains(x,y)?Leave:NoHit;
        }
        const int t=page(item);
        for(int col=0;col<count(t);++col){
            const int id=family(t,col);
            for(int form=0;form<A::forms(id);++form)
                if(cell(t,col,form).contains(x,y))return A::shelf(id,form);
        }
        if(Order.contains(x,y))return Buy;
        if(Upgrade.contains(x,y))return Improve;
        return Back.contains(x,y)?Leave:NoHit;
    }
    static int pointer(int item,float x,float y,float w,float h,bool supplies=false){
        if(!(w>0&&h>0))return NoHit;
        const float s=w/1440<h/810?w/1440:h/810;
        return hit(item,720+(x-.5f*w)/s,405+(y-.5f*h)/s,supplies);
    }
};
} // namespace Sand::Shop
