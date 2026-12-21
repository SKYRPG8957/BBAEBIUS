#include <initializer_list>
#include "CloseFoley.h"
#include <vector>
#include <iterator>
#include <fstream>
#include <cassert>
#include <cstdio>
using namespace Sand;
int main(int argc,char** argv){
    assert(argc==4);
    std::ofstream file(argv[3],std::ios::binary);
    for(int idx=1;idx<=2;idx++){
        std::ifstream bank(argv[idx],std::ios::binary);
        std::vector<uint8_t> data{std::istreambuf_iterator<char>(bank),{}};
        CloseFoley mix;
        assert(mix.load(data.data(),int(data.size())));
        Game g;
        g.field=g.playerView=true;
        g.round();
        g.a.p={0,0};g.b.p={1.54f,0};
        int peak=0;
        for(int frame=0;frame<210;++frame){
            g.contacts=g.blocks=g.deflections=0;
            if(frame==15||frame==75||frame==135){
                g.contacts=g.blocks=1;
                if(frame==135)g.deflections=1;
                g.strikeSpeed[0]=frame==15?6.15f:11.39f;
            }
            mix.trigger(g,false,false,false);
            int16_t pcm[1600];
            mix.render(pcm,800,0,false,Fight,false,false);
            for(auto s:pcm)peak=std::max(peak,abs(int(s)));
            file.write(reinterpret_cast<char*>(pcm),sizeof(pcm));
        }
        std::printf("bank %d, peak %d, voices %u\n",idx,peak,mix.issued);
        assert(mix.issued>=12 && peak>1500 && peak<31500);
    }
    return file.good()?0:1;
}
