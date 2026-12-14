using UnrealBuildTool;

public class PristonTarget : TargetRules
{
    public PristonTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        // Keep optional editor, assistant and authoring plugins out of the game.
        bAllowEnginePluginsEnabledByDefault = false;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("Priston");
    }
}
