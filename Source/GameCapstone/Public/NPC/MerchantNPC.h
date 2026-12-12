// 프로젝트 설정의 설명 페이지에서 저작권 고지를 작성한다.

// 이 헤더의 중복 포함을 막는다.
#pragma once

// CoreMinimal.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "CoreMinimal.h"
// NPC/BaseNPC.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "NPC/BaseNPC.h"
// NPC/QuestGiver.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "NPC/QuestGiver.h"
// Player/StarizonTypes.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Player/StarizonTypes.h"
// TimerManager.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "TimerManager.h"
// 언리얼 헤더 도구의 자동 생성 코드를 포함하며 헤더 포함 목록의 마지막에 둔다.
#include "MerchantNPC.generated.h"

// APortArea 자료형을 포인터·참조 선언에 사용하도록 전방 선언한다.
class APortArea;
// APlayerShipPawn 자료형을 포인터·참조 선언에 사용하도록 전방 선언한다.
class APlayerShipPawn;
// AMerchantNPC 자료형을 포인터·참조 선언에 사용하도록 전방 선언한다.
class AMerchantNPC;

// 열거형을 블루프린트에서 사용할 수 있는 선택 값으로 등록한다.
UENUM(BlueprintType)
// 방문별 상인 제안 준비·선택·완료 상태를 구분하는 열거형을 정의한다.
enum class EMerchantOfferState : uint8
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 아직 이 방문의 제안 생성이 시작되지 않은 비활성 상태다.
	Inactive,
	// LLM 제안 응답을 기다리는 상태다.
	Loading,
	// 플레이어가 수락·거절을 선택할 수 있도록 제안이 준비된 상태다.
	Ready,
	// 같은 방문에서 거절했지만 다시 선택할 수 있게 제안을 유지하는 상태다.
	Declined,
	// 현재 재고 조건으로 제공할 퀘스트가 없는 상태다.
	NoOffer,
	// 이 상인에게서 수락한 퀘스트가 있는 상태다.
	Accepted,
	// 현재 방문에서 수락 퀘스트 제출과 거래를 완료한 상태다.
	Completed,
	// 요청 준비·응답 검증·시간 제한 등의 문제로 이번 제안을 사용할 수 없는 상태다.
	Failed
// 구조체·클래스 또는 초기화 목록의 정의를 마친다.
};

// 상인 참조를 전달하며 제안 변경을 여러 구독자에게 알릴 이벤트 형식을 선언한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMerchantOfferChanged, AMerchantNPC*, Merchant);
// 상인 재고가 바뀌었음을 거래 창 등에 알릴 이벤트 형식을 선언한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMerchantStockChanged, AMerchantNPC*, Merchant);

// 항구 방문당 제안 하나를 캐시하며 수락한 퀘스트는 게임 인스턴스에 보존한다.
// 이 클래스를 언리얼 리플렉션 시스템에 등록한다.
UCLASS()
// 방문별 제안과 수락·제출 및 저장 재고를 관리하는 상인 NPC 클래스를 정의한다.
class GAMECAPSTONE_API AMerchantNPC : public ABaseNPC, public IQuestGiver
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 언리얼 리플렉션과 객체 등록에 필요한 자동 생성 코드를 삽입한다.
	GENERATED_BODY()

