using UnrealBuildTool;

public class SaltEcho : ModuleRules
{
    public SaltEcho(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });
        PrivateDependencyModuleNames.AddRange(new[] { "InputCore", "Projects", "ProceduralMeshComponent" });
        RuntimeDependencies.Add("$(PluginDir)/Resources/Inbound.wav", StagedFileType.NonUFS);
        RuntimeDependencies.Add("$(PluginDir)/Resources/HarborBell.wav", StagedFileType.NonUFS);
        RuntimeDependencies.Add("$(PluginDir)/Resources/DistantReply.wav", StagedFileType.NonUFS);
    }
}
