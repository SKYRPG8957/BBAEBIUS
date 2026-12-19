#include "../Source/BBAEBIUS/SkinImpact.inl"
#include <cassert>
#include <limits>

using namespace Sand;

static WoundMark measured(Fighter& victim,bool point,V velocity={0,0,-8}){
    const Move action=point?Thrust:Smash;
    auto& h=victim.note(point?Leg:Arm,action,false,false,.84f);
    auto& hit=h.measured;
    hit.zone=h.zone;hit.time=.4f;hit.bone=7;hit.point={.03f,.08f,-.021f};
    hit.normal=Up;hit.relative=velocity;
    WoundResponse trace;
    auto mark=trace.record(0,h.serial,victim,hit,action,h.load,h.protection);
    h.depth=mark.depth;
    return mark;
}

int main(){
    using R=SkinRelief;
    Fighter victim,source;
    source.weapon=1;
    const auto m=measured(victim,false);
    const auto saved=victim;
    assert(R::request(source,victim,m));
    auto altered=m;
    altered.zone=Chest;
    assert(!R::request(source,victim,altered));
    altered=m;altered.layer=WoundLayer::Leather;
    assert(!R::request(source,victim,altered));
    altered.layer=WoundLayer::Plate;
    assert(!R::request(source,victim,altered));
    altered=m;altered.normal.x=std::numeric_limits<float>::quiet_NaN();
    assert(!R::request(source,victim,altered));
    altered=m;altered.action=Bash;
    assert(!R::request(source,victim,altered));
    source.weapon=0;
    assert(!R::request(source,victim,m));
    source.weapon=1;source.gear.weaponBroken=true;
    assert(!R::request(source,victim,m));
    source.gear.weaponBroken=false;
    for(int k=0;k<8;++k){
        auto duplicate=victim;
        auto& h=duplicate.touches[m.serial%Fighter::TouchCount];
        if(k==0)h.measured.shield=true;
        if(k==1)h.guarded=true;
        if(k==2)h.parried=true;
        if(k==3)h.measured.bone+=1;
        if(k==4)h.serial+=Fighter::TouchCount;
        if(k==5)h.measured.time=2;
        if(k==6)h.detached=true;
        if(k==7)h.right=true;
        assert(!R::request(source,duplicate,m));
    }
    assert(victim.hp==saved.hp&&victim.touchSerial==saved.touchSerial&&
           victim.armor==saved.armor&&victim.touch(m.serial).depth==saved.touch(m.serial).depth);
    auto dying=victim;
    dying.severed=true;assert(!R::present(dying,m));
    dying=saved;dying.hp=0;assert(!R::present(dying,m));
    dying=saved;dying.headLost=true;assert(!R::present(dying,m));
    const auto p=measured(victim,true,{6,0,-7});
    assert(p.kind==WoundKind::Puncture&&!R::request(source,victim,p));
    source.school=School::Hoplomachus;assert(R::request(source,victim,p));
    source.school=School::Retiarius;assert(R::request(source,victim,p));
    source.school=School::Thraex;assert(!R::request(source,victim,p));
    dying=victim;dying.legLost=true;assert(!R::present(dying,p));
    R crush,groove,opposite,weak;
    assert(crush.begin(m,m.point,Up)&&groove.begin(p,p.point,Up));
    assert(!opposite.begin(p,p.point,Up*(-1)));
    auto reverse=p;reverse.relative.x*=-1;
    assert(opposite.begin(reverse,p.point,Up));
    assert(crush.height({},false)<-.002f&&crush.height({},true)>.001f);
    assert(groove.height({},false)<-.002f&&groove.height({},true)<-.001f);
    assert(groove.length>groove.width*2&&groove.width<crush.width*.5f);
    assert(groove.height(groove.project(p.point+V{.013f,0,0}),false)!=0);
    assert(groove.height(groove.project(p.point+V{0,.013f,0}),false)==0);
    assert(groove.height(groove.project(p.point+V{.013f,0,0}),true)>
        opposite.height(opposite.project(p.point+V{.013f,0,0}),true));
    assert(groove.normalDelta({0,.25f,0},false).len()>.06f);
    assert(crush.height({0,0,-1.1f},false)==0&&crush.height({1,0,0},true)==0);
    auto faint=m;faint.severity=.18f;faint.depth=.18f;
    assert(weak.begin(faint,m.point,Up));
    assert(crush.height({},false)<weak.height({},false));
    assert(crush.pigment({},0)!=crush.pigment({},1));
    assert(groove.pigment({},0)!=groove.pigment({.71f,0,0},0));

    // Real shell, distinct covering layer, reversed indices and a remote face.
    const V a={-.01f,-.01f,.002f},b={.01f,-.01f,.002f},c={0,.01f,.002f};
    float bare=0,shell=0;V face{};
    assert(R::cast(a,b,c,{},Up,bare,face)&&face.z>.99f);
    assert(R::cast(c+Up*.004f,b+Up*.004f,a+Up*.004f,{},Up,shell,face));
    assert(shell>bare&&face.z>.99f);
    assert(!R::cast(a,b,c,{.015f,0,0},Up,bare,face));
    assert(!R::cast(a,a,c,{},Up,bare,face));
    assert(!R::cast(a,b,c,{0,0,-.11f},Up,bare,face));
    R::Corner out[R::Limit];
    const V x={-2,-2,0},y={2,-2,0},z={0,2,0};
    const int n=R::clip(x,y,z,out);
    assert(n>3&&n<=R::Limit);
    for(int i=0;i<n;++i){
        const auto bary=out[i].bary;
        assert(bary.x>=-.0001f&&bary.y>=-.0001f&&bary.z>=-.0001f);
        assert(fabsf(bary.x+bary.y+bary.z-1)<.0001f);
        assert((x*bary.x+y*bary.y+z*bary.z-out[i].uv).len()<.0001f);
        assert(out[i].uv.len()<1);
    }
    assert(!R::clip(x+Up,y+Up,z+Up,out));
    assert(!R::clip(x+V{4,0,0},y+V{4,0,0},z+V{4,0,0},out));

    // Faces entirely inside must retain their original indices. Faces
    // spanning an opening still need clipping even if all corners are far.
    const V insideA={.4f,.4f,.42f},insideB={-.6f,.2f,-.42f},insideC={-.4f,-.4f,.24f};
    assert(R::clip(insideA,insideB,insideC,out)==3);
    assert(out[0].bary.x==1&&out[1].bary.y==1&&out[2].bary.z==1);
    assert(R::clip(x*5,y*5,z*5,out)>=8);
    assert(R::clip({.87f,0,0},{.9f,.02f,.15f},{.94f,.6f,.2f},out)==0);
    assert(R::clip({.8f,.8f,0},{.7f,.73f,0},{.81f,.74f,0},out)==0);
    assert(R::clip({.62f,.62f,0},{.7f,.1f,0},{.1f,.7f,0},out)==4);
    assert(R::clip({.4f,.2f,.78f},{.4f,-.2f,.78f},{-.2f,.2f,.78f},out)==3);
    Dice random;
    for(int round=0;round<4096;++round){
        auto sample=[&](){return V{random.roll()*8-4,random.roll()*8-4,random.roll()*2-1};};
        const V va=sample(),vb=sample(),vc=sample();
        const int count=R::clip(va,vb,vc,out);
        for(int i=0;i<count;++i){
            const V weights=out[i].bary,uv=out[i].uv;
            assert(fabsf(uv.x)<.8501f&&fabsf(uv.y)<.8501f&&fabsf(uv.z)<.7801f);
            assert(fabsf(uv.x)+fabsf(uv.y)<1.2022f);
            assert((va*weights.x+vb*weights.y+vc*weights.z-uv).len()<.0001f);
        }
    }

    // Same contact consumes once. A third distinct hit evicts the oldest.
    R::History one={m.serial,m.bone,m.point,m.normal,.1f};
    R::History two={p.serial,p.bone+1,p.point,p.normal,.2f};
    assert(R::choose(one,two,m)<0);
    auto next=m;next.serial=p.serial+1;next.point.x+=.004f;
    assert(R::choose(one,two,next)==0);
    next.bone=two.bone;
    assert(R::choose(one,two,next)==1);
    next.point.x+=.21f;
    assert(R::choose(one,two,next)==0);
    assert(R::choose(one,{},next)==1);
    auto w=R::weights(0,true);assert(w.press==1&&w.swell==0);
    assert(R::nearby(5,false)&&R::nearby(6,true)&&!R::nearby(7,true)&&!R::nearby(6,false));
    for(int i=0;i<120;++i){
        auto blend=R::weights(i/120.f,true);
        assert(fabsf(blend.press+blend.swell-1)<.0001f&&blend.press<=w.press);
        w=blend;
    }
    assert(w.swell==1&&w.press==0);
    assert(!R::weights(.4f,false).press&&!R::weights(.4f,false).swell);
    assert(!R::weights(-.1f,true).press&&!R::weights(-.1f,true).swell);
    assert(R::weights(2,true).swell==1);
}
