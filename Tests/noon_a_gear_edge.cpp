#define BBAEBIUS_EDGE_TEST
#include "../Source/BBAEBIUS/EdgeRig.inl"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;

struct Face {
    struct Buffer {int n=3;int Num()const{return n;}} ProcVertexBuffer;
    bool bSectionVisible=true;
};
struct Piece {
    Face face{};
    Piece* parent=nullptr;
    bool visible=true;
    bool IsVisible()const{return visible;}
    Piece* GetAttachParent()const{return parent;}
    Face* GetProcMeshSection(int){return &face;}
};
int main(){
    using Edge=MeasuredStrike;
    Piece sword,stub;
    assert(Edge::attachedEdge(&sword,&stub,false)==&sword);
    sword.face.bSectionVisible=false;
    assert(!Edge::attachedEdge(&sword,&stub,false));
    assert(!Edge::attachedEdge(&sword,&stub,true));
    stub.parent=&sword;
    assert(Edge::attachedEdge(&sword,&stub,true)==&stub);
    stub.visible=false;assert(!Edge::attachedEdge(&sword,&stub,true));
    stub.visible=true;stub.face.ProcVertexBuffer.n=0;
    assert(!Edge::attachedEdge(&sword,&stub,true));
    stub.face.ProcVertexBuffer.n=3;sword.visible=false;
    assert(!Edge::attachedEdge(&sword,&stub,true));
    for(auto kit:{School::Open,School::Thraex,School::Murmillo,School::Secutor,School::Hoplomachus,School::Retiarius})
    for(bool mace:{false,true}){
        const auto rem=WeaponRemnant::profile(kit,mace);
        FallingBlade::Frame frame;
        Edge::handShape(frame,kit,mace,false);
        const auto full=frame.blade;
        Edge::handShape(frame,kit,mace,true);
        assert(!frame.extras&&!frame.extra[0].radius&&!frame.extra[1].radius);
        assert(fabsf(frame.blade.b.z+frame.blade.radius-rem.length)<1.e-5f);
        const Segment oldTip{full.b,full.b,.02f};
        assert(closest(frame.blade,oldTip).dist2>sq(frame.blade.radius+oldTip.radius));
    }
    std::puts("No hidden, detached or empty edge. All 12 retained shapes exclude the old tip.");
}
