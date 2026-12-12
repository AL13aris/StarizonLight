// 저작권 표기는 프로젝트 설정의 설명 항목에서 작성한다.

// 이 헤더가 한 번만 포함되도록 중복 선언을 막는다.
#pragma once

// CoreMinimal.h의 타입과 API 선언을 포함한다.
#include "CoreMinimal.h"
// Subsystems/GameInstanceSubsystem.h의 타입과 API 선언을 포함한다.
#include "Subsystems/GameInstanceSubsystem.h"
// 대사 줄과 메인 퀘스트 단계·저장 구조체를 사용한다.
#include "Player/StarizonTypes.h"
// 언리얼 리플렉션 도구가 생성한 타입 등록 코드를 포함한다.
#include "MainQuestManager.generated.h"

// 대사 한 줄과 그 위치를 위젯에 전달하는 델리게이트를 선언한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnMainDialogueLine, const FDialogueLine&, Line, int32, LineIndex, int32, LineCount);
// 단계 대사가 끝났음을 알리는 델리게이트를 선언한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMainDialogueEnded, int32, StageIndex);
// 목표 문구·진행 수가 바뀌었음을 알리는 델리게이트를 선언한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMainObjectiveChanged);
// JSON on_complete 동작 이름을 블루프린트에 전달하는 델리게이트를 선언한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMainStageAction, FName, Action);
// 납품 부족 등 플레이어 안내 문구를 전달하는 델리게이트를 선언한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMainQuestNotice, const FString&, Message);
// 남은 빚과 총액이 바뀌었음을 알리는 델리게이트를 선언한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDebtChanged, int32, Remaining, int32, Total);

