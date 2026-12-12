// 프로젝트 설정의 설명 페이지에서 저작권 고지를 작성한다.

// 이 헤더의 중복 포함을 막는다.
#pragma once

// CoreMinimal.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "CoreMinimal.h"
// Engine/DataTable.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Engine/DataTable.h"
// 언리얼 헤더 도구의 자동 생성 코드를 포함하며 헤더 포함 목록의 마지막에 둔다.
#include "StarizonTypes.generated.h"


// 구조체를 블루프린트에서도 사용할 수 있는 자료형으로 등록한다.
USTRUCT(BlueprintType)
// 아이템 식별자·수량·교역품 분류를 묶는 슬롯을 정의한다.
struct FItemSlot
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 언리얼 리플렉션과 객체 등록에 필요한 자동 생성 코드를 삽입한다.
	GENERATED_BODY()

	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	// 아이템 ID
	// 아이템을 구분할 식별자를 보관한다.
	FName ItemID;

	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	// 아이템 수량
	// 해당 아이템의 수량을 보관한다.
	int32 Quantity;

	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	// 거래 가능 여부
	// 교역품 필터에서 사용할 분류값이며 기본값은 참이다.
	bool bIsTradeGood = true;

// 구조체·클래스 또는 초기화 목록의 정의를 마친다.
};

// 열거형을 블루프린트에서 사용할 수 있는 선택 값으로 등록한다.
UENUM(BlueprintType)
// 상인 거래의 조달·처분 유형을 구분하는 열거형을 정의한다.
enum class EQuestType : uint8
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 상인이 과잉 물품을 판매하고 플레이어가 골드를 내고 구매하는 처분형 거래다.
	Sell UMETA(DisplayName = "처분형"),
	// 플레이어가 부족 물품을 납품하고 상인에게 골드를 받는 조달형 거래다.
	Fetch UMETA(DisplayName = "조달형")
// 구조체·클래스 또는 초기화 목록의 정의를 마친다.
};

// 열거형을 블루프린트에서 사용할 수 있는 선택 값으로 등록한다.
UENUM(BlueprintType)
// 퀘스트의 진행 상태를 구분하는 열거형을 정의한다.
enum class EQuestState : uint8
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 퀘스트 진행 상태가 아직 지정되지 않은 값이다.
	None UMETA(DisplayName = "없음"),
	// 제안됨
	// 플레이어에게 보여 주었으나 아직 수락하지 않은 제안 상태다.
	Proposed UMETA(DisplayName = "제안됨"),
	// 수락됨,잠금
	// 플레이어가 수락해 거래 조건을 유지하는 활성 퀘스트 상태다.
	Accepted UMETA(DisplayName = "수락됨,잠금"),
	// 완료됨
	// 요구 거래를 마치고 완료 처리된 퀘스트 상태다.
	Completed UMETA(DisplayName = "완료됨"),
	// 기간 초과
	// 형식에 남아 있는 만료 상태이며 이 값의 선언만으로 시간 만료 로직이 실행되지는 않는다.
	Expired UMETA(DisplayName = "기간 초과")
// 구조체·클래스 또는 초기화 목록의 정의를 마친다.
};

// 구조체를 블루프린트에서도 사용할 수 있는 자료형으로 등록한다.
USTRUCT(BlueprintType)
// 퀘스트 조건·대사·제공 상인·보상을 묶는 구조체를 정의한다.
struct FQuestData
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 언리얼 리플렉션과 객체 등록에 필요한 자동 생성 코드를 삽입한다.
	GENERATED_BODY()

	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	// 퀘스트를 중복 없이 구분할 식별자를 보관한다.
	FName QuestID;
	
	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	// 플레이어에게 보여 줄 퀘스트 대사를 보관한다.
	FString QuestText;
	
	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	// 상인에게 납품하는 조달형과 상인에게서 구매하는 처분형을 구분한다.
	EQuestType QuestType;

	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	// 퀘스트 진행 상태를 보관하며 초기값은 없음이다.
	EQuestState QuestState = EQuestState::None;

	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	// 퀘스트 거래 대상 아이템의 식별자를 보관한다.
	FName TargetItemID;

	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	// 퀘스트에서 요구하거나 지급할 대상 아이템 수량을 보관한다.
	int32 TargetAmount;

	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	// 퀘스트 제한 시간 필드이며 현재 기한 없는 정책과 별개로 형식에 남아 있다.
	float TimeLimit;

	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	// 거래 보상 또는 구매 비용 계산에 사용하는 아이템 슬롯들을 보관한다.
	TArray<FItemSlot> RewardItems;

	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	// 이 퀘스트를 제공한 상인의 지속 식별자를 보관한다.
	FName GiverMerchantID;


