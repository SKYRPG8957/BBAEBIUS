#pragma once

namespace Sand {
// Indices 0..3 (quality) and 0..4 (limit) are on disk in existing saves.
// Low-spec controls have their own state. A temporary launcher override must
// never cost the player their normal resolution method or frame cap.
struct DisplayProfile {
    enum { Fast, Balanced, High, Cinema, Lite };
    static constexpr int Native=4, Thirty=5;
    static constexpr int Caps[]={60,100,120,144,0,30};
    static constexpr int Heights[]={360,0,450,540,720};
    static constexpr int AutoSize=1;
    int Preset=Balanced, CapIndex=2, Requested=2;
    int LiteSize=AutoSize, LiteLimit=Thirty;
    int AutoHeight=450, SlowSamples=0, GoodSamples=0;

    constexpr bool AutoScale()const{return IsLite()&&LiteSize==AutoSize;}
    constexpr void PauseSampling(){SlowSamples=GoodSamples=0;}
    // Half-second wall-clock windows. Do not chase an isolated streaming hitch.
    // Only the manual choice is persisted, never a temporary slow segment.
    constexpr bool Sample(float FPS){
        if(!AutoScale()||!(FPS>0)){PauseSampling();return false;}
        SlowSamples=FPS<26.f?SlowSamples+1:0;
        GoodSamples=FPS>=29.f?GoodSamples+1:0;
        if(SlowSamples>=4){
            PauseSampling();
            if(AutoHeight==288)return false;
            AutoHeight=AutoHeight==450?360:288;
            return true;
        }
        if(GoodSamples>=40){
            PauseSampling();
            if(AutoHeight==450)return false;
            AutoHeight=AutoHeight==288?360:450;
            return true;
        }
        return false;
    }

    constexpr bool IsLite()const{return Preset==Lite;}
    constexpr int LimitFPS()const{return Caps[IsLite()?LiteLimit:CapIndex];}
    constexpr int PoolMB()const{return IsLite()?512:Preset==Fast?2000:Preset==Balanced?2800:3600;}
    constexpr void StepQuality(int Step){
        // Do not wrap from the lightest profile straight into cinematic.
        int Level=(IsLite()?-1:Preset)+Step;
        Preset=Level<0?Lite:Level>Cinema?Cinema:Level;
    }
    constexpr void StepLimit(int Step){
        int& Index=IsLite()?LiteLimit:CapIndex;
        Index=(Index+Step+6)%6;
    }
    constexpr void StepSize(int Step){
        LiteSize=(LiteSize+Step+5)%5;
        PauseSampling();AutoHeight=450;
    }
    constexpr float Percentage(int Width,int Height)const{
        if(Width<1||Height<1)return 100.f;
        const int Y=AutoScale()?AutoHeight:Heights[LiteSize];
        const float W=100.f*(Y*16/9)/Width,H=100.f*Y/Height;
        const float S=W<H?W:H;
        return S<10.f?10.f:S>100.f?100.f:S;
    }
    // Keep the nearest seats in full 3D, then break up the transition
    // to animated silhouettes without consuming any game random numbers.
    static constexpr bool Foreground(int Band,int Sector,int Row,int Seat){
        unsigned Key=unsigned(Sector)*0x9e3779b9u+unsigned(Band)*0xbc88329bu+
            unsigned(Row)*0x632be59bu+unsigned(Seat/2)*0x85157af5u;
        Key=(Key^(Key>>16))*0x7feb352du;
        Key=(Key^(Key>>15))*0x846ca68bu;
        const unsigned Roll=(Key^(Key>>16))&255u;
        return Band==0&&(Row<4||Roll<(Row<7?62u:18u));
    }
};
} // namespace Sand
