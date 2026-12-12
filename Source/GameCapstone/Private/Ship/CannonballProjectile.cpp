// 프로젝트 설정의 설명 페이지에 저작권 정보를 작성합니다.


// Ship/CannonballProjectile.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Ship/CannonballProjectile.h"
// Components/SphereComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Components/SphereComponent.h"
// Components/StaticMeshComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Components/StaticMeshComponent.h"
// GameFramework/ProjectileMovementComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "GameFramework/ProjectileMovementComponent.h"
// Ship/Damageable.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Ship/Damageable.h"
// UObject/ConstructorHelpers.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "UObject/ConstructorHelpers.h"
// 공통 전투 연출 재생 함수(AShipBase::PlayCombatFXAtLocation)를 사용할 수 있게 포함합니다.
#include "Ship/ShipBase.h"
// 수면 질의에 사용할 물 액터 형식을 포함합니다.
#include "WaterBodyActor.h"
// 수면 질의에 사용할 물 컴포넌트 형식을 포함합니다.
#include "WaterBodyComponent.h"
// 파도를 포함한 수면 조회 보조 함수를 사용할 수 있게 포함합니다.
#include "Ship/WaterSurfaceQuery.h"
// 월드의 물 액터를 순회할 반복자를 포함합니다.
#include "EngineUtils.h"
// 수면 감지 타이머를 등록할 타이머 관리자를 포함합니다.
#include "TimerManager.h"
// 이펙트 슬롯 형식을 포함합니다.
#include "Particles/ParticleSystem.h"
// 소리 슬롯 형식을 포함합니다.
#include "Sound/SoundBase.h"
// 소리 감쇠 설정 형식을 포함합니다.
#include "Sound/SoundAttenuation.h"
// 비행 소리 컴포넌트 형식을 포함합니다.
#include "Components/AudioComponent.h"
// 비행 꼬리의 Niagara 생성 함수를 사용합니다.
#include "NiagaraFunctionLibrary.h"
// 비행 꼬리의 Niagara 에셋 형식을 사용합니다.
#include "NiagaraSystem.h"
// 비행 꼬리의 Niagara 컴포넌트 형식을 사용합니다.
#include "NiagaraComponent.h"
// 비행 꼬리의 Cascade 컴포넌트 형식을 사용합니다.
#include "Particles/ParticleSystemComponent.h"
// 비행 꼬리의 Cascade 생성 함수를 사용합니다.
#include "Kismet/GameplayStatics.h"
// 꼬리 소유권을 옮길 월드 설정 액터 형식을 사용합니다.
#include "GameFramework/WorldSettings.h"

