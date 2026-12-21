using UnrealBuildTool;

public class BBAEBIUS : ModuleRules
{
    public BBAEBIUS(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "SlateCore", "ProceduralMeshComponent", "HairStrandsCore", "Niagara", "RenderCore", "RHI"
        });
    }
}
