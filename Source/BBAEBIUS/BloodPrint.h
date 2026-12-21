#pragma once
#include "ImpactFlow.h"

namespace Sand {
// The simulation owns puddles. This painter adds capillary breaks at the
// rim, wet highlights and small satellite drops, without changing traction.
struct BloodPrint {
    static Tint wet(Tint c,float w){return c|(unsigned(72*cap(w))<<24);}
    static void drawPool(Mesh& m,const BloodGround::Patch& s,float damp){
        const float r=s.radius();
        if(!(r>.008f))return;
        const V p=s.center;
        const float seed=Tau*float(s.grain&4095u)/4096.f;
        const float shine=cap(s.water*1.5f);
        if(p.z==DeckZ){
            // Split a pool between adjacent planks instead of painting a
            // floating disc over an open seam or the edge of the bridge.
            constexpr float pitch=2*(DeckX+.38f)/52;
            for(int j=-1;j<=1;++j){
                V center=p+Up*ImpactFlow::MarkOffset+V{j*pitch*.61f,0,0};
                if(j&&r<.19f)continue;
                ImpactFlow::stain(m,{center,s.axis,1.9f-1.7f*shine,r*(j?.41f:.93f),
                    damp,.30f,s.grain+unsigned(j),{}});
            }
            return;
        }
        const float fresh=cap(1.f-s.age*.046f)*.24f+shine*.76f;
        const Tint dye=(unsigned(61+68*fresh)<<16)|(unsigned(19-12*fresh)<<8)|unsigned(13+6*fresh);
        const float lift=.00155f+float((s.grain>>12)&31u)*.000014f;
        const int n=r>.20f?28:r>.088f?18:10;
        const V axis=s.axis.len()>.7f?s.axis:dir(seed);
        auto grain=[&](V at,float t,float tone,V tilt){
            at.z=ImpactFlow::sandHeight(at.x,at.y,damp)+lift+(.0014f*shine)*(1-t);
            const float rim=t>.9f?.79f:1.f;
            return Vertex{at,(Up+tilt*.103f).unit(),wet(shade(dye,tone*rim),shine*(1-sq(t)))};
        };
        const auto center=grain(p,0,.77f,{});
        Vertex prev[3]{},first[3]{};
        auto put=[&](const Vertex& v){m.put(v.p,v.n,v.color);};
        for(int i=0;i<=n;++i){
            const float a=Tau*float(i%n)/n;
            const float c=cosf(a),q=sinf(a);
            V slope=axis*(1.12f*c)+axis.right()*(.91f*q);
            const float edge=1+.11f*sinf(3*a+seed)+.071f*sinf(8*a-seed)+.053f*cosf(11*a+seed);
            const float shadeValue=.98f+.075f*sinf(a*7+seed);
            Vertex curr[3];
            for(int k=0;k<3;++k){
                float t=k==0?.39f:k==1?.80f:1.f;
                const V at=p+slope*(r*t*(1+t*(edge-1)));
                if(i==n)curr[k]=first[k];
                else curr[k]=grain(at,t,shadeValue*(.85f+.1f*k),slope*(t+edge-1));
                if(!i)first[k]=curr[k];
            }
            if(i){
                put(center);put(prev[0]);put(curr[0]);
                for(int k=0;k<2;++k){
                    put(prev[k]);put(prev[k+1]);put(curr[k+1]);
                    put(prev[k]);put(curr[k+1]);put(curr[k]);
                }
            }
            for(int k=0;k<3;++k)prev[k]=curr[k];
        }
    }
    // Keep representative ballistic footprints past the original splash
    // lifetime. Each visual emitter may recycle a fast ring independently.
    static constexpr int Max=288;
    static constexpr float Threshold=.014f;
    struct Tiny {
        ImpactFlow::Spot spot{};
        float rinse=0;
    } prints[Max]{};
    unsigned next=0,seen[2]{},bout=0;
    float clock=0;
    void absorb(const ImpactFlow& flow,int i){
        if(flow.landed-seen[i]>ImpactFlow::MaxMarks)seen[i]=flow.landed-ImpactFlow::MaxMarks;
        while(seen[i]!=flow.landed){
            const auto& mark=flow.marks[seen[i]++%ImpactFlow::MaxMarks];
            if(mark.width<Threshold)continue;
            // Recycle only crowded locations first, leaving isolated spray
            // across several exchanges. Never double the wet initial mark.
            int match=-1;
            for(int j=0;j<Max;++j)if(prints[j].spot.width>0){
                const V d=mark.point-prints[j].spot.point;
                if(dot(d,d)<sq(.45f*(mark.width+prints[j].spot.width))){
                    match=j;break;
                }
            }
            if(match<0)match=int(next++%Max);
            prints[match]={mark,0};
        }
    }
    void paint(Mesh& m,const Game& g,float dt,const ImpactFlow& mist,const ImpactFlow& stream){
        if(g.boutId!=bout||clock>g.roundTime+.0001f){
            *this=BloodPrint{};
            bout=g.boutId;
        }
        clock=g.roundTime;
        const float damp=cap(g.climate.water);
        for(auto& a:prints)if(a.spot.width){
            a.spot.age+=cap(dt,0,.25f);
            a.rinse+=cap(dt,0,.25f)*cap(g.climate.rain);
            if(a.rinse>17.f)a={};
        }
        absorb(mist,0);absorb(stream,1);
        for(const auto& a:prints)if(a.spot.width>0){
            auto s=a.spot;
            s.width*=1.f-.92f*cap(a.rinse/17.f);
            s.age=fminf(s.age,2.5f);
            // Resample only after a weather transition.
            if(s.point.z==ImpactFlow::MarkOffset)
                if(fabsf(damp-s.wet)>.12f)s.bed=ImpactFlow::sandBed(s.point,damp,s.width);
            ImpactFlow::stain(m,s);
        }
        for(const auto& s:g.ground.stains)if(s.area>0)drawPool(m,s,damp);
    }
};
}