// 생성 시 사용할 구성 요소와 기본 값을 초기화합니다.
ACannonballProjectile::ACannonballProjectile()
// 시작 블록: 충돌 구체와 이동 컴포넌트를 갖춘 함포 발사체의 생성자를 정의합니다.
{
    // 포탄 액터 자체의 프레임 갱신은 끄고 이동 컴포넌트가 비행을 담당하게 합니다.
    PrimaryActorTick.bCanEverTick = false;

    // 포탄의 충돌 판정을 전담하는 구체를 기본 하위 컴포넌트로 생성합니다.
    CollisionComponent = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComponent"));
    // 포탄의 충돌 판정을 전담하는 구체의 기본 충돌 반지름을 75cm로 지정합니다.
    CollisionComponent->InitSphereRadius(75.f);
    // 포탄의 충돌 판정을 전담하는 구체에 BlockAllDynamic 충돌 프로필을 적용합니다.
    CollisionComponent->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    // 충돌 구체를 액터의 루트로 지정합니다.
    RootComponent = CollisionComponent;

    // 포탄 외형을 표시하는 정적 메시를 기본 하위 컴포넌트로 생성합니다.
    ProjectileMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ProjectileMesh"));
    // 포탄 외형 메시를 루트 충돌 구체에 부착해 포탄의 움직임을 따르게 합니다.
    ProjectileMesh->SetupAttachment(RootComponent);
    // 충돌 판정은 CollisionComponent가 전담
    ProjectileMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    // BP_Cannonball에서 아직 메시를 안 채워도 눈에 보이도록 엔진 기본 구체를 기본값으로 지정.
    // BP에서 커스텀 메시로 오버라이드하면 그쪽이 우선됨 — 이건 어디까지나 플레이스홀더.
    static ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultSphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    // 기본 포탄 구체 에셋을 찾았을 때만 외형을 설정합니다.
    if (DefaultSphereMesh.Succeeded())
    // 시작 블록: 기본 포탄 구체 에셋을 찾았을 때만 외형을 설정합니다.
    {
        // 포탄 외형을 표시하는 정적 메시에 찾은 엔진 기본 구체 메시를 지정합니다.
        ProjectileMesh->SetStaticMesh(DefaultSphereMesh.Object);
        // 기본 구체 반지름 50 → 1.5배로 콜리전 반지름(75)에 맞춤
        ProjectileMesh->SetRelativeScale3D(FVector(1.5f));
    // 종료 블록: 기본 포탄 구체 에셋을 찾았을 때만 외형을 설정합니다.
    }

    // 포탄 속도와 중력을 적용하는 이동 컴포넌트를 기본 하위 컴포넌트로 생성합니다.
    ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
    // 포탄 이동이 충돌 구체를 실제로 움직이도록 갱신 대상을 지정합니다.
    ProjectileMovement->UpdatedComponent = CollisionComponent;
    // [2026-09-13] Ship/_WorkLog.md P0 권장값(속도 8000~10000 / 중력 0.1~0.2) 반영 — BP에서 더 조정 가능.
    ProjectileMovement->InitialSpeed = 9000.f;
    // 포탄 이동 속도의 상한을 초당 9000cm로 지정합니다.
    ProjectileMovement->MaxSpeed = 9000.f;
    // 포탄 외형이 현재 비행 방향을 바라보게 합니다.
    ProjectileMovement->bRotationFollowsVelocity = true;
    // 포탄에는 월드 중력의 0.15배를 적용합니다.
    ProjectileMovement->ProjectileGravityScale = 0.15f;

    // 충돌 구체의 명중 이벤트를 포탄 피해 처리 함수에 연결합니다.
    CollisionComponent->OnComponentHit.AddDynamic(this, &ACannonballProjectile::OnHit);
// 종료 블록: 충돌 구체와 이동 컴포넌트를 갖춘 함포 발사체의 생성자를 정의합니다.
}

// 궤적 예측에 사용할 실제 포탄의 초기 속도 조회 함수를 정의합니다.
float ACannonballProjectile::GetInitialSpeed() const
// 시작 블록: 궤적 예측에 사용할 실제 포탄의 초기 속도 조회 함수를 정의합니다.
{
    // 이동 컴포넌트의 초기 속도를 반환하고 없으면 0을 반환합니다.
    return ProjectileMovement ? ProjectileMovement->InitialSpeed : 0.f;
// 종료 블록: 궤적 예측에 사용할 실제 포탄의 초기 속도 조회 함수를 정의합니다.
}

// 궤적 예측에 사용할 실제 포탄의 중력 배율 조회 함수를 정의합니다.
float ACannonballProjectile::GetProjectileGravityScale() const
// 시작 블록: 궤적 예측에 사용할 실제 포탄의 중력 배율 조회 함수를 정의합니다.
{
    // 이동 컴포넌트의 중력 배율을 반환하고 없으면 기본 배율 1을 반환합니다.
    return ProjectileMovement ? ProjectileMovement->ProjectileGravityScale : 1.f;
// 종료 블록: 궤적 예측에 사용할 실제 포탄의 중력 배율 조회 함수를 정의합니다.
}

// 궤적 예측 시간을 제한할 포탄 수명 조회 함수를 정의합니다.
float ACannonballProjectile::GetLifeSpanSeconds() const
// 시작 블록: 궤적 예측 시간을 제한할 포탄 수명 조회 함수를 정의합니다.
{
    // 블루프린트 기본값까지 반영된 포탄 수명을 반환합니다.
    return LifeSpanSeconds;
// 종료 블록: 궤적 예측 시간을 제한할 포탄 수명 조회 함수를 정의합니다.
}

