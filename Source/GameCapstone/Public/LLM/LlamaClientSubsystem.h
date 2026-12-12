// 저작권 표기는 프로젝트 설정의 설명 항목에서 작성한다.

// 이 헤더가 한 번만 포함되도록 중복 선언을 막는다.
#pragma once

// CoreMinimal.h의 타입과 API 선언을 포함한다.
#include "CoreMinimal.h"
// Subsystems/GameInstanceSubsystem.h의 타입과 API 선언을 포함한다.
#include "Subsystems/GameInstanceSubsystem.h"

// Interfaces/IHttpRequest.h의 타입과 API 선언을 포함한다.
#include "Interfaces/IHttpRequest.h"
// Interfaces/IHttpResponse.h의 타입과 API 선언을 포함한다.
#include "Interfaces/IHttpResponse.h"
// 퀘스트 데이터, 아이템 슬롯, 퀘스트 종류와 상태의 공용 타입을 사용한다.
// Player/StarizonTypes.h의 타입과 API 선언을 포함한다.
#include "Player/StarizonTypes.h"
// 언리얼 리플렉션 도구가 생성한 타입 등록 코드를 포함한다.
#include "LlamaClientSubsystem.generated.h"


 // 로컬 llama.cpp 서버(llama-server)에 퀘스트 생성을 요청하고,
 // GBNF로 강제된 JSON 응답을 FQuestData로 변환하는 서브시스템.

 // 설계 원칙 (기획서 5.5~5.6, 3주차 검증 후 개정):
 // - quest_type / target_item_id / target_amount는 LLM이 판단하지 않고
 // DecideQuestParameters()가 재고 상태를 보고 코드로 먼저 확정함.
 // - LLM은 오직 quest_text(대사) 한 가지만 생성함. 판단(로직)과 표현(문장)을
 // 분리해서, LLM이 필드 간 논리적으로 모순된 값을 낼 가능성 자체를 제거함
 // (3주차 검증에서 quest_type과 대사 내용이 불일치하는 문제가 반복 발생해 결정).
 // - 보상(RewardItems)은 LLM 응답에 없음 — CalculateReward()가 게임 로직으로 별도 계산.

 // AMerchantNPC가 아직 없으므로(6.3 예정), 오늘은 상인 정보를 파라미터로 직접 받는
 // 형태로 만들어 더미 데이터로 파이프라인만 검증함. AMerchantNPC 완성 후에는
 // 그 안에서 이 함수를 감싸서 호출하면 됨.

