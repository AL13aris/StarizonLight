// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NPC/BaseNPC.h"
#include "NPC/QuestGiver.h"
#include "Player/StarizonTypes.h"
#include "MerchantNPC.generated.h"

/**
 * 
 */
UCLASS()
class GAMECAPSTONE_API AMerchantNPC : public ABaseNPC, public IQuestGiver
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant")
	FMerchantInventory Inventory;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant")
	FString PersonalityTag;

	UFUNCTION(BlueprintCallable, Category = "Merchant")
	TArray<FItemSlot> GetInventorySnapshot() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant")
	FName MerchantID;

	
	virtual void OnInteract_Implementation(AActor* InstigatorActor) override;


	// IQuestGiver 구현
	virtual FQuestData GetCurrentQuest_Implementation() override;
	virtual void RequestNewQuest_Implementation() override;

	/**
	 * 이 상인에게 수락한 퀘스트의 완료/만료를 점검한다 (기획서 6.5).
	 * 현재는 "완료 감지"만 구현 — 재대화 시점에 GI->TryCompleteQuest() 호출.
	 * [TODO] FQuestData::TimeLimit 기획 확정 후 시간 초과 → Expired 처리 추가.
	 */
	UFUNCTION(BlueprintCallable, Category = "Merchant")
	void CheckQuestExpiry();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// LLM 퀘스트 요청이 진행 중인 동안 중복 요청을 막는 가드 (비동기 응답 대기 중 재대화 방지)
	bool bQuestRequestInProgress = false;

	// UWorldTimeSubsystem::OnGameDayChanged 구독 — 하루 지날 때마다 재고 리필
	UFUNCTION()
	void HandleGameDayChanged(int32 NewDay);
};
