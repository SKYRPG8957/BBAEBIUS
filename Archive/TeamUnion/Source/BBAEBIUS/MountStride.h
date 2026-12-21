#pragma once
#include <array>
#include <cmath>

namespace Sand {

class MountStride {
public:
	enum Hoof { FrontLeft, FrontRight, HindLeft, HindRight };
	enum class Gait { Halt, Walk, Trot, Canter, Gallop };
	struct Foot { double phase=0; bool planted=true; };
	struct Event { Hoof hoof; bool landing; double seconds; };
	struct Pose {
		Gait gait=Gait::Halt;
		double cycle=0, stance=.66;
		std::array<Foot,4> feet{};
	};

	MountStride() { reset(); }
	const Pose& state() const { return pose; }
	void reset() {
		pose={};
		offset={.25,.75,0,.5};
		for(int i=0;i<4;++i) pose.feet[i].phase=wrap(-offset[i]);
	}

	// Emits all edges chronologically, with time relative to the call.
	template<class Emit>
	const Pose& step(double dt,double speed,bool rightLead,Emit emit) {
		if(!(dt>0 && dt<=60)) return pose;
		if(!(speed>.12)) {
			pose.gait=Gait::Halt;
			for(int i=0;i<4;++i) {
				auto& foot=pose.feet[i];
				if(!foot.planted) {
					foot.planted=true;
					emit(Event{Hoof(i),true,0});
				}
			}
			return pose;
		}
		speed=fmin(20,speed);
		pose.gait=speed<4?Gait::Walk:speed<8?Gait::Trot:speed<12?Gait::Canter:Gait::Gallop;
		const double trot=ramp(speed,3,5), canter=ramp(speed,7,9), gallop=ramp(speed,11,13);
		const double frequency=ramp(speed,.12,1)*(.82+.105*speed+.26*trot-.26*gallop);
		const double stance=.66-.21*trot-.10*canter-.11*gallop;
		// Landing offsets: lateral walk, diagonal pairs, three beats, four beats.
		double desired[4]={};
		for(int i=0;i<4;++i) {
			constexpr double walk[]={.25,.75,0,.5}, pairs[]={.5,0,0,.5};
			constexpr double three[]={.56,.28,.28,0}, four[]={.57,.39,.17,0};
			const int side=rightLead?(i^1):i;
			double target=blendPhase(walk[i],pairs[i],trot);
			target=blendPhase(target,three[side],canter);
			desired[i]=blendPhase(target,four[side],gallop);
		}

		const int slices=int(ceil(dt*120));
		const double h=dt/slices, increment=h*frequency;
		for(int slice=0;slice<slices;++slice) {
			const double duty=pose.stance+limit(stance-pose.stance,.25*increment);
			pose.cycle=wrap(pose.cycle+increment);
			std::array<Event,4> events{};
			int count=0;
			for(int i=0;i<4;++i) {
				auto& foot=pose.feet[i];
				// Advance strictly forwards, even while crossing the phase seam.
				const double move=limit(std::remainder(desired[i]-offset[i],1.),.45*increment);
				offset[i]=wrap(offset[i]+move);
				const double start=foot.phase, delta=increment-move;
				const double next=start+delta;
				double crossing=-1;
				if(!foot.planted && next>=1) crossing=(1-start)/delta;
				else if(foot.planted && start<pose.stance && next>=duty)
					crossing=(pose.stance-start)/(delta+pose.stance-duty);
				if(crossing>=0) {
					foot.planted=!foot.planted;
					const Event event{Hoof(i),foot.planted,(slice+crossing)*h};
					int at=count++;
					while(at && events[at-1].seconds>event.seconds) {
						events[at]=events[at-1];
						--at;
					}
					events[at]=event;
				}
				foot.phase=wrap(next);
			}
			pose.stance=duty;
			for(int i=0;i<count;++i) emit(events[i]);
		}
		return pose;
	}

private:
	Pose pose{};
	std::array<double,4> offset{};
	static double limit(double x,double amount) { return fmin(amount,fmax(-amount,x)); }
	static double wrap(double t) { return t-std::floor(t); }
	static double ramp(double speed,double begin,double end) {
		return fmin(1.,fmax(0.,(speed-begin)/(end-begin)));
	}
	static double blendPhase(double a,double b,double t) {
		return a+std::remainder(b-a,1.)*t;
	}
};

} // namespace Sand
