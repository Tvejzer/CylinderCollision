// Copyright (c) 2026 Tvejzer. Licensed under the MIT License.

using UnrealBuildTool;

public class CylinderCollisionEditor : ModuleRules
{
	public CylinderCollisionEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "CylinderCollision", "Engine", "PlacementMode", "Projects", "Slate", "SlateCore", "UnrealEd" });
	}
}
