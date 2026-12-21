#include "../Source/BBAEBIUS/ArmoryVisit.h"
#include <cassert>
#include <cwchar>
#include <cstdio>
#include <string>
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
    void DrawRect(int,float,float,float,float){}
    std::wstring labels;
    void Text(const FString& s,int,int,int,int){labels+=s+L"\n";}
    void render(){
        labels.clear();
        #include "../Source/BBAEBIUS/ArmoryCaption.inl"
    }
    bool has(const wchar_t* s){return labels.find(s)!=std::wstring::npos;}
};
int main(){
    Hud h;using V=Sand::Shop::Visit;
    auto& v=h.R.Visit;h.G.selectSeries(Sand::Series::Story);
    v.stage=V::Explore;v.rack=true;
    h.render();assert(h.has(L"무 기 고")&&h.has(L"여기에 보관")&&!h.has(L"침대"));
    auto& p=h.G.purse;p.levels[0]=2;p.levels[1]=1;p.equip(1);v.stock(p);v.rackId=0;
    h.render();assert(h.has(L"글라디우스")&&h.has(L"2단계")&&h.has(L"1 / 2")&&!h.has(L"금화"));
    v.rackId=1;h.render();assert(h.has(L"장착 중")&&h.has(L"군용 철퇴")&&!h.has(L"구매"));
    v.rack=false;v.stage=V::Inspect;v.reach=1;v.catalog=v.supplies=true;v.supply=Sand::BoutSupplies::Wrap;
    p.gold=45;v.denial=1;h.render();
    assert(h.has(L"다음 경기에서만 사용")&&h.has(L"출혈 피해   −30%")&&h.has(L"아마포 붕대")&&h.has(L"20개가 부족")&&!h.has(L"군용 철퇴"));
    p.gold=105;assert(h.G.packed.pack(v.supply,p.gold));h.render();
    assert(p.gold==40&&h.has(L"준비 완료")&&!h.has(L"부족합니다")&&!h.has(L"구매 후"));
    v.supplies=false;h.render();assert(!h.has(L"아마포 붕대"));
}
