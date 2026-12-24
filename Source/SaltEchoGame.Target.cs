using UnrealBuildTool;

public class SaltEchoGameTarget : TargetRules
{
    public SaltEchoGameTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
        ExtraModuleNames.Add("SaltEchoGame");
    }
}
