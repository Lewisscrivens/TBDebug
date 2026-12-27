// Copyright Lewis Scrivens. All Rights Reserved.

using UnrealBuildTool;

public class TBDebugDraw : ModuleRules
{
    public TBDebugDraw(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "PhysicsCore",
            "Chaos"
        });
    }
}