// 게임 시작 시 구성 요소와 초기 상태를 준비하는 처리 함수를 정의합니다.
void ACannonballProjectile::BeginPlay()
// 시작 블록: 게임 시작 시 구성 요소와 초기 상태를 준비하는 처리 함수를 정의합니다.
{
    // 부모 클래스의 게임 시작 시 구성 요소와 초기 상태를 준비하는 처리를 먼저 수행합니다.
    Super::BeginPlay();

    // 자동 소멸 시간 — BP에서 편집한 LifeSpanSeconds가 여기서 반영됨 (생성자에서 하면 C++ 기본값만 잡힘)
    SetLifeSpan(LifeSpanSeconds);

    // 꼬리 슬롯이 채워져 있으면 포탄 루트(충돌 구체)에 붙여 생성해 함께 날아가게 합니다.
    // 부착 생성은 포탄이 소유자가 되므로, 포탄 제거 때 EndPlay에서 월드 소유로 옮겨 남은 입자가 사라질 때까지 유지합니다.
    if (TrailEffect && GetWorld() && RootComponent)
    // 꼬리 생성을 처리합니다.
    {
        // 생성된 꼬리 컴포넌트를 보관할 변수를 선언합니다.
        UFXSystemComponent* Trail = nullptr;
        // 꼬리 크기 배율을 계산합니다.
        const FVector TrailScale(FMath::Max(TrailEffectScale, 0.01f));
        // Niagara 꼬리이면 루트에 붙여 생성합니다(입자가 끝나면 자동 제거, 풀링 없음).
        if (UNiagaraSystem* NiagaraTrail = Cast<UNiagaraSystem>(TrailEffect))
        // Niagara 생성을 처리합니다.
        {
            // 루트 원점에 상대 오프셋 0, 지정 배율로 붙입니다.
            Trail = UNiagaraFunctionLibrary::SpawnSystemAttached(NiagaraTrail, RootComponent, NAME_None, FVector::ZeroVector, FRotator::ZeroRotator, TrailScale, EAttachLocation::KeepRelativeOffset, true, ENCPoolMethod::None);
        // Niagara 생성을 마칩니다.
        }
        // Cascade 꼬리이면 루트에 붙여 생성합니다(입자가 끝나면 자동 제거).
        else if (UParticleSystem* CascadeTrail = Cast<UParticleSystem>(TrailEffect))
        // Cascade 생성을 처리합니다.
        {
            // 루트 원점에 상대 오프셋 0, 지정 배율로 붙입니다.
            Trail = UGameplayStatics::SpawnEmitterAttached(CascadeTrail, RootComponent, NAME_None, FVector::ZeroVector, FRotator::ZeroRotator, TrailScale, EAttachLocation::KeepRelativeOffset, true);
        // Cascade 생성을 마칩니다.
        }
        // 제거 시 떼어내기 위해 약하게 보관합니다.
        ActiveTrail = Trail;
    // 꼬리 생성을 마칩니다.
    }

    // 비행 소리 슬롯이 채워져 있으면 포탄에 붙여 재생해 소리가 포탄과 함께 이동하게 합니다.
    // 같은 배의 일제 사격에서 이미 비행 소리를 낸 포탄이 있으면 이 포탄은 소리를 내지 않습니다.
    bool bPlayFlightSound = FlightSound != nullptr;
    // 간격 제한이 켜져 있고 발사한 배를 알 때만 검사합니다.
    if (bPlayFlightSound && FlightSoundMinIntervalPerShip > 0.f && GetOwner() && GetWorld())
    // 배당 간격 검사를 처리합니다.
    {
        // 배별 마지막 비행 소리 시각을 모든 포탄이 함께 보관합니다(약한 참조라 사라진 배는 자동 무효).
        static TMap<TWeakObjectPtr<AActor>, double> LastFlightSoundTimeByShip;
        // 사라진 배의 기록을 정리합니다.
        for (auto It = LastFlightSoundTimeByShip.CreateIterator(); It; ++It) { if (!It.Key().IsValid()) { It.RemoveCurrent(); } }
        // 현재 월드 시각을 읽습니다.
        const double Now = GetWorld()->GetTimeSeconds();
        // 이 배의 이전 기록을 찾습니다.
        const double* Last = LastFlightSoundTimeByShip.Find(GetOwner());
        // 간격 안의 기록이 있으면(시각이 되감긴 경우는 제외) 이번 포탄은 조용히 날아갑니다.
        if (Last && Now >= *Last && Now - *Last < FlightSoundMinIntervalPerShip) { bPlayFlightSound = false; }
        // 소리를 낼 포탄이면 시각을 기록합니다.
        else { LastFlightSoundTimeByShip.Add(GetOwner(), Now); }
    // 배당 간격 검사를 마칩니다.
    }

    // 비행 소리 슬롯이 채워져 있고 이번 포탄 차례이면 재생을 예약합니다.
    if (bPlayFlightSound && GetWorld() && GetWorld()->IsGameWorld() && RootComponent)
    // 비행 소리 예약을 처리합니다.
    {
        // 발사 직후에는 포성만 들리도록 지연 시간이 있으면 타이머로 늦게 시작합니다.
        if (FlightSoundStartDelay > 0.f)
        // 지연 시작을 처리합니다.
        {
            // 포탄이 먼저 사라지면 타이머도 함께 무효가 됩니다.
            GetWorldTimerManager().SetTimer(FlightSoundTimer, this, &ACannonballProjectile::StartFlightSound, FlightSoundStartDelay, false);
        // 지연 시작을 마칩니다.
        }
        // 지연이 없으면 바로 시작합니다.
        else
        // 즉시 시작을 처리합니다.
        {
            // 비행 소리를 시작합니다.
            StartFlightSound();
        // 즉시 시작을 마칩니다.
        }
    // 비행 소리 예약을 마칩니다.
    }

    // 발사한 배와는 충돌 자체를 무시 — 스폰 지점이 선체에 가까워도 자기 배에 걸려 즉시 사라지지 않게
    if (AActor* FiringActor = GetOwner())
    // 시작 블록: 게임 시작 시 구성 요소와 초기 상태를 준비하는 처리
    {
        // 포탄의 충돌 판정을 전담하는 구체의 이동 검사에서 발사한 함선을 제외합니다.
        CollisionComponent->IgnoreActorWhenMoving(FiringActor, true);
    // 종료 블록: 게임 시작 시 구성 요소와 초기 상태를 준비하는 처리
    }

    // 다른 배가 쏜 포탄과도 서로 막히지 않도록, 이미 날고 있는 모든 포탄과 이동 충돌을 서로 무시합니다.
    // (충돌 채널은 그대로 두므로 배·수면·지형과의 충돌과 피해, 조준 추적은 영향을 받지 않습니다.)
    if (UWorld* World = GetWorld())
    // 포탄끼리 충돌 제외를 처리합니다.
    {
        // 월드에 있는 포탄을 순회합니다.
        for (TActorIterator<ACannonballProjectile> It(World); It; ++It)
        // 다른 포탄별 처리를 시작합니다.
        {
            // 자기 자신이거나 제거 중인 포탄은 건너뜁니다.
            ACannonballProjectile* Other = *It;
            // 유효한 다른 포탄만 처리합니다.
            if (Other == this || !IsValid(Other)) continue;
            // 새 포탄이 기존 포탄을 통과하게 합니다.
            if (CollisionComponent) { CollisionComponent->IgnoreActorWhenMoving(Other, true); }
            // 기존 포탄도 새 포탄을 통과하게 합니다.
            if (Other->CollisionComponent) { Other->CollisionComponent->IgnoreActorWhenMoving(this, true); }
        // 다른 포탄별 처리를 마칩니다.
        }
    // 포탄끼리 충돌 제외를 마칩니다.
    }

    // 수면 감지를 끈 포탄이거나 월드가 없으면 물보라 감지를 준비하지 않습니다.
    if (!bDetectWaterImpact || !GetWorld())
    // 수면 감지 생략을 처리합니다.
    {
        // 기존처럼 충돌·수명으로만 제거됩니다.
        return;
    // 수면 감지 생략을 마칩니다.
    }

    // 현재 위치에서 수면을 질의할 수 있는 물 컴포넌트를 찾습니다.
    for (TActorIterator<AWaterBody> It(GetWorld()); It; ++It)
    // 시작 블록: 월드의 물 액터를 순회합니다.
    {
        // 순회 중인 물 액터의 물 컴포넌트를 가져옵니다.
        UWaterBodyComponent* Water = It->GetWaterBodyComponent();
        // 수면 위치·법선·유속·수심 조회 결과를 받을 변수를 준비합니다.
        FVector Surface, Normal, Velocity; float Depth = 0.f;
        // 발사 위치의 수면 정보를 조회할 수 있는 첫 물 컴포넌트를 기억합니다.
        // 파도를 포함한 수면 조회 보조 함수로 바꿉니다(기존 GetWaterSurfaceInfoAtLocation은 파도 없는 평균 수면만 돌려줍니다).
        if (Water && WaterSurfaceQuery::GetSurfaceInfoWithWaves(Water, GetActorLocation(), Surface, Normal, Velocity, Depth))
        // 수면 질의 성공을 처리합니다.
        {
            // 이후 주기 검사에 사용할 물 컴포넌트를 약하게 보관합니다.
            CachedWater = Water;
            // 첫 성공 컴포넌트에서 탐색을 끝냅니다.
            break;
        // 수면 질의 성공 처리를 마칩니다.
        }
    // 종료 블록: 월드의 물 액터를 순회합니다.
    }

    // 질의 가능한 물이 있을 때만 수면 낙하 감지 타이머를 시작합니다.
    if (CachedWater.IsValid())
    // 타이머 시작을 처리합니다.
    {
        // 지정한 주기로 수면 아래 진입을 검사합니다.
        GetWorldTimerManager().SetTimer(WaterCheckTimer, this, &ACannonballProjectile::CheckWaterImpact, FMath::Max(WaterCheckInterval, 0.01f), true);
    // 타이머 시작을 마칩니다.
    }
// 종료 블록: 게임 시작 시 구성 요소와 초기 상태를 준비하는 처리 함수를 정의합니다.
}

