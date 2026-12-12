// 저작권 표기는 프로젝트 설정의 설명 항목에서 작성한다.

// 이 헤더가 한 번만 포함되도록 중복 선언을 막는다.
#pragma once

// CoreMinimal.h의 타입과 API 선언을 포함한다.
#include "CoreMinimal.h"
// Engine/GameInstance.h의 타입과 API 선언을 포함한다.
#include "Engine/GameInstance.h"
// Player/StarizonTypes.h의 타입과 API 선언을 포함한다.
#include "Player/StarizonTypes.h"
// SystemManager/SaveGameStarizon.h의 타입과 API 선언을 포함한다.
#include "SystemManager/SaveGameStarizon.h"
// TimerManager.h의 타입과 API 선언을 포함한다.
#include "TimerManager.h"
// 언리얼 리플렉션 도구가 생성한 타입 등록 코드를 포함한다.
#include "StarizonGameInstance.generated.h"


 // 전역 데이터 컨테이너 — 기획서 6.7
// [TODO] FQuestData 구조체 완성 후: ActiveQuests / AcceptQuest / CompleteQuest / ExpireQuest / HasAcceptedQuestFrom 추가
// [TODO] UInventorySubsystem 완성 후: SaveToSlot/LoadFromSlot에 인벤토리 직렬화 추가

// 성장 레벨 변경 알림용 다중 구독 델리게이트 타입을 선언한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPlayerLevelChanged);
// 진행 저장 실패 알림용 다중 구독 델리게이트 타입을 선언한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnProgressSaveFailed, const FString&, FailReason);
// 항구 복원 결과 알림용 다중 구독 델리게이트 타입을 선언한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPortRestoreFinished, bool, bSuccess, const FString&, FailReason);

// UDataTable 타입을 전방 선언해 포인터 참조를 허용한다.
class UDataTable;

