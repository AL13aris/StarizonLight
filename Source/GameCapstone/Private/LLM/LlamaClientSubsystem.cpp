// 저작권 표기는 프로젝트 설정의 설명 항목에서 작성한다.


// LLM/LlamaClientSubsystem.h의 타입과 API 선언을 포함한다.
#include "LLM/LlamaClientSubsystem.h"
// SystemManager/StarizonGameInstance.h의 타입과 API 선언을 포함한다.
#include "SystemManager/StarizonGameInstance.h"
// HttpModule.h의 타입과 API 선언을 포함한다.
#include "HttpModule.h"
// Dom/JsonObject.h의 타입과 API 선언을 포함한다.
#include "Dom/JsonObject.h"
// Dom/JsonValue.h의 타입과 API 선언을 포함한다.
#include "Dom/JsonValue.h"
// Serialization/JsonWriter.h의 타입과 API 선언을 포함한다.
#include "Serialization/JsonWriter.h"
// Serialization/JsonSerializer.h의 타입과 API 선언을 포함한다.
#include "Serialization/JsonSerializer.h"

// 서브시스템 초기 상태를 준비하는 함수의 구현을 정의한다.
void ULlamaClientSubsystem::Initialize(FSubsystemCollectionBase& Collection)
// 서브시스템 초기 상태를 준비하는 처리 범위를 시작한다.
{
	// 부모 클래스의 Initialize 수명 주기 처리를 수행한다.
	Super::Initialize(Collection);
	// 서브시스템 초기 상태를 준비하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
	UE_LOG(LogTemp, Log, TEXT("ULlamaClientSubsystem: 초기화 완료. Endpoint=%s"), *ApiUrl);

// 서브시스템 초기 상태를 준비하는 처리 범위를 마친다.
}
// ===================================================================
// 요청
// ===================================================================
// 재고로 의뢰 조건을 먼저 확정하고 대사 생성을 요청하는 함수의 구현을 정의한다.
void ULlamaClientSubsystem::RequestQuest(FName MerchantID, const TArray<FItemSlot>& MerchantInventory, const FString& PersonalityTag, TFunction<void(bool bSuccess, const FQuestData& Quest)> OnComplete)
// 재고로 의뢰 조건을 먼저 확정하고 대사 생성을 요청하는 처리 범위를 시작한다.
{
	// [변경] LLM에게 맡기지 않고 코드가 먼저 확정 (5.6 원칙과 동일한 방향 — 판단은 코드, 문장만 LLM)
	// 게임 로직이 확정한 목표 품목을 보관할 변수를 선언한다.
	FName DecidedItemID;
	// 게임 로직이 확정한 의뢰 종류를 보관할 변수를 선언한다.
	EQuestType DecidedType;
	// 게임 로직이 확정한 목표 수량을 보관할 변수를 선언한다.
	int32 DecidedAmount;
	// 재고에서 부족하거나 과다한 품목을 찾지 못하면 의뢰 없이 요청을 종료한다.
	if (!DecideQuestParameters(MerchantInventory, DecidedItemID, DecidedType, DecidedAmount))
	// 재고로 의뢰 조건을 먼저 확정하고 대사 생성을 요청하는 처리 범위를 시작한다.
	{
		// 재고로 의뢰 조건을 먼저 확정하고 대사 생성을 요청하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
		UE_LOG(LogTemp, Log, TEXT("RequestQuest: %s는 재고가 안정적이라 지금은 퀘스트 없음"), *MerchantID.ToString());
		// 요청자 콜백에 생성 성공 여부와 최종 의뢰를 전달한다.
		OnComplete(false, FQuestData{});
		// 재고로 의뢰 조건을 먼저 확정하고 대사 생성을 요청하는 작업을 이 지점에서 종료한다.
		return;
	// 재고로 의뢰 조건을 먼저 확정하고 대사 생성을 요청하는 처리 범위를 마친다.
	}

	// 확정된 의뢰 조건으로 HTTP 요청을 구성해 전송하는 처리를 호출한다.
	SendQuestRequest(MerchantID, PersonalityTag, DecidedItemID, DecidedType, DecidedAmount, 0, OnComplete);
// 재고로 의뢰 조건을 먼저 확정하고 대사 생성을 요청하는 처리 범위를 마친다.
}

