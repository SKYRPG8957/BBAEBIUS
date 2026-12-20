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
    v.sold=true;v.position={-2.6f,2,0};h.render();
    assert(!h.has(L"침대")&&h.has(L"경기장으로"));
    v.position={-3.1f,1,0};h.render();
    assert(h.has(L"눕기")&&h.has(L"E"));
    v.stage=V::Recline;h.render();
    assert(h.has(L"SPACE")&&!h.has(L"ENTER")&&h.has(L"취소")&&h.has(L"건너뛰기")&&!h.has(L"금화"));
    for(auto phase:{V::Night,V::Dawn,V::Wake,V::SitUp}){
        v.stage=phase;h.render();
        assert(!h.has(L"금화")&&!h.has(L"구매")&&!h.has(L"취소"));
        assert(h.has(L"건너뛰기")==(phase==V::Night||phase==V::Dawn));
    }
    v.stage=V::Explore;v.rested=true;v.position={-2.6f,2,0};h.render();
    assert(h.has(L"출정")&&!h.has(L"침대"));
    v.rested=false;h.G.series=Sand::Series::Infinite;h.render();
    assert(!v.canRest()&&h.has(L"경기장으로"));
    puts("Bed, cancellation, skip, dawn, departure and endless HUD OK");
}
