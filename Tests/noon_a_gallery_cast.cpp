#include "../Source/BBAEBIUS/GalleryCast.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>

using namespace Sand;
using File=CrowdFile;

static void checkSeats(){
    Dice d;
    GalleryCast plan;
    int people=0,seen[File::People]{},oldClones=0;
    for(int b=0;b<3;++b)for(int s=0;s<Sectors;++s){
        const auto& p=Cavea[b];
        int grid[16][64];
        for(int r=0;r<p.rows;++r){
            int prev=-1,older=-1,oldPrev=-1;
            for(int i=0;i<p.seats;++i){
                grid[r][i]=-1;
                if(passage(b,r,i)||d.roll()<.083f)continue;
                const double angle=AudienceSeats::galleryAngle(b,s,r,i,d.roll()*.21);
                if(AudienceSeats::reserved(b,r,angle))continue;
                const float roll=d.roll();
                const int old=int(roll*File::People);
                oldClones+=old==oldPrev;
                oldPrev=old;
                const int id=plan.next(b,s,r,i,roll);
                assert(id>=0&&id<File::People&&id!=prev&&id!=older);
                if(r)for(int j=i-1;j<=i+1;++j)assert(grid[r-1][j]!=id);
                grid[r][i]=id;older=prev;prev=id;
                d.roll();d.roll();
                const float h=.895f+d.roll()*.177f;
                const V fit=plan.shape(b,s,r,i,h);
                assert(fit.z==h&&fit.x/h>.92f&&fit.x/h<1.06f&&fit.y/h>.927f&&fit.y/h<1.067f);
                ++people;++seen[id];
            }
        }
    }
    assert(people==39589&&oldClones>5500);
    for(int n:seen)assert(n>6150&&n<7050);
    std::printf("occupied=%d neighbours repeated %d -> 0\n",people,oldClones);
}

static void checkDye(){
    File::Vertex verts[4]{};
    for(int i=0;i<4;++i){
        verts[i].position[1]=i%2==0?-18:18;
        verts[i].position[2]=i<2?60:92;
        verts[i].dye[0]=202;verts[i].dye[3]=255;
    }
    File::Word indices[]={0,1,2,1,3,2};
    File::Body body{4,6,1,reinterpret_cast<File::Byte*>(verts),reinterpret_cast<File::Byte*>(indices),nullptr};
    GalleryCast::Dye cloth(body);
    assert(cloth.vertex(body,0).dye[0]<150);
    for(auto v:cloth.tag)assert(v==0);
    verts[3].face[0]=.3f;
    GalleryCast::Dye skin(body);
    for(auto v:skin.tag)assert(v==255);
    verts[3].face[0]=0;verts[3].dye[3]=30;
    GalleryCast::Dye custom(body);
    for(auto v:custom.tag)assert(v==255);
    assert(custom.vertex(body,3).dye[3]==30);
    verts[3].dye[3]=255;
    for(auto& v:verts)v.position[2]=v.position[2]<61?121:142;
    GalleryCast::Dye mantle(body);
    for(auto v:mantle.tag)assert(v==32);
}

static void checkTeamBake(const char* path){
    std::ifstream file(path,std::ios::binary);
    assert(file.good());
    const std::vector<File::Byte> data((std::istreambuf_iterator<char>(file)),{});
    File crowd;
    assert(crowd.parse(data.data(),data.size()));
    unsigned allTagged=0,allFaces=0;
    for(const auto& level:crowd.bodies)for(const auto& b:level){
        const GalleryCast::Dye dye(b);
        unsigned tagged=0,faces=0;
        for(unsigned i=0;i<b.points;++i){
            const auto before=b.vertex(i),after=dye.vertex(b,i);
            assert(!std::memcmp(&before,&after,offsetof(File::Vertex,dye)));
            if(before.face[0]>.0001f){++faces;assert(!std::memcmp(&before,&after,sizeof(before)));}
            if(dye.tag[i]!=255){++tagged;assert(before.position[2]>=18&&before.position[2]<=149);}
        }
        for(unsigned i=0;i<b.indices;i+=3){
            const auto kind=dye.tag[b.index(i)];
            assert(kind==dye.tag[b.index(i+1)]&&kind==dye.tag[b.index(i+2)]);
        }
        std::printf("cloth=%u / %u atlas=%u\n",tagged,b.points,faces);
        assert(tagged>32&&faces>0);
        allTagged+=tagged;allFaces+=faces;
    }
    std::printf("18 meshes cloth=%u atlas preserved=%u\n",allTagged,allFaces);
}
int main(int argc,char** argv){
    checkSeats();
    checkDye();
    if(argc>1)checkTeamBake(argv[1]);
}
