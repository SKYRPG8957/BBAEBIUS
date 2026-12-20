#pragma once
#include "Scene.h"
#include <cmath>
#include <initializer_list>
#include <limits>

namespace Sand {

// A closed, recessed patch for one exposed socket. Pose and time are inputs.
// Append once per visible end, after the shared mesh has been cleared by its owner.
struct WoundSurface {
    static constexpr int Sides = 32, Rings = 7;
    static constexpr int Triangles = 2*Sides*Rings, Vertices = 3*Triangles;

    // Metres. Impact.inl limb envelopes and the smaller CastNeck collar axis.
    static constexpr float radius(int zone,bool foot = false) {
        if (foot) return zone == Leg ? .052f : 0.f;
        return zone == Arm ? .060f : zone == Leg ? .084f : zone == Head ? .067f : 0.f;
    }

private:
    static constexpr int Rear = 1 + Sides*Rings, Count = Rear+1;
    struct Point {
        V p{}, n{};
        Tint dry = 0, fresh = 0;
    };
    struct Face { int a,b,c; };

    static Tint blend(Tint a,Tint b,float t) {
        auto channel = [=](unsigned shift) {
            const float u = float((a >> shift)&255u), v = float((b >> shift)&255u);
            return unsigned(u+(v-u)*t+.5f) << shift;
        };
        return channel(16)|channel(8)|channel(0);
    }

    // Unit-space patterns are sampled once. No frame-dependent noise, random
    // calls, skin reads or trigonometry in the per-actor append loop.
    struct Pattern {
        Point points[Count]{};
        Face faces[Triangles]{};

        Pattern(float aspect,float phase) {
            // A continuous field across the opening avoids converging stripes
            // at the fan centre when viewed straight down the socket.
            auto interior = [=](Point& p) {
                const float x = p.p.x, y = p.p.y;
                const float band = sinf(10*y+3*x+1.4f*sinf(5*x+phase)+phase);
                const float ridge = cosf(12*x-6*y+phase+.7f*band);
                const float streak = sinf(19*y-4*x+2*phase+.6f*ridge);
                const float warm = cap(.37f+.31f*band+.16f*ridge+.16f*streak);
                p.p.z = -.045f+.034f*band+.021f*ridge+.011f*streak;
                p.fresh = blend(0x791321,0xc85b49,warm);
                p.dry = blend(0x67231e,0x9d5142,warm);
            };
            points[0].p = {-.084f,.048f,0};
            interior(points[0]);
            points[Rear] = {{.021f,-.013f,-.292f},{},0x663027,0x72302b};
            for (int i=0;i<Sides;++i) {
                const float a = Tau*i/Sides, x = cosf(a), y = sinf(a);
                const float lobe = sinf(3*a+phase), fold = cosf(5*a-phase);
                const float thread = sinf(9*a+phase), grain = cosf(13*a-2*phase);
                const float rim = .93f+.038f*lobe+.021f*fold+.010f*thread;
                const float bend = .024f*lobe+.013f*fold+.008f*grain;
                const float glint = cap(.34f+.25f*x+.30f*thread+.24f*fold);
                auto vertex = [&](int ring,float r,float z) -> Point& {
                    const float u = rim*r;
                    Point& v = points[1+ring*Sides+i];
                    v.p = {u*x-.084f*(1-r),aspect*u*y+.048f*(1-r),z};
                    return v;
                };
                auto put = [&](int ring,float r,float z,Tint dry,Tint fresh,float light) {
                    auto& v = vertex(ring,r,z);
                    v.dry = shade(dry,light);
                    v.fresh = shade(fresh,light);
                };
                // Uneven interior folds, a broken highlight, a turned-in lip
                // and a hidden skirt. All exposed rings share one contour.
                interior(vertex(0,.225f+.024f*fold,0));
                interior(vertex(1,.434f+.044f*lobe,0));
                interior(vertex(2,.625f+.024f*grain,0));
                put(3,.771f+.031f*thread,.006f+bend-.021f*fold,
                    0x963d31,blend(Wine,0xdf735b,glint*glint),.96f+.10f*grain);
                put(4,.879f+.019f*fold,.013f+.018f*thread+.013f*y,
                    0x9e493c,blend(0xa72429,0xffc5a5,glint*glint),.94f+.11f*fold);
                put(5,1.f,-.075f+.014f*fold+.012f*x,
                    blend(Skin,0x8e3931,.55f),0xaa4538,.92f+.08f*lobe);
                put(6,.896f,-.222f+.024f*lobe,
                    0x76332c,0x802f28,.91f+.07f*thread);
            }
            int cursor = 0;
            auto add = [&](int a,int b,int c) {
                faces[cursor++] = {a,b,c};
                const V n = cross(points[b].p-points[a].p,points[c].p-points[a].p).unit();
                for (int k : {a,b,c}) points[k].n = points[k].n+n;
            };
            for (int i=0;i<Sides;++i) {
                const int j = (i+1)%Sides;
                add(0,1+i,1+j);
                for (int k=0;k<Rings-1;++k) {
                    const int a = 1+k*Sides+i, b = 1+k*Sides+j;
                    add(a,a+Sides,b+Sides);
                    add(a,b+Sides,b);
                }
                add(Rear,Rear-Sides+j,Rear-Sides+i);
            }
            for (auto& p : points) p.n = p.n.unit();
        }
    };

