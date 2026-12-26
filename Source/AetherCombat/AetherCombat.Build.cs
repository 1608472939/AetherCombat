using UnrealBuildTool;

public class AetherCombat : ModuleRules
{
    public AetherCombat(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "PhysicsCore", "EnhancedInput"
        });
        PublicIncludePaths.Add(ModuleDirectory);
    }
}
