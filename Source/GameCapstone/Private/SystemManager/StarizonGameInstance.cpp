// 저작권 표기는 프로젝트 설정의 설명 항목에서 작성한다.


// SystemManager/StarizonGameInstance.h의 타입과 API 선언을 포함한다.
#include "SystemManager/StarizonGameInstance.h"
// SystemManager/WorldTimeSubsystem.h의 타입과 API 선언을 포함한다.
#include "SystemManager/WorldTimeSubsystem.h"
// SystemManager/MainQuestManager.h의 타입과 API 선언을 포함한다.
#include "SystemManager/MainQuestManager.h"
// SystemManager/PortArea.h의 타입과 API 선언을 포함한다.
#include "SystemManager/PortArea.h"
// Player/PlayerCharacter.h의 타입과 API 선언을 포함한다.
#include "Player/PlayerCharacter.h"
// Ship/PlayerShipPawn.h의 타입과 API 선언을 포함한다.
#include "Ship/PlayerShipPawn.h"
// GameFramework/PlayerController.h의 타입과 API 선언을 포함한다.
#include "GameFramework/PlayerController.h"
// Engine/World.h의 타입과 API 선언을 포함한다.
#include "Engine/World.h"
// EngineUtils.h의 타입과 API 선언을 포함한다.
#include "EngineUtils.h"
// HAL/PlatformTime.h의 타입과 API 선언을 포함한다.
#include "HAL/PlatformTime.h"
// UObject/UObjectGlobals.h의 타입과 API 선언을 포함한다.
#include "UObject/UObjectGlobals.h"
// 세이브 시스템
// SystemManager/SaveGameStarizon.h의 타입과 API 선언을 포함한다.
#include "SystemManager/SaveGameStarizon.h"
// Player/InventorySubsystem.h의 타입과 API 선언을 포함한다.
#include "Player/InventorySubsystem.h"
// Kismet/GameplayStatics.h의 타입과 API 선언을 포함한다.
#include "Kismet/GameplayStatics.h"
// Engine/DataTable.h의 타입과 API 선언을 포함한다.
#include "Engine/DataTable.h"
// Misc/ScopeExit.h의 타입과 API 선언을 포함한다.
#include "Misc/ScopeExit.h"
// Templates/UnrealTemplate.h의 타입과 API 선언을 포함한다.
#include "Templates/UnrealTemplate.h"
// 패배 후 진행 저장을 막기 위해 해상 전투 서브시스템을 포함한다.
#include "Ship/NavalCombatSubsystem.h"

// 진행 저장 슬롯 이름을 코드에 지정된 문자열로 설정한다.
const FString UStarizonGameInstance::SaveSlotName = TEXT("StarizonAutoSave");

// 6.4 교역품 DataTable 경로. 에디터에서 임포트한 실제 경로와 다르면 여기를 수정.
// 교역품 데이터 테이블 경로를 코드에 지정된 문자열로 설정한다.
const TCHAR* UStarizonGameInstance::TradeGoodTablePath = TEXT("/Game/_Main/06_Data/DT_TradeGoods.DT_TradeGoods");

// 보행·배 탑승 상태와 관계없이 공유 인벤토리를 게임 콘솔에 출력한다.
void UStarizonGameInstance::Debug_PrintInventory()
// 공통 인벤토리 출력 처리를 시작한다.
{
	// 현재 게임 인스턴스가 소유한 단일 인벤토리 서브시스템을 가져온다.
	const UInventorySubsystem* Inv = GetSubsystem<UInventorySubsystem>();
	// 서브시스템이 없으면 실패 원인을 기록하고 종료한다.
	if (!Inv)
	// 서브시스템 조회 실패 처리를 시작한다.
	{
		// 명령이 실행됐지만 인벤토리 참조를 찾지 못했음을 출력한다.
		UE_LOG(LogTemp, Error, TEXT("Debug_PrintInventory: InventorySubsystem 없음"));
		// 유효하지 않은 참조로 아이템 목록을 읽지 않도록 종료한다.
		return;
	// 서브시스템 조회 실패 처리를 마친다.
	}
	// ESC 인벤토리와 저장 기능이 사용하는 동일한 슬롯 목록을 읽는다.
	const TArray<FItemSlot>& Items = Inv->GetAllItems();
	// 인벤토리 출력의 시작을 표시한다.
	UE_LOG(LogTemp, Log, TEXT("===== 인벤토리 ====="));
	// 아이템이 없어도 명령이 정상 실행됐음을 구분할 수 있게 표시한다.
	if (Items.IsEmpty())
	// 빈 인벤토리 안내 처리를 시작한다.
	{
		// 보유 슬롯이 없다는 안내를 출력한다.
		UE_LOG(LogTemp, Log, TEXT("  (비어 있음)"));
	// 빈 인벤토리 안내 처리를 마친다.
	}
	// 모든 보유 슬롯의 아이템 식별자·수량·교역품 여부를 확인한다.
	for (const FItemSlot& Slot : Items)
	// 현재 슬롯의 출력 처리를 시작한다.
	{
		// 기존 콘솔 명령과 같은 형식으로 슬롯 정보를 출력한다.
		UE_LOG(LogTemp, Log, TEXT("  %s x%d (거래품=%s)"), *Slot.ItemID.ToString(), Slot.Quantity, Slot.bIsTradeGood ? TEXT("O") : TEXT("X"));
	// 현재 슬롯의 출력 처리를 마친다.
	}
	// 인벤토리 출력의 끝을 표시한다.
	UE_LOG(LogTemp, Log, TEXT("==================="));
// 공통 인벤토리 출력 처리를 마친다.
}

// 게임 인스턴스의 알림·테이블·맵 로드 처리를 초기화하는 함수의 구현을 정의한다.
void UStarizonGameInstance::Init()
// 게임 인스턴스의 알림·테이블·맵 로드 처리를 초기화하는 처리 범위를 시작한다.
{
	// 부모 클래스의 Init 수명 주기 처리를 수행한다.
	Super::Init();
	// 인벤토리 서브시스템을 찾은 경우에만 변경 알림의 연결 또는 해제를 수행한다.
	if (UInventorySubsystem* Inv = GetSubsystem<UInventorySubsystem>())
	// 게임 인스턴스의 알림·테이블·맵 로드 처리를 초기화하는 처리 범위를 시작한다.
	{
		// 플레이어 인벤토리 서브시스템: 같은 이벤트 처리가 중복 구독되지 않게 연결한다.
		Inv->OnInventoryChanged.AddUniqueDynamic(this, &UStarizonGameInstance::HandleInventoryChanged);
	// 게임 인스턴스의 알림·테이블·맵 로드 처리를 초기화하는 처리 범위를 마친다.
	}
	// 맵 로드 완료 델리게이트 핸들을 FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UStarizonGameInstance::HandlePostLoadMap)으로 설정한다.
	PostLoadMapHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UStarizonGameInstance::HandlePostLoadMap);

	// 교역품 데이터 테이블에 필요한 객체나 조회 결과를 확보한다.
	TradeGoodTable = LoadObject<UDataTable>(nullptr, TradeGoodTablePath);
	// 교역품 테이블을 성공적으로 불러왔으면 로드한 데이터 정보를 기록한다.
	if (TradeGoodTable)
	// 게임 인스턴스의 알림·테이블·맵 로드 처리를 초기화하는 처리 범위를 시작한다.
	{
		// 게임 인스턴스의 알림·테이블·맵 로드 처리를 초기화하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
		UE_LOG(LogTemp, Log, TEXT("StarizonGameInstance: 교역품 데이터 %d행 로드 (%s)"),
			// 로드한 교역품 행 개수와 테이블 경로를 초기화 로그에 넣는다.
			TradeGoodTable->GetRowMap().Num(), TradeGoodTablePath);
	// 게임 인스턴스의 알림·테이블·맵 로드 처리를 초기화하는 처리 범위를 마친다.
	}
	// 앞선 조건이 성립하지 않은 경우에 수행할 처리를 선택한다.
	else
	// 게임 인스턴스의 알림·테이블·맵 로드 처리를 초기화하는 처리 범위를 시작한다.
	{
		// 게임 인스턴스의 알림·테이블·맵 로드 처리를 초기화하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
		UE_LOG(LogTemp, Warning, TEXT("StarizonGameInstance: 교역품 DataTable을 찾을 수 없음 (%s). 기본값(MaxStock 50 / BasePrice 10)으로 동작."), TradeGoodTablePath);
	// 게임 인스턴스의 알림·테이블·맵 로드 처리를 초기화하는 처리 범위를 마친다.
	}
// 게임 인스턴스의 알림·테이블·맵 로드 처리를 초기화하는 처리 범위를 마친다.
}

// 종료 상태를 표시하고 저장·복원 예약과 이벤트 연결을 해제하는 함수의 구현을 정의한다.
void UStarizonGameInstance::Shutdown()
// 종료 상태를 표시하고 저장·복원 예약과 이벤트 연결을 해제하는 처리 범위를 시작한다.
{
	// 종료 중에는 저장하지 않아 메뉴 인스턴스가 기존 진행 기록을 덮어쓰지 않게 한다.
	// 게임 인스턴스 종료 중 여부를 참으로 설정한다.
	bShuttingDown = true;
	// 인벤토리 저장 예약과 월드 참조를 해제하는 처리를 호출한다.
	ClearInventorySaveTimer();
	// 인벤토리 서브시스템을 찾은 경우에만 변경 알림의 연결 또는 해제를 수행한다.
	if (UInventorySubsystem* Inv = GetSubsystem<UInventorySubsystem>())
	// 종료 상태를 표시하고 저장·복원 예약과 이벤트 연결을 해제하는 처리 범위를 시작한다.
	{
		// 플레이어 인벤토리 서브시스템: 이벤트와 함수의 연결을 해제한다.
		Inv->OnInventoryChanged.RemoveDynamic(this, &UStarizonGameInstance::HandleInventoryChanged);
	// 종료 상태를 표시하고 저장·복원 예약과 이벤트 연결을 해제하는 처리 범위를 마친다.
	}
	// 항구 복원 타이머와 월드 참조를 정리하는 처리를 호출한다.
	ClearPortRestoreTimer();
	// FCoreUObjectDelegates의 PostLoadMapWithWorld: 등록된 항목이나 델리게이트를 제거한다.
	FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(PostLoadMapHandle);
	// 맵 로드 완료 델리게이트 핸들: 보관 중인 값이나 참조를 비운다.
	PostLoadMapHandle.Reset();
	// 부모 클래스의 Shutdown 수명 주기 처리를 수행한다.
	Super::Shutdown();
// 종료 상태를 표시하고 저장·복원 예약과 이벤트 연결을 해제하는 처리 범위를 마친다.
}

// 항구 복원 타이머와 월드 참조를 정리하는 함수의 구현을 정의한다.
void UStarizonGameInstance::ClearPortRestoreTimer()
// 항구 복원 타이머와 월드 참조를 정리하는 처리 범위를 시작한다.
{
	// 복원 타이머를 만든 월드가 아직 남아 있으면 해당 월드에서 타이머를 취소한다.
	if (UWorld* World = PortRestoreWorld.Get())
	// 항구 복원 타이머와 월드 참조를 정리하는 처리 범위를 시작한다.
	{
		// 현재 월드: 예약된 타이머를 취소한다.
		World->GetTimerManager().ClearTimer(PortRestoreTimer);
	// 항구 복원 타이머와 월드 참조를 정리하는 처리 범위를 마친다.
	}
	// 항구 복원 재시도 타이머: 더 이상 예약을 가리키지 않도록 핸들을 무효화한다.
	PortRestoreTimer.Invalidate();
	// 복원 대상 월드의 약한 참조: 보관 중인 값이나 참조를 비운다.
	PortRestoreWorld.Reset();
// 항구 복원 타이머와 월드 참조를 정리하는 처리 범위를 마친다.
}

