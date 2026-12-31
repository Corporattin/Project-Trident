using UnrealBuildTool;

public class Trident : ModuleRules
{
    public Trident(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {"Core", "CoreUObject", "Engine", "InputCore", "RenderCore", "MeshDescription", "StaticMeshDescription", "CesiumRuntime", "ProceduralMeshComponent"});
    }
}