// 클래스를 언리얼 객체 타입으로 등록하고 조정값을 DefaultGame.ini에서 읽는다.
UCLASS(Config = Game)
// 메인 퀘스트(구조 상인 빚 상환) 단계·대사·목표·저장을 단독으로 관리하는 서브시스템을 정의한다.
class GAMECAPSTONE_API UMainQuestManager : public UGameInstanceSubsystem
// MainQuestManager 상태를 관리하는 처리 범위를 시작한다.
{
	// 이 타입의 리플렉션·직렬화에 필요한 생성 코드를 삽입한다.
	GENERATED_BODY()

// 외부 호출에 공개할 멤버 영역을 시작한다.
public:
	// 서브시스템 초기 상태와 이벤트 구독을 준비한다.
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	// 서브시스템 종료 시 이벤트 구독을 해제한다.
	virtual void Deinitialize() override;

	// ==== 조정값 (DefaultGame.ini [/Script/GameCapstone.MainQuestManager]에서 덮어쓸 수 있음) ====

	// 설정 파일에서 읽는 조정값으로 등록한다.
	UPROPERTY(Config)
	// 구조 상인에게 진 빚 총액을 보관한다.
	int32 DebtTotal = 30000;

	// 설정 파일에서 읽는 조정값으로 등록한다.
	UPROPERTY(Config)
	// 빚을 갚을 메인 퀘스트 NPC의 식별자를 보관한다.
	FName CreditorNPCID = TEXT("Rescuer");

	// 설정 파일에서 읽는 조정값으로 등록한다.
	UPROPERTY(Config)
	// 내장 대사에 쓸 구조 상인 화자 이름을 보관한다.
	FString CreditorSpeakerName = TEXT("제임스");

	// 설정 파일에서 읽는 조정값으로 등록한다.
	UPROPERTY(Config)
	// 플레이어 독백에 쓸 화자 이름을 보관한다.
	FString PlayerSpeakerName = TEXT("나");

	// 설정 파일에서 읽는 조정값으로 등록한다.
	UPROPERTY(Config)
	// 구조 대화 JSON 파일 이름을 보관한다(없으면 내장 대사 사용).
	FString RescueDialogueFile = TEXT("MainQuest_Rescue");

	// 설정 파일에서 읽는 조정값으로 등록한다.
	UPROPERTY(Config)
	// 빚 청산 대화 JSON 파일 이름을 보관한다(없으면 내장 대사 사용).
	FString DebtClearedDialogueFile = TEXT("MainQuest_DebtCleared");

	// ==== 단계 정의 ====

	// 단계 순서대로 재생할 JSON 파일명 목록 (단계 표에서 채우는 호환용 사본)
	// 메인 퀘스트 대사 파일 순서를 블루프린트에서 읽을 수 있게 공개한다.
	UPROPERTY(BlueprintReadOnly, Category = "MainQuest")
	// 메인 퀘스트 대사 파일 순서를 보관할 변수를 선언한다.
	TArray<FString> ChapterSequence;

	// 단계별 대사·조건·목표 표를 블루프린트에서 읽을 수 있게 공개한다.
	UPROPERTY(BlueprintReadOnly, Category = "MainQuest")
	// 단계별 대사·조건·목표 표를 보관한다.
	TArray<FMainQuestStageDef> Stages;

	// 현재 메인 퀘스트 단계 번호를 블루프린트에서 읽을 수 있게 공개한다.
	UPROPERTY(BlueprintReadOnly, Category = "MainQuest")
	// 현재 메인 퀘스트 단계 번호를 0으로 설정한다.
	int32 CurrentStageIndex = 0;

	// ==== 위젯·블루프린트 이벤트 ====

	// 블루프린트에서 구독할 수 있는 이벤트로 공개한다.
	UPROPERTY(BlueprintAssignable, Category = "MainQuest")
	// 표시할 대사 한 줄을 알린다.
	FOnMainDialogueLine OnMainDialogueLine;

	// 블루프린트에서 구독할 수 있는 이벤트로 공개한다.
	UPROPERTY(BlueprintAssignable, Category = "MainQuest")
	// 대사(단계 대사 또는 짧은 반응 대사)가 끝났음을 알린다(대화창 닫기용).
	FOnMainDialogueEnded OnMainDialogueEnded;

	// 블루프린트에서 구독할 수 있는 이벤트로 공개한다.
	UPROPERTY(BlueprintAssignable, Category = "MainQuest")
	// 목표 문구·진행 수 변경을 알린다(퀘스트 추적기 갱신용).
	FOnMainObjectiveChanged OnMainObjectiveChanged;

	// 블루프린트에서 구독할 수 있는 이벤트로 공개한다.
	UPROPERTY(BlueprintAssignable, Category = "MainQuest")
	// JSON on_complete 동작 이름을 알린다.
	FOnMainStageAction OnMainStageAction;

	// 블루프린트에서 구독할 수 있는 이벤트로 공개한다.
	UPROPERTY(BlueprintAssignable, Category = "MainQuest")
	// 플레이어 안내 문구를 알린다.
	FOnMainQuestNotice OnMainQuestNotice;

	// 블루프린트에서 구독할 수 있는 이벤트로 공개한다.
	UPROPERTY(BlueprintAssignable, Category = "MainQuest|Debt")
	// 남은 빚 변경을 알린다(트래커·상환 창 갱신용).
	FOnDebtChanged OnDebtChanged;

	// ==== 대화 진행 ====

	// 메인 퀘스트 NPC 상호작용을 처리하는 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category = "MainQuest")
	// NPC 대화로 대사 시작·대사 진행·납품 보고를 처리하고 처리 여부를 반환한다.
	bool HandleNPCInteraction(FName NPCID);

	// 다음 대사로 넘기는 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category = "MainQuest")
	// 대화창의 다음 버튼에서 호출해 다음 줄을 알리거나 대사를 끝낸다.
	void AdvanceDialogue();

	// 진행 중인 대사를 다시 알리는 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category = "MainQuest")
	// 위젯 생성 직후 호출해 로드·맵 이동으로 놓친 현재 대사 줄을 다시 알린다.
	void ResumeDialogue();

	// 대사 진행 중인지 조회하는 함수를 블루프린트 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "MainQuest")
	// 단계 대사나 짧은 반응 대사가 재생 중이면 참을 반환한다.
	bool IsDialogueActive() const { return Phase == EMainQuestPhase::Dialogue || bTransientDialogue; }

	// 현재 진행 국면을 조회하는 함수를 블루프린트 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "MainQuest")
	// 현재 단계의 진행 국면을 반환한다.
	EMainQuestPhase GetPhase() const { return Phase; }

	// ==== 오프닝 컷신 ====

	// 컷신 재생 여부 조회를 블루프린트 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "MainQuest|Cutscene")
	// 아직 오프닝 컷신을 재생하지 않은 새 진행이면 참을 반환한다(이어하기에서는 거짓).
	bool ShouldPlayOpeningCutscene() const;

	// 컷신 종료 알림 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category = "MainQuest|Cutscene")
	// 컷신이 끝났거나 건너뛰었거나 시퀀스가 없을 때 호출해 구조 상인 대화를 시작한다.
	void NotifyOpeningCutsceneFinished();

	// ==== 빚 상환 ====

	// 채권자 NPC 식별자 조회를 블루프린트 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "MainQuest|Debt")
	// 설정된 채권자 NPC 식별자를 반환한다.
	FName GetCreditorNPCID() const;

	// 채권자 여부 조회를 블루프린트 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "MainQuest|Debt")
	// 비어 있지 않은 NPC 식별자가 채권자 식별자와 일치하면 참을 반환한다.
	bool IsDebtCreditor(FName NPCID) const;

	// 남은 빚 조회를 블루프린트 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "MainQuest|Debt")
	// 남은 빚을 반환한다.
	int32 GetDebtRemaining() const { return DebtRemaining; }

	// 빚 총액 조회를 블루프린트 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "MainQuest|Debt")
	// 빚 총액을 반환한다.
	int32 GetDebtTotal() const { return FMath::Max(1, DebtTotal); }

	// 상환 단계 여부 조회를 블루프린트 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "MainQuest|Debt")
	// 구조 대화가 끝나 빚을 갚는 중이면 참을 반환한다.
	bool IsDebtRepaymentActive() const;

	// 채권자 NPC가 골드를 차감한 뒤 호출해 남은 빚을 줄인다(완납 시 청산 대사 시작).
	void ApplyDebtPayment(int32 Paid);

	// ==== 목표 표시 ====

	// 목표 문구를 조회하는 함수를 블루프린트 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "MainQuest")
	// 퀘스트 추적기에 표시할 현재 목표 문구를 반환한다(없으면 빈 문자열).
	FString GetObjectiveText() const;

	// 목표 진행 수를 조회하는 함수를 블루프린트 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "MainQuest")
	// 현재 목표의 진행 수와 필요 수를 출력하고 횟수형 목표이면 참을 반환한다.
	bool GetObjectiveProgress(int32& OutCurrent, int32& OutTarget) const;

	// ==== 게임 이벤트 알림 (현재 단계 표에서는 쓰지 않지만 호출해도 무해) ====

	// 입항 알림 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category = "MainQuest|Events")
	// 플레이어 배가 항구 영역에 들어왔음을 알린다.
	void NotifyPortEntered(FName PortID);

	// 출항 알림 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category = "MainQuest|Events")
	// 플레이어 배가 항구 영역을 벗어났음을 알린다.
	void NotifyPortExited(FName PortID);

	// 상인 의뢰 완료 알림 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category = "MainQuest|Events")
	// 상인 의뢰 하나가 완료되었음을 알린다.
	void NotifyTradeQuestCompleted();

	// 적 조우 알림 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category = "MainQuest|Events")
	// 적 함선이 플레이어를 추격·교전하기 시작했음을 알린다.
	void NotifyEnemyEngaged(AActor* EnemyShip);

	// 적 격파 알림 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category = "MainQuest|Events")
	// 적 함선이 파괴되었음을 알린다(함선당 한 번 호출).
	void NotifyEnemyShipDestroyed(AActor* EnemyShip);

	// ==== 저장 연동 (GameInstance 전용) ====

	// 현재 진행을 저장 구조체로 내보낸다.
	FMainQuestSaveData ExportSaveData() const;
	// 저장 구조체로 진행을 복원한다(알림 없이 상태만 적용).
	void ImportSaveData(const FMainQuestSaveData& Data);
	// 새 게임용으로 진행을 처음 단계로 되돌린다(빚 총액·컷신 미재생).
	void ResetProgress();

	// 디버그용 강제 단계 진행 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category = "MainQuest|Debug")
	// 현재 단계를 조건 없이 완료 처리하고 다음 단계 대사 경로를 반환한다.
	FString AdvanceToNextStage();

	// 현재 메인 퀘스트 단계의 JSON 대사 경로를 구성하는 함수를 블루프린트의 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "MainQuest")
	// 현재 메인 퀘스트 단계의 JSON 대사 경로를 구성하는 함수의 인터페이스를 선언한다.
	FString GetCurrentStagePath() const;

// 내부 구현 멤버 영역을 시작한다.
private:
	// 조정값으로 단계 표를 구성한다.
	void BuildStages();
	// 현재 단계 정의를 반환한다(범위 밖이면 nullptr).
	const FMainQuestStageDef* GetCurrentStage() const;
	// 현재 단계 JSON을 읽고, 없으면 내장 대사를 채운다.
	bool LoadStageDialogue();
	// 현재 단계의 내장 대사를 만든다.
	TArray<FDialogueLine> BuildBuiltInLines() const;
	// 대사의 {DebtTotal}/{DebtRemaining} 표기를 실제 금액으로 바꾼다.
	void ApplyLineTokens(TArray<FDialogueLine>& Lines) const;
	// 현재 단계 대사를 처음 줄부터 시작한다.
	void BeginStageDialogue();
	// 단계와 무관한 짧은 반응 대사를 재생한다.
	void PlayTransientLines(const TArray<FDialogueLine>& Lines);
	// 대사가 끝난 뒤 on_complete 처리와 목표 활성화를 수행한다.
	void FinishStageDialogue();
	// 현재 목표를 완료하고 다음 단계로 넘어간다.
	void CompleteCurrentObjective();
	// 대기 중인 단계의 시작 조건이 이미 충족됐는지 검사해 대사를 시작한다.
	void CheckAutoTriggers();
	// 납품 목표를 보고받아 아이템을 차감하고 완료한다.
	bool TryReportDelivery(FName NPCID);
	// 현재 줄을 위젯에 알린다.
	void BroadcastCurrentLine();
	// 진행 변경을 저장 대상으로 표시한다.
	void MarkProgressDirty();
	// 인벤토리 변경 시 아이템 조건을 다시 검사한다.
	UFUNCTION()
	// 인벤토리 변경 알림을 받는 콜백을 선언한다.
	void HandleInventoryChanged();
	// 맵 이동 직전에 항구 정박 기록을 초기화한다.
	void HandlePreLoadMap(const FString& MapName);
	// 저장 대상 진행 국면을 보관한다.
	EMainQuestPhase Phase = EMainQuestPhase::AwaitTrigger;
	// 횟수형 목표의 진행 수를 보관한다.
	int32 ObjectiveProgress = 0;
	// 남은 빚을 보관한다.
	int32 DebtRemaining = 30000;
	// 오프닝 컷신 재생 여부를 보관한다.
	bool bOpeningCutscenePlayed = false;
	// 짧은 반응 대사 재생 중인지 보관한다.
	bool bTransientDialogue = false;
	// 현재 대사 줄 목록을 보관한다.
	TArray<FDialogueLine> CurrentLines;
	// 현재 단계 JSON의 on_complete 동작 이름을 보관한다.
	FName CurrentOnComplete = NAME_None;
	// 현재 표시 중인 대사 줄 번호를 보관한다.
	int32 CurrentLineIndex = 0;
	// 현재 정박 중인 항구 식별자 집합을 보관한다(실행 중 전용).
	TSet<FName> DockedPortIDs;
	// 맵 이동 콜백 핸들을 보관한다.
	FDelegateHandle PostLoadMapHandle;
// MainQuestManager 상태를 관리하는 처리 범위를 마친다.
};
