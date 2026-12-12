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

		// StarizonOcean 플러그인 API(브리지 등록, 바람 라이브러리, 프로젝트 설정)를 cpp에서만 쓰므로 Private에 추가하고, 설정 헤더가 포함하는 DeveloperSettings도 함께 추가합니다.
		PrivateDependencyModuleNames.AddRange(new string[] { "ProceduralMeshComponent", "Niagara", "StarizonOcean", "DeveloperSettings" });

		// llama-server 실행 파일 폴더(CPU·CUDA)를 패키지의 같은 위치(Binaries/Win64/LlamaCPP)로 함께 복사한다.
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			// 하위 폴더 전체를 패키지 실행 파일 옆에 일반 파일로 스테이징한다.
			RuntimeDependencies.Add("$(ProjectDir)/Binaries/Win64/LlamaCPP/...", StagedFileType.NonUFS);
		}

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
