using UnrealBuildTool;

public class SaltEchoGameEditorTarget : TargetRules
{
    public SaltEchoGameEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
        ExtraModuleNames.Add("SaltEchoGame");
    }
}
