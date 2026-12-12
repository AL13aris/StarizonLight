// 현재 월드에서 플레이어와 교전 중인 적 함선을 모아 전투 상태를 알려 주는 서브시스템을 선언합니다.

// 같은 헤더가 여러 번 포함되어도 선언을 한 번만 읽습니다.
#pragma once

// 기본 형식과 수학 도구를 포함합니다.
#include "CoreMinimal.h"
// 월드 단위 서브시스템 부모 클래스를 포함합니다.
#include "Subsystems/WorldSubsystem.h"
// 언리얼 헤더 도구가 생성한 리플렉션 선언을 마지막으로 포함합니다.
#include "NavalCombatSubsystem.generated.h"

// 적 AI([EnemyAI])·해상 전투([NavalCombat])·적 함선([EnemyShip]) 로그가 함께 쓰는 공용 카테고리를 선언합니다.
DECLARE_LOG_CATEGORY_EXTERN(LogEnemyCombat, Log, All);

// 교전 대상인 적 함선을 전방 선언합니다.
class AEnemyShipPawn;
// 패배 결과 화면 위젯을 전방 선언합니다.
class UUserWidget;

// 전투 시작(true)과 종료(false)를 알리는 블루프린트 이벤트 형식을 선언합니다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNavalCombatStateChanged, bool, bInCombat);
// 적 함선 하나에 대한 교전 시작·격파 알림 형식을 선언합니다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNavalEnemyShipEvent, AEnemyShipPawn*, EnemyShip);
// 플레이어 함선 격침(패배)을 알리는 블루프린트 이벤트 형식을 선언합니다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnNavalPlayerDefeated);

// 해상 전투 상태를 보관하는 월드 서브시스템을 등록합니다.
UCLASS()
// 맵이 다시 로드되면 자동으로 초기화되며 저장 대상이 아닙니다.
class GAMECAPSTONE_API UNavalCombatSubsystem : public UWorldSubsystem
// 서브시스템 선언을 시작합니다.
{
    // 언리얼의 생성과 리플렉션 코드를 삽입합니다.
    GENERATED_BODY()

// 외부에서 사용할 조회·알림 함수를 공개합니다.
public:
    // 하나 이상의 적 함선이 교전·추격 중이면 전투 중으로 판정합니다.
    UFUNCTION(BlueprintPure, Category = "Naval Combat")
    // 하선·입항 잠금에 사용할 전투 중 여부를 반환합니다.
    bool IsPlayerInCombat() const;

    // 현재 교전 중인 적 함선 수를 블루프린트에서 조회할 수 있게 합니다.
    UFUNCTION(BlueprintPure, Category = "Naval Combat")
    // 유효한 교전 함선 수를 반환합니다.
    int32 GetEngagedEnemyCount() const;

    // 적 AI가 교전·추격 상태에 들어갈 때 호출합니다.
    void RegisterEngagement(AEnemyShipPawn* EnemyShip);
    // 적 AI가 교전에서 벗어나거나 제거될 때 호출합니다.
    void UnregisterEngagement(AEnemyShipPawn* EnemyShip);
    // 적 함선이 파괴될 때 함선당 한 번 호출합니다.
    void NotifyEnemyDestroyed(AEnemyShipPawn* EnemyShip);

    // 전투 시작·종료 시 블루프린트가 받을 이벤트입니다.
    UPROPERTY(BlueprintAssignable, Category = "Naval Combat")
    // true는 전투 시작, false는 전투 종료를 뜻합니다.
    FOnNavalCombatStateChanged OnCombatStateChanged;

    // 적 함선이 교전을 시작할 때 블루프린트가 받을 이벤트입니다.
    UPROPERTY(BlueprintAssignable, Category = "Naval Combat")
    // 같은 함선이 복귀 후 다시 교전하면 다시 호출됩니다.
    FOnNavalEnemyShipEvent OnEnemyEngaged;

    // 적 함선이 격파될 때 블루프린트가 받을 이벤트입니다.
    UPROPERTY(BlueprintAssignable, Category = "Naval Combat")
    // 함선당 한 번 호출됩니다.
    FOnNavalEnemyShipEvent OnEnemyDestroyed;

    // 플레이어 함선이 격침되어 패배했을 때 블루프린트가 받을 이벤트입니다(적과 동시 격침도 패배).
    UPROPERTY(BlueprintAssignable, Category = "Naval Combat")
    // 월드당 한 번 호출됩니다.
    FOnNavalPlayerDefeated OnPlayerDefeated;

    // 플레이어 패배 여부를 블루프린트에서 조회할 수 있게 합니다.
    UFUNCTION(BlueprintPure, Category = "Naval Combat")
    // 패배 후에는 진행 자동 저장이 차단됩니다.
    bool IsPlayerDefeated() const { return bPlayerDefeated; }

    // 플레이어 함선 파괴 시 호출되어 패배를 확정하고 지연 후 결과 화면을 띄웁니다.
    void NotifyPlayerShipDestroyed(AActor* PlayerShip, TSubclassOf<UUserWidget> DefeatWidgetClass, float ScreenDelay);

    // 결과 화면 버튼에서 호출해 마지막 저장을 불러오고 플레이 맵을 다시 엽니다(기존 이어하기와 같은 경로).
    UFUNCTION(BlueprintCallable, Category = "Naval Combat")
    // 저장이 없거나 불러오기에 실패하면 거짓과 이유를 반환합니다.
    bool ContinueFromLastSave(FString& FailReason);

// 서브시스템 수명 주기를 확장합니다.
protected:
    // 게임·PIE 월드에서만 생성하여 에디터 미리보기 월드에는 만들지 않습니다.
    virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
    // 월드 종료 시 교전 목록을 비웁니다.
    virtual void Deinitialize() override;

// 내부 상태를 숨깁니다.
private:
    // 무효 항목을 정리하고 전투 상태 변화가 있으면 알립니다.
    void RefreshCombatState();

    // 교전 중인 적 함선 목록입니다.
    TSet<TWeakObjectPtr<AEnemyShipPawn>> EngagedEnemies;
    // 마지막으로 알린 전투 상태입니다.
    bool bLastInCombat = false;
    // 플레이어 패배가 확정되었는지 기록합니다.
    bool bPlayerDefeated = false;
    // 결과 화면을 띄울 지연 타이머입니다.
    FTimerHandle DefeatScreenTimer;
    // 지연 후 생성할 결과 화면 위젯 클래스입니다.
    UPROPERTY(Transient)
    // 플레이어 함선 BP에서 전달받습니다.
    TSubclassOf<UUserWidget> PendingDefeatWidgetClass;
    // 생성한 결과 화면 위젯을 가비지 수집에서 보호합니다.
    UPROPERTY(Transient)
    // 화면에 표시된 결과 위젯입니다.
    TObjectPtr<UUserWidget> DefeatWidget;
    // 결과 화면을 만들고 마우스 입력으로 전환합니다.
    void ShowDefeatScreen();
// 서브시스템 선언을 마칩니다.
};
