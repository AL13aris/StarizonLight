// 저작권 표기는 프로젝트 설정의 설명 항목에서 작성한다.

// 이 헤더가 한 번만 포함되도록 중복 선언을 막는다.
#pragma once

// CoreMinimal.h의 타입과 API 선언을 포함한다.
#include "CoreMinimal.h"
// GameFramework/SaveGame.h의 타입과 API 선언을 포함한다.
#include "GameFramework/SaveGame.h"
// Player/StarizonTypes.h의 타입과 API 선언을 포함한다.
#include "Player/StarizonTypes.h"
// 언리얼 리플렉션 도구가 생성한 타입 등록 코드를 포함한다.
#include "SaveGameStarizon.generated.h"

// 상인 재고는 액터 이름이나 방문 횟수 대신 안정적인 MerchantID를 키로 보관한다.
// 다음 구조체를 언리얼 리플렉션과 저장 데이터 처리에 등록한다.
USTRUCT()
// FMerchantStockSaveData 타입을 정의하고 멤버 선언 범위를 준비한다.
struct FMerchantStockSaveData
// SaveGameStarizon 상태를 관리하는 처리 범위를 시작한다.
{
	// 이 타입의 리플렉션·직렬화에 필요한 생성 코드를 삽입한다.
	GENERATED_BODY()

	// 아이템 보유 목록을 언리얼 속성으로 관리한다.
	UPROPERTY()
	// 아이템 보유 목록을 보관할 변수를 선언한다.
	FMerchantInventory Inventory;

	// 같은 날짜 재로드로 재고가 두 번 보충되는 것을 막고 비활성 상인의 경과일도 계산한다.
	// 마지막 재고 보충 날짜를 언리얼 속성으로 관리한다.
	UPROPERTY()
	// 마지막 재고 보충 날짜를 0으로 설정한다.
	int32 LastRestockDay = 0;
// SaveGameStarizon 상태를 관리하는 처리 범위를 마친다.
};


 // SaveGameStarizon.h  (1차 버전 — 시스템 매니저 최소 구성)
// 자동저장 전용 세이브 데이터 — 기획서 6.7 (수동 슬롯 없음)
// [TODO] FItemSlot 완성 후: TArray<FItemSlot> Inventory 추가
// [TODO] FQuestData 완성 후: TArray<FQuestData> ActiveQuests 추가

// 다음 클래스를 언리얼 객체 타입으로 등록한다.
UCLASS()
// USaveGameStarizon 타입을 정의하고 멤버 선언 범위를 준비한다.
class GAMECAPSTONE_API USaveGameStarizon : public USaveGame
// SaveGameStarizon 상태를 관리하는 처리 범위를 시작한다.
{
	// 이 타입의 리플렉션·직렬화에 필요한 생성 코드를 삽입한다.
	GENERATED_BODY()


// 외부 호출에 공개할 멤버 영역을 시작한다.
public:
	// 세이브 할 목록
	// 상인 레벨을 언리얼 속성으로 관리한다.
	UPROPERTY()
	// 상인 레벨을 1으로 설정한다.
	int32 MerchantLevel = 1;

	// 상인 경험치를 언리얼 속성으로 관리한다.
	UPROPERTY()
	// 상인 경험치를 0으로 설정한다.
	int32 MerchantExp = 0;

	// 전투 레벨을 언리얼 속성으로 관리한다.
	UPROPERTY()
	// 전투 레벨을 1으로 설정한다.
	int32 CombatLevel = 1;

	// 전투 경험치를 언리얼 속성으로 관리한다.
	UPROPERTY()
	// 전투 경험치를 0으로 설정한다.
	int32 CombatExp = 0;

	// 마지막 입항 항구 식별자를 언리얼 속성으로 관리한다.
	UPROPERTY()
	// 스폰 위치 복원용
	// 마지막 입항 항구 식별자를 지정된 식별자 없음으로 설정한다.
	FName LastPortID = NAME_None;

	// 저장할 게임 날짜를 언리얼 속성으로 관리한다.
	UPROPERTY()
	// UWorldTimeSubsystem에서 복사
	// 저장할 게임 날짜를 0으로 설정한다.
	int32 CurrentGameDay = 0;

	// ==== 인벤토리 세이브 ====
	// 아이템 보유 목록을 언리얼 속성으로 관리한다.
	UPROPERTY()
	// 아이템 보유 목록을 보관할 변수를 선언한다.
	TArray<FItemSlot> Inventory;

	// ==== 퀘스트 세이브 ===
	// 수락한 활성 의뢰 목록을 언리얼 속성으로 관리한다.
	UPROPERTY()
	// 수락한 활성 의뢰 목록을 보관할 변수를 선언한다.
	TArray<FQuestData> ActiveQuests;

	// 과거 저장에 항목이 없으면 해당 상인의 배치 기본 재고로 한 번 시작한다.
	// 상인별 저장 재고를 언리얼 속성으로 관리한다.
	UPROPERTY()
	// 상인별 저장 재고를 보관할 변수를 선언한다.
	TMap<FName, FMerchantStockSaveData> MerchantStocks;

	// ==== 메인 퀘스트 세이브 (과거 저장에는 없어 기본값 = Opening 시작 대기) ====
	// 메인 퀘스트 진행을 언리얼 속성으로 관리한다.
	UPROPERTY()
	// 메인 퀘스트 단계·국면·목표 진행 수를 보관한다.
	FMainQuestSaveData MainQuest;

// SaveGameStarizon 상태를 관리하는 처리 범위를 마친다.
};
