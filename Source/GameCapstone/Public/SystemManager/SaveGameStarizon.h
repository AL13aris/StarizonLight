// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Player/StarizonTypes.h"
#include "SaveGameStarizon.generated.h"

/**
 * // SaveGameStarizon.h  (1차 버전 — 시스템 매니저 최소 구성)
// 자동저장 전용 세이브 데이터 — 기획서 6.7 (수동 슬롯 없음)
// [TODO] FItemSlot 완성 후: TArray<FItemSlot> Inventory 추가
// [TODO] FQuestData 완성 후: TArray<FQuestData> ActiveQuests 추가
 */
UCLASS()
class GAMECAPSTONE_API USaveGameStarizon : public USaveGame
{
	GENERATED_BODY()


public:
	/*세이브 할 목록*/
	UPROPERTY() 
	int32 MerchantLevel = 1;

	UPROPERTY() 
	int32 MerchantExp = 0;

	UPROPERTY() 
	int32 CombatLevel = 1;

	UPROPERTY() 
	int32 CombatExp = 0;

	UPROPERTY() 
	FName LastPortID = NAME_None;   // 스폰 위치 복원용

	UPROPERTY() 
	int32 CurrentGameDay = 0;       // UWorldTimeSubsystem에서 복사

	//==== 인벤토리 세이브 ====
	UPROPERTY()
	TArray<FItemSlot> Inventory;
	
	//==== 퀘스트 세이브 ===
	UPROPERTY() 
	TArray<FQuestData> ActiveQuests;
	
};
