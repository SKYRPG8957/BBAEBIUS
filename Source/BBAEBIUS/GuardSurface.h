#pragma once
#include "ImpactRoute.h"
#include <cmath>

namespace Sand {
// Shields use local +Z towards the attacker. At a confirmed block, trace
// from the outside through the *shown* triangles at the measured local XY.
// Never replace the collision strip or feed a different point back to wear.
struct GuardSurface {
    V point{},normal{};
    bool found=false,metal=false;
    explicit GuardSurface(V request):point(request){}
    void face(V a,V b,V c,float coatA,float coatB,float coatC){
        if(!ImpactRoute::valid(a)||!ImpactRoute::valid(b)||!ImpactRoute::valid(c))return;
        if((point.x<a.x&&point.x<b.x&&point.x<c.x)||(point.x>a.x&&point.x>b.x&&point.x>c.x)||
           (point.y<a.y&&point.y<b.y&&point.y<c.y)||(point.y>a.y&&point.y>b.y&&point.y>c.y))return;
        const V u=b-a,v=c-a,q=point-a;
        const float det=u.x*v.y-u.y*v.x;
        if(fabsf(det)<1.e-10f)return;
        const float s=(q.x*v.y-q.y*v.x)/det,t=(u.x*q.y-u.y*q.x)/det;
        if(s<-.00001f||t<-.00001f||s+t>1.00001f)return;
        const float z=a.z+s*u.z+t*v.z;
        if(!std::isfinite(z)||(found&&z<=point.z))return;
        const V n=cross(u,v);
        if(n.len()<1.e-9f)return;
        normal=n*((det>0?1.f:-1.f)/n.len());
        point.z=z;found=true;
        // ForgePart packs the metal response in vertex alpha. Leather,
        // paint and timber have alpha under 0.5. The raised boss and rim do not.
        metal=coatA+(coatB-coatA)*s+(coatC-coatA)*t>.5f;
    }
    bool publish(ImpactRoute::Panels& panels,const Game& g,const Fighter& victim,
                 unsigned serial,const GearStress::Frame& frame)const{
        if(!found||!frame.valid())return false;
        auto rotate=[&](V p){return frame.x*p.x+frame.y*p.y+frame.z*p.z;};
        return panels.fit(g,victim,serial,frame.origin+rotate(point),rotate(normal),metal);
    }
};
} // namespace Sand
#if defined(UE_BUILD_SHIPPING)
struct FGuardSurface {
    static bool Resolve(Sand::ImpactRoute::Panels& Panels,const Sand::Game& Game,
                        const Sand::Fighter& Victim,FPerformer& Actor,Sand::V Local){
        auto* Face=Actor.Shield;
        if(!Face||!Face->IsVisible()||!Face->GetAttachParent())return false;
        if(!Sand::MeasuredStrike::visibleFace(Face)){
            UProceduralMeshComponent* Layer=nullptr;
            for(USceneComponent* Child:Face->GetAttachChildren()){
                auto* Candidate=Cast<UProceduralMeshComponent>(Child);
                if(Sand::MeasuredStrike::visibleFace(Candidate)){Layer=Candidate;break;}
            }
            if(!Layer)return false;
            Face=Layer;
        }
        const auto* Section=Face->GetProcMeshSection(0);
        if(!Section||!Section->bSectionVisible)return false;
        const auto& V=Section->ProcVertexBuffer;
        const auto& Idx=Section->ProcIndexBuffer;
        // Both ForgePart and the damage layer store three independent
        // vertices per face. No allocation or component query per triangle.
        const auto Convert=[](const FVector& P){return Sand::V{float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};};
        Sand::GuardSurface Trace(Local);
        for(int32 I=0;I+2<Idx.Num();I+=3){
            const int32 A=Idx[I],B=Idx[I+1],C=Idx[I+2];
            if(!V.IsValidIndex(A)||!V.IsValidIndex(B)||!V.IsValidIndex(C))continue;
            Trace.face(Convert(V[A].Position),Convert(V[B].Position),Convert(V[C].Position),
                V[A].Color.A/255.f,V[B].Color.A/255.f,V[C].Color.A/255.f);
        }
        return Trace.publish(Panels,Game,Victim,Victim.touchSerial,FFallingWeapon::Attachment(Face));
    }
};
#endif
