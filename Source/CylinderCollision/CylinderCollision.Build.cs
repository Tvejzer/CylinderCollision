// Copyright (c) 2026 Tvejzer. Licensed under the MIT License.

using System.IO;
using System.Reflection;
using UnrealBuildTool;

public class CylinderCollision : ModuleRules
{
	public CylinderCollision(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Chaos", "ChaosCore", "PhysicsCore" });

		if (IsRayTracingDefineMissing(Target))
		{
			// The shared PCH is already compiled without the define, so it can't be used.
			PCHUsage = PCHUsageMode.NoPCHs;
			PrivateDefinitions.Add("RHI_RAYTRACING=1");
		}
	}

	/**
	 * An installed engine is compiled with RHI_RAYTRACING, which adds members and virtual functions to FPrimitiveSceneProxy.
	 * A project with RayTracingMode=Disabled compiles its own code without it. The scene proxy in this module would then have
	 * a different layout than the engine expects, and the renderer would crash.
	 */
	private bool IsRayTracingDefineMissing(ReadOnlyTargetRules Target)
	{
		if (Target.Platform != UnrealTargetPlatform.Win64 || Target.Type == TargetType.Server
			|| !File.Exists(Path.Combine(EngineDirectory, "Build", "InstalledBuild.txt")))
		{
			return false;
		}

		// Looked up by name, because not every 5.x version has this setting.
		PropertyInfo Property = Target.WindowsPlatform.GetType().GetProperty("RayTracingMode");
		return Property != null && Property.GetValue(Target.WindowsPlatform).ToString() == "Disabled";
	}
}
