// 적 함선의 감지·접근·추격·복귀 상태기계를 구현합니다.

// 이 구현에 대응하는 컨트롤러 선언을 포함합니다.
#include "Ship/EnemyShipAIController.h"
// 조종 대상인 적 함선과 설정값을 포함합니다.
#include "Ship/EnemyShipPawn.h"
// 추적 대상인 플레이어 함선을 포함합니다.
#include "Ship/PlayerShipPawn.h"
// 교전 상태를 보관하는 월드 서브시스템을 포함합니다.
#include "Ship/NavalCombatSubsystem.h"
// 플레이어 폰 조회 도구를 포함합니다.
#include "Kismet/GameplayStatics.h"
// 월드의 액터 순회 도구를 포함합니다.
#include "EngineUtils.h"
// 타이머 관리자를 사용하기 위해 월드를 포함합니다.
#include "Engine/World.h"
// 타이머 관리자 선언을 포함합니다.
#include "TimerManager.h"

// 상태 이름을 로그용 문자열로 바꿉니다.
static const TCHAR* EnemyStateName(EEnemyShipAIState InState)
// 상태별 이름 반환을 시작합니다.
{
    // 상태마다 고정된 영문 이름을 반환합니다.
    switch (InState)
    // 상태 분기를 시작합니다.
    {
    // 대기 상태 이름입니다.
    case EEnemyShipAIState::Idle: return TEXT("Idle");
    // 교전 상태 이름입니다.
    case EEnemyShipAIState::Engage: return TEXT("Engage");
    // 추격 상태 이름입니다.
    case EEnemyShipAIState::Chase: return TEXT("Chase");
    // 복귀 상태 이름입니다.
    case EEnemyShipAIState::Return: return TEXT("Return");
    // 회복 상태 이름입니다.
    case EEnemyShipAIState::Recover: return TEXT("Recover");
    // 파괴 상태 이름입니다.
    case EEnemyShipAIState::Dead: return TEXT("Dead");
    // 상태 분기를 마칩니다.
    }
    // 알 수 없는 값은 별도 이름으로 표시합니다.
    return TEXT("Unknown");
// 상태 이름 반환을 마칩니다.
}

// 컨트롤러 기본값을 준비합니다.
AEnemyShipAIController::AEnemyShipAIController()
// 판단은 타이머로 수행하므로 컨트롤러 Tick은 끕니다.
{
    // 매 프레임 갱신 대신 판단 타이머를 사용합니다.
    PrimaryActorTick.bCanEverTick = false;
// 생성자 처리를 마칩니다.
}

// 적 함선을 빙의할 때 상태기계를 시작합니다.
void AEnemyShipAIController::OnPossess(APawn* InPawn)
// 부모 빙의 처리를 먼저 완료합니다.
{
    // 언리얼 기본 빙의 처리를 실행합니다.
    Super::OnPossess(InPawn);
    // 빙의한 폰이 적 함선인지 확인해 보관합니다.
    EnemyShip = Cast<AEnemyShipPawn>(InPawn);
    // 적 함선이 아니면 이 컨트롤러로 조종하지 않습니다.
    if (!EnemyShip.IsValid())
    // 잘못된 빙의 대상을 처리합니다.
    {
        // BP에서 다른 폰에 이 컨트롤러를 지정한 설정을 알립니다.
        UE_LOG(LogEnemyCombat, Warning, TEXT("[EnemyAI] Possessed pawn is not an EnemyShipPawn: %s"), *GetNameSafe(InPawn));
        // 판단 타이머를 시작하지 않습니다.
        return;
    // 대상 검사를 마칩니다.
    }
    // 새 빙의마다 상태와 누적 시간을 초기화합니다.
    State = EEnemyShipAIState::Idle;
    // 해역 체류 시간을 초기화합니다.
    DwellElapsed = 0.f;
    // 추격 누적 시간을 초기화합니다.
    ChaseElapsed = 0.f;
    // 첫 판단의 경과 시간을 판단 간격으로 쓰도록 표시합니다.
    LastDecisionTime = -1.0;
    // 이전 피격 요청을 지웁니다.
    bPendingDamageEngage = false;
    // 1단계 확인용으로 빙의 성공과 복귀 기준을 기록합니다.
    UE_LOG(LogEnemyCombat, Log, TEXT("[EnemyAI] Possessed controller=%s ship=%s home=%s territory=%.0f"), *GetName(), *EnemyShip->GetName(), *EnemyShip->GetHomeTransform().GetLocation().ToString(), EnemyShip->TerritoryRadius);
    // 이미 파괴된 함선이면 판단을 시작하지 않습니다.
    if (EnemyShip->IsShipDestroyed())
    // 파괴된 함선을 처리합니다.
    {
        // 파괴 상태로 표시하고 종료합니다.
        NotifyShipDestroyed();
        // 타이머를 시작하지 않습니다.
        return;
    // 파괴 검사를 마칩니다.
    }
    // 월드가 있을 때만 판단 타이머를 시작합니다.
    if (UWorld* World = GetWorld())
    // 타이머 등록을 시작합니다.
    {
        // 판단 간격이 너무 짧아지지 않게 보정합니다.
        const float Interval = FMath::Max(DecisionInterval, 0.05f);
        // 일정 간격으로 상태를 판단합니다.
        World->GetTimerManager().SetTimer(DecisionTimer, this, &AEnemyShipAIController::UpdateAI, Interval, true);
    // 타이머 등록을 마칩니다.
    }
// 빙의 처리를 마칩니다.
}