// 외부에서도 접근할 수 있는 멤버의 선언 영역이다.
public:
	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant")
	// 이 상인의 품목별 재고를 보관한다.
	FMerchantInventory Inventory;

	// 에디터 편집과 블루프린트 읽기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Merchant")
	// 품목별 하루 소비량을 보관한다. 매일 재입고 뒤 이만큼 재고를 줄이며, 생산량보다 크면 재고가 줄어 조달 의뢰가 다시 생긴다.
	TMap<FName, int32> DailyConsumption;

	// 날마다 생산량을 흔들고 재고 품목 하나에 수요 급증을 일으킬지 정한다. 상인 ID와 날짜로 시드를 고정해 저장·불러오기로 결과가 바뀌지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Merchant|Random Economy")
	// 랜덤 경제 사용 여부를 보관한다.
	bool bRandomDailyEconomy = true;

	// 이 날짜부터 랜덤을 적용한다. 그 전에는 BP에 맞춘 첫 의뢰 구성을 유지한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Merchant|Random Economy", meta = (ClampMin = "0"))
	// 랜덤 시작 날짜를 보관한다.
	int32 RandomEconomyStartDay = 2;

	// 생산량을 (1 ± 이 값)배 사이에서 날마다 흔든다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Merchant|Random Economy", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	// 생산량 흔들림 폭을 보관한다.
	float ProductionRandomRange = 0.5f;

	// 수요 급증 품목이 하루에 소비하는 양의 최소 비율(최대 재고 대비)이다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Merchant|Random Economy", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	// 수요 급증 최소 비율을 보관한다.
	float DemandSurgeMinRatio = 0.6f;

	// 수요 급증 품목이 하루에 소비하는 양의 최대 비율(최대 재고 대비)이다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Merchant|Random Economy", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	// 수요 급증 최대 비율을 보관한다.
	float DemandSurgeMaxRatio = 0.9f;

	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant")
	// LLM 대사 생성에 전달할 상인의 성격 태그를 보관한다.
	FString PersonalityTag;

	// 블루프린트 실행 핀으로 호출할 수 있는 함수로 등록한다.
	UFUNCTION(BlueprintCallable, Category = "Merchant")
	// 상인 재고 맵을 LLM 요청에 전달할 아이템 슬롯 배열로 복사한다.
	TArray<FItemSlot> GetInventorySnapshot() const;

	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant")
	// 상인 퀘스트와 저장 재고를 연결할 고유 식별자를 보관한다.
	FName MerchantID;

	// 배치한 PortArea의 PortID와 일치시킨다. 플레이 시작 전에 식별자를 설정해야 한다.
	// 에디터에서 편집하고 블루프린트에서는 읽을 수 있는 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Merchant|Port")
	// 배치된 소속 항구의 PortID와 대응하는 식별자를 지정한다.
	FName HomePortID = NAME_None;

	// 실행 중 임시 속성으로 등록하며 지정한 블루프린트 접근 범위로 노출한다.
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Merchant|Offer")
	// 현재 항구 방문이 진행 중인지 나타내는 임시 상태다.
	bool bIsPortVisitActive = false;

	// UI 버튼은 화면에 표시한 QuestID와 이 방문 번호를 함께 보관해야 한다.
	// 실행 중 임시 속성으로 등록하며 지정한 블루프린트 접근 범위로 노출한다.
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Merchant|Offer")
	// UI 선택과 비동기 응답을 현재 방문에 대응시킬 방문 번호다.
	int32 VisitSerial = 0;

	// 실행 중 임시 속성으로 등록하며 지정한 블루프린트 접근 범위로 노출한다.
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Merchant|Offer")
	// 현재 방문의 제안 상태를 관리하며 비활성 상태에서 시작한다.
	EMerchantOfferState OfferState = EMerchantOfferState::Inactive;

	// 수락하지 않은 제안만 보관하며 GetCurrentQuest는 수락한 퀘스트도 반환한다.
	// 실행 중 임시 속성으로 등록하며 지정한 블루프린트 접근 범위로 노출한다.
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Merchant|Offer")
	// 아직 수락하지 않은 방문별 제안을 임시 보관한다.
	FQuestData CachedOffer{};

	// 블루프린트에서 이벤트 수신 함수를 연결할 수 있도록 노출한다.
	UPROPERTY(BlueprintAssignable, Category = "Merchant|Offer")
	// 제안 상태 변화를 상인 참조와 함께 구독자에게 알린다.
	FMerchantOfferChanged OnOfferChanged;

	// UI 대기 제한 시간이다. 늦은 응답은 버리지만 HTTP 요청 자체를 취소하지는 않는다.
	// 클래스 기본값에서 편집할 수 있는 속성으로 등록한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Merchant|Offer", meta = (ClampMin = "1.0", Units = "s"))
	// 제안 UI의 최대 대기 시간을 초 단위로 지정하며 HTTP 취소와는 별개다.
	float OfferRequestTimeoutSeconds = 60.f;

	// 블루프린트 실행 핀으로 호출할 수 있는 함수로 등록한다.
	UFUNCTION(BlueprintCallable, Category = "Merchant|Offer")
	// 유효한 제안을 수락 목록에 등록하고 저장한 뒤 UI에 상태 변화를 알린다.
	bool AcceptCurrentOffer(FName ExpectedQuestID, int32 ExpectedVisitSerial);

	// 같은 방문 동안 제안을 유지하므로 대화창을 다시 열어도 수락할 수 있다.
	// 블루프린트 실행 핀으로 호출할 수 있는 함수로 등록한다.
	UFUNCTION(BlueprintCallable, Category = "Merchant|Offer")
	// 현재 제안을 거절 상태로 바꾸되 같은 방문 안에서는 다시 선택할 수 있게 보존한다.
	bool RejectCurrentOffer(FName ExpectedQuestID, int32 ExpectedVisitSerial);

	// UI가 표시한 수락 퀘스트를 제출한다. 실패하면 퀘스트를 유지해 다시 시도할 수 있다.
	// 블루프린트 실행 핀으로 호출할 수 있는 함수로 등록한다.
	UFUNCTION(BlueprintCallable, Category = "Merchant|Quest")
	// 화면에 표시한 수락 퀘스트를 검증해 거래·상인 재고·저장 상태를 함께 갱신한다.
	bool SubmitAcceptedQuest(FName ExpectedQuestID, int32 ExpectedVisitSerial,
		// 제출 결과와 실패 이유를 출력할 참조 인자로 함수 선언을 마친다.
		FQuestData& CompletedQuest, FString& FailReason);

	// 상호작용을 요청한 액터를 받아 NPC 대화 흐름을 시작한다.
	virtual void OnInteract_Implementation(AActor* InstigatorActor) override;


	// IQuestGiver 구현
	// 이미 수락한 퀘스트를 우선 반환하고 없으면 현재 방문의 준비된 제안을 반환한다.
	virtual FQuestData GetCurrentQuest_Implementation() override;
	// 재대화에서는 수락 상태를 보여 주거나 현재 방문의 제안 준비를 요청한다.
	virtual void RequestNewQuest_Implementation() override;

	 // 기존 BP의 명시적 호출을 위한 호환 함수. 재대화에서는 호출하지 않는다.
	 // 신규 제출 버튼은 화면 ID/방문 번호와 결과를 사용하는 SubmitAcceptedQuest를 호출한다.
	// 블루프린트 실행 핀으로 호출할 수 있는 함수로 등록한다.
	UFUNCTION(BlueprintCallable, Category = "Merchant")
	// 기존 블루프린트의 명시적 호출을 현재 퀘스트 제출로 연결하며 시간 만료를 검사하지 않는다.
	void CheckQuestExpiry();

	// ==== 직접 매매 (의뢰와 별개) ====

	// 인스턴스·기본값에서 조정할 수 있고 블루프린트에서 읽을 수 있는 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Merchant|Trade", meta = (ClampMin = "0.1"))
	// 재고가 0일 때 구매가 배율(기준가 대비)을 보관한다.
	float BuyPriceMaxMultiplier = 1.4f;

	// 인스턴스·기본값에서 조정할 수 있고 블루프린트에서 읽을 수 있는 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Merchant|Trade", meta = (ClampMin = "0.0"))
	// 재고가 가득 찰 때까지 구매가 배율에서 빼는 값을 보관한다(1.4-0.4=1.0배).
	float BuyPriceStockDiscount = 0.4f;

	// 인스턴스·기본값에서 조정할 수 있고 블루프린트에서 읽을 수 있는 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Merchant|Trade", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	// 플레이어 판매가를 구매가에 대한 비율로 보관한다.
	float SellPriceRatio = 0.6f;

	// 인스턴스·기본값에서 조정할 수 있고 블루프린트에서 읽을 수 있는 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Merchant|Trade", meta = (ClampMin = "1.0"))
	// 플레이어 판매를 받아 주는 재고 한도를 최대 재고의 배수로 보관한다(매일 재입고는 최대 재고까지만).
	float SellCapacityMultiplier = 2.0f;

	// 블루프린트에서 구독할 수 있는 이벤트로 공개한다.
	UPROPERTY(BlueprintAssignable, Category = "Merchant|Trade")
	// 거래·재입고·의뢰 제출로 재고가 바뀌면 알린다.
	FMerchantStockChanged OnStockChanged;

	// 블루프린트 값 조회 노드로 공개한다.
	UFUNCTION(BlueprintPure, Category = "Merchant|Trade")
	// 지금 거래할 수 있는지 확인하고 불가하면 이유를 출력한다.
	bool CanTradeNow(FString& FailReason) const;

	// 블루프린트 값 조회 노드로 공개한다.
	UFUNCTION(BlueprintPure, Category = "Merchant|Trade")
	// 플레이어가 이 상인에게 1개 살 때의 가격을 반환한다(취급하지 않으면 0).
	int32 GetBuyPrice(FName ItemID) const;

	// 블루프린트 값 조회 노드로 공개한다.
	UFUNCTION(BlueprintPure, Category = "Merchant|Trade")
	// 플레이어가 이 상인에게 1개 팔 때의 가격을 반환한다(취급하지 않으면 0).
	int32 GetSellPrice(FName ItemID) const;

	// 블루프린트 값 조회 노드로 공개한다.
	UFUNCTION(BlueprintPure, Category = "Merchant|Trade")
	// 재고·처분 의뢰 예약분·보유 골드를 반영한 최대 구매 수량을 반환한다.
	int32 GetMaxBuyAmount(FName ItemID) const;

	// 블루프린트 값 조회 노드로 공개한다.
	UFUNCTION(BlueprintPure, Category = "Merchant|Trade")
	// 플레이어 보유량과 상인 최대 재고 여유를 반영한 최대 판매 수량을 반환한다.
	int32 GetMaxSellAmount(FName ItemID) const;

	// 블루프린트 실행 핀으로 호출할 수 있는 함수로 등록한다.
	UFUNCTION(BlueprintCallable, Category = "Merchant|Trade")
	// 플레이어가 상인에게서 물품을 사고 성공 여부·총액·실패 이유를 출력한다.
	bool BuyFromMerchant(FName ItemID, int32 Amount, int32& OutTotalPrice, FString& FailReason);

	// 블루프린트 실행 핀으로 호출할 수 있는 함수로 등록한다.
	UFUNCTION(BlueprintCallable, Category = "Merchant|Trade")
	// 플레이어가 상인에게 물품을 팔고 성공 여부·총액·실패 이유를 출력한다.
	bool SellToMerchant(FName ItemID, int32 Amount, int32& OutTotalPrice, FString& FailReason);

