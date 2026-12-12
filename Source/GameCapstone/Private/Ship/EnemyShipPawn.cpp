// 적 함선의 초기 체력과 복귀 기준을 준비하고 공통 전투 기능을 재사용합니다.

// 이 구현에 대응하는 적 함선 선언을 포함합니다.
#include "Ship/EnemyShipPawn.h"
// 실제 체력과 레벨별 명중률 보너스를 제공하는 전투 컴포넌트를 포함합니다.
#include "Ship/CombatComponent.h"
// 게임 월드와 편집기 미리보기 월드를 구분할 수 있게 합니다.
#include "Engine/World.h"
// 선체 메쉬와 물리 설정의 준비 여부를 확인할 수 있게 합니다.
#include "Components/StaticMeshComponent.h"
// 침몰 연출 타이머를 사용합니다.
#include "TimerManager.h"
// 격침 위치에 생성할 해상 통 클래스를 사용합니다.
#include "Items/FloatingBarrel.h"
// 적 함선을 조종하는 전용 AI 컨트롤러를 포함합니다.
#include "Ship/EnemyShipAIController.h"
// 적 격파를 전투 상태와 메인 퀘스트에 전달할 서브시스템을 포함합니다.
#include "Ship/NavalCombatSubsystem.h"
// 포탄 기본 속도와 중력 배율을 읽기 위해 포함합니다.
#include "Ship/CannonballProjectile.h"
// 함수 종료 시 정리 처리를 위한 범위 종료 도구를 포함합니다.
#include "Misc/ScopeExit.h"
// 바람 액터 선언을 포함합니다.
#include "Engine/WindDirectionalSource.h"
// 바람 세기를 읽을 바람 컴포넌트 선언을 포함합니다.
#include "Components/WindDirectionalSourceComponent.h"

// 저각 탄도로 수평 거리와 높이 차에 도달하는 앙각을 구합니다.
static bool SolveLowArcPitchDegrees(float Speed, float Gravity, float HorizontalDistance, float HeightDelta, float& OutPitchDegrees)
// 도달할 수 없는 거리면 거짓을 반환합니다.
{
    // 수평 거리가 거의 0이면 직선 방향을 사용합니다.
    if (HorizontalDistance <= KINDA_SMALL_NUMBER)
    // 근접 예외를 처리합니다.
    {
        // 높이 차 부호에 맞춰 수직에 가까운 각을 반환합니다.
        OutPitchDegrees = HeightDelta >= 0.f ? 89.f : -89.f;
        // 계산 성공으로 처리합니다.
        return true;
    // 근접 예외 처리를 마칩니다.
    }
    // 중력이 없으면 표적을 직선으로 겨눕니다.
    if (Gravity <= KINDA_SMALL_NUMBER)
    // 무중력 예외를 처리합니다.
    {
        // 직선 앙각을 계산합니다.
        OutPitchDegrees = FMath::RadiansToDegrees(FMath::Atan2(HeightDelta, HorizontalDistance));
        // 계산 성공으로 처리합니다.
        return true;
    // 무중력 예외 처리를 마칩니다.
    }
    // 속도 제곱을 미리 구합니다.
    const double V2 = static_cast<double>(Speed) * Speed;
    // 포물선 공식의 판별식을 구합니다.
    const double Disc = V2 * V2 - Gravity * (Gravity * HorizontalDistance * HorizontalDistance + 2.0 * HeightDelta * V2);
    // 판별식이 음수면 사거리 밖입니다.
    if (Disc < 0.0)
    // 사거리 초과를 처리합니다.
    {
        // 발사하지 않도록 거짓을 반환합니다.
        return false;
    // 사거리 초과 처리를 마칩니다.
    }
    // 두 해 중 낮은 탄도의 앙각을 사용합니다.
    OutPitchDegrees = FMath::RadiansToDegrees(static_cast<float>(FMath::Atan((V2 - FMath::Sqrt(Disc)) / (Gravity * HorizontalDistance))));
    // 계산 성공을 반환합니다.
    return true;
// 앙각 계산을 마칩니다.
}

// 적 함선의 자동 빙의 기본값을 설정합니다.
AEnemyShipPawn::AEnemyShipPawn()
// 배치되거나 생성된 적 함선을 전용 AI가 조종합니다.
{
    // 적 함선이 플레이어 입력을 자동으로 가져가지 않게 합니다.
    AutoPossessPlayer = EAutoReceiveInput::Disabled;
    // 전용 AI 컨트롤러를 기본 컨트롤러로 지정합니다.
    AIControllerClass = AEnemyShipAIController::StaticClass();
    // 맵에 배치하거나 실행 중 생성한 적 함선 모두 AI가 자동 빙의합니다.
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
    // 적 최고 속도는 플레이어 기본 상한(1500)의 0.9배로 시작합니다.
    MaxSpeed = 1350.f;
    // 격침 통 보상 테이블에 넣을 밀 항목을 만듭니다(해상 통 생성기 기본값과 같음).
    FSeaBarrelLootEntry Wheat;
    // 밀 품목 ID를 지정합니다.
    Wheat.ItemID = TEXT("Wheat");
    // 밀의 상대 가중치를 60으로 둡니다.
    Wheat.Weight = 60.f;
    // 밀 최소 수량을 5로 둡니다.
    Wheat.MinQuantity = 5;
    // 밀 최대 수량을 15로 둡니다.
    Wheat.MaxQuantity = 15;
    // 밀 항목을 테이블에 넣습니다.
    WreckLootTable.Add(Wheat);
    // 격침 통 보상 테이블에 넣을 천 항목을 만듭니다.
    FSeaBarrelLootEntry Cloth;
    // 천 품목 ID를 지정합니다.
    Cloth.ItemID = TEXT("Cloth");
    // 천의 상대 가중치를 40으로 둡니다.
    Cloth.Weight = 40.f;
    // 천 최소 수량을 2로 둡니다.
    Cloth.MinQuantity = 2;
    // 천 최대 수량을 8로 둡니다.
    Cloth.MaxQuantity = 8;
    // 천 항목을 테이블에 넣습니다.
    WreckLootTable.Add(Cloth);
// 생성자 처리를 마칩니다.
}

