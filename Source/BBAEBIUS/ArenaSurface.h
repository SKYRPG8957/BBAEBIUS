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

    void weatherStep(float rain, float snow) {
        for (int i = 0; i < Count; ++i) {
            Node& n = nodes[i];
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
    }

public:
    static constexpr auto gridBytes = sizeof(Node)*Count;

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
