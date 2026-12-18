#pragma once
#include "RideDrive.h"

namespace Sand {
// War Horse (vinish.dev, CC BY 4.0). See Docs/Noon/C15.md for measurements.
// One immutable sample per side in horse space, cm, X forward / Y right / Z up.
// The horse and rider must already have evaluated the same animation frame.
struct StirrupFit {
    static constexpr float Crown=16.443f;  // plate top to the outside of the arch
    static constexpr float HalfTread=2.835f;
    static constexpr float RestLength=30.50f; // strap end centres, rounded down in bind
    static constexpr float Span=RestLength-SaddleFit::Shortening;
    // Six straight mesh intervals follow the bow. Their combined length
    // stays at Span when the end centres are 8.47 mm closer together.
    static constexpr float Bow=2.5f,Chord=Span-.847f;
    struct Frame {
        V forward{1,0,0},right{0,1,0},up{0,0,1};
        V rotate(V p)const{return forward*p.x+right*p.y+up*p.z;}
    };
    struct Sample {
        V bearing,hip,anchor;            // old ball marker, leg pivot, fixed strap end
        Frame boot;                      // same orientation as OnTread's ankle target
        float thigh=0,calf=0;
        bool right=false;
        float inside=39.5f;             // centreline to outer tack, including clearance
    };
    // The top row of the existing strap has two weighted bone contributions.
    // Pass bind-to-current point transforms, before the vertical material lift.
    template<class Spine,class Chest>
    static V anchor(bool right,Spine spine,Chest chest){
        const float s=right?1.f:-1.f;
        return spine(V{-.091284f,s*36.50045f,128.78451f})*.5157893f+
               chest(V{ .097237f,s*36.49990f,128.79351f})*.4842107f+Up*.080518f;
    }
    static V bindTop(float side){return {2.43f,side*36.90553f,83.04525f};}
    struct Pose {
        Frame boot;
        V plate,ankle,anchor,knee;
        V saddleFront,bow;
        float side=1;
        V crown()const{return plate+boot.up*Crown;}
        // Map the complete slot 8 from bind coordinates. Both turns have
        // determinant +1. Do not apply the material's old Z lift again.
        V iron(V bind)const{
            const V p=bind-bindTop(side);
            return plate+boot.rotate({side*p.y,-side*p.x,p.z});
        }
        // Only on the existing adjustable strap mask. 'current' includes
        // skinning and the old shortening. The upper seam stays untouched.
        V leather(V bind,V current)const{
            if(bind.z>=128.5f)return current;
            const V local=bind-V{2.43f,side*37.47253f,98.35425f};
            const float t=bind.z<99.f?0:cap((.99682f*local.z-.07966f*local.x)/30.53f);
            const float width=.99682f*local.x+.07966f*local.z;
            const float thickness=side*local.y+.97234f*t;
            // Turn the section, preserving width and thickness between the
            // horizontal crown and the saddle seam.
            const V lateral=mix(boot.right*(-side),saddleFront,t).unit();
            const V normal=mix(boot.forward,V{0,side,0},t);
            const V across=(normal-lateral*dot(normal,lateral)).unit();
            return mix(crown(),anchor,t)+bow*(4*t*(1-t))+lateral*width+across*thickness;
        }
    };
    enum class Status { Ready,Invalid,Leg,Leather,Travel };
private:
    static bool point(const V& v){
        return riderFinite(v.x)&&riderFinite(v.y)&&riderFinite(v.z)&&dot(v,v)<1.e8f;
    }
    static bool valid(const Frame& b){
        return point(b.forward)&&point(b.right)&&point(b.up)&&
            fabsf(dot(b.forward,b.forward)-1)<.0001f&&fabsf(dot(b.right,b.right)-1)<.0001f&&
            fabsf(dot(b.forward,b.right))<.0001f&&(cross(b.forward,b.right)-b.up).len()<.0001f;
    }
public:
    // Return a seated target only. On conflict leave the previous target
    // intact so the caller can release contact with its normal seat blend.
    static Status solve(const Sample& s,Pose& out){
        const float side=s.right?1.f:-1.f;
        if(!point(s.bearing)||!point(s.hip)||!point(s.anchor)||!valid(s.boot)||
           !riderFinite(s.thigh)||!riderFinite(s.calf)||!riderFinite(s.inside)||
           s.thigh<2||s.calf<2||s.thigh>200||s.calf>200||s.inside<=0||s.inside>200||
           s.bearing.y*side<=0||s.anchor.y*side<=0)return Status::Invalid;
        // Project a conservative bound of all 272 rigid vertices onto Y.
        const Frame& f=s.boot;
        const float tilt=side*f.up.y;
        const float inset=10.045f*fabsf(f.right.y)+HalfTread*fabsf(f.forward.y)+
            fmaxf(1.784f*tilt,-Crown*tilt);
        const float outside=fmaxf(side*s.bearing.y,s.inside+inset);
        const V ball=f.rotate({SaddleFit::Toe,0,-SaddleFit::Depth});
        // Pitch follows the line from hip to buckle. During a rear, hanging
        // straight down from a world-Z offset would stretch the leather.
        V down=s.anchor-s.hip;
        down.y=0;
        if(down.z>=-1)return Status::Invalid;
        down=down.unit();
        const V forward{-down.z,0,down.x};
        if(dot(f.forward,forward)<=0||f.right.y<=0||f.up.z<=0)return Status::Invalid;
        // Slide the ankle parallel to the saddle. The arch and leather must
        // meet on the lower branch of the sphere about the buckle.
        V ankle=s.anchor-forward*3.f;
        ankle.y=side*outside-ball.y;
        const V offset=ankle+ball+f.up*Crown-s.anchor;
        const float along=dot(offset,down);
        const V across=offset-down*along;
        const float remaining=Chord*Chord-dot(across,across);
        if(remaining<=0)return Status::Leather;
        ankle=ankle+down*(sqrtf(remaining)-along);
        const V plate=ankle+ball;
        if(dot(s.anchor-plate,f.up)<=Crown)return Status::Leather;
        if((plate-s.bearing).len()>RestLength)return Status::Travel;
        // Match OnTread's reach limits without clamping the ankle away from
        // the plate. Bend outwards with a forward bias to clear the strap.
        const V leg=ankle-s.hip;
        const float d=leg.len();
        if(d<fabsf(s.thigh-s.calf)+.1f||d>s.thigh+s.calf-.05f)return Status::Leg;
        const V line=leg*(1/d);
        const V hint=V{0,side,0}+forward*.5f;
        const V pole=hint-line*dot(hint,line);
        if(dot(pole,pole)<.0001f)return Status::Leg;
        const float x=(sq(s.thigh)-sq(s.calf)+d*d)/(2*d);
        const V knee=s.hip+line*x+pole.unit()*sqrtf(fmaxf(0,sq(s.thigh)-x*x));
        // Curve the strap inwards, clear of the rider's calf. The
        // offset is perpendicular to the chord and vanishes at both ends.
        const V chord=(s.anchor-plate-f.up*Crown).unit();
        const V guide=forward*.6f-V{0,side,0};
        const V bend=guide-chord*dot(guide,chord);
        if(dot(bend,bend)<.0001f)return Status::Leather;
        out={f,plate,ankle,s.anchor,knee,forward,bend.unit()*Bow,side};
        return Status::Ready;
    }
};
} // namespace Sand
