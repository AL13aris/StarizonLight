// 교전 중인 적 함선 목록과 전투 상태 알림, 메인 퀘스트 연결을 구현합니다.

// 이 구현에 대응하는 서브시스템 선언을 포함합니다.
#include "Ship/NavalCombatSubsystem.h"
// 교전 대상인 적 함선을 포함합니다.
#include "Ship/EnemyShipPawn.h"
// 적 조우·격파를 전달할 메인 퀘스트 관리자를 포함합니다.
#include "SystemManager/MainQuestManager.h"
// 게임 인스턴스 조회를 위해 포함합니다.
#include "Engine/GameInstance.h"
// 월드 형식 조회를 위해 포함합니다.
#include "Engine/World.h"
// 결과 화면 지연 타이머를 사용합니다.
#include "TimerManager.h"
// 결과 화면 위젯 생성을 위해 포함합니다.
#include "Blueprint/UserWidget.h"
// 플레이어 컨트롤러와 맵 열기 도구를 사용합니다.
#include "Kismet/GameplayStatics.h"
// 결과 화면 입력 전환에 플레이어 컨트롤러를 사용합니다.
#include "GameFramework/PlayerController.h"
// 마지막 저장 불러오기에 프로젝트 게임 인스턴스를 사용합니다.
#include "SystemManager/StarizonGameInstance.h"

// 적 AI·해상 전투·적 함선 로그를 하나로 묶는 공용 카테고리를 이 파일 한 곳에서 정의합니다.
DEFINE_LOG_CATEGORY(LogEnemyCombat);

// 게임과 PIE 월드에서만 서브시스템을 만듭니다.
bool UNavalCombatSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
// 에디터 미리보기 월드는 제외합니다.
{
    // 실제 플레이 월드만 허용합니다.
    return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
// 월드 형식 판정을 마칩니다.
}

// 월드 종료 시 목록을 비웁니다.
void UNavalCombatSubsystem::Deinitialize()
// 종료 중에는 이벤트를 방송하지 않습니다.
{
    // 교전 목록을 비웁니다.
    EngagedEnemies.Empty();
    // 전투 상태를 초기화합니다.
    bLastInCombat = false;
    // 결과 화면 타이머를 취소합니다.
    if (UWorld* World = GetWorld())
    // 타이머 정리를 시작합니다.
    {
        // 지연 중인 결과 화면 생성을 취소합니다.
        World->GetTimerManager().ClearTimer(DefeatScreenTimer);
    // 타이머 정리를 마칩니다.
    }
    // 결과 화면 참조를 지웁니다.
    DefeatWidget = nullptr;
    // 부모 종료 처리를 실행합니다.
    Super::Deinitialize();
// 종료 처리를 마칩니다.
}

// 플레이어 함선 격침으로 패배를 확정합니다.
void UNavalCombatSubsystem::NotifyPlayerShipDestroyed(AActor* PlayerShip, TSubclassOf<UUserWidget> DefeatWidgetClass, float ScreenDelay)
// 적이 같은 순간 격침되었더라도 플레이어 패배로 처리합니다.
{
    // 이미 패배가 확정되었으면 반복 처리하지 않습니다.
    if (bPlayerDefeated)
    // 반복 호출을 처리합니다.
    {
        // 아무것도 하지 않습니다.
        return;
    // 반복 검사를 마칩니다.
    }
    // 패배를 확정해 이후 진행 자동 저장을 막습니다(게임 인스턴스가 이 값을 확인).
    bPlayerDefeated = true;
    // 패배를 로그에 남깁니다.
    UE_LOG(LogEnemyCombat, Log, TEXT("[NavalCombat] Player DEFEATED ship=%s engaged=%d; auto-save blocked until reload."), *GetNameSafe(PlayerShip), GetEngagedEnemyCount());
    // 블루프린트에 패배를 알립니다.
    OnPlayerDefeated.Broadcast();
    // 지연 후 만들 결과 화면 위젯 클래스를 보관합니다.
    PendingDefeatWidgetClass = DefeatWidgetClass;
    // 위젯 클래스가 없으면 안내만 남깁니다.
    if (!PendingDefeatWidgetClass)
    // 위젯 미지정을 처리합니다.
    {
        // BP 설정 누락을 알립니다.
        UE_LOG(LogEnemyCombat, Warning, TEXT("[NavalCombat] DefeatWidgetClass is not set on the player ship Blueprint; no result screen shown."));
        // 결과 화면을 만들지 않습니다.
        return;
    // 위젯 미지정 처리를 마칩니다.
    }
    // 월드가 없으면 화면을 만들 수 없습니다.
    UWorld* World = GetWorld();
    // 월드 유효성을 확인합니다.
    if (!World)
    // 월드 누락을 처리합니다.
    {
        // 아무것도 하지 않습니다.
        return;
    // 월드 검사를 마칩니다.
    }
    // 지연이 0 이하이면 바로 결과 화면을 띄웁니다.
    if (ScreenDelay <= 0.f)
    // 즉시 표시를 처리합니다.
    {
        // 결과 화면을 만듭니다.
        ShowDefeatScreen();
        // 처리를 마칩니다.
        return;
    // 즉시 표시를 마칩니다.
    }
    // 침몰을 잠시 보여 준 뒤 결과 화면을 띄웁니다.
    World->GetTimerManager().SetTimer(DefeatScreenTimer, this, &UNavalCombatSubsystem::ShowDefeatScreen, ScreenDelay, false);
// 패배 처리를 마칩니다.
}

