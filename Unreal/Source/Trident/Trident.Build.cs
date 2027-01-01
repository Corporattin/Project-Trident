using UnrealBuildTool;

public class Trident : ModuleRules
{
    public Trident(ReadOnlyTargetRules target) : base(target)
    {
        if (target.Type == TargetType.Game)
        {
            foreach (string pattern in new[] {"*.csv", "*.mask", "*.dat"})
                RuntimeDependencies.Add("$(ProjectDir)/Content/" + pattern, StagedFileType.UFS);
        }
        bUseUnity = false;
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {"UMG", "Slate", "SlateCore", "Json", "Core", "CoreUObject", "Engine", "InputCore", "RenderCore", "MeshDescription", "StaticMeshDescription", "CesiumRuntime", "ProceduralMeshComponent"});
    }
}