// 공통 피해 처리 뒤 AI에 피격을 알립니다.
void AEnemyShipPawn::ApplyDamage_Implementation(float DamageAmount)
// 체력 계산과 사망 판정은 부모에 맡깁니다.
{
    // 기존 피해 위임과 사망 처리를 실행합니다.
    Super::ApplyDamage_Implementation(DamageAmount);
    // 살아남은 경우에만 AI에 피격을 알립니다.
    if (!IsShipDestroyed())
    // 피격 알림을 시작합니다.
    {
        // 전용 AI가 조종 중이면 교전 요청을 전달합니다.
        if (AEnemyShipAIController* AI = Cast<AEnemyShipAIController>(GetController()))
        // AI 호출을 시작합니다.
        {
            // 대기·복귀 중이면 다음 판단에서 교전합니다.
            AI->NotifyShipDamaged();
        // AI 호출을 마칩니다.
        }
    // 피격 알림을 마칩니다.
    }
// 피해 처리를 마칩니다.
}

// 생성 완료 후 체력과 복귀 기준을 한 번만 준비합니다.
void AEnemyShipPawn::PostInitializeComponents()
// 블루프린트 기본값이 반영된 뒤이며 부모의 자동 빙의보다 먼저 실행합니다.
{
    // 게임 월드에서만 초기화하여 에디터 미리보기 상태를 실행 데이터로 쓰지 않습니다.
    if (!bRuntimeInitialized && GetWorld() && GetWorld()->IsGameWorld())
    // 실제 게임에서의 최초 초기화를 시작합니다.
    {
        // 이후 초기화 호출이 반복되어도 체력과 복귀 기준을 다시 덮어쓰지 않습니다.
        bRuntimeInitialized = true;
        // 잘못된 최대 체력은 기존 공통 함선의 기본 체력으로 보정합니다.
        if (!FMath::IsFinite(EnemyMaxHealth) || EnemyMaxHealth <= 0.f)
        // 비정상 체력 설정을 처리합니다.
        {
            // 문제가 있는 BP 설정을 찾을 수 있도록 경고를 남깁니다.
            UE_LOG(LogEnemyCombat, Warning, TEXT("[EnemyShip] Invalid EnemyMaxHealth on %s; using 600."), *GetName());
            // 0 이하나 비정상 숫자 대신 유효한 시험 체력을 사용합니다.
            EnemyMaxHealth = 600.f;
        // 최대 체력 보정을 마칩니다.
        }
        // 적 레벨은 음수가 되지 않도록 보정합니다.
        EnemyCombatLevel = FMath::Max(EnemyCombatLevel, 0);
        // 추격 시간의 비정상 숫자를 보정하고 음수 시간은 허용하지 않습니다.
        ChaseTimeLimit = FMath::IsFinite(ChaseTimeLimit) ? FMath::Max(ChaseTimeLimit, 0.f) : 30.f;
        // 복귀 반경의 비정상 숫자를 보정하고 음수 거리는 허용하지 않습니다.
        ReturnAcceptanceRadius = FMath::IsFinite(ReturnAcceptanceRadius) ? FMath::Max(ReturnAcceptanceRadius, 0.f) : 1000.f;
        // 회복량의 비정상 숫자를 보정하고 음수 회복은 허용하지 않습니다.
        RecoveryHealthPerSecond = FMath::IsFinite(RecoveryHealthPerSecond) ? FMath::Max(RecoveryHealthPerSecond, 0.f) : 15.f;

        // 배치 또는 생성이 완료된 시점의 기준 변환을 복귀용으로 기록합니다.
        HomeTransform = GetActorTransform();
        // 이후 이동과 부력 변화로 복귀 기준이 바뀌지 않게 유효 상태를 기록합니다.
        bHasHomeTransform = true;
        // 이미 파괴된 배의 체력을 초기화로 되살리지 않습니다.
        if (IsValid(Combat) && !IsShipDestroyed())
        // 살아 있는 새 적 함선의 체력을 설정합니다.
        {
            // 적 BP에서 지정한 최대 체력을 기존 전투 컴포넌트에 적용합니다.
            Combat->MaxHealth = EnemyMaxHealth;
            // 새로 생성된 적 함선은 지정된 최대 체력으로 시작합니다.
            Combat->CurrentHealth = EnemyMaxHealth;
        // 최초 체력 적용을 마칩니다.
        }
    // 실행 중 최초 초기화를 마칩니다.
    }
    // 공통 함선의 사망 구독을 거쳐 부모의 자동 빙의 초기화를 완료합니다.
    Super::PostInitializeComponents();
// 초기화 처리를 마칩니다.
}

