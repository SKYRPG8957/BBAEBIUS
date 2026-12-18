#include "../Source/BBAEBIUS/Terraces.h"
#include <cassert>
#include <cstdio>
using namespace Sand;

static void replay(int hz){
    Game g;g.field=g.playerView=true;g.restart();
    g.a.p=dir(.72f)*114;g.b.p=g.a.p+dir(.72f).right()*1.52f;
    g.yaw=.72f+Tau*.25f;
    g.phase=Reward;
    Spectacle s;
    Mesh mesh;
    const auto rng=g.rng;
    const auto purse=g.purse;
    int peak=0,visible=0,turned=0,shown=0,releases=0;
    V last[2]{};
    bool sampled[2]={};
    float highSpeed=0;
    float low=100;
    const float dt=1.f/hz;
    for(int tick=0;tick<int(2.65f*hz);++tick){
        s.step(g,dt,false,true);
        assert(s.activeFlowers<=96&&s.thrown==76&&s.launched<=76);
        assert(s.salute.count>=9);
        int picked=0;
        for(int i=0;i<2;++i){
            const auto& hand=s.hands[i];
            assert(hand.seat>=0);
            const auto pose=s.bouquetPose(hand.seat);
            assert(pose.influence>=0&&pose.influence<=1&&pose.grip>=0&&pose.grip<=1);
            if(!pose.influence)continue;
            ++picked;
            if(sampled[i])highSpeed=fmaxf(highSpeed,(last[i]-pose.centre).len()/dt);
            sampled[i]=true;last[i]=pose.centre;
            if(hand.slot<0){
                assert(s.salute.seats[hand.seat]==RailSalute::Due);
                if(pose.influence>=.999f){
                    ++shown;
                    assert(s.activeFlowers>0&&pose.grip>.32f);
                }
                continue;
            }
            const auto& f=s.flowers.at(hand.slot);
            if(f.age==0){
                ++releases;
                const auto& stem=s.stems[hand.slot];
                assert(stem.spray&&!stem.wreath&&stem.dye==hand.seed%5u);
                assert(std::abs(f.angle-hand.angle)<.0001f);
                assert((f.p-pose.centre).len()<.0001f&&(f.v-hand.departure).len()<.0001f);
            }
        }
        assert(picked<=2);
        if(tick%(hz/10)==0){
            s.petals(mesh,0);
            peak=fmaxf(float(peak),float(mesh.size/3));
            for(int k=0;k<mesh.size;++k){
                const auto& v=mesh.data[k];
                assert(std::isfinite(v.p.len())&&fabsf(v.n.len()-1)<.0003f);
                low=fminf(low,v.p.z);
            }
        }
        for(int k=0;k<s.MaxFlowers;++k){
            const auto& f=s.flowers.at(k);
            if(!f.active)continue;
            assert(!f.touched);
            if(!s.stems[k].spray)continue;
            if(!f.landed&&s.stems[k].wreath&&fabsf(f.spin)>1)++turned;
            if(f.p.z<2.26f){
                const auto flat=f.p-Up*f.p.z;
                assert((flat-g.a.p).len()>.878f&&(flat-g.b.p).len()>.878f);
            }
        }
    }
    int rings=0,close=0,nearRings=0;
    for(int i=0;i<s.salute.count;++i){
        const auto id=s.salute.first[i].seat;
        const auto start=RailAct::release(id);
        int matches=0;
        for(int k=0;k<s.MaxFlowers;++k){
            const auto& stem=s.stems[k];
            if((stem.hand-start).len()>.0001f)continue;
            ++matches;
            assert(stem.spray);
            const auto& f=s.flowers.at(k);
            assert(f.active&&f.landed);
            if((g.a.p-f.p).len()<4.5f)++visible;
            nearRings+=stem.wreath;
        }
        assert(matches==1&&s.salute.seats[id]==RailSalute::Used);
    }
    for(auto& stem:s.stems){rings+=stem.wreath;close+=stem.spray;}
    std::printf("%dHz launched=%d reserved=%d local=%d within4.5m=%d rings=%d near=%d low=%.6f peakTriangles=%d\n",
        hz,s.launched,s.salute.count,close,visible,rings,nearRings,low,peak);
    std::fflush(stdout);
    std::printf("Hands releases=%d heldSteps=%d maxSpeed=%.3fm/s\n",releases,shown,highSpeed);
    std::fflush(stdout);
    assert(shown>=hz/5&&releases==2&&highSpeed<12);
    for(const auto& hand:s.hands)assert(!s.bouquetPose(hand.seat).influence);
    assert(visible>=8&&rings==5&&nearRings==2&&turned&&s.launched==76);
    assert(low>=-.0002f&&low<.0001f&&peak<45000);
    assert(s.sequence==1&&s.event.kind==Spectacle::Reaction::Victory);
    auto end=g.rng,initial=rng;
    assert(end.roll()==initial.roll()&&g.purse.gold==purse.gold&&g.purse.paidBout==purse.paidBout);
    s.step(g,dt,true,true);s.petals(mesh,0);
    assert(!s.activeFlowers&&!s.launched&&!s.thrown&&!mesh.size&&!s.salute.active);
    for(const auto& hand:s.hands)assert(hand.seat==-1&&hand.slot==-1);
    g.restart();g.phase=Defeat;
    s.step(g,dt,false,true);
    assert(!s.activeFlowers&&s.event.kind==Spectacle::Reaction::Defeat);
}

int main(){for(int hz:{30,60,120})replay(hz);}
