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

class UDataTable;

UCLASS()
class GAMECAPSTONE_API UStarizonGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;

	/* ================ 교역품 데이터 (6.4 FTradeGoodData) ================ */

	/** ItemID로 교역품 행 조회. 없으면 nullptr. */
	const FTradeGoodData* FindTradeGood(FName ItemID) const;

	UFUNCTION(BlueprintPure, Category = "TradeGood")
	int32 GetItemMaxStock(FName ItemID) const;

	UFUNCTION(BlueprintPure, Category = "TradeGood")
	int32 GetItemBasePrice(FName ItemID) const;

	/** 한글 표시명. 데이터 없으면 ItemID 문자열 그대로 반환. */
	UFUNCTION(BlueprintPure, Category = "TradeGood")
	FString GetItemDisplayName(FName ItemID) const;

	/** 전체 교역품의 ItemID→BaseProduction, ItemID→MaxStock 맵 (상인 리필용) */
	void GetTradeLookupMaps(TMap<FName, int32>& OutBaseProduction, TMap<FName, int32>& OutMaxStock) const;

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

	/**
	 * 지정 상인에게 수락한(Accepted) 퀘스트의 완료를 시도한다.
	 * 완료 조건: 플레이어 인벤토리에 TargetItemID를 TargetAmount 이상 보유 (Sell/Fetch 공통).
	 * 성공 시: 아이템 차감 → RewardItems 지급 → 거래 경험치 → 퀘스트를 ActiveQuests에서 제거 → 자동저장.
	 * @param OutCompletedQuest 성공 시 완료된 퀘스트 사본 (상인 재고 갱신/UI 표시용). 실패 시 기본값.
	 * @param OutFailReason 실패 시 사유(대사/UI 표시용)
	 * @return 완료 처리 성공 여부
	 */
	UFUNCTION(BlueprintCallable, Category = "Quest")
	bool TryCompleteQuest(FName MerchantID, FQuestData& OutCompletedQuest, FString& OutFailReason);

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

	//==== 교역품 데이터 ====
	// Init()에서 하드코딩 경로로 로드. 6.4 김하선 작업물(DT_TradeGoods).
	UPROPERTY()
	UDataTable* TradeGoodTable = nullptr;

	static const TCHAR* TradeGoodTablePath;
};
