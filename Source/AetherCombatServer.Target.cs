using UnrealBuildTool;

public class AetherCombatServerTarget : TargetRules
{
    public AetherCombatServerTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Server;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("AetherCombat");
    }
}