// 더미 상인 재고로 퀘스트 요청 경로를 점검하는 함수의 구현을 정의한다.
void ULlamaClientSubsystem::RequestDummyQuestForTesting()
// 더미 상인 재고로 퀘스트 요청 경로를 점검하는 처리 범위를 시작한다.
{
	// 더미 상인: Bread 재고가 적은 상황 → 조달형(Fetch) 퀘스트가 나오길 기대 (Bread MaxStock=12)
	// 테스트용 더미 상인 재고를 보관할 변수를 선언한다.
	TArray<FItemSlot> DummyInventory;
	// 테스트용 더미 상인 재고: 목록이나 집합에 항목을 추가한다.
	DummyInventory.Add(FItemSlot{ TEXT("Bread"), 1, true });
	// 테스트용 더미 상인 재고: 목록이나 집합에 항목을 추가한다.
	DummyInventory.Add(FItemSlot{ TEXT("Cloth"), 11, true });
	// 테스트용 더미 상인 재고: 목록이나 집합에 항목을 추가한다.
	DummyInventory.Add(FItemSlot{ TEXT("gold"), 500, false });

	// 재고로 의뢰 조건을 먼저 확정하고 대사 생성을 요청하는 처리를 호출한다.
	RequestQuest(TEXT("dummy_merchant_01"), DummyInventory, TEXT("근면한, 직설적인"),
		// 더미 상인 재고로 퀘스트 요청 경로를 점검에 사용할 콜백의 캡처 값과 매개변수를 지정한다.
		[](bool bSuccess, const FQuestData& Quest)
		// 더미 상인 재고로 퀘스트 요청 경로를 점검하는 처리 범위를 시작한다.
		{
			// 더미 의뢰 생성이 성공했으면 반환된 대사와 거래 조건을 로그로 확인한다.
			if (bSuccess)
			// 더미 상인 재고로 퀘스트 요청 경로를 점검하는 처리 범위를 시작한다.
			{
				// 더미 상인 재고로 퀘스트 요청 경로를 점검하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
				UE_LOG(LogTemp, Log, TEXT("[더미 테스트 성공] QuestText=\"%s\" Type=%d Target=%s x%d"),
					// 더미 의뢰의 대사·종류·품목·수량을 성공 로그 인자로 전달한다.
					*Quest.QuestText, (int32)Quest.QuestType, *Quest.TargetItemID.ToString(), Quest.TargetAmount);
			// 더미 상인 재고로 퀘스트 요청 경로를 점검하는 처리 범위를 마친다.
			}
			// 앞선 조건이 성립하지 않은 경우에 수행할 처리를 선택한다.
			else
			// 더미 상인 재고로 퀘스트 요청 경로를 점검하는 처리 범위를 시작한다.
			{
				// 더미 상인 재고로 퀘스트 요청 경로를 점검하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
				UE_LOG(LogTemp, Error, TEXT("[더미 테스트 실패] 파이프라인 점검 필요"));
			// 더미 상인 재고로 퀘스트 요청 경로를 점검하는 처리 범위를 마친다.
			}
		// 더미 상인 재고로 퀘스트 요청 경로를 점검하는 처리 범위를 마친다.
		});
// 더미 상인 재고로 퀘스트 요청 경로를 점검하는 처리 범위를 마친다.
}
// ===================================================================
// 퀘스트 파라미터 결정 (신규 — LLM 대신 코드가 판단)
// ===================================================================
// 최대 재고 대비 비율로 부족·과다 품목과 의뢰 수량을 결정하는 함수의 구현을 정의한다.
bool ULlamaClientSubsystem::DecideQuestParameters(const TArray<FItemSlot>& Inventory, FName& OutItemID, EQuestType& OutType, int32& OutAmount) const
// 최대 재고 대비 비율로 부족·과다 품목과 의뢰 수량을 결정하는 처리 범위를 시작한다.
{
	// 프로젝트 게임 인스턴스에 필요한 객체나 조회 결과를 확보한다.
	const UStarizonGameInstance* GI = Cast<UStarizonGameInstance>(GetGameInstance());
	// MaxStock은 GI의 FTradeGoodData 조회. 데이터 없으면 GetItemMaxStock()가 기본 50 반환.
	// 품목 최대 재고 조회 람다를 익명 함수로 정의하고 필요한 주변 값을 캡처한다.
	auto LookupMaxStock = [GI](FName ItemID) -> int32
	// 최대 재고 대비 비율로 부족·과다 품목과 의뢰 수량을 결정하는 처리 범위를 시작한다.
	{
		// GI ? GI->GetItemMaxStock(ItemID) : 50을 호출자에게 반환한다.
		return GI ? GI->GetItemMaxStock(ItemID) : 50;
	// 최대 재고 대비 비율로 부족·과다 품목과 의뢰 수량을 결정하는 처리 범위를 마친다.
	};

	// 비율 25% 미만 → 부족
	// 품목 부족 판정의 재고 비율 기준을 0.25f으로 설정한다.
	constexpr float LowRatioThreshold = 0.25f;
	// 비율 75% 이상 → 과다
	// 품목 과다 판정의 재고 비율 기준을 0.75f으로 설정한다.
	constexpr float HighRatioThreshold = 0.75f;

	// 재고 비율이 가장 낮은 부족 품목을 유효한 객체 없음으로 설정한다.
	const FItemSlot* LowestRatioSlot = nullptr;
	// 지금까지 발견한 최소 재고 비율을 1.f으로 설정한다.
	float LowestRatio = 1.f;
	// 재고 비율이 가장 높은 과다 품목을 유효한 객체 없음으로 설정한다.
	const FItemSlot* HighestRatioSlot = nullptr;
	// 지금까지 발견한 최대 재고 비율을 0.f으로 설정한다.
	float HighestRatio = 0.f;

	// 아이템 보유 목록의 각 항목을 차례로 처리한다.
	for (const FItemSlot& Slot : Inventory)
	// 최대 재고 대비 비율로 부족·과다 품목과 의뢰 수량을 결정하는 처리 범위를 시작한다.
	{
		// 교역품이 아닌 슬롯은 의뢰 대상 선택에서 제외한다.
		if (!Slot.bIsTradeGood) continue;

		// 품목 최대 재고 수량을 LookupMaxStock(Slot.ItemID)으로 설정한다.
		const int32 MaxStock = LookupMaxStock(Slot.ItemID);
		// 잘못된 데이터 방어
		// 최대 재고가 0 이하인 잘못된 품목은 비율 계산에서 제외한다.
		if (MaxStock <= 0) continue;

		// 최대 재고 대비 현재 보유 비율을 static_cast<float>(Slot.Quantity) / static_cast<float>(MaxStock)으로 설정한다.
		const float Ratio = static_cast<float>(Slot.Quantity) / static_cast<float>(MaxStock);

		// 재고 비율이 부족 기준보다 낮고 이전 후보보다도 적으면 새 부족 품목 후보로 선택한다.
		if (Ratio < LowRatioThreshold && Ratio < LowestRatio)
		// 최대 재고 대비 비율로 부족·과다 품목과 의뢰 수량을 결정하는 처리 범위를 시작한다.
		{
			// 지금까지 발견한 최소 재고 비율을 최대 재고 대비 현재 보유 비율로 설정한다.
			LowestRatio = Ratio;
			// 재고 비율이 가장 낮은 부족 품목을 &Slot으로 설정한다.
			LowestRatioSlot = &Slot;
		// 최대 재고 대비 비율로 부족·과다 품목과 의뢰 수량을 결정하는 처리 범위를 마친다.
		}
		// 재고 비율이 과다 기준 이상이고 이전 후보보다도 많으면 새 과다 품목 후보로 선택한다.
		if (Ratio >= HighRatioThreshold && Ratio > HighestRatio)
		// 최대 재고 대비 비율로 부족·과다 품목과 의뢰 수량을 결정하는 처리 범위를 시작한다.
		{
			// 지금까지 발견한 최대 재고 비율을 최대 재고 대비 현재 보유 비율로 설정한다.
			HighestRatio = Ratio;
			// 재고 비율이 가장 높은 과다 품목을 &Slot으로 설정한다.
			HighestRatioSlot = &Slot;
		// 최대 재고 대비 비율로 부족·과다 품목과 의뢰 수량을 결정하는 처리 범위를 마친다.
		}
	// 최대 재고 대비 비율로 부족·과다 품목과 의뢰 수량을 결정하는 처리 범위를 마친다.
	}

	// 부족한 품목이 있으면 우선 납품 의뢰를 구성한다.
	if (LowestRatioSlot)
	// 최대 재고 대비 비율로 부족·과다 품목과 의뢰 수량을 결정하는 처리 범위를 시작한다.
	{
		// 품목 최대 재고 수량을 LookupMaxStock(LowestRatioSlot->ItemID)으로 설정한다.
		const int32 MaxStock = LookupMaxStock(LowestRatioSlot->ItemID);

		// 선택한 목표 품목 출력값을 재고 비율이 가장 낮은 부족 품목의 품목 식별자로 설정한다.
		OutItemID = LowestRatioSlot->ItemID;
		// 선택한 의뢰 종류 출력값을 EQuestType::Fetch으로 설정한다.
		OutType = EQuestType::Fetch;
		// 목표: MaxStock의 절반(50%)까지 채우는 데 필요한 양
		// 선택한 목표 수량 출력값을 FMath::Max(1, (MaxStock / 2) - LowestRatioSlot->Quantity)으로 설정한다.
		OutAmount = FMath::Max(1, (MaxStock / 2) - LowestRatioSlot->Quantity);
		// 참을 호출자에게 반환한다.
		return true;
	// 최대 재고 대비 비율로 부족·과다 품목과 의뢰 수량을 결정하는 처리 범위를 마친다.
	}

	// 부족한 품목이 없고 과다한 품목이 있으면 판매 의뢰를 구성한다.
	if (HighestRatioSlot)
	// 최대 재고 대비 비율로 부족·과다 품목과 의뢰 수량을 결정하는 처리 범위를 시작한다.
	{
		// 선택한 목표 품목 출력값을 재고 비율이 가장 높은 과다 품목의 품목 식별자로 설정한다.
		OutItemID = HighestRatioSlot->ItemID;
		// 선택한 의뢰 종류 출력값을 EQuestType::Sell으로 설정한다.
		OutType = EQuestType::Sell;
		// 목표: 현재 보유량의 절반을 처분 요청
		// 선택한 목표 수량 출력값을 FMath::Max(1, HighestRatioSlot->Quantity / 2)으로 설정한다.
		OutAmount = FMath::Max(1, HighestRatioSlot->Quantity / 2);
		// 참을 호출자에게 반환한다.
		return true;
	// 최대 재고 대비 비율로 부족·과다 품목과 의뢰 수량을 결정하는 처리 범위를 마친다.
	}

	// 재고가 다 적당한 수준이면 지금은 퀘스트 발생 안 시킴
	// 거짓을 호출자에게 반환한다.
	return false;
// 최대 재고 대비 비율로 부족·과다 품목과 의뢰 수량을 결정하는 처리 범위를 마친다.
}

