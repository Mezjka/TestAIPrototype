// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class TestAIPrototype : ModuleRules
{
	public TestAIPrototype(ReadOnlyTargetRules Target) : base(Target)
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
			"UMG",
			"Slate",
			"GameplayTasks",
            "NavigationSystem",
            "GameplayAbilities",
            "GameplayTags"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"TestAIPrototype",
			"TestAIPrototype/Variant_Platforming",
			"TestAIPrototype/Variant_Platforming/Animation",
			"TestAIPrototype/Variant_Combat",
			"TestAIPrototype/Variant_Combat/AI",
			"TestAIPrototype/Variant_Combat/Animation",
			"TestAIPrototype/Variant_Combat/Gameplay",
			"TestAIPrototype/Variant_Combat/Interfaces",
			"TestAIPrototype/Variant_Combat/UI",
			"TestAIPrototype/Variant_SideScrolling",
			"TestAIPrototype/Variant_SideScrolling/AI",
			"TestAIPrototype/Variant_SideScrolling/Gameplay",
			"TestAIPrototype/Variant_SideScrolling/Interfaces",
			"TestAIPrototype/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
