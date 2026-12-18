#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/CampaignBelt.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
struct Bounds {
	V low{1.e6f,1.e6f,1.e6f}, high{-1.e6f,-1.e6f,-1.e6f};
	V size() const { return high-low; }
};

static Bounds inspect(const Mesh& mesh,int budget) {
	assert(mesh.size>0 && mesh.size%3==0 && mesh.size/3<=budget);
	Bounds bounds;
	for(int i=0;i<mesh.size;i+=3) {
		const Vertex* t=mesh.data+i;
		const V face=cross(t[1].p-t[0].p,t[2].p-t[0].p);
		assert(face.len()>1.e-11f);
		for(int j=0;j<3;++j) {
			const V p=t[j].p,n=t[j].n;
			for(float v:{p.x,p.y,p.z,n.x,n.y,n.z}) assert(std::isfinite(v));
			assert(fabsf(n.len()-1)<.001f && dot(n,face)>0);
			bounds.low={fminf(bounds.low.x,p.x),fminf(bounds.low.y,p.y),fminf(bounds.low.z,p.z)};
			bounds.high={fmaxf(bounds.high.x,p.x),fmaxf(bounds.high.y,p.y),fmaxf(bounds.high.z,p.z)};
		}
	}
	return bounds;
}

static CampaignBelt::Thigh leg(float side,float pitch,float spread=0) {
	const V hip={0,side*.098f,-.132f};
	const float a=pitch*Tau/360,b=spread*Tau/360;
	const V direction={sinf(a)*cosf(b),side*sinf(b),-cosf(a)*cosf(b)};
	return {hip,hip+direction*.411f,.084f};
}

static float clearance(V p,CampaignBelt::Thigh thigh) {
	const V v=thigh.knee-thigh.hip;
	const V nearest=thigh.hip+v*cap(dot(p-thigh.hip,v)/dot(v,v));
	return (p-nearest).len()-thigh.radius;
}

int main() {
	Mesh m;
	const auto rest=CampaignBelt::build(m,leg(-1,0),leg(1,0));
	const Bounds bounds=inspect(m,13000);
	assert(rest.triangles==m.size/3);
	assert(fabsf(bounds.high.z-.033f)<.001f);
	assert(bounds.size().z>.32f && bounds.size().y>.46f && bounds.size().y<.56f);
	float worst=1,change=0;
	int poses=0;
	for(int angle=-40;angle<=90;angle+=5) for(float spread:{0.f,22.f,45.f}) {
		const auto l=leg(-1,float(angle),spread),r=leg(1,-12);
		m.size=0;
		const auto f=CampaignBelt::build(m,l,r);
		inspect(m,13000);
		assert(f.triangles==rest.triangles && f.firstPanel==rest.firstPanel);
		assert(f.firstPanel%3==0 && (m.size-f.firstPanel)%CampaignBelt::Count==0);
		const int span=(m.size-f.firstPanel)/CampaignBelt::Count;
		for(int i=0;i<CampaignBelt::Count;++i) {
			const auto part=f.panels[i];
			assert((part.anchor-rest.panels[i].anchor).len()<.00001f);
			assert(fabsf((part.tip-part.anchor).len()-(rest.panels[i].tip-part.anchor).len())<.00001f);
			assert(fabsf(part.normal.len()-1)<.0001f);
			for(auto thigh:{l,r}) for(V joint:{thigh.hip,thigh.knee})
				assert(dot(joint-part.anchor,part.normal)<-thigh.radius-.0059f);
			for(int k=0;k<span;++k) {
				const V p=m.data[f.firstPanel+i*span+k].p;
				assert(dot(p-part.anchor,part.normal)>=-.00401f);
			}
		}
		for(int i=0;i<m.size;++i) for(auto thigh:{l,r}) {
			const float gap=clearance(m.data[i].p,thigh);
			assert(gap>=.0019f);
			worst=fminf(worst,gap);
		}
		if(angle==80 && spread==0) {
			const auto& moving=f.panels[18];
			const auto& idle=f.panels[1];
			change=(moving.tip-rest.panels[18].tip).len();
			assert(change>.12f);
			assert(idle.angle<moving.angle);
		}
		++poses;
	}
	m.size=0;
	const auto mirror=CampaignBelt::build(m,leg(-1,-12),leg(1,80));
	inspect(m,13000);
	assert(fabsf((mirror.panels[1].tip-rest.panels[1].tip).len()-change)<.00001f);
	m.size=0;
	const auto wider=CampaignBelt::build(m,leg(-1,0),leg(1,0),.25f,.191f);
	assert(inspect(m,13000).size().y>bounds.size().y+.04f && wider.triangles==rest.triangles);
	std::printf("%d triangles, %.3f x %.3f x %.3f m, %d poses, minimum gap %.5f m, tip travel %.4f m\n",
		rest.triangles,bounds.size().x,bounds.size().y,bounds.size().z,poses,worst,change);
}
