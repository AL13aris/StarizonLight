// 프로젝트 설정의 설명 페이지에서 저작권 고지를 작성한다.

// Player/PlayerCharacter.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Player/PlayerCharacter.h"
// GameFramework/SpringArmComponent.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "GameFramework/SpringArmComponent.h"
// Camera/CameraComponent.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Camera/CameraComponent.h"
// Components/SphereComponent.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Components/SphereComponent.h"
// EnhancedInputComponent.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "EnhancedInputComponent.h"
// EnhancedInputSubsystems.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "EnhancedInputSubsystems.h"
// Player/Interactable.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Player/Interactable.h"
// Player/InventorySubsystem.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Player/InventorySubsystem.h"
// SystemManager/StarizonGameInstance.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "SystemManager/StarizonGameInstance.h"
// SystemManager/WorldTimeSubsystem.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "SystemManager/WorldTimeSubsystem.h"
// Components/CapsuleComponent.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Components/CapsuleComponent.h"
// Engine/World.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Engine/World.h"
// EngineUtils.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "EngineUtils.h"
// Ship/PlayerShipPawn.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Ship/PlayerShipPawn.h"
// WaterBodyActor.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "WaterBodyActor.h"
// WaterBodyComponent.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "WaterBodyComponent.h"
// WaterBodyTypes.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "WaterBodyTypes.h"

