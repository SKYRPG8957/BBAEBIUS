using UnrealBuildTool;

public class BBAEBIUS : ModuleRules
{
    public BBAEBIUS(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        // Editor commandlets can start without NVIDIA plugin search paths.
        // Keep DLSS out of the editor DLL import table, including on a relocated PC.
        bool DLSS = target.Configuration != UnrealTargetConfiguration.Shipping && target.Type == TargetType.Game && target.Platform == UnrealTargetPlatform.Win64 && System.IO.File.Exists(
            System.IO.Path.Combine(ModuleDirectory,"..","..","Plugins","RTX","DLSS","DLSS.uplugin"));
        PrivateDefinitions.Add("ARENA_DLSS="+(DLSS?"1":"0"));
        if(DLSS)PrivateDependencyModuleNames.Add("DLSSBlueprint");
        if (target.Configuration != UnrealTargetConfiguration.Shipping)
            PrivateDependencyModuleNames.Add("ImageCore");
        if (target.Type == TargetType.Game)
            RuntimeDependencies.Add("$(TargetOutputDir)/Close.fol",
                System.IO.Path.Combine(ModuleDirectory, "..", "Studio", "Foley", "Close.fol"),
                StagedFileType.NonUFS);
        // The helper is built from Tools/RoomLink before staging a network build.
        // Offline and LAN builds can still be made without the Go toolchain.
        if (target.Type == TargetType.Game && target.Platform == UnrealTargetPlatform.Win64)
        {
            string Link = System.IO.Path.Combine(ModuleDirectory, "..", "..", "Binaries", "Win64", "RoomLink.exe");
            string Roster = System.IO.Path.Combine(ModuleDirectory, "..", "..", "Binaries", "Win64", "Roster.bpr");
            if (System.IO.File.Exists(Roster))
                RuntimeDependencies.Add("$(ProjectDir)/Binaries/Win64/Roster.bpr", StagedFileType.NonUFS);
            if (System.IO.File.Exists(Link))
            {
                RuntimeDependencies.Add("$(ProjectDir)/Binaries/Win64/RoomLink.exe", StagedFileType.NonUFS);
                RuntimeDependencies.Add("$(TargetOutputDir)/RoomLink-NOTICES.txt",
                    System.IO.Path.Combine(ModuleDirectory, "..", "..", "Tools", "RoomLink", "THIRD-PARTY-NOTICES.txt"),
                    StagedFileType.NonUFS);
            }
        }
        PrivateDependencyModuleNames.AddRange(new[] { "MediaAssets", "AudioMixer", "Slate", "Sockets", "ApplicationCore" });
        PrivateDependencyModuleNames.AddRange(new[] { "MeshDescription", "StaticMeshDescription" });
        // Runtime external morph resources. All access stays in implementation files.
        PrivateDependencyModuleNames.AddRange(new[] { "RenderCore", "RHI" });
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "SlateCore","PhysicsCore","HairStrandsCore","Niagara","AnimationCore", "ProceduralMeshComponent"
        });
    }
}