// 현재 위치가 수면 아래로 내려갔는지 주기적으로 검사하는 처리 함수를 정의합니다.
void ACannonballProjectile::CheckWaterImpact()
// 시작 블록: 수면 낙하 검사 함수를 정의합니다.
{
    // 이미 충돌 처리된 포탄이나 물 참조가 사라진 경우 검사를 멈춥니다.
    UWaterBodyComponent* Water = CachedWater.Get();
    // 검사를 계속할 수 없는 상태를 처리합니다.
    if (bHasImpacted || !Water)
    // 검사 중단을 처리합니다.
    {
        // 반복 타이머를 해제합니다.
        GetWorldTimerManager().ClearTimer(WaterCheckTimer);
        // 검사를 끝냅니다.
        return;
    // 검사 중단을 마칩니다.
    }

    // 포탄 중심의 현재 위치를 보관합니다.
    const FVector Location = GetActorLocation();
    // 수면 위치·법선·유속·수심 조회 결과를 받을 변수를 준비합니다.
    FVector Surface, Normal, Velocity; float Depth = 0.f;
    // 물 영역 밖이면 이번 검사는 넘어갑니다.
    // 파도를 포함한 수면 조회 보조 함수로 바꿉니다(기존 GetWaterSurfaceInfoAtLocation은 파도 없는 평균 수면만 돌려줍니다).
    if (!WaterSurfaceQuery::GetSurfaceInfoWithWaves(Water, Location, Surface, Normal, Velocity, Depth))
    // 수면 질의 실패를 처리합니다.
    {
        // 다음 주기에 다시 검사합니다.
        return;
    // 수면 질의 실패 처리를 마칩니다.
    }

    // 포탄 중심이 파도 포함 수면 높이 이하로 내려갔으면 물보라 연출 후 제거합니다.
    if (Location.Z <= Surface.Z)
    // 수면 낙하를 처리합니다.
    {
        // 물보라는 포탄의 수평 위치와 수면 높이에서 재생합니다.
        HandleImpact(ECannonballImpactType::Water, FVector(Location.X, Location.Y, Surface.Z), Normal, nullptr);
    // 수면 낙하 처리를 마칩니다.
    }
// 종료 블록: 수면 낙하 검사 함수를 정의합니다.
}