// 수면 이동에 사용할 수영 속도와 감속·이동 가능 설정을 초기화한다.
UPlayerSurfaceMovementComponent::UPlayerSurfaceMovementComponent()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 수영 중 최대 수평 속도를 초당 250cm로 설정한다.
    MaxSwimSpeed = 250.f;
    // 수영 입력을 멈췄을 때 사용할 감속도를 설정한다.
    BrakingDecelerationSwimming = 400.f;
    // 이 이동 컴포넌트가 수영 가능한 이동 주체임을 표시한다.
    NavAgentProps.bCanSwim = true;
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 워터 바디의 실제 영역을 검사하고 파도를 포함한 가장 높은 수면 높이를 찾는다.
bool UPlayerSurfaceMovementComponent::FindWaterSurface(float& OutSurfaceZ)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 수면 조회와 시간 갱신에 사용할 현재 월드를 가져온다.
    UWorld* World = GetWorld();
    // 월드나 이동 대상 정보가 유효하지 않으면 수면 조회를 실패 처리한다.
    if (!World || !HasValidData()) return false;

    // 워터 바디 목록을 캐시하되 스트리밍되거나 새로 생성된 물도 주기적으로 반영한다.
    // 다음 갱신 시간이 지났으면 로드된 워터 바디 목록을 새로 수집한다.
    if (World->GetTimeSeconds() >= NextWaterCacheRefresh)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 이전에 캐시한 워터 바디 참조 목록을 비운다.
        WaterBodies.Reset();
        // 현재 월드에 로드된 워터 바디 액터들을 순회한다.
        for (TActorIterator<AWaterBody> It(World); It; ++It)
        // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
        {
            // 조회 가능한 워터 바디 컴포넌트가 있는 액터만 선택한다.
            if (UWaterBodyComponent* Water = It->GetWaterBodyComponent())
                // 워터 바디 컴포넌트를 수면 조회용 약한 참조 목록에 추가한다.
                WaterBodies.Add(Water);
        // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
        }
        // 다음 워터 바디 목록 갱신을 현재 시각의 1초 뒤로 예약한다.
        NextWaterCacheRefresh = World->GetTimeSeconds() + 1.0;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 아직 캐릭터 위치에서 유효한 물을 찾지 못한 상태로 시작한다.
    bool bFoundWater = false;
    // 이동 대상 컴포넌트의 현재 월드 위치를 조회한다.
    const FVector Location = UpdatedComponent->GetComponentLocation();
    // 수면 조회에서 필요한 계산 항목을 지정할 플래그를 구성한다.
    const EWaterBodyQueryFlags Flags =
        // 위치 계산에 파도 높이를 포함해 현재 실제 수면을 조회한다.
        EWaterBodyQueryFlags::ComputeLocation | EWaterBodyQueryFlags::IncludeWaves;
    // 캐시한 워터 바디들을 약한 참조로 하나씩 확인한다.
    for (const TWeakObjectPtr<UWaterBodyComponent>& WeakWater : WaterBodies)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 워터 바디 약한 참조에서 아직 살아 있는 객체를 가져온다.
        UWaterBodyComponent* Water = WeakWater.Get();
        // 제거되어 유효하지 않은 워터 바디는 건너뛴다.
        if (!Water) continue;
        // 캐릭터 위치에 가장 가까운 물의 위치와 파도 정보를 조회한다.
        const auto Result = Water->TryQueryWaterInfoClosestToWorldLocation(Location, Flags);
        // 물 정보가 없거나 물 제외 영역에 해당하는 결과를 건너뛴다.
        if (!Result.HasValue() || Result.GetValue().IsInExclusionVolume()) continue;

        // 유효한 물 조회 결과를 참조로 가져온다.
        const FWaterBodyQueryResult& Info = Result.GetValue();
        // 수면 조회만으로는 호수·바다의 실제 영역 바깥에서도 결과가 나올 수 있다.
        // 같은 수평 위치의 평균 수면 바로 아래에서 실제 물 충돌 영역을 검사한다.
        // 같은 수평 위치의 평균 수면 10cm 아래에 실제 물 영역 검사점을 만든다.
        const FVector Probe(Location.X, Location.Y, Info.GetWaterPlaneLocation().Z - 10.f);
        // 실제 물 충돌 영역에 들어 있는지 판정할 값을 초기화한다.
        bool bInsideWater = false;
        // 워터 바디가 가진 실제 영역 감지용 충돌 컴포넌트들을 순회한다.
        for (UPrimitiveComponent* Collision : Water->GetCollisionComponents())
        // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
        {
            // 유효하고 공간 질의가 활성화된 물 충돌 컴포넌트만 검사한다.
            if (Collision && Collision->IsQueryCollisionEnabled()
                // 검사점의 반지름 5cm 구체가 실제 물 영역과 겹치는지 확인한다.
                && Collision->OverlapComponent(Probe, FQuat::Identity, FCollisionShape::MakeSphere(5.f)))
            // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
            {
                // 검사점이 실제 워터 바디 영역 안에 있음을 기록한다.
                bInsideWater = true;
                // 조건을 만족하는 결과를 찾았으므로 현재 반복을 끝낸다.
                break;
            // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
            }
        // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
        }
        // 파도 변위가 포함된 실제 수면 높이를 가져온다.
        const float Height = Info.GetWaterSurfaceLocation().Z;
        // 실제 물 내부의 유한한 수면 높이 중 가장 높은 결과를 선택한다.
        if (bInsideWater && FMath::IsFinite(Height) && (!bFoundWater || Height > OutSurfaceZ))
        // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
        {
            // 선택한 수면 높이를 호출자의 출력 인자에 기록한다.
            OutSurfaceZ = Height;
            // 유효한 물 영역과 수면을 찾았음을 기록한다.
            bFoundWater = true;
        // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
        }
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 실제 물 영역에 속하는 수면을 찾았는지 반환한다.
    return bFoundWater;
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 수심·갑판·바닥·복원 상태를 바탕으로 보행·낙하·수면 수영 전환을 결정한다.
void UPlayerSurfaceMovementComponent::UpdateSurfaceSwimming()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 이동 컴포넌트의 캐릭터·갱신 대상 정보가 없으면 상태 전환을 중단한다.
    if (!HasValidData()) return;

    // 항구 복원 중 수영 전환을 막기 위해 게임 인스턴스를 조회한다.
    const UStarizonGameInstance* GI = GetWorld()->GetGameInstance<UStarizonGameInstance>();
    // 수면 수영 기능이 켜져 있고 이동 주체가 수영 가능한지 확인한다.
    const bool bMaySwim = bEnableSurfaceSwimming && CanEverSwim()
        // 로컬 조작 중이며 탑승 등으로 숨겨지지 않은 캐릭터만 수면 수영을 허용한다.
        && CharacterOwner->IsLocallyControlled() && !CharacterOwner->IsHidden()
        // 캐릭터 충돌이 켜진 상태여야 수면 수영을 허용한다.
        && CharacterOwner->GetActorEnableCollision()
        // 마지막 항구로 저장 위치를 복원 중일 때는 수면 수영 전환을 막는다.
        && !(GI && GI->IsPortRestorePending());
    // 수영 허용 조건이 없거나 보행·낙하·수영 이외의 이동 모드인지 검사한다.
    if (!bMaySwim || (MovementMode != MOVE_Walking && MovementMode != MOVE_Falling
        // 현재 수영 모드도 아니라면 수면 추종 상태를 해제하는 분기로 들어간다.
        && MovementMode != MOVE_Swimming))
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 수면 수영을 끝낼 때 수영 이동 모드였다면 낙하 모드로 돌린다.
        if (bSurfaceSwimming && IsSwimming()) SetMovementMode(MOVE_Falling);
        // 별도 수면 추종 수영이 더 이상 활성화되지 않았음을 표시한다.
        bSurfaceSwimming = false;
        // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
        return;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 크기 배율이 반영된 캐릭터 캡슐 반높이를 잠김 깊이 계산에 사용한다.
    const float HalfHeight = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    // 이동 대상 컴포넌트의 현재 월드 위치를 조회한다.
    const FVector Location = UpdatedComponent->GetComponentLocation();
    // 현재 위치의 물 존재 여부와 파도를 포함한 수면 높이를 갱신한다.
    const bool bInWater = FindWaterSurface(SurfaceZ);
    // 캐릭터가 서서 따라 움직이는 바닥 컴포넌트를 조회한다.
    UPrimitiveComponent* Base = CharacterOwner->GetMovementBase();
    // 지상 이동 중이며 유효한 바닥 소유 액터가 있는지 확인한다.
    const bool bOnShipDeck = IsMovingOnGround() && Base && IsValid(Base->GetOwner())
        // 바닥 소유자가 플레이어 배라면 갑판 위에 서 있는 것으로 판정한다.
        && Base->GetOwner()->IsA<APlayerShipPawn>();

    // 수영 중 다시 설 수 있는 바닥을 찾을 결과 구조체를 준비한다.
    FFindFloorResult Floor;
    // 수면 수영 중에는 현재 위치 아래의 걸을 수 있는 바닥을 조회한다.
    if (bSurfaceSwimming) FindFloor(Location, Floor, false);
    // 걸을 수 있고 초기 관통이 없는 바닥인지 확인한다.
    const bool bCanStand = Floor.IsWalkableFloor() && !Floor.HitResult.bStartPenetrating
        // 바닥까지의 거리가 보행 가능한 허용 거리 이내인지 검사한다.
        && Floor.FloorDist <= MAX_FLOOR_DIST
        // 물이 없거나 바닥 위 수심이 캡슐 반높이의 0.9배보다 얕을 때 다시 설 수 있다.
        && (!bInWater || SurfaceZ - Floor.HitResult.ImpactPoint.Z < HalfHeight * 0.9f);

    // 수면 수영 중 얕고 걸을 수 있는 바닥을 찾으면 보행으로 돌아간다.
    if (bSurfaceSwimming && bCanStand)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 별도 수면 추종 수영이 더 이상 활성화되지 않았음을 표시한다.
        bSurfaceSwimming = false;
        // 이동 모드를 보행으로 전환한다.
        SetMovementMode(MOVE_Walking);
        // 찾은 바닥 컴포넌트와 뼈를 캐릭터의 이동 기반으로 지정한다.
        CharacterOwner->SetBase(Floor.HitResult.GetComponent(), Floor.HitResult.BoneName);
        // 플레이어의 수면 수영·보행 전환 결과를 지정한 로그 수준으로 출력한다.
        UE_LOG(LogTemp, Log, TEXT("[PlayerWater] Walking player=%s"), *GetNameSafe(CharacterOwner));
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 수영 모드나 물을 벗어났거나 발이 수면보다 15cm 이상 높아지면 수면 추종을 끝낸다.
    else if (bSurfaceSwimming && (!IsSwimming() || !bInWater || Location.Z - HalfHeight > SurfaceZ + 15.f))
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 별도 수면 추종 수영이 더 이상 활성화되지 않았음을 표시한다.
        bSurfaceSwimming = false;
        // 물을 떠났지만 아직 수영 모드라면 낙하 모드로 전환한다.
        if (IsSwimming()) SetMovementMode(MOVE_Falling);
        // 플레이어의 수면 수영·보행 전환 결과를 지정한 로그 수준으로 출력한다.
        UE_LOG(LogTemp, Log, TEXT("[PlayerWater] Left water player=%s"), *GetNameSafe(CharacterOwner));
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 수면 추종 중이 아니며 물 안에 있고 배 갑판 위도 아닌 상태를 검사한다.
    else if (!bSurfaceSwimming && bInWater && !bOnShipDeck
        // 발에서 수면까지 깊이가 캡슐 반높이의 1.15배 이상이면 수영을 시작한다.
        && SurfaceZ - (Location.Z - HalfHeight) >= HalfHeight * 1.15f)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 별도 수면 추종 수영을 활성화한다.
        bSurfaceSwimming = true;
        // 물에 뜨기 시작한 캐릭터와 기존 보행 바닥의 연결을 해제한다.
        CharacterOwner->SetBase(nullptr);
        // 기존 수직 속도를 없애 수면 추종 계산으로 다시 결정한다.
        Velocity.Z = 0.f;
        // 캐릭터의 이동 모드를 수영으로 전환한다.
        SetMovementMode(MOVE_Swimming);
        // 플레이어의 수면 수영·보행 전환 결과를 지정한 로그 수준으로 출력한다.
        UE_LOG(LogTemp, Log, TEXT("[PlayerWater] Surface swimming player=%s"), *GetNameSafe(CharacterOwner));
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 기본 이동 갱신 전에 현재 수면 수영 상태를 갱신한다.
void UPlayerSurfaceMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType,
    // 현재 프레임 갱신 정보 구조체를 입력으로 받아 함수 정의를 마친다.
    FActorComponentTickFunction* ThisTickFunction)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 부모 이동 계산 전에 수영 진입·이탈과 최신 수면 높이를 갱신한다.
    UpdateSurfaceSwimming();
    // 수면 상태 갱신 후 부모의 프레임 이동 처리를 실행한다.
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 수면 수영 중에는 별도 물리 볼륨의 수영 전환이 수면 상태를 덮어쓰지 않게 한다.
void UPlayerSurfaceMovementComponent::PhysicsVolumeChanged(APhysicsVolume* NewVolume)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 이 수면 상태는 별도 PhysicsVolume 대신 워터 바디 충돌 영역으로 결정한다.
    // 별도 수면 수영 중이 아닐 때만 물리 볼륨 변경을 기본 이동 로직에 맡긴다.
    if (!bSurfaceSwimming) Super::PhysicsVolumeChanged(NewVolume);
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 수평 입력 이동과 제한된 수직 수면 추종을 충돌 검사·계단 오르기와 함께 계산한다.
void UPlayerSurfaceMovementComponent::PhysSwimming(float DeltaTime, int32 Iterations)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 별도 수면 추종이 꺼져 있으면 엔진 기본 수영 처리를 사용한다.
    if (!bSurfaceSwimming)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 수면 추종 대신 부모 이동 컴포넌트의 기본 수영 물리를 실행한다.
        Super::PhysSwimming(DeltaTime, Iterations);
        // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
        return;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 이번 프레임에서 아직 물리 계산하지 않은 시간을 전체 프레임 시간으로 초기화한다.
    float RemainingTime = DeltaTime;
    // 남은 시간이 충분하고 최대 반복 횟수를 넘지 않는 동안 이동을 분할 계산한다.
    while (RemainingTime >= MIN_TICK_TIME && Iterations < MaxSimulationIterations
        // 이동 정보가 유효하고 여전히 수영 중일 때만 물리 반복을 계속한다.
        && HasValidData() && IsSwimming())
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 현재 프레임의 물리 분할 계산 횟수를 하나 늘린다.
        ++Iterations;
        // 남은 시간과 반복 횟수에 따라 이번 이동 계산의 시간 간격을 정한다.
        const float TimeTick = GetSimulationTimeStep(RemainingTime, Iterations);
        // 이번에 사용할 시간 간격을 아직 처리하지 않은 시간에서 뺀다.
        RemainingTime -= TimeTick;
        // 실제 이동 후 속도를 계산할 기준으로 이동 전 위치를 저장한다.
        const FVector OldLocation = UpdatedComponent->GetComponentLocation();
        // 이번 분할 이동의 순간이동 여부를 초기화한다.
        bJustTeleported = false;
        // 입력 가속도의 수직 성분을 제거해 수평 수영 입력만 반영한다.
        Acceleration.Z = 0.f;
        // 기존 수직 속도를 없애 수면 추종 계산으로 다시 결정한다.
        Velocity.Z = 0.f;
        // 유체 감쇠와 수영 감속을 사용해 이번 시간 간격의 이동 속도를 계산한다.
        CalcVelocity(TimeTick, 2.f, true, BrakingDecelerationSwimming);

        // 크기 배율이 반영된 캐릭터 캡슐 반높이를 잠김 깊이 계산에 사용한다.
        const float HalfHeight = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        // 수면 아래 목표 잠김 비율을 0.2~0.8로 제한해 캡슐 중심의 목표 높이를 계산한다.
        const float TargetZ = SurfaceZ - HalfHeight * FMath::Clamp(SurfaceImmersionRatio, 0.2f, 0.8f);
        // 순간이동이나 캐릭터 강체 물리 대신 속도를 제한한 지수 보간으로 목표 높이에 접근한다.
        // 목표 캡슐 높이와 현재 높이의 차이를 계산한다.
        const float HeightDelta = (TargetZ - OldLocation.Z)
            // 추종 속도를 최소 0.1로 보정한 지수 보간 계수로 이번 높이 변화량을 제한한다.
            * (1.f - FMath::Exp(-FMath::Max(0.1f, SurfaceFollowRate) * TimeTick));
        // 수면 추종 수직 속도의 상한이 최소 초당 1cm 이상이 되도록 보정한다.
        const float MaxVerticalSpeed = FMath::Max(1.f, MaxSurfaceVerticalSpeed);
        // 보간 높이 변화량을 속도로 바꾸고 위아래 최대 속도 범위로 제한한다.
        Velocity.Z = FMath::Clamp(HeightDelta / TimeTick, -MaxVerticalSpeed, MaxVerticalSpeed);
        // 이번 시간 간격의 속도로 실제 이동할 변위 벡터를 계산한다.
        const FVector Delta = Velocity * TimeTick;

        // 이동 중 충돌한 물체와 표면 정보를 받을 결과 구조체를 준비한다.
        FHitResult Hit;
        // 현재 회전을 유지하며 충돌 스윕을 수행해 계산한 변위만큼 안전하게 이동한다.
        SafeMoveUpdatedComponent(Delta, UpdatedComponent->GetComponentQuat(), true, Hit);
        // 이동·충돌 콜백 이후 대상이 사라졌거나 수영이 끝났으면 추가 물리 계산을 중단한다.
        if (!HasValidData() || !IsSwimming()) return;
        // 실제로 진행을 막는 충돌이 있었을 때 계단 오르기와 표면 미끄러짐을 처리한다.
        if (Hit.IsValidBlockingHit())
        // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
        {
            // 얕은 물가와 낮은 단차에서는 보행으로 이어지게 하되 단단한 선체 충돌은 유지한다.
            // 충돌 표면을 단차로 올라섰는지 기록할 값을 초기화한다.
            bool bSteppedUp = false;
            // 충돌면이 충분히 수직에 가깝고 올라설 수 있는 표면인지 검사한다.
            if (FMath::Abs(Hit.ImpactNormal.Z) < 0.2f && CanStepUp(Hit))
                // 충돌 뒤 남은 이동량으로 낮은 단차를 올라가 보며 성공 여부를 저장한다.
                bSteppedUp = StepUp(FVector::DownVector, Delta * (1.f - Hit.Time), Hit);
            // 단차를 올라서지 못했을 때 일반 충돌과 표면 미끄러짐을 적용한다.
            if (!bSteppedUp)
            // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
            {
                // 충돌 대상과 이번 시간·변위를 기본 충돌 처리에 전달한다.
                HandleImpact(Hit, TimeTick, Delta);
                // 이동·충돌 콜백 이후 대상이 사라졌거나 수영이 끝났으면 추가 물리 계산을 중단한다.
                if (!HasValidData() || !IsSwimming()) return;
                // 충돌 후 남은 이동을 표면에 접하는 방향으로 미끄러뜨린다.
                SlideAlongSurface(Delta, 1.f - Hit.Time, Hit.Normal, Hit, true);
            // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
            }
        // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
        }
        // 이동·충돌 콜백 이후 대상이 사라졌거나 수영이 끝났으면 추가 물리 계산을 중단한다.
        if (!HasValidData() || !IsSwimming()) return;
        // 순간이동으로 위치가 바뀐 경우가 아니면 실제 변위로 속도를 갱신한다.
        if (!bJustTeleported)
            // 충돌 처리 후 실제 이동 거리를 시간으로 나눠 다음 계산의 속도로 사용한다.
            Velocity = (UpdatedComponent->GetComponentLocation() - OldLocation) / TimeTick;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 액터의 기본값을 초기화한다.
