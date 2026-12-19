#include "../Source/BBAEBIUS/PrivateName.h"
#include <cassert>
#include <cstdio>

using namespace Sand::Custom;

static void keys(NameEntry& n,const char* input){
    while(*input){n.type(*input++);assert(n.text.valid());}
}
static void expect(const NameEntry& n,const char16_t* wanted,unsigned pending=0){
    assert(n.text.valid()&&n.getPending()==pending);
    for(int i=0;i<Alias::Limit;++i){
        assert(n.text.units[i]==*wanted);
        if(*wanted)++wanted;
    }
    assert(!*wanted);
}

static void allSyllables(){
    constexpr char first[]="rRseEfaqQtTdwWczxvg";
    constexpr const char* middle[]={
        "k","o","i","O","j","p","u","P","h","hk","ho","hl","y","n","nj","np","nl","b","m","ml","l"
    };
    constexpr const char* ending[]={
        "","r","R","rt","s","sw","sg","e","f","fr","fa","fq","ft","fx",
        "fv","fg","a","q","qt","t","T","d","w","c","z","x","v","g"
    };
    NameEntry n;
    n.toggle();
    unsigned point=0xac00;
    for(int lead=0;lead<19;++lead)for(auto vowel:middle)for(auto tail:ending){
        n.clear();n.type(first[lead]);
        assert(n.getPending()>=0x3131&&n.getPending()<=0x314e&&!n.text.units[0]);
        keys(n,vowel);keys(n,tail);
        assert(!n.getPending()&&n.text.units[0]==point&&n.text.units[1]==0);
        n.finish();
        assert(n.text.units[0]==point++);
        n.erase();expect(n,u"");
    }
    assert(point==0xd7a4);
    // All 27 possible finals before a new vowel, including the eleven
    // split clusters. The next syllable starts with the right consonant.
    constexpr int keep[]={0,0,0,1,0,4,4,0,0,8,8,8,8,8,8,8,0,0,17,0,0,0,0,0,0,0,0,0};
    constexpr char16_t carry[]=u" 가까사나자하다라가마바사타파하마바사사싸아자차카타파하";
    for(int t=1;t<28;++t){
        n.clear();keys(n,"rk");keys(n,ending[t]);n.type('k');
        assert(n.text.units[0]==0xac00+keep[t]&&n.text.units[1]==carry[t]&&!n.text.units[2]);
    }
}

int main(){
    NameEntry n;
    keys(n,"A_b 9!@#");expect(n,u"A_b9");
    n.toggle();n.type('q');expect(n,u"A_b9",0x3142);
    n.toggle();expect(n,u"A_b9");n.type('Y');expect(n,u"A_b9Y");
    n.toggle();n.clear();assert(n.korean);
    keys(n,"qoql dntm");expect(n,u"배비우스");
    n.clear();keys(n,"qoqldntm");expect(n,u"배비우스");
    n.clear();keys(n,"dkssudgktpdy");expect(n,u"안녕하세요");
    n.clear();keys(n,"RkEkQkTkWk");expect(n,u"까따빠싸짜");
    n.clear();keys(n,"rOrP");expect(n,u"걔계");
    n.clear();keys(n,"rhkghlgnlgml");expect(n,u"과회휘희");
    n.clear();keys(n,"rksk");expect(n,u"가나");
    n.erase();expect(n,u"가",0x3134);
    n.erase();expect(n,u"가");
    n.clear();keys(n,"rkqt");expect(n,u"값");
    n.erase();expect(n,u"갑");n.erase();expect(n,u"가");
    n.erase();expect(n,u"",0x3131);n.erase();n.erase();expect(n,u"");
    keys(n,"rhk");expect(n,u"과");
    n.erase();expect(n,u"고");n.erase();expect(n,u"",0x3131);
    n.clear();keys(n,"ekfrk");expect(n,u"달가");
    n.clear();keys(n,"1234567rkqt");expect(n,u"1234567값");
    keys(n,"kq_B9");expect(n,u"1234567값");
    n.erase();expect(n,u"1234567갑");
    n.finish();n.erase();expect(n,u"1234567");
    n.type('r');expect(n,u"1234567",0x3131);
    n.type('7');expect(n,u"12345677");
    n.clear();keys(n,"rks_2");expect(n,u"간_2");
    Alias paste{{0xbc30,0xbe44,0xc6b0,0xc2a4,'_', '3'}};
    n.type('r');n.assign(paste);expect(n,u"배비우스_3");
    n.assign(Alias{{'a',0,'b'}});n.assign(Alias{{0xd800}});
    n.assign(Alias{{0x3131}});n.assign(Alias{{'<'}});
    expect(n,u"배비우스_3");
    n.clear();
    for(int i=0;i<256;++i){n.type(char(i));assert(n.text.valid());}
    allSyllables();
    std::puts("All 11172 Hangul syllables, 27 final splits, shifted keys, erase, mode, paste and eight-unit limit passed");
}
