#pragma once
#include "Scene.h"
#include <array>
#include <cmath>

namespace Sand {

class ShinGuard {
public:
	struct Fit { V ankle; std::array<V,2> locks; V knee; int triangles; };
	static Fit build(Mesh& m,bool right,unsigned style,bool broken=false) {
		const int start=m.size;
		const float side=right?1.f:-1.f;
		style%=5;
		constexpr Tint metals[]={0xaf7236,0x7a858b,0x654335,0x4e5865,0xb79760};
		constexpr Tint straps[]={0x623322,0x663320,0x762d22,0x3c2220,0x44302a};
		const Tint metal=metals[style],hide=straps[style],trim=style==2?Silver:0xdca14b;
		// The flexed patella projects past the calf socket in the guard
		// and inspection poses. Carry the cup and its relief together,
		// leaving the back edge inside the upper lip of the greave.
		Fit fit{{-.034f,0,-.375f},{},{.095f,0,.002f},0};
		auto skin=[&](float t,float angle,float layer) {
			const float belly=sinf(t*Tau*.5f);
			const float radius=.058f+.019f*t+.012f*belly;
			const float ridge=(.008f+.002f*style)*expf(-sq(angle*4))*(.38f+.62f*belly);
			const float z=-.319f+.286f*t+.016f*t*cosf(angle)-.006f*(1-t)
			               +.046f*sq(fmaxf(0,cosf(angle)))*sq(1-t);
			return V{z*.034f/.375f+(radius+layer)*cosf(angle)+ridge,
			         (radius*.9f+layer)*sinf(angle),z};
		};
		const float wrap=1.89f+.048f*style;
		constexpr int rows=16,segments=32;
		for(int i=0;i<rows;++i) for(int j=0;j<segments;++j) {
			const float u=float(i)/rows,v=float(i+1)/rows;
			const float a=wrap*(2.f*j/segments-1),b=wrap*(2.f*(j+1)/segments-1);
			const bool border=i==0 || i==rows-1 || j==0 || j==segments-1;
			const Tint tint=border?trim:shade(metal,.85f+.15f*cosf(5*a)+.07f*u);
			const V p=skin(u,a,0),q=skin(u,b,0),r=skin(v,b,0),s=skin(v,a,0);
			const V l=skin(u,a,-.006f),k=skin(u,b,-.006f),h=skin(v,b,-.006f),g=skin(v,a,-.006f);
			quad(m,p,q,r,s,tint); quad(m,l,g,h,k,hide);
			if(!i) quad(m,p,l,k,q,hide);
			if(i==rows-1) quad(m,s,r,h,g,hide);
			if(!j) quad(m,p,s,g,l,hide);
			if(j==segments-1) quad(m,q,k,h,r,hide);
		}
		for(int band=0;band<2;++band) {
			const float t=band?.635f:.18f;
			for(int i=0;i<32;++i) {
				const float a=1.3f+(Tau-2.6f)*i/32,b=1.3f+(Tau-2.6f)*(i+1)/32;
				quad(m,skin(t-.036f,a,.003f),skin(t-.036f,b,.003f),
				     skin(t+.036f,b,.003f),skin(t+.036f,a,.003f),hide);
			}
			const V p=skin(t,side*1.56f,.0065f),x={.017f,0,0},z=Up*.013f;
			fit.locks[band]=p;
			for(float sign:{-1.f,1.f}) {
				rod(m,p+x*sign-z,p+x*sign+z,.0024f,.0024f,trim);
				rod(m,p+z*sign-x,p+z*sign+x,.0024f,.0024f,trim);
				const V rivet=skin(t,sign*1.14f,.001f);
				rod(m,rivet,rivet+dir(sign*1.14f)*.004f,.005f,.0036f,trim);
			}
			rod(m,p-x,p+x*.58f,.0016f,.0016f,trim);
		}
		// The knee cup and its radiant fittings are one riveted assembly.
		// Both straps and the lined shin shell survive its loss.
		if(broken){
			fit.triangles=(m.size-start)/3;
			return fit;
		}
		// A separate domed knee cup leaves the popliteal side open.
		const V x={1,0,0},y={0,1,0};
		const float width=.073f+.002f*style;
		oval(m,fit.knee,x*.032f,y*width,Up*.064f,metal,24,12);
		ring(m,fit.knee+x*.014f,y*(width*.91f),Up*.058f,.003f,trim,32);
		const int rays=6+int(style);
		for(int i=0;i<rays;++i) {
			const float theta=Tau*i/rays;
			const V radial=y*cosf(theta)+Up*sinf(theta);
			rod(m,fit.knee+x*.032f+radial*.009f,fit.knee+x*.026f+radial*.042f,.0035f,.0015f,trim,6);
		}
		rod(m,fit.knee+x*.03f,fit.knee+x*.039f,.012f,.008f,trim,14);
		for(float sign:{-1.f,1.f}) {
			for(int i=0;i<13;++i) {
				auto inlay=[&](float t) {
					return skin(t,sign*(.21f+.42f*sinf((t-.09f)*3.2f)+.018f*style),.0012f);
				};
				const float t=.11f+i*.06f;
				rod(m,inlay(t),inlay(t+.06f),.00155f,.00155f,shade(trim,.83f),6);
			}
			for(int j=0;j<7;++j) {
				const V p=skin(.108f+j*.13f,sign*(wrap-.17f),.0005f);
				rod(m,p,p+dir(sign*(wrap-.17f))*.0028f,.0032f,.0026f,trim,6);
			}
		}
		for(int i=0;i<16;++i) {
			const float t=.065f+.052f*i;
			rod(m,skin(t,0,.001f),skin(t+.052f,0,.001f),.0022f,.0022f,trim,6);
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
	static void oval(Mesh& m,V center,V x,V y,V z,Tint tint,int steps=12,int bands=6) {
		if(dot(cross(x,y),z)<0) z=z*(-1);
		auto at=[&](int i,int j) {
			if(j==0) return center-z;
			if(j==bands) return center+z;
			const float u=Tau*i/steps,v=Tau*(.5f*j/bands-.25f);
			return center+(x*cosf(u)+y*sinf(u))*cosf(v)+z*sinf(v);
		};
		for(int i=0;i<steps;++i) for(int j=0;j<bands;++j) {
			const V a=at(i,j),b=at(i+1,j),c=at(i+1,j+1),d=at(i,j+1);
			if(j) tri(m,a,b,c,tint);
			if(j+1<bands) tri(m,a,c,d,tint);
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