// ===================================================================
// JSON / GBNF 빌드
// ===================================================================
// 품목 단가·수량·난이도로 거래 골드 금액을 계산하는 함수의 구현을 정의한다.
TArray<FItemSlot> ULlamaClientSubsystem::CalculateReward(FName TargetItemID, int32 TargetAmount, float DifficultyMultiplier) const
// 품목 단가·수량·난이도로 거래 골드 금액을 계산하는 처리 범위를 시작한다.
{
	// 프로젝트 게임 인스턴스에 필요한 객체나 조회 결과를 확보한다.
	const UStarizonGameInstance* GI = Cast<UStarizonGameInstance>(GetGameInstance());
	// 데이터 없으면 기본 10
	// 품목 기본 단가를 GI ? GI->GetItemBasePrice(TargetItemID) : 10으로 설정한다.
	const int32 UnitPrice = GI ? GI->GetItemBasePrice(TargetItemID) : 10;

	// 계산한 거래 골드 금액을 FMath::RoundToInt(TargetAmount * UnitPrice * DifficultyMultiplier)으로 설정한다.
	const int32 GoldAmount = FMath::RoundToInt(TargetAmount * UnitPrice * DifficultyMultiplier);

	// 계산한 골드 보상 슬롯 목록을 보관할 변수를 선언한다.
	TArray<FItemSlot> Reward;
	// 계산한 골드 보상 슬롯 목록: 목록이나 집합에 항목을 추가한다.
	Reward.Add(FItemSlot{ TEXT("gold"), GoldAmount, false });
	// 계산한 골드 보상 슬롯 목록을 호출자에게 반환한다.
	return Reward;
// 품목 단가·수량·난이도로 거래 골드 금액을 계산하는 처리 범위를 마친다.
}

// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 함수의 구현을 정의한다.
void ULlamaClientSubsystem::OnHttpResponseReceived(FHttpRequestPtr Request,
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
	TFunction<void(bool, const FQuestData&)> OnComplete)
// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 처리 범위를 시작한다.
{
	// 재시도 또는 대체 의뢰 처리 람다를 익명 함수로 정의하고 필요한 주변 값을 캡처한다.
	auto HandleFailure = [this, MerchantID, PersonalityTag, DecidedItemID, DecidedType, DecidedAmount, AttemptNumber, OnComplete](const TCHAR* Reason)
		// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 처리 범위를 시작한다.
		{
			// 재시도 횟수가 남아 있으면 확정된 의뢰 조건을 유지해 다시 요청한다.
			if (AttemptNumber < MaxRetryAttempts)
			// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 처리 범위를 시작한다.
			{
				// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
				UE_LOG(LogTemp, Warning, TEXT("OnHttpResponseReceived: %s - 재시도 (%d/%d)"), Reason, AttemptNumber + 1, MaxRetryAttempts);
				// 확정된 의뢰 조건으로 HTTP 요청을 구성해 전송하는 처리를 호출한다.
				SendQuestRequest(MerchantID, PersonalityTag, DecidedItemID, DecidedType, DecidedAmount, AttemptNumber + 1, OnComplete);
			// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 처리 범위를 마친다.
			}
			// 앞선 조건이 성립하지 않은 경우에 수행할 처리를 선택한다.
			else
			// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 처리 범위를 시작한다.
			{
				// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
				UE_LOG(LogTemp, Error, TEXT("OnHttpResponseReceived: %s - 재시도 소진, 템플릿 폴백 사용"), Reason);
				// LLM 실패 시 확정 조건을 유지하는 기본 대사 의뢰를 구성하는 처리를 호출한다.
				OnComplete(true, BuildFallbackQuest(MerchantID, DecidedItemID, DecidedType, DecidedAmount));
			// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 처리 범위를 마친다.
			}
		// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 처리 범위를 마친다.
		};

	// HTTP 통신이 실패했거나 응답 객체가 없으면 재시도 또는 대체 의뢰 처리를 수행한다.
	if (!bWasSuccessful || !Response.IsValid())
	// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 처리 범위를 시작한다.
	{
		// 응답 실패 사유를 전달해 재시도 또는 대체 의뢰 처리를 실행한다.
		HandleFailure(TEXT("HTTP 요청 실패(서버 미구동 여부 확인)"));
		// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 작업을 이 지점에서 종료한다.
		return;
	// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 처리 범위를 마친다.
	}

	// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
	UE_LOG(LogTemp, Warning, TEXT("[디버그] 서버 원본 응답: %s"), *Response->GetContentAsString());

	// 서버 HTTP 응답의 최상위 JSON을 보관할 변수를 선언한다.
	TSharedPtr<FJsonObject> OuterJson;
	// HTTP 응답 JSON 파서를 TJsonReaderFactory<>::Create(Response->GetContentAsString())으로 설정한다.
	TSharedRef<TJsonReader<>> OuterReader = TJsonReaderFactory<>::Create(Response->GetContentAsString());
	// HTTP 응답을 유효한 JSON 객체로 읽지 못하면 응답 실패를 처리한다.
	if (!FJsonSerializer::Deserialize(OuterReader, OuterJson) || !OuterJson.IsValid())
	// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 처리 범위를 시작한다.
	{
		// 응답 실패 사유를 전달해 재시도 또는 대체 의뢰 처리를 실행한다.
		HandleFailure(TEXT("응답 파싱 실패"));
		// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 작업을 이 지점에서 종료한다.
		return;
	// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 처리 범위를 마친다.
	}

	// 모델 응답 후보 배열을 유효한 객체 없음으로 설정한다.
	const TArray<TSharedPtr<FJsonValue>>* ChoicesArray = nullptr;
	// 응답에 choices 배열이 없거나 배열이 비어 있으면 모델 응답 실패를 처리한다.
	if (!OuterJson->TryGetArrayField(TEXT("choices"), ChoicesArray) || !ChoicesArray || ChoicesArray->Num() == 0)
	// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 처리 범위를 시작한다.
	{
		// 응답 실패 사유를 전달해 재시도 또는 대체 의뢰 처리를 실행한다.
		HandleFailure(TEXT("choices 필드 없음"));
		// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 작업을 이 지점에서 종료한다.
		return;
	// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 처리 범위를 마친다.
	}

	// 첫 번째 모델 응답 후보 JSON을 (*ChoicesArray)[0]->AsObject()으로 설정한다.
	const TSharedPtr<FJsonObject> ChoiceObj = (*ChoicesArray)[0]->AsObject();
	// 첫 응답 후보가 유효한 JSON 객체가 아니면 응답 실패를 처리한다.
	if (!ChoiceObj.IsValid())
	// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 처리 범위를 시작한다.
	{
		// 응답 실패 사유를 전달해 재시도 또는 대체 의뢰 처리를 실행한다.
		HandleFailure(TEXT("choices[0]이 객체가 아님"));
		// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 작업을 이 지점에서 종료한다.
		return;
	// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 처리 범위를 마친다.
	}

	// 모델 대사 메시지 JSON을 유효한 객체 없음으로 설정한다.
	const TSharedPtr<FJsonObject>* MessageObj = nullptr;
	// 모델이 생성한 의뢰 JSON 문자열을 보관할 변수를 선언한다.
	FString ModelOutput;
	// 첫 응답 후보에서 message 객체를 읽지 못한 경우를 실패 조건으로 검사한다.
	if (!ChoiceObj->TryGetObjectField(TEXT("message"), MessageObj) ||
		// message 객체 포인터가 비어 있는 경우도 응답 실패 조건에 포함한다.
		!MessageObj ||
		// message의 content를 문자열로 읽지 못하면 응답을 실패로 처리한다.
		!(*MessageObj)->TryGetStringField(TEXT("content"), ModelOutput))
	// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 처리 범위를 시작한다.
	{
		// 응답 실패 사유를 전달해 재시도 또는 대체 의뢰 처리를 실행한다.
		HandleFailure(TEXT("message.content 필드 없음"));
		// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 작업을 이 지점에서 종료한다.
		return;
	// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 처리 범위를 마친다.
	}

	// 추출하거나 구성한 의뢰 대사를 보관할 변수를 선언한다.
	FString QuestText;
	// 모델이 만든 JSON에서 의뢰 대사를 추출하지 못하면 응답 실패를 처리한다.
	if (!ParseQuestResponse(ModelOutput, QuestText))
	// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 처리 범위를 시작한다.
	{
		// 응답 실패 사유를 전달해 재시도 또는 대체 의뢰 처리를 실행한다.
		HandleFailure(TEXT("quest_text 파싱 실패"));
		// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 작업을 이 지점에서 종료한다.
		return;
	// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 처리 범위를 마친다.
	}

	// 처리할 의뢰 데이터를 보관할 변수를 선언한다.
	FQuestData Quest;
	// 처리할 의뢰 데이터의 의뢰 고유 식별자를 FName(*FString::Printf(TEXT("%s_%d"), *MerchantID.ToString(), FMath::RandRange(0, 999999)))으로 설정한다.
	Quest.QuestID = FName(*FString::Printf(TEXT("%s_%d"), *MerchantID.ToString(), FMath::RandRange(0, 999999)));
	// 처리할 의뢰 데이터의 추출하거나 구성한 의뢰 대사를 추출하거나 구성한 의뢰 대사로 설정한다.
	Quest.QuestText = QuestText;
	// 처리할 의뢰 데이터의 의뢰 거래 종류를 게임 로직이 확정한 의뢰 종류로 설정한다.
	Quest.QuestType = DecidedType;
	// 처리할 의뢰 데이터의 보상 계산 대상 품목을 게임 로직이 확정한 목표 품목으로 설정한다.
	Quest.TargetItemID = DecidedItemID;
	// 처리할 의뢰 데이터의 거래할 목표 수량을 게임 로직이 확정한 목표 수량으로 설정한다.
	Quest.TargetAmount = DecidedAmount;
	// 처리할 의뢰 데이터의 의뢰 진행 상태를 EQuestState::Proposed으로 설정한다.
	Quest.QuestState = EQuestState::Proposed;
	// 처리할 의뢰 데이터의 의뢰를 제안한 상인 식별자를 상인 식별자로 설정한다.
	Quest.GiverMerchantID = MerchantID;
	// 처리할 의뢰 데이터의 의뢰 제한 시간을 0.f으로 설정한다.
	Quest.TimeLimit = 0.f;
	// 보상은 LLM이 아니라 게임 로직이 계산 (기획서 5.6). 수락 전에 확정해서 제안 UI가 보상을 표시할 수 있게 함.
	// [TODO] DecidedType(Sell/Fetch)이나 난이도에 따라 DifficultyMultiplier를 다르게 줄 수 있음 — 지금은 1.0 고정.
	// 처리할 의뢰 데이터의 의뢰 거래 금액 슬롯 목록을 CalculateReward(DecidedItemID, DecidedAmount)으로 설정한다.
	Quest.RewardItems = CalculateReward(DecidedItemID, DecidedAmount);

	// 요청자 콜백에 생성 성공 여부와 최종 의뢰를 전달한다.
	OnComplete(true, Quest);
// HTTP·JSON 응답을 검사하고 재시도 또는 대체 의뢰를 처리하는 처리 범위를 마친다.
}

