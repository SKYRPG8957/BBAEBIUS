#pragma once
// Included inside Sand. Capsule endpoints and radii use metres.
struct Segment {
    V a,b;
    float radius=0;
    V at(float u)const{return mix(a,b,u);}
    Segment blend(Segment last,float t)const{
        return {mix(last.a,a,t),mix(last.b,b,t),radius};
    }
};
struct Separation { float u=0,v=0,dist2=0; };
// Closest points on finite segments including a degenerate point and parallel
// segments. Clamp the second parameter, then re-project onto the first.
inline Separation closest(Segment s,Segment target){
    V x=s.b-s.a,y=target.b-target.a,r=s.a-target.a;
    float a=dot(x,x),b=dot(x,y),c=dot(y,y),d=dot(x,r),e=dot(y,r);
    float det=a*c-b*b,u=0,v=0;
    if(c<1.e-9f)u=a<1.e-9f?0:cap(-d/a);
    else{
        if(det>1.e-10f)u=cap((b*e-c*d)/det);
        v=cap((b*u+e)/c);
        if(a>1.e-9f)u=cap((b*v-d)/a);
    }
    V gap=r+x*u-y*v;
    return {u,v,dot(gap,gap)};
}
// Arms.h draws a 35 cm radius buckler. Eight raised metal leaves taper
// from the boss to the rivets. Points are in shield-local metres.
inline bool metalOnBuckler(float x,float y){
    float r=sqrtf(x*x+y*y);
    if(r>.375f)return false;
    if(r<=.128f||r>=.311f)return true;
    float angle=remainderf(atan2f(y,x),.7853981634f);
    float radial=r*cosf(angle),offset=fabsf(r*sinf(angle));
    float halfWidth=.032f*cap(fminf((radial-.127f)/.043f,(.303f-radial)/.133f));
    return halfWidth>0&&offset<=halfWidth;
}
struct Contact {
    float time=2, blade=0,velocity=0,closing=0;
    int zone=Chest, bone=-1;
    bool right=false,foot=false,shield=false;
    V point,normal,slide;
    bool wood=false;
    bool valid()const{return time<=1;}
};
inline bool sweepPair(Segment before,Segment edge,Segment oldBody,Segment body,float dt,Contact& best){
    float radius=edge.radius+body.radius;
    if(dt<=0||dt>.125f||radius<=.001f)return false;
    V a=edge.a-before.a,b=edge.b-before.b,c=body.a-oldBody.a,d=body.b-oldBody.b;
    float span=fmaxf(fmaxf((a-c).len(),(a-d).len()),fmaxf((b-c).len(),(b-d).len()));
    if(span>3.2f)return false; // Teleport, new mount or first sample after a cut.
    const int steps=int(cap(1+span/fminf(.035f,radius*.38f),1,160));
    // For any fixed pair of material points the squared separation is
    // quadratic. Its dip below the chord on [lo,hi] is at most
    // (span*(hi-lo))^2/4. The endpoints' closest distances are lower
    // bounds for that same pair. This rules out distant intervals cheaply.
    const float rr=radius*radius;
    auto query=[&](float t){return closest(edge.blend(before,t),body.blend(oldBody,t));};
    auto bracket=[&](auto&& self,float& lo,float& hi,Separation left,Separation& right,int depth)->bool{
        if(right.dist2<=rr)return true;
        const float chord=(hi-lo)*span;
        if(!depth||lo>=best.time||fminf(left.dist2,right.dist2)>rr+.25f*chord*chord)return false;
        float mid=(lo+hi)*.5f;
        Separation sample=query(mid);
        float lower=lo,upper=mid;
        if(self(self,lower,upper,left,sample,depth-1)){
            lo=lower;hi=upper;right=sample;
            return true;
        }
        lo=mid;
        return self(self,lo,hi,sample,right,depth-1);
    };
    Separation previous=query(0.f);
    for(int i=0;i<=steps;++i){
        float hi=float(i)/steps;
        float lo=i?float(i-1)/steps:0.f;
        if(lo>=best.time)break;
        Separation hit=i?query(hi):previous;
        if(!bracket(bracket,lo,hi,previous,hit,5)){
            previous=hit;
            continue;
        }
        for(int k=0;k<7 && i;++k){
            float mid=(lo+hi)*.5f;
            auto here=query(mid);
            if(here.dist2<=radius*radius){hi=mid;hit=here;}else lo=mid;
        }
        if(hi>=best.time)return false;
        V tip=edge.blend(before,hi).at(hit.u);
        V other=body.blend(oldBody,hi).at(hit.v);
        best.normal=(tip-other).unit();
        best.point=other+best.normal*body.radius;
        best.time=hi;best.blade=hit.u;
        V relative=(mix(a,b,hit.u)-mix(c,d,hit.v))*(1.f/dt);
        best.slide=relative-best.normal*dot(relative,best.normal);
        best.velocity=relative.len();
        best.closing=fmaxf(0.f,-dot(relative,best.normal));
        return true;
    }
    return false;
}

// Dimensionless response for the fictional balance sheet. Sliding the
// flat across a target transfers less impulse than driving through it.
inline float contactWeight(const Contact& touch){
    float direct=cap(touch.closing/fmaxf(touch.velocity,.01f));
    float motion=cap(touch.velocity/5.1f);
    return cap((.25f+.75f*motion)*(.83f+.22f*direct+.13f*touch.blade),.19f,1.17f);
}
