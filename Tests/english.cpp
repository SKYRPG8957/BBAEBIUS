#include "../Source/BBAEBIUS/PrologueWords.h"
#include "../Source/BBAEBIUS/BossEntrance.h"
#include <cassert>
#include <cstdio>
#include <iterator>

int main(){
    using namespace Sand::Language;
    for(const auto* tag:{L"ko",L"ko-KR",L"KO_KR",L"Ko-kr",L""})assert(!useEnglish(tag));
    for(const auto* tag:{L"en",L"en-US",L"fr",L"zh-Hant-TW",L"kok-IN"})assert(useEnglish(tag));
    const wchar_t* nickname=L"Max_길드_7";
    assert(!english&&authored(nickname)==nickname&&!opening(10)&&!matte(10));
    for(const auto& entry:dialogue)assert(authored(entry.original.data())==entry.original.data());
    english=true;
    std::wstring_view previous{};
    for(const auto& entry:dialogue){
        assert(previous<entry.original);
        previous=entry.original;
        std::wstring_view en=authored(entry.original.data());
        assert(!en.empty()&&en==entry.translation&&en!=entry.original);
        for(auto c:en)assert(c<0xac00||c>0xd7a3);
    }
    for(int school=0;school<=int(Sand::School::Slinger);++school){
        auto title=Sand::BossEntrance::titleFor(Sand::School(school));
        assert(std::wstring_view(authored(title.name))!=title.name);
    }
    assert(authored(nickname)==nickname&&authored(nullptr)==nullptr);
    int end=0;
    for(const auto& beat:vow){
        assert(beat.first>=end&&beat.last>beat.first);
        assert(opening(beat.first/24.)==beat.line);
        assert(opening((beat.last-1)/24.)==beat.line);
        assert(!opening(beat.last/24.));
        if(end)assert(matte(beat.first/24.)&&matte((beat.last-1)/24.));
        end=beat.last;
    }
    assert(!opening(0)&&!opening(540)&&!opening(-1)&&!matte(82));
    english=false;
    assert(!opening(51)&&!matte(51)&&authored(nickname)==nickname);
    std::printf("English: %zu phrases, %zu film cues, all opening schools\n",std::size(dialogue),std::size(vow));
}
