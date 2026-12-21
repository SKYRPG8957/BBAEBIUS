#define BBAEBIUS_MERCHANT_FIT_ONLY
#include "../Source/BBAEBIUS/ArmoryScene.inl"
#include <cassert>
#include <cstdio>
using namespace Sand;
using namespace Sand::Shop;
void inspect(Game& g,Visit& v,int id,int form){
    ++g.boutId;g.phase=Reward;g.wait=1.f;
    g.purse.settle(g.boutId,8,false);
    v.begin(g,0);v.openCatalog(g);
    v.stage=Visit::Inspect;v.reach=v.blend=1;v.display=v.wanted=id;
    v.form=v.pendingForm=g.purse.model(id);
    for(int loop=0;v.form!=form;++loop){
        assert(loop<Armorer::forms(id));
        const int next=(v.form+1)%Armorer::forms(id);
        v.advance(g,.05f,Forward,0,0,0);
        assert(v.stage==Visit::Inspect&&v.form==next);
        for(int i=0;i<20;++i)v.advance(g,.05f,0,0,0,0);
        assert(v.stage==Visit::Inspect);
    }
    assert(v.sample()==Armorer::shelf(id,form));
}
int main(){
    Game g;Visit v;g.purse.gold=8000;
    g.extendedStory=true;
    int prior[Armorer::Count]={};
    for(int type=0;type<Armorer::Forms;++type)for(int id:Visit::slots){
        if(type>=Armorer::forms(id)){assert(g.purse.quote(id,type)==-1);continue;}
        inspect(g,v,id,type);
        int gold=g.purse.gold;
        const auto stand=v.view();
        for(int j=0;j<30;++j){
            v.advance(g,1.f/60,Guard,-.032f,.7f);
            assert(v.stage==Visit::Inspect&&v.display==id&&v.form==type);
            // Inspection descends from the wider ledger view to the hilt.
            assert(v.eye().z>=1.685f&&v.eye().z<=stand.eye.z+.001f);
        }
        if(Armorer::primary(id)){
            assert(v.detail()==1&&v.inspectPan<-.42f);
            assert((v.eye()-stand.eye).len()>.72f);
            for(int j=0;j<62;++j)v.advance(g,1.f/60,Guard,.034f,-.44f);
            assert(v.inspectPan>.42f&&v.inspectPan<=.435f);
            const auto forward=v.direction();
            assert(dot(forward,V{-.216f,v.inspectPan,1.117f}-v.eye())>.74f);
            const float start=v.inspectPan;
            v.advance(g,.04f,Guard,NAN);
            assert(v.inspectPan==start&&std::isfinite(v.eye().len()));
        }else assert(!v.detail()&&!v.inspectPan);
        for(int j=0;j<15;++j)v.advance(g,1.f/60,0);
        assert(!v.detail()&&!v.inspectPan&&(v.eye()-stand.eye).len()<.0001f);
        assert(g.purse.gold==gold&&!v.sold);
        v.advance(g,.05f,Shove,0,0,0);
        auto& p=g.purse;
        assert(v.sold&&p.tier(id)==type+1&&p.has(id,type));
        assert(p.gold==gold-p.quote(id,type));
        const int coins=p.gold;
        assert(!p.order(g.boutId,id,type+2,g.upgrades,type));
        for(int i=0;i<65;++i)v.advance(g,.05f,Shove,0,0,0);
        assert(p.gold==coins&&p.model(id)==type&&v.stored(id));
        Mesh mesh,pads;
        Merchant::displayPiece(mesh,pads,id,type);
        assert(mesh.size>200&&mesh.size%3==0);
        V lo{10,10,10},hi{-10,-10,-10};
        for(int k=0;k<mesh.size;++k){
            V a=mesh.data[k].p;
            assert(std::isfinite(a.len())&&std::isfinite(mesh.data[k].n.len()));
            lo={fminf(lo.x,a.x),fminf(lo.y,a.y),fminf(lo.z,a.z)};
            hi={fmaxf(hi.x,a.x),fmaxf(hi.y,a.y),fmaxf(hi.z,a.z)};
        }
        std::printf("stock %d:%d geometry %d x %.3f %.3f y %.3f %.3f z %.3f %.3f\n",id,type,mesh.size,lo.x,hi.x,lo.y,hi.y,lo.z,hi.z);
        std::fflush(stdout);
        assert(lo.z>=Pad-.0001f&&lo.y>-.74f&&hi.y<.74f);
        prior[id]+=mesh.size;
        Merchant::wallPiece(mesh,pads,id,type);
        for(int k=0;k<mesh.size;++k){
            auto a=mesh.data[k].p;
            assert(std::isfinite(a.len())&&a.z>1.99f&&a.z<2.91f);
        }
        Shop::fitPlayer(g);
        assert(g.a.fittings.hand==p.model(p.weapon));
        assert(g.a.bareHead==((g.a.fittings.outfit(0)&4)==0));
    }
    for(int id:Visit::slots){
        assert(prior[id]>0);
        v.rackId=id;v.rack=true;v.stock(g.purse);
        for(int form=0;form<Armorer::forms(id);++form){
            const int coins=g.purse.gold;
            v.visitRack(g.purse,.02f,Forward,0,false);
            assert(v.shown[id]==form);
            v.visitRack(g.purse,.02f,0,0,true);
            assert(v.wearing(g.purse,id,form)&&g.purse.gold==coins);
        }
    }
    auto data=g.purse.save();Armorer p;
    int stats[3]={};
    assert(p.restore(data,g.boutId,stats)&&p.models==g.purse.models&&p.masks==g.purse.masks);
    data.models[0]=99;assert(!p.restore(data,g.boutId,stats));
    data.version=1;assert(p.restore(data,g.boutId,stats)&&p.model(0)==0&&p.has(0,0));
    assert(!g.purse.wear(-1,0)&&!g.purse.wear(Armorer::Mace,4)&&!g.purse.wear(Armorer::Shield,3));
    for(int id:{Armorer::Mace,Armorer::Spear,Armorer::Sword})for(int form=0;form<Armorer::forms(id);++form){
        assert(g.purse.wear(id,form));
        g.round();Shop::fitPlayer(g);
        auto& a=g.a;
        assert(a.weapon==(id==Armorer::Mace));
        assert(a.edgeSchool()==(id==Armorer::Spear?(form==2?School::Retiarius:School::Hoplomachus):
                     id==Armorer::Sword&&form==2?School::Thraex:School::Open));
        assert(a.boardSchool()==School::Open&&a.hasShield());
        a.start(a.weapon?Smash:Thrust,.75f,false,BladeLine::High);
        assert(a.wind>.09f&&a.swing>0&&g.mountedPower(a,a.face)>0);
    }
    std::puts("21 smith models, purchase, transfer, rack, equipped rig and migration OK");
}
