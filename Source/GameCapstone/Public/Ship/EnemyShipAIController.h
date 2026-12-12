// 적 함선을 빙의하여 감지·접근·추격·복귀 상태를 판단하는 AI 컨트롤러를 선언합니다.

// 같은 헤더가 여러 번 포함되어도 선언을 한 번만 읽습니다.
#pragma once

// 기본 형식과 수학 도구를 포함합니다.
#include "CoreMinimal.h"
// 언리얼 AI 컨트롤러 부모 클래스를 포함합니다.
#include "AIController.h"
// 언리얼 헤더 도구가 생성한 리플렉션 선언을 마지막으로 포함합니다.
#include "EnemyShipAIController.generated.h"

// 조종할 적 함선을 전방 선언합니다.
class AEnemyShipPawn;
// 추적할 플레이어 함선을 전방 선언합니다.
class APlayerShipPawn;

// 적 함선 AI의 현재 행동 단계를 블루프린트에서도 읽을 수 있게 등록합니다.
UENUM(BlueprintType)
// 적 함선 AI 상태 목록을 정의합니다.
enum class EEnemyShipAIState : uint8
// 상태 목록을 시작합니다.
{
    // 원래 해역에서 대기하며 플레이어의 해역 체류를 감시합니다.
    Idle UMETA(DisplayName = "대기"),
    // 해역 안의 플레이어 함선에 접근하고 근접하면 현측을 돌려 사격합니다.
    Engage UMETA(DisplayName = "교전"),
    // 해역 밖으로 나간 플레이어를 제한 시간 동안 추격합니다.
    Chase UMETA(DisplayName = "추격"),
    // 원래 해역의 기준 위치로 돌아갑니다.
    Return UMETA(DisplayName = "복귀"),
    // 기준 위치에 도착한 생존 함선이 정지한 채 체력을 점진 회복합니다.
    Recover UMETA(DisplayName = "회복"),
    // 파괴되어 더 이상 판단하지 않습니다.
    Dead UMETA(DisplayName = "파괴")
// 상태 목록을 마칩니다.
};

