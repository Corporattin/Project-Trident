using UnrealBuildTool;

public class Trident : ModuleRules
{
    public Trident(ReadOnlyTargetRules target) : base(target)
    {
        if (target.Type == TargetType.Game)
        {
            RuntimeDependencies.Add("$(EngineDir)/Plugins/Runtime/SunPosition/Resources/SunPosition.png", StagedFileType.UFS);
            foreach (string pattern in new[] {"*.csv", "*.mask", "*.dat"})
                RuntimeDependencies.Add("$(ProjectDir)/Content/" + pattern, StagedFileType.UFS);
        }
        bUseUnity = false;
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {"UMG", "Slate", "SlateCore", "Json", "Core", "CoreUObject", "Engine", "InputCore", "RenderCore", "MeshDescription", "StaticMeshDescription", "CesiumRuntime", "ProceduralMeshComponent"});
    }
}
