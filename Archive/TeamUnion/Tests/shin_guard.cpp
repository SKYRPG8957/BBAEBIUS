#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/ShinGuard.h"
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

int main() {
	int previous=0;
	for(unsigned style=0;style<5;++style) for(bool right:{false,true}) {
		Mesh m;
		const auto fit=ShinGuard::build(m,right,style);
		const auto bounds=inspect(m,6000);
		assert(fit.triangles==m.size/3);
		assert(fabsf(fit.ankle.x+.034f)<1.e-6f && fit.ankle.z==-.375f);
		for(auto p:fit.locks) assert(p.y*(right?1:-1)>.05f);
		assert(bounds.size().z>.38f && bounds.size().z<.4f && bounds.size().y<.2f);
		assert(bounds.low.z-fit.ankle.z>.045f);
		float nearest=1;
		for(int i=0;i<m.size;++i) {
			V p=m.data[i].p;
			if(p.z>=0) assert(p.x>.04f);
			nearest=fminf(nearest,(p-fit.ankle).len());
			for(int deg=-25;deg<=30;deg+=5) {
				const float a=deg*Tau/360;
				const V footAxis={cosf(a),0,sinf(a)};
				const V foot=fit.ankle+footAxis*cap(dot(p-fit.ankle,footAxis),0,.15f);
				assert((p-foot).len()>.04f);
			}
			// Sweep the thigh backwards about the knee, retaining the rear gap.
			for(int deg=0;deg<=125;deg+=5) {
				const float angle=deg*Tau/360;
				const V axis={-sinf(angle),0,cosf(angle)};
				const V thigh=axis*cap(dot(axis,p),.12f,.38f);
				assert((p-thigh).len()>.049f);
			}
		}
		assert(nearest>.06f);
		if(!right) {
			assert(previous!=fit.triangles); previous=fit.triangles;
			std::printf("style %u: %d tris, %.3f x %.3f x %.3f m, ankle %.3f m\n",
				style,fit.triangles,bounds.size().x,bounds.size().y,bounds.size().z,nearest);
		}
	}
}
