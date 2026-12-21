#include "../Source/BBAEBIUS/ArmoryVisit.h"
#include <cassert>
#include <cwchar>
#include <cstdio>
#include <string>
#include <vector>
#define TEXT(s) L##s
using TCHAR=wchar_t;
struct FString:std::wstring {
    FString(const wchar_t* s):std::wstring(s){}
    template<class... Args>static FString Printf(std::wstring fmt,Args... args){
        size_t pos=0;
        while((pos=fmt.find(L"%s",pos))!=std::wstring::npos)fmt.replace(pos,2,L"%ls");
        wchar_t buf[256]={};int n=swprintf(buf,256,fmt.c_str(),args...);
        assert(n>=0&&n<256);return buf;
    }
};
struct Hud {
    struct {Sand::Shop::Visit Visit;bool InArmory(){return true;}} R;
    Sand::Game G;
    int W=1440,H=810,Paper=0,Gold=1,Ash=2;
    int C(float,float,float,float){return 0;}
    int shading=0,previous=0,upper=0,panels=0;
    void DrawRect(int,float x,float y,float w,float depth){
        if(depth>=H)return; // black transition belongs to the room
        assert(x>=0&&w>0&&x+w<=W&&y>=0&&depth>0&&y+depth<=H);
        if(w<W){
            assert(R.Visit.stage==Sand::Shop::Visit::Inspect&&y>=100&&y+depth<=770);
            ++panels;return;
        }
        assert(x==0);
        if(y<H*.3f){++upper;return;}
        if(shading)assert(previous==y);
        ++shading;previous=int(y+depth);
        assert(y>=H*.6f&&previous==y+depth);
    }
    std::wstring labels;
    void Text(const FString& s,int,int,int,int){labels+=s+L"\n";}
    void render(){
        labels.clear();shading=previous=upper=panels=0;
        #include "../Source/BBAEBIUS/ArmoryCaption.inl"
    }
    bool has(const wchar_t* s){return labels.find(s)!=std::wstring::npos;}
};
int main(){
    Hud h;auto& v=h.R.Visit;auto& p=h.G.purse;
    h.render();assert(v.catalog&&h.upper==64&&h.previous==h.H);
    v.stage=Sand::Shop::Visit::Inspect;
    for(int id:{0,1,2,4,5,6}){
        v.display=id;h.render();assert(h.shading==64&&h.previous==h.H&&!h.upper);
        assert(h.has((std::to_wstring(p.price(id))+L" 금화").c_str()));
        assert(!h.has(L"무기 상점")&&!h.has(L"다음 결투"));
        assert(h.panels>=9&&h.has(L"대장간")&&h.has(L"투구 상점")&&h.has(L"E   구매")&&h.has(std::to_wstring(p.price(id)).c_str()));
        if(id==4)assert(h.has(L"방패"));
        if(id==5)assert(h.has(L"창")&&h.has(L"날개창")&&h.has(L"청동 구철퇴"));
        if(id==6)assert(h.has(L"철제 반투구")&&h.has(L"중장 면갑투구"));
    }
    v.display=5;v.denial=1;h.render();assert(h.has(L"135개"));
    v.denial=0;p.levels[5]=1;h.render();assert(h.has(L"무료")&&h.has(L"강화"));
    p.equip(5);h.render();assert(h.has(L"장착 중")&&!h.has(L"구매"));
    p.levels[4]=4;v.display=4;h.render();assert(h.has(L"최대")&&!h.has(L"Shift")&&h.has(L"막기 소모량"));
    p.paidBout=h.G.boutId;p.gold=500;p.levels[5]=2;v.display=5;h.render();
    assert(h.has(L"강화  2 → 3단계")&&h.has(L"85%")&&h.has(L"재료비 34 금화"));
    assert(h.has(L"찌르기")&&h.has(L"→")&&h.has(L"Shift + E"));
    v.display=3;h.render();assert(!h.has(L"구매"));
    v.stage=Sand::Shop::Visit::Handover;v.display=1;
    h.render();assert(h.has(L"손잡이")&&!h.has(L"구매"));
    v.stage=Sand::Shop::Visit::Approach;
    h.render();assert(h.has(L"뭘 찾나")&&!h.has(L"거래"));
    puts("6 price labels, free and active states, denial, cap, pass OK");
}
