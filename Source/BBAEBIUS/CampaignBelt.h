#pragma once
#include "Scene.h"
#include <array>
#include <cmath>

namespace Sand {

class CampaignBelt {
public:
	static constexpr int Count=20;
	struct Thigh { V hip,knee; float radius=.084f; };
	struct Panel { V anchor,tip,normal; float angle; };
	struct Fit { std::array<Panel,Count> panels; int firstPanel,triangles; };

	static float lift(float a,V n,V hinge,Thigh left,Thigh right) {
		float angle=.084f+.024f*sq(cosf(2*a));
		for(const Thigh& leg:{left,right}) for(const V joint:{leg.hip,leg.knee}) {
			const V d=joint-hinge;
			const float along=dot(d,n),below=-d.z;
			const float gap=cap(leg.radius,.02f,.15f)+.006f;
			if(along<=-gap && below>=gap) continue;
			const float dist=sqrtf(sq(along)+sq(below));
			const float tilt=atan2f(along,below)+asinf(cap(gap/fmaxf(dist,.00001f)));
			angle=fmaxf(angle,cap(tilt,0,Tau*.25f));
		}
		return angle;
	}

	// Pelvis space in metres. Each plate and its backing share a hinge.
	static Fit build(Mesh& m,Thigh left,Thigh right,float width=.225f,float depth=.172f) {
		const int start=m.size;
		width=cap(width,.18f,.29f); depth=cap(depth,.14f,.24f);
		const V x={1,0,0},y={0,1,0};
		constexpr Tint gold=0xd9a65c,brown=0x642d20,shadow=0x321b1a;
		auto at=[&](float a,float z,float gap=0.f) {
			return V{(depth+gap)*cosf(a),(width+gap)*sinf(a),z};
		};
		for(int i=0;i<80;++i) {
			const float a=Tau*i/80,b=Tau*(i+1)/80;
			const V p=at(a,-.033f),q=at(b,-.033f),r=at(b,.033f),s=at(a,.033f);
			const V h=at(a,-.033f,-.009f),j=at(b,-.033f,-.009f);
			const V k=at(b,.033f,-.009f),l=at(a,.033f,-.009f);
			quad(m,p,q,r,s,brown); quad(m,h,l,k,j,shadow);
			quad(m,h,j,q,p,shadow); quad(m,s,r,k,l,shadow);
			for(float z:{-.027f,.027f})
				rod(m,at(a,z),at(b,z),.002f,.002f,gold,5);
		}
		const V buckle=x*(depth+.014f);
		box(m,buckle-x*.007f,x*.007f,y*.053f,Up*.023f,shadow);
		ring(m,buckle,y*.049f,Up*.027f,.0045f,gold,28);
		rod(m,buckle-y*.05f,buckle+y*.045f,.0027f,.0022f,gold);
		rod(m,buckle+x*.002f,buckle+x*.011f,.015f,.011f,gold,12);
		for(int i=1;i<Count;++i) {
			const float a=Tau*i/Count;
			const V n=V{width*cosf(a),depth*sinf(a),0}.unit();
			const V p=at(a,0,.002f);
			box(m,p,n*.003f,n.right()*.016f,Up*.019f,0x996138);
			rod(m,p+n*.003f,p+n*.009f,.007f,.004f,gold,8);
		}
		Fit fit{};
		fit.firstPanel=m.size;
		for(int i=0;i<Count;++i) {
			const float a=Tau*(i+.5f)/Count;
			const V n=V{width*cosf(a),depth*sinf(a),0}.unit(),side=n.right();
			const V hinge=at(a,-.025f,.003f);
			// A plane separates the whole tab from both swept thigh capsules.
			// Its minimum distance on a straight bone occurs at an endpoint.
			const float angle=lift(a,n,hinge,left,right);
			const V face=n*cosf(angle)+Up*sinf(angle);
			const V down=n*sinf(angle)-Up*cosf(angle);
			const float length=.208f+.065f*sq(cosf(a))+.01f*cosf(a*4);
			const float half=.139f*sqrtf(sq(width*cosf(a))+sq(depth*sinf(a)));
			fit.panels[i]={hinge,hinge+down*length,face,angle};
			const Tint hide=i%2?0x623027:0x4a2421;
			auto pt=[&](float offset,float t,float lift) {
				const float w=half*(1-.125f*t-.41f*cap((t-.87f)/.13f));
				return hinge+side*(offset*w)+down*(t*length)+face*(lift+.009f*t*t);
			};
			for(int row=0;row<7;++row) {
				const float a0=row/7.f,a1=(row+1)/7.f;
				const V u=pt(-1,a0,0),v=pt(1,a0,0),w=pt(1,a1,0),z=pt(-1,a1,0);
				const V off=face*.004f;
				quad(m,u,z,w,v,hide); quad(m,u-off,v-off,w-off,z-off,shadow);
				quad(m,u,u-off,z-off,z,brown); quad(m,v,w,w-off,v-off,brown);
				if(!row) quad(m,u,v,v-off,u-off,shadow);
				if(row==6) quad(m,z,z-off,w-off,w,gold);
			}
			// Raised, folded scales with separate centre ridges and turned points.
			for(int row=0;row<3;++row) {
				const float t=.081f+.22f*row;
				const Tint plate=i%4<2?0x556274:0x9d6737;
				const V root=pt(0,t,.009f),mid=pt(0,t+.16f,.014f);
				const V tip=pt(0,t+.255f,.009f);
				for(float sign:{-1.f,1.f}) {
					const V a0=pt(.88f*sign,t,.004f),b0=pt(.78f*sign,t+.162f,.007f);
					if(sign>0) { quad(m,root,mid,b0,a0,plate); tri(m,mid,tip,b0,plate); }
					else { quad(m,root,a0,b0,mid,plate); tri(m,mid,b0,tip,plate); }
					rod(m,b0,tip,.00165f,.0014f,gold,5);
				}
				rod(m,root,root+face*.005f,.0048f,.0031f,gold,6);
			}
			const V tail=pt(0,.892f,.001f);
			rod(m,tail,tail+face*.005f,.011f,.009f,gold,10);
			rod(m,tail+face*.005f,tail+face*.008f,.006f,.004f,Iron,8);
			fit.panels[i].tip=pt(0,1,0);
		}
		fit.triangles=(m.size-start)/3;
		return fit;
	}

private:
	static void tri(Mesh& m,V a,V b,V c,Tint tint) {
		// Small fittings need a true unit normal below the V::unit length floor.
		const V normal=cross(b-a,c-a);
		const V n=normal*(1/fmaxf(normal.len(),1.e-15f));
		m.put(a,n,tint); m.put(b,n,tint); m.put(c,n,tint);
	}
	static void quad(Mesh& m,V a,V b,V c,V d,Tint tint) {
		tri(m,a,b,c,tint); tri(m,a,c,d,tint);
	}
	static void rod(Mesh& m,V a,V b,float r,float end,Tint tint,int count=8) {
		const V w=(b-a).unit();
		const V x=cross(w,fabsf(w.z)<.92f?Up:V{0,1,0}).unit(),y=cross(w,x);
		V p=a+x*r,s=b+x*end;
		for(int i=1;i<=count;++i) {
			const float t=Tau*i/count;
			const V radial=x*cosf(t)+y*sinf(t);
			const V q=a+radial*r,u=b+radial*end;
			if(r>0) { tri(m,p,q,u,tint); tri(m,a,q,p,tint); }
			if(end>0) { tri(m,p,u,s,tint); tri(m,b,s,u,tint); }
			p=q; s=u;
		}
	}
	static void box(Mesh& m,V center,V x,V y,V z,Tint tint) {
		if(dot(cross(x,y),z)<0) z=z*(-1);
		for(int i=0;i<3;++i) {
			for(float side=-1;side<=1;side+=2) {
				const V p=center+z*side;
				quad(m,p-x-y*side,p+x-y*side,p+x+y*side,p-x+y*side,tint);
			}
			const V old=x; x=y; y=z; z=old;
		}
	}
	static void ring(Mesh& m,V center,V x,V y,float wire,Tint tint,int steps=18,int section=6) {
		const V normal=cross(x,y).unit();
		auto sample=[&](int i,int j) {
			const float a=Tau*i/steps,b=Tau*j/section;
			const V radial=x*cosf(a)+y*sinf(a);
			return center+radial+(radial.unit()*cosf(b)+normal*sinf(b))*wire;
		};
		for(int i=0;i<steps;++i) for(int j=0;j<section;++j)
			quad(m,sample(i,j),sample(i+1,j),sample(i+1,j+1),sample(i,j+1),tint);
	}
};

} // namespace Sand
