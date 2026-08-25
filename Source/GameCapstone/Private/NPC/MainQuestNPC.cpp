// Fill out your copyright notice in the Description page of Project Settings.


#include "NPC/MainQuestNPC.h"
#include "Misc/FileHelper.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/Paths.h"
#include "SystemManager/MainQuestManager.h"

void AMainQuestNPC::LoadDialogueFromJson(FString FilePath)
{

    FString JsonString;
    if (!FFileHelper::LoadFileToString(JsonString, *FilePath))
    {
        UE_LOG(LogTemp, Error, TEXT("LoadDialogueFromJson: 파일을 못 찾음 - %s"), *FilePath);
        return;
    }

    TSharedPtr<FJsonObject> JsonObject;
    TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonString);
    if (!FJsonSerializer::Deserialize(Reader, JsonObject) || !JsonObject.IsValid())
    {
        UE_LOG(LogTemp, Error, TEXT("LoadDialogueFromJson: JSON 파싱 실패"));
        return;
    }

    const TArray<TSharedPtr<FJsonValue>>* LinesArray;
    if (JsonObject->TryGetArrayField(TEXT("lines"), LinesArray))
    {
        ScriptedLines.Empty();

        for (const TSharedPtr<FJsonValue>& LineValue : *LinesArray)
        {
            TSharedPtr<FJsonObject> LineObj = LineValue->AsObject();
            if (LineObj.IsValid())
            {
                FDialogueLine NewLine;
                LineObj->TryGetStringField(TEXT("speaker"), NewLine.SpeakerName);
                LineObj->TryGetStringField(TEXT("text"), NewLine.Text);
                ScriptedLines.Add(NewLine);
            }
        }
    }
}

void AMainQuestNPC::PlayDialogueSequence()
{
    if (CurrentLineIndex >= ScriptedLines.Num())
    {
        UMainQuestManager* QuestManager = GetGameInstance()->GetSubsystem<UMainQuestManager>();
        if (QuestManager)
        {
            FString NextPath = QuestManager->AdvanceToNextStage();
            if (!NextPath.IsEmpty())
            {
                LoadDialogueFromJson(NextPath);
                CurrentLineIndex = 0;  // 새 대화니까 처음부터
            }
            else
            {
                UE_LOG(LogTemp, Log, TEXT("PlayDialogueSequence: 챕터1 전체 대화 종료"));
            }
        }
        return;
    }

    const FDialogueLine& CurrentLine = ScriptedLines[CurrentLineIndex];
    // [TODO] 실제로는 UMainDialogueWidget에 CurrentLine.SpeakerName/Text를 전달해야 함
    UE_LOG(LogTemp, Log, TEXT("[%s] %s"), *CurrentLine.SpeakerName, *CurrentLine.Text);

    CurrentLineIndex++;

}

void AMainQuestNPC::OnInteract_Implementation(AActor* InstigatorActor)
{
    Super::OnInteract_Implementation(InstigatorActor);  // ZoomToNPC() 먼저

    PlayDialogueSequence();  // 대화 시작 (첫 줄 출력)

}

void AMainQuestNPC::BeginPlay()
{

    Super::BeginPlay();

    UMainQuestManager* QuestManager = GetGameInstance()->GetSubsystem<UMainQuestManager>();
    if (QuestManager)
    {
        FString FilePath = QuestManager->GetCurrentStagePath();
        LoadDialogueFromJson(FilePath);
    }

    UE_LOG(LogTemp, Log, TEXT("로드된 대사 줄 수: %d"), ScriptedLines.Num());
}
