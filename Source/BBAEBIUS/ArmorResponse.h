#pragma once
#include "Scene.h"
#include <cmath>

namespace Sand {

enum class ArmorPart { Shield, Cuirass };

// One instance per physical item. Local positions and free travel are metres.
struct ArmorResponse {
    struct Dent {
        V center, outward;
        float load = 0;
    };
    struct Sample {
        V offset{};
        float wear = 0;
    };
    static constexpr int Capacity = 48;
    Dent dents[Capacity]{};
    int count = 0;
    ArmorPart part = ArmorPart::Shield;
    unsigned bout = 0, item = 0, lastContact = 0;

    void equip(unsigned round, unsigned identity, ArmorPart kind) {
        if (item != identity || part != kind) {
            count = 0;
            lastContact = 0;
        }
        if (bout != round) lastContact = 0;
        bout = round;
        item = identity;
        part = kind;
    }

    bool strike(unsigned round, unsigned identity, unsigned serial,
                const Contact& local, float strength) {
        if (round != bout || identity != item || serial <= lastContact) return false;
        lastContact = serial;
        if (!local.valid() || local.shield != (part == ArmorPart::Shield) ||
            (part == ArmorPart::Cuirass && local.zone != Chest) ||
            !std::isfinite(local.point.len()) || !std::isfinite(local.normal.len()) ||
            !std::isfinite(local.relative.len()) || !std::isfinite(strength) || strength <= 0)
            return false;
        const V normal = local.normal.unit();
        const float closing = -dot(local.relative, normal);
        if (normal.len() < .99f || closing <= 0) return false;
        if (part == ArmorPart::Shield && normal.z <= 0) return false;

        const float load = .55f * cap(strength) * cap(closing / 7.f);
        for (int i = 0; i < count; ++i) {
            auto& dent = dents[i];
            if ((local.point-dent.center).len() < .012f && dot(normal,dent.outward) > .9f) {
                dent.load += (1-dent.load)*load;
                return true;
            }
        }
        if (count == Capacity) return false;
        dents[count++] = {local.point, normal, load};
        return true;
    }

    Sample sample(V p, float clearance) const {
        const bool shield = part == ArmorPart::Shield;
        // The palm, transverse grip and rear sockets are rigid.
        const float radius = sqrtf(sq(p.x) + sq(p.y));
        const float mask = shield ? cap((radius-.135f)/.035f)*cap((p.z-.025f)/.035f) : 1;
        if (mask <= 0) return {};

        const float width = shield ? .075f : .055f;
        V inward{};
        float wear = 0;
        for (int i = 0; i < count; ++i) {
            const auto& dent = dents[i];
            const V delta = p-dent.center;
            const float weight = 1-dot(delta,delta)/sq(width);
            if (weight <= 0) continue;
            const float influence = mask * dent.load * sq(weight);
            inward = inward - dent.outward * influence;
            wear += (1-wear)*influence;
        }
        const float depth = shield ? .005f : .0018f;
        const float travel = std::isfinite(clearance) ? cap(clearance,0,depth) : 0;
        return {inward * (travel / fmaxf(1,inward.len())), wear};
    }

    // Rebuild only after a hit or mesh change, always from the undeformed mesh.
    // Clearance is a conservative minimum over the affected plate and pose range.
    bool rebuild(const Mesh& rest, Mesh& out, float clearance) const {
        if (&rest == &out || rest.size % 3) return false;
        out.size = 0;
        for (int i = 0; i < rest.size; i += 3) {
            Vertex triangle[3];
            bool moved = false;
            for (int j = 0; j < 3; ++j) {
                auto& v = triangle[j];
                v = rest.data[i+j];
                const auto effect = sample(v.p, clearance);
                if (effect.wear <= 0) continue;
                v.p = v.p + effect.offset;
                v.color = shade(v.color, 1-.32f*effect.wear);
                moved |= dot(effect.offset,effect.offset) > 0;
            }
            if (moved) {
                const V n = cross(triangle[1].p-triangle[0].p, triangle[2].p-triangle[0].p);
                const Vertex* original = rest.data+i;
                const V face = cross(original[1].p-original[0].p, original[2].p-original[0].p);
                if (face.len() > 1.e-10f && dot(n,face) <= 0) {
                    out.size = 0; // reject the entire candidate, keep the last uploaded mesh
                    return false;
                }
                const float length = n.len();
                if (length > 1.e-10f) {
                    for (auto& v : triangle)
                        v.n = n * ((dot(n,v.n) < 0 ? -1.f : 1.f) / length);
                }
            }
            for (const auto& v : triangle) out.put(v.p,v.n,v.color);
        }
        return true;
    }
};

} // namespace Sand
