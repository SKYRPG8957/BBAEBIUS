#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/ArenaOcclusion.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
#include <chrono>

using Cull=ArenaOcclusion;
using Level=Cull::Lod;

int main() {
	Cull model;
	Cull::Camera view;
	Cull::Block block{{40,0,3},{1,1,1}};
	Cull::Facade stone{{20,0,2},{1,0,0},6,4,0,0};
	auto one=[&]() { return model.select(view,&block,1,&stone,1).level[0]; };
	assert(one()==Level::Hidden);
	stone.openingHalfWidth=1; stone.openingHeight=5;
	assert(one()==Level::Medium);
	block.center.y=2.8f;
	assert(one()==Level::Medium);
	block.center.y=6;
	assert(one()==Level::Hidden);
	block.center.y=0;
	block.center.z=10;
	assert(one()==Level::Hidden);
	view.eye={39,0,10}; view.forward={-1,0,0};
	assert(one()==Level::Close);
	stone.halfWidth=0;
	view={};
	block={{30,30,0},{1,1,1}};
	view.aspect=1; assert(one()==Level::Hidden);
	view.aspect=32.f/9; assert(one()!=Level::Hidden);
	view.farPlane=20; assert(one()==Level::Hidden);
	view={};
	block={{18,0,0},{1,1,1}};
	assert(one()==Level::Close);
	for(int i=0;i<120;++i) {
		block.center.x=i%2?20.5f:21.5f;
		assert(one()==Level::Close);
	}
	block.center.x=24; assert(one()==Level::Medium);
	block.center.x=21; assert(one()==Level::Medium);
	block.center.x=81; assert(one()==Level::Far);
	block.center.x=74; assert(one()==Level::Far);
	block.center.x=68; assert(one()==Level::Medium);

	std::array<Cull::Block,110> gallery{};
	for(int row=0;row<5;++row) for(int j=0;j<22;++j) {
		const float rx=128+6*row, ry=123+6*row, theta=Tau*j/22;
		auto& sector=gallery[22*row+j];
		sector=Cull::ellipse(rx,ry,theta,Tau/44,3,4.f*row,4.f*row+5);
		for(int k=-10;k<=10;++k) {
			const auto sample=dir(theta+Tau*k/440);
			assert(fabsf((rx+3)*sample.x-sector.center.x)<=sector.half.x);
			assert(fabsf((ry+3)*sample.y-sector.center.y)<=sector.half.y);
		}
	}
	auto field=[&]() { return model.select(view,gallery.data(),gallery.size()); };
	const auto middle=field();
	assert(middle.level[0]!=Level::Hidden && middle.level[11]==Level::Hidden);
	assert(middle.visible>20 && middle.visible<70);
	for(float angle:{-.01f,Tau-.01f,.01f}) {
		view.forward=dir(angle);
		assert(field().level[0]!=Level::Hidden);
	}
	view.eye={119,0,2}; view.forward={1,0,0};
	assert(field().level[0]==Level::Close);
	std::array<Cull::Facade,132> faces{};
	for(int j=0;j<132;++j) {
		const V axis=dir(Tau*j/132);
		faces[j]={axis*132+Up*8,axis,3,4,1.7f,5};
	}
	const auto start=std::chrono::steady_clock::now();
	std::size_t total=0,tests=0;
	for(int i=0;i<240;++i) {
		view.forward=dir(Tau*i/240);
		auto selected=model.select(view,gallery.data(),110,faces.data(),132);
		assert(selected.planeTests<=110*132);
		total+=selected.visible; tests+=selected.planeTests;
	}
	double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
	assert(total>0 && tests>0);
	std::printf("ArenaOcclusion: 240 views, 110 blocks x 132 faces, %zu tests in %.2f ms\n",tests,ms);
}
