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
struct Contact {
    float time=2, blade=0,velocity=0,closing=0;
    int zone=Chest, bone=-1;
    bool right=false,foot=false,shield=false;
    V point,normal,relative;
    float along=-1;
    V plane{};
    // Only the contact producer knows whether there was a solid fitted
    // surface at the point. Unspecified keeps uninstrumented injury tests
    // and old event history distinct from a measured gap in the armour.
    enum class Cover : unsigned char { Unspecified, Skin, Plate };
    Cover cover=Cover::Unspecified;
    void section(Segment shaft,V bladeLine){
        const V segment=shaft.b-shaft.a;
        const float length=segment.len();
        if(!(length>.0001f&&shaft.radius>0))return;
        // Impact.inl insets each end of the capsule by .675 radii.
        const float inset=.675f*shaft.radius;
        along=cap((dot(point-shaft.a,segment)*(1/length)+inset)/(length+2*inset));
        plane=cross(bladeLine,relative).unit();
    }
    bool valid()const{return time>=0&&time<=1;}
};
inline bool sweepPair(Segment before,Segment edge,Segment oldBody,Segment body,float dt,Contact& best){
    float radius=edge.radius+body.radius;
    if(dt<=0||dt>.125f||radius<=.001f)return false;
    V a=edge.a-before.a,b=edge.b-before.b,c=body.a-oldBody.a,d=body.b-oldBody.b;
    float span=fmaxf(fmaxf((a-c).len(),(a-d).len()),fmaxf((b-c).len(),(b-d).len()));
    if(span>3.2f)return false; // Teleport, new mount or first sample after a cut.
    const int steps=int(cap(1+span/fminf(.035f,radius*.38f),1,160));
    for(int i=0;i<=steps;++i){
        float hi=float(i)/steps;
        if(hi-1.f/steps>=best.time)break;
        auto query=[&](float t){return closest(edge.blend(before,t),body.blend(oldBody,t));};
        Separation hit=query(hi);
        if(hit.dist2>radius*radius)continue;
        float lo=fmaxf(0,hi-1.f/steps);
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
        best.relative=relative;
        best.section(body.blend(oldBody,hi),edge.blend(before,hi).b-edge.blend(before,hi).a);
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
