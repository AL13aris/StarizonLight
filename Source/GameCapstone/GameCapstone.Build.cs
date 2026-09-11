// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class GameCapstone : ModuleRules
{
	public GameCapstone(ReadOnlyTargetRules Target) : base(Target)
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
            "SlateCore",
            "HTTP",
            "Json",
            "JsonUtilities",
            "RHI",
            "Water"
        });

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"GameCapstone",
			"GameCapstone/Variant_Platforming",
			"GameCapstone/Variant_Platforming/Animation",
			"GameCapstone/Variant_Combat",
			"GameCapstone/Variant_Combat/AI",
			"GameCapstone/Variant_Combat/Animation",
			"GameCapstone/Variant_Combat/Gameplay",
			"GameCapstone/Variant_Combat/Interfaces",
			"GameCapstone/Variant_Combat/UI",
			"GameCapstone/Variant_SideScrolling",
			"GameCapstone/Variant_SideScrolling/AI",
			"GameCapstone/Variant_SideScrolling/Gameplay",
			"GameCapstone/Variant_SideScrolling/Interfaces",
			"GameCapstone/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
