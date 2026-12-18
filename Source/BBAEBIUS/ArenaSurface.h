#pragma once

#include <algorithm>
#include <cmath>
#include <memory>

namespace Sand {

class ArenaSurface {
public:
    enum class Contact { Foot, Hoof };
    struct Sample {
        float traction = 1, water = 0, ice = 0;
        float footMm = 0, hoofMm = 0;
        float depthMm() const { return footMm + hoofMm; }
    };

private:
    static constexpr int Radius = 120;
    static constexpr int Side = Radius * 4 + 1; // Half-metre nodes, including both ends.
    struct Node {
        float water = 0, ice = 0, foot = 0, hoof = 0;
    };
    static constexpr int Count = Side * Side;
    std::unique_ptr<Node[]> nodes = std::make_unique<Node[]>(Count);
    double ticks = 0;

    template<class Visit>
    void corners(float x, float y, Visit visit) const {
        if (!(double(x)*x + double(y)*y <= Radius*Radius)) return;
        const float u = (x + Radius)*2, v = (y + Radius)*2;
        const int i = std::min(int(u), Side-2), j = std::min(int(v), Side-2);
        const float a = u-i, b = v-j;
        const int k = j*Side+i;
        visit(k, (1-a)*(1-b));
        visit(k+1, a*(1-b));
        visit(k+Side, (1-a)*b);
        visit(k+Side+1, a*b);
    }

    static void deposit(Node& n, float rain, float snow) {
        const float hollow = (n.foot + n.hoof)/30.f;
        // Depressions catch more rain and drain more slowly.
        const float net = .0129f*rain*(1+hollow) - .0028f*(1-rain)*(1-.7f*hollow);
        n.water = std::clamp(n.water+net, 0.f, 1-n.ice);
        if (snow > .34f) {
            const float freeze = std::min(n.water, .0093f*snow*(1+hollow));
            n.water -= freeze;
            n.ice = std::min(1.f, n.ice+freeze+.003f*snow);
            n.water = std::min(n.water, 1-n.ice);
        } else {
            const float melt = std::min(n.ice, .0017f);
            n.ice -= melt;
            n.water = std::min(1-n.ice, n.water+melt);
        }
        const float fade = (.05f+.12f*rain)*(1-.8f*n.ice);
        n.foot = std::max(0.f, n.foot-fade);
        n.hoof = std::max(0.f, n.hoof-fade);
    }

    void weatherStep(float rain, float snow) {
        for (int i = 0; i < Count; ++i) deposit(nodes[i], rain, snow);
    }

public:
    static constexpr auto gridBytes = sizeof(Node)*Count;

    static constexpr int width() { return Side; }

    void reset(float water, float ice) {
        ticks = 0;
        const float frozen = std::isfinite(ice) ? std::clamp(ice, 0.f, 1.f) : 0.f;
        const float wet = std::isfinite(water) ? std::clamp(water, 0.f, 1.f - frozen) : 0.f;
        std::fill_n(nodes.get(), Count, Node{wet, frozen, 0, 0});
    }

    // Iterate the same nodes used for traction. The material bilinearly
    // filters these texels at the same half-metre pitch as sample().
    template<class Emit>
    void raster(Emit emit) const {
        for (int i = 0; i < Count; ++i) {
            const auto& n = nodes[i];
            emit(i, n.water, n.ice, n.foot, n.hoof);
        }
    }

    void stamp(float x, float y, Contact kind) {
        corners(x, y, [&](int i, float weight) {
            Node& n = nodes[i];
            const bool hoof = kind == Contact::Hoof;
            float& mark = hoof ? n.hoof : n.foot;
            mark = std::min(hoof ? 20.f : 10.f,
                            mark + weight*(hoof ? 16.f : 8.f)*(1-n.ice));
        });
    }

    void advance(double seconds, float rain, float snow) {
        if (!(seconds > 0 && seconds <= 1) || !std::isfinite(rain) || !std::isfinite(snow)) return;
        ticks += seconds*10;
        while (ticks >= 1-1e-7) {
            ticks -= 1;
            weatherStep(std::clamp(rain, 0.f, 1.f), std::clamp(snow, 0.f, 1.f));
        }
    }

    // The storm varies over tens of metres. Sample it on 8 m tiles,
    // interpolate to each soil node, then update individual depressions
    // exactly as in the uniform-weather simulation. The far rim is inclusive.
    template<class Cloud>
    void local(double seconds,Cloud sampleCloud) {
        if (!(seconds > 0 && seconds <= 1)) return;
        ticks += seconds*10;
        while (ticks >= 1-1e-7) {
            ticks -= 1;
            constexpr int Cells=16, N=(Side-1)/Cells+1;
            static_assert((N-1)*Cells==Side-1);
            struct Flux { float rain, snow; };
            Flux grid[N][N];
            auto blend=[](Flux a,Flux b,float u){
                return Flux{a.rain+(b.rain-a.rain)*u,a.snow+(b.snow-a.snow)*u};
            };
            for(int y=0;y<N;++y)for(int x=0;x<N;++x){
                auto pair=sampleCloud(x*8.f-Radius,y*8.f-Radius,float(ticks*.1));
                grid[y][x]={std::clamp(pair.rain,0.f,1.f),std::clamp(pair.snow,0.f,1.f)};
            }
            for(int y=0;y<Side;++y){
                int j=std::min(y/Cells,N-2);
                float v=float(y-j*Cells)/Cells;
                Flux row[N];
                for(int k=0;k<N;++k)row[k]=blend(grid[j][k],grid[j+1][k],v);
                for(int k=0;k<N-1;++k){
                    int end=k==N-2?Cells+1:Cells;
                    for(int x=0;x<end;++x){
                        Flux value=blend(row[k],row[k+1],float(x)/Cells);
                        deposit(nodes[y*Side+k*Cells+x],value.rain,value.snow);
                    }
                }
            }
        }
    }

    Sample sample(float x, float y) const {
        Sample out;
        corners(x, y, [&](int i, float weight) {
            const Node& n = nodes[i];
            out.water += weight*n.water;
            out.ice += weight*n.ice;
            out.footMm += weight*n.foot;
            out.hoofMm += weight*n.hoof;
        });
        out.traction = std::clamp(1-.45f*out.water-.72f*out.ice, .28f, 1.f);
        return out;
    }
};

} // namespace Sand