// 이 클래스와 파생 클래스에서 접근할 멤버의 선언 영역이다.
protected:
	// 플레이 시작 시 부모 초기화와 이 클래스의 시작 준비를 수행한다.
	virtual void BeginPlay() override;
	// 플레이 종료 사유를 받아 위젯·타이머·이벤트 구독 등 수명 관련 상태를 정리한다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// UWorldTimeSubsystem::OnGameDayChanged 구독 — 하루 지날 때마다 재고 리필
	// 동적 이벤트 연결에 사용할 수 있도록 함수를 언리얼 리플렉션에 등록한다.
	UFUNCTION()
	// 지난 재입고 날짜 이후에만 경과 일수의 생산량을 반영하고 새 재고를 기록한다.
	void HandleGameDayChanged(int32 NewDay);

// 이 클래스 내부에서만 접근할 멤버의 선언 영역이다.
private:
	// 상인 식별자 중복을 검사하고 저장 재고·재입고 날짜를 복원하거나 처음 등록한다.
	void InitializePersistentStock();
	// 현재 상인 재고와 마지막 재입고 날짜를 게임 인스턴스의 저장용 캐시에 기록한다.
	void RecordPersistentStock();
	// 고유한 소속 항구를 찾아 입출항 이벤트를 구독하고 기존 겹침도 방문으로 반영한다.
	void BindHomePort();
	// 소속 항구의 이벤트 구독을 해제하고 방문 중 임시 상태를 정리한다.
	void UnbindHomePort();
	// 방문·재고 상태를 확인한 뒤 방문당 한 번의 LLM 제안 생성과 대기 제한을 시작한다.
	void PrepareVisitOffer();
	// 수락 퀘스트는 보존하고 현재 방문의 제안·타이머·배 추적 정보를 정리한다.
	void EndPortVisit();
	// 요청 번호를 바꿔 늦은 응답을 무효화하고 대기 제한 타이머를 해제한다.
	void InvalidateOfferRequest();
	// 제안 상태가 달라진 경우 값을 바꾸고 종료 중이 아니라면 UI에 통지한다.
	void SetOfferState(EMerchantOfferState NewState);
	// 항구 복원 중이 아니며 소속 항구 감지 영역 안에 유효한 플레이어 배가 있는지 검사한다.
	bool HasShipInHomePort() const;
	// 화면의 퀘스트 식별자와 방문 번호가 현재 선택 가능한 제안과 일치하는지 검사한다.
	bool CanChooseOffer(FName ExpectedQuestID, int32 ExpectedVisitSerial) const;
	// 요청·방문 번호와 응답 내용을 검사해 현재 방문에 유효한 제안만 반영한다.
	void HandleOfferResponse(uint64 ExpectedRequestSerial, int32 ExpectedVisitSerial,
		// 응답 성공 여부와 퀘스트 내용을 함께 받도록 함수 선언을 마친다.
		bool bSuccess, const FQuestData& Quest);
	// 제안 생성 대기가 끝나면 방문 유효성을 재검사하고 실패 상태로 전환한다.
	void HandleOfferTimeout();

	// 동적 이벤트 연결에 사용할 수 있도록 함수를 언리얼 리플렉션에 등록한다.
	UFUNCTION()
	// 소속 항구에 들어온 배를 추적하고 새 방문이면 번호를 갱신해 제안을 준비한다.
	void HandlePortEntered(FName PortID, APlayerShipPawn* Ship);

	// 동적 이벤트 연결에 사용할 수 있도록 함수를 언리얼 리플렉션에 등록한다.
	UFUNCTION()
	// 떠난 배의 구독과 추적 정보를 제거하고 방문 배가 없으면 방문을 끝낸다.
	void HandlePortExited(FName PortID, APlayerShipPawn* Ship);

	// 동적 이벤트 연결에 사용할 수 있도록 함수를 언리얼 리플렉션에 등록한다.
	UFUNCTION()
	// 소속 항구가 제거되거나 플레이를 끝내면 항구 연결을 해제한다.
	void HandlePortEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason);

	// 동적 이벤트 연결에 사용할 수 있도록 함수를 언리얼 리플렉션에 등록한다.
	UFUNCTION()
	// 방문 중인 배의 제거를 출항 처리에 전달해 남은 방문 상태를 정리한다.
	void HandleVisitingShipEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason);

	// 연결한 소속 항구를 약한 참조로 추적한다.
	TWeakObjectPtr<APortArea> BoundPort;
	// 현재 소속 항구를 방문 중인 배들을 약한 참조 집합으로 추적한다.
	TSet<TWeakObjectPtr<APlayerShipPawn>> VisitingShips;
	// 다음 틱에 항구 연결을 수행하도록 예약한 타이머 핸들이다.
	FTimerHandle PortBindingTimer;
	// 제안 생성 대기 제한을 관리할 타이머 핸들이다.
	FTimerHandle OfferTimeoutTimer;
	// 지난 요청의 늦은 응답을 걸러낼 요청 번호다.
	uint64 RequestSerial = 0;
	// 종료 중인 상인에게 새 요청이나 UI 통지를 하지 않도록 표시한다.
	bool bMerchantEndingPlay = false;
	// 동기 이벤트나 중복 클릭에 의한 퀘스트 중첩 제출을 막는다.
	bool bQuestSubmissionInProgress = false;
	// 저장 재고 초기화가 끝나야 제안·거래를 허용하도록 표시한다.
	bool bStockInitialized = false;
	// 중복 재입고를 막기 위한 마지막 반영 게임 날짜다.
	int32 LastRestockDay = 0;
	// 동기 알림이나 중복 클릭으로 거래·상환이 중첩되지 않도록 표시한다.
	bool bTradeInProgress = false;
	// 수락된 처분 의뢰가 이 품목을 몇 개 예약하고 있는지 반환한다.
	int32 GetReservedForAcceptedSellQuest(FName ItemID) const;
	// 현재 재고를 최대 재고로 나눈 0~1 비율을 반환한다.
	float GetStockRatio(FName ItemID) const;
// 구조체·클래스 또는 초기화 목록의 정의를 마친다.
};
