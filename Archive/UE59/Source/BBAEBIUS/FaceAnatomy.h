#pragma once
#include "FacePerformance.h"

namespace Sand {
// Axis convention of the imported heads, in cm. The first 478 vertices
// keep the original landmark indices even after the rear skull is closed.
struct FacePoint {
    double x=0,y=0,z=0;
    FacePoint operator+(FacePoint b)const{return {x+b.x,y+b.y,z+b.z};}
    FacePoint operator-(FacePoint b)const{return {x-b.x,y-b.y,z-b.z};}
    FacePoint operator*(double t)const{return {x*t,y*t,z*t};}
};
inline double facialMask(double x){
    x=std::clamp(x,0.,1.);return x*x*(3.-2.*x);
}
struct Orbit {
    FacePoint outer,inner,iris,upper,lower;
    double width=0,height=0,side=1;
    template<class Read> void fit(Read at,bool left){
        outer=at(left?263:33);inner=at(left?362:133);iris=at(left?473:468);
        upper=at(left?386:159);lower=at(left?374:145);
        height=std::clamp(upper.z-lower.z,.48,1.5);
        width=std::clamp(std::fabs(outer.y-inner.y),2.3,4.4);
        side=left?-1.:1.;
    }
    // Parameter u runs from the tear duct to the outer canthus. Construct
    // a domed corneal shell and give both lids the same closure line.
    FacePoint surface(double u,double v)const{
        double dome=std::max(0.,1.-(2.*u-1.)*(2.*u-1.));
        const FacePoint chord=inner+(outer-inner)*u;
        const double y=chord.y;
        const double upperZ=chord.z+(upper.z-.5*(inner.z+outer.z)+.09)*std::pow(dome,.74);
        const double lowerZ=chord.z+(lower.z-.5*(inner.z+outer.z)-.075)*std::pow(dome,.89);
        const double z=lowerZ+(upperZ-lowerZ)*v;
        const double crest=std::max(upper.x,lower.x)+.106-.5*(inner.x+outer.x);
        return {chord.x+.078+dome*(crest+.075*(1.-std::pow(2.*v-1.,2.))),y,z};
    }
    static double line(double u){return .27+.07*(1.-std::fabs(2.*u-1.));}
};
struct FaceAnatomy {
    Orbit eyes[2];
    FacePoint seam,bridge;
    template<class Read> void fit(Read at){
        eyes[0].fit(at,false);
        eyes[1].fit(at,true);
        seam=(at(13)+at(14))*.5;
        bridge=at(4);
    }
    struct Muscle {
        double mandible=0,alar=0,cheek=0,brow=0,side=0;
        FacePoint drive(FacePoint p,const FacePose& f)const{
            const double angle=mandible*f.jawOpen*.168;
            if(angle>.000001){
                const double c=std::cos(angle),s=std::sin(angle);
                const double x=p.x-.8,z=p.z-1.2;
                p.x=.8+x*c+z*s;
                p.z=1.2+z*c-x*s;
            }
            p.y+=side*(alar*f.nose*.093-brow*f.crease*.182+cheek*f.cheek*.069);
            p.z+=alar*f.nose*.152+cheek*f.cheek*.258-brow*f.crease*.262;
            p.x+=cheek*f.cheek*.114+alar*f.nose*.071+brow*f.crease*.085;
            return p;
        }
    };
    Muscle weights(FacePoint p,int index)const{
        const double y=std::fabs(p.y-seam.y),fz=p.z-seam.z;
        const double front=facialMask((p.x-2.)/5.);
        auto bell=[&](double cy,double z,double w,double h){
            const double a=(y-cy)/w,b=(p.z-z)/h;
            return front*std::exp(-a*a-b*b);
        };
        double mandible=facialMask((1.07-fz)/1.95)*facialMask((p.x+4.)/7.);
        // Preserve the lip seam in portraits whose upper and lower lip
        // landmarks coincide to within a few tenths of a millimetre.
        if(index==13||index==82||index==312||index==81||index==311)mandible=.065;
        if(index==14||index==87||index==317||index==178||index==402)mandible=.845;
        // Eyelids have their own moving surfaces. Do not let cheek motion
        // push the surrounding skin through either cornea.
        const auto& eye=eyes[p.y<0?1:0];
        const double limit=facialMask((std::fabs(p.z-eye.iris.z)-.64)/1.13);
        return {mandible,bell(1.2,bridge.z-.45,1.08,1.22),
            bell(4.,2.48,2.32,1.8)*limit,bell(2.8,7.82,2.42,1.26)*limit,p.y>seam.y?1.:-1.};
    }
};
}