// 게임 시작 후 시험에 필요한 초기 상태를 기록합니다.
void AEnemyShipPawn::BeginPlay()
// 기존 선체와 블루프린트의 시작 처리를 먼저 완료합니다.
{
    // 공통 풍향·닻 초기화와 블루프린트 시작 이벤트를 실행합니다.
    Super::BeginPlay();
    // 시작 이벤트에서 이미 파괴된 함선을 정상 준비 상태로 기록하지 않습니다.
    if (IsShipDestroyed())
    // 파괴된 초기 액터를 처리합니다.
    {
        // 파괴 처리는 공통 사망 경로에 맡깁니다.
        return;
    // 파괴 상태 검사를 마칩니다.
    }
    // 피해 처리에 필요한 전투 컴포넌트가 없는 잘못된 설정을 알립니다.
    if (!IsValid(Combat))
    // 전투 컴포넌트 누락을 처리합니다.
    {
        // 에셋 초기화 문제를 찾을 수 있도록 경고를 남깁니다.
        UE_LOG(LogEnemyCombat, Warning, TEXT("[EnemyShip] Missing Combat component on %s."), *GetName());
        // 유효한 체력이 있는 것처럼 준비 로그를 남기지 않습니다.
        return;
    // 전투 컴포넌트 검사를 마칩니다.
    }
    // 체력과 적 레벨, 고정 복귀 기준을 확인할 로그를 남깁니다.
    UE_LOG(LogEnemyCombat, Log, TEXT("[EnemyShip] Ready enemy=%s health=%.1f/%.1f level=%d home=%s"), *GetName(), GetEnemyCurrentHealth(), GetEnemyMaxHealth(), EnemyCombatLevel, *HomeTransform.GetLocation().ToString());
    // 추진력 계수가 0 이하이면 돛을 펴도 전진하지 못하고 조향 토크로 회전만 하게 됩니다.
    if (ForceMax <= 0.f)
    // 추진력 설정 누락을 처리합니다.
    {
        // 플레이어 배 BP의 Movement 값을 적 BP에 옮기도록 안내합니다(C++ 기본값은 0).
        UE_LOG(LogEnemyCombat, Warning, TEXT("[EnemyShip] ForceMax=%.1f on %s; ship can turn but cannot move forward. Copy Movement values (Force Max, Turn Torque Strength) from BP_PlayerShipPawn."), ForceMax, *GetName());
    // 추진력 설정 검사를 마칩니다.
    }
    // 새 적 함선 BP에 선체 에셋을 지정했는지 확인합니다.
    if (!IsValid(HullMesh) || !HullMesh->GetStaticMesh())
    // 선체 메쉬 누락을 처리합니다.
    {
        // 기존 플레이어 배 BP의 에셋 설정은 자동 상속되지 않음을 안내합니다.
        UE_LOG(LogEnemyCombat, Warning, TEXT("[EnemyShip] Assign HullMesh and configure buoyancy in the enemy Blueprint: %s."), *GetName());
    // 메쉬 설정 검사를 마칩니다.
    }
    // 메쉬는 있지만 물리 부력이 동작할 수 없는 설정인지 확인합니다.
    else if (!HullMesh->IsSimulatingPhysics())
    // 물리 시뮬레이션 누락을 처리합니다.
    {
        // 시험 전에 선체의 물리와 단순 충돌 설정을 확인하도록 알립니다.
        UE_LOG(LogEnemyCombat, Warning, TEXT("[EnemyShip] HullMesh is not simulating physics; check physics and simple collision: %s."), *GetName());
    // 물리 설정 검사를 마칩니다.
    }
// 시작 상태 기록을 마칩니다.
}

// 적 함선의 실제 현재 체력을 조회합니다.
float AEnemyShipPawn::GetEnemyCurrentHealth() const
// 체력 표시와 이후 AI 판단이 같은 전투 컴포넌트를 읽게 합니다.
{
    // 전투 컴포넌트가 없으면 유효한 체력이 없음을 0으로 반환합니다.
    return IsValid(Combat) ? Combat->CurrentHealth : 0.f;
// 현재 체력 조회를 마칩니다.
}

// 적 함선의 실제 적용된 최대 체력을 조회합니다.
float AEnemyShipPawn::GetEnemyMaxHealth() const
// 설정값과 실행 중 체력을 혼동하지 않도록 컴포넌트 값을 읽습니다.
{
    // 전투 컴포넌트가 없으면 최대 체력을 0으로 반환합니다.
    return IsValid(Combat) ? Combat->MaxHealth : 0.f;
// 최대 체력 조회를 마칩니다.
}

// 체력 바에 사용할 안전한 비율을 계산합니다.
float AEnemyShipPawn::GetEnemyHealthRatio() const
// 0으로 나누거나 비정상 숫자를 화면에 전달하지 않습니다.
{
    // 현재 체력을 읽습니다.
    const float CurrentHealth = GetEnemyCurrentHealth();
    // 실행 중 최대 체력을 읽습니다.
    const float MaxHealth = GetEnemyMaxHealth();
    // 유효한 체력 값으로만 비율을 계산합니다.
    if (!FMath::IsFinite(CurrentHealth) || !FMath::IsFinite(MaxHealth) || MaxHealth <= 0.f)
    // 표시할 수 없는 체력 값을 처리합니다.
    {
        // 비정상 비율 대신 빈 체력 바 값을 반환합니다.
        return 0.f;
    // 체력 유효성 검사를 마칩니다.
    }
    // 과도한 값이나 음수 체력도 표시 범위 안으로 제한합니다.
    return FMath::Clamp(CurrentHealth / MaxHealth, 0.f, 1.f);
// 체력 비율 계산을 마칩니다.
}

// 적 함선의 독립적인 전투 레벨 보너스를 계산합니다.
float AEnemyShipPawn::GetShipAccuracyBonus() const
// 플레이어 게임 인스턴스나 플레이어 레벨에 의존하지 않습니다.
{
    // 적 레벨만 기존 명중률 보너스 규칙에 전달하며 음수 레벨은 차단합니다.
    return IsValid(Combat) ? Combat->GetAccuracyBonus(FMath::Max(EnemyCombatLevel, 0)) : 0.f;
// 적 명중률 보너스 계산을 마칩니다.
}

