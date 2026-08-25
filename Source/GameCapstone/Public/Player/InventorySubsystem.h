// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Player/StarizonTypes.h"
#include "InventorySubsystem.generated.h"

/**
 * 
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryChanged);

UCLASS()
class GAMECAPSTONE_API UInventorySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable)
	void AddItem(FName ItemID, int32 Qty, bool bIsTradeGood =true);

	UFUNCTION(BlueprintCallable)
	bool RemoveItem(FName ItemID, int32 Qty);

	UFUNCTION(BlueprintPure)
	int32 GetItemCount(FName ItemID) const;

	UFUNCTION(BlueprintPure)
	TArray<FItemSlot> GetTradeGoods() const;

	//앞쪽 const 반환값 수정 불가, 뒤쪽 const 이 함수는 수정 안한다
	UFUNCTION(BlueprintPure)
	const TArray<FItemSlot>& GetAllItems() const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SetAllItems(const TArray<FItemSlot>& InItems);


	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnInventoryChanged OnInventoryChanged;

private:

	UPROPERTY()
	TArray<FItemSlot> Items;

	
};