// 확정된 의뢰 조건으로 HTTP 요청을 구성해 전송하는 함수의 구현을 정의한다.
void ULlamaClientSubsystem::SendQuestRequest(FName MerchantID, const FString& PersonalityTag, FName DecidedItemID, EQuestType DecidedType, int32 DecidedAmount, int32 AttemptNumber, TFunction<void(bool, const FQuestData&)> OnComplete)
// 확정된 의뢰 조건으로 HTTP 요청을 구성해 전송하는 처리 범위를 시작한다.
{
	// LLM 요청 JSON 본문을 BuildRequestPayload(MerchantID, PersonalityTag, DecidedItemID, DecidedType, DecidedAmount)으로 설정한다.
	const FString Payload = BuildRequestPayload(MerchantID, PersonalityTag, DecidedItemID, DecidedType, DecidedAmount);

	// 전송할 HTTP 요청 객체를 FHttpModule::Get().CreateRequest()으로 설정한다.
	TSharedRef<IHttpRequest> HttpRequest = FHttpModule::Get().CreateRequest();
	// 전송할 HTTP 요청 객체: LLM 서버 요청 주소를 지정한다.
	HttpRequest->SetURL(ApiUrl);
	// 전송할 HTTP 요청 객체: HTTP 요청 메서드를 지정한다.
	HttpRequest->SetVerb(TEXT("POST"));
	// 전송할 HTTP 요청 객체: HTTP 헤더를 지정한다.
	HttpRequest->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	// 전송할 HTTP 요청 객체: 직렬화된 JSON을 HTTP 본문으로 지정한다.
	HttpRequest->SetContentAsString(Payload);

	// HTTP 완료 델리게이트를 이 서브시스템의 응답 처리 함수에 연결한다.
	HttpRequest->OnProcessRequestComplete().BindUObject(
		// 응답 콜백에 상인·확정 의뢰 조건·시도 횟수·완료 콜백을 함께 전달한다.
		this, &ULlamaClientSubsystem::OnHttpResponseReceived, MerchantID, PersonalityTag, DecidedItemID, DecidedType, DecidedAmount, AttemptNumber, OnComplete);

	// 전송할 HTTP 요청 객체: 준비한 비동기 HTTP 요청을 시작한다.
	HttpRequest->ProcessRequest();
// 확정된 의뢰 조건으로 HTTP 요청을 구성해 전송하는 처리 범위를 마친다.
}

// LLM 실패 시 확정 조건을 유지하는 기본 대사 의뢰를 구성하는 함수의 구현을 정의한다.
FQuestData ULlamaClientSubsystem::BuildFallbackQuest(FName MerchantID, FName DecidedItemID, EQuestType DecidedType, int32 DecidedAmount) const
// LLM 실패 시 확정 조건을 유지하는 기본 대사 의뢰를 구성하는 처리 범위를 시작한다.
{
	// 부족 품목 납품 의뢰 여부를 (DecidedType == EQuestType::Fetch)으로 설정한다.
	const bool bIsFetch = (DecidedType == EQuestType::Fetch);

	// 프로젝트 게임 인스턴스에 필요한 객체나 조회 결과를 확보한다.
	const UStarizonGameInstance* GI = Cast<UStarizonGameInstance>(GetGameInstance());
	// 프롬프트에 쓸 품목 표시명을 GI ? GI->GetItemDisplayName(DecidedItemID) : DecidedItemID.ToString()으로 설정한다.
	const FString ItemName = GI ? GI->GetItemDisplayName(DecidedItemID) : DecidedItemID.ToString();

	// 추출하거나 구성한 의뢰 대사를 결정할 분기 기준으로 부족 품목 납품 의뢰 여부를 사용한다.
	const FString QuestText = bIsFetch
		// 조건 결과에 따라 사용할 FString::Printf(TEXT("요즘 %s이(가) 부족해서 말이야, 좀 구해다 줄 수 있겠나?"), *ItemName) 값을 지정한다.
		? FString::Printf(TEXT("요즘 %s이(가) 부족해서 말이야, 좀 구해다 줄 수 있겠나?"), *ItemName)
		// 조건 결과에 따라 사용할 FString::Printf(TEXT("%s이(가) 너무 많이 쌓였는데, 좀 사가지 않겠나?"), *ItemName) 값을 지정한다.
		: FString::Printf(TEXT("%s이(가) 너무 많이 쌓였는데, 좀 사가지 않겠나?"), *ItemName);

	// 처리할 의뢰 데이터를 보관할 변수를 선언한다.
	FQuestData Quest;
	// 처리할 의뢰 데이터의 의뢰 고유 식별자를 FName(*FString::Printf(TEXT("%s_%d"), *MerchantID.ToString(), FMath::RandRange(0, 999999)))으로 설정한다.
	Quest.QuestID = FName(*FString::Printf(TEXT("%s_%d"), *MerchantID.ToString(), FMath::RandRange(0, 999999)));
	// 처리할 의뢰 데이터의 추출하거나 구성한 의뢰 대사를 추출하거나 구성한 의뢰 대사로 설정한다.
	Quest.QuestText = QuestText;
	// 처리할 의뢰 데이터의 의뢰 거래 종류를 게임 로직이 확정한 의뢰 종류로 설정한다.
	Quest.QuestType = DecidedType;
	// 처리할 의뢰 데이터의 보상 계산 대상 품목을 게임 로직이 확정한 목표 품목으로 설정한다.
	Quest.TargetItemID = DecidedItemID;
	// 처리할 의뢰 데이터의 거래할 목표 수량을 게임 로직이 확정한 목표 수량으로 설정한다.
	Quest.TargetAmount = DecidedAmount;
	// 처리할 의뢰 데이터의 의뢰 진행 상태를 EQuestState::Proposed으로 설정한다.
	Quest.QuestState = EQuestState::Proposed;
	// 처리할 의뢰 데이터의 의뢰를 제안한 상인 식별자를 상인 식별자로 설정한다.
	Quest.GiverMerchantID = MerchantID;
	// 처리할 의뢰 데이터의 의뢰 제한 시간을 0.f으로 설정한다.
	Quest.TimeLimit = 0.f;
	// 처리할 의뢰 데이터의 의뢰 거래 금액 슬롯 목록을 CalculateReward(DecidedItemID, DecidedAmount)으로 설정한다.
	Quest.RewardItems = CalculateReward(DecidedItemID, DecidedAmount);

	// 처리할 의뢰 데이터를 호출자에게 반환한다.
	return Quest;
// LLM 실패 시 확정 조건을 유지하는 기본 대사 의뢰를 구성하는 처리 범위를 마친다.
}

