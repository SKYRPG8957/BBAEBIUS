#include "../Source/BBAEBIUS/DialogueBank.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <limits>
#include <string>
#include <vector>

using Bank=Sand::DialogueBank;
using Blob=std::vector<std::uint8_t>;
using Frame=std::int16_t;
static_assert(sizeof(Bank)<40000,"Do not cache the PCM or a second bank in the player");

static void set32(Blob& bytes,std::size_t offset,std::uint32_t u){
    for(unsigned j=0;j<4;++j)bytes[offset+j]=std::uint8_t(u>>(j*8));
}
struct Sheet {
    Blob bytes={'B','V','O','1',0x80,0xbb,0,0,0,0,0,0,0,0,0,0};
    unsigned count=0,total=0;
    void append(std::uint32_t id,std::string event,std::string text,unsigned frames=0,
                unsigned priority=50,float cooldown=0,Frame value=12000,std::string speaker=""){
        const auto offset=bytes.size();
        bytes.resize(offset+22);
        set32(bytes,offset,id);set32(bytes,offset+4,priority);
        std::uint32_t bits;
        std::memcpy(&bits,&cooldown,4);
        set32(bytes,offset+8,bits);set32(bytes,offset+12,frames);
        auto string=[&](const std::string& data,unsigned pos){
            bytes[offset+pos]=std::uint8_t(data.size());
            bytes[offset+pos+1]=std::uint8_t(data.size()>>8);
            bytes.insert(bytes.end(),data.begin(),data.end());
        };
        string(event,16);string(speaker,18);string(text,20);
        for(unsigned i=0;i<frames;++i){
            bytes.push_back(std::uint8_t(value));bytes.push_back(std::uint8_t(std::uint16_t(value)>>8));
        }
        total+=frames;
        set32(bytes,8,++count);set32(bytes,12,total);
    }
    bool load(Bank& bank)const{return bank.load(bytes.data(),bytes.size());}
};

static void integrity(){
    Bank b;
    Sheet empty;
    assert(empty.load(b)&&b.count()==0&&!b.active()&&!b.play("none"));
    assert(!b.load(nullptr,16)&&!b.load(empty.bytes.data(),Bank::MaxBytes+1));
    Sheet good;
    good.append(1,"test.a","ready",65,1,0,100,"A");
    good.append(65535,"test.b","중간🎙",0,100,600);
    assert(good.load(b)&&b.play("test.a"));
    b.mix(nullptr,19);
    const auto prior=b.caption();
    for(std::size_t n=0;n<good.bytes.size();++n)
        assert(!b.load(good.bytes.data(),n)&&*b.error());
    auto failAt=[&](std::size_t pos,std::uint32_t bits){
        Sheet bad=good;set32(bad.bytes,pos,bits);
        assert(!bad.load(b)&&*b.error());
    };
    failAt(0,0);failAt(4,44100);failAt(8,2049);failAt(12,66);
    failAt(16,0);failAt(16,65536);failAt(20,0);failAt(20,101);
    for(auto n:{0x7fc00001u,0x7f800000u,0xbf800000u,0x44164000u})failAt(24,n);
    failAt(28,0xffffffffu);failAt(32,48);failAt(32,(64u<<16)|6);failAt(36,512);
    Sheet tail=good;tail.bytes.push_back(0);
    assert(!tail.load(b));
    Sheet dup=good;dup.append(65535,"different","bad");
    assert(!dup.load(b)&&std::string(b.error())=="duplicate-id");
    assert(b.count()==2&&b.caption().id==prior.id&&b.caption().text.data()==prior.text.data());
    assert(b.caption().remaining==prior.remaining);
    for(std::string invalid:{"","\n \t","\xC0\x80","\xE0\x80\x80","\xED\xA0\x80","\xF4\x90\x80\x80",
                             "\xF5\x80\x80\x80","\xC2","\x80","\xE3\x80\x80"}){
        Sheet bad;bad.append(9,"a",invalid);assert(!bad.load(b));
    }
    for(std::string invalid:{"","A","a/b","x ","한"}){
        Sheet bad;bad.append(1,invalid,"good");assert(!bad.load(b));
    }
    Sheet badText;badText.append(1,"a",std::string("a\0b",3),10);
    assert(!badText.load(b));
    Sheet limit;
    limit.append(1,std::string(47,'e'),std::string(511,'x'),0,100,600,0,std::string(63,'z'));
    for(unsigned i=2;i<=Bank::MaxRows;++i)limit.append(i,"v","a");
    assert(limit.load(b)&&!*b.error()&&!b.active()&&b.count()==Bank::MaxRows);
    assert(b.play(std::string(47,'e'))&&b.caption().duration==12.f);
    b.clear();
    assert(!b.count()&&!b.active()&&b.caption().text.empty()&&!b.play("v"));
}

static void selection(){
    Bank b;
    Sheet data;
    data.append(16,"call","a",0,40);
    data.append(42,"call","b",0,40);
    data.append(888,"call","c",0,40);
    data.append(8,"interrupt","high",0,90,.25f);
    data.append(1,"low","back",0,10);
    assert(data.load(b));
    assert(!b.play("unknown")&&b.play("call")&&b.caption().id==16);
    assert(!b.play("call")&&!b.play("low"));
    assert(b.play("interrupt")&&b.caption().id==8);
    assert(!b.play("interrupt",true)&&b.play("low",true));
    b.stop();
    assert(!b.active()&&!b.play("interrupt"));
    b.mix(nullptr,12000,1.f,false,true);
    assert(!b.play("interrupt"));
    b.mix(nullptr,11999,1.f,true);
    assert(!b.play("interrupt"));
    b.mix(nullptr,1);
    assert(b.play("interrupt"));
    b.stop();
    for(unsigned id:{42,888,16,42}){
        assert(b.play("call")&&b.caption().id==id);
        b.mix(nullptr,76800);
        assert(!b.active());
    }
    b.resetScene(true);assert(!b.active()&&b.play("call")&&b.caption().id==888);
    b.resetScene(true);assert(b.play("call")&&b.caption().id==16);
    assert(b.play("interrupt"));
    b.resetScene(true);assert(b.play("interrupt"));
    b.resetScene();
    assert(b.play("call")&&b.caption().id==16);
    b.resetScene();assert(b.play("interrupt"));
    b.resetScene();assert(!b.active()&&b.play("interrupt"));
    Sheet priority;
    priority.append(11,"variants","quiet",0,17);
    priority.append(12,"variants","loud",0,99);
    assert(priority.load(b)&&b.play("variants")&&b.caption().id==12);
    b.stop();assert(b.play("variants")&&b.caption().id==11);
}

