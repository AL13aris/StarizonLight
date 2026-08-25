// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MainQuestManager.generated.h"

/**
 * 
 */
UCLASS()
class GAMECAPSTONE_API UMainQuestManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// 챕터1 순서대로 재생할 JSON 파일명 목록 (확장자 없이, 예: "Chapter1_Opening")
	UPROPERTY(EditDefaultsOnly, Category = "MainQuest")
	TArray<FString> ChapterSequence;

	// 지금 몇 번째 단계인지
	UPROPERTY()
	int32 CurrentStageIndex = 0;

	// 다음 단계로 넘어가고, 그 JSON 파일 경로를 반환
	UFUNCTION(BlueprintCallable, Category = "MainQuest")
	FString AdvanceToNextStage();

	// 지금 재생해야 할 JSON 파일 경로 (처음 시작할 때 씀)
	UFUNCTION(BlueprintPure, Category = "MainQuest")
	FString GetCurrentStagePath() const;
};
