#pragma once
#include <cmath>

namespace Sand {
// The direction names describe where the weapon STARTS, never a body part.
// A thrust keeps its original attack button and travels through the centre.
enum class BladeLine : unsigned char { Free, High, FromRight, LowRight, LowLeft, FromLeft, Point };

struct DirectionInput {
    struct Axis { float x=0,y=0; }; // camera plane, positive up
    static constexpr Axis axis(BladeLine line){
        switch(line){
        case BladeLine::High:return {0,1};
        case BladeLine::FromRight:return {.951057f,.309017f};
        case BladeLine::LowRight:return {.587785f,-.809017f};
        case BladeLine::LowLeft:return {-.587785f,-.809017f};
        case BladeLine::FromLeft:return {-.951057f,.309017f};
        default:return {};
        }
    }
    struct Result {
        BladeLine line=BladeLine::Free;
        bool capture=false; // consume mouse movement instead of turning the view
        bool recenter=false; // the short, unused middle click on release
        bool show=false;
    };
    static constexpr float Hold=.175f;
    void reset(){*this={};}

    // yaw and up are already sensitivity- and inversion-adjusted radians per
    // input sample. Integrating rates again would bias a 144 Hz mouse stroke.
    Result step(float dt,float yaw,float up,bool first,bool middle,bool preparing){
        if(!std::isfinite(dt)||dt<0||!std::isfinite(yaw)||!std::isfinite(up)){
            reset();return {};
        }
        if(first!=eyes){
            reset();
            eyes=first;
        }
        if(middle&&!down){elapsed=0;used=false;clear();}
        if(middle){elapsed+=dt;used=used||preparing||elapsed>=Hold;}
        const bool tap=down&&!middle&&!used&&!preparing;
        down=middle;
        if(!first&&!middle){clear();return {BladeLine::Free,false,tap,false};}

        const bool capture=middle||(first&&preparing);
        const float motion=std::hypot(yaw,up);
        // Free look contributes a short pre-aim. Do not carry an old look
        // across the arena. An intentionally chambered line stays selected.
        if(!capture&&idle>=.26f)clear();
        idle=motion>.00001f?0.f:idle+dt;
        x+=yaw;y+=up;
        float r=std::hypot(x,y);
        if(!std::isfinite(r)){clear();return {BladeLine::Free,capture,false,capture};}
        constexpr float radius=.055f,threshold=.020f;
        if(r>radius){x*=radius/r;y*=radius/r;r=radius;}
        if(r>=threshold){
            const float nx=x/r,ny=y/r;
            // Schmitt margin across neighbouring sectors. Passing through
            // the centre keeps the last useful line until a new one wins.
            BladeLine next=selected;
            float best=-2;
            for(int i=int(BladeLine::High);i<=int(BladeLine::FromLeft);++i){
                const auto candidate=BladeLine(i);
                const Axis ray=axis(candidate);
                const float score=nx*ray.x+ny*ray.y+(candidate==selected?.105f:0.f);
                if(score>best){best=score;next=candidate;}
            }
            selected=next;
            if(middle)used=true;
        }
        return {selected,capture,tap,first||used};
    }
private:
    bool eyes=false,down=false,used=false;
    float x=0,y=0,elapsed=0,idle=0;
    BladeLine selected=BladeLine::Free;
    void clear(){x=y=idle=0;selected=BladeLine::Free;}
};
} // namespace Sand
