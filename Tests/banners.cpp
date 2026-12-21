#include <initializer_list>
#include "Standards.h"
#include <cstdio>
#include <cassert>
#include <cmath>
using namespace Sand;
int main(){
    Mesh reference,subset;
    for(float t:{0.f,.274f,8.5f,27.44f}){
        standards(reference,t);
        assert(reference.size==48*(18*22*6+120));
        int total=0,farTotal=0;
        for(int i=0;i<6;++i){
            standards(subset,t,8*i,8*i+8,false);
            for(int j=0;j<subset.size;++j){
                auto& vert=subset.data[j];
                auto& original=reference.data[total+j];
                assert((vert.p-original.p).len()<.0001f&&original.color==vert.color);
            }
            total+=subset.size;
            standards(subset,t,8*i,8*i+8,true);
            int trim=0;
            for(int j=0;j<subset.size;++j){
                auto& vert=subset.data[j];
                assert(std::isfinite(vert.p.z)&&vert.p.z>=5.19f&&vert.p.z<=10.5f);
                assert(vert.n.len()>.98f&&vert.n.len()<1.01f);
                if(vert.color==0xb98749)trim++;
            }
            assert(trim>8*6*40);
            farTotal+=subset.size;
        }
        printf("near ring %d far ring %d per tick %d\n",total,farTotal,farTotal/3);
        assert(total==reference.size&&farTotal<total*.49f);
    }
}
