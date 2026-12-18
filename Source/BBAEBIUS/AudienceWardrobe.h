#pragma once
#include "Duel.h"
#include <cstdint>

namespace Sand {

class AudienceWardrobe {
public:
	static constexpr unsigned Rows=42, Sectors=22, PerSector=38, Circle=Sectors*PerSector;
	enum class Prop : unsigned { None, Flowers, Cloth, Fan, Cup, Pennant, Pouch };
	enum class Ornament : unsigned { None, Brooch, Beads, Bangle, Pin, Pendant };
	struct Outfit {
		unsigned tier, tunic, shawl, dye, trim, shade;
		Ornament ornament;
		Prop prop;
		std::uint32_t key() const {
			return tunic | (shawl<<3) | (dye<<6) | (trim<<10) | (shade<<14)
				| (unsigned(ornament)<<18) | (unsigned(prop)<<21);
		}
	};
	struct Display {
		bool showOrnament, showProp;
		float pullShawl, shieldEyes, fan, huddle;
	};

	explicit AudienceWardrobe(std::uint32_t seed) : seedValue(seed) {}

	Outfit make(unsigned row,unsigned sector,unsigned seat) const {
		row%=Rows;
		const unsigned col=((sector%Sectors)*PerSector+seat%Circle)%Circle;
		const unsigned tier=row*5/Rows, h=hash(row,col);
		Dice rng{h};
		const auto pick=[&](unsigned n) { return unsigned(rng.roll()*n); };
		const unsigned tunic=pick(8);
		const unsigned shawl=pick(100)<30+10*tier?1+pick(6):0;
		const unsigned dye=colour(row,col);
		const unsigned trim=(dye+1+pick(10))%11;
		const unsigned shade=pick(16);
		Ornament ornament=pick(100)<65-7*tier?Ornament(1+pick(5)):Ornament::None;
		if(!shawl && ornament==Ornament::Brooch) ornament=Ornament::Pin;
		const auto prop=pick(100)<36?Prop::None:Prop(1+pick(6));
		return {tier,tunic,shawl,dye,trim,shade,ornament,prop};
	}

	static Display present(const Outfit& o,unsigned lod,float rain,float sun) {
		const float wet=cap(rain), hot=cap(sun)*(1-wet);
		const bool fan=o.prop==Prop::Fan;
		const float response=.7f+.02f*o.shade;
		return {lod==0 && o.ornament!=Ornament::None,lod<2 && o.prop!=Prop::None,
		        o.shawl?wet*response:0,fan?0:hot*response,fan?hot*response:0,
		        o.shawl?wet*.23f:wet*response};
	}

	// sRGB palette shared with the existing gallery.
	static unsigned rgb(unsigned dye) {
		constexpr unsigned hues[]={0x9e4329,0x642525,0xc4a575,0x4b595e,0x34454f,0xb88654,
		                           0x958969,0x64564d,0x7b3636,0xa89176,0x846334};
		return hues[dye%11];
	}

private:
	std::uint32_t seedValue;
	std::uint32_t hash(unsigned row,unsigned col) const {
		std::uint32_t x=seedValue^(0x9e3779b9u*(1+row*Circle+col));
		x=(x^(x>>16))*0x7feb352du;
		x=(x^(x>>15))*0x846ca68bu;
		return x^(x>>16);
	}
	unsigned colour(unsigned row,unsigned col) const {
		// The ring has even length. The odd sublattice can exclude all
		// orthogonal neighbours without recursion or depending on build order.
		unsigned h=hash(row,col), first=h%11;
		if((row+col)%2==0) return first;
		unsigned mask=0;
		auto avoid=[&](unsigned r,unsigned c) { mask|=1u<<(hash(r,c)%11); };
		avoid(row,(col+Circle-1)%Circle);
		avoid(row,(col+1)%Circle);
		if(row) avoid(row-1,col);
		if(row+1<Rows) avoid(row+1,col);
		const unsigned step=1+(h/11)%10;
		while(mask&(1u<<first)) first=(first+step)%11;
		return first;
	}
};

} // namespace Sand