// 수면 이동 컴포넌트와 카메라·상호작용 감지기를 구성한다.
APlayerCharacter::APlayerCharacter(const FObjectInitializer& ObjectInitializer)
    // 기본 캐릭터 이동 컴포넌트를 수면 수영 기능이 있는 사용자 컴포넌트로 교체해 부모를 생성한다.
    : Super(ObjectInitializer.SetDefaultSubobjectClass<UPlayerSurfaceMovementComponent>(ACharacter::CharacterMovementComponentName))
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
 	// 이 캐릭터가 매 프레임 Tick을 호출하도록 허용한다. 프레임 갱신이 불필요하면 끌 수 있다.
	// 액터가 매 프레임 Tick을 실행할 수 있도록 허용한다.
	PrimaryActorTick.bCanEverTick = true;

	// 카메라와 캐릭터 사이 거리·회전을 관리할 기본 스프링 암을 생성한다.
	CameraArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
	
	// 플레이어 시점을 제공할 기본 카메라 컴포넌트를 생성한다.
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));

	// 가까운 상호작용 대상을 감지할 구체 컴포넌트를 생성한다.
	InteractionDetector = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionDetector"));

	// 카메라 암을 캐릭터 루트에 부착해 캐릭터 이동을 따르게 한다.
	CameraArm->SetupAttachment(RootComponent);

	// 실제 카메라를 스프링 암에 부착한다.
	FollowCamera->SetupAttachment(CameraArm);

	// 상호작용 감지 구체를 캐릭터 루트에 부착한다.
	InteractionDetector->SetupAttachment(RootComponent);

	// 일반 보행 상호작용 감지 반지름을 150cm로 설정한다.
	InteractionDetector->SetSphereRadius(150.f);

	// 감지 구체에 동적 객체 겹침용 충돌 프로파일을 적용한다.
	InteractionDetector->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	// 카메라가 캐릭터로부터 얼마나 떨어질지
	// 캐릭터와 카메라 사이 스프링 암의 목표 거리를 300cm로 설정한다.
	CameraArm->TargetArmLength = 300.0f;
	// 컨트롤러(마우스) 회전을 따라가게
	// 카메라 암이 플레이어 컨트롤러의 시점 회전을 따르게 한다.
	CameraArm->bUsePawnControlRotation = true;

	// 겹침 시작 시 상호작용 대상 기억를 실행하도록 동적 이벤트에 구독한다.
	InteractionDetector->OnComponentBeginOverlap.AddDynamic(this, &APlayerCharacter::OnOverlapBegin);
	// 겹침 종료 시 대상 유효성 재검사를 실행하도록 동적 이벤트에 구독한다.
	InteractionDetector->OnComponentEndOverlap.AddDynamic(this, &APlayerCharacter::OnOverlapEnd);

// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 게임 시작 또는 액터 생성 후 초기화를 수행한다.
// 플레이 시작 시 부모 초기화와 이 클래스의 시작 준비를 수행한다.
void APlayerCharacter::BeginPlay()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 부모 클래스의 플레이 시작 초기화를 먼저 수행한다.
	Super::BeginPlay();
	
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 매 프레임 기본 갱신을 수행한다.
// 부모 클래스에 프레임 경과 시간을 전달해 기본 갱신을 이어 간다.
void APlayerCharacter::Tick(float DeltaTime)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 프레임 경과 시간을 부모 클래스의 갱신에 전달한다.
	Super::Tick(DeltaTime);

// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 플레이어 입력과 실행할 기능을 연결한다.
// 로컬 입력 매핑을 적용하고 이동·시점·상호작용·점프 액션을 연결한다.
void APlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 부모 클래스의 기본 입력 컴포넌트 연결을 먼저 수행한다.
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// 캐릭터를 소유한 컨트롤러가 플레이어 컨트롤러일 때 입력 설정을 진행한다.
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 로컬 플레이어의 향상된 입력 서브시스템을 조회하고 유효성을 검사한다.
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			// 해당 플레이어의 로컬 입력 서브시스템을 가져와 조건식의 변수에 저장한다.
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
		{
			// 기본 입력 매핑을 우선순위 0으로 로컬 플레이어에게 적용한다.
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
		}
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}
	// 3단계: 함수 바인딩
	// 입력 컴포넌트가 향상된 입력 액션을 지원하는 형식인지 확인한다.
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// Move, Look — Triggered (누르고 있는 동안 계속)
		// 이동 액션이 활성화되는 동안 이동 축 처리 함수를 호출하도록 연결한다.
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Move);
		// 시점 액션이 활성화되는 동안 카메라 회전 축 처리 함수를 연결한다.
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Look);

		// 상호작용은 입력 시작 이벤트에 연결한다.
		// 상호작용 입력이 시작되는 순간 한 번 대상 선택과 실행을 호출한다.
		EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &APlayerCharacter::Interact);

		// Jump — Started/Completed (누를 때/뗄 때, DoJumpStart/DoJumpEnd로)
		// 점프 입력을 누르는 순간 점프 시작 함수를 실행한다.
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &APlayerCharacter::DoJumpStart);
		// 점프 입력을 놓아 완료됐을 때 추가 점프 입력을 끝낸다.
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &APlayerCharacter::DoJumpEnd);
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}

// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 입력 액션의 2차원 이동 축을 읽어 캐릭터 이동 처리에 전달한다.
void APlayerCharacter::Move(const FInputActionValue& Value)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 이동 액션 값을 좌우·전후의 2차원 축으로 읽는다.
	FVector2D MovementVector = Value.Get<FVector2D>();

	// 가로축을 좌우 이동, 세로축을 전후 이동 처리에 전달한다.
	DoMove(MovementVector.X, MovementVector.Y);
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 입력 액션의 2차원 시점 축을 읽어 카메라 회전 처리에 전달한다.
void APlayerCharacter::Look(const FInputActionValue& Value)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 시점 액션 값을 수평·수직의 2차원 축으로 읽는다.
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// 읽은 가로·세로 시점 축을 컨트롤러 회전 처리에 전달한다.
	DoLook(LookAxisVector.X, LookAxisVector.Y);
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 수영 중에는 재탑승 가능한 배를 찾고 지상에서는 겹친 상호작용 대상을 다시 선택한다.
void APlayerCharacter::Interact()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 수영 중이며 월드가 있으면 일반 감지 대신 물에서 재탑승할 배를 찾는다.
    if (GetCharacterMovement()->IsSwimming() && GetWorld())
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 선체는 일반적인 150cm 상호작용 구체보다 멀리 있을 수 있으므로 수영 중에는 별도로 찾는다.
        // 물에서 탑승 가능한 가장 가까운 배의 참조를 초기화한다.
        APlayerShipPawn* NearestShip = nullptr;
        // 배 거리 비교의 초기 최솟값을 가능한 가장 큰 값으로 둔다.
        double BestShipDistanceSq = TNumericLimits<double>::Max();
        // 월드의 플레이어 배들을 순회해 수영 중 재탑승 가능한 후보를 찾는다.
        for (TActorIterator<APlayerShipPawn> It(GetWorld()); It; ++It)
        // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
        {
            // 이 캐릭터가 물에서 탑승할 수 없는 배는 후보에서 제외한다.
            if (!It->CanBoardFromWater(this)) continue;
            // 현재 캐릭터와 후보 배 사이의 제곱 거리를 계산한다.
            const double DistanceSq = FVector::DistSquared(GetActorLocation(), It->GetActorLocation());
            // 지금까지 찾은 재탑승 후보보다 가까운 배인지 비교한다.
            if (DistanceSq < BestShipDistanceSq)
            // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
            {
                // 더 가까운 배의 제곱 거리를 새 비교 기준으로 저장한다.
                BestShipDistanceSq = DistanceSq;
                // 더 가까운 탑승 가능 배를 현재 최선 후보로 기억한다.
                NearestShip = *It;
            // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
            }
        // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
        }
        // 물에서 재탑승할 유효 후보를 찾았을 때 배에 상호작용을 요청한다.
        if (NearestShip)
        // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
        {
            // 배 탑승 또는 상호작용 대상 탐색 결과를 지정한 로그 수준으로 출력한다.
            UE_LOG(LogTemp, Log, TEXT("[ShipBoard] Water interaction player=%s ship=%s"),
                // 앞선 진단 로그에 액터 이름를 인자로 전달한다.
                *GetName(), *NearestShip->GetName());
            // 찾은 배의 상호작용 인터페이스에 현재 캐릭터의 재탑승 요청을 전달한다.
            IInteractable::Execute_OnInteract(NearestShip, this);
        // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
        }
        // 탑승할 배를 못 찾았고 플레이어 컨트롤러가 있으면 거리 안내를 표시한다.
        else if (APlayerController* PC = Cast<APlayerController>(GetController()))
        // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
        {
            // 플레이어에게 배 옆으로 더 가까이 이동한 뒤 상호작용하도록 안내한다.
            PC->ClientMessage(TEXT("배 옆으로 더 가까이 이동한 뒤 상호작용 키를 누르세요."));
        // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
        }
        // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
        return;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
	// 입력 순간 감지기를 다시 조회한다. 여러 컴포넌트를 가진 배에서 겹침 하나가 끝나더라도
	// 다른 컴포넌트와 여전히 겹치는 상호작용 대상까지 지우지 않아야 한다.
	// 현재 감지 구체와 겹친 상호작용 후보 액터 목록을 준비한다.
	TArray<AActor*> OverlappingActors;
	// 감지 컴포넌트가 있을 때만 실제 겹침 목록을 조회한다.
	if (InteractionDetector)
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 입력 순간 감지 구체에 겹친 액터를 새로 수집한다.
		InteractionDetector->GetOverlappingActors(OverlappingActors);
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}
	// 이번 입력에서 실제로 사용할 상호작용 대상을 초기화한다.
	AActor* Target = nullptr;
	// 가장 가까운 상호작용 후보를 찾기 위한 거리 기준을 최댓값으로 초기화한다.
	double BestDistanceSq = TNumericLimits<double>::Max();
	// 현재 겹친 액터들을 하나씩 검사한다.
	for (AActor* Candidate : OverlappingActors)
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 무효 액터·자기 자신·상호작용 인터페이스가 없는 액터는 제외한다.
		if (!IsValid(Candidate) || Candidate == this || !Candidate->Implements<UInteractable>()) continue;
		// 기존 대상이 여전히 겹친다면 거리 재선택보다 우선 유지한다.
		if (Candidate == CurrentInteractable)
		// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
		{
			// 검사한 액터를 이번 입력의 상호작용 대상으로 선택한다.
			Target = Candidate;
			// 조건을 만족하는 결과를 찾았으므로 현재 반복을 끝낸다.
			break;
		// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
		}
		// 캐릭터와 현재 후보 액터 사이의 제곱 거리를 비교용으로 계산한다.
		const double DistanceSq = FVector::DistSquared(GetActorLocation(), Candidate->GetActorLocation());
		// 현재 후보가 지금까지 선택한 상호작용 대상보다 가까운지 검사한다.
		if (DistanceSq < BestDistanceSq)
		// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
		{
			// 더 가까운 후보의 거리를 이후 비교 기준으로 갱신한다.
			BestDistanceSq = DistanceSq;
			// 검사한 액터를 이번 입력의 상호작용 대상으로 선택한다.
			Target = Candidate;
		// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
		}
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}
	// 이번 입력에서 다시 검증한 대상을 현재 상호작용 참조에 반영한다.
	CurrentInteractable = Target;
	// 배 탑승 또는 상호작용 대상 탐색 결과를 지정한 로그 수준으로 출력한다.
	UE_LOG(LogTemp, Log, TEXT("[ShipInteract] Input player=%s overlaps=%d target=%s"),
		// 앞선 진단 로그에 대상 정보·액터 이름·겹친 액터 수를 인자로 전달한다.
		*GetName(), OverlappingActors.Num(), *GetNameSafe(Target));
	// 선택한 대상이 유효하면 실제 인터페이스 호출을 수행한다.
	if (IsValid(Target))
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 대상 액터의 상호작용 이벤트에 현재 캐릭터를 요청자로 전달한다.
		IInteractable::Execute_OnInteract(Target, this);
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}
	// 앞선 조건에 해당하지 않는 경우의 대체 처리를 시작한다.
	else
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 배 탑승 또는 상호작용 대상 탐색 결과를 지정한 로그 수준으로 출력한다.
		UE_LOG(LogTemp, Warning, TEXT("[ShipInteract] No interactable in detector. Check distance and overlap collision settings."));
		// 현재 겹친 액터들을 하나씩 검사한다.
		for (AActor* Candidate : OverlappingActors)
		// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
		{
			// 배 탑승 또는 상호작용 대상 탐색 결과를 지정한 로그 수준으로 출력한다.
			UE_LOG(LogTemp, Log, TEXT("[ShipInteract] Overlap actor=%s"), *GetNameSafe(Candidate));
		// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
		}
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 컨트롤러의 수평 시점 방향을 기준으로 전후·좌우 이동 입력을 적용한다.
void APlayerCharacter::DoMove(float Right, float Forward)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 컨트롤러가 있는 캐릭터에만 이동·시점 입력을 적용한다.
	if (GetController() != nullptr)
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 컨트롤러의 회전값 Yaw 가져오기

		// 현재 컨트롤러의 시점 회전을 가져온다.
		const FRotator Rotation = GetController()->GetControlRotation();
		// 시점의 상하 기울기와 롤을 제외하고 수평 회전만 남긴다.
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// 회전 기준으로 앞 방향 오른쪽 방향 구하기
		// 수평 회전 기준의 전방 방향 벡터를 구한다.
		// 수평 시점 회전에서 캐릭터의 전후 이동 기준 방향을 구한다.
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// 수평 회전 기준의 오른쪽 방향 벡터를 구한다.
		// 수평 시점 회전에서 캐릭터의 좌우 이동 기준 방향을 구한다.
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// 전후·좌우 축 입력을 캐릭터 이동에 반영한다.
		// 시점 기준 전방 벡터에 전후 축 입력을 적용한다.
		AddMovementInput(ForwardDirection, Forward);
		// 시점 기준 오른쪽 벡터에 좌우 축 입력을 적용한다.
		AddMovementInput(RightDirection, Right);
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 컨트롤러에 수평 회전과 부호를 반전한 수직 회전 입력을 적용한다.
void APlayerCharacter::DoLook(float Yaw, float Pitch)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 컨트롤러가 있는 캐릭터에만 이동·시점 입력을 적용한다.
	if (GetController() != nullptr)
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 수평 시점 입력을 컨트롤러의 Yaw 회전에 더한다.
		AddControllerYawInput(Yaw);
		// 수직 입력의 부호를 반전해 컨트롤러의 Pitch 회전에 더한다.
		AddControllerPitchInput(-Pitch);
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}

// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 캐릭터 기본 점프를 시작한다.
void APlayerCharacter::DoJumpStart()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 부모 캐릭터의 기본 점프 시작 동작을 호출한다.
	Super::Jump();
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 캐릭터 기본 점프의 추가 상승 입력을 끝낸다.
void APlayerCharacter::DoJumpEnd()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 부모 캐릭터의 점프 유지 입력을 종료한다.
	Super::StopJumping();
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 겹침을 시작한 액터가 상호작용 인터페이스를 가지면 현재 대상으로 기억한다.
void APlayerCharacter::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 겹친 액터가 존재하며 상호작용 인터페이스를 구현했는지 검사한다.
	if (OtherActor && OtherActor->Implements<UInteractable>())
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 새로 겹친 상호작용 가능 액터를 현재 대상으로 기억한다.
		CurrentInteractable = OtherActor;
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}

// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 현재 대상과 다른 컴포넌트도 더 이상 겹치지 않을 때만 대상 참조를 비운다.
void APlayerCharacter::OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 겹침이 끝난 액터가 현재 기억한 상호작용 대상인지 확인한다.
	if (OtherActor == CurrentInteractable &&
		// 감지기가 없거나 다른 컴포넌트도 더 이상 겹치지 않을 때만 대상을 지운다.
		(!InteractionDetector || !InteractionDetector->IsOverlappingActor(OtherActor)))
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 더 이상 상호작용 범위에 없는 대상 참조를 비운다.
		CurrentInteractable = nullptr;
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// ===== 디버그 콘솔 명령 (테스트 전용) =====