    static const Pattern& pattern(int zone,bool foot) {
        static const Pattern arm(.826f,.31f), thigh(.895f,1.28f),
                             neck(.970f,2.17f), ankle(.748f,3.44f);
        return foot ? ankle : zone == Arm ? arm : zone == Leg ? thigh : neck;
    }

public:
    // limit is the smaller free radius measured at the socket, in metres.
    // For the matching piece pass the opposite outward axis, same tangent
    // and detached=true. Reverse winding too, preserving the outline at t=0.
    static bool append(Mesh& mesh,V center,V outward,V tangent,int zone,float seconds,
                       bool foot = false,float limit = .1f,bool detached = false,bool backing = false,float section = 0) {
        const float r = section>0?section:fminf(radius(zone,foot),limit);
        if(!std::isfinite(r)||r>.18f)return false;
        const float distance = center.len();
        if (!(r > 0) || !std::isfinite(limit) || !std::isfinite(distance) ||
            !std::isfinite(seconds) || seconds < 0 || !std::isfinite(outward.len()) ||
            !std::isfinite(tangent.len()) || outward.len() < .0001f || tangent.len() < .0001f ||
            r <= std::numeric_limits<float>::epsilon()*fmaxf(1.f,distance)*256.f) return false;
        const V z = outward.unit();
        const V side = cross(z,tangent.unit());
        if (side.len() < .0001f) return false;
        const V x = cross(side.unit(),z).unit();
        const V y = cross(z,x)*(detached ? -1.f : 1.f);
        auto turn = [=](V p){return x*p.x+y*(p.y*(zone==Chest?.74f:1.f))+z*p.z;};
        const Pattern& shape = pattern(zone,foot);
        const float wet = 1.f/(1.f+.48f*seconds);
        Vertex world[Count];
        for (int i=0;i<Count;++i) {
            const Point& p = shape.points[i];
            world[i] = {center+turn(p.p)*r,turn(p.n),blend(p.dry,p.fresh,wet)};
        }
        auto emit = [&](int i) {
            const auto& v = world[i];
            mesh.put(v.p,v.n,v.color);
        };
        for (const auto& f : shape.faces) {
            // When the sleeve continues past ring 5 it replaces the original
            // skirt and cap. Keeping both creates a three-way edge.
            constexpr int inner=1+(Rings-1)*Sides;
            if(backing&&(f.a>=inner||f.b>=inner||f.c>=inner))continue;
            emit(f.a);
            emit(detached ? f.c : f.b);
            emit(detached ? f.b : f.c);
        }
        if(backing){
            // Carry the exposed rim into the hidden shoulder instead of
            // leaving a floating wafer where the skinned vertices collapse.
            // The seam is sampled from ring 5, not from another ideal circle.
            const float depth=section>0?.34f:foot?.56f:zone==Head?.72f:zone==Arm?1.06f:.86f;
            const float flare=section>0?.05f:zone==Arm?.28f:.088f;
            Vertex last[Sides]{},next[Sides]{};
            for(int j=0;j<Sides;++j)last[j]=world[1+5*Sides+j];
            const auto put=[&](const Vertex& v){mesh.put(v.p,v.n,v.color);};
            const auto face=[&](const Vertex& a,const Vertex& b,const Vertex& c){
                put(a);put(detached?c:b);put(detached?b:c);
            };
            for(int h=1;h<=4;++h){
                const float u=h*.25f;
                for(int j=0;j<Sides;++j){
                    const auto& rim=shape.points[1+5*Sides+j];
                    const float ripple=sinf(4.1f*rim.p.y-6.3f*rim.p.x);
                    const float scale=1+u*(flare+.078f*ripple)-.216f*u*u*u;
                    const V v={rim.p.x*scale,rim.p.y*scale,rim.p.z-u*depth};
                    const V n=turn(V{rim.p.x,rim.p.y,.12f-.29f*u}.unit());
                    const auto edge=blend(0x69171b,0xb44938,.39f+.28f*ripple+.12f*wet);
                    const auto skin=blend(0xa55236,Skin,.78f+.14f*ripple);
                    next[j]={center+turn(v)*r,n,blend(edge,skin,cap(u*1.95f-.11f+.14f*ripple))};
                }
                for(int j=0;j<Sides;++j){
                    const int k=(j+1)%Sides;
                    face(last[j],next[j],next[k]);face(last[j],next[k],last[k]);
                }
                for(int j=0;j<Sides;++j)last[j]=next[j];
            }
            const Vertex stop{center-z*(r*(depth+.14f)),z*(-1.f),0x6d211b};
            for(int j=0;j<Sides;++j)face(stop,last[(j+1)%Sides],last[j]);
        }
        return true;
    }
};

} // namespace Sand
