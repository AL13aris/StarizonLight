
// Fill out your copyright notice in the Description page of Project Settings.


#include "SystemManager/MainQuestManager.h"
#include "Misc/Paths.h"

void UMainQuestManager::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    ChapterSequence = {
        TEXT("Chapter1_Opening"),
        TEXT("Chapter1_Event01"),
        TEXT("Chapter1_Event02"),
        TEXT("Chapter1_Event03"),
        TEXT("Chapter1_IntermediateStage"),
        TEXT("Chapter1_Ending")
    };

}

FString UMainQuestManager::AdvanceToNextStage()
{
    CurrentStageIndex++;
    return GetCurrentStagePath();
}

FString UMainQuestManager::GetCurrentStagePath() const
{
    if (CurrentStageIndex >= ChapterSequence.Num())
    {
        return FString(); // 빈 문자열 — 더 이상 진행할 단계가 없음
    }

    FString FileName = ChapterSequence[CurrentStageIndex];
    return FPaths::ProjectContentDir() + TEXT("_Main/02_Blueprints/NPC/Dialogue/") + FileName + TEXT(".json");
}
