#pragma once
#include "PrivateIdentity.h"

namespace Sand::Custom {
// Dubeolsik editor. Only a complete syllable ever occupies an Alias unit.
// The local preview can append getPending() without putting jamo on the wire.
class NameEntry {
    struct Join { int first,second,result; };
    static constexpr Join vowels[]={
        {8,0,9},{8,1,10},{8,20,11},{13,4,14},{13,5,15},{13,20,16},{18,20,19}
    };
    static constexpr Join tails[]={
        {1,19,3},{4,22,5},{4,27,6},{8,1,9},{8,16,10},{8,17,11},
        {8,19,12},{8,25,13},{8,26,14},{8,27,15},{17,19,18}
    };
    static constexpr int finalFor[]={1,2,4,7,0,8,16,17,0,19,20,21,22,0,23,24,25,26,27};
    int slot=-1,lead=-1,vowel=-1,tail=0;
    int count()const{
        int n=0;
        while(n<Alias::Limit&&text.units[n])++n;
        return n;
    }
    void update(){
        text.units[slot]=std::uint16_t(0xac00+(lead*21+vowel)*28+tail);
    }
    void consonant(int next){
        const int end=finalFor[next];
        if(vowel>=0&&end){
            if(!tail){tail=end;update();return;}
            for(const auto& pair:tails)if(tail==pair.first&&end==pair.second){
                tail=pair.result;update();return;
            }
        }
        const int n=count();
        if(n==Alias::Limit)return;
        finish();
        slot=n;lead=next;
    }
    void medial(int next){
        if(lead<0)return;
        if(vowel<0){vowel=next;update();return;}
        if(!tail){
            for(const auto& pair:vowels)if(vowel==pair.first&&next==pair.second){
                vowel=pair.result;update();return;
            }
            return;
        }
        // Re-syllabify the last final consonant. At capacity leave the
        // entire former syllable intact rather than losing its final.
        if(slot+1>=Alias::Limit)return;
        int keep=0,carry=tail;
        for(const auto& pair:tails)if(pair.result==tail){
            keep=pair.first;carry=pair.second;break;
        }
        for(int nextLead=0;nextLead<19;++nextLead)if(finalFor[nextLead]==carry){
            tail=keep;update();
            ++slot;lead=nextLead;vowel=next;tail=0;update();
            return;
        }
    }
public:
    Alias text{};
    bool korean=false;
    void finish(){slot=lead=vowel=-1;tail=0;}
    void toggle(){finish();korean=!korean;}
    void clear(){finish();text={};}
    void assign(Alias value){
        if(!value.valid())return;
        finish();text=value;
    }
    std::uint16_t getPending()const{
        static constexpr std::uint16_t visible[]={
            0x3131,0x3132,0x3134,0x3137,0x3138,0x3139,0x3141,0x3142,0x3143,
            0x3145,0x3146,0x3147,0x3148,0x3149,0x314a,0x314b,0x314c,0x314d,0x314e
        };
        return lead>=0&&vowel<0?visible[lead]:0;
    }
    void type(char ascii){
        if(ascii==' '){finish();return;}
        if(!Alias::accepts(static_cast<unsigned char>(ascii)))return;
        if(!korean||ascii=='_'||(ascii>='0'&&ascii<='9')){
            const int n=count();
            if(n<Alias::Limit){finish();text.units[n]=std::uint16_t(ascii);}
            return;
        }
        if(ascii>='A'&&ascii<='Z'&&ascii!='R'&&ascii!='E'&&ascii!='Q'&&
           ascii!='T'&&ascii!='W'&&ascii!='O'&&ascii!='P')ascii=char(ascii-'A'+'a');
        constexpr char first[]="rRseEfaqQtTdwWczxvg";
        constexpr char middle[]="koiOjpuPh...yn...bm.l";
        for(int i=0;i<19;++i)if(first[i]==ascii){consonant(i);return;}
        for(int i=0;i<21;++i)if(middle[i]==ascii){medial(i);return;}
    }
    void erase(){
        if(slot<0){
            const int n=count();
            if(n)text.units[n-1]=0;
            return;
        }
        if(tail){
            int rest=0;
            for(const auto& pair:tails)if(pair.result==tail)rest=pair.first;
            tail=rest;update();return;
        }
        if(vowel<0){finish();return;}
        for(const auto& pair:vowels)if(pair.result==vowel){
            vowel=pair.first;update();return;
        }
        text.units[slot]=0;vowel=-1;
    }
};
} // namespace Sand::Custom
