using UnrealBuildTool;

public class SaltEchoGame : ModuleRules
{
    public SaltEchoGame(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.Add("ProceduralMeshComponent");
        PrivateDependencyModuleNames.AddRange(new[] {"ImageCore", "ImageWrapper", "Slate", "SlateCore", "RHI", "RenderCore"});
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "SaltEcho"
        });
    }
}
