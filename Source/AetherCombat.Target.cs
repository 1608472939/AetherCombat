using UnrealBuildTool;

public class AetherCombatTarget : TargetRules
{
    public AetherCombatTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("AetherCombat");
    }
}
