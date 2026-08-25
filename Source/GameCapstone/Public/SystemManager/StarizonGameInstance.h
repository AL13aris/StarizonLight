// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Player/StarizonTypes.h"
#include "StarizonGameInstance.generated.h"

/**
 * // 전역 데이터 컨테이너 — 기획서 6.7
// [TODO] FQuestData 구조체 완성 후: ActiveQuests / AcceptQuest / CompleteQuest / ExpireQuest / HasAcceptedQuestFrom 추가
// [TODO] UInventorySubsystem 완성 후: SaveToSlot/LoadFromSlot에 인벤토리 직렬화 추가
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPlayerLevelChanged);

UCLASS()
class GAMECAPSTONE_API UStarizonGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	/* ================ 성장 ================ */
	//성장 요소 기획서 3.3 레벨업 임계치 = 100 × 현재 레벨

	//거래 경험치증가 함수
	UFUNCTION(BlueprintCallable, Category = "Growth")
	void AddMerchantExp(int32 Amount);

	//전투 경험치증가 함수
	UFUNCTION(BlueprintCallable, Category = "Growth")
	void AddCombatExp(int32 Amount);
	
	//상인, 전투 레벨 Get 함수
	UFUNCTION(BlueprintPure, Category = "Growth")
	int32 GetMerchantLevel() const { return MerchantLevel; }

	UFUNCTION(BlueprintPure, Category = "Growth")
	int32 GetCombatLevel() const { return CombatLevel; }
	/* ================ 성장 ================ */

	/** 입항 시 호출 — LastPortID 갱신 + 자동저장 트리거 (기획서 6.7 노트) */
	UFUNCTION(BlueprintCallable, Category = "Port")
	void SetLastPort(FName PortID);

	UFUNCTION(BlueprintPure, Category = "Port")
	FName GetLastPortID() const { return LastPortID; }

	UFUNCTION(BlueprintPure, Category = "Quest")
	const TArray<FQuestData>& GetActiveQuests() const { return ActiveQuests; }

	UFUNCTION(BlueprintCallable, Category = "Quest")
	void AcceptQuest(const FQuestData& Quest);

	UFUNCTION(BlueprintPure, Category = "Quest")
	bool HasAcceptedQuestFrom(FName MerchantID) const;

	/* ================ 세이브 로드 ================ */
	UFUNCTION(BlueprintCallable, Category ="Save")
	void SaveToSlot();

	UFUNCTION(BlueprintCallable, Category = "Save")
	bool LoadFromSlot();

	UFUNCTION(BlueprintPure, Category = "Save")
	bool DoesSaveExist() const;

	//세이브 데이터 리셋 버튼용
	UFUNCTION(BlueprintCallable, Category = "Save")
	void ResetSaveData();
	/* ================ 세이브 로드 ================ */
	

	// ===== 델리게이트 (UI 구독용) =====

	UPROPERTY(BlueprintAssignable, Category = "Growth")
	FOnPlayerLevelChanged OnPlayerLevelChanged;


private:
	/* ================ 성장 ================ */
	UPROPERTY()
	int32 MerchantLevel = 1;

	UPROPERTY()
	int32 MerchantExp = 0;

	UPROPERTY()
	int32 CombatLevel = 1;

	UPROPERTY()
	int32 CombatExp = 0;

	UPROPERTY()
	FName LastPortID = NAME_None;

	/*레벨업 공동 처리: 임계치 100 x 현재 레벨 */
	static void ApplyExp(int32& Level, int32 Exp, int32 Amount);

	static const FString SaveSlotName;
	/* ================ 성장 ================ */

	//==== 퀘스트 세이브 ===
	UPROPERTY()
	TArray<FQuestData> ActiveQuests;
};
