using UnrealBuildTool;

public class Priston : ModuleRules
{
    public Priston(ReadOnlyTargetRules target) : base(target)
    {
        PrivateDependencyModuleNames.AddRange(new[] { "RenderCore", "RHI", "SlateCore", "AudioExtensions" });
        if (target.Configuration != UnrealTargetConfiguration.Shipping)
            PrivateDependencyModuleNames.AddRange(new[] { "HTTP", "Json" });
        if (target.Configuration == UnrealTargetConfiguration.Development)
            PrivateDependencyModuleNames.Add("Renderer");
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput",
            "NavigationSystem", "ProceduralMeshComponent"
        });
    }
}
