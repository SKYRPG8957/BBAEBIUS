#pragma once
#include <cmath>

namespace Sand {
// The direction names describe where the weapon STARTS, never a body part.
// A thrust keeps its original attack button and travels through the centre.
enum class BladeLine : unsigned char { Free, High, FromRight, LowRight, LowLeft, FromLeft, Point,
    ChopLeft, ChopRight, RiseLeft, RiseRight, Lift, Last=Lift };

struct DirectionInput {
    static constexpr BladeLine opposite(BladeLine v){
        using L=BladeLine;
        switch(v){
            case L::FromRight:return L::FromLeft;
            case L::FromLeft:return L::FromRight;
            case L::High:return L::Lift;
            case L::Lift:return L::High;
            case L::ChopLeft:return L::RiseRight;
            case L::ChopRight:return L::RiseLeft;
            case L::RiseRight:return L::ChopLeft;
            case L::RiseLeft:return L::ChopRight;
            default:return L::Free;
        }
    }
    struct Axis { float x=0,y=0; }; // camera plane, positive up
    static constexpr Axis axis(BladeLine line){
        switch(line){
        case BladeLine::High:return {0,1};
        case BladeLine::ChopLeft:return {-.7071068f,.7071068f};
        case BladeLine::ChopRight:return {.7071068f,.7071068f};
        case BladeLine::RiseLeft:return {-.7071068f,-.7071068f};
        case BladeLine::RiseRight:return {.7071068f,-.7071068f};
        case BladeLine::Lift:return {0,-1};
        case BladeLine::FromRight:return {.951057f,.309017f};
        case BladeLine::LowRight:return {.587785f,-.809017f};
        case BladeLine::LowLeft:return {-.587785f,-.809017f};
        case BladeLine::FromLeft:return {-.951057f,.309017f};
        default:return {};
        }
    }
    struct Result {
        BladeLine line=BladeLine::Free;
        bool capture=false; // stroke owns the pointer, with shared aim while charging
        bool recenter=false; // the short, unused middle click on release
        bool show=false;
    };
    // A drag describes the direction of travel. Cutting lines are named
    // for the shoulder at the start of that travel. The camera delta has
    // its own sensitivity; gestures use unscaled mouse counts instead.
    static constexpr Axis startAxis(BladeLine line){
        return line==BladeLine::FromRight?Axis{1,0}:line==BladeLine::FromLeft?Axis{-1,0}:axis(line);
    }
    static constexpr float Hold=.175f;
    static constexpr BladeLine StrokeLines[]={BladeLine::FromLeft,BladeLine::RiseLeft,BladeLine::Lift,
        BladeLine::RiseRight,BladeLine::FromRight,BladeLine::ChopRight,BladeLine::High,BladeLine::ChopLeft};
    static BladeLine stroke(float dx,float dy,BladeLine prior=BladeLine::Free){
        float length=std::hypot(dx,dy);
        if(!std::isfinite(length)||length<8.f)return prior;
        // Positive Y is up in the viewport, irrespective of pitch inversion.
        BladeLine best=prior;
        float score=-2;
        for(BladeLine cut:StrokeLines){
            const auto start=startAxis(cut);
            const float s=-(start.x*dx+start.y*dy)/length+(prior==cut?.055f:0);
            if(s>score){score=s;best=cut;}
        }
        return best;
    }
    Result drag(float dt,float dx,float dy,bool first,bool middle,bool preparing){
        if(!(dt>=0)||!std::isfinite(dt)||!std::isfinite(dx)||!std::isfinite(dy)){
            reset();return {};
        }
        const auto preset=middle&&down&&first==eyes?selected:BladeLine::Free;
        auto hint=step(dt,dx*.003f,dy*.003f,first,middle,preparing);
        if(!preparing){
            if(swiping){
                // A guest may release before the first host snapshot of the
                // wind-up arrives. Keep that final swipe for its release packet.
                hint.line=chosen==BladeLine::Free?chamber:chosen;
                hint.recenter=false;
                clear();
            }
            swiping=false;travel={};chosen=BladeLine::Free;
            return hint;
        }
        if(!swiping){
            swiping=true;travel={};chosen=BladeLine::Free;
            // Only a deliberately held wheel can preselect the initial line.
            chamber=preset;
        }
        // Bound the memory of the drag to allow a deliberate reversal.
        // Small tremors cannot cancel a direction already selected.
        travel.x+=dx;travel.y+=dy;
        float distance=std::hypot(travel.x,travel.y);
        if(!std::isfinite(distance)){reset();return {};}
        if(distance>42.f){travel.x*=42.f/distance;travel.y*=42.f/distance;}
        chosen=stroke(travel.x,travel.y,chosen);
        return {chosen==BladeLine::Free?chamber:chosen,true,false,true};
    }
    BladeLine strokeLine()const{return swiping?chosen:BladeLine::Free;}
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
    bool swiping=false;
    Axis travel{};
    BladeLine chosen=BladeLine::Free,chamber=BladeLine::Free;
    bool eyes=false,down=false,used=false;
    float x=0,y=0,elapsed=0,idle=0;
    BladeLine selected=BladeLine::Free;
    void clear(){x=y=idle=0;selected=BladeLine::Free;}
};
} // namespace Sand
