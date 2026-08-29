// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Player/StarizonTypes.h"   // FQuestData, FItemSlot, EQuestType, EQuestState
#include "LlamaClientSubsystem.generated.h"

/**
 * 로컬 llama.cpp 서버(llama-server)에 퀘스트 생성을 요청하고,
 * GBNF로 강제된 JSON 응답을 FQuestData로 변환하는 서브시스템.
 *
 * 설계 원칙 (기획서 5.5~5.6, 3주차 검증 후 개정):
 * - quest_type / target_item_id / target_amount는 LLM이 판단하지 않고
 *   DecideQuestParameters()가 재고 상태를 보고 코드로 먼저 확정함.
 * - LLM은 오직 quest_text(대사) 한 가지만 생성함. 판단(로직)과 표현(문장)을
 *   분리해서, LLM이 필드 간 논리적으로 모순된 값을 낼 가능성 자체를 제거함
 *   (3주차 검증에서 quest_type과 대사 내용이 불일치하는 문제가 반복 발생해 결정).
 * - 보상(RewardItems)은 LLM 응답에 없음 — CalculateReward()가 게임 로직으로 별도 계산.
 *
 * AMerchantNPC가 아직 없으므로(6.3 예정), 오늘은 상인 정보를 파라미터로 직접 받는
 * 형태로 만들어 더미 데이터로 파이프라인만 검증함. AMerchantNPC 완성 후에는
 * 그 안에서 이 함수를 감싸서 호출하면 됨.
 */
UCLASS()
class GAMECAPSTONE_API ULlamaClientSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/**
	 * 퀘스트 생성 요청 (핵심 함수).
	 * @param MerchantID       상인 식별자 (예: "port1_merchant_02")
	 * @param MerchantInventory 상인이 실제 보유한 아이템 목록 — quest_type/target 결정에 사용됨
	 * @param PersonalityTag   상인 성격 (프롬프트에 포함되어 문체에 반영)
	 * @param OnComplete       완료 시 호출될 콜백. bSuccess=false면 Quest는 무의미한 값
	 * MaxStock/BasePrice는 UStarizonGameInstance의 FTradeGoodData 조회로 내부에서 처리.
	 */
	void RequestQuest(
		FName MerchantID,
		const TArray<FItemSlot>& MerchantInventory,
		const FString& PersonalityTag,
		TFunction<void(bool bSuccess, const FQuestData& Quest)> OnComplete);

	/**
	 * 더미 데이터로 파이프라인 자체가 동작하는지 검증하는 함수.
	 * 7장 "더미 데이터 우선 원칙"에 따라, AMerchantNPC 없이도 이것만으로
	 * HTTP 요청 → GBNF 응답 → FQuestData 파싱까지 전 과정을 테스트 가능.
	 * 에디터에서 이 서브시스템을 얻어 블루프린트/콘솔에서 바로 호출해서 확인.
	 */
	UFUNCTION(BlueprintCallable, Category = "LLM|Debug")
	void RequestDummyQuestForTesting();

	/**
	 * 거래 대금 계산 (기획서 5.6 — LLM이 아니라 게임 로직이 계산).
	 * Fetch면 플레이어가 받을 판매대금, Sell이면 플레이어가 낼 구매대금.
	 * 단가는 UStarizonGameInstance::GetItemBasePrice()(FTradeGoodData) 조회. 데이터 없으면 10.
	 * @return gold 아이템 1개짜리 배열 (금액 = TargetAmount × BasePrice × DifficultyMultiplier)
	 */
	UFUNCTION(BlueprintCallable, Category = "LLM|Reward")
	TArray<FItemSlot> CalculateReward(FName TargetItemID, int32 TargetAmount, float DifficultyMultiplier = 1.0f) const;

private:
	/**
	 * 재고 상태를 보고 quest_type / target_item_id / target_amount를 코드가 확정.
	 * 절대 수량이 아니라 "그 아이템의 MaxStock 대비 비율"로 판단 — 아이템마다 최대재고가
	 * 다르므로(예: Diamond MaxStock=1 vs Wheat MaxStock=40), 절대값 기준보다 정확함.
	 * 비율 25% 미만 → 부족(Fetch), 75% 이상 → 과다(Sell). 해당 없으면 false.
	 * MaxStock은 UStarizonGameInstance::GetItemMaxStock()(FTradeGoodData) 조회. 데이터 없으면 50.
	 */
	bool DecideQuestParameters(
		const TArray<FItemSlot>& Inventory,
		FName& OutItemID,
		EQuestType& OutType,
		int32& OutAmount) const;

	void OnHttpResponseReceived(
		FHttpRequestPtr Request,
		FHttpResponsePtr Response,
		bool bWasSuccessful,
		FName MerchantID,
		FString PersonalityTag,
		FName DecidedItemID,
		EQuestType DecidedType,
		int32 DecidedAmount,
		int32 AttemptNumber,
		TFunction<void(bool, const FQuestData&)> OnComplete);

	void SendQuestRequest(
		FName MerchantID, 
		const FString& PersonalityTag, 
		FName DecidedItemID, 
		EQuestType DecidedType, 
		int32 DecidedAmount, 
		int32 AttemptNumber, 
		TFunction<void(bool, const FQuestData&)> OnComplete);

	FQuestData BuildFallbackQuest(
		FName MerchantID, 
		FName DecidedItemID, 
		EQuestType DecidedType, 
		int32 DecidedAmount) const;

	static constexpr int32 MaxRetryAttempts = 1;

	/** 게임상태 → JSON 직렬화. 이제 quest_type/target 등은 이미 확정된 값을 그대로 전달만 함 */
	FString BuildRequestPayload(FName MerchantID, const FString& PersonalityTag, FName DecidedItemID, EQuestType DecidedType, int32 DecidedAmount) const;

	/** quest_type/target_item_id/target_amount는 고정 리터럴로 박아넣고, quest_text만 LLM이 채우도록 강제하는 GBNF 생성 */
	FString BuildQuestGrammar(FName DecidedItemID, EQuestType DecidedType, int32 DecidedAmount) const;

	/** 응답 JSON에서 quest_text만 추출 (나머지 필드는 이미 확정되어 있어 다시 파싱할 필요 없음) */
	bool ParseQuestResponse(const FString& RawJson, FString& OutQuestText) const;

	/** llama-server 엔드포인트. 1학기 검증 코드와 동일한 기본 포트(8080) 재사용 */
	UPROPERTY(EditDefaultsOnly, Category = "LLM")
	FString ApiUrl = TEXT("http://localhost:8080/v1/chat/completions");
};