// 빙의 해제 시 판단과 교전 등록을 정리합니다.
void AEnemyShipAIController::OnUnPossess()
// 정리 후 부모 처리를 실행합니다.
{
    // 판단 타이머를 멈춥니다.
    GetWorldTimerManager().ClearTimer(DecisionTimer);
    // 교전 중이었다면 전투 상태에서 이 함선을 제거합니다.
    if (IsCombatState(State) && EnemyShip.IsValid())
    // 교전 해제를 시작합니다.
    {
        // 월드 서브시스템이 남아 있을 때만 해제합니다.
        if (UNavalCombatSubsystem* Combat = GetWorld() ? GetWorld()->GetSubsystem<UNavalCombatSubsystem>() : nullptr)
        // 서브시스템 호출을 시작합니다.
        {
            // 교전 목록에서 이 함선을 제거합니다.
            Combat->UnregisterEngagement(EnemyShip.Get());
        // 서브시스템 호출을 마칩니다.
        }
    // 교전 해제를 마칩니다.
    }
    // 빙의가 끝났으므로 대기 상태로 되돌립니다.
    State = EEnemyShipAIState::Idle;
    // 조종 대상 참조를 지웁니다.
    EnemyShip.Reset();
    // 언리얼 기본 빙의 해제를 실행합니다.
    Super::OnUnPossess();
// 빙의 해제 처리를 마칩니다.
}

// 컨트롤러 제거 시 타이머와 교전 등록을 정리합니다.
void AEnemyShipAIController::EndPlay(const EEndPlayReason::Type EndPlayReason)
// 정리 후 부모 처리를 실행합니다.
{
    // 판단 타이머를 멈춥니다.
    GetWorldTimerManager().ClearTimer(DecisionTimer);
    // 교전 중 제거되면 전투 상태가 남지 않게 해제합니다.
    if (IsCombatState(State) && EnemyShip.IsValid())
    // 교전 해제를 시작합니다.
    {
        // 월드 서브시스템이 남아 있을 때만 해제합니다.
        if (UNavalCombatSubsystem* Combat = GetWorld() ? GetWorld()->GetSubsystem<UNavalCombatSubsystem>() : nullptr)
        // 서브시스템 호출을 시작합니다.
        {
            // 교전 목록에서 이 함선을 제거합니다.
            Combat->UnregisterEngagement(EnemyShip.Get());
        // 서브시스템 호출을 마칩니다.
        }
    // 교전 해제를 마칩니다.
    }
    // 언리얼 기본 종료 처리를 실행합니다.
    Super::EndPlay(EndPlayReason);
// 종료 처리를 마칩니다.
}

// 피격 시 다음 판단에서 교전을 시작하도록 요청합니다.
void AEnemyShipAIController::NotifyShipDamaged()
// 대기와 복귀 중일 때만 의미가 있습니다.
{
    // 파괴된 뒤의 피격 알림은 무시합니다.
    if (State == EEnemyShipAIState::Dead)
    // 파괴 상태를 처리합니다.
    {
        // 아무것도 하지 않습니다.
        return;
    // 파괴 검사를 마칩니다.
    }
    // 대기·복귀 중이면 다음 판단에서 교전으로 전환합니다.
    bPendingDamageEngage = true;
// 피격 알림 처리를 마칩니다.
}

// 함선 파괴 시 판단을 멈춥니다.
void AEnemyShipAIController::NotifyShipDestroyed()
// 교전 목록 해제와 격파 알림은 적 함선이 서브시스템에 직접 전달합니다.
{
    // 판단 타이머를 멈춥니다.
    GetWorldTimerManager().ClearTimer(DecisionTimer);
    // 이미 파괴 상태면 반복 기록하지 않습니다.
    if (State == EEnemyShipAIState::Dead)
    // 반복 호출을 처리합니다.
    {
        // 아무것도 하지 않습니다.
        return;
    // 반복 검사를 마칩니다.
    }
    // 이전 상태를 로그에 남깁니다.
    UE_LOG(LogEnemyCombat, Log, TEXT("[EnemyAI] State %s -> Dead (ship destroyed) ship=%s"), EnemyStateName(State), *GetNameSafe(EnemyShip.Get()));
    // 파괴 상태로 고정합니다.
    State = EEnemyShipAIState::Dead;
    // 피격 요청을 지웁니다.
    bPendingDamageEngage = false;
// 파괴 처리를 마칩니다.
}

