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
    static constexpr Rect tab(int i){return {108.f+i*126.f,128,124,52};}
    static constexpr Rect service(int i){return {297,222.f+i*116.f,510,107};}
    static constexpr Rect cell(int tabIndex,int col,int row){
        // One order book, grouped by weapon or armour family. This keeps
        // the smith and the actual item on the right of the counter visible.
        const float step=tabIndex==2?108.f:tabIndex==1?77.f:39.f;
        return {297,173.f+step*(row+.5f)+col*(step*(tabIndex?3:4)+13.f),510,step};
    }
    static constexpr Rect Order{1214,658,314,57},Upgrade{1214,725,314,54},Back{124,742,164,56};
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
