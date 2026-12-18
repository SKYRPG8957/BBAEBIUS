// Exercise the mesh submitted to ForgePiece, without an Unreal installation.
// Test-space dimensions are millimetres from the ankle socket.
#define BBAEBIUS_CALIGA_GEOMETRY_ONLY
#include "../Source/BBAEBIUS/Armory.inl"
#undef BBAEBIUS_CALIGA_GEOMETRY_ONLY
#include "../Source/BBAEBIUS/RideDrive.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace Sand;
using Sole=Footing::Sole;
int errors=0;
#define CHECK(e) do { if(!(e)){if(errors<12)std::fprintf(stderr,"line %d, %s\n",__LINE__,#e);++errors;} } while(false)
V mm(const Vertex& v){return v.p*1000;}
bool close(float x,float y,float e=.001f){return std::fabs(x-y)<e;}

float first(const Mesh& m,V origin,V d){
    float best=1000;
    for(int i=0;i<m.size;i+=3){
        const V a=mm(m.data[i]),b=mm(m.data[i+1])-a,c=mm(m.data[i+2])-a;
        const V h=cross(d,c),s=origin-a,q=cross(s,b);
        const float det=dot(b,h);
        if(std::fabs(det)<.00001f)continue;
        const float u=dot(s,h)/det,v=dot(d,q)/det,t=dot(c,q)/det;
        if(u>=-.00001f&&v>=-.00001f&&u+v<=1.00001f&&t>=0)best=fminf(best,t);
    }
    return best;
}

void shape(const Mesh& m,int sign){
    // Keep the geometry in the 32768-vertex Mesh allocation. Watch every
    // normal including the rolled edges and both ends of each leather cord.
    CHECK(m.size>0&&m.size%3==0&&m.size<=32768);
    float rise=999,heel=999,toe=-999,outer=-999,medial=999,top=-999;
    int fittings=0;
    for(int i=0;i<m.size;i+=3){
        const Vertex* v=m.data+i;
        const V n=cross(mm(v[1])-mm(v[0]),mm(v[2])-mm(v[0]));
        CHECK(n.len()>.001f);
        if(v[0].color==Brass||v[0].color==Gilt)++fittings;
        for(int j=0;j<3;++j){
            const V p=mm(v[j]);
            CHECK(std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z));
            CHECK(close(v[j].n.len(),1,.00031f)&&dot(n,v[j].n)>0);
            heel=fminf(heel,p.x);toe=fmaxf(toe,p.x);top=fmaxf(top,p.z);
            outer=fmaxf(outer,p.y*sign);medial=fminf(medial,p.y*sign);
            const float raised=10*(Sole::curve(p.x*.1f)+Sole::MaxDent-SaddleFit::Depth);
            rise=fminf(rise,p.z-raised);
        }
    }
    CHECK(heel>=-62&&heel<=-58&&toe>=176&&toe<179);
    CHECK(medial>-52&&medial<-46&&outer>=72.8f&&outer<75);
    CHECK(top<0&&top>-13);
    CHECK(rise>4.3f&&rise<5.2f);
    CHECK(fittings>=200);
    // Sample the bearing on the deforming sole, including both sides at
    // the stirrup and the narrower waist. The bottom of the welt must be
    // above a fully compressed contact patch and overlap its top surface.
    const float depth=10*SaddleFit::Depth;
    CHECK(close(depth,124.8f)&&close(10*SaddleFit::Toe,92.5f));
    for(int r=1;r<Sole::Rows-1;++r){
        float x=10*Sole::x(r),z=10*Sole::curve(Sole::x(r))-depth;
        for(int c:{1,Sole::Cols/2,Sole::Cols-2}){
            const float y=10*Sole::y(r,c,float(sign));
            const float gap=first(m,{x,y,z},Up);
            CHECK(gap>10*Sole::MaxDent+4&&gap<14.8f);
        }
    }
    auto above=[&](float x,float y){return first(m,{x,y*sign,0},Up*(-1));};
    // Four separate instep straps with openings and an open toe box.
    CHECK(close(above(67,0),11,2)&&close(above(87,0),35,2));
    CHECK(close(above(104,0),48,2)&&close(above(132,0),62,2));
    CHECK(above(96,0)>100&&above(117,0)>100);
    CHECK(above(153,20)>100&&above(143,49)>100);
    CHECK(first(m,{-80,0,-55},{1,0,0})<29);
    CHECK(first(m,{-80,10.f*sign,-55},{1,0,0})>90);
    // The lateral edge of the rig is further from the ankle than the
    // medial edge. Check the inside of the leather from the toe side.
    CHECK(first(m,{97,0,-88},{0,float(sign),0})>67);
    CHECK(first(m,{97,0,-88},{0,float(sign),0})<71);
    CHECK(first(m,{97,0,-88},{0,float(-sign),0})>26);
    CHECK(first(m,{97,0,-88},{0,float(-sign),0})<31);
}
} // namespace

int main(){
    using namespace Sand;
    Mesh right,left;
    ArenaCaliga::make(right,false);ArenaCaliga::make(left,true);
    shape(right,1);shape(left,-1);
    CHECK(right.size==left.size);
    if(errors)return EXIT_FAILURE;
    for(int i=0;i<right.size;i+=3)for(int j=0;j<3;++j){
        Vertex a=right.data[i+j];
        const Vertex& b=left.data[i+(3-j)%3];
        a.p.y=-a.p.y;a.n.y=-a.n.y;
        CHECK((a.p-b.p).len()<1.e-6f&&(a.n-b.n).len()<1.e-6f&&a.color==b.color);
    }
    // Appending a left shoe must not reflect any existing vertices.
    Mesh both;
    ArenaCaliga::make(both,false);ArenaCaliga::make(both,true);
    CHECK(both.size==right.size+left.size);
    for(int i=0;i<both.size;++i){
        const Vertex& a=both.data[i];
        const Vertex& b=i<right.size?right.data[i]:left.data[i-right.size];
        CHECK((a.p-b.p).len()<1.e-6f&&(a.n-b.n).len()<1.e-6f&&a.color==b.color);
    }
    if(errors)return EXIT_FAILURE;
    std::printf("Caliga: %d triangles, 2 feet, %d loaded tread probes, mirrored normals and append OK\n",
                right.size/3,6*(Sole::Rows-2));
    return EXIT_SUCCESS;
}