// 적 함선 전용 AI 컨트롤러를 블루프린트 파생 가능하게 등록합니다.
UCLASS(Blueprintable)
// 언리얼 AI 컨트롤러를 상속하여 C++ 상태기계로 함선을 조종합니다.
class GAMECAPSTONE_API AEnemyShipAIController : public AAIController
// 컨트롤러 선언을 시작합니다.
{
    // 언리얼의 생성과 리플렉션 코드를 삽입합니다.
    GENERATED_BODY()

// 외부에서 호출할 함수를 공개합니다.
public:
    // 판단 주기와 기본값을 준비합니다.
    AEnemyShipAIController();

    // 현재 AI 상태를 블루프린트와 디버그 표시에서 조회할 수 있게 합니다.
    UFUNCTION(BlueprintPure, Category = "Enemy AI")
    // 현재 상태를 반환합니다.
    EEnemyShipAIState GetAIState() const { return State; }

    // 적 함선이 피해를 받았을 때 호출되어 대기·복귀 중에도 교전을 시작합니다.
    void NotifyShipDamaged();

    // 적 함선이 파괴되었을 때 호출되어 판단을 멈추고 교전 등록을 해제합니다.
    void NotifyShipDestroyed();

    // 판단 간격(초)이며 짧을수록 조향이 정밀하지만 계산이 늘어납니다.
    UPROPERTY(EditDefaultsOnly, Category = "Enemy AI", meta = (ClampMin = "0.05", Units = "s"))
    // 0.2초마다 상태와 조향을 갱신합니다.
    float DecisionInterval = 0.2f;

    // 이동 진단 로그(거리·방위차·돛·바람 보정·추진력)를 출력할지 정합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Enemy AI|Debug")
    // 문제 확인 중에는 켜 두고, 확인이 끝나면 BP에서 끌 수 있습니다.
    bool bLogMovementDebug = true;

    // 이동 진단 로그의 최소 출력 간격(초)입니다.
    UPROPERTY(EditDefaultsOnly, Category = "Enemy AI|Debug", meta = (ClampMin = "0.2", Units = "s"))
    // 로그 폭주를 막기 위해 1초 간격으로 출력합니다.
    float MovementDebugInterval = 1.f;

    // AI의 자동 발사를 켤지 정하며 이동 문제를 발사와 분리해 시험할 때 끕니다.
    UPROPERTY(EditDefaultsOnly, Category = "Enemy AI|Debug")
    // 기본은 발사를 사용합니다.
    bool bEnableFiring = true;

// 빙의와 종료 처리 지점을 확장합니다.
protected:
    // 적 함선을 빙의할 때 상태기계 타이머를 시작합니다.
    virtual void OnPossess(APawn* InPawn) override;
    // 빙의 해제 시 타이머와 교전 등록을 정리합니다.
    virtual void OnUnPossess() override;
    // 레벨 종료나 제거 시 타이머와 교전 등록을 정리합니다.
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

// 내부 판단 함수를 숨깁니다.
private:
    // 주기적으로 상태를 판단하고 조향을 갱신합니다.
    void UpdateAI();
    // 상태를 바꾸고 교전 등록과 로그를 함께 처리합니다.
    void SetState(EEnemyShipAIState NewState, const TCHAR* Reason);
    // 살아 있는 플레이어 함선을 찾아 캐시합니다.
    APlayerShipPawn* FindTargetShip();
    // 지정한 월드 위치로 뱃머리를 돌리고 돛 출력을 설정합니다.
    void SteerTowards(const FVector& WorldLocation, float SailPower);
    // 지정한 방위(도)로 뱃머리를 돌리고 돛 출력을 설정합니다.
    void SteerToYaw(float DesiredYaw, float SailPower);
    // 표적을 좌우 현측에 두도록 진행 방향을 정하고 거리를 유지합니다.
    void SteerForBroadside(const AActor* Target);
    // 거리에 따라 속도를 줄이며 표적을 향합니다.
    void ApproachTarget(const AActor* Target, float Distance);
    // 목표 전진 속도(cm/s)에 맞는 돛 출력을 최소 조향 돛~MaxSail 사이로 구합니다.
    float SailForSpeed(float DesiredSpeed, float MaxSail) const;
    // 재교전 시 추격 누적 시간을 제한 − 유예 이하로 되돌려 최소 추격 시간을 보장합니다.
    void GrantReengageGrace();
    // 대기·회복 중 해역 체류를 감시해 교전 전환 여부를 반환합니다.
    bool UpdateDwellDetection(bool bTargetInTerritory, float DeltaSeconds);
    // 돛과 조향을 0으로 만들어 정지합니다.
    void StopShip();
    // 두 위치의 수평 거리를 계산합니다.
    static float HorizontalDistance(const FVector& A, const FVector& B);
    // 현재 교전 중(교전·추격)인 상태인지 확인합니다.
    static bool IsCombatState(EEnemyShipAIState InState);

    // 조종 중인 적 함선을 약하게 참조합니다.
    TWeakObjectPtr<AEnemyShipPawn> EnemyShip;
    // 추적 중인 플레이어 함선을 약하게 참조합니다.
    TWeakObjectPtr<APlayerShipPawn> TargetShip;
    // 주기 판단 타이머 핸들입니다.
    FTimerHandle DecisionTimer;
    // 현재 AI 상태입니다.
    EEnemyShipAIState State = EEnemyShipAIState::Idle;
    // 플레이어가 해역 안에 연속으로 머문 시간입니다.
    float DwellElapsed = 0.f;
    // 이번 조우에서 누적된 해역 밖 추격 시간이며 Home 도착 전에는 초기화하지 않습니다.
    float ChaseElapsed = 0.f;
    // 마지막 판단 시각입니다.
    double LastDecisionTime = -1.0;
    // 다음 판단에서 피격에 의한 교전 시작을 처리할지 기록합니다.
    bool bPendingDamageEngage = false;
    // 현측 기동에서 표적을 둘 쪽(+1 왼쪽, -1 오른쪽, 0 미선택)이며 기동 중에는 바꾸지 않아 좌우 반복 전환을 막습니다.
    float BroadsideSide = 0.f;
    // 표적을 지나쳐 선회 재접근 중인지 기록합니다.
    bool bTurningBack = false;
    // 마지막 판단의 원래 위치↔플레이어 거리입니다(진단 로그용, 표적 없으면 -1).
    float LastHomeToTargetDistance = -1.f;
    // 마지막 조향의 목표 방위입니다(진단 로그용).
    float LastDesiredYaw = 0.f;
    // 마지막 조향의 방위차입니다(진단 로그용).
    float LastDeltaYaw = 0.f;
    // 마지막 이동 진단 로그 시각입니다.
    double LastMovementLogTime = -1000.0;
    // 판단 주기마다 이동 상태를 제한된 간격으로 기록합니다.
    void LogMovementDebug(const AActor* Target, double Now);
// 컨트롤러 선언을 마칩니다.
};