static std::vector<Frame> bed(int frames,Frame left=12000,Frame right=-6000){
    std::vector<Frame> out;
    for(int i=0;i<frames;++i){out.push_back(left);out.push_back(right);}
    return out;
}
static void mixing(){
    constexpr int n=4800;
    Sheet sample;
    sample.append(7,"fx.speak","",n);
    sample.append(8,"fx.hot","",n,50,0,32767);
    sample.append(9,"fx.low","",n,50,0,-32768);
    sample.append(10,"fx.tail","가",n,50,0,5000,"검수자");
    sample.append(11,"fx.caption","긴 문장의 자막 길이를 확인하기 위한 넉넉한 자막입니다.");
    Bank b,split;
    assert(sample.load(b)&&sample.load(split)&&b.play("fx.speak")&&split.play("fx.speak"));
    auto full=bed(n+5),parts=full;
    b.mix(full.data(),n+5);
    for(int i=0;i<n+5;){
        const int span=std::min(1+(i*31)%513,n+5-i);
        split.mix(parts.data()+2*i,span);
        i+=span;
    }
    assert(full==parts&&!b.active()&&!split.active());
    assert(full[4000]==21480&&full[4001]==12660&&full[2*n]==12000&&full.back()==-6000);
    assert(b.play("fx.speak"));
    auto half=bed(n);
    b.mix(half.data(),n,.5f);
    assert(half[4000]==16740&&half[4001]==3330);
    for(bool high:{false,true}){
        auto hot=bed(n,high?32767:-32768,high?25000:-25000);
        assert(b.play(high?"fx.hot":"fx.low"));
        b.mix(hot.data(),n);
        const int polarity=high?1:-1;
        assert(hot[4000]*polarity==32766&&hot[4001]*polarity>26000);
        assert(hot[4001]*polarity<hot[4000]*polarity);
    }
    auto unchanged=bed(n);
    const auto initial=unchanged;
    assert(b.play("fx.speak"));
    b.mix(unchanged.data(),n,1.f,false,true);
    assert(b.active()&&b.caption().remaining==b.caption().duration&&unchanged==initial);
    b.mix(unchanged.data(),n,1.f,true,false);
    assert(!b.active()&&unchanged==initial);
    for(float volume:{0.f,-1.f,std::numeric_limits<float>::quiet_NaN()}){
        assert(b.play("fx.speak"));b.mix(unchanged.data(),n,volume);
        assert(!b.active()&&unchanged==initial);
    }
    assert(b.play("fx.tail")&&b.caption().speaker=="검수자");
    b.mix(nullptr,n);
    assert(b.active()&&b.caption().text=="가"&&b.caption().remaining==1.5f);
    b.mix(unchanged.data(),n);
    assert(unchanged==initial);
    b.mix(nullptr,67200);
    assert(!b.active()&&b.play("fx.caption")&&b.caption().duration>2.f);
    b.mix(unchanged.data(),n);
    assert(unchanged==initial&&b.active());
    b.stop();assert(!b.active()&&b.caption().id==0);
}

static void pythonBank(const char* path){
    std::ifstream file(path,std::ios::binary);
    assert(file);
    Blob bytes((std::istreambuf_iterator<char>(file)),std::istreambuf_iterator<char>());
    Bank b;
    assert(b.load(bytes.data(),bytes.size())&&b.count()==3);
    assert(b.play("king.urge")&&b.caption().id==41&&b.caption().speaker=="합성화자");
    assert(b.caption().event=="king.urge"&&b.caption().text=="음소 가, 나");
    const auto* text=reinterpret_cast<const std::uint8_t*>(b.caption().text.data());
    assert(text>=bytes.data()&&text<bytes.data()+bytes.size());
    std::vector<Frame> out(2*8640);
    b.mix(out.data(),8640);
    int peak=0;
    for(int i=0;i<8640;++i){
        assert(out[2*i]==out[2*i+1]);
        peak=std::max(peak,std::abs(int(out[2*i])));
    }
    assert(peak>1000&&peak<25000&&b.active());
    b.stop();
    assert(b.play("king.urge")&&b.caption().id==912);
    assert(b.play("test.subtitle")&&b.caption().id==65535&&b.caption().text=="자막 전용");
    auto plain=bed(512);
    b.mix(plain.data(),512);
    assert(plain==bed(512)&&b.active());
    b.resetScene();
    assert(!b.active()&&b.play("king.urge")&&b.caption().id==41);
    std::printf("Python BVO1 cross-check: %zu bytes, 3 cues, peak %d, UTF-8 and subtitle-only OK\n",bytes.size(),peak);
}

int main(int argc,char** argv){
    integrity();
    selection();
    mixing();
    if(argc==2)pythonBank(argv[1]);
    std::printf("BVO1 integrity, cooldown, priority, captions, ducking and PCM passed, state %zu bytes\n",sizeof(Bank));
}