// 결과 화면 위젯을 띄우고 마우스 입력으로 전환합니다.
void UNavalCombatSubsystem::ShowDefeatScreen()
// 이미 표시 중이면 다시 만들지 않습니다.
{
    // 위젯 클래스가 없거나 이미 표시 중이면 처리하지 않습니다.
    if (!PendingDefeatWidgetClass || IsValid(DefeatWidget))
    // 생성 불가를 처리합니다.
    {
        // 아무것도 하지 않습니다.
        return;
    // 생성 불가 처리를 마칩니다.
    }
    // 첫 번째 플레이어 컨트롤러를 찾습니다(하선 상태여도 동작).
    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    // 컨트롤러가 없으면 화면을 만들 수 없습니다.
    if (!PC)
    // 컨트롤러 누락을 처리합니다.
    {
        // 원인을 로그에 남깁니다.
        UE_LOG(LogEnemyCombat, Warning, TEXT("[NavalCombat] No PlayerController; defeat screen not shown."));
        // 처리를 마칩니다.
        return;
    // 컨트롤러 검사를 마칩니다.
    }
    // 결과 화면 위젯을 생성합니다.
    DefeatWidget = CreateWidget<UUserWidget>(PC, PendingDefeatWidgetClass);
    // 생성에 실패하면 안내만 남깁니다.
    if (!DefeatWidget)
    // 생성 실패를 처리합니다.
    {
        // 원인을 로그에 남깁니다.
        UE_LOG(LogEnemyCombat, Warning, TEXT("[NavalCombat] Failed to create defeat widget %s."), *GetNameSafe(PendingDefeatWidgetClass.Get()));
        // 처리를 마칩니다.
        return;
    // 생성 실패 처리를 마칩니다.
    }
    // 다른 화면보다 위에 표시합니다.
    DefeatWidget->AddToViewport(100);
    // 마우스 커서를 보이게 합니다.
    PC->SetShowMouseCursor(true);
    // UI 전용 입력 모드를 준비합니다.
    FInputModeUIOnly InputMode;
    // 결과 화면에 키보드 포커스를 줍니다.
    InputMode.SetWidgetToFocus(DefeatWidget->TakeWidget());
    // 마우스가 창 밖으로 잠기지 않게 합니다.
    InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    // 게임 입력 대신 결과 화면 입력을 받습니다.
    PC->SetInputMode(InputMode);
    // 표시를 로그에 남깁니다.
    UE_LOG(LogEnemyCombat, Log, TEXT("[NavalCombat] Defeat screen shown widget=%s"), *GetNameSafe(DefeatWidget.Get()));
// 결과 화면 표시를 마칩니다.
}