// 적 전용 명중률 배수를 반환합니다.
float AEnemyShipPawn::GetShipAccuracyMultiplier() const
// 비정상 값은 0~1로 제한합니다.
{
    // 설정한 배수를 0~1로 제한해 반환합니다.
    return FMath::IsFinite(EnemyAccuracyMultiplier) ? FMath::Clamp(EnemyAccuracyMultiplier, 0.f, 1.f) : 1.f;
// 명중률 배수 반환을 마칩니다.
}

// 표적을 현측 사격으로 공격합니다.
bool AEnemyShipPawn::TryFireAtTarget(const AActor* Target)
// 사거리·현측 각도·재장전·탄도 도달 여부를 모두 통과해야 발사합니다.
{
    // 파괴된 함선이나 잘못된 표적·포탄 설정은 발사하지 않습니다.
    if (IsShipDestroyed() || !IsValid(Target) || !ProjectileClass || !GetWorld())
    // 발사 불가를 처리합니다.
    {
        // 발사하지 않았음을 반환합니다.
        return false;
    // 발사 불가 처리를 마칩니다.
    }
    // 현재 게임 시각을 읽습니다.
    const double Now = GetWorld()->GetTimeSeconds();
    // 배 전체 공통 쿨다운이 지나지 않았으면 좌우 어느 쪽도 발사하지 않고 조준 유지도 처음부터 다시 셉니다.
    if (Now - LastEnemyVolleyTime < EnemyVolleyCooldown)
    // 쿨다운 중을 처리합니다.
    {
        // 조준 유지 시작을 초기화합니다.
        AimReadyStartTime = -1.0;
        // 발사하지 않았음을 반환합니다.
        return false;
    // 쿨다운 처리를 마칩니다.
    }
    // 아래 검사 중 하나라도 실패해 함수를 나가면 조준 유지 시작을 초기화하도록 표시합니다.
    bool bSolutionValid = false;
    // 함수를 나갈 때 사격 조건이 깨졌으면 조준 유지 시간을 처음부터 다시 셉니다.
    ON_SCOPE_EXIT
    // 범위 종료 처리를 시작합니다.
    {
        // 조건이 깨진 경우에만 초기화합니다.
        if (!bSolutionValid)
        // 초기화를 시작합니다.
        {
            // 조준 유지 시작을 지웁니다.
            AimReadyStartTime = -1.0;
        // 초기화를 마칩니다.
        }
    // 범위 종료 처리를 마칩니다.
    };
    // 표적까지의 수평 방향을 구합니다.
    const FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
    // 표적까지의 수평 거리를 구합니다.
    const float Distance2D = ToTarget.Size2D();
    // 사거리 밖이거나 겹친 위치면 발사하지 않습니다.
    if (Distance2D > EnemyFireRange || Distance2D <= 1.f)
    // 사거리 검사를 처리합니다.
    {
        // 발사하지 않았음을 반환합니다.
        return false;
    // 사거리 검사를 마칩니다.
    }
    // 표적이 오른쪽 현측에 있는지 판정합니다.
    const bool bRight = FVector::DotProduct(ToTarget.GetSafeNormal2D(), GetActorRightVector()) > 0.f;
    // 해당 현측의 발사 기준점을 고릅니다.
    USceneComponent* Muzzle = bRight ? RightCannonPoint : LeftCannonPoint;
    // 기준점이 없거나 재장전 중이면 발사하지 않습니다.
    if (!IsValid(Muzzle) || !(bRight ? CanFireRight() : CanFireLeft()))
    // 발사 준비 검사를 처리합니다.
    {
        // 발사하지 않았음을 반환합니다.
        return false;
    // 발사 준비 검사를 마칩니다.
    }
    // 포탄 기본 객체에서 속도와 중력 배율을 읽습니다.
    const ACannonballProjectile* ProjectileDefaults = ProjectileClass->GetDefaultObject<ACannonballProjectile>();
    // 포탄 속도를 읽습니다.
    const float Speed = ProjectileDefaults ? ProjectileDefaults->GetInitialSpeed() : 0.f;
    // 속도가 없으면 탄도를 계산할 수 없습니다.
    if (Speed <= 1.f)
    // 속도 누락을 처리합니다.
    {
        // 포탄 BP의 초기 속도 설정을 확인하도록 경고합니다.
        UE_LOG(LogEnemyCombat, Warning, TEXT("[EnemyShip] Projectile InitialSpeed is 0; cannot aim. enemy=%s"), *GetName());
        // 발사하지 않았음을 반환합니다.
        return false;
    // 속도 누락 처리를 마칩니다.
    }
    // 실제 포탄에 적용되는 중력 가속도를 양수로 구합니다.
    const float Gravity = -GetWorld()->GetGravityZ() * ProjectileDefaults->GetProjectileGravityScale();
    // 발사 기준 위치를 읽습니다.
    const FVector MuzzleLocation = Muzzle->GetComponentLocation();
    // 표적의 현재 이동 속도를 읽어 비행 시간 동안의 이동을 예측합니다.
    const FVector TargetVelocity = Target->GetVelocity();
    // 처음에는 현재 위치를 조준점으로 사용합니다.
    FVector AimPoint = Target->GetActorLocation();
    // 계산한 앙각을 보관합니다.
    float PitchDegrees = 0.f;
    // 예측 조준점을 두 번 보정합니다.
    for (int32 Iteration = 0; Iteration < 2; ++Iteration)
    // 예측 보정을 시작합니다.
    {
        // 조준점까지의 수평 거리를 구합니다.
        const float AimDistance = FVector::Dist2D(AimPoint, MuzzleLocation);
        // 도달 앙각을 구하고 사거리 밖이면 발사하지 않습니다.
        if (!SolveLowArcPitchDegrees(Speed, Gravity, AimDistance, AimPoint.Z - MuzzleLocation.Z, PitchDegrees))
        // 도달 불가를 처리합니다.
        {
            // 발사하지 않았음을 반환합니다.
            return false;
        // 도달 불가 처리를 마칩니다.
        }
        // 수평 속도로 비행 시간을 근사합니다.
        const float FlightTime = AimDistance / FMath::Max(Speed * FMath::Cos(FMath::DegreesToRadians(PitchDegrees)), 1.f);
        // 표적의 수평 이동만 반영한 예측 위치로 조준점을 갱신합니다.
        AimPoint = Target->GetActorLocation() + FVector(TargetVelocity.X, TargetVelocity.Y, 0.f) * FlightTime;
    // 예측 보정을 마칩니다.
    }
    // 예측 조준점의 방위를 구합니다.
    const float DesiredYaw = (AimPoint - MuzzleLocation).Rotation().Yaw;
    // 해당 현측의 정면 방위(선체 좌우 90도)를 구합니다.
    const float SideYaw = GetActorRotation().Yaw + (bRight ? 90.f : -90.f);
    // 현측 정면에서 허용 각도를 벗어나면 발사하지 않습니다.
    if (FMath::Abs(FMath::FindDeltaAngleDegrees(SideYaw, DesiredYaw)) > FireArcHalfAngle)
    // 현측 각도 검사를 처리합니다.
    {
        // 발사하지 않았음을 반환합니다.
        return false;
    // 현측 각도 검사를 마칩니다.
    }
    // 발사 기준점의 현재 회전을 읽습니다.
    const FRotator MuzzleRotation = Muzzle->GetComponentRotation();
    // 기준점 회전에 더하면 목표 방향이 되는 보정값을 만듭니다(SpawnVolley가 기준점 회전 + 보정으로 발사).
    const FRotator AimOffset(FMath::Clamp(PitchDegrees, MinAimPitch, MaxAimPitch) - MuzzleRotation.Pitch, FMath::FindDeltaAngleDegrees(MuzzleRotation.Yaw, DesiredYaw), 0.f);
    // 여기까지 오면 사격 조건이 충족된 상태이므로 범위 종료 시 초기화하지 않습니다.
    bSolutionValid = true;
    // 이번 판단의 현측을 숫자로 표시합니다(1 오른쪽, -1 왼쪽).
    const int32 Side = bRight ? 1 : -1;
    // 조건이 처음 충족됐거나 현측이 바뀌었으면 조준 유지 시간을 새로 시작합니다.
    if (AimReadyStartTime < 0.0 || AimReadySide != Side)
    // 조준 시작을 처리합니다.
    {
        // 조준 유지 시작 시각을 기록합니다.
        AimReadyStartTime = Now;
        // 조준 중인 현측을 기록합니다.
        AimReadySide = Side;
        // 아직 발사하지 않습니다.
        return false;
    // 조준 시작 처리를 마칩니다.
    }
    // 조건이 조준 지연 시간만큼 유지되지 않았으면 아직 발사하지 않습니다.
    if (Now - AimReadyStartTime < EnemyAimHoldTime)
    // 조준 대기를 처리합니다.
    {
        // 아직 발사하지 않습니다.
        return false;
    // 조준 대기 처리를 마칩니다.
    }
    // 배 전체 공통 쿨다운을 발사 직전에 기록합니다.
    LastEnemyVolleyTime = Now;
    // 다음 발사는 다시 조준 유지부터 시작합니다.
    AimReadyStartTime = -1.0;
    // 해당 현측의 기존 일제 사격을 실행합니다(탄퍼짐은 적 레벨 명중률을 그대로 사용).
    if (bRight)
    // 오른쪽 발사를 시작합니다.
    {
        // 오른쪽 현측을 발사합니다.
        FireCannonRight(AimOffset);
    // 오른쪽 발사를 마칩니다.
    }
    // 왼쪽 표적을 처리합니다.
    else
    // 왼쪽 발사를 시작합니다.
    {
        // 왼쪽 현측을 발사합니다.
        FireCannonLeft(AimOffset);
    // 왼쪽 발사를 마칩니다.
    }
    // 발사 판정을 확인할 로그를 남깁니다.
    UE_LOG(LogEnemyCombat, Log, TEXT("[EnemyShip] Fire enemy=%s side=%s dist=%.0f pitch=%.1f offset=%s"), *GetName(), bRight ? TEXT("Right") : TEXT("Left"), Distance2D, PitchDegrees, *AimOffset.ToString());
    // 발사했음을 반환합니다.
    return true;
// 발사 시도를 마칩니다.
}