// 한 번만 연출을 실행하고 함선이면 피해를 준 뒤 포탄을 제거하는 공통 처리 함수를 정의합니다.
void ACannonballProjectile::HandleImpact(ECannonballImpactType ImpactType, const FVector& ImpactLocation, const FVector& ImpactNormal, AActor* HitActor)
// 시작 블록: 공통 충돌 처리 함수를 정의합니다.
{
    // 수면 검사와 충돌 콜백이 겹쳐도 한 번만 처리합니다.
    if (bHasImpacted)
    // 중복 처리를 막습니다.
    {
        // 첫 처리 결과를 유지합니다.
        return;
    // 중복 처리 차단을 마칩니다.
    }
    // 이후 콜백보다 먼저 처리 상태를 잠급니다.
    bHasImpacted = true;
    // 남은 수면 감지 타이머를 해제합니다.
    GetWorldTimerManager().ClearTimer(WaterCheckTimer);

    // 피해로 대상이 파괴되기 전에 명중 연출을 먼저 재생합니다(슬롯 재생 + BP 추가 연출).
    OnCannonballImpact(ImpactType, ImpactLocation, ImpactNormal, HitActor);

    // 함선 명중이면 기존과 같은 피해를 전달합니다.
    if (ImpactType == ECannonballImpactType::Ship && IsValid(HitActor) && HitActor->GetClass()->ImplementsInterface(UDamageable::StaticClass()))
    // 시작 블록: 함선 피해 전달을 처리합니다.
    {
        // 충돌 상대의 블루프린트 또는 C++ 피해 구현에 포탄 피해량을 전달합니다.
        IDamageable::Execute_ApplyDamage(HitActor, Damage);
    // 종료 블록: 함선 피해 전달을 처리합니다.
    }

    // 연출을 마친 포탄 액터를 제거합니다.
    Destroy();
// 종료 블록: 공통 충돌 처리 함수를 정의합니다.
}