// 새 플레이 월드가 준비되면 저장 항구 복원을 예약하는 함수의 구현을 정의한다.
void UStarizonGameInstance::HandlePostLoadMap(UWorld* LoadedWorld)
// 새 플레이 월드가 준비되면 저장 항구 복원을 예약하는 처리 범위를 시작한다.
{
	// 다른 PIE 월드도 받는 전역 델리게이트이므로 이 게임 인스턴스의 새 월드만 처리한다.
	// 항구 복원이 필요 없거나 새 월드가 없거나 다른 게임 인스턴스의 월드이면 이 알림을 무시한다.
	if (!bPendingPortRestore || !LoadedWorld || LoadedWorld->GetGameInstance() != this)
	// 새 플레이 월드가 준비되면 저장 항구 복원을 예약하는 처리 범위를 시작한다.
	{
		// 새 플레이 월드가 준비되면 저장 항구 복원을 예약하는 작업을 이 지점에서 종료한다.
		return;
	// 새 플레이 월드가 준비되면 저장 항구 복원을 예약하는 처리 범위를 마친다.
	}
	// 항구 복원 타이머와 월드 참조를 정리하는 처리를 호출한다.
	ClearPortRestoreTimer();
	// 복원 대상 월드의 약한 참조를 새로 로드된 월드로 설정한다.
	PortRestoreWorld = LoadedWorld;
	// 항구 복원 재시도 마감 시각을 FPlatformTime::Seconds() + 10.0으로 설정한다.
	PortRestoreDeadline = FPlatformTime::Seconds() + 10.0;
	// 새로 로드된 월드: 주기와 반복 여부를 지정해 타이머를 예약한다.
	LoadedWorld->GetTimerManager().SetTimer(PortRestoreTimer, this,
		// 항구 복원을 0.1초마다 반복 시도하도록 콜백과 주기를 지정한다.
		&UStarizonGameInstance::AttemptPortRestore, 0.1f, true);
	// 저장 항구 복원을 재시도하고 성공·시간 초과를 통지하는 처리를 호출한다.
	AttemptPortRestore();
// 새 플레이 월드가 준비되면 저장 항구 복원을 예약하는 처리 범위를 마친다.
}

// 저장 항구 복원을 재시도하고 성공·시간 초과를 통지하는 함수의 구현을 정의한다.
void UStarizonGameInstance::AttemptPortRestore()
// 저장 항구 복원을 재시도하고 성공·시간 초과를 통지하는 처리 범위를 시작한다.
{
	// 현재 월드를 Get 호출한 결과로 설정한다.
	UWorld* World = PortRestoreWorld.Get();
	// 복원이 끝났거나 예약한 월드가 사라졌거나 현재 월드가 바뀌었으면 복원 재시도를 중단한다.
	if (!bPendingPortRestore || !World || World != GetWorld())
	// 저장 항구 복원을 재시도하고 성공·시간 초과를 통지하는 처리 범위를 시작한다.
	{
		// 항구 복원 타이머와 월드 참조를 정리하는 처리를 호출한다.
		ClearPortRestoreTimer();
		// 저장 항구 복원을 재시도하고 성공·시간 초과를 통지하는 작업을 이 지점에서 종료한다.
		return;
	// 저장 항구 복원을 재시도하고 성공·시간 초과를 통지하는 처리 범위를 마친다.
	}

	// 실패 사유 출력 문자열을 보관할 변수를 선언한다.
	FString FailReason;
	// 저장 항구로 플레이어와 배를 복원했으면 대기 상태를 해제하고 성공을 알린다.
	if (TryRestoreLoadedPort(FailReason))
	// 저장 항구 복원을 재시도하고 성공·시간 초과를 통지하는 처리 범위를 시작한다.
	{
		// 복원을 완료한 항구 식별자를 복원 대상 항구 식별자로 설정한다.
		const FName RestoredPortID = PendingPortID;
		// 마지막 입항 항구 식별자를 복원을 완료한 항구 식별자로 설정한다.
		LastPortID = RestoredPortID;
		// 복원 대상 항구 식별자를 지정된 식별자 없음으로 설정한다.
		PendingPortID = NAME_None;
		// 저장 항구 복원 대기 여부를 거짓으로 설정한다.
		bPendingPortRestore = false;
		// 항구 복원 오류: 기존 문자열 또는 목록 내용을 비운다.
		PortRestoreError.Empty();
		// 항구 복원 타이머와 월드 참조를 정리하는 처리를 호출한다.
		ClearPortRestoreTimer();

		// 복원을 기다리는 동안 항구의 최초 지연 겹침 검사가 이미 실행되었을 수 있다.
		// 저장 항구 복원을 재시도하고 성공·시간 초과를 통지에 필요한 항목을 지정한 범위만큼 반복한다.
		for (TActorIterator<APortArea> It(World); It; ++It)
		// 저장 항구 복원을 재시도하고 성공·시간 초과를 통지하는 처리 범위를 시작한다.
		{
			// 복원된 배의 항구 겹침 확인을 예약하는 처리를 호출한다.
			It->RefreshAfterPortRestore();
		// 저장 항구 복원을 재시도하고 성공·시간 초과를 통지하는 처리 범위를 마친다.
		}
		// 저장 항구 복원을 재시도하고 성공·시간 초과를 통지하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
		UE_LOG(LogTemp, Log, TEXT("[PortRestore] Restored Port=%s; player on dock, existing ship at berth; arrivals and saving resumed."),
			// 복원을 완료한 항구 식별자를 성공 로그에 넣는다.
			*RestoredPortID.ToString());
		// 항구 복원 결과 알림: 구독자에게 상태 변경이나 처리 결과를 통지한다.
		OnPortRestoreFinished.Broadcast(true, FString());
		// 저장 항구 복원을 재시도하고 성공·시간 초과를 통지하는 작업을 이 지점에서 종료한다.
		return;
	// 저장 항구 복원을 재시도하고 성공·시간 초과를 통지하는 처리 범위를 마친다.
	}

	// 스트리밍된 부두 충돌과 플레이어 생성은 BeginPlay 이후에 준비될 수 있다.
	// 기한이 지나면 재시도는 멈추되 기본 시작 위치가 불러온 저장을 덮어쓰지 않도록 보호한다.
	// 복원 재시도 기한이 지났으면 재시도를 멈추고 기존 저장 보호를 유지한 채 오류를 알린다.
	if (FPlatformTime::Seconds() >= PortRestoreDeadline)
	// 저장 항구 복원을 재시도하고 성공·시간 초과를 통지하는 처리 범위를 시작한다.
	{
		// 항구 복원 오류에 형식 문자열과 인자로 만든 내용을 설정한다.
		PortRestoreError = FString::Printf(TEXT("항구 복귀 실패 (%s): %s"), *PendingPortID.ToString(), *FailReason);
		// 항구 복원 타이머와 월드 참조를 정리하는 처리를 호출한다.
		ClearPortRestoreTimer();
		// 저장 항구 복원을 재시도하고 성공·시간 초과를 통지하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
		UE_LOG(LogTemp, Error, TEXT("[PortRestore] %s Saving and arrivals remain blocked to protect the loaded save."),
			// 최근 항구 복원 오류 문자열을 진단 로그에 전달한다.
			*PortRestoreError);
		// 해당 월드의 첫 플레이어 컨트롤러가 있으면 복원 실패 메시지를 화면에 전달한다.
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0))
		// 저장 항구 복원을 재시도하고 성공·시간 초과를 통지하는 처리 범위를 시작한다.
		{
			// 플레이어 컨트롤러: 플레이어 화면에 메시지를 전달한다.
			PC->ClientMessage(PortRestoreError);
		// 저장 항구 복원을 재시도하고 성공·시간 초과를 통지하는 처리 범위를 마친다.
		}
		// 항구 복원 결과 알림: 구독자에게 상태 변경이나 처리 결과를 통지한다.
		OnPortRestoreFinished.Broadcast(false, PortRestoreError);
	// 저장 항구 복원을 재시도하고 성공·시간 초과를 통지하는 처리 범위를 마친다.
	}
// 저장 항구 복원을 재시도하고 성공·시간 초과를 통지하는 처리 범위를 마친다.
}

// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 함수의 구현을 정의한다.
bool UStarizonGameInstance::TryRestoreLoadedPort(FString& FailReason)
// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 처리 범위를 시작한다.
{
	// 현재 월드를 Get 호출한 결과로 설정한다.
	UWorld* World = PortRestoreWorld.Get();
	// 현재 월드가 없으면 항구 복원에 필요한 액터를 찾을 수 없으므로 실패를 반환한다.
	if (!World)
	// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 처리 범위를 시작한다.
	{
		// 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
		FailReason = TEXT("플레이 월드가 준비되지 않았습니다.");
		// 거짓을 호출자에게 반환한다.
		return false;
	// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 처리 범위를 마친다.
	}

	// 복원할 항구를 유효한 객체 없음으로 설정한다.
	APortArea* ReturnPort = nullptr;
	// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀에 필요한 항목을 지정한 범위만큼 반복한다.
	for (TActorIterator<APortArea> It(World); It; ++It)
	// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 처리 범위를 시작한다.
	{
		// 저장된 항구 식별자와 다른 항구는 복원 후보에서 제외한다.
		if (It->PortID != PendingPortID) continue;
		// 같은 식별자의 항구를 이미 찾았다면 중복 배치로 판단해 복원을 거부한다.
		if (ReturnPort)
		// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 처리 범위를 시작한다.
		{
			// 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
			FailReason = TEXT("같은 PortID를 가진 PortArea가 여러 개입니다.");
			// 거짓을 호출자에게 반환한다.
			return false;
		// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 처리 범위를 마친다.
		}
		// 복원할 항구를 *It으로 설정한다.
		ReturnPort = *It;
	// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 처리 범위를 마친다.
	}
	// 저장된 식별자에 해당하는 항구를 찾지 못하면 복원 실패 사유를 반환한다.
	if (!ReturnPort)
	// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 처리 범위를 시작한다.
	{
		// 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
		FailReason = TEXT("저장된 PortID와 일치하는 PortArea를 찾지 못했습니다.");
		// 거짓을 호출자에게 반환한다.
		return false;
	// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 처리 범위를 마친다.
	}

	// 플레이어 컨트롤러를 UGameplayStatics::GetPlayerController(World, 0)으로 설정한다.
	APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
	// 플레이어 캐릭터에 필요한 객체나 조회 결과를 확보한다.
	APlayerCharacter* Player = PC ? Cast<APlayerCharacter>(PC->GetPawn()) : nullptr;
	// 플레이어 캐릭터가 아직 준비되지 않았으면 복원 실패 사유를 반환한다.
	if (!Player)
	// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 처리 범위를 시작한다.
	{
		// 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
		FailReason = TEXT("플레이어 캐릭터가 준비되지 않았습니다. 메인 맵의 GameMode와 Default Pawn을 확인하세요.");
		// 거짓을 호출자에게 반환한다.
		return false;
	// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 처리 범위를 마친다.
	}

	// 플레이어 배를 유효한 객체 없음으로 설정한다.
	APlayerShipPawn* Ship = nullptr;
	// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀에 필요한 항목을 지정한 범위만큼 반복한다.
	for (TActorIterator<APlayerShipPawn> It(World); It; ++It)
	// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 처리 범위를 시작한다.
	{
		// 플레이어 배를 이미 찾은 상태에서 또 발견하면 대상을 확정할 수 없어 복원을 거부한다.
		if (Ship)
		// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 처리 범위를 시작한다.
		{
			// 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
			FailReason = TEXT("플레이어 배가 여러 척입니다. 메인 맵에는 복귀할 플레이어 배 한 척만 배치하세요.");
			// 거짓을 호출자에게 반환한다.
			return false;
		// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 처리 범위를 마친다.
		}
		// 플레이어 배를 *It으로 설정한다.
		Ship = *It;
	// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 처리 범위를 마친다.
	}
	// 복원할 플레이어 배를 찾지 못하면 실패 사유를 반환한다.
	if (!Ship)
	// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 처리 범위를 시작한다.
	{
		// 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
		FailReason = TEXT("메인 맵에 배치된 플레이어 배를 찾지 못했습니다.");
		// 거짓을 호출자에게 반환한다.
		return false;
	// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 처리 범위를 마친다.
	}
	// 현재 컨트롤러가 조종 중인 배라면 이어하기 위치 복원을 진행하지 않는다.
	if (Ship->GetController())
	// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 처리 범위를 시작한다.
	{
		// 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
		FailReason = TEXT("복귀할 배가 이미 조종 중입니다. 배의 Auto Possess를 해제하고 캐릭터로 시작하세요.");
		// 거짓을 호출자에게 반환한다.
		return false;
	// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 처리 범위를 마친다.
	}
	// 항구의 실제 충돌 검사나 플레이어·배 배치가 실패하면 그 실패 결과를 반환한다.
	if (!ReturnPort->TryRestoreActors(Player, Ship, FailReason))
	// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 처리 범위를 시작한다.
	{
		// 거짓을 호출자에게 반환한다.
		return false;
	// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 처리 범위를 마친다.
	}

	// 플레이어 컨트롤러: 복귀 방향으로 플레이어 시점을 맞춘다.
	PC->SetControlRotation(Player->GetActorRotation());
	// 플레이어 컨트롤러: 플레이어 카메라가 볼 액터를 지정한다.
	PC->SetViewTarget(Player);
	// 플레이어 컨트롤러: 게임 조작에 맞는 입력 모드로 전환한다.
	PC->SetInputMode(FInputModeGameOnly());
	// 플레이어 컨트롤러의 마우스 커서 표시 여부를 거짓으로 설정한다.
	PC->bShowMouseCursor = false;
	// 플레이어 컨트롤러: 전환 전에 눌려 있던 키 상태를 비운다.
	PC->FlushPressedKeys();
	// 참을 호출자에게 반환한다.
	return true;
// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 처리 범위를 마친다.
}

