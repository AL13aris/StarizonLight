// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "StarizonTypes.generated.h"

/**
 * 
 */

USTRUCT(BlueprintType)
struct FItemSlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FName ItemID; // 아이템 ID

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	int32 Quantity; // 아이템 수량

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	bool bIsTradeGood = true; // 거래 가능 여부

};

UENUM(BlueprintType)
enum class EQuestType : uint8
{
	Sell UMETA(DisplayName = "처분형"), //처분형
	Fetch UMETA(DisplayName = "조달형") // 조달형
};

UENUM(BlueprintType)
enum class EQuestState : uint8
{
	None UMETA(DisplayName = "없음"),
	Proposed UMETA(DisplayName = "제안됨"),//제안됨
	Accepted UMETA(DisplayName = "수락됨,잠금"), // 수락됨,잠금
	Completed UMETA(DisplayName = "완료됨"), // 완료됨
	Expired UMETA(DisplayName = "기간 초과")// 기간 초과
};

USTRUCT(BlueprintType)
struct FQuestData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	FName QuestID;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	FString QuestText;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	EQuestType QuestType;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	EQuestState QuestState = EQuestState::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	FName TargetItemID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	int32 TargetAmount;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	float TimeLimit;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	TArray<FItemSlot> RewardItems;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	FName GiverMerchantID;


};

USTRUCT(BlueprintType)
struct FMerchantInventory
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant")
	TMap<FName, int32> ItemStock;

	// 함수는 구조체 안에 선언 가능 (일반 C++ 함수처럼)
	void RefillOnArrival(int32 DaysElapsed, const TMap<FName, int32>& BaseProductionLookup, const TMap<FName, int32>& MaxStockLookup);
};

USTRUCT(BlueprintType)
struct FDialogueLine
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FString SpeakerName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FString Text;
};