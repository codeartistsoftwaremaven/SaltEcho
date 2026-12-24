using UnrealBuildTool;

public class SaltEchoGame : ModuleRules
{
    public SaltEchoGame(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "SaltEcho"
        });
    }
}