// 포탄에 붙은 비행 소리를 만들고 서서히 키우며 시작합니다.
void ACannonballProjectile::StartFlightSound()
// 비행 소리 시작을 처리합니다.
{
    // 이미 명중했거나 필요한 구성이 없으면 시작하지 않습니다.
    if (bHasImpacted || !FlightSound || !RootComponent || ActiveFlightAudio.IsValid())
    // 시작 불가를 처리합니다.
    {
        // 건너뜁니다.
        return;
    // 시작 불가 처리를 마칩니다.
    }

    // 포탄이 소유하는 오디오 컴포넌트를 만듭니다(포탄 제거 시 함께 정리).
    UAudioComponent* Audio = NewObject<UAudioComponent>(this);
    // 재생할 소리를 지정합니다.
    Audio->SetSound(FlightSound);
    // 감쇠 슬롯이 채워져 있으면 사운드 자체 설정 대신 사용합니다.
    if (FlightSoundAttenuation)
    // 감쇠 덮어쓰기를 처리합니다.
    {
        // 감쇠 설정을 지정합니다.
        Audio->AttenuationSettings = FlightSoundAttenuation;
    // 감쇠 덮어쓰기를 마칩니다.
    }
    // 포탄마다 피치를 조금씩 달리합니다.
    Audio->SetPitchMultiplier(1.f + FMath::FRandRange(-FlightSoundPitchJitter, FlightSoundPitchJitter));
    // 재생이 끝나면 스스로 제거되게 합니다.
    Audio->bAutoDestroy = true;
    // 자동 재생은 끄고 아래 FadeIn으로 시작합니다.
    Audio->bAutoActivate = false;
    // 포탄 루트에 붙여 함께 이동하게 합니다.
    Audio->SetupAttachment(RootComponent);
    // 월드에 등록합니다.
    Audio->RegisterComponent();
    // 반복 음원이면 시작 위치를 무작위로 엇갈리게 합니다(0이면 처음부터).
    const float StartTime = FlightSoundRandomStartMax > 0.f ? FMath::FRandRange(0.f, FlightSoundRandomStartMax) : 0.f;
    // 페이드 인 시간이 있으면 서서히 키우고, 없으면 바로 목표 크기로 재생합니다.
    if (FlightSoundFadeInTime > 0.f) { Audio->FadeIn(FlightSoundFadeInTime, FlightSoundVolume, StartTime); }
    // 페이드 없이 재생합니다.
    else { Audio->SetVolumeMultiplier(FlightSoundVolume); Audio->Play(StartTime); }
    // 정지용으로 약하게 보관합니다.
    ActiveFlightAudio = Audio;
// 비행 소리 시작을 마칩니다.
}