// 품목 식별자로 교역품 데이터 행을 조회하는 함수의 구현을 정의한다.
const FTradeGoodData* UStarizonGameInstance::FindTradeGood(FName ItemID) const
// 품목 식별자로 교역품 데이터 행을 조회하는 처리 범위를 시작한다.
{
	// 교역품 테이블이 없으면 데이터 행 조회 또는 조회 맵 구성을 진행하지 않는다.
	if (!TradeGoodTable)
	// 품목 식별자로 교역품 데이터 행을 조회하는 처리 범위를 시작한다.
	{
		// 유효한 객체 없음을 호출자에게 반환한다.
		return nullptr;
	// 품목 식별자로 교역품 데이터 행을 조회하는 처리 범위를 마친다.
	}
	// 행이 없을 때 경고할지 결정하는 인자를 명시한다.
	// TradeGoodTable->FindRow<FTradeGoodData>(ItemID, TEXT("FindTradeGood"),                    false)을 호출자에게 반환한다.
	return TradeGoodTable->FindRow<FTradeGoodData>(ItemID, TEXT("FindTradeGood"),                    false);
// 품목 식별자로 교역품 데이터 행을 조회하는 처리 범위를 마친다.
}

// 품목 최대 재고를 조회하고 데이터가 없으면 기본값을 적용하는 함수의 구현을 정의한다.
int32 UStarizonGameInstance::GetItemMaxStock(FName ItemID) const
// 품목 최대 재고를 조회하고 데이터가 없으면 기본값을 적용하는 처리 범위를 시작한다.
{
	// 조회한 교역품 행을 식별자에 해당하는 조회 결과로 설정한다.
	const FTradeGoodData* Row = FindTradeGood(ItemID);
	// (Row && Row->MaxStock > 0) ? Row->MaxStock : 50을 호출자에게 반환한다.
	return (Row && Row->MaxStock > 0) ? Row->MaxStock : 50;
// 품목 최대 재고를 조회하고 데이터가 없으면 기본값을 적용하는 처리 범위를 마친다.
}

// 품목 기본 단가를 조회하는 함수의 구현을 정의한다.
int32 UStarizonGameInstance::GetItemBasePrice(FName ItemID) const
// 품목 기본 단가를 조회하는 처리 범위를 시작한다.
{
	// 조회한 교역품 행을 식별자에 해당하는 조회 결과로 설정한다.
	const FTradeGoodData* Row = FindTradeGood(ItemID);
	// (Row && Row->BasePrice > 0) ? Row->BasePrice : 10을 호출자에게 반환한다.
	return (Row && Row->BasePrice > 0) ? Row->BasePrice : 10;
// 품목 기본 단가를 조회하는 처리 범위를 마친다.
}

// 품목 표시명을 조회하고 없으면 식별자 문자열을 사용하는 함수의 구현을 정의한다.
FString UStarizonGameInstance::GetItemDisplayName(FName ItemID) const
// 품목 표시명을 조회하고 없으면 식별자 문자열을 사용하는 처리 범위를 시작한다.
{
	// 조회한 교역품 행을 식별자에 해당하는 조회 결과로 설정한다.
	const FTradeGoodData* Row = FindTradeGood(ItemID);
	// (Row && !Row->DisplayName.IsEmpty()) ? Row->DisplayName : ItemID.ToString()을 호출자에게 반환한다.
	return (Row && !Row->DisplayName.IsEmpty()) ? Row->DisplayName : ItemID.ToString();
// 품목 표시명을 조회하고 없으면 식별자 문자열을 사용하는 처리 범위를 마친다.
}

// 상인 재입고용 생산량·최대 재고 조회 맵을 구성하는 함수의 구현을 정의한다.
void UStarizonGameInstance::GetTradeLookupMaps(TMap<FName, int32>& OutBaseProduction, TMap<FName, int32>& OutMaxStock) const
// 상인 재입고용 생산량·최대 재고 조회 맵을 구성하는 처리 범위를 시작한다.
{
	// 품목별 기본 생산량 출력 맵: 보관 중인 값이나 참조를 비운다.
	OutBaseProduction.Reset();
	// 품목별 최대 재고 출력 맵: 보관 중인 값이나 참조를 비운다.
	OutMaxStock.Reset();
	// 교역품 테이블이 없으면 데이터 행 조회 또는 조회 맵 구성을 진행하지 않는다.
	if (!TradeGoodTable)
	// 상인 재입고용 생산량·최대 재고 조회 맵을 구성하는 처리 범위를 시작한다.
	{
		// 상인 재입고용 생산량·최대 재고 조회 맵을 구성하는 작업을 이 지점에서 종료한다.
		return;
	// 상인 재입고용 생산량·최대 재고 조회 맵을 구성하는 처리 범위를 마친다.
	}
	// 교역품 데이터 테이블의 GetRowMap(의 각 항목을 차례로 처리한다.
	for (const TPair<FName, uint8*>& Pair : TradeGoodTable->GetRowMap())
	// 상인 재입고용 생산량·최대 재고 조회 맵을 구성하는 처리 범위를 시작한다.
	{
		// 조회한 교역품 행을 reinterpret_cast<const FTradeGoodData*>(Pair.Value)으로 설정한다.
		const FTradeGoodData* Row = reinterpret_cast<const FTradeGoodData*>(Pair.Value);
		// 유효한 교역품 행이 없는 항목은 조회 맵에서 제외한다.
		if (!Row) continue;
		// 품목별 기본 생산량 출력 맵의 Key, Row: 목록이나 집합에 항목을 추가한다.
		OutBaseProduction.Add(Pair.Key, Row->BaseProduction);
		// 품목별 최대 재고 출력 맵의 Key, Row: 목록이나 집합에 항목을 추가한다.
		OutMaxStock.Add(Pair.Key, Row->MaxStock);
	// 상인 재입고용 생산량·최대 재고 조회 맵을 구성하는 처리 범위를 마친다.
	}
// 상인 재입고용 생산량·최대 재고 조회 맵을 구성하는 처리 범위를 마친다.
}

// 거래 경험치를 반영하고 레벨 변경을 통지하는 함수의 구현을 정의한다.
void UStarizonGameInstance::AddMerchantExp(int32 Amount)
// 거래 경험치를 반영하고 레벨 변경을 통지하는 처리 범위를 시작한다.
{
	// 추가할 경험치가 0 이하이면 성장 상태를 변경하지 않는다.
	if (Amount <= 0) return;
	// 경험치 반영 전 레벨을 상인 레벨로 설정한다.
	const int32 OldLevel = MerchantLevel;
	// 누적 경험치에 따라 연속 레벨 상승을 처리하는 처리를 호출한다.
	ApplyExp(MerchantLevel, MerchantExp, Amount);
	// 경험치 반영으로 상인 레벨이 바뀐 경우에만 레벨 변경을 알린다.
	if (MerchantLevel != OldLevel)
	// 거래 경험치를 반영하고 레벨 변경을 통지하는 처리 범위를 시작한다.
	{
		// 성장 레벨 변경 알림: 구독자에게 상태 변경이나 처리 결과를 통지한다.
		OnPlayerLevelChanged.Broadcast();
	// 거래 경험치를 반영하고 레벨 변경을 통지하는 처리 범위를 마친다.
	}
// 거래 경험치를 반영하고 레벨 변경을 통지하는 처리 범위를 마친다.
}

// 전투 경험치를 반영하고 레벨 변경을 통지하는 함수의 구현을 정의한다.
void UStarizonGameInstance::AddCombatExp(int32 Amount)
// 전투 경험치를 반영하고 레벨 변경을 통지하는 처리 범위를 시작한다.
{
	// 추가할 경험치가 0 이하이면 성장 상태를 변경하지 않는다.
	if (Amount <= 0) return;
	// 경험치 반영 전 레벨을 전투 레벨로 설정한다.
	const int32 OldLevel = CombatLevel;
	// 누적 경험치에 따라 연속 레벨 상승을 처리하는 처리를 호출한다.
	ApplyExp(CombatLevel, CombatExp, Amount);
	// 경험치 반영으로 전투 레벨이 바뀐 경우에만 레벨 변경을 알린다.
	if (CombatLevel != OldLevel)
	// 전투 경험치를 반영하고 레벨 변경을 통지하는 처리 범위를 시작한다.
	{
		// 성장 레벨 변경 알림: 구독자에게 상태 변경이나 처리 결과를 통지한다.
		OnPlayerLevelChanged.Broadcast();
	// 전투 경험치를 반영하고 레벨 변경을 통지하는 처리 범위를 마친다.
	}
// 전투 경험치를 반영하고 레벨 변경을 통지하는 처리 범위를 마친다.
}

