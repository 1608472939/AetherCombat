using UnrealBuildTool;

public class AetherCombatEditorTarget : TargetRules
{
    public AetherCombatEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("AetherCombat");
    }
}