// 살아 있는 적 함선의 체력을 회복합니다.
float AEnemyShipPawn::RestoreEnemyHealth(float Amount)
// 전투 컴포넌트의 회복 규칙을 그대로 사용합니다.
{
    // 파괴된 함선은 회복하지 않습니다.
    if (IsShipDestroyed() || !IsValid(Combat))
    // 회복 불가를 처리합니다.
    {
        // 회복량 0을 반환합니다.
        return 0.f;
    // 회복 불가 처리를 마칩니다.
    }
    // 최대 체력 범위 안에서 회복합니다.
    return Combat->Heal(Amount);
// 회복을 마칩니다.
}

// 체력이 가득 찼는지 확인합니다.
bool AEnemyShipPawn::IsEnemyHealthFull() const
// 전투 컴포넌트가 없으면 회복할 대상이 없으므로 가득 찬 것으로 봅니다.
{
    // 현재 체력이 최대 체력 이상인지 반환합니다.
    return !IsValid(Combat) || Combat->CurrentHealth >= Combat->MaxHealth;
// 체력 확인을 마칩니다.
}

// 이동 진단 정보를 한 줄로 만듭니다.
FString AEnemyShipPawn::GetMovementDebugText()
// 공통 Tick이 쓰는 값과 같은 식으로 추진력을 계산합니다.
{
    // 최소 추진 하한이 반영된 실제 바람 보정값을 구합니다.
    const float WindMultiplier = ApplyWindModifier();
    // 공통 Tick과 같은 식으로 이번 프레임 추진력 크기를 구합니다.
    const float Thrust = CurrentSailPower * ForceMax * WindMultiplier;
    // 바람 액터가 있는지 표시합니다.
    const bool bHasWind = CachedWindDirectionActor != nullptr;
    // 진단 값을 한 줄로 반환합니다(닻이 풀려 있어야 추진, 돛이 0보다 커야 조향).
    return FString::Printf(TEXT("sailTarget=%.2f sail=%.2f turn=%.2f wind=%.3f hasWind=%d thrust=%.0f forceMax=%.0f anchorUp=%d speed=%.0f fwdSpeed=%.0f maxSpeed=%.0f"),
        TargetSailPower, CurrentSailPower, CurrentTurnInput, WindMultiplier, bHasWind ? 1 : 0, Thrust, ForceMax, bIsAnchorUntied ? 1 : 0, GetVelocity().Size2D(), GetForwardSpeed(), MaxSpeed);
// 진단 문자열 생성을 마칩니다.
}