// 주기적으로 상태를 판단합니다.
void AEnemyShipAIController::UpdateAI()
// 대상 조회 → 피격 처리 → 상태별 판단 순서로 진행합니다.
{
    // 조종할 함선을 가져옵니다.
    AEnemyShipPawn* Ship = EnemyShip.Get();
    // 함선이 없거나 파괴되었으면 판단을 멈춥니다.
    if (!IsValid(Ship) || Ship->IsShipDestroyed())
    // 판단 불가 상태를 처리합니다.
    {
        // 파괴 상태로 정리합니다.
        NotifyShipDestroyed();
        // 이번 판단을 마칩니다.
        return;
    // 함선 검사를 마칩니다.
    }
    // 현재 시각을 읽습니다.
    const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
    // 지난 판단 이후 실제 경과 시간을 구하고 첫 판단은 판단 간격을 사용합니다.
    const float DeltaSeconds = LastDecisionTime < 0.0 ? DecisionInterval : static_cast<float>(Now - LastDecisionTime);
    // 이번 판단 시각을 기록합니다.
    LastDecisionTime = Now;

    // 살아 있는 플레이어 함선을 찾습니다.
    APlayerShipPawn* Target = FindTargetShip();
    // 원래 해역 중심을 읽습니다.
    const FVector Home = Ship->GetHomeTransform().GetLocation();
    // 원래 위치에서 플레이어 함선까지의 수평 거리를 구하고 표적이 없으면 -1로 둡니다.
    LastHomeToTargetDistance = IsValid(Target) ? HorizontalDistance(Target->GetActorLocation(), Home) : -1.f;
    // 플레이어 함선이 원래 해역 안에 있는지 판정합니다.
    const bool bTargetInTerritory = IsValid(Target) && LastHomeToTargetDistance <= Ship->TerritoryRadius;
    // 교전 중 추격으로 바꿀 만큼 해역 경계 여유 밖으로 나갔는지 판정합니다.
    const bool bTargetBeyondExitMargin = IsValid(Target) && LastHomeToTargetDistance > Ship->TerritoryRadius + Ship->TerritoryExitMargin;
    // 적 함선과 플레이어 함선 사이의 수평 거리를 구합니다.
    const float TargetDistance = IsValid(Target) ? HorizontalDistance(Target->GetActorLocation(), Ship->GetActorLocation()) : -1.f;

    // 피격 요청이 있으면 대기·복귀 중에도 교전을 시작합니다.
    if (bPendingDamageEngage)
    // 피격 처리를 시작합니다.
    {
        // 요청을 한 번만 처리합니다.
        bPendingDamageEngage = false;
        // 대상이 있고 아직 교전 중이 아니면 교전으로 전환합니다.
        if (IsValid(Target) && (State == EEnemyShipAIState::Idle || State == EEnemyShipAIState::Return || State == EEnemyShipAIState::Recover))
        // 교전 전환을 시작합니다.
        {
            // 재교전 직후 추격 제한에 바로 걸리지 않도록 최소 추격 시간을 보장합니다.
            GrantReengageGrace();
            // 피격을 이유로 교전합니다.
            SetState(EEnemyShipAIState::Engage, TEXT("damaged"));
        // 교전 전환을 마칩니다.
        }
    // 피격 처리를 마칩니다.
    }

    // 상태별로 판단합니다.
    switch (State)
    // 상태 분기를 시작합니다.
    {
    // 대기: 원래 해역에서 정지한 채 플레이어 체류를 감시합니다.
    case EEnemyShipAIState::Idle:
        // 대기 중에는 움직이지 않습니다.
        StopShip();
        // 해역 체류가 기준을 넘으면 교전으로 전환합니다.
        UpdateDwellDetection(bTargetInTerritory, DeltaSeconds);
        // 대기 판단을 마칩니다.
        break;

    // 회복: 기준 위치에서 정지한 채 체력을 점진 회복합니다.
    case EEnemyShipAIState::Recover:
        // 회복 중에는 움직이지 않습니다.
        StopShip();
        // 해역 체류가 기준을 넘으면 회복을 멈추고 교전합니다.
        if (UpdateDwellDetection(bTargetInTerritory, DeltaSeconds))
        // 교전 전환을 처리합니다.
        {
            // 이번 판단을 마칩니다.
            break;
        // 교전 전환 처리를 마칩니다.
        }
        // 초당 회복량에 경과 시간을 곱해 회복합니다.
        Ship->RestoreEnemyHealth(Ship->RecoveryHealthPerSecond * DeltaSeconds);
        // 가득 찼으면 대기로 돌아갑니다.
        if (Ship->IsEnemyHealthFull())
        // 회복 완료를 처리합니다.
        {
            // 회복 완료를 이유로 대기합니다.
            SetState(EEnemyShipAIState::Idle, TEXT("fully recovered"));
        // 회복 완료 처리를 마칩니다.
        }
        // 회복 판단을 마칩니다.
        break;

    // 교전: 해역 안의 플레이어에게 접근합니다.
    case EEnemyShipAIState::Engage:
        // 대상이 사라지면 복귀합니다.
        if (!IsValid(Target))
        // 대상 상실을 처리합니다.
        {
            // 대상 상실을 이유로 복귀합니다.
            SetState(EEnemyShipAIState::Return, TEXT("target lost"));
        // 대상 상실 처리를 마칩니다.
        }
        // 대상이 해역 반경 + 경계 여유 밖으로 나가면 추격으로 바꿉니다.
        else if (bTargetBeyondExitMargin)
        // 해역 이탈을 처리합니다.
        {
            // 해역 이탈을 이유로 추격합니다.
            SetState(EEnemyShipAIState::Chase, TEXT("target left territory"));
        // 해역 이탈 처리를 마칩니다.
        }
        // 해역(경계 여유 포함) 안이면 접근하거나 현측 기동을 합니다.
        else
        // 교전 기동을 시작합니다.
        {
            // 근접 거리 안이면 현측 기동, 밖이면 감속하며 접근합니다.
            if (TargetDistance <= Ship->EngageHoldDistance)
            // 현측 기동을 시작합니다.
            {
                // 표적을 좌우 현측에 두도록 조향하고 속도를 낮게 유지합니다.
                SteerForBroadside(Target);
            // 현측 기동을 마칩니다.
            }
            // 먼 표적을 처리합니다.
            else
            // 접근을 시작합니다.
            {
                // 거리에 따라 속도를 줄이며 표적을 향합니다.
                ApproachTarget(Target, TargetDistance);
            // 접근을 마칩니다.
            }
            // 발사가 켜져 있으면 사거리·현측 각도·재장전 조건이 맞을 때 발사합니다.
            if (bEnableFiring)
            // 발사 시도를 시작합니다.
            {
                // 조건을 통과하면 해당 현측을 발사합니다.
                Ship->TryFireAtTarget(Target);
            // 발사 시도를 마칩니다.
            }
        // 교전 기동을 마칩니다.
        }
        // 교전 판단을 마칩니다.
        break;

    // 추격: 해역 밖의 플레이어를 제한 시간 동안 쫓습니다.
    case EEnemyShipAIState::Chase:
        // 이번 조우의 추격 시간을 누적합니다.
        ChaseElapsed += DeltaSeconds;
        // 대상이 사라지면 복귀합니다.
        if (!IsValid(Target))
        // 대상 상실을 처리합니다.
        {
            // 대상 상실을 이유로 복귀합니다.
            SetState(EEnemyShipAIState::Return, TEXT("target lost"));
        // 대상 상실 처리를 마칩니다.
        }
        // 제한 시간을 넘으면 복귀합니다.
        else if (ChaseElapsed >= Ship->ChaseTimeLimit)
        // 시간 초과를 처리합니다.
        {
            // 추격 제한을 이유로 복귀합니다.
            SetState(EEnemyShipAIState::Return, TEXT("chase time limit"));
        // 시간 초과 처리를 마칩니다.
        }
        // 대상이 해역으로 돌아오면 교전으로 바꾸며 추격 시간은 유지합니다.
        else if (bTargetInTerritory)
        // 해역 복귀를 처리합니다.
        {
            // 대상 재진입을 이유로 교전합니다.
            SetState(EEnemyShipAIState::Engage, TEXT("target re-entered territory"));
        // 해역 복귀 처리를 마칩니다.
        }
        // 그 외에는 거리에 따라 속도를 조절하며 쫓습니다.
        else
        // 추격 조향을 시작합니다.
        {
            // 가까우면 현측 기동, 멀면 감속 접근으로 쫓습니다(지나침 방지).
            if (TargetDistance <= Ship->EngageHoldDistance)
            // 근접 추격을 시작합니다.
            {
                // 표적을 현측에 두며 속도를 낮게 유지합니다.
                SteerForBroadside(Target);
            // 근접 추격을 마칩니다.
            }
            // 먼 표적을 처리합니다.
            else
            // 원거리 추격을 시작합니다.
            {
                // 거리에 따라 속도를 줄이며 표적을 향합니다.
                ApproachTarget(Target, TargetDistance);
            // 원거리 추격을 마칩니다.
            }
            // 발사가 켜져 있으면 추격 중에도 현측 각도에 들어올 때 발사합니다.
            if (bEnableFiring)
            // 발사 시도를 시작합니다.
            {
                // 조건을 통과하면 해당 현측을 발사합니다.
                Ship->TryFireAtTarget(Target);
            // 발사 시도를 마칩니다.
            }
        // 추격 조향을 마칩니다.
        }
        // 추격 판단을 마칩니다.
        break;

    // 복귀: 원래 해역 기준점으로 돌아갑니다.
    case EEnemyShipAIState::Return:
        // 복귀 중 플레이어 함선이 가까우면 다시 교전하며 최소 추격 시간을 보장합니다.
        if (IsValid(Target) && TargetDistance <= Ship->ReturnReengageDistance)
        // 근접 재교전을 처리합니다.
        {
            // 재교전 직후 추격 제한에 바로 걸리지 않도록 유예를 줍니다.
            GrantReengageGrace();
            // 근접을 이유로 교전합니다.
            SetState(EEnemyShipAIState::Engage, TEXT("target close while returning"));
        // 근접 재교전 처리를 마칩니다.
        }
        // 기준점에 도착하면 정지하고 대기합니다.
        else if (HorizontalDistance(Ship->GetActorLocation(), Home) <= Ship->ReturnAcceptanceRadius)
        // 도착을 처리합니다.
        {
            // 배를 세웁니다.
            StopShip();
            // 조우가 끝났으므로 추격 누적 시간을 초기화합니다.
            ChaseElapsed = 0.f;
            // 체류 시간도 처음부터 다시 셉니다.
            DwellElapsed = 0.f;
            // 체력이 줄었으면 회복, 가득 찼으면 대기로 전환합니다.
            SetState(Ship->IsEnemyHealthFull() ? EEnemyShipAIState::Idle : EEnemyShipAIState::Recover, TEXT("home reached"));
        // 도착 처리를 마칩니다.
        }
        // 복귀 중에도 대상이 해역 안에 있으면 다시 교전하며 최소 추격 시간을 보장합니다.
        else if (bTargetInTerritory)
        // 해역 내 대상을 처리합니다.
        {
            // 재교전 직후 추격 제한에 바로 걸리지 않도록 유예를 줍니다.
            GrantReengageGrace();
            // 해역 내 대상을 이유로 교전합니다.
            SetState(EEnemyShipAIState::Engage, TEXT("target in territory while returning"));
        // 해역 내 대상 처리를 마칩니다.
        }
        // 그 외에는 기준점으로 항해합니다.
        else
        // 복귀 조향을 시작합니다.
        {
            // 기준점까지의 거리를 구합니다.
            const float HomeDistance = HorizontalDistance(Ship->GetActorLocation(), Home);
            // 50미터 안에서는 목표 속도를 낮춰 기준점을 지나치지 않게 합니다.
            const float DesiredSpeed = FMath::Lerp(200.f, Ship->GetMaxSpeed() > 0.f ? Ship->GetMaxSpeed() : 1500.f, FMath::Clamp(HomeDistance / 5000.f, 0.f, 1.f));
            // 목표 속도에 맞춘 돛 출력으로 기준점을 향합니다.
            SteerTowards(Home, SailForSpeed(DesiredSpeed, Ship->ReturnSailPower));
        // 복귀 조향을 마칩니다.
        }
        // 복귀 판단을 마칩니다.
        break;

    // 파괴 상태는 판단하지 않습니다.
    case EEnemyShipAIState::Dead:
    // 나머지 값도 판단하지 않습니다.
    default:
        // 파괴 판단을 마칩니다.
        break;
    // 상태 분기를 마칩니다.
    }
    // 이동 문제 진단용 상태를 제한된 간격으로 기록합니다.
    LogMovementDebug(Target, Now);
// 주기 판단을 마칩니다.
}