// 포탄이 명중·수명 만료로 사라질 때 꼬리를 떼어 자연스럽게 사라지게 합니다.
void ACannonballProjectile::EndPlay(const EEndPlayReason::Type EndPlayReason)
// 종료 처리를 시작합니다.
{
    // 아직 시작 전인 비행 소리 예약을 취소합니다.
    GetWorldTimerManager().ClearTimer(FlightSoundTimer);

    // 비행 소리는 명중음·물보라 소리가 이어 받으므로 즉시 멈춥니다.
    if (UAudioComponent* FlightAudio = ActiveFlightAudio.Get())
    // 비행 소리 정지를 처리합니다.
    {
        // 재생을 멈춥니다(자동 제거 설정이라 컴포넌트는 스스로 정리됩니다).
        FlightAudio->Stop();
        // 참조를 비웁니다.
        ActiveFlightAudio.Reset();
    // 비행 소리 정지를 마칩니다.
    }

    // 아직 남아 있는 꼬리만 처리합니다.
    if (UFXSystemComponent* Trail = ActiveTrail.Get())
    // 꼬리 정리를 처리합니다.
    {
        // 포탄과의 연결을 끊고 현재 월드 위치에 남깁니다.
        Trail->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
        // 일반 제거라면 소유자를 월드 설정 액터로 옮겨 포탄과 함께 지워지지 않게 합니다(엔진이 소유 목록을 함께 갱신).
        if (EndPlayReason == EEndPlayReason::Destroyed && GetWorld() && GetWorld()->GetWorldSettings())
        // 소유권 이전을 처리합니다.
        {
            // 새 이름을 자동으로 정하고 실행 취소 기록 없이 바깥 객체를 바꿉니다.
            Trail->Rename(nullptr, GetWorld()->GetWorldSettings(), REN_DontCreateRedirectors | REN_NonTransactional);
        // 소유권 이전을 마칩니다.
        }
        // 새 입자 생성만 멈추면 남은 입자가 사라진 뒤 자동 제거됩니다.
        Trail->Deactivate();
        // 월드가 계속 진행되는 일반 제거라면 최대 유지 시간 뒤 강제 정리를 예약합니다.
        UWorld* World = GetWorld();
        // 맵 전환·PIE 종료처럼 월드가 끝나는 경우가 아니면 예약합니다.
        if (World && EndPlayReason == EEndPlayReason::Destroyed && TrailFadeOutMaxTime > 0.f)
        // 강제 정리 예약을 처리합니다.
        {
            // 꼬리가 먼저 사라져도 안전하도록 약하게 잡습니다.
            TWeakObjectPtr<UFXSystemComponent> WeakTrail(Trail);
            // 반복하지 않으므로 핸들은 보관하지 않습니다.
            FTimerHandle CleanupHandle;
            // 최대 유지 시간이 지나도 남아 있으면 제거합니다.
            World->GetTimerManager().SetTimer(CleanupHandle, FTimerDelegate::CreateLambda([WeakTrail]()
            // 강제 정리 람다를 시작합니다.
            {
                // 아직 남아 있는 꼬리만 제거합니다.
                if (UFXSystemComponent* T = WeakTrail.Get()) { T->DestroyComponent(); }
            // 강제 정리 람다를 마칩니다.
            }), TrailFadeOutMaxTime, false);
        // 강제 정리 예약을 마칩니다.
        }
        // 월드가 끝나는 경우에는 바로 제거합니다.
        else if (EndPlayReason != EEndPlayReason::Destroyed)
        // 즉시 제거를 처리합니다.
        {
            // 꼬리 컴포넌트를 바로 제거합니다.
            Trail->DestroyComponent();
        // 즉시 제거를 마칩니다.
        }
        // 참조를 비웁니다.
        ActiveTrail.Reset();
    // 꼬리 정리를 마칩니다.
    }
    // 부모 클래스의 EndPlay 수명 주기 처리를 수행합니다.
    Super::EndPlay(EndPlayReason);
// 종료 처리를 마칩니다.
}