// 공통 파괴 정지가 완료된 적 함선을 기록합니다.
void AEnemyShipPawn::OnShipDisabled()
// 공통 사망 잠금 때문에 정상 피해 경로에서는 한 번만 실행됩니다.
{
    // 부모의 추가 정리 지점을 먼저 수행합니다.
    Super::OnShipDisabled();
    // 적 함선 파괴를 확인하되 전투 결과나 플레이어 패배를 여기서 결정하지 않습니다.
    UE_LOG(LogEnemyCombat, Log, TEXT("[EnemyShip] Destroyed enemy=%s health=%.1f/%.1f"), *GetName(), GetEnemyCurrentHealth(), GetEnemyMaxHealth());
    // 전용 AI가 조종 중이면 판단을 멈춥니다.
    if (AEnemyShipAIController* AI = Cast<AEnemyShipAIController>(GetController()))
    // AI 정지를 시작합니다.
    {
        // 판단 타이머를 멈추고 파괴 상태로 고정합니다.
        AI->NotifyShipDestroyed();
    // AI 정지를 마칩니다.
    }
    // 게임 월드의 해상 전투 서브시스템을 찾습니다.
    if (UNavalCombatSubsystem* NavalCombat = GetWorld() ? GetWorld()->GetSubsystem<UNavalCombatSubsystem>() : nullptr)
    // 격파 알림을 시작합니다.
    {
        // 교전 목록 해제·격파 이벤트·메인 퀘스트 격파 알림을 한 번 전달합니다.
        NavalCombat->NotifyEnemyDestroyed(this);
    // 격파 알림을 마칩니다.
    }
    // 월드가 없거나 제거 중이면 침몰 연출을 시작하지 않고 기존 5초 제거에 맡깁니다.
    UWorld* World = GetWorld();
    // 침몰 가능 여부를 확인합니다.
    if (!World || IsActorBeingDestroyed())
    // 침몰 불가를 처리합니다.
    {
        // 처리를 마칩니다.
        return;
    // 침몰 불가 처리를 마칩니다.
    }
    // 공통 정지가 물리·부력·충돌을 껐으므로 현재 자세에서 보간으로 가라앉힙니다.
    SinkStartLocation = GetActorLocation();
    // 시작 회전을 기록합니다.
    SinkStartRotation = GetActorRotation();
    // 시작 시각을 기록합니다.
    SinkStartTime = World->GetTimeSeconds();
    // 좌우 기울기 방향을 무작위로 고릅니다.
    SinkRollSign = FMath::RandBool() ? 1.f : -1.f;
    // 앞뒤 기울기 방향을 무작위로 고릅니다.
    SinkPitchSign = FMath::RandBool() ? 1.f : -1.f;
    // 공통 5초 제거 대신 침몰이 끝난 직후 제거되도록 수명을 다시 지정합니다.
    SetLifeSpan(FMath::Max(SinkDuration, 0.1f) + 0.5f);
    // 초당 30회로 침몰 자세를 갱신합니다(액터 Tick은 공통 정지에서 꺼져 있음).
    World->GetTimerManager().SetTimer(SinkTimer, this, &AEnemyShipPawn::UpdateSinking, 1.f / 30.f, true);
    // 침몰 시작을 기록합니다.
    UE_LOG(LogEnemyCombat, Log, TEXT("[EnemyShip] Sinking enemy=%s duration=%.1f depth=%.0f"), *GetName(), SinkDuration, SinkDepth);
    // 격침 위치 주변에 회수 가능한 통을 뿌립니다.
    SpawnWreckBarrels(SinkStartLocation);
    // 블루프린트 효과 연결 지점을 호출합니다(제거 중이면 생략).
    if (IsValid(this) && !IsActorBeingDestroyed())
    // 효과 이벤트를 시작합니다.
    {
        // 격침 위치를 전달합니다.
        OnEnemySinkingStarted(SinkStartLocation);
    // 효과 이벤트를 마칩니다.
    }
// 적 함선 파괴 기록을 마칩니다.
}

