// Copyright (c) 2026 Tvejzer. Licensed under the MIT License.

using UnrealBuildTool;

public class CylinderCollision : ModuleRules
{
	public CylinderCollision(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Chaos", "ChaosCore", "PhysicsCore" });
	}
}
