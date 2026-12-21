using UnrealBuildTool;

public class BBAEBIUSTarget : TargetRules
{
    public BBAEBIUSTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("BBAEBIUS");
    }
}
