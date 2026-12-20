#include "../Source/BBAEBIUS/Footing.h"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

using namespace Sand::Footing;
#define CHECK(x) do { if(!(x)){std::fprintf(stderr,"%d: %s\n",__LINE__,#x);std::abort();} } while(false)
static bool close(float a,float b,float eps=.001f){return std::fabs(a-b)<eps;}

static void stones(){
    Terrain ground;
    ground.add({150,0,0,1,5,2,1.6f});
    ground.add({150,0,0,1,5,2,.6f});
    auto patch=ground.nearby(149,0);
    CHECK(patch.count==2 && close(patch.height(150,0),1.6f));
    CHECK(patch.height(150,4)>0 && patch.height(154,0)==0);
    CHECK(ground.nearby(-12000,0).count==0);
    for(int i=0;i<32;++i)ground.add({-11999.f+i,0,1,0,1,1,.4f});
    patch=ground.nearby(-12000,0);
    CHECK(patch.count==Patch::Limit && patch.height(-11999,0)>.39f);
    for(int i=1;i<patch.count;++i)CHECK(patch.stones[i].x>patch.stones[i-1].x);
    CHECK(Sole::width(15)>Sole::width(9)&&Sole::curve(21)>Sole::curve(10));
}

static void footfall(int hz){
    const float dt=1.f/hz;
    Terrain terrain;
    terrain.add({11,Sole::y(18,10),1,0,3,2,1.65f});
    auto patch=terrain.nearby(0,0);
    Foot right,left;
    Contact contact;
    Contact other;
    other.y=-21;
    for(int k=0;k<hz/2;++k){
        right.step(contact,patch,dt);
        left.step(other,patch,dt);
    }
    CHECK(right.planted&&right.load>.999f&&right.roll>0&&right.pitch>0);
    CHECK(left.planted&&left.lift==0&&left.roll==0&&left.pitch==0);
    CHECK(right.lift>0 && right.lift<1.65f);
    const float dent=Sole::dent(patch.height(11,Sole::y(18,10)),right.lift,right.load);
    CHECK(dent>.2f && dent<=Sole::MaxDent);
    CHECK(Sole::dent(patch.height(11,-3),right.lift,right.load)==0);
    CHECK(Sole::dent(1.65f,0,0)==0);
    CHECK(Sole::dent(0,-.014f,1)==0); // Flat floor numerical overlap is not a stone.
    contact.x=4;
    for(int k=0;k<hz/3;++k)right.step(contact,patch,dt);
    CHECK(close(right.dx,-4,.01f));
    contact.z=12;
    for(int k=0;k<hz/2;++k)right.step(contact,patch,dt);
    CHECK(!right.planted&&right.load<.001f&&close(right.lift,0)&&close(right.dx,0));
    contact.x=-60;contact.z=0;
    right.step(contact,patch,.24f);
    CHECK(right.planted&&right.dx==0&&right.lift==0);
    std::printf("%d Hz, outer forefoot compression %.2f cm, off-foot lift %.2f cm\n",hz,dent,left.lift);
}

static void separateSoles(int hz){
    // Positive and negative sand elevations, with a pebble under either
    // foot. Compare the entire other shoe to the same patch without it.
    for(float x:{-30.f,30.f})for(float sign:{-1.f,1.f}){
        Terrain terrain;
        terrain.shapeSand();
        const float dt=1.f/hz,y=19*sign;
        const auto plain=terrain.nearby(x,0);
        terrain.add({x+11,y,1,0,6.6f,5,2.17f});
        const auto patch=terrain.nearby(x,0);
        CHECK(patch.count==1);
        const float base=patch.sand(x+11,y);
        CHECK(std::fabs(base)>.1f);
        CHECK(close(Sole::dentAt(patch,x+11,y,base+1.9f,1),.27f));
        CHECK(close(Sole::dentAt(patch,x+11,y,base+1.9f,.5f),.135f));
        CHECK(Sole::dentAt(patch,x+11,y,base+2.18f,1)==0);
        CHECK(Sole::dentAt(patch,x+11,y,base,0)==0);
        CHECK(Sole::dentAt(patch,x+11,y,base-1,1)==Sole::MaxDent);
        CHECK(Sole::dentAt(plain,x+11,y,base-1,1)==0);
        Contact other;
        other.x=x;other.y=-y;other.outside=-sign;
        Foot before,after;
        for(int i=0;i<hz/2;++i){
            before.step(other,plain,dt);
            after.step(other,patch,dt);
        }
        CHECK(close(before.lift,after.lift)&&close(before.load,after.load));
        CHECK(close(before.pitch,after.pitch)&&close(before.roll,after.roll));
        for(int i=0;i<Sole::Rows;++i)for(int j=0;j<Sole::Cols;++j){
            const float px=x+Sole::x(i),py=-y+Sole::y(i,j,-sign);
            CHECK(Sole::dentAt(patch,px,py,patch.sand(px,py)-.1f,1)==0);
        }
    }
}

static Balance shoulder(int hz,float side){
    Balance b;
    CHECK(!b.hit(side,-side,0,.4f)); // grazing
    CHECK(b.hit(side,-side,.5f,5.8f));
    const float dt=1.f/hz;
    for(int k=0;k<hz/5;++k){
        b.advance(dt,true);
        CHECK(!b.hit(side,-side,.5f,5.8f));
    }
    CHECK(b.side*side<-.05f&&b.step*side<-2&&b.twist*side>0);
    Balance peak=b;
    b.advance(.4f,true);
    CHECK(!b.hit(side,-side,.5f,5.8f));
    for(int k=0;k<hz*2;++k)b.advance(dt,false);
    CHECK(close(b.side,0)&&close(b.step,0)&&close(b.twist,0));
    CHECK(b.hit(side,-side,.5f,5.8f));
    return peak;
}

int main(){
    stones();
    auto ref=shoulder(60,1);
    for(int hz:{30,60,120}){
        footfall(hz);
        separateSoles(hz);
        auto r=shoulder(hz,1),l=shoulder(hz,-1);
        CHECK(close(r.side,ref.side)&&close(r.step,ref.step)&&close(r.twist,ref.twist));
        CHECK(close(r.side,-l.side)&&close(r.twist,-l.twist)&&close(r.step,-l.step)&&close(r.back,l.back));
        Balance slow;
        CHECK(slow.hit(1,-1,.5f,1.3f));
        slow.advance(.2f,false);
        CHECK(std::fabs(slow.side)<std::fabs(r.side)*.25f);
    }
    std::puts("Foot plant, sole contact and mirrored shoulder response passed");
}