// 충돌 종류에 맞는 슬롯의 이펙트와 소리를 재생하는 기본 구현을 정의합니다.
void ACannonballProjectile::OnCannonballImpact_Implementation(ECannonballImpactType ImpactType, FVector ImpactLocation, FVector ImpactNormal, AActor* HitActor)
// 시작 블록: 충돌 연출 기본 구현을 정의합니다.
{
    // 충돌 종류별로 사용할 이펙트를 보관할 변수를 선언합니다.
    UFXSystemAsset* Effect = nullptr;
    // 충돌 종류별로 사용할 소리를 보관할 변수를 선언합니다.
    USoundBase* Sound = nullptr;
    // 충돌 종류별 이펙트 크기 배율을 보관할 변수를 선언합니다.
    float Scale = 1.f;
    // 충돌 종류별 이펙트 수명 상한을 보관할 변수를 선언합니다.
    float Lifetime = 0.f;
    // 충돌 종류에 맞는 슬롯을 고릅니다.
    switch (ImpactType)
    // 시작 블록: 슬롯 선택을 처리합니다.
    {
    // 함선 명중 슬롯을 선택합니다.
    case ECannonballImpactType::Ship:  Effect = ShipHitEffect;     Sound = ShipHitSound;     Scale = ShipHitEffectScale;     Lifetime = ShipHitEffectLifetime;     break;
    // 수면 물보라 슬롯을 선택합니다.
    case ECannonballImpactType::Water: Effect = WaterSplashEffect; Sound = WaterSplashSound; Scale = WaterSplashEffectScale; Lifetime = WaterSplashEffectLifetime; break;
    // 그 밖의 충돌 슬롯을 선택합니다.
    default:                           Effect = OtherImpactEffect; Sound = OtherImpactSound; Scale = OtherImpactEffectScale; Lifetime = OtherImpactEffectLifetime; break;
    // 종료 블록: 슬롯 선택을 처리합니다.
    }
    // 이펙트는 충돌 면의 법선 방향을 위쪽으로 삼아 회전합니다.
    const FRotator Rotation = ImpactNormal.IsNearlyZero() ? FRotator::ZeroRotator : FRotationMatrix::MakeFromZ(ImpactNormal).Rotator();
    // 공통 재생 함수로 이펙트와 소리를 재생합니다. 비어 있는 슬롯은 건너뜁니다.
    AShipBase::PlayCombatFXAtLocation(this, Effect, Scale, Sound, ImpactSoundAttenuation, ImpactLocation, Rotation, Lifetime);
    // 함선 명중이고 폭발음 슬롯이 채워져 있으면 명중음과 겹쳐 재생합니다(이펙트 없이 소리만).
    if (ImpactType == ECannonballImpactType::Ship && ShipHitExplosionSound)
    // 폭발음 재생을 처리합니다.
    {
        // 공통 재생 함수에 이펙트는 비워 소리만 재생합니다.
        AShipBase::PlayCombatFXAtLocation(this, nullptr, 1.f, ShipHitExplosionSound, ImpactSoundAttenuation, ImpactLocation, Rotation, 0.f);
    // 폭발음 재생을 마칩니다.
    }
    // 함선 명중이고 보조 이펙트 슬롯이 채워져 있으면 같은 위치·회전으로 함께 재생합니다.
    if (ImpactType == ECannonballImpactType::Ship && ShipHitSecondaryEffect)
    // 보조 이펙트 재생을 처리합니다.
    {
        // 소리는 위에서 한 번 냈으므로 이펙트만 재생합니다(수명 상한 로직 재사용).
        AShipBase::PlayCombatFXAtLocation(this, ShipHitSecondaryEffect, ShipHitSecondaryEffectScale, nullptr, nullptr, ImpactLocation, Rotation, ShipHitSecondaryEffectLifetime);
    // 보조 이펙트 재생을 마칩니다.
    }
// 종료 블록: 충돌 연출 기본 구현을 정의합니다.
}

// 포탄 충돌 상대에게 피해를 주고 포탄을 제거하는 처리 함수를 정의합니다.
void ACannonballProjectile::OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
// 시작 블록: 포탄 충돌 상대에게 피해를 주고 포탄을 제거하는 처리 함수를 정의합니다.
{
    // 유효한 상대가 없거나 자신·발사한 배·다른 포탄이면 이 콜백의 피해 처리와 포탄 제거를 생략합니다.
    if (!OtherActor || OtherActor == this || OtherActor == GetOwner() || OtherActor->IsA<ACannonballProjectile>())
    // 시작 블록: 포탄 충돌 상대에게 피해를 주고 포탄을 제거하는 처리
    {
        // 포탄 충돌 상대에게 피해를 주고 포탄을 제거하는 처리를 이 지점에서 종료합니다.
        return;
    // 종료 블록: 포탄 충돌 상대에게 피해를 주고 포탄을 제거하는 처리
    }

    // 피해 인터페이스 구현 대상은 함선, 물 액터는 수면, 나머지는 기타 충돌로 분류합니다.
    const ECannonballImpactType ImpactType =
        // 피해를 받을 수 있는 대상인지 확인합니다.
        OtherActor->GetClass()->ImplementsInterface(UDamageable::StaticClass()) ? ECannonballImpactType::Ship
        // 바다 충돌이 포탄을 막도록 설정된 경우 수면으로 분류합니다.
        : (OtherActor->IsA<AWaterBody>() ? ECannonballImpactType::Water : ECannonballImpactType::Other);

    // 연출 → (함선이면) 피해 → 포탄 제거를 한 번만 수행합니다.
    HandleImpact(ImpactType, Hit.ImpactPoint, Hit.ImpactNormal, OtherActor);
// 종료 블록: 포탄 충돌 상대에게 피해를 주고 포탄을 제거하는 처리 함수를 정의합니다.
}