// 상태를 바꾸고 교전 등록을 함께 갱신합니다.
void AEnemyShipAIController::SetState(EEnemyShipAIState NewState, const TCHAR* Reason)
// 같은 상태로의 전환은 무시합니다.
{
    // 변경이 없으면 처리하지 않습니다.
    if (State == NewState)
    // 동일 상태를 처리합니다.
    {
        // 아무것도 하지 않습니다.
        return;
    // 동일 상태 검사를 마칩니다.
    }
    // 이전 상태를 보관합니다.
    const EEnemyShipAIState OldState = State;
    // 상태가 바뀌면 현측 기동의 표적 쪽 선택을 초기화합니다.
    BroadsideSide = 0.f;
    // 상태가 바뀌면 선회 재접근 상태도 초기화합니다.
    bTurningBack = false;
    // 새 상태를 적용합니다.
    State = NewState;
    // 상태 전환과 이유, 추격 누적 시간을 기록합니다.
    UE_LOG(LogEnemyCombat, Log, TEXT("[EnemyAI] State %s -> %s (%s) ship=%s chase=%.1fs"), EnemyStateName(OldState), EnemyStateName(NewState), Reason, *GetNameSafe(EnemyShip.Get()), ChaseElapsed);
    // 교전 서브시스템을 찾습니다.
    UNavalCombatSubsystem* Combat = GetWorld() ? GetWorld()->GetSubsystem<UNavalCombatSubsystem>() : nullptr;
    // 서브시스템이나 함선이 없으면 등록을 갱신하지 않습니다.
    if (!Combat || !EnemyShip.IsValid())
    // 등록 불가를 처리합니다.
    {
        // 상태 전환만 유지합니다.
        return;
    // 등록 불가 처리를 마칩니다.
    }
    // 비교전 상태에서 교전 상태로 들어가면 교전 목록에 등록합니다.
    if (!IsCombatState(OldState) && IsCombatState(NewState))
    // 교전 등록을 시작합니다.
    {
        // 이 함선을 교전 중으로 등록합니다.
        Combat->RegisterEngagement(EnemyShip.Get());
    // 교전 등록을 마칩니다.
    }
    // 교전 상태에서 비교전 상태로 나가면 교전 목록에서 제거합니다(파괴는 함선이 직접 알림).
    else if (IsCombatState(OldState) && !IsCombatState(NewState) && NewState != EEnemyShipAIState::Dead)
    // 교전 해제를 시작합니다.
    {
        // 이 함선의 교전 등록을 해제합니다.
        Combat->UnregisterEngagement(EnemyShip.Get());
    // 교전 해제를 마칩니다.
    }
// 상태 전환을 마칩니다.
}