// 최근 항구를 갱신하고 진행 저장을 요청하는 함수의 구현을 정의한다.
void UStarizonGameInstance::SetLastPort(FName PortID)
// 최근 항구를 갱신하고 진행 저장을 요청하는 처리 범위를 시작한다.
{
	// 저장 항구 복원을 기다리는 동안에는 최근 입항 위치를 덮어쓰지 않는다.
	if (bPendingPortRestore) return;
	// 마지막 입항 항구 식별자를 이 항구의 고유 식별자로 설정한다.
	LastPortID = PortID;
	// 자동저장 트리거: 입항 이벤트에 저장 결합 (기획서 6.7 노트 — "한 줄만 추가")
	// 현재 진행을 미저장 상태로 표시하고 저장을 시도하는 처리를 호출한다.
	SaveToSlot();

// 최근 항구를 갱신하고 진행 저장을 요청하는 처리 범위를 마친다.
}
// === 세이브 / 로드 ===
// 현재 월드가 진행 저장이 허용된 플레이 맵인지 확인하는 함수의 구현을 정의한다.
bool UStarizonGameInstance::IsGameplaySaveWorld() const
// 현재 월드가 진행 저장이 허용된 플레이 맵인지 확인하는 처리 범위를 시작한다.
{
	// 현재 월드에 필요한 객체나 조회 결과를 확보한다.
	const UWorld* World = GetWorld();
	// LV_World는 메뉴이므로 지정된 플레이 맵에서만 진행 상태를 저장한다.
	// World && World->IsGameWorld() && !World->bIsTearingDown &&을 호출자에게 반환한다.
	return World && World->IsGameWorld() && !World->bIsTearingDown &&
		// PIE 접두어를 제외한 레벨 이름이 지정 플레이 맵인지 확인한다.
		UGameplayStatics::GetCurrentLevelName(World, true) == TEXT("LV_MainMap") &&
		// 플레이어 함선 격침(패배) 후에는 이어하기로 다시 불러올 때까지 진행 저장을 막는다.
		!(World->GetSubsystem<UNavalCombatSubsystem>() && World->GetSubsystem<UNavalCombatSubsystem>()->IsPlayerDefeated());
// 현재 월드가 진행 저장이 허용된 플레이 맵인지 확인하는 처리 범위를 마친다.
}

// 유효한 플레이 중 인벤토리 변경을 미저장 상태로 표시하는 함수의 구현을 정의한다.
void UStarizonGameInstance::HandleInventoryChanged()
// 유효한 플레이 중 인벤토리 변경을 미저장 상태로 표시하는 처리 범위를 시작한다.
{
	// 저장 데이터를 적용하거나 종료하는 중이거나 플레이용 저장 맵이 아니면 변경을 기록하지 않는다.
	if (bApplyingSaveData || bShuttingDown || !IsGameplaySaveWorld()) return;
	// 미저장 진행 여부를 참으로 설정한다.
	bSaveDirty = true;
	// 조건이 허용될 때 다음 틱의 통합 저장을 예약하는 처리를 호출한다.
	QueueInventorySave();
// 유효한 플레이 중 인벤토리 변경을 미저장 상태로 표시하는 처리 범위를 마친다.
}

// 동기 진행 갱신 구간의 중첩 깊이를 증가하는 함수의 구현을 정의한다.
void UStarizonGameInstance::BeginProgressUpdate()
// 동기 진행 갱신 구간의 중첩 깊이를 증가하는 처리 범위를 시작한다.
{
	// 진행 갱신 구간의 중첩 깊이를 1 증가시킨다.
	++ProgressUpdateDepth;
// 동기 진행 갱신 구간의 중첩 깊이를 증가하는 처리 범위를 마친다.
}

// 동기 진행 갱신 종료 후 최외곽에서 저장을 시도하는 함수의 구현을 정의한다.
void UStarizonGameInstance::EndProgressUpdate()
// 동기 진행 갱신 종료 후 최외곽에서 저장을 시도하는 처리 범위를 시작한다.
{
	// 시작하지 않은 갱신 구간을 종료하려 하면 짝 불일치를 진단하고 종료 처리를 중단한다.
	if (!ensureMsgf(ProgressUpdateDepth > 0, TEXT("Unbalanced progress update"))) return;
	// 진행 갱신 구간의 중첩 깊이를 1 감소시킨다.
	--ProgressUpdateDepth;
	// 중첩된 진행 갱신을 모두 마쳤고 미저장 변경이 있으면 완성된 상태를 저장한다.
	if (ProgressUpdateDepth == 0 && bSaveDirty)
	// 동기 진행 갱신 종료 후 최외곽에서 저장을 시도하는 처리 범위를 시작한다.
	{
		// 현재 진행 상태를 하나의 저장 객체로 기록하는 처리를 호출한다.
		TrySavePendingProgress();
	// 동기 진행 갱신 종료 후 최외곽에서 저장을 시도하는 처리 범위를 마친다.
	}
// 동기 진행 갱신 종료 후 최외곽에서 저장을 시도하는 처리 범위를 마친다.
}

// 캐시된 상인 재고와 마지막 보충 날짜를 복원하는 함수의 구현을 정의한다.
bool UStarizonGameInstance::RestoreMerchantStock(FName MerchantID, FMerchantInventory& OutInventory,
	// 복원할 마지막 보충 날짜 출력값을 보관할 변수를 선언한다.
	int32& OutRestockDay) const
// 캐시된 상인 재고와 마지막 보충 날짜를 복원하는 처리 범위를 시작한다.
{
	// 상인 재고 캐시 항목을 식별자에 해당하는 조회 결과로 설정한다.
	const FMerchantStockSaveData* Saved = MerchantStockCache.Find(MerchantID);
	// 해당 상인의 재고 캐시가 없으면 복원할 기록이 없다고 반환한다.
	if (!Saved) return false;
	// 복원할 상인 재고 출력값을 상인 재고 캐시 항목의 아이템 보유 목록으로 설정한다.
	OutInventory = Saved->Inventory;
	// 복원할 마지막 보충 날짜 출력값을 상인 재고 캐시 항목의 마지막 재고 보충 날짜로 설정한다.
	OutRestockDay = Saved->LastRestockDay;
	// 참을 호출자에게 반환한다.
	return true;
// 캐시된 상인 재고와 마지막 보충 날짜를 복원하는 처리 범위를 마친다.
}

// 변경된 상인 재고를 캐시에 기록하고 저장을 예약하는 함수의 구현을 정의한다.
void UStarizonGameInstance::RecordMerchantStock(FName MerchantID, const FMerchantInventory& Inventory,
	// 마지막 재고 보충 날짜를 이 함수의 입력 또는 출력 인자로 선언한다.
	int32 LastRestockDay)
// 변경된 상인 재고를 캐시에 기록하고 저장을 예약하는 처리 범위를 시작한다.
{
	// 항구 배치 대기 중 재고 복원과 캐시는 허용하지만 저장 예약 단계에서 디스크 기록을 막는다.
	// 상인 식별자가 없거나 저장 적용·종료 중이거나 플레이용 맵이 아니면 재고 캐시를 갱신하지 않는다.
	if (MerchantID.IsNone() || bApplyingSaveData || bShuttingDown || !IsGameplaySaveWorld()) return;
	// 상인 재고 캐시 항목을 기존 캐시에서 찾거나 새 항목으로 확보한다.
	FMerchantStockSaveData& Saved = MerchantStockCache.FindOrAdd(MerchantID);
	// 상인 재고 캐시 항목의 아이템 보유 목록을 아이템 보유 목록으로 설정한다.
	Saved.Inventory = Inventory;
	// 상인 재고 캐시 항목의 마지막 재고 보충 날짜를 마지막 재고 보충 날짜로 설정한다.
	Saved.LastRestockDay = LastRestockDay;
	// 미저장 진행 여부를 참으로 설정한다.
	bSaveDirty = true;
	// 조건이 허용될 때 다음 틱의 통합 저장을 예약하는 처리를 호출한다.
	QueueInventorySave();
// 변경된 상인 재고를 캐시에 기록하고 저장을 예약하는 처리 범위를 마친다.
}

// 인벤토리 밖의 진행 변경을 저장 대상으로 표시하는 함수의 구현을 정의한다.
void UStarizonGameInstance::MarkProgressDirty()
{
	// 저장 데이터를 적용하거나 종료하는 중이거나 플레이용 저장 맵이 아니면 변경을 기록하지 않는다.
	if (bApplyingSaveData || bShuttingDown || !IsGameplaySaveWorld()) return;
	// 미저장 진행 여부를 참으로 설정한다.
	bSaveDirty = true;
	// 조건이 허용될 때 다음 틱의 통합 저장을 예약하는 처리를 호출한다.
	QueueInventorySave();
}

// 인벤토리 저장 예약과 월드 참조를 해제하는 함수의 구현을 정의한다.
void UStarizonGameInstance::ClearInventorySaveTimer()
// 인벤토리 저장 예약과 월드 참조를 해제하는 처리 범위를 시작한다.
{
	// 저장 예약을 만든 월드가 아직 남아 있으면 그 월드의 예약을 취소한다.
	if (UWorld* World = InventorySaveWorld.Get())
	// 인벤토리 저장 예약과 월드 참조를 해제하는 처리 범위를 시작한다.
	{
		// 현재 월드: 예약된 타이머를 취소한다.
		World->GetTimerManager().ClearTimer(InventorySaveTimer);
	// 인벤토리 저장 예약과 월드 참조를 해제하는 처리 범위를 마친다.
	}
	// 인벤토리 저장 예약 핸들: 더 이상 예약을 가리키지 않도록 핸들을 무효화한다.
	InventorySaveTimer.Invalidate();
	// 저장 예약이 속한 월드의 약한 참조: 보관 중인 값이나 참조를 비운다.
	InventorySaveWorld.Reset();
// 인벤토리 저장 예약과 월드 참조를 해제하는 처리 범위를 마친다.
}

// 조건이 허용될 때 다음 틱의 통합 저장을 예약하는 함수의 구현을 정의한다.
void UStarizonGameInstance::QueueInventorySave()
// 조건이 허용될 때 다음 틱의 통합 저장을 예약하는 처리 범위를 시작한다.
{
	// 변경 사항이 없거나 저장 적용·종료·기록 중이면 새 저장 예약을 막는다.
	if (!bSaveDirty || bApplyingSaveData || bShuttingDown || bWritingProgressSave ||
		// 항구 복원 중이거나 갱신 트랜잭션 안이거나 저장 대상 맵이 아니면 예약을 막는다.
		bPendingPortRestore || ProgressUpdateDepth > 0 || !IsGameplaySaveWorld())
	// 조건이 허용될 때 다음 틱의 통합 저장을 예약하는 처리 범위를 시작한다.
	{
		// 조건이 허용될 때 다음 틱의 통합 저장을 예약하는 작업을 이 지점에서 종료한다.
		return;
	// 조건이 허용될 때 다음 틱의 통합 저장을 예약하는 처리 범위를 마친다.
	}

	// 현재 월드에 필요한 객체나 조회 결과를 확보한다.
	UWorld* World = GetWorld();
	// 기존 저장 예약이 다른 월드에 속하면 먼저 취소한다.
	if (InventorySaveWorld.Get() != World) ClearInventorySaveTimer();
	// 이미 예약된 저장이 없는 경우에만 다음 틱 저장을 새로 예약한다.
	if (!InventorySaveTimer.IsValid())
	// 조건이 허용될 때 다음 틱의 통합 저장을 예약하는 처리 범위를 시작한다.
	{
		// 저장 예약이 속한 월드의 약한 참조를 현재 월드로 설정한다.
		InventorySaveWorld = World;
		// 동기적으로 연속 발생하는 인벤토리와 UI 알림을 하나의 완성된 저장 상태로 묶는다.
		// 다음 틱의 인벤토리 저장 예약 핸들을 보관한다.
		InventorySaveTimer = World->GetTimerManager().SetTimerForNextTick(this,
			// 다음 틱에 미저장 진행을 기록할 콜백을 지정한다.
			&UStarizonGameInstance::FlushPendingInventorySave);
	// 조건이 허용될 때 다음 틱의 통합 저장을 예약하는 처리 범위를 마친다.
	}
// 조건이 허용될 때 다음 틱의 통합 저장을 예약하는 처리 범위를 마친다.
}

