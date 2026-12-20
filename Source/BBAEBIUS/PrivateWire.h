#pragma once
#include "PrivateRoom.h"
#include "PrivateBattle.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace Sand::Custom {
enum class Fault:unsigned char {
    None, Closed, Timeout, Version, WrongCode, Full, Busy, Kicked, BadAddress, Bind, Connect, Overload, Stale, Malformed
};

namespace Wire {
using Byte=unsigned char;
using Bytes=std::vector<Byte>;
constexpr int Version=4, Port=27816, Discovery=27817, Header=6, MaxBody=16384, MaxBacklog=65536;
constexpr int Buttons=Sand::Forward|Back|Left|Right|Light|Heavy|Guard|Dodge|Shove|Creep|Crouch|Jump|TurnLeft|TurnRight|PassGrip;
enum class Op:Byte {Hello=1,Action,Input,Pulse,Room,Frame,Notice,Reject};
inline void put16(Byte* p,unsigned n){p[0]=Byte(n);p[1]=Byte(n>>8);}
inline void put32(Byte* p,unsigned n){put16(p,n);put16(p+2,n>>16);}
inline unsigned u16(const Byte* p){return unsigned(p[0])|(unsigned(p[1])<<8);}
inline unsigned u32(const Byte* p){return u16(p)|(u16(p+2)<<16);}
inline bool validPort(unsigned n){return n>0&&n<=65535;}

// A numerical endpoint only. Clipboard text never enters console/URL handling.
struct Invite {
    unsigned ip=0,port=Port,pin=0;
    static bool parse(const char* s,Invite& out,bool needCode=true){
        if(!s)return false;
        auto number=[&](unsigned maxDigits,unsigned maxValue,unsigned& result,int exact=0){
            unsigned count=0,value=0;
            while(*s>='0'&&*s<='9'){
                if(++count>maxDigits)return false;
                value=value*10+unsigned(*s++-'0');
            }
            result=value;
            return count>0&&(!exact||count==unsigned(exact))&&value<=maxValue;
        };
        Invite temp;
        for(int i=0;i<4;++i){
            unsigned part=0;
            if(!number(3,255,part)||(i!=3&&*s++!='.'))return false;
            if(!i&&(part==0||part>=224))return false;
            temp.ip=(temp.ip<<8)|part;
        }
        if(*s==':'){
            ++s;
            if(!number(5,65535,temp.port)||!validPort(temp.port))return false;
        }
        if(*s=='#'){
            ++s;
            if(!number(6,999999,temp.pin,6)||temp.pin<100000)return false;
        }else if(needCode)return false;
        if(*s)return false;
        out=temp;
        return true;
    }
};

// Two bounded byte streams per socket. recv and send may split ANY field,
// including a packet header. No allocation uses an untrusted declared length.
struct Stream {
    Bytes bytes;
    int offset=0;
    int size()const{return int(bytes.size())-offset;}
    const Byte* data()const{return bytes.data()+offset;}
    void pop(int n){
        offset+=n;
        if(offset==int(bytes.size())){bytes.clear();offset=0;}
    }
    bool append(const Byte* p,int n){
        if(n<=0||!p||n>MaxBacklog-size())return false;
        if(offset>0&&int(bytes.size())+n>MaxBacklog){
            bytes.erase(bytes.begin(),bytes.begin()+offset);
            offset=0;
        }
        bytes.insert(bytes.end(),p,p+n);
        return true;
    }
    bool send(Op what,const Byte* p=nullptr,int n=0){
        if(n<0||n>MaxBody||size()+Header+n>MaxBacklog||(n&&!p))return false;
        Byte head[Header]={'B','R',Version,Byte(what),0,0};
        put16(head+4,unsigned(n));
        return append(head,Header)&&(!n||append(p,n));
    }
    template<class Receiver> Fault parse(Receiver&& receiver){
        int budget=160;
        while(size()>=Header){
            const Byte* head=data();
            if(head[0]!='B'||head[1]!='R'||head[2]!=Version)return Fault::Version;
            int n=int(u16(head+4));
            if(n>MaxBody||--budget<0)return Fault::Malformed;
            if(size()<Header+n)break;
            Fault fault=receiver(Op(head[3]),head+Header,n);
            pop(Header+n);
            if(fault!=Fault::None)return fault;
        }
        return Fault::None;
    }
};

constexpr int NameBytes=Alias::Limit*2, IdentityBytes=NameBytes+1;
constexpr int RoomBytes=16+MaxPlayers*(1+IdentityBytes), InputBytes=18;
inline void writeName(Byte* p,const Alias& name){
    for(int i=0;i<Alias::Limit;++i)put16(p+2*i,name.units[i]);
}
inline bool readName(const Byte* p,Alias& name){
    Alias temp;
    for(int i=0;i<Alias::Limit;++i)temp.units[i]=std::uint16_t(u16(p+2*i));
    if(!temp.valid())return false;
    name=temp;return true;
}
inline unsigned mask(const Room& room){
    unsigned result=0;
    for(int i=0;i<MaxPlayers;++i)if(room.seats[i].present)result|=1u<<i;
    return result;
}
inline void writeRoom(Byte* p,const Room& r,int slot,unsigned revision){
    p[0]=Byte(slot);p[1]=Byte(r.stage);p[2]=Byte(r.weather);p[3]=Byte(r.limit);
    p[4]=Byte(r.winner+1);p[5]=Byte(r.bans);
    put32(p+6,r.round);put16(p+10,unsigned(std::lround(cap(r.countdown,0,3)*1000.f)));
    put32(p+12,revision);
    for(int i=0;i<MaxPlayers;++i){
        const Seat& s=r.seats[i];
        Byte* profile=p+16+MaxPlayers+IdentityBytes*i;
        profile[0]=s.present?Byte(s.hero|(s.variant<<3)):0;
        writeName(profile+1,s.present?s.alias:Alias{});
        p[16+i]=s.present?Byte(1|(s.team<<1)|(s.weapon<<2)|(s.ready?16:0)):0;
    }
}
inline bool readRoom(const Byte* p,int n,Room& dest,int& slot,unsigned& revision){
    if(n!=RoomBytes||p[0]>=MaxPlayers||p[1]>Byte(Stage::Loading)||p[2]>2||
       p[3]<1||p[3]>TeamSize||p[4]>3||p[5]>=7||u16(p+10)>3000)return false;
    Room r;
    r.stage=Stage(p[1]);r.weather=p[2];r.limit=p[3];r.winner=int(p[4])-1;r.bans=p[5];
    r.round=u32(p+6);r.countdown=float(u16(p+10))/1000.f;
    if((r.stage==Stage::Results)!=(r.winner>=0)||
       (r.stage!=Stage::Countdown&&r.countdown>0))return false;
    for(int i=0;i<MaxPlayers;++i){
        Byte b=p[16+i];
        const Byte* profile=p+16+MaxPlayers+IdentityBytes*i;
        const int hero=profile[0]&7,variant=profile[0]>>3;
        Alias alias;
        if(!validLoadout(hero,variant)||!readName(profile+1,alias))return false;
        if(!b){
            if(profile[0]||alias.units[0])return false;
            continue;
        }
        if(!(b&1)||b>31||!r.allowed((b>>2)&3))return false;
        r.seats[i]={true,bool(b&16),(b>>1)&1,(b>>2)&3,hero,variant,alias};
    }
    if(!r.seats[0].present||!r.seats[p[0]].present||r.count(0)>r.limit||r.count(1)>r.limit)return false;
    dest=r;slot=p[0];revision=u32(p+12);
    return true;
}
inline Input clean(Input in){
    in.keys&=Buttons;
    if(in.cancel){in.keys=0;in.returnOf=0;}
    if(in.firstPerson)in.freeLook=false;
    in.yaw=std::isfinite(in.yaw)?std::remainder(in.yaw,Tau):0;
    in.elevation=std::isfinite(in.elevation)?cap(in.elevation,-1.5f,1.5f):0;
    if(unsigned(in.line)>unsigned(BladeLine::Last))in.line=BladeLine::Free;
    return in;
}
inline void writeInput(Byte* p,const Input& in,unsigned round){
    const Input sample=clean(in);
    put32(p,round);put32(p+4,unsigned(sample.keys));
    put16(p+8,unsigned(std::lround((sample.yaw+Tau*.5f)*10000.f)));
    put16(p+10,unsigned(std::lround((sample.elevation+1.5f)*10000.f)));
    put32(p+14,sample.returnOf);
    p[12]=Byte(sample.line);p[13]=Byte((sample.freeLook?1:0)|(sample.firstPerson?2:0)|(sample.cancel?4:0));
}
inline bool readInput(const Byte* p,int n,Input& in){
    if(n!=InputBytes||(u32(p+4)&~unsigned(Buttons))||u16(p+8)>62832||u16(p+10)>30000||
       p[12]>Byte(BladeLine::Last)||p[13]>7||(p[13]&3)==3)return false;
    in.keys=int(u32(p+4));in.yaw=float(u16(p+8))*.0001f-Tau*.5f;
    in.elevation=float(u16(p+10))*.0001f-1.5f;
    in.line=BladeLine(p[12]);in.freeLook=bool(p[13]&1);
    in.firstPerson=bool(p[13]&2);in.cancel=bool(p[13]&4);
    in.returnOf=in.cancel?0:u32(p+14);
    if(in.cancel)in.keys=0;
    return true;
}
} // namespace Wire
} // namespace Sand::Custom