// 살아 있는 플레이어 함선을 찾습니다.
APlayerShipPawn* AEnemyShipAIController::FindTargetShip()
// 이전 대상을 우선 재사용합니다.
{
    // 이전 대상이 살아 있으면 그대로 사용합니다.
    if (TargetShip.IsValid() && !TargetShip->IsShipDestroyed())
    // 이전 대상 재사용을 시작합니다.
    {
        // 캐시한 대상을 반환합니다.
        return TargetShip.Get();
    // 이전 대상 재사용을 마칩니다.
    }
    // 캐시를 지웁니다.
    TargetShip.Reset();
    // 플레이어가 조종 중인 함선을 먼저 확인합니다.
    if (APlayerShipPawn* Controlled = Cast<APlayerShipPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
    // 조종 중인 함선 확인을 시작합니다.
    {
        // 살아 있으면 대상으로 정합니다.
        if (!Controlled->IsShipDestroyed())
        // 대상 지정을 시작합니다.
        {
            // 대상으로 캐시합니다.
            TargetShip = Controlled;
            // 대상을 반환합니다.
            return Controlled;
        // 대상 지정을 마칩니다.
        }
    // 조종 중인 함선 확인을 마칩니다.
    }
    // 하선 중이면 월드의 살아 있는 플레이어 함선을 찾습니다.
    for (TActorIterator<APlayerShipPawn> It(GetWorld()); It; ++It)
    // 함선 순회를 시작합니다.
    {
        // 제거 중이거나 파괴된 함선은 제외합니다.
        if (IsValid(*It) && !It->IsActorBeingDestroyed() && !It->IsShipDestroyed())
        // 대상 지정을 시작합니다.
        {
            // 대상으로 캐시합니다.
            TargetShip = *It;
            // 대상을 반환합니다.
            return *It;
        // 대상 지정을 마칩니다.
        }
    // 함선 순회를 마칩니다.
    }
    // 살아 있는 플레이어 함선이 없습니다.
    return nullptr;
// 대상 조회를 마칩니다.
}

// 지정 위치로 뱃머리를 돌리고 돛 출력을 설정합니다.
void AEnemyShipAIController::SteerTowards(const FVector& WorldLocation, float SailPower)
// 기존 함선 조향·돛 함수를 그대로 사용합니다.
{
    // 조종할 함선을 가져옵니다.
    AEnemyShipPawn* Ship = EnemyShip.Get();
    // 함선이 없으면 조향하지 않습니다.
    if (!IsValid(Ship))
    // 함선 누락을 처리합니다.
    {
        // 아무것도 하지 않습니다.
        return;
    // 함선 검사를 마칩니다.
    }
    // 수평 방향만 사용하도록 높이 차이를 제거합니다.
    FVector ToTarget = WorldLocation - Ship->GetActorLocation();
    // 높이 성분을 지웁니다.
    ToTarget.Z = 0.f;
    // 목표가 거의 같은 위치면 조향하지 않습니다.
    if (ToTarget.IsNearlyZero())
    // 목표 근접을 처리합니다.
    {
        // 조향을 멈추고 돛만 설정합니다.
        Ship->Turn(0.f);
        // 요청한 돛 출력을 설정합니다.
        Ship->SetSailPower(SailPower);
        // 조향을 마칩니다.
        return;
    // 목표 근접 처리를 마칩니다.
    }
    // 목표 위치의 방위로 조향합니다.
    SteerToYaw(ToTarget.Rotation().Yaw, SailPower);
// 조향을 마칩니다.
}

// 지정한 방위로 뱃머리를 돌립니다.
void AEnemyShipAIController::SteerToYaw(float DesiredYaw, float SailPower)
// 각도 차에 비례해 기존 조향 입력을 줍니다.
{
    // 조종할 함선을 가져옵니다.
    AEnemyShipPawn* Ship = EnemyShip.Get();
    // 함선이 없으면 조향하지 않습니다.
    if (!IsValid(Ship))
    // 함선 누락을 처리합니다.
    {
        // 아무것도 하지 않습니다.
        return;
    // 함선 검사를 마칩니다.
    }
    // 목표 방위와 현재 뱃머리 방위의 각도 차를 -180~180도로 구합니다.
    const float DeltaYaw = FMath::FindDeltaAngleDegrees(Ship->GetActorRotation().Yaw, DesiredYaw);
    // 진단 로그용으로 목표 방위를 기록합니다.
    LastDesiredYaw = DesiredYaw;
    // 진단 로그용으로 방위차를 기록합니다.
    LastDeltaYaw = DeltaYaw;
    // 각도 차가 기준 각도 이상이면 최대 조향, 그 아래는 비례 조향합니다(양수는 오른쪽).
    const float FullAngle = FMath::Max(Ship->SteeringFullAngle, 1.f);
    // 조향 입력을 -1~1로 제한해 적용합니다.
    Ship->Turn(FMath::Clamp(DeltaYaw / FullAngle, -1.f, 1.f));
    // 기존 돛 함수로 출력을 지정합니다(돛이 0이면 조향도 동작하지 않음).
    Ship->SetSailPower(SailPower);
// 방위 조향을 마칩니다.
}

// 표적을 현측에 두도록 진행 방향을 정합니다.
void AEnemyShipAIController::SteerForBroadside(const AActor* Target)
// 표적 방위 ±90도 중 현재 뱃머리와 가까운 쪽을 고르고 거리에 따라 기울입니다.
{
    // 조종할 함선을 가져옵니다.
    AEnemyShipPawn* Ship = EnemyShip.Get();
    // 함선이나 표적이 없으면 조향하지 않습니다.
    if (!IsValid(Ship) || !IsValid(Target))
    // 대상 누락을 처리합니다.
    {
        // 아무것도 하지 않습니다.
        return;
    // 대상 검사를 마칩니다.
    }
    // 표적까지의 방위를 구합니다.
    const float Bearing = (Target->GetActorLocation() - Ship->GetActorLocation()).Rotation().Yaw;
    // 현재 뱃머리 방위를 읽습니다.
    const float CurrentYaw = Ship->GetActorRotation().Yaw;
    // 뱃머리 기준 표적 방향의 각도(0=정면, 180=정후방)를 구합니다.
    const float TargetOffAngle = FMath::Abs(FMath::FindDeltaAngleDegrees(CurrentYaw, Bearing));
    // 표적이 120도보다 뒤로 가면 지나친 것으로 보고 선회 재접근을 시작합니다.
    if (!bTurningBack && TargetOffAngle > 120.f)
    // 지나침 감지를 처리합니다.
    {
        // 선회 재접근 상태로 들어갑니다.
        bTurningBack = true;
        // 재접근 뒤 현측 쪽을 다시 고르도록 초기화합니다.
        BroadsideSide = 0.f;
    // 지나침 감지를 마칩니다.
    }
    // 표적이 다시 90도 안쪽(측면 앞쪽)으로 들어오면 선회 재접근을 끝냅니다.
    else if (bTurningBack && TargetOffAngle < 90.f)
    // 재접근 완료를 처리합니다.
    {
        // 현측 기동으로 돌아갑니다.
        bTurningBack = false;
    // 재접근 완료를 마칩니다.
    }
    // 선회 재접근 중이면 저속으로 표적 쪽으로 크게 돕니다.
    if (bTurningBack)
    // 선회 재접근을 시작합니다.
    {
        // 현측 목표 속도의 60퍼센트로 줄여 회전 반경을 작게 합니다.
        SteerToYaw(Bearing, SailForSpeed(Ship->BroadsideTargetSpeed * 0.6f, Ship->EngageHoldSailPower));
        // 이번 조향을 마칩니다.
        return;
    // 선회 재접근을 마칩니다.
    }
    // 표적을 왼쪽 현측에 두는 진행 방향(방위+90)과의 각도 차를 구합니다.
    const float DeltaKeepLeft = FMath::Abs(FMath::FindDeltaAngleDegrees(CurrentYaw, Bearing + 90.f));
    // 표적을 오른쪽 현측에 두는 진행 방향(방위-90)과의 각도 차를 구합니다.
    const float DeltaKeepRight = FMath::Abs(FMath::FindDeltaAngleDegrees(CurrentYaw, Bearing - 90.f));
    // 처음 현측 기동에 들어올 때만 덜 돌아도 되는 쪽을 고르고, 이후에는 유지해 좌우 반복 전환(제자리 회전)을 막습니다.
    if (BroadsideSide == 0.f)
    // 표적 쪽 선택을 시작합니다.
    {
        // +1은 표적을 왼쪽, -1은 오른쪽 현측에 둡니다.
        BroadsideSide = DeltaKeepLeft <= DeltaKeepRight ? 1.f : -1.f;
    // 표적 쪽 선택을 마칩니다.
    }
    // 고정된 표적 쪽을 사용합니다.
    const float SideSign = BroadsideSide;
    // 표적과의 수평 거리를 구합니다.
    const float Distance = HorizontalDistance(Target->GetActorLocation(), Ship->GetActorLocation());
    // 유지 거리 대비 차이를 -1~1로 정규화합니다(양수는 멀다).
    const float Preferred = FMath::Max(Ship->PreferredBroadsideDistance, 1.f);
    // 멀면 표적 쪽으로, 가까우면 바깥쪽으로 기울일 비율을 구합니다.
    const float DistanceError = FMath::Clamp((Distance - Preferred) / Preferred, -1.f, 1.f);
    // 멀면 90도보다 작게(표적 쪽), 가까우면 90도보다 크게(바깥쪽) 진행합니다.
    const float OffsetAngle = 90.f - DistanceError * Ship->BroadsideAngleAdjust;
    // 목표 진행 방향을 구합니다.
    const float DesiredYaw = Bearing + SideSign * OffsetAngle;
    // 크게 돌아야 하면 목표 속도를 낮춰 선회 반경을 줄입니다.
    const float TurnNeeded = FMath::Abs(FMath::FindDeltaAngleDegrees(CurrentYaw, DesiredYaw));
    // 60도 이상 돌아야 하면 현측 목표 속도의 60퍼센트를 사용합니다.
    const float DesiredSpeed = TurnNeeded > 60.f ? Ship->BroadsideTargetSpeed * 0.6f : Ship->BroadsideTargetSpeed;
    // 목표 속도에 맞춘 돛 출력으로 현측 진행 방향을 유지합니다.
    SteerToYaw(DesiredYaw, SailForSpeed(DesiredSpeed, Ship->EngageHoldSailPower));
// 현측 기동을 마칩니다.
}

// 거리에 따라 속도를 줄이며 표적을 향합니다.
void AEnemyShipAIController::ApproachTarget(const AActor* Target, float Distance)
// 근접 거리 두 배 지점부터 현측 목표 속도까지 선형으로 감속합니다.
{
    // 조종할 함선을 가져옵니다.
    AEnemyShipPawn* Ship = EnemyShip.Get();
    // 함선이나 표적이 없으면 조향하지 않습니다.
    if (!IsValid(Ship) || !IsValid(Target))
    // 대상 누락을 처리합니다.
    {
        // 아무것도 하지 않습니다.
        return;
    // 대상 검사를 마칩니다.
    }
    // 접근 중에는 현측 기동 상태를 초기화합니다.
    BroadsideSide = 0.f;
    // 접근 중에는 선회 재접근 상태도 초기화합니다.
    bTurningBack = false;
    // 근접 거리를 읽습니다.
    const float Hold = FMath::Max(Ship->EngageHoldDistance, 1.f);
    // 최고 속도를 읽고 상한이 없으면 1500을 기준으로 씁니다.
    const float TopSpeed = Ship->GetMaxSpeed() > 0.f ? Ship->GetMaxSpeed() : 1500.f;
    // 근접 거리에서 현측 목표 속도, 그 두 배 거리부터 최고 속도가 되도록 보간합니다.
    const float DistanceSpeed = FMath::Lerp(Ship->BroadsideTargetSpeed, TopSpeed, FMath::Clamp((Distance - Hold) / Hold, 0.f, 1.f));
    // 표적 방위와 뱃머리의 각도 차를 구합니다.
    const float BearingDelta = FMath::Abs(FMath::FindDeltaAngleDegrees(Ship->GetActorRotation().Yaw, (Target->GetActorLocation() - Ship->GetActorLocation()).Rotation().Yaw));
    // 30도를 넘게 틀어야 하면 속도를 줄여(90도 이상에서 40퍼센트) 선회 반경 때문에 표적 주위를 계속 도는 현상을 막습니다.
    const float TurnSpeedScale = FMath::Clamp(1.f - (BearingDelta - 30.f) / 100.f, 0.4f, 1.f);
    // 거리 기준 속도에 선회 감속을 적용합니다.
    const float DesiredSpeed = DistanceSpeed * TurnSpeedScale;
    // 목표 속도에 맞춘 돛 출력으로 표적을 향합니다.
    SteerTowards(Target->GetActorLocation(), SailForSpeed(DesiredSpeed, Ship->ApproachSailPower));
// 접근을 마칩니다.
}

// 목표 전진 속도에 맞는 돛 출력을 구합니다.
float AEnemyShipAIController::SailForSpeed(float DesiredSpeed, float MaxSail) const
// 현재 속도가 목표보다 빠르면 조향용 최소 돛만 남깁니다.
{
    // 조종할 함선을 가져옵니다.
    const AEnemyShipPawn* Ship = EnemyShip.Get();
    // 함선이 없으면 돛을 접습니다.
    if (!IsValid(Ship))
    // 함선 누락을 처리합니다.
    {
        // 돛 0을 반환합니다.
        return 0.f;
    // 함선 검사를 마칩니다.
    }
    // 조향을 유지할 최소 돛을 읽습니다.
    const float MinSail = FMath::Clamp(Ship->MinSteerSailPower, 0.f, 1.f);
    // 최대 돛을 최소 돛 이상으로 맞춥니다.
    const float UpperSail = FMath::Clamp(MaxSail, MinSail, 1.f);
    // 목표 속도가 거의 0이면 최소 돛만 씁니다.
    if (DesiredSpeed <= 1.f)
    // 정지 목표를 처리합니다.
    {
        // 최소 돛을 반환합니다.
        return MinSail;
    // 정지 목표 처리를 마칩니다.
    }
    // 목표 대비 부족한 속도 비율을 구합니다(빠르면 음수).
    const float SpeedDeficit = (DesiredSpeed - Ship->GetForwardSpeed()) / DesiredSpeed;
    // 부족할수록 돛을 더 펴고, 목표 이상이면 최소 돛으로 줄입니다.
    return FMath::Clamp(MinSail + SpeedDeficit * UpperSail, MinSail, UpperSail);
// 돛 출력 계산을 마칩니다.
}

// 재교전 시 최소 추격 시간을 보장합니다.
void AEnemyShipAIController::GrantReengageGrace()
// 누적 추격 시간을 제한 − 유예 시간 이하로 되돌립니다.
{
    // 조종할 함선을 가져옵니다.
    const AEnemyShipPawn* Ship = EnemyShip.Get();
    // 함선이 없으면 처리하지 않습니다.
    if (!IsValid(Ship))
    // 함선 누락을 처리합니다.
    {
        // 아무것도 하지 않습니다.
        return;
    // 함선 검사를 마칩니다.
    }
    // 제한 시간에서 유예 시간을 뺀 값을 구하고 음수는 0으로 둡니다.
    const float GraceCeiling = FMath::Max(Ship->ChaseTimeLimit - Ship->ReengageChaseGrace, 0.f);
    // 이미 그보다 적게 추격했으면 그대로 두고, 많으면 되돌립니다.
    ChaseElapsed = FMath::Min(ChaseElapsed, GraceCeiling);
// 유예 보장을 마칩니다.
}

// 이동 진단 정보를 제한된 간격으로 기록합니다.
void AEnemyShipAIController::LogMovementDebug(const AActor* Target, double Now)
// 거리·방위차·돛·바람 보정·추진력을 한 줄로 남깁니다.
{
    // 진단이 꺼져 있거나 간격이 지나지 않았으면 출력하지 않습니다.
    if (!bLogMovementDebug || Now - LastMovementLogTime < MovementDebugInterval)
    // 출력 생략을 처리합니다.
    {
        // 아무것도 하지 않습니다.
        return;
    // 출력 생략 처리를 마칩니다.
    }
    // 조종할 함선을 가져옵니다.
    AEnemyShipPawn* Ship = EnemyShip.Get();
    // 함선이 없으면 출력하지 않습니다.
    if (!IsValid(Ship))
    // 함선 누락을 처리합니다.
    {
        // 아무것도 하지 않습니다.
        return;
    // 함선 검사를 마칩니다.
    }
    // 출력 시각을 기록합니다.
    LastMovementLogTime = Now;
    // 표적까지의 수평 거리를 구하고 표적이 없으면 -1로 표시합니다.
    const float Distance = IsValid(Target) ? HorizontalDistance(Target->GetActorLocation(), Ship->GetActorLocation()) : -1.f;
    // 상태·거리·방위차·현측 선택과 함선의 이동 수치를 함께 기록합니다.
    UE_LOG(LogEnemyCombat, Log, TEXT("[EnemyAI] Move state=%s dist=%.0f homeToTarget=%.0f chase=%.1f/%.0f desiredYaw=%.1f deltaYaw=%.1f side=%.0f turningBack=%d %s"), EnemyStateName(State), Distance, LastHomeToTargetDistance, ChaseElapsed, Ship->ChaseTimeLimit, LastDesiredYaw, LastDeltaYaw, BroadsideSide, bTurningBack ? 1 : 0, *Ship->GetMovementDebugText());
// 진단 기록을 마칩니다.
}

// 해역 체류를 감시해 교전 전환 여부를 반환합니다.
bool AEnemyShipAIController::UpdateDwellDetection(bool bTargetInTerritory, float DeltaSeconds)
// 대기와 회복 상태가 같은 감지 규칙을 공유합니다.
{
    // 조종할 함선을 가져옵니다.
    AEnemyShipPawn* Ship = EnemyShip.Get();
    // 함선이 없으면 감지하지 않습니다.
    if (!IsValid(Ship))
    // 함선 누락을 처리합니다.
    {
        // 전환하지 않았음을 반환합니다.
        return false;
    // 함선 검사를 마칩니다.
    }
    // 해역 안에 있으면 체류 시간을 누적하고 밖이면 초기화합니다.
    DwellElapsed = bTargetInTerritory ? DwellElapsed + DeltaSeconds : 0.f;
    // 체류 시간이 기준을 넘지 않았으면 전환하지 않습니다.
    if (!bTargetInTerritory || DwellElapsed < Ship->DetectDwellTime)
    // 미달을 처리합니다.
    {
        // 전환하지 않았음을 반환합니다.
        return false;
    // 미달 처리를 마칩니다.
    }
    // 해역 체류를 이유로 교전합니다.
    SetState(EEnemyShipAIState::Engage, TEXT("target dwelled in territory"));
    // 전환했음을 반환합니다.
    return true;
// 체류 감시를 마칩니다.
}

// 돛과 조향을 0으로 만듭니다.
void AEnemyShipAIController::StopShip()
// 기존 함선 함수로 정지합니다.
{
    // 함선이 있으면 정지 입력을 줍니다.
    if (AEnemyShipPawn* Ship = EnemyShip.Get())
    // 정지 입력을 시작합니다.
    {
        // 조향을 멈춥니다.
        Ship->Turn(0.f);
        // 돛을 접습니다.
        Ship->SetSailPower(0.f);
    // 정지 입력을 마칩니다.
    }
// 정지 처리를 마칩니다.
}

// 두 위치의 수평 거리를 구합니다.
float AEnemyShipAIController::HorizontalDistance(const FVector& A, const FVector& B)
// 파도에 의한 높이 차이를 무시합니다.
{
    // XY 평면 거리만 반환합니다.
    return FVector::Dist2D(A, B);
// 거리 계산을 마칩니다.
}

// 교전·추격 상태인지 확인합니다.
bool AEnemyShipAIController::IsCombatState(EEnemyShipAIState InState)
// 전투 중 하선·입항 잠금의 기준이 되는 상태입니다.
{
    // 교전과 추격만 전투 중으로 취급합니다.
    return InState == EEnemyShipAIState::Engage || InState == EEnemyShipAIState::Chase;
// 상태 확인을 마칩니다.
}
