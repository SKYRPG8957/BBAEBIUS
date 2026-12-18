using UnrealBuildTool;

public class BBAEBIUS : ModuleRules
{
    public BBAEBIUS(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        // Editor commandlets can start without NVIDIA plugin search paths.
        // Keep DLSS out of the editor DLL import table, including on a relocated PC.
        bool DLSS = target.Type == TargetType.Game && target.Platform == UnrealTargetPlatform.Win64 && System.IO.File.Exists(
            System.IO.Path.Combine(ModuleDirectory,"..","..","Plugins","RTX","DLSS","DLSS.uplugin"));
        PrivateDefinitions.Add("ARENA_DLSS="+(DLSS?"1":"0"));
        if(DLSS)PrivateDependencyModuleNames.Add("DLSSBlueprint");
        PrivateDependencyModuleNames.AddRange(new[] { "MediaAssets", "AudioMixer", "Slate" });
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "SlateCore","PhysicsCore","HairStrandsCore","Niagara","AnimationCore", "ProceduralMeshComponent"
        });
    }
}
