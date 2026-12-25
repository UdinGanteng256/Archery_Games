// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Test1 : ModuleRules
{
	public Test1(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"PhysicsCore",
			"NavigationSystem",
			"ProceduralMeshComponent",
			"UMG", "Slate", "SlateCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"Test1",
			"Test1/Core",
			"Test1/Archery",
			"Test1/Weapons",
			"Test1/Character",
			"Test1/AI",
			"Test1/Environment"
		});
	}
}
