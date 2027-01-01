using UnrealBuildTool;

public class Trident : ModuleRules
{
    public Trident(ReadOnlyTargetRules target) : base(target)
    {
        bUseUnity = false;
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {"Json", "Core", "CoreUObject", "Engine", "InputCore", "RenderCore", "MeshDescription", "StaticMeshDescription", "CesiumRuntime", "ProceduralMeshComponent"});
    }
}