// 구조체·클래스 또는 초기화 목록의 정의를 마친다.
};

// 구조체를 블루프린트에서도 사용할 수 있는 자료형으로 등록한다.
USTRUCT(BlueprintType)
// 상인의 품목별 재고와 재입고 함수를 묶는 구조체를 정의한다.
struct FMerchantInventory
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 언리얼 리플렉션과 객체 등록에 필요한 자동 생성 코드를 삽입한다.
	GENERATED_BODY()

	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant")
	// 품목 식별자별 상인 재고 수량을 맵으로 보관한다.
	TMap<FName, int32> ItemStock;

	// 함수는 구조체 안에 선언 가능 (일반 C++ 함수처럼)
	// 경과 일수의 생산량을 재고에 더하고 품목별 최대 재고로 제한한다.
	void RefillOnArrival(int32 DaysElapsed, const TMap<FName, int32>& BaseProductionLookup, const TMap<FName, int32>& MaxStockLookup);
// 구조체·클래스 또는 초기화 목록의 정의를 마친다.
};

// 6.4 교역품 마스터 데이터 (DT_TradeGoods DataTable의 행). 행 Name = ItemID (예: "Cloth", "Bread").
// 구조체를 블루프린트에서도 사용할 수 있는 자료형으로 등록한다.
USTRUCT(BlueprintType)
// 교역품 데이터 테이블의 표시명·생산·최대 재고·단가 행을 정의한다.
struct FTradeGoodData : public FTableRowBase
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 언리얼 리플렉션과 객체 등록에 필요한 자동 생성 코드를 삽입한다.
	GENERATED_BODY()

	// 한글 표시명 (예: "천", "빵") — 대사/UI 노출용
	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TradeGood")
	// 아이템 식별자 대신 대사와 UI에 표시할 이름을 보관한다.
	FString DisplayName;

	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TradeGood")
	// 교역품의 분류 문자열을 보관한다.
	FString Category;

	// 하루당 생산량 — 상인 재고 리필에 사용
	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TradeGood")
	// 하루당 기본 생산량을 보관하며 초기값은 0이다.
	int32 BaseProduction = 0;

	// 최대 재고 — 퀘스트 판단(비율) + 리필 상한
	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TradeGood")
	// 품목별 최대 재고를 보관하며 기본값은 50이다.
	int32 MaxStock = 50;

	// 기준 시장가 — 보상/구매대금 계산
	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TradeGood")
	// 보상·구매대금 계산에 쓰는 기본 단가를 10으로 설정한다.
	int32 BasePrice = 10;
// 구조체·클래스 또는 초기화 목록의 정의를 마친다.
};

// 구조체를 블루프린트에서도 사용할 수 있는 자료형으로 등록한다.
USTRUCT(BlueprintType)
// 화자 이름과 대사 문장을 묶는 구조체를 정의한다.
struct FDialogueLine
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 언리얼 리플렉션과 객체 등록에 필요한 자동 생성 코드를 삽입한다.
	GENERATED_BODY()

	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	// 대사 한 줄의 화자 이름을 보관한다.
	FString SpeakerName;

	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	// 대사 한 줄의 실제 문장을 보관한다.
	FString Text;
// 구조체·클래스 또는 초기화 목록의 정의를 마친다.
};

// ==== 메인 퀘스트 (상인 의뢰 FQuestData와 분리된 별도 상태) ====

