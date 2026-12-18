#pragma once
#include "Scene.h"
#include <cmath>

namespace Sand {

enum class ArmorPart { Shield, Cuirass };

// One instance per physical item. Local positions and free travel are metres.
struct ArmorResponse {
    enum class Profile { Broad, Point };
    struct Dent {
        V center, outward;
        float load = 0;
        // Squared radii in local metres. A broad blow or shield contact
        // keeps the existing radial response with no directional term.
        V draw{};
        float across2 = 0, ahead2 = 0, behind2 = 0;
    };
    struct Sample {
        V offset{};
        float wear = 0;
    };
    static constexpr int Capacity = 48;
    static constexpr float BroadRadius = .055f, ShellThickness = .006f;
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
                const Contact& local, float strength, Profile profile = Profile::Broad) {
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
        Dent next{local.point, normal, load};
        if (profile == Profile::Point && part == ArmorPart::Cuirass) {
            const V velocity = local.relative.unit();
            const V slide = velocity - normal*dot(velocity, normal);
            const float slope = cap(slide.len());
            if (slope > .001f) next.draw = slide.unit();
            const float radius = .015f + .004f*cap(strength);
            next.across2 = sq(radius);
            next.ahead2 = sq(radius + .023f*slope);
            next.behind2 = sq(radius + .006f*slope);
            // The two half-ellipses spread a glancing strike over more
            // area than a straight entry. Scale the load by the ratio of
            // equivalent radii, with a smooth limit at the available travel.
            const float meanLength = .5f*(sqrtf(next.ahead2)+sqrtf(next.behind2));
            const float footprint = sqrtf(radius*meanLength)/BroadRadius;
            next.load = load/(load+(1-load)*footprint);
        }
        for (int i = 0; i < count; ++i) {
            auto& dent = dents[i];
            // A small entry over a broad dent, or a point dragged in
            // another direction, must preserve the earlier crease.
            if ((dent.across2 > 0) != (next.across2 > 0) ||
                (next.across2 > 0 && (dent.draw-next.draw).len() > .55f)) continue;
            if ((local.point-dent.center).len() < .012f && dot(normal,dent.outward) > .9f) {
                dent.load += (1-dent.load)*next.load;
                return true;
            }
        }
        if (count == Capacity) return false;
        dents[count++] = next;
        return true;
    }

    Sample sample(V p, float clearance) const {
        const bool shield = part == ArmorPart::Shield;
        // The palm, transverse grip and rear sockets are rigid.
        const float radius = sqrtf(sq(p.x) + sq(p.y));
        const float mask = shield ? cap((radius-.135f)/.035f)*cap((p.z-.025f)/.035f) : 1;
        if (mask <= 0) return {};

        const float width = shield ? .075f : BroadRadius;
        V inward{};
        float wear = 0;
        for (int i = 0; i < count; ++i) {
            const auto& dent = dents[i];
            const V delta = p-dent.center;
            const float distance2 = dot(delta,delta);
            float weight = 1-distance2/sq(width);
            if (weight <= 0) continue;
            if (dent.across2 > 0) {
                const float along = dot(delta,dent.draw);
                const float across2 = fmaxf(0, distance2-sq(along));
                weight = 1-across2/dent.across2-sq(along)/(along > 0 ? dent.ahead2 : dent.behind2);
                if (weight <= 0) continue;
                // ShellCorslet has a 6 mm backing. A vertex of the inner
                // shell can be nearer the contact than a coarse outer one.
                // Attenuate with depth, independent of split vertex normals.
                const float behind = fmaxf(0,-dot(delta,dent.outward));
                weight /= sqrtf(1+sq(behind/ShellThickness));
            }
            const float influence = mask * dent.load * sq(weight);
            inward = inward - dent.outward * influence;
            wear += (1-wear)*influence;
        }
        const float depth = shield ? .005f : .0018f;
        const float travel = std::isfinite(clearance) ? cap(clearance,0,depth) : 0;
        return {inward * (travel / fmaxf(1,inward.len())), wear};
    }

    // Differentiate the same displacement on both sides of a vertex.
    // Preserve the forged surface's smooth normals and hard seams
    // independent of which triangles share that vertex.
    V bentNormal(V p, V n, float clearance) const {
        const V tx = cross(fabsf(n.z) > .9f ? V{1,0,0} : Up, n).unit();
        const V ty = cross(n, tx);
        auto slope = [&](V axis) {
            const V half = axis*.0005f;
            return axis + (sample(p+half,clearance).offset-sample(p-half,clearance).offset)*1000.f;
        };
        const V normal = cross(slope(tx),slope(ty)).unit();
        return dot(normal,n) > 0 ? normal : n;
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
                if (part == ArmorPart::Cuirass && v.n.len() > .0001f)
                    v.n = bentNormal(v.p,v.n.unit(),clearance);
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
                if (part == ArmorPart::Shield && length > 1.e-10f) {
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