// 마지막 저장을 불러오고 플레이 맵을 다시 엽니다.
bool UNavalCombatSubsystem::ContinueFromLastSave(FString& FailReason)
// 시작 화면의 이어하기(LoadFromSlot → LV_MainMap)와 같은 경로를 사용합니다.
{
    // 실패 이유를 비웁니다.
    FailReason.Empty();
    // 프로젝트 게임 인스턴스를 찾습니다.
    UStarizonGameInstance* GI = GetWorld() ? Cast<UStarizonGameInstance>(GetWorld()->GetGameInstance()) : nullptr;
    // 게임 인스턴스가 없으면 불러올 수 없습니다.
    if (!GI)
    // 게임 인스턴스 누락을 처리합니다.
    {
        // 이유를 기록합니다.
        FailReason = TEXT("StarizonGameInstance를 찾을 수 없습니다.");
        // 실패를 반환합니다.
        return false;
    // 게임 인스턴스 검사를 마칩니다.
    }
    // 저장 파일이 없으면 이어할 수 없습니다.
    if (!GI->DoesSaveExist())
    // 저장 없음을 처리합니다.
    {
        // 이유를 기록합니다.
        FailReason = TEXT("이어할 저장이 없습니다.");
        // 실패를 반환합니다.
        return false;
    // 저장 없음 처리를 마칩니다.
    }
    // 마지막 저장의 진행·재고를 적용하고 항구 복원을 준비합니다.
    if (!GI->LoadFromSlot())
    // 불러오기 실패를 처리합니다.
    {
        // 이유를 기록합니다.
        FailReason = TEXT("저장을 불러오지 못했습니다.");
        // 실패를 반환합니다.
        return false;
    // 불러오기 실패 처리를 마칩니다.
    }
    // 결과 화면 기록을 로그에 남깁니다.
    UE_LOG(LogEnemyCombat, Log, TEXT("[NavalCombat] Continue from last save -> LV_MainMap"));
    // 플레이 맵을 다시 열어 저장된 항구로 복귀합니다.
    UGameplayStatics::OpenLevel(this, FName(TEXT("LV_MainMap")));
    // 성공을 반환합니다.
    return true;
// 이어하기를 마칩니다.
}

// 하나 이상의 유효한 교전 함선이 있는지 확인합니다.
bool UNavalCombatSubsystem::IsPlayerInCombat() const
// 무효 항목은 세지 않습니다.
{
    // 유효한 교전 함선이 하나라도 있으면 전투 중입니다.
    return GetEngagedEnemyCount() > 0;
// 전투 중 판정을 마칩니다.
}

// 유효한 교전 함선 수를 셉니다.
int32 UNavalCombatSubsystem::GetEngagedEnemyCount() const
// 제거되었거나 파괴된 함선은 제외합니다.
{
    // 유효 함선 수를 누적합니다.
    int32 Count = 0;
    // 교전 목록을 순회합니다.
    for (const TWeakObjectPtr<AEnemyShipPawn>& Enemy : EngagedEnemies)
    // 항목 검사를 시작합니다.
    {
        // 살아 있는 함선만 셉니다.
        if (Enemy.IsValid() && !Enemy->IsShipDestroyed())
        // 유효 항목을 처리합니다.
        {
            // 수를 늘립니다.
            ++Count;
        // 유효 항목 처리를 마칩니다.
        }
    // 항목 검사를 마칩니다.
    }
    // 유효 함선 수를 반환합니다.
    return Count;
// 수 세기를 마칩니다.
}

// 적 함선을 교전 중으로 등록합니다.
void UNavalCombatSubsystem::RegisterEngagement(AEnemyShipPawn* EnemyShip)
// 새로 등록된 경우에만 교전 시작을 알립니다.
{
    // 무효하거나 파괴된 함선은 등록하지 않습니다.
    if (!IsValid(EnemyShip) || EnemyShip->IsShipDestroyed())
    // 무효 함선을 처리합니다.
    {
        // 아무것도 하지 않습니다.
        return;
    // 무효 함선 처리를 마칩니다.
    }
    // 이미 등록된 함선인지 확인하며 추가합니다.
    bool bAlreadyEngaged = false;
    // 목록에 추가하고 기존 여부를 받습니다.
    EngagedEnemies.Add(TWeakObjectPtr<AEnemyShipPawn>(EnemyShip), &bAlreadyEngaged);
    // 이미 등록된 함선이면 다시 알리지 않습니다.
    if (bAlreadyEngaged)
    // 중복 등록을 처리합니다.
    {
        // 아무것도 하지 않습니다.
        return;
    // 중복 등록 처리를 마칩니다.
    }
    // 교전 시작을 기록합니다.
    UE_LOG(LogEnemyCombat, Log, TEXT("[NavalCombat] Engaged enemy=%s count=%d"), *EnemyShip->GetName(), GetEngagedEnemyCount());
    // 전투 상태 변화를 먼저 알립니다.
    RefreshCombatState();
    // 블루프린트에 교전 시작을 알립니다.
    OnEnemyEngaged.Broadcast(EnemyShip);
    // 메인 퀘스트 관리자를 찾습니다.
    UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    // 메인 퀘스트가 있으면 적 조우를 전달합니다.
    if (UMainQuestManager* MainQuest = GameInstance ? GameInstance->GetSubsystem<UMainQuestManager>() : nullptr)
    // 퀘스트 알림을 시작합니다.
    {
        // 현재 단계가 적 조우를 기다리면 대사가 시작됩니다.
        MainQuest->NotifyEnemyEngaged(EnemyShip);
    // 퀘스트 알림을 마칩니다.
    }
// 교전 등록을 마칩니다.
}