// 예약된 저장이 같은 월드의 것인지 확인하고 실행하는 함수의 구현을 정의한다.
void UStarizonGameInstance::FlushPendingInventorySave()
// 예약된 저장이 같은 월드의 것인지 확인하고 실행하는 처리 범위를 시작한다.
{
	// 저장 예약을 만들었던 월드가 현재 월드와 같은지 기록한다.
	const bool bSameWorld = InventorySaveWorld.Get() == GetWorld();
	// 인벤토리 저장 예약과 월드 참조를 해제하는 처리를 호출한다.
	ClearInventorySaveTimer();
	// 저장을 예약한 월드와 현재 월드가 같을 때만 진행 상태 기록을 시도한다.
	if (bSameWorld) TrySavePendingProgress();
// 예약된 저장이 같은 월드의 것인지 확인하고 실행하는 처리 범위를 마친다.
}

// 현재 진행을 미저장 상태로 표시하고 저장을 시도하는 함수의 구현을 정의한다.
void UStarizonGameInstance::SaveToSlot()
// 현재 진행을 미저장 상태로 표시하고 저장을 시도하는 처리 범위를 시작한다.
{
	// 불러오기·초기화 알림과 로비 기본값이 새 저장 데이터로 기록되지 않게 한다.
	// 저장 데이터를 적용하거나 종료하는 중이거나 플레이용 저장 맵이 아니면 변경을 기록하지 않는다.
	if (bApplyingSaveData || bShuttingDown || !IsGameplaySaveWorld()) return;
	// 미저장 진행 여부를 참으로 설정한다.
	bSaveDirty = true;
	// 현재 진행 상태를 하나의 저장 객체로 기록하는 처리를 호출한다.
	TrySavePendingProgress();
// 현재 진행을 미저장 상태로 표시하고 저장을 시도하는 처리 범위를 마친다.
}

// 미저장 진행의 기록을 다시 시도하는 함수의 구현을 정의한다.
bool UStarizonGameInstance::RetryPendingSave()
// 미저장 진행의 기록을 다시 시도하는 처리 범위를 시작한다.
{
	// 현재 진행 상태를 하나의 저장 객체로 기록한 결과를 호출자에게 반환한다.
	return TrySavePendingProgress();
// 미저장 진행의 기록을 다시 시도하는 처리 범위를 마친다.
}

// 저장 오류를 보존하고 로그·플레이어·UI에 통지하는 함수의 구현을 정의한다.
void UStarizonGameInstance::ReportProgressSaveFailure(const FString& FailReason)
// 저장 오류를 보존하고 로그·플레이어·UI에 통지하는 처리 범위를 시작한다.
{
	// 실행 중 상태와 미저장 표시를 유지하여 이후 변경이나 재시도에서 다시 기록한다.
	// 최근 진행 저장 오류를 실패 사유 출력 문자열로 설정한다.
	ProgressSaveError = FailReason;
	// 저장 오류를 보존하고 로그·플레이어·UI에 통지하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
	UE_LOG(LogTemp, Error, TEXT("[Save] %s Unsaved progress retained; retry required."), *FailReason);
	// 첫 플레이어 컨트롤러가 있으면 저장 실패 메시지를 화면에 전달한다.
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	// 저장 오류를 보존하고 로그·플레이어·UI에 통지하는 처리 범위를 시작한다.
	{
		// 플레이어 컨트롤러: 플레이어 화면에 메시지를 전달한다.
		PC->ClientMessage(FailReason);
	// 저장 오류를 보존하고 로그·플레이어·UI에 통지하는 처리 범위를 마친다.
	}
	// 진행 저장 실패 알림: 구독자에게 상태 변경이나 처리 결과를 통지한다.
	OnProgressSaveFailed.Broadcast(FailReason);
// 저장 오류를 보존하고 로그·플레이어·UI에 통지하는 처리 범위를 마친다.
}

// 현재 진행 상태를 하나의 저장 객체로 기록하는 함수의 구현을 정의한다.
bool UStarizonGameInstance::TrySavePendingProgress()
// 현재 진행 상태를 하나의 저장 객체로 기록하는 처리 범위를 시작한다.
{
	// 저장할 변경 사항이 없으면 이미 저장된 상태로 보고 성공을 반환한다.
	if (!bSaveDirty) return true;
	// 저장 적용·종료·기록 중이거나 진행 갱신이 아직 끝나지 않았으면 저장을 보류한다.
	if (bApplyingSaveData || bShuttingDown || bWritingProgressSave || ProgressUpdateDepth > 0 ||
		// 항구 복원 대기 또는 저장 대상 맵 불일치도 저장 차단 조건에 포함한다.
		bPendingPortRestore || !IsGameplaySaveWorld())
	// 현재 진행 상태를 하나의 저장 객체로 기록하는 처리 범위를 시작한다.
	{
		// 거짓을 호출자에게 반환한다.
		return false;
	// 현재 진행 상태를 하나의 저장 객체로 기록하는 처리 범위를 마친다.
	}
	// 월드의 플레이 시작 처리가 아직 끝나지 않았으면 저장을 다음 틱으로 미룬다.
	if (!GetWorld()->HasBegunPlay())
	// 현재 진행 상태를 하나의 저장 객체로 기록하는 처리 범위를 시작한다.
	{
		// 조건이 허용될 때 다음 틱의 통합 저장을 예약하는 처리를 호출한다.
		QueueInventorySave();
		// 거짓을 호출자에게 반환한다.
		return false;
	// 현재 진행 상태를 하나의 저장 객체로 기록하는 처리 범위를 마친다.
	}

	// 인벤토리 저장 예약과 월드 참조를 해제하는 처리를 호출한다.
	ClearInventorySaveTimer();
	// 이 범위 동안 저장 파일 기록 중 여부를 설정하고 종료 시 이전 값으로 되돌린다.
	const TGuardValue<bool> WritingGuard(bWritingProgressSave, true);
	// 플레이어 인벤토리 서브시스템에 필요한 객체나 조회 결과를 확보한다.
	UInventorySubsystem* Inv = GetSubsystem<UInventorySubsystem>();
	// 게임 시간 서브시스템에 필요한 객체나 조회 결과를 확보한다.
	UWorldTimeSubsystem* Time = GetSubsystem<UWorldTimeSubsystem>();
	// 인벤토리나 시간 서브시스템이 없으면 저장 실패를 처리한다.
	if (!Inv || !Time)
	// 현재 진행 상태를 하나의 저장 객체로 기록하는 처리 범위를 시작한다.
	{
		// 저장 오류를 보존하고 로그·플레이어·UI에 통지하는 처리를 호출한다.
		ReportProgressSaveFailure(TEXT("저장에 필요한 시스템을 찾지 못했습니다. 다시 시도해 주세요."));
		// 거짓을 호출자에게 반환한다.
		return false;
	// 현재 진행 상태를 하나의 저장 객체로 기록하는 처리 범위를 마친다.
	}
	// 진행 상태 저장 객체에 필요한 객체나 조회 결과를 확보한다.
	USaveGameStarizon* SaveObj = Cast<USaveGameStarizon>(
		// 프로젝트 저장 타입으로 새 SaveGame 객체를 생성해 변환한다.
		UGameplayStatics::CreateSaveGameObject(USaveGameStarizon::StaticClass()));
	// 유효한 저장 객체를 얻지 못하면 저장 또는 불러오기 실패를 처리한다.
	if (!SaveObj)
	// 현재 진행 상태를 하나의 저장 객체로 기록하는 처리 범위를 시작한다.
	{
		// 저장 오류를 보존하고 로그·플레이어·UI에 통지하는 처리를 호출한다.
		ReportProgressSaveFailure(TEXT("저장 데이터를 준비하지 못했습니다. 다시 시도해 주세요."));
		// 거짓을 호출자에게 반환한다.
		return false;
	// 현재 진행 상태를 하나의 저장 객체로 기록하는 처리 범위를 마친다.
	}

	// 진행 상태 저장 객체의 저장할 게임 날짜를 현재 게임 날짜를 조회한 결과로 설정한다.
	SaveObj->CurrentGameDay = Time->GetCurrentDay();
	// 진행 상태 저장 객체의 상인 레벨을 상인 레벨로 설정한다.
	SaveObj->MerchantLevel = MerchantLevel;
	// 진행 상태 저장 객체의 상인 경험치를 상인 경험치로 설정한다.
	SaveObj->MerchantExp = MerchantExp;
	// 진행 상태 저장 객체의 전투 레벨을 전투 레벨로 설정한다.
	SaveObj->CombatLevel = CombatLevel;
	// 진행 상태 저장 객체의 전투 경험치를 전투 경험치로 설정한다.
	SaveObj->CombatExp = CombatExp;
	// 진행 상태 저장 객체의 마지막 입항 항구 식별자를 마지막 입항 항구 식별자로 설정한다.
	SaveObj->LastPortID = LastPortID;
	// 진행 상태 저장 객체의 아이템 보유 목록을 GetAllItems 호출한 결과로 설정한다.
	SaveObj->Inventory = Inv->GetAllItems();
	// 진행 상태 저장 객체의 수락한 활성 의뢰 목록을 수락한 활성 의뢰 목록으로 설정한다.
	SaveObj->ActiveQuests = ActiveQuests;
	// 진행 상태 저장 객체의 상인별 저장 재고를 상인별 재고 저장 캐시로 설정한다.
	SaveObj->MerchantStocks = MerchantStockCache;
	// 메인 퀘스트 관리자가 있으면 메인 퀘스트 진행을 함께 기록한다.
	if (const UMainQuestManager* MainQuest = GetSubsystem<UMainQuestManager>())
	{
		// 진행 상태 저장 객체에 메인 퀘스트 단계·국면·진행 수를 기록한다.
		SaveObj->MainQuest = MainQuest->ExportSaveData();
	}

	// 저장 파일을 사용할 로컬 사용자 번호를 지정한다.
	// 슬롯 파일에 진행 상태를 기록하지 못하면 미저장 표시를 유지하고 오류를 알린다.
	if (!UGameplayStatics::SaveGameToSlot(SaveObj, SaveSlotName,               0))
	// 현재 진행 상태를 하나의 저장 객체로 기록하는 처리 범위를 시작한다.
	{
		// 저장 오류를 보존하고 로그·플레이어·UI에 통지하는 처리를 호출한다.
		ReportProgressSaveFailure(TEXT("진행 상황을 저장하지 못했습니다. 저장 공간과 파일 권한을 확인한 뒤 다시 시도해 주세요."));
		// 거짓을 호출자에게 반환한다.
		return false;
	// 현재 진행 상태를 하나의 저장 객체로 기록하는 처리 범위를 마친다.
	}

	// 미저장 진행 여부를 거짓으로 설정한다.
	bSaveDirty = false;
	// 최근 진행 저장 오류: 기존 문자열 또는 목록 내용을 비운다.
	ProgressSaveError.Empty();
	// 저장 결과 로그용 인벤토리 요약을 보관할 변수를 선언한다.
	FString InventorySummary;
	// 진행 상태 저장 객체의 아이템 보유 목록의 각 항목을 차례로 처리한다.
	for (const FItemSlot& Slot : SaveObj->Inventory)
	// 현재 진행 상태를 하나의 저장 객체로 기록하는 처리 범위를 시작한다.
	{
		// 인벤토리 요약에 앞선 항목이 있으면 다음 항목 앞에 쉼표를 넣는다.
		if (!InventorySummary.IsEmpty()) InventorySummary += TEXT(", ");
		// 저장 결과 로그용 인벤토리 요약에 형식 문자열과 인자로 만든 내용을 이어 붙인다.
		InventorySummary += FString::Printf(TEXT("%s x%d"), *Slot.ItemID.ToString(), Slot.Quantity);
	// 현재 진행 상태를 하나의 저장 객체로 기록하는 처리 범위를 마친다.
	}
	// 현재 진행 상태를 하나의 저장 객체로 기록하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
	UE_LOG(LogTemp, Log, TEXT("[Save] Saved Slot=%s Port=%s Inventory=[%s] ActiveQuests=%d."),
		// 저장 슬롯·최근 항구·인벤토리 요약·활성 의뢰 수를 성공 로그에 넣는다.
		*SaveSlotName, *LastPortID.ToString(), *InventorySummary, SaveObj->ActiveQuests.Num());
	// 진행 상태 저장 객체의 상인별 저장 재고의 각 항목을 차례로 처리한다.
	for (const auto& Merchant : SaveObj->MerchantStocks)
	// 현재 진행 상태를 하나의 저장 객체로 기록하는 처리 범위를 시작한다.
	{
		// 저장 결과 로그용 상인 재고 요약을 보관할 변수를 선언한다.
		FString StockSummary;
		// Merchant의 ItemStock의 각 항목을 차례로 처리한다.
		for (const auto& Item : Merchant.Value.Inventory.ItemStock)
		// 현재 진행 상태를 하나의 저장 객체로 기록하는 처리 범위를 시작한다.
		{
			// 상인 재고 요약에 앞선 항목이 있으면 다음 항목 앞에 쉼표를 넣는다.
			if (!StockSummary.IsEmpty()) StockSummary += TEXT(", ");
			// 저장 결과 로그용 상인 재고 요약에 형식 문자열과 인자로 만든 내용을 이어 붙인다.
			StockSummary += FString::Printf(TEXT("%s=%d"), *Item.Key.ToString(), Item.Value);
		// 현재 진행 상태를 하나의 저장 객체로 기록하는 처리 범위를 마친다.
		}
		// 현재 진행 상태를 하나의 저장 객체로 기록하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
		UE_LOG(LogTemp, Log, TEXT("[MerchantStock] Saved Merchant=%s Day=%d Stock=[%s]."),
			// 상인 식별자·마지막 재고 보충 날짜·재고 요약을 저장 로그에 넣는다.
			*Merchant.Key.ToString(), Merchant.Value.LastRestockDay, *StockSummary);
	// 현재 진행 상태를 하나의 저장 객체로 기록하는 처리 범위를 마친다.
	}
	// 참을 호출자에게 반환한다.
	return true;
// 현재 진행 상태를 하나의 저장 객체로 기록하는 처리 범위를 마친다.
}

