#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#define BBAEBIUS_RING_NATIVE
#include "../Source/BBAEBIUS/RingCheck.inl"
#undef BBAEBIUS_RING_NATIVE

int main(){
    using namespace Sand;
    // The sixteen measured eye positions from CP03, rounded by RING_SHOT.
    // Reconstruct the unlogged view ray with FieldCamera's local-space Compose.
    const V recorded[]={{-247.4f,84,152.7f},{-234.3f,-115.5f,152.6f},{-84,-247.4f,152.6f},
        {115.5f,-234.3f,152.6f},{247.4f,-84,152.7f},{234.3f,115.5f,152.7f},
        {84,247.4f,152.7f},{-115.5f,234.3f,152.6f},{10753.8f,84,140.3f},
        {-10753.8f,-84,140.2f},{7872.7f,8242.1f,152.6f},{-8090,-7801.4f,152.7f},
        {69.5f,12054.6f,155.7f},{-69.5f,-12054.6f,155.7f},{-647.4f,84,512.6f},{647.4f,-84,512.6f}};
    const int bearings[]={0,1,2,3,4,5,6,7,0,4,1,5,2,6,0,4};
    Game g;
    int oldRejects=0,replayed=0;
    float minDot=1,maxDot=-1,maxEye=0;
    for(int i=0;i<16;i++){
        g.field=g.playerView=true;
        g.series=i<8?Series::Classic:Series::Story;
        g.level=i>=14?8:1;
        g.requestEntry=false;g.climate.forced=Climate::Clear;g.round();
        const V r=dir(bearings[i]*Tau/8);
        const float turn=i%2?-1.f:1.f;
        V facing=r,origin{};
        if(i>=14)origin=r*(-4)+Up*DeckZ;
        else if(i>=12){origin=r*(g.radius()-1.5f);facing=r*(-1);}
        else if(i>=10){origin=r*(g.radius()-6);facing=(r*.34f-r.right()*(.94f*turn)).unit();}
        else if(i>=8)origin=r*(g.radius()-10);
        g.a.p=origin;g.b.p=origin+facing*8;
        g.a.face=facing;g.b.face=facing*(-1);
        g.yaw=atan2f(facing.y,facing.x)-turn*2.5f*8/60;
        g.elevation=i==8||i==9?-.12f:-.07f;
        for(int n=0;n<23;n++)g.tick(1.f/60,n<8?(turn>0?TurnRight:TurnLeft):0);
        assert((g.forward()-facing).len()<.001f&&dot(g.a.face,facing)>.99f);
        assert(g.distance()>6&&g.saddleWeight()==0);
        const V eye=recorded[i],ray=g.forward()*cosf(g.elevation)-Up*sinf(g.elevation);
        const V side=cross(Up,ray).unit(),up=cross(ray,side);
        const V arm=ray*(-248)+side*84;
        // Sensor support was animated. Recover its height from the recorded
        // eye, allowing for the wall-limited boom in North/South back views.
        const float fraction=dot(eye-origin*100,side)/84;
        const float support=eye.z-arm.z*fraction-origin.z*100-13;
        assert(support>156&&support<159);
        const V pivot=origin*100+Up*(support+13),offset=pivot-eye;
        const V optical=(ray*(fmaxf(90,dot(offset,ray))+.70f*248)+side*(.87f*dot(offset,side))+
            up*(dot(offset,up)-74*cap(1-sq(ray.z/.42f)))).unit();
        const float projection=dot(optical,g.a.face);
        minDot=fminf(minDot,projection);maxDot=fmaxf(maxDot,projection);
        oldRejects+=projection<=.99f;
        const auto check=FRingOptics::Measure(g,support,eye,optical);
        maxEye=fmaxf(maxEye,check.EyeError);
        assert(check.measured());
        assert(!FRingOptics::Measure(g,support,eye,ray).measured());
        assert(!FRingOptics::Measure(g,support,eye,optical*(-1)).measured());
        assert(!FRingOptics::Measure(g,support,eye+side*2,optical).measured());
        assert(!FRingOptics::Measure(g,support,eye,(optical+side*.003f).unit()).measured());
        if(i==12||i==13)assert(!FRingOptics::Measure(g,support,pivot+arm,optical).measured());
        ++replayed;
    }
    std::printf("ring replay=%d old_rejects=%d dot=%.6f..%.6f peak_eye_cm=%.4f\n",replayed,oldRejects,minDot,maxDot,maxEye);
    assert(replayed==16&&oldRejects==16);
}
