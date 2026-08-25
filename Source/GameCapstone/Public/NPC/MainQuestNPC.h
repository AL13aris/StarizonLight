// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NPC/BaseNPC.h"
#include "Player/StarizonTypes.h"   // FDialogueLine
#include "MainQuestNPC.generated.h"

/**
 * 
 */
UCLASS()
class GAMECAPSTONE_API AMainQuestNPC : public ABaseNPC
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	TArray<FDialogueLine> ScriptedLines;

	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void LoadDialogueFromJson(FString FilePath);

	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void PlayDialogueSequence();

	// IInteractable 재정의 — 강제 대화 시작
	virtual void OnInteract_Implementation(AActor* InstigatorActor) override;

private:
	UPROPERTY()
	int32 CurrentLineIndex = 0;

protected:
	virtual void BeginPlay() override;
};