// 저장 파일의 진행·재고를 적용하고 다음 맵의 항구 복원을 준비하는 함수의 구현을 정의한다.
bool UStarizonGameInstance::LoadFromSlot()
// 저장 파일의 진행·재고를 적용하고 다음 맵의 항구 복원을 준비하는 처리 범위를 시작한다.
{
	// 진행 갱신이나 저장 기록·적용·종료가 진행 중이면 현재 상태를 다른 저장 상태로 바꾸지 않는다.
	if (ProgressUpdateDepth > 0 || bWritingProgressSave || bApplyingSaveData || bShuttingDown)
	// 저장 파일의 진행·재고를 적용하고 다음 맵의 항구 복원을 준비하는 처리 범위를 시작한다.
	{
		// 저장 파일의 진행·재고를 적용하고 다음 맵의 항구 복원을 준비하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
		UE_LOG(LogTemp, Warning, TEXT("[Save] Load blocked during progress update."));
		// 거짓을 호출자에게 반환한다.
		return false;
	// 저장 파일의 진행·재고를 적용하고 다음 맵의 항구 복원을 준비하는 처리 범위를 마친다.
	}
	// 이 범위 동안 저장 데이터 적용 중 여부를 설정하고 종료 시 이전 값으로 되돌린다.
	const TGuardValue<bool> ApplyingGuard(bApplyingSaveData, true);
	// 진행 상태 저장 객체에 필요한 객체나 조회 결과를 확보한다.
	USaveGameStarizon* SaveObj = Cast<USaveGameStarizon>(
		// 저장 파일을 사용할 로컬 사용자 번호를 지정한다.
		// 저장 파일의 진행·재고를 적용하고 다음 맵의 항구 복원을 준비하는 호출에 UGameplayStatics::LoadGameFromSlot(SaveSlotName,               0)) 인자를 전달한다.
		UGameplayStatics::LoadGameFromSlot(SaveSlotName,               0));
	// 유효한 저장 객체를 얻지 못하면 저장 또는 불러오기 실패를 처리한다.
	if (!SaveObj)
	// 저장 파일의 진행·재고를 적용하고 다음 맵의 항구 복원을 준비하는 처리 범위를 시작한다.
	{
		// 저장 파일의 진행·재고를 적용하고 다음 맵의 항구 복원을 준비하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
		UE_LOG(LogTemp, Warning, TEXT("[Save] Could not load Slot=%s."), *SaveSlotName);
		// 거짓을 호출자에게 반환한다.
		return false;
	// 저장 파일의 진행·재고를 적용하고 다음 맵의 항구 복원을 준비하는 처리 범위를 마친다.
	}
	// 게임 시간 서브시스템에 필요한 객체나 조회 결과를 확보한다.
	UWorldTimeSubsystem* Time = GetSubsystem<UWorldTimeSubsystem>();
	// 플레이어 인벤토리 서브시스템에 필요한 객체나 조회 결과를 확보한다.
	UInventorySubsystem* Inv = GetSubsystem<UInventorySubsystem>();
	// 시간이나 인벤토리 서브시스템이 없으면 저장 상태 적용을 중단하고 실패를 반환한다.
	if (!Time || !Inv) return false;

	// 저장 상태 적용과 UI 알림 전에 이전 월드의 예약 요청을 취소한다.
	// 인벤토리 저장 예약과 월드 참조를 해제하는 처리를 호출한다.
	ClearInventorySaveTimer();
	// 미저장 진행 여부를 거짓으로 설정한다.
	bSaveDirty = false;
	// 최근 진행 저장 오류: 기존 문자열 또는 목록 내용을 비운다.
	ProgressSaveError.Empty();
	// 인벤토리·UI 알림 전에 복원 보호를 설정하며 실제 배치는 다음 OpenLevel 이후에 수행한다.
	// 항구 복원 타이머와 월드 참조를 정리하는 처리를 호출한다.
	ClearPortRestoreTimer();
	// 복원 대상 항구 식별자를 진행 상태 저장 객체의 마지막 입항 항구 식별자로 설정한다.
	PendingPortID = SaveObj->LastPortID;
	// 저장 항구 복원 대기 여부를 IsNone 호출한 결과 조건이 성립하지 않음으로 설정한다.
	bPendingPortRestore = !PendingPortID.IsNone();
	// 항구 복원 오류: 기존 문자열 또는 목록 내용을 비운다.
	PortRestoreError.Empty();
	// 게임 날짜를 지정하고 분 누적을 초기화하는 처리를 호출한다.
	Time->SetCurrentDay(SaveObj->CurrentGameDay);
	// 상인 레벨을 진행 상태 저장 객체의 상인 레벨로 설정한다.
	MerchantLevel = SaveObj->MerchantLevel;
	// 상인 경험치를 진행 상태 저장 객체의 상인 경험치로 설정한다.
	MerchantExp = SaveObj->MerchantExp;
	// 전투 레벨을 진행 상태 저장 객체의 전투 레벨로 설정한다.
	CombatLevel = SaveObj->CombatLevel;
	// 전투 경험치를 진행 상태 저장 객체의 전투 경험치로 설정한다.
	CombatExp = SaveObj->CombatExp;
	// 마지막 입항 항구 식별자를 진행 상태 저장 객체의 마지막 입항 항구 식별자로 설정한다.
	LastPortID = SaveObj->LastPortID;
	// 수락한 활성 의뢰 목록을 진행 상태 저장 객체의 수락한 활성 의뢰 목록으로 설정한다.
	ActiveQuests = SaveObj->ActiveQuests;
	// 상인별 재고 저장 캐시를 진행 상태 저장 객체의 상인별 저장 재고로 설정한다.
	MerchantStockCache = SaveObj->MerchantStocks;
	// 상인 재고 기록이 없는 과거 저장이면 배치 기본 재고를 사용할 수 있음을 로그로 안내한다.
	if (MerchantStockCache.IsEmpty())
	// 저장 파일의 진행·재고를 적용하고 다음 맵의 항구 복원을 준비하는 처리 범위를 시작한다.
	{
		// 저장 파일의 진행·재고를 적용하고 다음 맵의 항구 복원을 준비하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
		UE_LOG(LogTemp, Warning, TEXT("[MerchantStock] No stock records in save; placed defaults will be used for missing merchants."));
	// 저장 파일의 진행·재고를 적용하고 다음 맵의 항구 복원을 준비하는 처리 범위를 마친다.
	}
	// 인벤토리 알림이 메인 퀘스트 보유 조건을 검사하므로 인벤토리 교체 전에 메인 퀘스트 진행을 복원한다.
	if (UMainQuestManager* MainQuest = GetSubsystem<UMainQuestManager>())
	{
		// 저장된 메인 퀘스트 단계·국면·진행 수를 적용한다.
		MainQuest->ImportSaveData(SaveObj->MainQuest);
	}
	// 플레이어 인벤토리 서브시스템: 인벤토리 전체 목록을 지정된 상태로 교체한다.
	Inv->SetAllItems(SaveObj->Inventory);
	// 성장 레벨 변경 알림: 구독자에게 상태 변경이나 처리 결과를 통지한다.
	OnPlayerLevelChanged.Broadcast();
	// 저장 파일의 진행·재고를 적용하고 다음 맵의 항구 복원을 준비하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
	UE_LOG(LogTemp, Log, TEXT("[Save] Loaded Slot=%s Port=%s PendingPortRestore=%d. Open the play level next."),
		// 로드한 슬롯·항구·복원 대기 여부를 결과 로그에 넣는다.
		*SaveSlotName, *LastPortID.ToString(), bPendingPortRestore);
	// 참을 호출자에게 반환한다.
	return true;
// 저장 파일의 진행·재고를 적용하고 다음 맵의 항구 복원을 준비하는 처리 범위를 마친다.
}