// 디버그 콘솔에서 지정 아이템을 인벤토리에 추가하고 결과를 출력한다.
void APlayerCharacter::Debug_AddItem(FName ItemID, int32 Qty)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 게임 인스턴스가 있을 때 디버그 조작에 사용할 인벤토리 서브시스템을 가져온다.
	UInventorySubsystem* Inv = GetGameInstance() ? GetGameInstance()->GetSubsystem<UInventorySubsystem>() : nullptr;
	// 인벤토리 서브시스템이 없으면 디버그 명령 실패를 처리한다.
	if (!Inv)
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 디버그 명령의 인벤토리·날짜·퀘스트 처리 결과를 지정한 로그 수준으로 출력한다.
		UE_LOG(LogTemp, Error, TEXT("Debug_AddItem: InventorySubsystem 없음"));
		// 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
		return;
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}
	// 디버그 명령에서 지정한 품목과 수량을 기존 인벤토리 지급 함수에 전달한다.
	Inv->AddItem(ItemID, Qty);
	// 디버그 명령의 인벤토리·날짜·퀘스트 처리 결과를 지정한 로그 수준으로 출력한다.
	UE_LOG(LogTemp, Log, TEXT("Debug_AddItem: %s +%d (현재 %d)"), *ItemID.ToString(), Qty, Inv->GetItemCount(ItemID));
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 디버그 콘솔에서 게임 인스턴스의 퀘스트 완료를 직접 시도하고 결과를 출력한다.
void APlayerCharacter::Debug_CompleteQuest(FName MerchantID)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 퀘스트와 저장 상태를 관리하는 게임 인스턴스를 가져온다.
	UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
	// 필요한 게임 인스턴스가 없는 경우를 처리한다.
	if (!GI)
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 디버그 명령의 인벤토리·날짜·퀘스트 처리 결과를 지정한 로그 수준으로 출력한다.
		UE_LOG(LogTemp, Error, TEXT("Debug_CompleteQuest: StarizonGameInstance 아님"));
		// 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
		return;
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}
	// 실제로 완료된 퀘스트의 조건을 전달받을 임시 구조체를 준비한다.
	FQuestData Completed;
	// 제출 실패 시 호출자가 확인할 사유 문자열을 준비한다.
	FString FailReason;
	// 상인 NPC 경로를 거치지 않고 게임 인스턴스에서 퀘스트 완료를 직접 시험한다.
	const bool bOK = GI->TryCompleteQuest(MerchantID, Completed, FailReason);
	// 디버그 명령의 인벤토리·날짜·퀘스트 처리 결과를 지정한 로그 수준으로 출력한다.
	UE_LOG(LogTemp, Log, TEXT("Debug_CompleteQuest(%s): %s%s"),
		// 앞선 진단 로그에 상인 식별자·실패 사유·완료 성공 여부를 인자로 전달한다.
		*MerchantID.ToString(), bOK ? TEXT("성공") : TEXT("실패 - "), bOK ? TEXT("") : *FailReason);
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 디버그 콘솔에서 하루 이상 날짜를 넘겨 날짜 이벤트와 재입고를 시험한다.
void APlayerCharacter::Debug_SkipDay(int32 Days)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 디버그 날짜 변경에 사용할 시간 서브시스템을 가져온다.
	UWorldTimeSubsystem* Time = GetGameInstance() ? GetGameInstance()->GetSubsystem<UWorldTimeSubsystem>() : nullptr;
	// 시간 서브시스템이 없으면 날짜 변경 명령을 실패 처리한다.
	if (!Time)
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 디버그 명령의 인벤토리·날짜·퀘스트 처리 결과를 지정한 로그 수준으로 출력한다.
		UE_LOG(LogTemp, Error, TEXT("Debug_SkipDay: WorldTimeSubsystem 없음"));
		// 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
		return;
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}
	// 요청 일수를 최소 하루로 보정해 게임 날짜와 날짜 변경 이벤트를 진행시킨다.
	Time->AdvanceDays(FMath::Max(1, Days));
	// 디버그 명령의 인벤토리·날짜·퀘스트 처리 결과를 지정한 로그 수준으로 출력한다.
	UE_LOG(LogTemp, Log, TEXT("Debug_SkipDay: %d일 경과 → 현재 Day %d"), FMath::Max(1, Days), Time->GetCurrentDay());
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