// 상인 성격·고정 조건·문법을 JSON 요청 본문으로 직렬화하는 함수의 구현을 정의한다.
FString ULlamaClientSubsystem::BuildRequestPayload(FName MerchantID, const FString& PersonalityTag, FName DecidedItemID, EQuestType DecidedType, int32 DecidedAmount) const
// 상인 성격·고정 조건·문법을 JSON 요청 본문으로 직렬화하는 처리 범위를 시작한다.
{
	// 부족 품목 납품 의뢰 여부를 (DecidedType == EQuestType::Fetch)으로 설정한다.
	const bool bIsFetch = (DecidedType == EQuestType::Fetch);

	// 프로젝트 게임 인스턴스에 필요한 객체나 조회 결과를 확보한다.
	const UStarizonGameInstance* GI = Cast<UStarizonGameInstance>(GetGameInstance());
	// 프롬프트에 쓸 품목 표시명을 GI ? GI->GetItemDisplayName(DecidedItemID) : DecidedItemID.ToString()으로 설정한다.
	const FString ItemName = GI ? GI->GetItemDisplayName(DecidedItemID) : DecidedItemID.ToString();

	// 상인 역할과 성격 시스템 지시에 형식 문자열과 인자로 만든 내용을 설정한다.
	const FString SystemMessage = FString::Printf(
		// 모델이 연기할 항구 상인의 이름과 성격을 시스템 지시문에 넣는다.
		TEXT("당신은 항구 상인 '%s'입니다. 성격: %s.\n")
		// 설명문 대신 손님에게 직접 말하는 상인의 대사를 생성하도록 역할을 지정한다.
		TEXT("당신은 지금 손님에게 실제로 말을 거는 상인입니다. 설명문이 아니라 진짜 대사만 말합니다."),
		// 상인 식별자와 성격을 시스템 프롬프트의 자리표시에 넣는다.
		*MerchantID.ToString(), *PersonalityTag);

	// [변경] 규칙 판단은 이미 끝남 — 프롬프트는 "이미 정해진 상황"만 알려주고 대사만 요청
	// (3주차 검증에서 프롬프트가 너무 짧으면 모델이 맥락을 못 잡고 엉뚱한 텍스트를 냄 — 확인됨)
	// 한국어 대사 생성 사용자 지시에 형식 문자열과 인자로 만든 내용을 설정한다.
	const FString UserMessage = FString::Printf(
		// 게임 로직이 정한 품목과 재고 상황을 사용자 지시문의 첫 문장에 넣는다.
		TEXT("당신의 가게에서 '%s' 아이템이 %s.\n")
		// 상황 설명과 대사 작성 지시 사이에 빈 줄을 넣어 구분한다.
		TEXT("\n")
		// 이후 문장들이 대사 작성 지시임을 나타내는 제목을 넣는다.
		TEXT("[지시]\n")
		// 현재 거래 상황을 손님에게 자연스럽게 전하는 대사 한 마디를 요청한다.
		TEXT("손님에게 이 상황을 자연스럽게 전하는 대사를 한 마디만 지으십시오.\n")
		// 품목 이름은 허용하되 수량이나 목록 형태의 설명은 대사에서 제외하도록 지시한다.
		TEXT("- 아이템 이름은 대사에 넣어도 되지만, 수량 숫자나 목록 같은 설명은 넣지 마십시오.\n")
		// 상인이 실제로 말하는 듯한 자연스러운 한국어 구어체를 사용하도록 지시한다.
		TEXT("- 반드시 한국어 구어체로, 실제 상인이 입으로 말하듯 자연스럽게 쓰십시오.\n")
		// 공통 예시 하나는 모든 상인의 첫마디를 같게 만들고, 예시가 없으면 문장 품질이 떨어지므로 상인별 성격 항목의 말투 예시를 따르게 한다.
		TEXT("- 성격 항목의 '말투 예시'와 같은 호칭, 어휘, 어미로 말하되, 예시 문장을 그대로 쓰지 말고 지금 상황에 맞게 새로 지으십시오.\n")
		// 대사가 길게 늘어지며 무의미한 단어가 이어지지 않도록 길이를 제한한다.
		TEXT("- 한두 문장으로 짧게 끝내십시오.\n")
		// GBNF 없이 평문으로 받으므로 대사 외의 따옴표·이름표·설명이 붙지 않도록 지시한다.
		TEXT("- 대사 문장만 출력하십시오. 따옴표, 이름표, 설명, 줄바꿈 없이 대사만 씁니다.\n")
		// 영어나 다른 언어를 대사에 섞지 않도록 지시한다.
		TEXT("- 영어나 다른 언어는 절대 섞지 마십시오.\n"),
		// 실제 품목 표시명을 사용자 프롬프트에 넣는다.
		*ItemName,
		// 납품 의뢰라면 품목이 부족해 조달을 바라는 상황을 프롬프트에 넣는다.
		bIsFetch ? TEXT("부족해서 손님이 구해다 주기를 바라는 상황")
		         // 판매 의뢰라면 재고가 많아 손님에게 팔려는 상황을 프롬프트에 넣는다.
		         : TEXT("너무 많이 쌓여서 손님에게 싸게 팔아넘기고 싶은 상황"));

	// 역할별 LLM 메시지 배열을 보관할 변수를 선언한다.
	TArray<TSharedPtr<FJsonValue>> Messages;
	// 시스템 역할 메시지 JSON을 담을 공유 객체를 생성한다.
	TSharedRef<FJsonObject> SystemObj = MakeShared<FJsonObject>();
	// 시스템 역할 메시지 JSON: JSON 문자열 필드를 채운다.
	SystemObj->SetStringField(TEXT("role"), TEXT("system"));
	// 시스템 역할 메시지 JSON: JSON 문자열 필드를 채운다.
	SystemObj->SetStringField(TEXT("content"), SystemMessage);
	// 역할별 LLM 메시지 배열: 목록이나 집합에 항목을 추가한다.
	Messages.Add(MakeShared<FJsonValueObject>(SystemObj));

	// 사용자 역할 메시지 JSON을 담을 공유 객체를 생성한다.
	TSharedRef<FJsonObject> UserObj = MakeShared<FJsonObject>();
	// 사용자 역할 메시지 JSON: JSON 문자열 필드를 채운다.
	UserObj->SetStringField(TEXT("role"), TEXT("user"));
	// 사용자 역할 메시지 JSON: JSON 문자열 필드를 채운다.
	UserObj->SetStringField(TEXT("content"), UserMessage);
	// 역할별 LLM 메시지 배열: 목록이나 집합에 항목을 추가한다.
	Messages.Add(MakeShared<FJsonValueObject>(UserObj));

	// 요청 본문의 최상위 JSON을 담을 공유 객체를 생성한다.
	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	// 요청 본문의 최상위 JSON: JSON 배열 필드를 채운다.
	Root->SetArrayField(TEXT("messages"), Messages);
	// [2026-11-24 변경] GBNF(BuildQuestGrammar)를 요청에 넣지 않는다. 문법 제약이 대사 표현을 굳게 만드는 것을 비교 실험으로 확인했다.
	// 의뢰 종류·품목·수량은 여전히 코드가 결정하며, 대사 형식은 ParseQuestResponse의 후처리 검사로 확인한다.
	// 요청 본문의 최상위 JSON: JSON 숫자 필드를 채운다.
	Root->SetNumberField(TEXT("temperature"), 0.7);
	// 요청 본문의 최상위 JSON: JSON 숫자 필드를 채운다.
	Root->SetNumberField(TEXT("n_predict"), 200);
	// 요청 본문의 최상위 JSON: JSON 숫자 필드를 채운다.
	Root->SetNumberField(TEXT("repeat_penalty"), 1.3);

	// 직렬화한 JSON 문자열을 보관할 변수를 선언한다.
	FString Output;
	// JSON 문자열 작성기를 TJsonWriterFactory<>::Create(&Output)으로 설정한다.
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Output);
	// 최상위 요청 JSON을 작성기를 통해 본문 문자열로 직렬화한다.
	FJsonSerializer::Serialize(Root, Writer);
	// 직렬화한 JSON 문자열을 호출자에게 반환한다.
	return Output;
