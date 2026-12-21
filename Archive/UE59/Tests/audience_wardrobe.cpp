#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/AudienceWardrobe.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
#include <set>

using Clothes=AudienceWardrobe;
using Outfit=Clothes::Outfit;

static int similar(Outfit a,Outfit b) {
	return int(a.tunic==b.tunic)+int(a.shawl==b.shawl)+int(a.ornament==b.ornament)
	     +int(a.prop==b.prop)+int(a.dye==b.dye)+int(a.trim==b.trim);
}

static void survey(unsigned seed) {
	Clothes gallery(seed), replay(seed), alternate(seed+1);
	std::set<std::uint32_t> unique;
	int seats[5]={}, shawls[5]={}, pins[5]={};
	int same=0, matches=0, edge=0, count=0;
	for(unsigned row=0;row<42;++row) for(unsigned col=0;col<836;++col) {
		unsigned sector=col/38, seat=col%38;
		auto a=gallery.make(row,sector,seat);
		auto b=gallery.make(row,sector,seat+1);
		assert(a.dye!=a.trim && a.dye!=b.dye && a.key()!=b.key());
		if(row) assert(a.dye!=gallery.make(row-1,sector,seat).dye);
		if(seat==37) {
			assert(b.key()==gallery.make(row,(sector+1)%22,0).key());
			edge+=similar(a,b);
		}
		assert(Clothes::rgb(a.dye)!=Clothes::rgb(a.trim));
		assert(a.key()==replay.make(row,sector,seat).key());
		same+=a.key()==alternate.make(row,sector,seat).key();
		matches+=similar(a,b);
		unique.insert(a.key());
		++count; ++seats[a.tier]; shawls[a.tier]+=a.shawl!=0;
		pins[a.tier]+=a.ornament!=Clothes::Ornament::None;
		auto close=Clothes::present(a,0,.4f,.9f);
		auto far=Clothes::present(a,2,.4f,.9f);
		assert(!far.showOrnament && !far.showProp);
		assert(close.fan==far.fan && close.shieldEyes==far.shieldEyes && close.pullShawl==far.pullShawl);
		auto downpour=Clothes::present(a,0,1,1);
		assert(downpour.fan+downpour.shieldEyes==0 && downpour.huddle>0);
		assert((downpour.pullShawl>0)==(a.shawl!=0));
		assert(close.shieldEyes+close.fan>0);
		if(a.ornament==Clothes::Ornament::Brooch) assert(a.shawl);
	}
	assert(count==35112 && same<15);
	const double repeats=1.-double(unique.size())/count;
	const double mean=double(matches)/(count*6), seam=double(edge)/(42*22*6);
	assert(repeats<.1 && mean<.23 && fabs(seam-mean)<.03);
	std::printf("%u seats %d repeated %.4f similar %.4f seam %.4f shawls",seed,count,repeats,mean,seam);
	for(int i=0;i<5;++i) {
		const double share=double(shawls[i])/seats[i];
		assert(fabs(share-(.3+i*.1))<.035);
		assert(fabs(double(pins[i])/seats[i]-(.65-i*.07))<.035);
		std::printf(" %.3f",share);
	}
	std::puts("");
}

int main() {
	for(unsigned seed:{0u,3411u,0xffffffffu}) survey(seed);
}