// 격침 위치 주변에 통을 생성합니다.
void AEnemyShipPawn::SpawnWreckBarrels(const FVector& Center)
// 골드 통을 먼저 만들고 나머지는 보상 테이블에서 뽑습니다.
{
    // 월드를 확인합니다.
    UWorld* World = GetWorld();
    // 통 클래스나 월드가 없으면 생성하지 않습니다.
    if (!World || !WreckBarrelClass || WreckBarrelCount <= 0)
    // 생성 불가를 처리합니다.
    {
        // 통 클래스 미지정이면 BP 설정을 안내합니다.
        if (!WreckBarrelClass && WreckBarrelCount > 0)
        // 안내를 시작합니다.
        {
            // 설정 누락을 로그에 남깁니다.
            UE_LOG(LogEnemyCombat, Warning, TEXT("[EnemyShip] WreckBarrelClass is not set on %s; no wreck barrels spawned."), *GetName());
        // 안내를 마칩니다.
        }
        // 처리를 마칩니다.
        return;
    // 생성 불가 처리를 마칩니다.
    }
    // 골드 수량 범위를 올바른 순서로 맞춥니다.
    const int32 GoldMin = FMath::Max(1, FMath::Min(WreckGoldMin, WreckGoldMax));
    // 최대 골드를 최소 이상으로 맞춥니다.
    const int32 GoldMax = FMath::Max(GoldMin, WreckGoldMax);
    // 실제 생성한 통 수를 셉니다.
    int32 Spawned = 0;
    // 지정한 개수만큼 통을 만듭니다.
    for (int32 Index = 0; Index < WreckBarrelCount; ++Index)
    // 통 하나의 생성을 시작합니다.
    {
        // 앞쪽 번호의 통을 골드 통으로 정합니다.
        const bool bGoldBarrel = Index < WreckGoldBarrelCount;
        // 이번 통의 품목을 보관합니다.
        FName ItemID = NAME_None;
        // 이번 통의 수량을 보관합니다.
        int32 Quantity = 0;
        // 이번 통의 교역품 여부를 보관합니다.
        bool bTradeGood = true;
        // 골드 통이면 화폐 규칙(ItemID "gold", 교역품 아님)으로 채웁니다.
        if (bGoldBarrel)
        // 골드 통 내용을 정합니다.
        {
            // 인벤토리 화폐 ID를 사용합니다.
            ItemID = TEXT("gold");
            // 범위 안에서 골드를 뽑습니다.
            Quantity = FMath::RandRange(GoldMin, GoldMax);
            // 골드는 교역품이 아닙니다.
            bTradeGood = false;
        // 골드 통 내용 정하기를 마칩니다.
        }
        // 보상 테이블에서 뽑지 못하면 이 통은 건너뜁니다.
        else if (!DrawWreckLoot(ItemID, Quantity, bTradeGood))
        // 추첨 실패를 처리합니다.
        {
            // 다음 통으로 넘어갑니다.
            continue;
        // 추첨 실패 처리를 마칩니다.
        }
        // 반경 안의 무작위 수평 위치를 구합니다(원 안에 고르게 분포).
        const float Radius = WreckScatterRadius * FMath::Sqrt(FMath::FRand());
        // 무작위 방향 각도를 구합니다.
        const float Angle = FMath::FRandRange(0.f, 2.f * PI);
        // 격침 위치 기준 생성 위치를 구합니다.
        const FVector Location = Center + FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, WreckSpawnHeightOffset);
        // 무작위 방향으로 놓습니다.
        const FTransform Transform(FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f), Location);
        // 보상을 시작 전에 넣을 수 있도록 지연 생성합니다(소유자는 없음 → 해상 통 생성기의 항차 기록과 별개).
        AFloatingBarrel* Barrel = World->SpawnActorDeferred<AFloatingBarrel>(WreckBarrelClass, Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn, ESpawnActorScaleMethod::OverrideRootScale);
        // 생성에 실패하면 다음 통으로 넘어갑니다.
        if (!Barrel)
        // 생성 실패를 처리합니다.
        {
            // 다음 통으로 넘어갑니다.
            continue;
        // 생성 실패 처리를 마칩니다.
        }
        // 통마다 고유한 ID를 만듭니다.
        const FName BarrelID(*FString::Printf(TEXT("Wreck_%s_%d"), *GetName(), Index));
        // 보상을 넣고 실패하면 통을 지웁니다.
        if (!Barrel->InitializeGeneratedLoot(BarrelID, ItemID, Quantity, bTradeGood))
        // 보상 지정 실패를 처리합니다.
        {
            // 미완성 통을 제거합니다.
            Barrel->Destroy();
            // 다음 통으로 넘어갑니다.
            continue;
        // 보상 지정 실패 처리를 마칩니다.
        }
        // 생성을 마무리합니다(부력·회수 범위 초기화 포함).
        Barrel->FinishSpawning(Transform);
        // 수명이 있으면 회수되지 않은 통이 그 시간 뒤 사라지게 합니다.
        if (IsValid(Barrel) && WreckBarrelLifetime > 0.f)
        // 수명 지정을 시작합니다.
        {
            // 지정 시간 뒤 제거합니다.
            Barrel->SetLifeSpan(WreckBarrelLifetime);
        // 수명 지정을 마칩니다.
        }
        // 생성 수를 늘립니다.
        ++Spawned;
        // 통 내용을 기록합니다.
        UE_LOG(LogEnemyCombat, Log, TEXT("[EnemyShip] Wreck barrel %s item=%s x%d"), *BarrelID.ToString(), *ItemID.ToString(), Quantity);
    // 통 하나의 생성을 마칩니다.
    }
    // 생성 결과를 기록합니다.
    UE_LOG(LogEnemyCombat, Log, TEXT("[EnemyShip] Wreck barrels spawned=%d/%d radius=%.0f lifetime=%.0f"), Spawned, WreckBarrelCount, WreckScatterRadius, WreckBarrelLifetime);
