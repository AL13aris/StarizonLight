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
};
