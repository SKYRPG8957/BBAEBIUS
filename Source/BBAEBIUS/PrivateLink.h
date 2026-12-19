#pragma once
#include "CoreMinimal.h"
#include "PrivateSession.h"

class FPrivateWorker;
class FSocket;
class ISocketSubsystem;

// The HUD owns the room lifetime. The renderer only observes a view of the
// authoritative arena. Internet mode wraps loopback sockets in a direct
// datagram connection. LAN mode has no helper or external service.
class FPrivateLink final {
public:
    using Protocol=Sand::Custom::Session;
    using Problem=Sand::Custom::Fault;
    struct Listing {
        uint32 Ip=0;
        int Port=0,Players=0,Limit=0,Weather=0;
        bool Playing=false;
    };
    Protocol Match{};
    Sand::Custom::Alias Alias{};
    TArray<Listing> Rooms;
    TArray<uint32> Addresses;
    int Port=Sand::Custom::Wire::Port;
    uint32 Code=0;
    float SearchLeft=0;
    FPrivateLink();
    ~FPrivateLink();
    FPrivateLink(const FPrivateLink&)=delete;
    FPrivateLink& operator=(const FPrivateLink&)=delete;
    Problem Host(int InPort=Sand::Custom::Wire::Port,uint32 InCode=0,bool LocalOnly=false);
    Problem Connect(const Sand::Custom::Wire::Invite& Invite);
    bool Search(bool LocalOnly=false);
    void Tick(float Dt,const Sand::Custom::Input& Controls);
    Sand::Custom::Error Command(Sand::Custom::Action Cmd,int Value=0);
    bool Discoverable()const{return HasLan||Datagram!=nullptr;}
    static FString Address(uint32 Ip,int Number);
private:
    friend class FPrivateWorker;
    TUniquePtr<FPrivateWorker> Worker;
    bool HasLan=false;
    Problem Listen(int InPort,uint32 InCode,bool LocalOnly);
    Problem Dial(const Sand::Custom::Wire::Invite& Invite);
    void Pump(float Dt,const Sand::Custom::Input& Controls);
    static constexpr int Slots=Protocol::MaxLinks;
    struct Penalty {uint32 Ip=0;float Left=0;int Failures=0;};
    ISocketSubsystem* Sockets=nullptr;
    FSocket* Listener=nullptr;
    FSocket* Datagram=nullptr;
    FSocket* Channels[Slots]{};
    uint32 Sources[Slots]{};
    Penalty Mistakes[32]{};
    bool Connecting=false,Loopback=false;
    int RetrySlot=0;
    float NextProbe=0,Budget=12;
    uint32 Nonce=0;
    FSocket* Create(bool Stream);
    void Dispose(FSocket*& Socket);
    void PumpLan(float Dt);
    void Accept();
    void Read(int Index);
    void Write(int Index);
    bool Locked(uint32 Ip,bool AddFailure);
};
