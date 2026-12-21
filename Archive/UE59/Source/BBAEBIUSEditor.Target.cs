using UnrealBuildTool;

public class BBAEBIUSEditorTarget : TargetRules
{
    public BBAEBIUSEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("BBAEBIUS");
    }
}