// 상인 성격·고정 조건·문법을 JSON 요청 본문으로 직렬화하는 처리 범위를 마친다.
}

// 의뢰 조건을 고정하고 한국어 대사만 생성하도록 문법을 구성하는 함수의 구현을 정의한다.
FString ULlamaClientSubsystem::BuildQuestGrammar(FName DecidedItemID, EQuestType DecidedType, int32 DecidedAmount) const
// 의뢰 조건을 고정하고 한국어 대사만 생성하도록 문법을 구성하는 처리 범위를 시작한다.
{
	// 문법에 고정할 의뢰 종류 문자열을 (DecidedType == EQuestType::Sell) ? TEXT("sell") : TEXT("fetch")으로 설정한다.
	const FString TypeStr = (DecidedType == EQuestType::Sell) ? TEXT("sell") : TEXT("fetch");

	// [변경] quest_type/target_item_id/target_amount는 이미 코드가 결정했으므로
	// GBNF에 "고정 리터럴"로 박아넣음 — LLM은 quest_text 외엔 아무것도 생성하지 않음
	// FString::Printf(을 호출자에게 반환한다.
	return FString::Printf(
		// 생성 JSON의 고정 필드 또는 허용 문자열 규칙을 이루는 문법 조각을 이어 붙인다.
		TEXT("root ::= \"{\" ws \"\\\"quest_type\\\":\\\"%s\\\",\" ws ")
		// 생성 JSON의 고정 필드 또는 허용 문자열 규칙을 이루는 문법 조각을 이어 붙인다.
		TEXT("\"\\\"quest_text\\\":\" ws string \",\" ws ")
		// 생성 JSON의 고정 필드 또는 허용 문자열 규칙을 이루는 문법 조각을 이어 붙인다.
		TEXT("\"\\\"target_item_id\\\":\\\"%s\\\",\" ws ")
		// 생성 JSON의 고정 필드 또는 허용 문자열 규칙을 이루는 문법 조각을 이어 붙인다.
		TEXT("\"\\\"target_amount\\\":%d\" ws \"}\" ws\n")
		// 한글 음절(가-힣) + 자모(ㄱ-ㅎ, ㅏ-ㅣ) + 문장부호/공백만 허용. 영문/숫자 제외 — 모델이 라틴 쓰레기를 뱉는 걸 문법으로 차단.
		// 생성 JSON의 고정 필드 또는 허용 문자열 규칙을 이루는 문법 조각을 이어 붙인다.
		TEXT("string ::= \"\\\"\" [가-힣ㄱ-ㅎㅏ-ㅣ,.!?~· ]{10,120} \"\\\"\"\n")
		// 생성 JSON의 고정 필드 또는 허용 문자열 규칙을 이루는 문법 조각을 이어 붙인다.
		TEXT("ws ::= [ \\t\\n]{0,3}\n"),
		// 게임이 결정한 의뢰 종류·품목·수량을 GBNF의 고정 필드에 넣는다.
		*TypeStr, *DecidedItemID.ToString(), DecidedAmount);
// 의뢰 조건을 고정하고 한국어 대사만 생성하도록 문법을 구성하는 처리 범위를 마친다.
}

