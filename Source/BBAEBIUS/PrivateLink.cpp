#include "PrivateLink.h"
#include "IPAddress.h"
#include "SocketSubsystem.h"
#include "Sockets.h"
#include "Misc/Guid.h"
#include "HAL/Runnable.h"
#include "HAL/RunnableThread.h"
#include "HAL/PlatformProcess.h"
#include "Misc/ScopeLock.h"

namespace RoomSocket {
constexpr uint32 Local=0x7f000001;
constexpr int BeaconBytes=18;
static bool PrivateAddress(uint32 Ip){
    return (Ip>>24)==10||(Ip>>24)==127||(Ip>>20)==0xac1||(Ip>>16)==0xc0a8||
           (Ip>>16)==0xa9fe||(Ip>>22)==0x191;
}
static TSharedRef<FInternetAddr> Endpoint(ISocketSubsystem* Api,uint32 Ip,int Port){
    auto EndpointAddr=Api->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
    if(Ip==0)EndpointAddr->SetAnyAddress();
    else if(Ip==0xffffffffu)EndpointAddr->SetBroadcastAddress();
    else EndpointAddr->SetIp(Ip);
    EndpointAddr->SetPort(Port);
    return EndpointAddr;
}
} // namespace RoomSocket

// Each live endpoint has one owner. Only POD gameplay data crosses this lock.
// Socket calls are non-blocking. Asset streaming, render hitches, screenshots
// and window drags must not stall the match or starve clients of heartbeats.
class FPrivateWorker final: public FRunnable {
    FPrivateLink Transport;
    FCriticalSection Mutex;
    TAtomic<bool> Quit{false};
    FRunnableThread* Thread=nullptr;
    Sand::Custom::Input Current{},Inputs[12]{};
    int Waiting=0;
    double Heard=0;

    void Sample(const Sand::Custom::Input& Next){
        Heard=FPlatformTime::Seconds();
        if(Next.cancel){Current=Next;Waiting=0;return;}
        auto& Recent=Waiting?Inputs[Waiting-1]:Current;
        if(Recent.keys==Next.keys||Waiting==UE_ARRAY_COUNT(Inputs))Recent=Next;
        else Inputs[Waiting++]=Next;
    }
    Sand::Custom::Input NextInput(double Time){
        if(Time-Heard>.55){
            Waiting=0;Current.keys=0;Current.line=Sand::BladeLine::Free;Current.freeLook=false;Current.cancel=true;
        }else if(Waiting>0){
            Current=Inputs[0];--Waiting;
            for(int I=0;I<Waiting;++I)Inputs[I]=Inputs[I+1];
        }
        return Current;
    }
    void Publish(FPrivateLink::Protocol& View){
        auto& Authority=Transport.Match;
        const bool NewRound=View.room.round!=Authority.room.round;
        View.hosting=Authority.hosting;View.local=Authority.local;
        View.failed=Authority.failed;View.revision=Authority.revision;
        View.notice=Authority.notice;View.noticeSerial=Authority.noticeSerial;
        View.room=Authority.room;View.haveFrame=Authority.haveFrame;
        View.frames=Authority.frames;
        if(View.haveFrame)View.battle=Authority.battle;
        for(int I=0;I<Sand::Custom::MaxPlayers;++I){
            View.generations[I]=Authority.generations[I];
            if(NewRound||!View.haveFrame)View.sounds[I]=0;
            View.sounds[I]|=Authority.consume(I);
        }
    }
public:
    using Problem=FPrivateLink::Problem;
    ~FPrivateWorker()override{
        Stop();
        if(Thread){Thread->WaitForCompletion();delete Thread;}
    }
    void Stop()override{Quit.Store(true);}
    uint32 Run()override{
        double Last=FPlatformTime::Seconds();
        while(!Quit.Load()){
            const double Now=FPlatformTime::Seconds();
            {
                FScopeLock Guard(&Mutex);
                Transport.Pump(float(FMath::Max(0.,Now-Last)),NextInput(Now));
                if(Transport.Match.failed!=Problem::None)break;
            }
            Last=Now;
            // A bounded cadence, without busy-waiting on a game/render fence.
            const float Spare=float((1./120.)-(FPlatformTime::Seconds()-Now));
            if(Spare>0)FPlatformProcess::SleepNoStats(Spare);
        }
        return 0;
    }
    Problem Start(FPrivateLink& Front,int Port,uint32 Pin,bool LocalOnly,const Sand::Custom::Wire::Invite* Guest){
        Transport.Alias=Front.Alias;
        const Problem Status=Guest?Transport.Dial(*Guest):Transport.Listen(Port,Pin,LocalOnly);
        if(Status!=Problem::None)return Status;
        Front.Port=Transport.Port;Front.Code=Transport.Code;
        Front.Addresses=Transport.Addresses;
        Front.HasLan=Transport.Discoverable();
        Publish(Front.Match);
        Thread=FRunnableThread::Create(this,TEXT("BbaebiusPrivateMatch"),0,TPri_Normal);
        return Thread?Problem::None:Problem::Overload;
    }
    void Exchange(FPrivateLink::Protocol& View,const Sand::Custom::Input& Next){
        FScopeLock Guard(&Mutex);
        // Inputs are stamped by the round seen on screen. A delayed click on
        // Ready must not swing a weapon at the start of the next round.
        if(View.haveFrame&&View.room.round==Transport.Match.room.round&&
           Transport.Match.room.stage==Sand::Custom::Stage::Playing)Sample(Next);
        else {Waiting=0;Current={};}
        Publish(View);
    }
    Sand::Custom::Error Action(FPrivateLink::Protocol& View,Sand::Custom::Action Cmd,int Value){
        FScopeLock Guard(&Mutex);
        auto& Source=Transport.Match;
        if(View.room.round!=Source.room.round||View.room.stage!=Source.room.stage)
            return Sand::Custom::Error::Busy;
        if(Cmd==Sand::Custom::Action::Kick&&(Value<1||Value>=Sand::Custom::MaxPlayers||
           !Source.sameGuest(Value,View.generations[Value])))return Sand::Custom::Error::Invalid;
        if(((Cmd==Sand::Custom::Action::Ready&&Value)||Cmd==Sand::Custom::Action::Prepared)&&View.revision!=Source.revision){
            Publish(View);
            return Sand::Custom::Error::NotReady;
        }
        const auto Answer=Source.command(Cmd,Value);
        Publish(View);
        return Answer;
    }
};