// 열거형을 블루프린트에서도 사용할 수 있는 자료형으로 등록한다.
UENUM(BlueprintType)
// 메인 퀘스트 단계의 대사가 시작되는 조건을 구분하는 열거형을 정의한다.
enum class EMainQuestTrigger : uint8
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 지정한 메인 퀘스트 NPC와 대화하면 시작한다.
	TalkToNPC UMETA(DisplayName = "NPC 대화"),
	// 이전 단계 목표를 마치면 곧바로 시작한다.
	Auto UMETA(DisplayName = "자동"),
	// 적 함선과 조우했다는 알림을 받으면 시작한다.
	EnemyEngaged UMETA(DisplayName = "적 조우"),
	// 지정 아이템(골드 포함)을 일정 수량 이상 보유하면 시작한다.
	HaveItem UMETA(DisplayName = "아이템 보유"),
	// 오프닝 컷신이 끝났거나 건너뛰었다는 알림을 받으면 시작한다.
	OpeningCutscene UMETA(DisplayName = "오프닝 컷신 종료")
// 구조체·클래스 또는 초기화 목록의 정의를 마친다.
};

// 열거형을 블루프린트에서도 사용할 수 있는 자료형으로 등록한다.
UENUM(BlueprintType)
// 메인 퀘스트 단계의 대사 후 수행할 목표 종류를 구분하는 열거형을 정의한다.
enum class EMainQuestObjective : uint8
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 목표 없이 대사가 끝나면 바로 다음 단계로 넘어간다.
	None UMETA(DisplayName = "없음"),
	// 상인 의뢰를 지정 횟수만큼 완료한다.
	CompleteTradeQuests UMETA(DisplayName = "상인 의뢰 완료"),
	// 항구 영역을 벗어나 출항한다.
	LeavePort UMETA(DisplayName = "출항"),
	// 적 함선을 지정 수만큼 격파한다.
	DefeatEnemies UMETA(DisplayName = "적 함선 격파"),
	// 지정 아이템을 모아 지정 NPC에게 보고하면 차감 후 완료한다.
	DeliverItem UMETA(DisplayName = "아이템 납품"),
	// 지정 항구에 입항한다.
	ReachPort UMETA(DisplayName = "항구 도착"),
	// 구조 상인에게 빚을 모두 갚는다.
	RepayDebt UMETA(DisplayName = "빚 상환")
// 구조체·클래스 또는 초기화 목록의 정의를 마친다.
};

// 열거형을 블루프린트에서도 사용할 수 있는 자료형으로 등록한다.
UENUM(BlueprintType)
// 현재 메인 퀘스트 단계의 진행 국면을 구분하는 열거형을 정의한다.
enum class EMainQuestPhase : uint8
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 단계 대사의 시작 조건을 기다린다.
	AwaitTrigger UMETA(DisplayName = "시작 대기"),
	// 단계 대사를 재생하는 중이다.
	Dialogue UMETA(DisplayName = "대화 중"),
	// 대사 후 목표를 진행하는 중이다.
	Objective UMETA(DisplayName = "목표 진행"),
	// 챕터의 모든 단계를 마쳤다.
	Finished UMETA(DisplayName = "챕터 완료")
// 구조체·클래스 또는 초기화 목록의 정의를 마친다.
};

