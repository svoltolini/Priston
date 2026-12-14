using UnrealBuildTool;

public class Priston : ModuleRules
{
    public Priston(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput",
            "NavigationSystem", "ProceduralMeshComponent"
        });
    }
}