// 적 함선의 교전 등록을 해제합니다.
void UNavalCombatSubsystem::UnregisterEngagement(AEnemyShipPawn* EnemyShip)
// 목록에 있었던 경우에만 상태를 갱신합니다.
{
    // 목록에서 제거하고 제거 개수를 받습니다.
    const int32 Removed = EngagedEnemies.Remove(TWeakObjectPtr<AEnemyShipPawn>(EnemyShip));
    // 제거된 항목이 있으면 기록합니다.
    if (Removed > 0)
    // 해제 기록을 시작합니다.
    {
        // 교전 해제를 기록합니다.
        UE_LOG(LogEnemyCombat, Log, TEXT("[NavalCombat] Disengaged enemy=%s count=%d"), *GetNameSafe(EnemyShip), GetEngagedEnemyCount());
    // 해제 기록을 마칩니다.
    }
    // 무효 항목까지 정리하고 전투 종료를 알립니다.
    RefreshCombatState();
// 교전 해제를 마칩니다.
}

// 적 함선 파괴를 알립니다.
void UNavalCombatSubsystem::NotifyEnemyDestroyed(AEnemyShipPawn* EnemyShip)
// 적 함선의 일회성 파괴 정리에서만 호출합니다.
{
    // 파괴 기록을 남깁니다.
    UE_LOG(LogEnemyCombat, Log, TEXT("[NavalCombat] Enemy destroyed=%s"), *GetNameSafe(EnemyShip));
    // 블루프린트에 격파를 알립니다.
    OnEnemyDestroyed.Broadcast(EnemyShip);
    // 메인 퀘스트 관리자를 찾습니다.
    UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    // 메인 퀘스트가 있으면 격파를 전달합니다.
    if (UMainQuestManager* MainQuest = GameInstance ? GameInstance->GetSubsystem<UMainQuestManager>() : nullptr)
    // 퀘스트 알림을 시작합니다.
    {
        // 현재 목표가 적 격파이면 진행도가 오릅니다.
        MainQuest->NotifyEnemyShipDestroyed(EnemyShip);
    // 퀘스트 알림을 마칩니다.
    }
    // 교전 목록에서 제거하고 마지막 적이면 전투 종료를 알립니다(승패 유예는 6단계).
    UnregisterEngagement(EnemyShip);
// 파괴 알림을 마칩니다.
}

// 무효 항목을 정리하고 전투 상태 변화를 알립니다.
void UNavalCombatSubsystem::RefreshCombatState()
// 상태가 바뀐 경우에만 방송합니다.
{
    // 제거되었거나 파괴된 함선을 목록에서 지웁니다.
    for (auto It = EngagedEnemies.CreateIterator(); It; ++It)
    // 항목 정리를 시작합니다.
    {
        // 무효 항목을 제거합니다.
        if (!It->IsValid() || (*It)->IsShipDestroyed())
        // 무효 항목을 처리합니다.
        {
            // 목록에서 지웁니다.
            It.RemoveCurrent();
        // 무효 항목 처리를 마칩니다.
        }
    // 항목 정리를 마칩니다.
    }
    // 현재 전투 상태를 구합니다.
    const bool bInCombat = EngagedEnemies.Num() > 0;
    // 변화가 없으면 알리지 않습니다.
    if (bInCombat == bLastInCombat)
    // 동일 상태를 처리합니다.
    {
        // 아무것도 하지 않습니다.
        return;
    // 동일 상태 처리를 마칩니다.
    }
    // 새 상태를 기록합니다.
    bLastInCombat = bInCombat;
    // 전투 시작·종료를 기록합니다.
    UE_LOG(LogEnemyCombat, Log, TEXT("[NavalCombat] Combat %s"), bInCombat ? TEXT("STARTED") : TEXT("ENDED"));
    // 블루프린트에 상태 변화를 알립니다.
    OnCombatStateChanged.Broadcast(bInCombat);
// 상태 갱신을 마칩니다.
}