FPrivateLink::Problem FPrivateLink::Host(int InPort,uint32 InCode,bool LocalOnly){
    if(Worker||Listener||Channels[0])return Problem::Bind;
    Dispose(Datagram);
    Worker=MakeUnique<FPrivateWorker>();
    const auto Status=Worker->Start(*this,InPort,InCode,LocalOnly,nullptr);
    if(Status!=Problem::None)Worker.Reset();
    return Status;
}
FPrivateLink::Problem FPrivateLink::Connect(const Sand::Custom::Wire::Invite& Invite){
    if(Worker||Listener||Channels[0])return Problem::Connect;
    Dispose(Datagram);
    Worker=MakeUnique<FPrivateWorker>();
    const auto Status=Worker->Start(*this,0,0,false,&Invite);
    if(Status!=Problem::None)Worker.Reset();
    return Status;
}
Sand::Custom::Error FPrivateLink::Command(Sand::Custom::Action Cmd,int Value){
    if(!Worker)return Sand::Custom::Error::Busy;
    return Worker->Action(Match,Cmd,Value);
}
void FPrivateLink::Tick(float Dt,const Sand::Custom::Input& Controls){
    if(Worker)Worker->Exchange(Match,Controls);
    else if(Datagram)PumpLan(Dt);
}

FPrivateLink::FPrivateLink(){
    Sockets=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
}
FPrivateLink::~FPrivateLink(){
    Worker.Reset();
    Dispose(Listener);
    Dispose(Datagram);
    for(auto& Socket:Channels)Dispose(Socket);
}
void FPrivateLink::Dispose(FSocket*& Socket){
    if(!Socket)return;
    Socket->Close();
    Sockets->DestroySocket(Socket);
    Socket=nullptr;
}
FSocket* FPrivateLink::Create(bool Stream){
    if(!Sockets)return nullptr;
    auto* Socket=Sockets->CreateSocket(Stream?NAME_Stream:NAME_DGram,
        TEXT("Bbaebius private arena"),FNetworkProtocolTypes::IPv4);
    if(Socket&&!Socket->SetNonBlocking(true))Dispose(Socket);
    return Socket;
}
FString FPrivateLink::Address(uint32 Ip,int Number){
    return FString::Printf(TEXT("%u.%u.%u.%u:%d"),Ip>>24,(Ip>>16)&255u,(Ip>>8)&255u,Ip&255u,Number);
}
FPrivateLink::Problem FPrivateLink::Listen(int InPort,uint32 InCode,bool LocalOnly){
    using namespace Sand::Custom;
    if(Listener||Channels[0]||!Sockets||(!Wire::validPort(InPort)&&!(LocalOnly&&InPort==0)))return Problem::Bind;
    Loopback=LocalOnly;
    Dispose(Datagram);
    Port=InPort;
    const uint32 BindAddr=Loopback?RoomSocket::Local:0;
    Listener=Create(true);
    if(!Listener||!Listener->Bind(*RoomSocket::Endpoint(Sockets,BindAddr,Port))||!Listener->Listen(Slots)){
        Dispose(Listener);
        return Problem::Bind;
    }
    Code=InCode>=100000&&InCode<=999999?InCode:100000u+(FGuid::NewGuid().A%900000u);
    Port=Listener->GetPortNo();
    if(!Wire::validPort(Port)){Dispose(Listener);return Problem::Bind;}
    Match.host(Code,true,Alias);
    if(InPort!=0)Datagram=Create(false);
    if(Datagram&&!Datagram->Bind(*RoomSocket::Endpoint(Sockets,BindAddr,Wire::Discovery)))Dispose(Datagram);
    TArray<TSharedPtr<FInternetAddr>> Adapters;
    if(!Loopback&&Sockets->GetLocalAdapterAddresses(Adapters)){
        for(const auto& Item:Adapters)if(Item.IsValid()&&Item->GetProtocolType()==FNetworkProtocolTypes::IPv4){
            uint32 Ip=0;Item->GetIp(Ip);
            if(Ip&&Ip!=RoomSocket::Local&&(Ip>>24)<224)Addresses.AddUnique(Ip);
        }
    }
    if(Addresses.IsEmpty())Addresses.Add(RoomSocket::Local);
    return Problem::None;
}
FPrivateLink::Problem FPrivateLink::Dial(const Sand::Custom::Wire::Invite& Invite){
    if(Listener||Channels[0]||!Sockets)return Problem::Connect;
    Dispose(Datagram);
    Port=int(Invite.port);
    Channels[0]=Create(true);
    if(!Channels[0]||!Channels[0]->Connect(*RoomSocket::Endpoint(Sockets,Invite.ip,Port))){
        Dispose(Channels[0]);
        return Problem::Connect;
    }
    Channels[0]->SetNoDelay();
    Connecting=true;
    Match.join(Invite.pin,Alias);
    return Problem::None;
}
bool FPrivateLink::Search(bool LocalOnly){
    if(Listener||Channels[0]||!Sockets)return false;
    Loopback=LocalOnly;Dispose(Datagram);
    Rooms.Reset();SearchLeft=0;
    Datagram=Create(false);
    if(!Datagram||!Datagram->Bind(*RoomSocket::Endpoint(Sockets,Loopback?RoomSocket::Local:0,0))||
       (!Loopback&&!Datagram->SetBroadcast())){
        Dispose(Datagram);return false;
    }
    Nonce=FGuid::NewGuid().B;
    SearchLeft=3;NextProbe=0;
    return true;
}
void FPrivateLink::PumpLan(float Dt){
    using namespace Sand::Custom;
    using namespace RoomSocket;
    if(!Datagram)return;
    // A deliberately small query/reply pair of equal length. Only reply to
    // local-network probes, never transmit the host's invitation code or names.
    Budget=FMath::Min(12.f,Budget+Dt*8);
    if(!Listener){
        SearchLeft-=Dt;NextProbe-=Dt;
        if(SearchLeft<=0){Dispose(Datagram);SearchLeft=0;return;}
        if(NextProbe<=0){
            uint8 Probe[BeaconBytes]={'B','B','A','E',Wire::Version,0};
            Wire::put32(Probe+6,Nonce);
            int32 Sent=0;
            Datagram->SendTo(Probe,BeaconBytes,Sent,*Endpoint(Sockets,Local,Wire::Discovery));
            if(!Loopback)Datagram->SendTo(Probe,BeaconBytes,Sent,*Endpoint(Sockets,0xffffffffu,Wire::Discovery));
            NextProbe=.7f;
        }
    }
    auto From=Endpoint(Sockets,0,0);
    for(int K=0;K<10;++K){
        uint8 Bytes[BeaconBytes+1]{};
        int32 Got=0;
        if(!Datagram->RecvFrom(Bytes,UE_ARRAY_COUNT(Bytes),Got,*From))break;
        if(Got!=BeaconBytes||FMemory::Memcmp(Bytes,"BBAE",4)!=0||Bytes[4]!=Wire::Version)continue;
        uint32 Ip=0;From->GetIp(Ip);
        if(!PrivateAddress(Ip)||(Loopback&&Ip!=Local))continue;
        if(Listener){
            if(Bytes[5]!=0||Budget<1)continue;
            Budget-=1;
            const Room& R=Match.room;
            Bytes[5]=1;Wire::put16(Bytes+10,Port);Bytes[12]=uint8(R.count(0)+R.count(1));
            Bytes[13]=uint8(R.limit);Bytes[14]=uint8(R.weather);Bytes[15]=uint8(R.stage!=Stage::Lobby);
            Bytes[16]=Bytes[17]=0;
            int32 Sent=0;Datagram->SendTo(Bytes,BeaconBytes,Sent,*From);
        }else{
            if(From->GetPort()!=Wire::Discovery||Bytes[5]!=1||Wire::u32(Bytes+6)!=Nonce||
               !Wire::u16(Bytes+10)||!Bytes[13]||Bytes[13]>TeamSize||!Bytes[12]||
               Bytes[12]>2*Bytes[13]||Bytes[14]>2||Bytes[15]>1)continue;
            const int Number=int(Wire::u16(Bytes+10));
            Listing Description{Ip,Number,Bytes[12],Bytes[13],Bytes[14],Bytes[15]!=0};
            if(auto* Known=Rooms.FindByPredicate([&](const Listing& L){return L.Ip==Ip&&L.Port==Number;}))
                *Known=Description;
            else if(Rooms.Num()<32)Rooms.Add(Description);
        }
    }
}
bool FPrivateLink::Locked(uint32 Ip,bool AddFailure){
    for(auto& Entry:Mistakes)if(Entry.Ip==Ip&&Entry.Left>0){
        if(AddFailure)++Entry.Failures;
        return Entry.Failures>=6;
    }
    if(AddFailure)Mistakes[(RetrySlot++)%UE_ARRAY_COUNT(Mistakes)]={Ip,20.f,1};
    return false;
}
void FPrivateLink::Accept(){
    for(int Iter=0;Iter<6;++Iter){
        bool Pending=false;
        if(!Listener->HasPendingConnection(Pending)||!Pending)break;
        auto From=RoomSocket::Endpoint(Sockets,0,0);
        FSocket* NewSocket=Listener->Accept(*From,TEXT("Bbaebius guest"));
        if(!NewSocket)break;
        int Index=0;
        while(Index<Slots&&Channels[Index])++Index;
        uint32 Ip=0;From->GetIp(Ip);
        if(Index==Slots||!NewSocket->SetNonBlocking(true)||!Match.attach(Index)){
            Dispose(NewSocket);continue;
        }
        NewSocket->SetNoDelay();
        Sources[Index]=Ip;Channels[Index]=NewSocket;
        if(Locked(Ip,false))Match.reject(Index,Problem::Overload);
    }
}
void FPrivateLink::Read(int Index){
    auto& Socket=Channels[Index];
    auto& Peer=Match.links[Index];
    if(!Socket||!Peer.open||Peer.ending)return;
    if(Connecting){
        if(!Socket->Wait(ESocketWaitConditions::WaitForWrite,FTimespan::Zero())){
            if(Socket->GetConnectionState()==SCS_ConnectionError)Match.detach(Index,Problem::Connect);
            return;
        }
        Connecting=false;
    }
    uint8 Buffer[8192];
    for(int K=0;K<(Listener?2:8);++K){
        int32 ReadBytes=0;
        if(!Socket->Recv(Buffer,UE_ARRAY_COUNT(Buffer),ReadBytes)){
            Match.detach(Index);return;
        }
        if(!ReadBytes)break;
        Problem Failure=Match.receive(Index,Buffer,ReadBytes);
        if(Failure!=Problem::None){
            if(Listener&&Failure==Problem::WrongCode)Locked(Sources[Index],true);
            break;
        }
        if(ReadBytes<int(UE_ARRAY_COUNT(Buffer)))break;
    }
}
void FPrivateLink::Write(int Index){
    auto& Socket=Channels[Index];
    if(!Socket)return;
    auto& Peer=Match.links[Index];
    if(!Peer.open){Dispose(Socket);return;}
    if(Connecting)return;
    auto& Bytes=Peer.tx;
    if(Bytes.size()){
        int32 Sent=0;
        if(!Socket->Send(Bytes.data(),Bytes.size(),Sent)){
            if(Sockets->GetLastErrorCode()!=SE_EWOULDBLOCK)Match.detach(Index);
        }else if(Sent>0)Bytes.pop(Sent);
    }
    if(Peer.ending&&!Peer.tx.size())Match.detach(Index);
    if(!Peer.open)Dispose(Socket);
}
void FPrivateLink::Pump(float Dt,const Sand::Custom::Input& Controls){
    if(!Sockets)return;
    PumpLan(Dt);
    if(Listener){
        for(auto& Entry:Mistakes)if(Entry.Left>0)Entry.Left-=Dt;
        Accept();
    }else if(!Channels[0])return;
    const int Count=Listener?Slots:1;
    for(int I=0;I<Count;++I)Read(I);
    Match.advance(Dt,Controls);
    for(int I=0;I<Count;++I)Write(I);
}