// 다음 클래스를 언리얼 객체 타입으로 등록한다.
UCLASS()
// ULlamaClientSubsystem 타입을 정의하고 멤버 선언 범위를 준비한다.
class GAMECAPSTONE_API ULlamaClientSubsystem : public UGameInstanceSubsystem
// LlamaClientSubsystem 상태를 관리하는 처리 범위를 시작한다.
{
	// 이 타입의 리플렉션·직렬화에 필요한 생성 코드를 삽입한다.
	GENERATED_BODY()
// 외부 호출에 공개할 멤버 영역을 시작한다.
public:

	// 서브시스템 초기 상태를 준비하는 함수의 인터페이스를 선언한다.
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;


	 // 퀘스트 생성 요청 (핵심 함수).
	 // @param MerchantID       상인 식별자 (예: "port1_merchant_02")
	 // @param MerchantInventory 상인이 실제 보유한 아이템 목록 — quest_type/target 결정에 사용됨
	 // @param PersonalityTag   상인 성격 (프롬프트에 포함되어 문체에 반영)
	 // @param OnComplete       완료 시 호출될 콜백. bSuccess=false면 Quest는 무의미한 값
	 // MaxStock/BasePrice는 UStarizonGameInstance의 FTradeGoodData 조회로 내부에서 처리.

	// 재고로 의뢰 조건을 먼저 확정하고 대사 생성을 요청하는 함수의 인터페이스를 선언한다.
	void RequestQuest(
		// 상인 식별자를 이 함수의 입력 또는 출력 인자로 선언한다.
		FName MerchantID,
		// 상인의 실제 보유 아이템을 이 함수의 입력 또는 출력 인자로 선언한다.
		const TArray<FItemSlot>& MerchantInventory,
		// 상인 성격 프롬프트를 이 함수의 입력 또는 출력 인자로 선언한다.
		const FString& PersonalityTag,
		// 퀘스트 생성 완료 콜백을 이 함수의 입력 또는 출력 인자로 선언한다.
		TFunction<void(bool bSuccess, const FQuestData& Quest)> OnComplete);


	 // 더미 데이터로 파이프라인 자체가 동작하는지 검증하는 함수.
	 // 7장 "더미 데이터 우선 원칙"에 따라, AMerchantNPC 없이도 이것만으로
	 // HTTP 요청 → GBNF 응답 → FQuestData 파싱까지 전 과정을 테스트 가능.
	 // 에디터에서 이 서브시스템을 얻어 블루프린트/콘솔에서 바로 호출해서 확인.

	// 더미 상인 재고로 퀘스트 요청 경로를 점검하는 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category = "LLM|Debug")
	// 더미 상인 재고로 퀘스트 요청 경로를 점검하는 함수의 인터페이스를 선언한다.
	void RequestDummyQuestForTesting();


	 // 거래 대금 계산 (기획서 5.6 — LLM이 아니라 게임 로직이 계산).
	 // Fetch면 플레이어가 받을 판매대금, Sell이면 플레이어가 낼 구매대금.
	 // 단가는 UStarizonGameInstance::GetItemBasePrice()(FTradeGoodData) 조회. 데이터 없으면 10.
	 // @return gold 아이템 1개짜리 배열 (금액 = TargetAmount × BasePrice × DifficultyMultiplier)

	// 품목 단가·수량·난이도로 거래 골드 금액을 계산하는 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category = "LLM|Reward")
	// 품목 단가·수량·난이도로 거래 골드 금액을 계산하는 함수의 인터페이스를 선언한다.
	TArray<FItemSlot> CalculateReward(FName TargetItemID, int32 TargetAmount, float DifficultyMultiplier = 1.0f) const;

// 이 클래스 내부에서만 사용할 상태와 보조 함수를 선언한다.
private:

	 // 재고 상태를 보고 quest_type / target_item_id / target_amount를 코드가 확정.
	 // 절대 수량이 아니라 "그 아이템의 MaxStock 대비 비율"로 판단 — 아이템마다 최대재고가
	 // 다르므로(예: Diamond MaxStock=1 vs Wheat MaxStock=40), 절대값 기준보다 정확함.
	 // 비율 25% 미만 → 부족(Fetch), 75% 이상 → 과다(Sell). 해당 없으면 false.
	 // MaxStock은 UStarizonGameInstance::GetItemMaxStock()(FTradeGoodData) 조회. 데이터 없으면 50.

	// 최대 재고 대비 비율로 부족·과다 품목과 의뢰 수량을 결정하는 함수의 인터페이스를 선언한다.
	bool DecideQuestParameters(
		// 아이템 보유 목록을 이 함수의 입력 또는 출력 인자로 선언한다.
		const TArray<FItemSlot>& Inventory,
		// 선택한 목표 품목 출력값을 이 함수의 입력 또는 출력 인자로 선언한다.
		FName& OutItemID,
		// 선택한 의뢰 종류 출력값을 이 함수의 입력 또는 출력 인자로 선언한다.
		EQuestType& OutType,
		// 선택한 목표 수량 출력값을 이 함수의 입력 또는 출력 인자로 선언한다.
		int32& OutAmount) const;

	// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 함수의 인터페이스를 선언한다.
	void OnHttpResponseReceived(
		// LLM HTTP 요청 객체를 이 함수의 입력 또는 출력 인자로 선언한다.
		FHttpRequestPtr Request,
		// LLM HTTP 응답 객체를 이 함수의 입력 또는 출력 인자로 선언한다.
		FHttpResponsePtr Response,
		// HTTP 통신 성공 여부를 이 함수의 입력 또는 출력 인자로 선언한다.
		bool bWasSuccessful,
		// 상인 식별자를 이 함수의 입력 또는 출력 인자로 선언한다.
		FName MerchantID,
		// 상인 성격 프롬프트를 이 함수의 입력 또는 출력 인자로 선언한다.
		FString PersonalityTag,
		// 게임 로직이 확정한 목표 품목을 이 함수의 입력 또는 출력 인자로 선언한다.
		FName DecidedItemID,
		// 게임 로직이 확정한 의뢰 종류를 이 함수의 입력 또는 출력 인자로 선언한다.
		EQuestType DecidedType,
		// 게임 로직이 확정한 목표 수량을 이 함수의 입력 또는 출력 인자로 선언한다.
		int32 DecidedAmount,
		// 현재 LLM 요청 시도 번호를 이 함수의 입력 또는 출력 인자로 선언한다.
		int32 AttemptNumber,
		// 퀘스트 생성 완료 콜백을 이 함수의 입력 또는 출력 인자로 선언한다.
		TFunction<void(bool, const FQuestData&)> OnComplete);

	// 확정된 의뢰 조건으로 HTTP 요청을 구성해 전송하는 함수의 인터페이스를 선언한다.
	void SendQuestRequest(
		// 상인 식별자를 이 함수의 입력 또는 출력 인자로 선언한다.
		FName MerchantID,
		// 상인 성격 프롬프트를 이 함수의 입력 또는 출력 인자로 선언한다.
		const FString& PersonalityTag,
		// 게임 로직이 확정한 목표 품목을 이 함수의 입력 또는 출력 인자로 선언한다.
		FName DecidedItemID,
		// 게임 로직이 확정한 의뢰 종류를 이 함수의 입력 또는 출력 인자로 선언한다.
		EQuestType DecidedType,
		// 게임 로직이 확정한 목표 수량을 이 함수의 입력 또는 출력 인자로 선언한다.
		int32 DecidedAmount,
		// 현재 LLM 요청 시도 번호를 이 함수의 입력 또는 출력 인자로 선언한다.
		int32 AttemptNumber,
		// 퀘스트 생성 완료 콜백을 이 함수의 입력 또는 출력 인자로 선언한다.
		TFunction<void(bool, const FQuestData&)> OnComplete);

	// LLM 실패 시 확정 조건을 유지하는 기본 대사 의뢰를 구성하는 함수의 인터페이스를 선언한다.
	FQuestData BuildFallbackQuest(
		// 상인 식별자를 이 함수의 입력 또는 출력 인자로 선언한다.
		FName MerchantID,
		// 게임 로직이 확정한 목표 품목을 이 함수의 입력 또는 출력 인자로 선언한다.
		FName DecidedItemID,
		// 게임 로직이 확정한 의뢰 종류를 이 함수의 입력 또는 출력 인자로 선언한다.
		EQuestType DecidedType,
		// 게임 로직이 확정한 목표 수량을 이 함수의 입력 또는 출력 인자로 선언한다.
		int32 DecidedAmount) const;

	// LLM 요청 최대 재시도 횟수를 1으로 설정한다.
	static constexpr int32 MaxRetryAttempts = 1;

	// 게임상태 → JSON 직렬화. 이제 quest_type/target 등은 이미 확정된 값을 그대로 전달만 함
	// 상인 성격·고정 조건·문법을 JSON 요청 본문으로 직렬화하는 함수의 인터페이스를 선언한다.
	FString BuildRequestPayload(FName MerchantID, const FString& PersonalityTag, FName DecidedItemID, EQuestType DecidedType, int32 DecidedAmount) const;

	// quest_type/target_item_id/target_amount는 고정 리터럴로 박아넣고, quest_text만 LLM이 채우도록 강제하는 GBNF 생성
	// 의뢰 조건을 고정하고 한국어 대사만 생성하도록 문법을 구성하는 함수의 인터페이스를 선언한다.
	FString BuildQuestGrammar(FName DecidedItemID, EQuestType DecidedType, int32 DecidedAmount) const;

	// 응답 JSON에서 quest_text만 추출 (나머지 필드는 이미 확정되어 있어 다시 파싱할 필요 없음)
	// 모델 JSON 응답에서 대사 문자열을 추출하는 함수의 인터페이스를 선언한다.
	bool ParseQuestResponse(const FString& RawJson, FString& OutQuestText) const;

	// llama-server 엔드포인트. 1학기 검증 코드와 동일한 기본 포트(8080) 재사용
	// 로컬 LLM 서버 요청 주소를 에디터에서 조정할 수 있는 속성으로 공개한다.
	UPROPERTY(EditDefaultsOnly, Category = "LLM")
	// 로컬 LLM 서버 요청 주소를 코드에 지정된 문자열로 설정한다.
	FString ApiUrl = TEXT("http://localhost:8080/v1/chat/completions");
// LlamaClientSubsystem 상태를 관리하는 처리 범위를 마친다.
};
