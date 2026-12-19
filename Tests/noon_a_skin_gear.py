from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"Source/BBAEBIUS/SkinImpact.inl").read_text("utf-8-sig")
start=s.index('for(USceneComponent* Child:Actor.Skin->GetAttachChildren()){')
end=s.index("return false;",start)
for key in ["Cast<UProceduralMeshComponent>(Child)","!IsValid(Part)","!Part->IsVisible()","!Part->IsRegistered()","Part==Actor.CastHead","Part==Actor.Sword","Part==Actor.Helm","Part->GetComponentTransform()"]:
    assert key in s[start:end],key
print("scene component children, visible gear only")