// 다음 클래스를 언리얼 객체 타입으로 등록한다.
UCLASS()
// UStarizonGameInstance 타입을 정의하고 멤버 선언 범위를 준비한다.
class GAMECAPSTONE_API UStarizonGameInstance : public UGameInstance
// StarizonGameInstance 상태를 관리하는 처리 범위를 시작한다.
{
	// 이 타입의 리플렉션·직렬화에 필요한 생성 코드를 삽입한다.
	GENERATED_BODY()

// 외부 호출에 공개할 멤버 영역을 시작한다.
public:
	// 게임 인스턴스의 알림·테이블·맵 로드 처리를 초기화하는 함수의 인터페이스를 선언한다.
	virtual void Init() override;
	// 종료 상태를 표시하고 저장·복원 예약과 이벤트 연결을 해제하는 함수의 인터페이스를 선언한다.
	virtual void Shutdown() override;

	// 조종 중인 캐릭터나 배에 관계없이 같은 인벤토리를 출력하는 공통 콘솔 명령이다.
	// 사용법: 게임 콘솔에서 Debug_PrintInventory 입력.
	// 게임 뷰포트가 GameInstance까지 전달하는 콘솔 명령으로 등록한다.
	UFUNCTION(Exec)
	// 게임 인스턴스가 소유한 인벤토리 서브시스템의 전체 슬롯을 로그로 출력한다.
	void Debug_PrintInventory();

	// ================ 교역품 데이터 (6.4 FTradeGoodData) ================

	// ItemID로 교역품 행 조회. 없으면 nullptr.
	// 품목 식별자로 교역품 데이터 행을 조회하는 함수의 인터페이스를 선언한다.
	const FTradeGoodData* FindTradeGood(FName ItemID) const;

	// 품목 최대 재고를 조회하고 데이터가 없으면 기본값을 적용하는 함수를 블루프린트의 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "TradeGood")
	// 품목 최대 재고를 조회하고 데이터가 없으면 기본값을 적용하는 함수의 인터페이스를 선언한다.
	int32 GetItemMaxStock(FName ItemID) const;

	// 품목 기본 단가를 조회하는 함수를 블루프린트의 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "TradeGood")
	// 품목 기본 단가를 조회하는 함수의 인터페이스를 선언한다.
	int32 GetItemBasePrice(FName ItemID) const;

	// 한글 표시명. 데이터 없으면 ItemID 문자열 그대로 반환.
	// 품목 표시명을 조회하고 없으면 식별자 문자열을 사용하는 함수를 블루프린트의 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "TradeGood")
	// 품목 표시명을 조회하고 없으면 식별자 문자열을 사용하는 함수의 인터페이스를 선언한다.
	FString GetItemDisplayName(FName ItemID) const;

	// 전체 교역품의 ItemID→BaseProduction, ItemID→MaxStock 맵 (상인 리필용)
	// 상인 재입고용 생산량·최대 재고 조회 맵을 구성하는 함수의 인터페이스를 선언한다.
	void GetTradeLookupMaps(TMap<FName, int32>& OutBaseProduction, TMap<FName, int32>& OutMaxStock) const;

	// ================ 성장 ================
	// 성장 요소 기획서 3.3 레벨업 임계치 = 100 × 현재 레벨

	// 거래 경험치증가 함수
	// 거래 경험치를 반영하고 레벨 변경을 통지하는 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category = "Growth")
	// 거래 경험치를 반영하고 레벨 변경을 통지하는 함수의 인터페이스를 선언한다.
	void AddMerchantExp(int32 Amount);

	// 전투 경험치증가 함수
	// 전투 경험치를 반영하고 레벨 변경을 통지하는 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category = "Growth")
	// 전투 경험치를 반영하고 레벨 변경을 통지하는 함수의 인터페이스를 선언한다.
	void AddCombatExp(int32 Amount);

	// 상인, 전투 레벨 Get 함수
	// 현재 상인 레벨을 조회하는 함수를 블루프린트의 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "Growth")
	// 현재 상인 레벨을 조회하는 함수의 인터페이스를 선언한다.
	int32 GetMerchantLevel() const { return MerchantLevel; }

	// 현재 전투 레벨을 조회하는 함수를 블루프린트의 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "Growth")
	// 현재 전투 레벨을 조회하는 함수의 인터페이스를 선언한다.
	int32 GetCombatLevel() const { return CombatLevel; }
	// ================ 성장 ================

	// 입항 시 호출 — LastPortID 갱신 + 자동저장 트리거 (기획서 6.7 노트)
	// 최근 항구를 갱신하고 진행 저장을 요청하는 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category = "Port")
	// 최근 항구를 갱신하고 진행 저장을 요청하는 함수의 인터페이스를 선언한다.
	void SetLastPort(FName PortID);

	// 마지막 입항 항구 식별자를 조회하는 함수를 블루프린트의 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "Port")
	// 마지막 입항 항구 식별자를 조회하는 함수의 인터페이스를 선언한다.
	FName GetLastPortID() const { return LastPortID; }

	// 활성 의뢰 목록을 참조로 조회하는 함수를 블루프린트의 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "Quest")
	// 활성 의뢰 목록을 참조로 조회하는 함수의 인터페이스를 선언한다.
	const TArray<FQuestData>& GetActiveQuests() const { return ActiveQuests; }

	// 수락 상태로 바꾼 의뢰를 활성 목록에 추가하는 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category = "Quest")
	// 수락 상태로 바꾼 의뢰를 활성 목록에 추가하는 함수의 인터페이스를 선언한다.
	void AcceptQuest(const FQuestData& Quest);

	// 해당 상인에게 수락한 의뢰가 있는지 확인하는 함수를 블루프린트의 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "Quest")
	// 해당 상인에게 수락한 의뢰가 있는지 확인하는 함수의 인터페이스를 선언한다.
	bool HasAcceptedQuestFrom(FName MerchantID) const;


	 // 지정 상인에게 수락한(Accepted) 퀘스트의 완료를 시도한다.
	 // 완료 조건: 플레이어 인벤토리에 TargetItemID를 TargetAmount 이상 보유 (Sell/Fetch 공통).
	 // 성공 시: 아이템 차감 → RewardItems 지급 → 거래 경험치 → 퀘스트를 ActiveQuests에서 제거 → 자동저장.
	 // @param OutCompletedQuest 성공 시 완료된 퀘스트 사본 (상인 재고 갱신/UI 표시용). 실패 시 기본값.
	 // @param OutFailReason 실패 시 사유(대사/UI 표시용)
	 // @return 완료 처리 성공 여부

	// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category = "Quest")
	// 의뢰 조건 확인·아이템 거래·경험치·목록 제거를 한 갱신 구간으로 처리하는 함수의 인터페이스를 선언한다.
	bool TryCompleteQuest(FName MerchantID, FQuestData& OutCompletedQuest, FString& OutFailReason);

	// ================ 세이브 로드 ================
	// 현재 진행을 미저장 상태로 표시하고 저장을 시도하는 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category ="Save")
	// 현재 진행을 미저장 상태로 표시하고 저장을 시도하는 함수의 인터페이스를 선언한다.
	void SaveToSlot();

	// 현재 미저장 상태의 기록을 재시도하며 차단되거나 저장되지 않으면 false를 반환한다.
	// 미저장 진행의 기록을 다시 시도하는 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category = "Save")
	// 미저장 진행의 기록을 다시 시도하는 함수의 인터페이스를 선언한다.
	bool RetryPendingSave();

	// 미저장 진행 여부를 조회하는 함수를 블루프린트의 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "Save")
	// 미저장 진행 여부를 조회하는 함수의 인터페이스를 선언한다.
	bool HasUnsavedProgress() const { return bSaveDirty; }

	// 최근 저장 오류를 조회하는 함수를 블루프린트의 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "Save")
	// 최근 저장 오류를 조회하는 함수의 인터페이스를 선언한다.
	FString GetProgressSaveError() const { return ProgressSaveError; }

	// 진행 저장 실패 알림을 블루프린트에서 이벤트를 구독할 수 있도록 공개한다.
	UPROPERTY(BlueprintAssignable, Category = "Save")
	// 진행 저장 실패 알림을 보관할 변수를 선언한다.
	FOnProgressSaveFailed OnProgressSaveFailed;

	// C++ 동기 갱신 구간에 사용하며 ON_SCOPE_EXIT로 종료를 짝지으면 중첩도 지원한다.
	// 동기 진행 갱신 구간의 중첩 깊이를 증가하는 함수의 인터페이스를 선언한다.
	void BeginProgressUpdate();
	// 동기 진행 갱신 종료 후 최외곽에서 저장을 시도하는 함수의 인터페이스를 선언한다.
	void EndProgressUpdate();

	// 상인의 제안 생성 전 재고를 복원하고 재고 변경 후마다 캐시에 기록한다.
	// 캐시된 상인 재고와 마지막 보충 날짜를 복원하는 함수의 인터페이스를 선언한다.
	bool RestoreMerchantStock(FName MerchantID, FMerchantInventory& OutInventory, int32& OutRestockDay) const;
	// 변경된 상인 재고를 캐시에 기록하고 저장을 예약하는 함수의 인터페이스를 선언한다.
	void RecordMerchantStock(FName MerchantID, const FMerchantInventory& Inventory, int32 LastRestockDay);

	// 메인 퀘스트 등 인벤토리 밖의 진행 변경을 다음 틱 통합 저장 대상으로 표시하는 함수의 인터페이스를 선언한다.
	void MarkProgressDirty();

	// 저장 파일의 진행·재고를 적용하고 다음 맵의 항구 복원을 준비하는 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category = "Save")
	// 저장 파일의 진행·재고를 적용하고 다음 맵의 항구 복원을 준비하는 함수의 인터페이스를 선언한다.
	bool LoadFromSlot();

	// 저장 항구를 불러오면 다음 월드의 위치 복원이 성공할 때까지 입항과 저장을 차단한다.
	// 항구 복원이 대기 중인지 조회하는 함수를 블루프린트의 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "Save")
	// 항구 복원이 대기 중인지 조회하는 함수의 인터페이스를 선언한다.
	bool IsPortRestorePending() const { return bPendingPortRestore; }

	// 최근 항구 복원 오류를 조회하는 함수를 블루프린트의 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "Save")
	// 최근 항구 복원 오류를 조회하는 함수의 인터페이스를 선언한다.
	FString GetPortRestoreError() const { return PortRestoreError; }

	// 플레이 UI가 복원 오류를 표시하도록 연결하며 실패한 경우 기존 저장을 계속 보호한다.
	// 항구 복원 결과 알림을 블루프린트에서 이벤트를 구독할 수 있도록 공개한다.
	UPROPERTY(BlueprintAssignable, Category = "Save")
	// 항구 복원 결과 알림을 보관할 변수를 선언한다.
	FOnPortRestoreFinished OnPortRestoreFinished;

	// 진행 저장 슬롯의 존재 여부를 조회하는 함수를 블루프린트의 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "Save")
	// 진행 저장 슬롯의 존재 여부를 조회하는 함수의 인터페이스를 선언한다.
	bool DoesSaveExist() const;

	// 저장 슬롯만 삭제한다. 새 게임 시작은 PrepareNewGame을 사용한다.
	// 저장 슬롯을 삭제하고 남은 저장 예약을 취소하는 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category = "Save")
	// 저장 슬롯을 삭제하고 남은 저장 예약을 취소하는 함수의 인터페이스를 선언한다.
	void ResetSaveData();


	 // 시작 화면에서 새 게임을 준비한다. 성공 직후 플레이 레벨을 새로 열어야 한다.
	 // 저장 슬롯 삭제에 성공한 뒤 메모리의 진행 상태를 초기화한다. 저장 없음도 성공.
	 // 실패하면 진행 상태를 초기화하지 않으며 FailReason을 반환한다.

	// 기존 저장 삭제 성공 후 메모리 진행 상태를 새 게임 값으로 초기화하는 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category = "Save")
	// 기존 저장 삭제 성공 후 메모리 진행 상태를 새 게임 값으로 초기화하는 함수의 인터페이스를 선언한다.
	bool PrepareNewGame(FString& FailReason);
	// ================ 세이브 로드 ================


	// ===== 델리게이트 (UI 구독용) =====

	// 성장 레벨 변경 알림을 블루프린트에서 이벤트를 구독할 수 있도록 공개한다.
	UPROPERTY(BlueprintAssignable, Category = "Growth")
	// 성장 레벨 변경 알림을 보관할 변수를 선언한다.
	FOnPlayerLevelChanged OnPlayerLevelChanged;


// 이 클래스 내부에서만 사용할 상태와 보조 함수를 선언한다.
private:
	// 유효한 플레이 중 인벤토리 변경을 미저장 상태로 표시하는 함수를 언리얼 함수 시스템에 등록한다.
	UFUNCTION()
	// 유효한 플레이 중 인벤토리 변경을 미저장 상태로 표시하는 함수의 인터페이스를 선언한다.
	void HandleInventoryChanged();

	// 현재 월드가 진행 저장이 허용된 플레이 맵인지 확인하는 함수의 인터페이스를 선언한다.
	bool IsGameplaySaveWorld() const;
	// 조건이 허용될 때 다음 틱의 통합 저장을 예약하는 함수의 인터페이스를 선언한다.
	void QueueInventorySave();
	// 예약된 저장이 같은 월드의 것인지 확인하고 실행하는 함수의 인터페이스를 선언한다.
	void FlushPendingInventorySave();
	// 인벤토리 저장 예약과 월드 참조를 해제하는 함수의 인터페이스를 선언한다.
	void ClearInventorySaveTimer();
	// 현재 진행 상태를 하나의 저장 객체로 기록하는 함수의 인터페이스를 선언한다.
	bool TrySavePendingProgress();
	// 저장 오류를 보존하고 로그·플레이어·UI에 통지하는 함수의 인터페이스를 선언한다.
	void ReportProgressSaveFailure(const FString& FailReason);

	// 미저장 진행 여부를 거짓으로 설정한다.
	bool bSaveDirty = false;
	// 저장 데이터 적용 중 여부를 거짓으로 설정한다.
	bool bApplyingSaveData = false;
	// 저장 파일 기록 중 여부를 거짓으로 설정한다.
	bool bWritingProgressSave = false;
	// 게임 인스턴스 종료 중 여부를 거짓으로 설정한다.
	bool bShuttingDown = false;
	// 의뢰 완료 처리 중 여부를 거짓으로 설정한다.
	bool bCompletingQuest = false;
	// 진행 갱신 구간의 중첩 깊이를 0으로 설정한다.
	int32 ProgressUpdateDepth = 0;
	// 최근 진행 저장 오류를 보관할 변수를 선언한다.
	FString ProgressSaveError;
	// 저장 예약이 속한 월드의 약한 참조를 보관할 변수를 선언한다.
	TWeakObjectPtr<UWorld> InventorySaveWorld;
	// 인벤토리 저장 예약 핸들을 보관할 변수를 선언한다.
	FTimerHandle InventorySaveTimer;

	// 현재 월드에 로드되지 않은 상인의 재고 항목도 유지한다.
	// 상인별 재고 저장 캐시를 일반 에셋 직렬화에서 제외하는 실행 중 속성으로 관리한다.
	UPROPERTY(Transient)
	// 상인별 재고 저장 캐시를 보관할 변수를 선언한다.
	TMap<FName, FMerchantStockSaveData> MerchantStockCache;

	// 새 플레이 월드가 준비되면 저장 항구 복원을 예약하는 함수의 인터페이스를 선언한다.
	void HandlePostLoadMap(UWorld* LoadedWorld);
	// 저장 항구 복원을 재시도하고 성공·시간 초과를 통지하는 함수의 인터페이스를 선언한다.
	void AttemptPortRestore();
	// 저장된 항구와 플레이어·배를 찾아 안전하게 복귀하는 함수의 인터페이스를 선언한다.
	bool TryRestoreLoadedPort(FString& FailReason);
	// 항구 복원 타이머와 월드 참조를 정리하는 함수의 인터페이스를 선언한다.
	void ClearPortRestoreTimer();

	// 저장 항구 복원 대기 여부를 거짓으로 설정한다.
	bool bPendingPortRestore = false;
	// 복원 대상 항구 식별자를 지정된 식별자 없음으로 설정한다.
	FName PendingPortID = NAME_None;
	// 항구 복원 오류를 보관할 변수를 선언한다.
	FString PortRestoreError;
	// 복원 대상 월드의 약한 참조를 보관할 변수를 선언한다.
	TWeakObjectPtr<UWorld> PortRestoreWorld;
	// 항구 복원 재시도 타이머를 보관할 변수를 선언한다.
	FTimerHandle PortRestoreTimer;
	// 맵 로드 완료 델리게이트 핸들을 보관할 변수를 선언한다.
	FDelegateHandle PostLoadMapHandle;
	// 항구 복원 재시도 마감 시각을 0.0으로 설정한다.
	double PortRestoreDeadline = 0.0;

	// ================ 성장 ================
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
	// 마지막 입항 항구 식별자를 지정된 식별자 없음으로 설정한다.
	FName LastPortID = NAME_None;

	// 레벨업 공동 처리: 임계치 100 x 현재 레벨
	// 누적 경험치에 따라 연속 레벨 상승을 처리하는 함수의 인터페이스를 선언한다.
	static void ApplyExp(int32& Level, int32& Exp, int32 Amount);

	// 진행 저장 슬롯 이름을 보관할 변수를 선언한다.
	static const FString SaveSlotName;
	// ================ 성장 ================

	// ==== 퀘스트 세이브 ===
	// 수락한 활성 의뢰 목록을 언리얼 속성으로 관리한다.
	UPROPERTY()
	// 수락한 활성 의뢰 목록을 보관할 변수를 선언한다.
	TArray<FQuestData> ActiveQuests;

	// ==== 교역품 데이터 ====
	// Init()에서 하드코딩 경로로 로드. 6.4 김하선 작업물(DT_TradeGoods).
	// 교역품 데이터 테이블을 언리얼 속성으로 관리한다.
	UPROPERTY()
	// 교역품 데이터 테이블을 유효한 객체 없음으로 설정한다.
	UDataTable* TradeGoodTable = nullptr;

	// 교역품 데이터 테이블 경로를 보관할 변수를 선언한다.
	static const TCHAR* TradeGoodTablePath;
// StarizonGameInstance 상태를 관리하는 처리 범위를 마친다.
};
