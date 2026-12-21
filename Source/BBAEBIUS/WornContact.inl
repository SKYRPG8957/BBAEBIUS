// Use the fitted outer surface at contact. A head capsule also includes the
// face. A leg capsule can include bare tissue above or below the greave.
// All game-thread queries use local metres and the evaluated socket pose.
struct FWornContact {
    static Sand::V Local(const FVector& P){
        return {float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};
    }
    static bool Covers(UProceduralMeshComponent* Part,const Sand::Contact& Hit,int Index){
        if(!Part)return false;
        const auto& Space=Part->GetComponentTransform();
        const auto Axis=Hit.normal.len()>.5f?Hit.normal:Hit.relative.unit()*-1.f;
        if(Axis.len()<.5f)return false;
        const auto Tool=Hit.relative.unit()*-1.f;
        const auto Inset=Index==Sand::ArenaWear::Breast?.066f:Index==Sand::ArenaWear::Crown?.041f:.028f;
        const auto Start=Local(Space.InverseTransformPosition(WorldPoint(Hit.point+Axis*.154f)));
        const auto End=Local(Space.InverseTransformPosition(WorldPoint(Hit.point-Axis*Inset)));
        const auto Approach=Local(Space.InverseTransformPosition(WorldPoint(Hit.point+Tool*.119f)));
        Sand::SurfaceHit Result;
        // Only the hard part of the helmet counts. Its horsehair is not armour.
        const int Count=Index==Sand::ArenaWear::Breast?Part->GetNumSections():1;
        for(int S=0;S<Count;++S){
            const auto* Section=Part->GetProcMeshSection(S);
            if(!Section||!Section->bSectionVisible)continue;
            const auto& Faces=Section->ProcIndexBuffer;
            const auto& Verts=Section->ProcVertexBuffer;
            for(int I=0;I+2<Faces.Num();I+=3){
                const auto A=Local(Verts[Faces[I]].Position);
                const auto B=Local(Verts[Faces[I+1]].Position);
                const auto C=Local(Verts[Faces[I+2]].Position);
                if(Result.intersect(A,B,C,Start,End,I)||
                    Result.intersect(A,B,C,Approach,End,I))return true;
            }
        }
        return false;
    }
    static void Sample(const FPerformer& Body,Sand::Contact& Hit){
        using Cover=Sand::Contact::Cover;
        const int I=Sand::Fighter::armorIndex(Hit.zone,Hit.right);
        if(I<0||Hit.shield)return;
        Hit.cover=Cover::Skin;
        if(Hit.foot||Body.WornStage[I]>=3)return;
        auto* Piece=Body.Worn[I].Get();
        if(Piece&&Piece->GetAttachParent()==Body.Skin&&Covers(Piece,Hit,I))Hit.cover=Cover::Plate;
        if(I==Sand::ArenaWear::RightArm&&Hit.bone==6&&Body.UpperGuard.IsValid()&&
           Body.UpperGuard->GetAttachParent()==Body.Skin&&Covers(Body.UpperGuard.Get(),Hit,I))Hit.cover=Cover::Plate;
    }
};