// 모델 JSON 응답에서 대사 문자열을 추출하는 함수의 구현을 정의한다.
bool ULlamaClientSubsystem::ParseQuestResponse(const FString& RawJson, FString& OutQuestText) const
// 모델 JSON 응답에서 대사 문자열을 추출하는 처리 범위를 시작한다.
{
	// [2026-11-24 변경] GBNF 없이 평문 대사를 받으므로, 문법이 막던 형식 문제를 이 후처리 검사로 대신 걸러 낸다.
	// 검사에 통과하지 못하면 거짓을 반환하여 기존 재시도·템플릿 대체 경로로 넘긴다.
	FString Text = RawJson;

	// 이전 형식처럼 JSON으로 온 응답이면 quest_text만 꺼내 쓴다.
	TSharedPtr<FJsonObject> JsonObject;
	// JSON 문자열 파서를 만든다.
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(RawJson);
	// JSON 객체이고 quest_text가 있으면 그 문자열을 대사 후보로 삼는다.
	FString JsonText;
	if (RawJson.TrimStart().StartsWith(TEXT("{")) && FJsonSerializer::Deserialize(Reader, JsonObject) && JsonObject.IsValid()
		&& JsonObject->TryGetStringField(TEXT("quest_text"), JsonText))
	{
		// JSON에서 꺼낸 대사로 후보를 바꾼다.
		Text = JsonText;
	}

	// 앞뒤 공백을 없애고 비어 있지 않은 첫 줄만 대사로 쓴다.
	TArray<FString> Lines;
	// 줄 단위로 나누며 빈 줄은 버린다.
	Text.TrimStartAndEnd().ParseIntoArrayLines(Lines, true);
	// 첫 줄이 있으면 그 줄을, 없으면 빈 문자열을 후보로 둔다.
	Text = Lines.Num() > 0 ? Lines[0].TrimStartAndEnd() : FString();

	// "이름: 대사"처럼 앞에 붙은 짧은 이름표를 떼어 낸다.
	int32 ColonIndex = INDEX_NONE;
	// 앞쪽 12글자 안에 콜론이 있으면 이름표로 본다.
	if (Text.FindChar(TEXT(':'), ColonIndex) && ColonIndex > 0 && ColonIndex <= 12)
	{
		// 콜론 뒤만 대사로 남긴다.
		Text = Text.Mid(ColonIndex + 1).TrimStartAndEnd();
	}

	// 대사를 감싼 따옴표·괄호를 양끝에서 반복해 떼어 낸다.
	const FString QuoteChars = TEXT("\"'“”‘’「」『』");
	// 양끝 문자가 따옴표류인 동안 계속 잘라 낸다.
	while (Text.Len() >= 2)
	{
		// 앞 문자가 따옴표류인지 확인한다.
		int32 Dummy = INDEX_NONE;
		const bool bQuoteStart = QuoteChars.FindChar(Text[0], Dummy);
		// 뒤 문자가 따옴표류인지 확인한다.
		const bool bQuoteEnd = QuoteChars.FindChar(Text[Text.Len() - 1], Dummy);
		// 양끝 모두 아니면 정리를 마친다.
		if (!bQuoteStart && !bQuoteEnd) break;
		// 따옴표인 쪽만 한 글자씩 잘라 낸다.
		Text = Text.Mid(bQuoteStart ? 1 : 0, Text.Len() - (bQuoteStart ? 1 : 0) - (bQuoteEnd ? 1 : 0)).TrimStartAndEnd();
	}

	// 한글 음절 수와 허용하지 않는 문자를 센다.
	int32 HangulCount = 0;
	// 처음 발견한 금지 문자를 기록할 변수를 둔다.
	TCHAR BadChar = 0;
	// 대사의 모든 문자를 검사한다.
	for (const TCHAR C : Text)
	{
		// 한글 음절이면 개수를 센다.
		if (C >= 0xAC00 && C <= 0xD7A3) { ++HangulCount; continue; }
		// 영문·숫자(수량 숫자 금지 포함), 한자, 일본 가나, JSON·태그 기호는 GBNF가 막던 문자이므로 거부한다.
		const bool bBad = (C >= TEXT('A') && C <= TEXT('Z')) || (C >= TEXT('a') && C <= TEXT('z')) || (C >= TEXT('0') && C <= TEXT('9'))
			|| (C >= 0x4E00 && C <= 0x9FFF) || (C >= 0x3040 && C <= 0x30FF)
			|| C == TEXT('{') || C == TEXT('}') || C == TEXT('<') || C == TEXT('>') || C == TEXT('[') || C == TEXT(']');
		// 처음 걸린 금지 문자를 기록하고 검사를 멈춘다.
		if (bBad) { BadChar = C; break; }
	}

	// 금지 문자가 있으면 실패로 처리한다.
	if (BadChar != 0)
	{
		// 거부 이유와 원문을 남긴다.
		UE_LOG(LogTemp, Warning, TEXT("ParseQuestResponse: 허용하지 않는 문자 '%c' 포함. Raw=%s"), BadChar, *RawJson);
		// 거짓을 반환해 재시도로 넘긴다.
		return false;
	}

	// 너무 짧거나 길거나 한글이 거의 없으면 실패로 처리한다(이전 GBNF 길이 10~120자와 비슷한 범위).
	if (Text.Len() < 8 || Text.Len() > 160 || HangulCount < 5)
	{
		// 거부 이유와 원문을 남긴다.
		UE_LOG(LogTemp, Warning, TEXT("ParseQuestResponse: 대사 길이·한글 비율 검사 실패 (Len=%d, Hangul=%d). Raw=%s"), Text.Len(), HangulCount, *RawJson);
		// 거짓을 반환해 재시도로 넘긴다.
		return false;
	}

	// 검사를 통과한 대사를 결과로 넘긴다.
	OutQuestText = Text;
	// 참을 호출자에게 반환한다.
	return true;
// 모델 JSON 응답에서 대사 문자열을 추출하는 처리 범위를 마친다.
}