// 구조체를 블루프린트에서도 사용할 수 있는 자료형으로 등록한다.
USTRUCT(BlueprintType)
// 메인 퀘스트 한 단계의 대사 파일·시작 조건·목표를 묶는 구조체를 정의한다.
struct FMainQuestStageDef
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 언리얼 리플렉션과 객체 등록에 필요한 자동 생성 코드를 삽입한다.
	GENERATED_BODY()

	// 블루프린트에서 읽을 수 있는 속성으로 등록한다.
	UPROPERTY(BlueprintReadOnly, Category = "MainQuest")
	// 확장자 없는 대사 JSON 파일 이름을 보관한다.
	FString DialogueFile;

	// 블루프린트에서 읽을 수 있는 속성으로 등록한다.
	UPROPERTY(BlueprintReadOnly, Category = "MainQuest")
	// 이 단계 대사가 시작되는 조건을 보관한다.
	EMainQuestTrigger Trigger = EMainQuestTrigger::Auto;

	// 블루프린트에서 읽을 수 있는 속성으로 등록한다.
	UPROPERTY(BlueprintReadOnly, Category = "MainQuest")
	// 시작 조건의 대상(NPC 식별자 또는 아이템 식별자)을 보관한다.
	FName TriggerTargetID = NAME_None;

	// 블루프린트에서 읽을 수 있는 속성으로 등록한다.
	UPROPERTY(BlueprintReadOnly, Category = "MainQuest")
	// 아이템 보유 시작 조건의 필요 수량을 보관한다.
	int32 TriggerAmount = 0;

	// 블루프린트에서 읽을 수 있는 속성으로 등록한다.
	UPROPERTY(BlueprintReadOnly, Category = "MainQuest")
	// 대사 후 진행할 목표 종류를 보관한다.
	EMainQuestObjective Objective = EMainQuestObjective::None;

	// 블루프린트에서 읽을 수 있는 속성으로 등록한다.
	UPROPERTY(BlueprintReadOnly, Category = "MainQuest")
	// 목표 대상(아이템·항구 식별자)을 보관한다.
	FName ObjectiveTargetID = NAME_None;

	// 블루프린트에서 읽을 수 있는 속성으로 등록한다.
	UPROPERTY(BlueprintReadOnly, Category = "MainQuest")
	// 납품 목표를 보고받을 NPC 식별자를 보관한다.
	FName ReportNPCID = NAME_None;

	// 블루프린트에서 읽을 수 있는 속성으로 등록한다.
	UPROPERTY(BlueprintReadOnly, Category = "MainQuest")
	// 목표 달성에 필요한 수량·횟수를 보관한다.
	int32 ObjectiveAmount = 0;
// 구조체·클래스 또는 초기화 목록의 정의를 마친다.
};

// 구조체를 블루프린트에서도 사용할 수 있는 자료형으로 등록한다.
USTRUCT(BlueprintType)
// 저장 파일에 기록할 메인 퀘스트 진행 상태를 묶는 구조체를 정의한다.
struct FMainQuestSaveData
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 언리얼 리플렉션과 객체 등록에 필요한 자동 생성 코드를 삽입한다.
	GENERATED_BODY()

	// 저장 대상 속성으로 등록하고 블루프린트에서 읽을 수 있게 한다.
	UPROPERTY(BlueprintReadOnly, Category = "MainQuest")
	// 현재 단계 번호를 보관한다.
	int32 StageIndex = 0;

	// 저장 대상 속성으로 등록하고 블루프린트에서 읽을 수 있게 한다.
	UPROPERTY(BlueprintReadOnly, Category = "MainQuest")
	// 현재 단계의 진행 국면을 보관한다.
	EMainQuestPhase Phase = EMainQuestPhase::AwaitTrigger;

	// 저장 대상 속성으로 등록하고 블루프린트에서 읽을 수 있게 한다.
	UPROPERTY(BlueprintReadOnly, Category = "MainQuest")
	// 횟수형 목표의 현재 진행 수를 보관한다.
	int32 ObjectiveProgress = 0;

	// 저장 대상 속성으로 등록하고 블루프린트에서 읽을 수 있게 한다.
	UPROPERTY(BlueprintReadOnly, Category = "MainQuest")
	// 단계 표 구조 버전을 보관한다(0=예전 왕/상단주 구조 저장, 2=빚 상환 구조).
	int32 Version = 0;

	// 저장 대상 속성으로 등록하고 블루프린트에서 읽을 수 있게 한다.
	UPROPERTY(BlueprintReadOnly, Category = "MainQuest")
	// 남은 빚을 보관한다(-1이면 아직 정해지지 않아 총액으로 시작).
	int32 DebtRemaining = -1;

	// 저장 대상 속성으로 등록하고 블루프린트에서 읽을 수 있게 한다.
	UPROPERTY(BlueprintReadOnly, Category = "MainQuest")
	// 오프닝 컷신을 이미 재생(또는 건너뛰기)했는지 보관한다.
	bool bOpeningCutscenePlayed = false;
// 구조체·클래스 또는 초기화 목록의 정의를 마친다.
};