// 격침 통 생성을 마칩니다.
}

// 보상 테이블에서 품목 하나를 뽑습니다.
bool AEnemyShipPawn::DrawWreckLoot(FName& OutItemID, int32& OutQuantity, bool& bOutTradeGood) const
// 가중치가 양수이고 수량 범위가 올바른 항목만 사용합니다.
{
    // 유효 항목의 가중치 합을 구합니다.
    float TotalWeight = 0.f;
    // 테이블을 순회합니다.
    for (const FSeaBarrelLootEntry& Entry : WreckLootTable)
    // 항목 검사를 시작합니다.
    {
        // 올바른 항목만 합산합니다.
        if (!Entry.ItemID.IsNone() && FMath::IsFinite(Entry.Weight) && Entry.Weight > 0.f && Entry.MinQuantity >= 1 && Entry.MaxQuantity >= Entry.MinQuantity)
        // 합산을 시작합니다.
        {
            // 가중치를 더합니다.
            TotalWeight += Entry.Weight;
        // 합산을 마칩니다.
        }
    // 항목 검사를 마칩니다.
    }
    // 유효 항목이 없으면 실패합니다.
    if (TotalWeight <= 0.f)
    // 빈 테이블을 처리합니다.
    {
        // 설정 문제를 알립니다.
        UE_LOG(LogEnemyCombat, Warning, TEXT("[EnemyShip] WreckLootTable has no valid entries on %s."), *GetName());
        // 실패를 반환합니다.
        return false;
    // 빈 테이블 처리를 마칩니다.
    }
    // 0~합계 사이의 추첨값을 뽑습니다.
    const float Draw = FMath::FRand() * TotalWeight;
    // 누적 가중치를 보관합니다.
    float Cumulative = 0.f;
    // 마지막 유효 항목을 보관해 부동소수 오차에 대비합니다.
    const FSeaBarrelLootEntry* Selected = nullptr;
    // 테이블을 다시 순회합니다.
    for (const FSeaBarrelLootEntry& Entry : WreckLootTable)
    // 선택 검사를 시작합니다.
    {
        // 무효 항목은 건너뜁니다.
        if (Entry.ItemID.IsNone() || !FMath::IsFinite(Entry.Weight) || Entry.Weight <= 0.f || Entry.MinQuantity < 1 || Entry.MaxQuantity < Entry.MinQuantity) continue;
        // 현재 항목을 후보로 둡니다.
        Selected = &Entry;
        // 누적 가중치를 더합니다.
        Cumulative += Entry.Weight;
        // 추첨값이 누적 범위 안이면 선택합니다.
        if (Draw < Cumulative) break;
    // 선택 검사를 마칩니다.
    }
    // 선택 항목이 없으면 실패합니다.
    if (!Selected)
    // 선택 실패를 처리합니다.
    {
        // 실패를 반환합니다.
        return false;
    // 선택 실패 처리를 마칩니다.
    }
    // 품목을 반환합니다.
    OutItemID = Selected->ItemID;
    // 범위 안의 수량을 뽑습니다.
    OutQuantity = FMath::RandRange(Selected->MinQuantity, Selected->MaxQuantity);
    // 교역품 여부를 반환합니다(골드는 통에서 교역품 아님으로 강제).
    bOutTradeGood = Selected->bIsTradeGood;
    // 성공을 반환합니다.
    return true;
// 추첨을 마칩니다.
}

// 침몰 위치와 기울기를 갱신합니다.
void AEnemyShipPawn::UpdateSinking()
// 처음엔 천천히, 갈수록 빠르게 가라앉습니다.
{
    // 월드가 없으면 타이머를 멈춥니다.
    UWorld* World = GetWorld();
    // 월드 유효성을 확인합니다.
    if (!World)
    // 월드 누락을 처리합니다.
    {
        // 처리를 마칩니다.
        return;
    // 월드 검사를 마칩니다.
    }
    // 진행률을 0~1로 구합니다.
    const float Alpha = FMath::Clamp(static_cast<float>((World->GetTimeSeconds() - SinkStartTime) / FMath::Max(SinkDuration, 0.1f)), 0.f, 1.f);
    // 가라앉는 깊이는 점점 빨라지는 곡선을 씁니다.
    const float DepthAlpha = Alpha * Alpha;
    // 기울기는 초반에 빨리 생기고 후반에 천천히 늘어납니다.
    const float TiltAlpha = FMath::Sin(Alpha * HALF_PI);
    // 시작 위치에서 아래로 내려간 위치를 구합니다.
    const FVector NewLocation = SinkStartLocation - FVector(0.f, 0.f, SinkDepth * DepthAlpha);
    // 시작 회전에 앞뒤·좌우 기울기를 더합니다.
    const FRotator NewRotation(SinkStartRotation.Pitch + SinkPitchSign * SinkPitchDegrees * TiltAlpha, SinkStartRotation.Yaw, SinkStartRotation.Roll + SinkRollSign * SinkRollDegrees * TiltAlpha);
    // 물리가 꺼진 선체를 순간 이동으로 옮깁니다.
    SetActorLocationAndRotation(NewLocation, NewRotation, false, nullptr, ETeleportType::TeleportPhysics);
    // 끝까지 가라앉았으면 타이머를 멈춥니다(제거는 수명으로 처리).
    if (Alpha >= 1.f)
    // 침몰 완료를 처리합니다.
    {
        // 갱신을 멈춥니다.
        World->GetTimerManager().ClearTimer(SinkTimer);
    // 침몰 완료 처리를 마칩니다.
    }
// 침몰 갱신을 마칩니다.
}