// 진행 저장 슬롯의 존재 여부를 조회하는 함수의 구현을 정의한다.
bool UStarizonGameInstance::DoesSaveExist() const
// 진행 저장 슬롯의 존재 여부를 조회하는 처리 범위를 시작한다.
{
	// 저장 파일을 사용할 로컬 사용자 번호를 지정한다.
	// UGameplayStatics::DoesSaveGameExist(SaveSlotName,               0)을 호출자에게 반환한다.
	return UGameplayStatics::DoesSaveGameExist(SaveSlotName,               0);
// 진행 저장 슬롯의 존재 여부를 조회하는 처리 범위를 마친다.
}

// 저장 슬롯을 삭제하고 남은 저장 예약을 취소하는 함수의 구현을 정의한다.
void UStarizonGameInstance::ResetSaveData()
// 저장 슬롯을 삭제하고 남은 저장 예약을 취소하는 처리 범위를 시작한다.
{
	// 진행 갱신이나 저장 기록·적용·종료가 진행 중이면 저장 슬롯 삭제를 수행하지 않는다.
	if (ProgressUpdateDepth > 0 || bWritingProgressSave || bApplyingSaveData || bShuttingDown) return;
	// 저장 파일을 사용할 로컬 사용자 번호를 지정한다.
	// 슬롯이 원래 없거나 삭제에 성공했으면 남아 있는 저장 예약과 미저장 표시를 정리한다.
	if (!DoesSaveExist() || UGameplayStatics::DeleteGameInSlot(SaveSlotName,               0))
	// 저장 슬롯을 삭제하고 남은 저장 예약을 취소하는 처리 범위를 시작한다.
	{
		// 이전 저장 예약 때문에 의도적으로 삭제한 슬롯이 다시 생성되지 않게 한다.
		// 인벤토리 저장 예약과 월드 참조를 해제하는 처리를 호출한다.
		ClearInventorySaveTimer();
		// 미저장 진행 여부를 거짓으로 설정한다.
		bSaveDirty = false;
		// 최근 진행 저장 오류: 기존 문자열 또는 목록 내용을 비운다.
		ProgressSaveError.Empty();
	// 저장 슬롯을 삭제하고 남은 저장 예약을 취소하는 처리 범위를 마친다.
	}
// 저장 슬롯을 삭제하고 남은 저장 예약을 취소하는 처리 범위를 마친다.
}

// 기존 저장 삭제 성공 후 메모리 진행 상태를 새 게임 값으로 초기화하는 함수의 구현을 정의한다.
bool UStarizonGameInstance::PrepareNewGame(FString& FailReason)
// 기존 저장 삭제 성공 후 메모리 진행 상태를 새 게임 값으로 초기화하는 처리 범위를 시작한다.
{
	// 실패 사유 출력 문자열: 기존 문자열 또는 목록 내용을 비운다.
	FailReason.Empty();
	// 진행 갱신이나 저장 기록·적용·종료가 진행 중이면 현재 상태를 다른 저장 상태로 바꾸지 않는다.
	if (ProgressUpdateDepth > 0 || bWritingProgressSave || bApplyingSaveData || bShuttingDown)
	// 기존 저장 삭제 성공 후 메모리 진행 상태를 새 게임 값으로 초기화하는 처리 범위를 시작한다.
	{
		// 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
		FailReason = TEXT("진행 상황을 처리 중입니다. 잠시 뒤 새 게임을 시작해 주세요.");
		// 거짓을 호출자에게 반환한다.
		return false;
	// 기존 저장 삭제 성공 후 메모리 진행 상태를 새 게임 값으로 초기화하는 처리 범위를 마친다.
	}
	// 이 범위 동안 저장 데이터 적용 중 여부를 설정하고 종료 시 이전 값으로 되돌린다.
	const TGuardValue<bool> ApplyingGuard(bApplyingSaveData, true);

	// 삭제 후 일부만 초기화되는 상황을 피하도록 필요한 시스템부터 확인한다.
	// 플레이어 인벤토리 서브시스템에 필요한 객체나 조회 결과를 확보한다.
	UInventorySubsystem* Inv = GetSubsystem<UInventorySubsystem>();
	// 게임 시간 서브시스템에 필요한 객체나 조회 결과를 확보한다.
	UWorldTimeSubsystem* Time = GetSubsystem<UWorldTimeSubsystem>();
	// 메인 퀘스트 관리자에 필요한 객체나 조회 결과를 확보한다.
	UMainQuestManager* MainQuest = GetSubsystem<UMainQuestManager>();
	// 인벤토리·시간·메인 퀘스트 관리자 중 하나라도 없으면 새 게임 초기화를 중단한다.
	if (!Inv || !Time || !MainQuest)
	// 기존 저장 삭제 성공 후 메모리 진행 상태를 새 게임 값으로 초기화하는 처리 범위를 시작한다.
	{
		// 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
		FailReason = TEXT("새 게임에 필요한 시스템을 준비하지 못했습니다.");
		// 기존 저장 삭제 성공 후 메모리 진행 상태를 새 게임 값으로 초기화하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
		UE_LOG(LogTemp, Warning, TEXT("[NewGame] Prepare failed: missing subsystem (Inventory=%d Time=%d MainQuest=%d)."),
			// 새 게임 초기화에 필요한 세 서브시스템의 존재 여부를 오류 로그에 넣는다.
			Inv != nullptr, Time != nullptr, MainQuest != nullptr);
		// 거짓을 호출자에게 반환한다.
		return false;
	// 기존 저장 삭제 성공 후 메모리 진행 상태를 새 게임 값으로 초기화하는 처리 범위를 마친다.
	}

	// 파일이 없는 첫 실행은 정상이다. 기존 파일 삭제 실패 시 메모리는 유지한다.
	// 저장 파일을 사용할 로컬 사용자 번호를 지정한다.
	// 기존 저장이 있는데 삭제하지 못하면 진행 상태를 초기화하지 않고 실패를 반환한다.
	if (DoesSaveExist() && !UGameplayStatics::DeleteGameInSlot(SaveSlotName,               0))
	// 기존 저장 삭제 성공 후 메모리 진행 상태를 새 게임 값으로 초기화하는 처리 범위를 시작한다.
	{
		// 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
		FailReason = TEXT("기존 저장 데이터를 삭제하지 못했습니다. 새 게임을 시작할 수 없습니다.");
		// 기존 저장 삭제 성공 후 메모리 진행 상태를 새 게임 값으로 초기화하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
		UE_LOG(LogTemp, Warning, TEXT("[NewGame] Prepare failed: could not delete slot %s."), *SaveSlotName);
		// 거짓을 호출자에게 반환한다.
		return false;
	// 기존 저장 삭제 성공 후 메모리 진행 상태를 새 게임 값으로 초기화하는 처리 범위를 마친다.
	}

	// 인벤토리 저장 예약과 월드 참조를 해제하는 처리를 호출한다.
	ClearInventorySaveTimer();
	// 미저장 진행 여부를 거짓으로 설정한다.
	bSaveDirty = false;
	// 최근 진행 저장 오류: 기존 문자열 또는 목록 내용을 비운다.
	ProgressSaveError.Empty();
	// 항구 복원 타이머와 월드 참조를 정리하는 처리를 호출한다.
	ClearPortRestoreTimer();
	// 저장 항구 복원 대기 여부를 거짓으로 설정한다.
	bPendingPortRestore = false;
	// 복원 대상 항구 식별자를 지정된 식별자 없음으로 설정한다.
	PendingPortID = NAME_None;
	// 항구 복원 오류: 기존 문자열 또는 목록 내용을 비운다.
	PortRestoreError.Empty();
	// 상인 레벨을 1으로 설정한다.
	MerchantLevel = 1;
	// 상인 경험치를 0으로 설정한다.
	MerchantExp = 0;
	// 전투 레벨을 1으로 설정한다.
	CombatLevel = 1;
	// 전투 경험치를 0으로 설정한다.
	CombatExp = 0;
	// 마지막 입항 항구 식별자를 지정된 식별자 없음으로 설정한다.
	LastPortID = NAME_None;
	// 수락한 활성 의뢰 목록: 보관 중인 값이나 참조를 비운다.
	ActiveQuests.Reset();
	// 상인별 재고 저장 캐시: 보관 중인 값이나 참조를 비운다.
	MerchantStockCache.Reset();
	// 하루 중 경과 시간도 0으로 초기화. 날짜 진행 이벤트는 발생시키지 않는다.
	// 게임 날짜를 지정하고 분 누적을 초기화하는 처리를 호출한다.
	Time->SetCurrentDay(0);
	// 메인 퀘스트 단계·국면·진행 수를 처음 단계 시작 대기로 되돌린다.
	MainQuest->ResetProgress();

	// SetAllItems가 UI 알림을 보내므로 나머지 진행 상태를 모두 초기화한 뒤 호출한다.
	// 골드도 인벤토리 항목이다. 시작 지급량은 별도 기획 확정 전까지 빈 상태를 사용한다.
	// 플레이어 인벤토리 서브시스템: 인벤토리 전체 목록을 지정된 상태로 교체한다.
	Inv->SetAllItems(TArray<FItemSlot>{});
	// 성장 레벨 변경 알림: 구독자에게 상태 변경이나 처리 결과를 통지한다.
	OnPlayerLevelChanged.Broadcast();

	// 상인 재고/방문, 플레이어/함선은 다음 OpenLevel에서 새 월드의 기본 배치로 생성된다.
	// 기존 저장 삭제 성공 후 메모리 진행 상태를 새 게임 값으로 초기화하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
	UE_LOG(LogTemp, Log, TEXT("[NewGame] Prepared: inventory/quests cleared; Merchant=1/0 Combat=1/0 Day=0 Stage=0 LastPort=None. Open the play level next."));
	// 참을 호출자에게 반환한다.
	return true;
// 기존 저장 삭제 성공 후 메모리 진행 상태를 새 게임 값으로 초기화하는 처리 범위를 마친다.
}

// 누적 경험치에 따라 연속 레벨 상승을 처리하는 함수의 구현을 정의한다.
void UStarizonGameInstance::ApplyExp(int32& Level, int32& Exp, int32 Amount)
// 누적 경험치에 따라 연속 레벨 상승을 처리하는 처리 범위를 시작한다.
{
	// 누적 경험치에 반영할 수량을 더한다.
	Exp += Amount;
	// 레벨업 임계치
	// 누적 값이 기준 이상인 동안 누적 경험치에 따라 연속 레벨 상승을 처리를 반복한다.
	while (Exp >= 100 * Level)
	// 누적 경험치에 따라 연속 레벨 상승을 처리하는 처리 범위를 시작한다.
	{
		// 누적 경험치에 100 * Level을 뺀다.
		Exp -= 100 * Level;
		// 경험치를 적용할 현재 레벨을 1 증가시킨다.
		++Level;
	// 누적 경험치에 따라 연속 레벨 상승을 처리하는 처리 범위를 마친다.
	}
// 누적 경험치에 따라 연속 레벨 상승을 처리하는 처리 범위를 마친다.
}
// 수락 상태로 바꾼 의뢰를 활성 목록에 추가하는 함수의 구현을 정의한다.
void UStarizonGameInstance::AcceptQuest(const FQuestData& Quest)
// 수락 상태로 바꾼 의뢰를 활성 목록에 추가하는 처리 범위를 시작한다.
{
	// 복사
	// AcceptedQuest을 처리할 의뢰 데이터로 설정한다.
	FQuestData AcceptedQuest = Quest;
	// 상태 변경
	// AcceptedQuest의 의뢰 진행 상태를 EQuestState::Accepted으로 설정한다.
	AcceptedQuest.QuestState = EQuestState::Accepted;
	// 수락한 활성 의뢰 목록: 목록이나 집합에 항목을 추가한다.
	ActiveQuests.Add(AcceptedQuest);
// 수락 상태로 바꾼 의뢰를 활성 목록에 추가하는 처리 범위를 마친다.
}

// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 함수의 구현을 정의한다.
bool UStarizonGameInstance::TryCompleteQuest(FName MerchantID, FQuestData& OutCompletedQuest, FString& OutFailReason)
// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 처리 범위를 시작한다.
{
	// 완료된 의뢰의 출력 사본을 FQuestData{}으로 설정한다.
	OutCompletedQuest = FQuestData{};
	// 의뢰 완료·저장 적용·저장 기록·항구 복원·종료 중에는 의뢰 완료를 새로 시작하지 않는다.
	if (bCompletingQuest || bApplyingSaveData || bWritingProgressSave || bPendingPortRestore || bShuttingDown)
	// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 처리 범위를 시작한다.
	{
		// 의뢰 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
		OutFailReason = TEXT("진행 상황을 처리 중입니다. 잠시 뒤 다시 제출해 주세요.");
		// 거짓을 호출자에게 반환한다.
		return false;
	// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 처리 범위를 마친다.
	}
	// 이 범위 동안 의뢰 완료 처리 중 여부를 설정하고 종료 시 이전 값으로 되돌린다.
	const TGuardValue<bool> CompletionGuard(bCompletingQuest, true);
	// 동기 진행 갱신 구간의 중첩 깊이를 증가하는 처리를 호출한다.
	BeginProgressUpdate();
	// 이 범위를 어떤 경로로 나가도 진행 갱신 종료를 실행하도록 예약한다.
	ON_SCOPE_EXIT { EndProgressUpdate(); };

	// 플레이어 인벤토리 서브시스템에 필요한 객체나 조회 결과를 확보한다.
	UInventorySubsystem* Inv = GetSubsystem<UInventorySubsystem>();
	// 플레이어 인벤토리가 없으면 의뢰에 필요한 품목 거래를 진행할 수 없으므로 실패를 반환한다.
	if (!Inv)
	// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 처리 범위를 시작한다.
	{
		// 의뢰 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
		OutFailReason = TEXT("인벤토리 시스템을 찾을 수 없습니다.");
		// 거짓을 호출자에게 반환한다.
		return false;
	// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 처리 범위를 마친다.
	}

	// 완료 가능한 의뢰를 찾기 위해 활성 의뢰 인덱스를 순회한다.
	for (int32 i = 0; i < ActiveQuests.Num(); ++i)
	// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 처리 범위를 시작한다.
	{
		// 처리할 의뢰 데이터를 ActiveQuests[i]으로 설정한다.
		FQuestData& Quest = ActiveQuests[i];
		// 다른 상인의 의뢰이거나 수락 상태가 아니면 완료 검사 대상에서 제외한다.
		if (Quest.GiverMerchantID != MerchantID || Quest.QuestState != EQuestState::Accepted)
		// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 처리 범위를 시작한다.
		{
			// 현재 항목은 처리 대상에서 제외하고 다음 항목으로 넘어간다.
			continue;
		// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 처리 범위를 마친다.
		}

		// 거래 대금 — RewardItems의 gold 합계. Fetch는 플레이어가 받을 판매대금, Sell은 플레이어가 낼 구매대금.
		// 의뢰에 해당하는 골드 금액을 0으로 설정한다.
		int32 GoldValue = 0;
		// 처리할 의뢰 데이터의 의뢰 거래 금액 슬롯 목록의 각 항목을 차례로 처리한다.
		for (const FItemSlot& R : Quest.RewardItems)
		// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 처리 범위를 시작한다.
		{
			// 보상 슬롯이 골드이면 그 수량을 의뢰 거래 금액에 합산한다.
			if (R.ItemID == TEXT("gold")) { GoldValue += R.Quantity; }
		// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 처리 범위를 마친다.
		}

		// 납품 의뢰이면 플레이어의 품목을 차감하고 골드를 지급하는 경로를 처리한다.
		if (Quest.QuestType == EQuestType::Fetch)
		// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 처리 범위를 시작한다.
		{
			// 조달: 플레이어 → 상인 판매. 플레이어가 TargetItemID를 TargetAmount 이상 보유해야 함.
			// 플레이어가 보유한 목표 품목 수량을 Inv->GetItemCount(Quest.TargetItemID)으로 설정한다.
			const int32 Held = Inv->GetItemCount(Quest.TargetItemID);
			// 보유 품목이 납품 요구 수량보다 적으면 부족한 수량을 안내하고 완료를 거부한다.
			if (Held < Quest.TargetAmount)
			// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 처리 범위를 시작한다.
			{
				// 의뢰 실패 사유 출력 문자열에 형식 문자열과 인자로 만든 내용을 설정한다.
				OutFailReason = FString::Printf(TEXT("%s 이(가) %d개 더 필요합니다. (현재 %d개)"),
					// 부족한 품목 이름·추가 필요 수량·현재 수량을 실패 안내에 넣는다.
					*Quest.TargetItemID.ToString(), Quest.TargetAmount - Held, Held);
				// 거짓을 호출자에게 반환한다.
				return false;
			// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 처리 범위를 마친다.
			}
			// 위에서 보유량 확인했으므로 항상 성공
			// 플레이어 인벤토리 서브시스템: 인벤토리에서 지정 품목 수량을 차감한다.
			Inv->RemoveItem(Quest.TargetItemID, Quest.TargetAmount);
			// 추가하는 품목이 교역품인지 나타내는 인자를 명시한다.
			// 플레이어 인벤토리 서브시스템: 인벤토리에 지정 품목 수량을 추가한다.
			Inv->AddItem(TEXT("gold"), GoldValue,                  false);
			// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
			UE_LOG(LogTemp, Log, TEXT("[퀘스트 완료/조달] %s x%d 납품 → 골드 %d 수령 / 상인레벨 %d"),
				// 납품 품목·수량·골드·현재 상인 레벨을 거래 결과 로그에 넣는다.
				*Quest.TargetItemID.ToString(), Quest.TargetAmount, GoldValue, GetMerchantLevel());
		// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 처리 범위를 마친다.
		}
		// 앞선 조건이 성립하지 않은 경우에 수행할 처리를 선택한다.
		else
		// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 처리 범위를 시작한다.
		{
			// 처분: 상인 → 플레이어 판매. 플레이어가 구매대금(골드)을 보유해야 함.
			// 플레이어의 보유 골드를 Inv->GetItemCount(TEXT("gold"))으로 설정한다.
			const int32 HeldGold = Inv->GetItemCount(TEXT("gold"));
			// 보유 골드가 구매 대금보다 적으면 부족한 금액을 안내하고 완료를 거부한다.
			if (HeldGold < GoldValue)
			// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 처리 범위를 시작한다.
			{
				// 의뢰 실패 사유 출력 문자열에 형식 문자열과 인자로 만든 내용을 설정한다.
				OutFailReason = FString::Printf(TEXT("골드가 %d 더 필요합니다. (현재 %d)"),
					// 부족한 골드 금액과 현재 보유 골드를 실패 안내에 넣는다.
					GoldValue - HeldGold, HeldGold);
				// 거짓을 호출자에게 반환한다.
				return false;
			// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 처리 범위를 마친다.
			}
			// 플레이어 인벤토리 서브시스템: 인벤토리에서 지정 품목 수량을 차감한다.
			Inv->RemoveItem(TEXT("gold"), GoldValue);
			// 추가하는 품목이 교역품인지 나타내는 인자를 명시한다.
			// 플레이어 인벤토리 서브시스템: 인벤토리에 지정 품목 수량을 추가한다.
			Inv->AddItem(Quest.TargetItemID, Quest.TargetAmount,                  true);
			// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
			UE_LOG(LogTemp, Log, TEXT("[퀘스트 완료/처분] 골드 %d 지불 → %s x%d 구매 / 상인레벨 %d"),
				// 지불 골드·구매 품목·수량·상인 레벨을 거래 결과 로그에 넣는다.
				GoldValue, *Quest.TargetItemID.ToString(), Quest.TargetAmount, GetMerchantLevel());
		// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 처리 범위를 마친다.
		}

		// 거래 경험치 (기획서 3.3) — [TODO] 실제 공식 확정 전 임시로 요구 수량 기반
		// 거래 경험치를 반영하고 레벨 변경을 통지하는 처리를 호출한다.
		AddMerchantExp(Quest.TargetAmount);

		// 상태 전환 후 활성 목록에서 제거 (완료 퀘스트가 계속 쌓이지 않게)
		// 처리할 의뢰 데이터의 의뢰 진행 상태를 EQuestState::Completed으로 설정한다.
		Quest.QuestState = EQuestState::Completed;
		// 제거 전에 사본 확보 (상인 재고 갱신용)
		// 완료된 의뢰의 출력 사본을 처리할 의뢰 데이터로 설정한다.
		OutCompletedQuest = Quest;
		// 수락한 활성 의뢰 목록: 해당 인덱스의 목록 항목을 제거한다.
		ActiveQuests.RemoveAt(i);

		// 메인 퀘스트의 상인 의뢰 완료 목표에 반영해 같은 저장에 포함한다(상인 의뢰 상태와는 분리).
		if (UMainQuestManager* MainQuest = GetSubsystem<UMainQuestManager>())
		{
			// 상인 의뢰 하나가 완료되었음을 알린다.
			MainQuest->NotifyTradeQuestCompleted();
		}

		// 현재 진행을 미저장 상태로 표시하고 저장을 시도하는 처리를 호출한다.
		SaveToSlot();
		// 참을 호출자에게 반환한다.
		return true;
	// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 처리 범위를 마친다.
	}

	// 의뢰 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
	OutFailReason = TEXT("이 상인에게 수락한 퀘스트가 없습니다.");
	// 거짓을 호출자에게 반환한다.
	return false;
// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 처리 범위를 마친다.
}

// 해당 상인에게 수락한 의뢰가 있는지 확인하는 함수의 구현을 정의한다.
bool UStarizonGameInstance::HasAcceptedQuestFrom(FName MerchantID) const
// 해당 상인에게 수락한 의뢰가 있는지 확인하는 처리 범위를 시작한다.
{

	// 여기서 조건 확인:
	// Quest.GiverMerchantID가 파라미터 MerchantID와 같고
	// 수락한 활성 의뢰 목록의 각 항목을 차례로 처리한다.
	for (const FQuestData & Quest : ActiveQuests)
	// 해당 상인에게 수락한 의뢰가 있는지 확인하는 처리 범위를 시작한다.
	{
		// 지정한 상인에게 받은 수락 상태 의뢰를 찾으면 해당 의뢰가 있다고 반환한다.
		if (Quest.GiverMerchantID == MerchantID && Quest.QuestState == EQuestState::Accepted)
		// 해당 상인에게 수락한 의뢰가 있는지 확인하는 처리 범위를 시작한다.
		{
			// 참을 호출자에게 반환한다.
			return true;
		// 해당 상인에게 수락한 의뢰가 있는지 확인하는 처리 범위를 마친다.
		}
	// 해당 상인에게 수락한 의뢰가 있는지 확인하는 처리 범위를 마친다.
	}

	// 거짓을 호출자에게 반환한다.
	return false;
	// Quest.QuestState가 EQuestState::Accepted인가?
	// 둘 다 맞으면 true 반환


	// 다 돌아도 못 찾았으면 false
// 해당 상인에게 수락한 의뢰가 있는지 확인하는 처리 범위를 마친다.
}
