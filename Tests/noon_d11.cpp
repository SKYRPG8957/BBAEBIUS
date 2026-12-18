#include "../Source/BBAEBIUS/WoundSurface.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <limits>
#include <map>
#include <set>

using namespace Sand;
namespace {
using Patch = WoundSurface;
struct Site { int zone; bool foot; float size; };
constexpr Site sites[] = {{Arm,false,.060f},{Leg,false,.084f},{Head,false,.067f},{Leg,true,.052f}};
bool nearPoint(V a,V b,float epsilon = .000002f) { return (a-b).len() <= epsilon; }

void invalid() {
    Mesh m;
    m.put(Up,Up,Gold);
    auto reject = [&](V p,V n,V t,int zone,float age,bool foot,float limit) {
        assert(!Patch::append(m,p,n,t,zone,age,foot,limit));
        assert(m.size == 1 && m.data[0].color == Gold && nearPoint(m.data[0].p,Up));
    };
    const V along{1,0,0};
    const auto nan = std::numeric_limits<float>::quiet_NaN();
    const auto inf = std::numeric_limits<float>::infinity();
    reject({},Up,along,Chest,0,false,.1f);
    reject({},Up,along,Arm,0,true,.1f);
    reject({},Up,along,-1,0,false,.1f);
    reject({inf,0,0},Up,along,Arm,0,false,.1f);
    reject({},Up,along,Arm,nan,false,.1f);
    reject({},Up,along,Arm,-.01f,false,.1f);
    reject({},Up,{nan,0,0},Leg,0,false,.1f);
    reject({},{0,inf,0},along,Leg,0,false,.1f);
    reject({},{},along,Arm,0,false,.1f);
    reject({},Up,Up,Head,0,false,.1f);
    reject({},Up,{.000001f,0,1000},Arm,0,false,.1f);
    reject({},Up,along,Arm,0,false,0);
    reject({},Up,along,Leg,0,false,nan);
    assert(Patch::append(m,{},Up,along,Arm,0));
    assert(m.size == 1+Patch::Vertices && m.data[0].color == Gold);
}

// Weld by position, independent of the generator's triangle ordering.
// Every undirected edge must have exactly two opposite traversals.
void closed(const Mesh& m) {
    struct Edge { int count = 0, balance = 0; };
    std::map<std::array<float,3>,int> ids;
    std::map<std::pair<int,int>,Edge> edges;
    auto id = [&](V p){return ids.emplace(std::array<float,3>{p.x,p.y,p.z},int(ids.size())).first->second;};
    double volume = 0;
    for (int i=0;i<m.size;i+=3) {
        const Vertex* tri = m.data+i;
        volume += dot(tri[0].p,cross(tri[1].p,tri[2].p));
        for (int j=0;j<3;++j) {
            const int a = id(tri[j].p), b = id(tri[(j+1)%3].p);
            assert(a != b);
            auto& e = edges[std::minmax(a,b)];
            ++e.count;
            e.balance += a<b ? 1 : -1;
        }
    }
    for (const auto& e : edges) assert(e.second.count == 2 && !e.second.balance);
    assert(int(ids.size())-int(edges.size())+m.size/3 == 2 && volume > 0);
}

void relief(Site s) {
    Mesh fresh,dry,other;
    assert(Patch::radius(s.zone,s.foot) == s.size);
    assert(Patch::append(fresh,{},Up,{1,0,0},s.zone,0,s.foot));
    assert(Patch::append(dry,{},Up,{1,0,0},s.zone,10,s.foot));
    assert(Patch::append(other,{},Up*(-1),{1,0,0},s.zone,0,s.foot,s.size,true));
    assert(fresh.size == Patch::Vertices && dry.size == fresh.size && other.size == fresh.size);
    closed(fresh);
    closed(other);
    int exposed = 0, sunk = 0, forward = 0, reverse = 0, changed = 0;
    float peak = -1, depth = 1, boundary = -1, width = 0;
    std::set<Tint> palette;
    for (int i=0;i<fresh.size;++i) {
        const auto& v = fresh.data[i];
        const auto& aged = dry.data[i];
        const auto& pair = other.data[(i/3)*3+(3-i%3)%3];
        assert(nearPoint(v.p,{pair.p.x,pair.p.y,-pair.p.z}));
        assert(nearPoint(v.n,{pair.n.x,pair.n.y,-pair.n.z}));
        assert(nearPoint(v.p,aged.p) && nearPoint(v.n,aged.n));
        const float r = sqrtf(sq(v.p.x)+sq(v.p.y));
        width = fmaxf(width,r);
        assert(r <= s.size && v.p.z <= s.size*.055f && v.p.z > -s.size*.30f);
        // Outer strip must bury its open seam in the parent, including the
        // short axis of each ellipse. Index by each angular sector's last lip.
        if (i%(6*Patch::Rings) == 3+6*(Patch::Rings-3)+1) {
            assert(v.p.z < -.045f*s.size && v.p.z > -.11f*s.size);
            boundary = fmaxf(boundary,v.p.z);
            ++sunk;
        }
        if (v.n.z > .5f) {
            ++forward;
            peak = fmaxf(peak,v.p.z); depth = fminf(depth,v.p.z);
            palette.insert(v.color);
            changed += v.color != aged.color;
            exposed += v.p.z > 0;
        }
        reverse += v.n.z < -.5f;
        assert(v.color != Gold && v.color != Brass && v.color != Silver && v.color != Iron);
    }
    assert(sunk == Patch::Sides && forward && reverse && exposed && changed > forward/2);
    assert(peak-depth > .10f*s.size && palette.size() > 64 && width > .91f*s.size);
    std::printf("D11 zone %d foot %d: radius %.2f mm, lip max %.2f mm, front relief %.2f mm, %zu hues\n",
                s.zone,int(s.foot),1000*width,1000*boundary,1000*(peak-depth),palette.size());
}

void pose(Site s,int hz) {
    Mesh reference,world;
    float cosine = 1, error = 0;
    const float reduced = s.size*.72f;
    assert(Patch::append(reference,{},Up,{1,0,0},s.zone,0,s.foot,reduced));
    for (int i=0;i<2*hz;++i) {
        const float t = float(i)/hz, a = Tau*t;
        const V z = (dir(a)*sinf(a)+Up*cosf(a)).unit();
        const V x = dir(a).right(), y = cross(z,x);
        const V p{110*cosf(a),75*sinf(a),1.53f+.31f*cosf(2*a)};
        world.size = 0;
        assert(Patch::append(world,p,z*1.3f,x*.9f+z*.32f,s.zone,t,s.foot,reduced));
        assert(world.size == reference.size);
        for (int j=0;j<world.size;j+=3) {
            const auto* v = world.data+j;
            const V n = cross(v[1].p-v[0].p,v[2].p-v[0].p);
            assert(n.len() > .000001f);
            const V face = n*(1.f/n.len());
            for (int k=0;k<3;++k) {
                const V d = v[k].p-p;
                const V local{dot(d,x),dot(d,y),dot(d,z)};
                error = fmaxf(error,(local-reference.data[j+k].p).len());
                assert(sq(local.x)+sq(local.y) <= sq(reduced));
                assert(fabsf(v[k].n.len()-1) < .00001f);
                cosine = fminf(cosine,dot(face,v[k].n));
            }
        }
    }
    assert(cosine > .35f && error < .00001f);
    std::printf("D11 %d Hz zone %d foot %d: %d poses, min normal dot %.3f, max error %.5f mm\n",
                hz,s.zone,int(s.foot),2*hz,cosine,error*1000);
}

void tenActors() {
    using Clock = std::chrono::steady_clock;
    Mesh scene;
    auto generate = [&](float t) {
        scene.size = 0;
        for (int i=0;i<10;++i) {
            const auto s = sites[i%4];
            const V p{float(i),.5f,1.3f}, n = dir(t+i);
            assert(Patch::append(scene,p,n,Up,s.zone,t,s.foot));
            assert(Patch::append(scene,p+n*.32f,n*(-1),Up,s.zone,t,s.foot,s.size,true));
        }
        assert(scene.size == 20*Patch::Vertices);
    };
    generate(0);
    auto* const buffer = scene.data;
    std::array<double,201> times{};
    unsigned checksum = 0;
    for (unsigned frame=0;frame<times.size();++frame) {
        const auto begin = Clock::now();
        generate(float(frame)/60);
        times[frame] = std::chrono::duration<double,std::milli>(Clock::now()-begin).count();
        assert(scene.data == buffer);
        checksum += scene.data[frame*17].color;
    }
    std::sort(times.begin(),times.end());
    assert(checksum);
    std::printf("D11 10 actors x 2 ends: %d vertices, %zu bytes used, CPU generation p50 %.3f p95 %.3f ms\n",
                scene.size,scene.size*sizeof(Vertex),times[100],times[190]);
}
} // namespace

int main() {
    invalid();
    for (const auto& s : sites) {
        relief(s);
        for (int hz : {30,60,120}) pose(s,hz);
    }
    tenActors();
}
