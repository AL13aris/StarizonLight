// 프로젝트 설정의 설명 페이지에 저작권 정보를 작성합니다.


// Ship/ShipBase.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Ship/ShipBase.h"
// Engine/WindDirectionalSource.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Engine/WindDirectionalSource.h"
// Components/WindDirectionalSourceComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Components/WindDirectionalSourceComponent.h"
// Kismet/GameplayStatics.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Kismet/GameplayStatics.h"
// Ship/CannonballProjectile.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Ship/CannonballProjectile.h"
// 선체 메시 경계로 FFT 폰툰 크기를 계산하기 위해 스태틱 메시 형식을 포함합니다.
#include "Engine/StaticMesh.h"
// 파도를 포함한 수면 조회와 StarizonOcean 브리지 연결 보조 함수를 사용할 수 있게 포함합니다.
#include "Ship/WaterSurfaceQuery.h"
// 6.2에서 만든 실제 경로에 맞게
#include "Ship/CombatComponent.h"
// Engine/World.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Engine/World.h"
// EngineUtils.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "EngineUtils.h"
// CollisionQueryParams.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "CollisionQueryParams.h"
// Components/StaticMeshComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Components/StaticMeshComponent.h"
// Components/SkeletalMeshComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Components/SkeletalMeshComponent.h"
// Cascade 이펙트 슬롯을 재생하기 위한 파티클 시스템 형식을 포함합니다.
#include "Particles/ParticleSystem.h"
// Niagara 이펙트 슬롯을 재생하기 위한 시스템 형식을 포함합니다.
#include "NiagaraSystem.h"
// Niagara 이펙트를 위치에 생성하는 함수 라이브러리를 포함합니다.
#include "NiagaraFunctionLibrary.h"
// Niagara 이펙트 컴포넌트를 공통 FX 컴포넌트로 다루기 위한 형식을 포함합니다.
#include "NiagaraComponent.h"
// Cascade 이펙트 컴포넌트와 공통 FX 컴포넌트 형식을 포함합니다.
#include "Particles/ParticleSystemComponent.h"
// 이펙트 수명 상한 예약에 쓰는 타이머 관리자를 포함합니다.
#include "TimerManager.h"
// 월드 문맥에서 월드를 찾기 위한 엔진 전역 객체를 포함합니다.
#include "Engine/Engine.h"
// 소리 슬롯 형식을 포함합니다.
#include "Sound/SoundBase.h"
// 소리 감쇠 설정 형식을 포함합니다.
#include "Sound/SoundAttenuation.h"

// AnchorCurve는 에디터에서 만들어야 하는 에셋이에요. 아직 없으면
// 콘텐츠 브라우저에서 우클릭 → Miscellaneous → Curve → CurveFloat 선택해서 만들고,
// 키를 (0, 0)과 (1, 1) 정도로 찍어두면 선형으로 동작

// 이 파일 안에서만 쓰는 FFT 부력 상수를 모읍니다.
namespace
// 시작 블록: 이 파일 안에서만 쓰는 FFT 부력 상수를 정의합니다.
{
    // 시작 시 FFT 부력 켜기에 실패하면(바다 표면이나 물리 초기화가 늦은 경우) 다음 틱에 다시 시도할 횟수입니다.
    constexpr int32 MaxFFTBuoyancySetupRetries = 3;
// 종료 블록: 이 파일 안에서만 쓰는 FFT 부력 상수 정의를 마칩니다.
}

// 생성 시 사용할 구성 요소와 기본 값을 초기화합니다.
AShipBase::AShipBase()
// 시작 블록: 부력·돛 추진·함포·닻을 공유하는 함선 기반 폰의 생성자를 정의합니다.
{
    // 함선의 돛·조향·닻 상태를 매 프레임 갱신하도록 틱을 켭니다.
    PrimaryActorTick.bCanEverTick = true;

    // 부력과 추진력·토크를 받는 루트 선체 메시를 기본 하위 컴포넌트로 생성합니다.
    HullMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HullMesh"));
    // 물리 선체 메시를 액터의 루트로 지정합니다.
    RootComponent = HullMesh;

    // 돛 방향을 판정하는 스켈레탈 메시를 기본 하위 컴포넌트로 생성합니다.
    SailMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SailMesh"));
    // 돛 방향을 판정하는 스켈레탈 메시를 루트 선체에 부착해 부모 움직임을 따르게 합니다.
    SailMesh->SetupAttachment(RootComponent);

    // FFT 파도로 부력을 계산하는 컴포넌트를 기본 하위 컴포넌트로 생성합니다(Water 부력과 함께 두지 않습니다).
    FFTBuoyancy = CreateDefaultSubobject<UStarizonBuoyancyComponent>(TEXT("FFTBuoyancy"));
    // 내구도와 명중률을 관리하는 전투 컴포넌트를 기본 하위 컴포넌트로 생성합니다.
    Combat = CreateDefaultSubobject<UCombatComponent>(TEXT("Combat"));

    // 좌현 함포 발사 기준점을 기본 하위 컴포넌트로 생성합니다.
    LeftCannonPoint = CreateDefaultSubobject<USceneComponent>(TEXT("LeftCannonPoint"));
    // 좌현 함포 발사 기준점을 루트 선체에 부착해 부모 움직임을 따르게 합니다.
    LeftCannonPoint->SetupAttachment(RootComponent);

    // 우현 함포 발사 기준점을 기본 하위 컴포넌트로 생성합니다.
    RightCannonPoint = CreateDefaultSubobject<USceneComponent>(TEXT("RightCannonPoint"));
    // 우현 함포 발사 기준점을 루트 선체에 부착해 부모 움직임을 따르게 합니다.
    RightCannonPoint->SetupAttachment(RootComponent);

    // 닻 사슬 연출을 이동시킬 기준점을 기본 하위 컴포넌트로 생성합니다.
    AnchorChainRoot = CreateDefaultSubobject<USceneComponent>(TEXT("AnchorChainRoot"));
    // 닻 사슬 연출을 이동시킬 기준점을 루트 선체에 부착해 부모 움직임을 따르게 합니다.
    AnchorChainRoot->SetupAttachment(RootComponent);

    // 기본 브로드사이드 5문 (뱃머리~배꼬리). BP에서 배 크기에 맞게 조정.
    CannonMuzzleOffsets = {
        // 기준점보다 뱃머리 쪽으로 400cm 떨어진 포문을 추가합니다.
        FVector(400.f, 0.f, 0.f),
        // 기준점보다 뱃머리 쪽으로 200cm 떨어진 포문을 추가합니다.
        FVector(200.f, 0.f, 0.f),
        // 현측 기준점 자체를 중앙 포문으로 추가합니다.
        FVector(0.f,   0.f, 0.f),
        // 기준점보다 선미 쪽으로 200cm 떨어진 포문을 추가합니다.
        FVector(-200.f, 0.f, 0.f),
        // 기준점보다 선미 쪽으로 400cm 떨어진 포문을 추가합니다.
        FVector(-400.f, 0.f, 0.f)
    // 종료 블록: 부력·돛 추진·함포·닻을 공유하는 함선 기반 폰
    };
// 종료 블록: 부력·돛 추진·함포·닻을 공유하는 함선 기반 폰의 생성자를 정의합니다.
}

// 컴포넌트 초기화 직후 필수 파괴 처리를 연결합니다.
void AShipBase::PostInitializeComponents()
// 시작 이벤트나 피해 콜백보다 먼저 사망 구독을 준비합니다.
{
    // 기본 전투 컴포넌트가 유효할 때만 사망을 구독합니다.
    if (IsValid(Combat))
    // 사망 정지를 연결합니다.
    {
        // 체력 소진을 블루프린트 연출보다 먼저 받습니다.
        Combat->OnDeath.AddUObject(this, &AShipBase::HandleCombatDeath);
    // 사망 구독을 마칩니다.
    }
    // 부모의 자동 AI 빙의 콜백보다 먼저 사망 구독을 마친 뒤 초기화를 완료합니다.
    Super::PostInitializeComponents();
// 함수 처리를 마칩니다.
}

// 게임 시작 또는 생성 시 초기화하는 함수입니다.
void AShipBase::BeginPlay()
// 시작 블록: 게임 시작 시 구성 요소와 초기 상태를 준비하는 처리 함수를 정의합니다.
{

    // 부모 클래스의 게임 시작 시 구성 요소와 초기 상태를 준비하는 처리를 먼저 수행합니다.
    Super::BeginPlay();

    // 현재 월드에서 찾은 풍향 액터 목록을 보관할 변수를 선언합니다.
    TArray<AActor*> FoundWindActors;
    // 월드의 풍향 액터를 모아 돛 추진에 사용할 바람을 찾습니다.
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), AWindDirectionalSource::StaticClass(), FoundWindActors);
    // 월드에서 풍향 액터를 하나 이상 찾았는지 확인합니다.
    if (FoundWindActors.Num() > 0)
    // 시작 블록: 월드에서 풍향 액터를 하나 이상 찾았는지 확인합니다.
    {
        // 처음 찾은 풍향 액터를 이후 추진 계산에서 재사용하도록 보관합니다.
        CachedWindDirectionActor = Cast<AWindDirectionalSource>(FoundWindActors[0]);
    // 종료 블록: 월드에서 풍향 액터를 하나 이상 찾았는지 확인합니다.
    }

    // FTimeline은 코드로 직접 바인딩해야 동작함
    // (블루프린트 Timeline 노드가 대신 해주던 부분)
    if (AnchorCurve)
    // 시작 블록: GetAllActorsOfClass
    {
        // 닻 진행률 갱신 함수를 연결할 타임라인 델리게이트를 보관할 변수를 선언합니다.
        FOnTimelineFloat UpdateFunction;
        // 타임라인의 실수 출력이 닻 사슬 이동 함수를 호출하도록 연결합니다.
        UpdateFunction.BindUFunction(this, FName("UpdateAnchorProgress"));
        // 닻 진행 곡선과 갱신 델리게이트를 타임라인에 추가합니다.
        AnchorTimeline.AddInterpFloat(AnchorCurve, UpdateFunction);
    // 종료 블록: GetAllActorsOfClass
    }

    // 실패 시 다음 틱에 다시 시도할 횟수를 준비합니다.
    FFTSetupRetriesLeft = MaxFFTBuoyancySetupRetries;
    // 월드의 FFT 바다 표면에 이 배의 FFT 부력을 연결해 켭니다. 실패하면 Tick에서 몇 번 다시 시도합니다.
    if (SetupFFTBuoyancy())
    // 시작 블록: 첫 시도에 성공한 경우를 처리합니다.
    {
        // 다시 시도할 필요가 없습니다.
        FFTSetupRetriesLeft = 0;
    // 종료 블록: 첫 시도에 성공한 경우를 처리합니다.
    }

// 종료 블록: 게임 시작 시 구성 요소와 초기 상태를 준비하는 처리 함수를 정의합니다.
}

// 매 프레임 호출되는 갱신 함수입니다.
void AShipBase::Tick(float DeltaTime)
// 시작 블록: 프레임마다 함선 상태를 갱신하는 처리 함수를 정의합니다.
{
    // 부모 클래스의 프레임마다 함선 상태를 갱신하는 처리를 먼저 수행합니다.
    Super::Tick(DeltaTime);

    // 파괴된 함선에 추진력이나 자세 복원 토크를 적용하지 않습니다.
    if (IsShipDestroyed() || !IsValid(HullMesh))
    // 동작할 수 없는 함선의 갱신을 중단합니다.
    {
        // 물리 조종과 닻 타임라인 갱신을 생략합니다.
        return;
    // 갱신 차단을 마칩니다.
    }

    // 시작 때 FFT 부력 켜기에 실패했다면 남은 횟수만큼 다시 시도합니다.
    if (FFTSetupRetriesLeft > 0)
    // 시작 블록: FFT 부력 켜기를 다시 시도합니다.
    {
        // 남은 시도 횟수를 하나 줄입니다.
        --FFTSetupRetriesLeft;
        // 성공하면 더 시도하지 않습니다.
        if (SetupFFTBuoyancy())
        // 시작 블록: 다시 시도에 성공한 경우를 처리합니다.
        {
            // 남은 시도를 지웁니다.
            FFTSetupRetriesLeft = 0;
        // 종료 블록: 다시 시도에 성공한 경우를 처리합니다.
        }
    // 종료 블록: FFT 부력 켜기를 다시 시도합니다.
    }

    // 입력값(Target)을 실제 반영값(Current)으로 서서히 근접시킴
    // — 급조작 방지, InputInterpSpeed가 클수록 반응이 빠름
    CurrentSailPower = FMath::FInterpTo(CurrentSailPower, TargetSailPower, DeltaTime, InputInterpSpeed);
    // 현재 조향을 목표 조향으로 부드럽게 보간해 급격한 방향 전환을 줄입니다.
    CurrentTurnInput = FMath::FInterpTo(CurrentTurnInput, TargetTurnInput, DeltaTime, InputInterpSpeed);

    // FTimeline은 자동 재생되지 않으므로
    // 매 프레임 직접 갱신해줘야 닻 연출이 진행됨
    AnchorTimeline.TickTimeline(DeltaTime);

    // 돛이 펴져 있어야만 조향/추진 가능
    // (돛 접힌 상태에선 배가 반응 안 해야 자연스러움)
    if (CurrentSailPower > 0.f)
    // 시작 블록: 프레임마다 함선 상태를 갱신하는 처리
    {
        // Z축(Yaw) 방향 토크 적용 — CurrentTurnInput(-1~1)에 계수를 곱해 회전 각가속도로 변환
        // bAccelChange=true이므로 질량 무시, 값이 곧 도/초² 단위
        HullMesh->AddTorqueInDegrees(FVector(0.f, 0.f, CurrentTurnInput * TurnTorqueStrength), NAME_None, true);

        // 닻이 내려가 있으면(bIsAnchorUntied == false)
        // 전진은 막되, 조향(제자리 회전)은 허용
        if (bIsAnchorUntied)
        // 시작 블록: 프레임마다 함선 상태를 갱신하는 처리
        {
            // 바람 정렬도(순풍일수록 1에 가까움) × 바람 액터의 실제 Strength로 계산된 추진력
            const float WindMultiplier = ApplyWindModifier();
            // 배가 파도에 피칭/롤링해도 추진력은 항상 수평(Yaw만 반영)으로 적용
            const FRotator YawOnlyRotation(0.f, GetActorRotation().Yaw, 0.f);
            // 선체 기울기에 영향받지 않는 수평 전진 방향을 계산해 보관합니다.
            const FVector FlatForward = FRotationMatrix(YawOnlyRotation).GetUnitAxis(EAxis::X);
            // 최고 속도 상한의 90퍼센트부터 추진을 선형으로 줄여 상한에서 0이 되게 합니다(0이면 상한 없음).
            const float SpeedLimitScale = MaxSpeed > 0.f
                ? FMath::Clamp((MaxSpeed - GetForwardSpeed()) / (MaxSpeed * 0.1f), 0.f, 1.f)
                : 1.f;
            // 전진 방향(뱃머리) × 돛 전개율 × 최대 추진력 × 바람 보정 × 속도 상한 보정 = 최종 추진력
            const FVector Force = FlatForward * CurrentSailPower * ForceMax * WindMultiplier * SpeedLimitScale;

            // 선체 로컬 Z 오프셋을 현재 선체 회전으로 월드 방향에 변환합니다.
            const FVector LocalOffset = GetActorRotation().RotateVector(FVector(0.f, 0.f, ForceApplyOffsetZ));
            // 오프셋 0이면 실제 물리 무게중심에 추진력을 적용하여 추진력 자체의 회전력을 없앤다.
            const FVector ForceLocation = HullMesh->GetCenterOfMass() + LocalOffset;
            // 계산한 추진력을 무게중심과 높이 오프셋을 반영한 위치에 가합니다.
            HullMesh->AddForceAtLocation(Force, ForceLocation);
        // 종료 블록: 프레임마다 함선 상태를 갱신하는 처리
        }
    // 종료 블록: 프레임마다 함선 상태를 갱신하는 처리
    }

    // 선체 위쪽을 월드 위쪽에 맞춥니다. 오일러 롤·피치를 곧바로
    // 월드 토크축으로 쓰면 선수 방향에 따라 복원축이 달라지므로 회전축을 별도로 구합니다.
    const FQuat UprightRotation = FQuat::FindBetweenNormals(HullMesh->GetUpVector(), FVector::UpVector);
    // 선체 기울기를 되돌릴 월드 회전축을 보관할 변수를 선언합니다.
    FVector RightingAxis;
    // 수평 복원에 필요한 회전각의 라디안 값을 계산해 보관합니다.
    double TiltRadians = 0.0;
    // 수평 복원 회전을 월드 축과 라디안 각도로 분해합니다.
    UprightRotation.ToAxisAndAngle(RightingAxis, TiltRadians);
    // 선체 기울기에 비례한 복원 토크를 계산해 보관합니다.
    const FVector RestoringTorque = RightingAxis * FMath::RadiansToDegrees(TiltRadians) * SelfRightingStrength;
    // FFT 부력이 켜져 있으면 자세 복원은 FFT 부력(수면 기울기 반영)에 맡기고 이 복원 토크는 주지 않습니다.
    const bool bFFTBuoyancyRights = IsValid(FFTBuoyancy) && FFTBuoyancy->IsBuoyancyEnabled();
    // FFT 부력이 꺼져 있을 때만 이전 복원 토크를 줍니다.
    if (!bFFTBuoyancyRights)
    // 시작 블록: FFT 부력이 꺼져 있을 때의 복원 토크를 처리합니다.
    {
        // 질량에 무관한 각가속도로 선체를 월드 수평 방향으로 복원합니다.
        HullMesh->AddTorqueInDegrees(RestoringTorque, NAME_None, true);
    // 종료 블록: FFT 부력이 꺼져 있을 때의 복원 토크를 마칩니다.
    }
    // 그래도 순간적으로 각도를 넘어서는 경우를 대비한 최종 안전장치 (하드 클램프)
    FRotator CurrentRotation = GetActorRotation();
    // 허용 기울기를 넘어 강제 회전 보정이 필요한지 여부를 계산해 보관합니다.
    bool bNeedsClamp = false;

    // 선체 좌우 기울기가 최대 허용각을 넘었는지 검사합니다.
    if (FMath::Abs(CurrentRotation.Roll) > MaxTiltAngle)
    // 시작 블록: 선체 좌우 기울기가 최대 허용각을 넘었는지 검사합니다.
    {
        // 좌우 기울기가 허용 범위를 넘지 않도록 롤 각도를 제한합니다.
        CurrentRotation.Roll = FMath::Clamp(CurrentRotation.Roll, -MaxTiltAngle, MaxTiltAngle);
        // 제한한 회전을 실제 선체에 적용해야 함을 기록합니다.
        bNeedsClamp = true;
    // 종료 블록: 선체 좌우 기울기가 최대 허용각을 넘었는지 검사합니다.
    }

    // 선체 앞뒤 기울기가 최대 허용각을 넘었는지 검사합니다.
    if (FMath::Abs(CurrentRotation.Pitch) > MaxTiltAngle)
    // 시작 블록: 선체 앞뒤 기울기가 최대 허용각을 넘었는지 검사합니다.
    {
        // 앞뒤 기울기가 허용 범위를 넘지 않도록 피치 각도를 제한합니다.
        CurrentRotation.Pitch = FMath::Clamp(CurrentRotation.Pitch, -MaxTiltAngle, MaxTiltAngle);
        // 제한한 회전을 실제 선체에 적용해야 함을 기록합니다.
        bNeedsClamp = true;
    // 종료 블록: 선체 앞뒤 기울기가 최대 허용각을 넘었는지 검사합니다.
    }

    // 허용 각도를 넘은 경우에만 선체 회전을 강제로 보정합니다.
    if (bNeedsClamp)
    // 시작 블록: 허용 각도를 넘은 경우에만 선체 회전을 강제로 보정합니다.
    {
        // 기울기 제한을 적용한 회전으로 함선 자세를 맞춥니다.
        SetActorRotation(CurrentRotation);
        // 좌우 선회 속도만 남겨 강제 보정 직후의 롤·피치 회전 속도를 지웁니다.
        HullMesh->SetPhysicsAngularVelocityInDegrees(FVector(0.f, 0.f, HullMesh->GetPhysicsAngularVelocityInDegrees().Z));
    // 종료 블록: 허용 각도를 넘은 경우에만 선체 회전을 강제로 보정합니다.
    }

// 종료 블록: 프레임마다 함선 상태를 갱신하는 처리 함수를 정의합니다.
}

// 함선의 피해 요청을 전투 컴포넌트로 전달하는 처리 함수를 정의합니다.
void AShipBase::ApplyDamage_Implementation(float DamageAmount)
// 체력 계산과 사망 판정은 전투 컴포넌트 한 곳에 위임합니다.
{
    // 파괴된 함선이나 전투 컴포넌트가 없는 함선은 피해를 받지 않습니다.
    if (!IsShipDestroyed() && IsValid(Combat))
    // 유효한 피해 경로를 실행합니다.
    {
        // 여기서 파괴 이벤트를 다시 호출하지 않습니다.
        Combat->ApplyDamage(DamageAmount);
    // 피해 위임을 마칩니다.
    }
// 함수 처리를 마칩니다.
}

// 파괴된 함선의 조작과 충돌을 끄고 소멸을 예약하는 처리 함수를 정의합니다.
void AShipBase::OnDestroyed_Implementation()
// 블루프린트의 부모 호출이나 직접 호출도 같은 정지 처리를 사용합니다.
{
    // 이미 네이티브 사망 알림으로 멈췄으면 내부 잠금에 의해 생략됩니다.
    HandleCombatDeath();
// 함수 처리를 마칩니다.
}

// 체력 소진과 액터 제거 상태를 통합해 조회합니다.
bool AShipBase::IsShipDestroyed() const
// 조종과 발사가 공통으로 사용할 파괴 판정입니다.
{
    // 필수 정지 완료, 액터 제거 진행, 전투 컴포넌트의 사망 중 하나라도 참이면 파괴 상태입니다.
    return bHasProcessedDestruction || IsActorBeingDestroyed() || (IsValid(Combat) && Combat->IsDead());
// 함수 처리를 마칩니다.
}

// 함선의 필수 파괴 정지를 한 번만 수행합니다.
void AShipBase::HandleCombatDeath()
// 충돌 변경이나 이벤트가 재진입해도 한 번만 처리합니다.
{
    // 이미 정리한 함선은 수명이나 파괴 연출을 다시 시작하지 않습니다.
    if (bHasProcessedDestruction)
    // 중복 호출을 처리합니다.
    {
        // 최초 정지 결과를 유지합니다.
        return;
    // 중복 호출 처리를 마칩니다.
    }
    // 다른 콜백을 유발할 수 있는 작업 전에 정지 상태를 확정합니다.
    bHasProcessedDestruction = true;
    // 목표 돛 출력을 제거합니다.
    TargetSailPower = 0.f;
    // 현재 돛 출력을 제거합니다.
    CurrentSailPower = 0.f;
    // 목표 조향 입력을 제거합니다.
    TargetTurnInput = 0.f;
    // 현재 조향 입력을 제거합니다.
    CurrentTurnInput = 0.f;
    // 추진을 허용하지 않습니다.
    bIsAnchorUntied = false;
    // 진행 중인 닻 연출을 중단합니다.
    AnchorTimeline.Stop();
    // 충돌과 겹침 이벤트를 비활성화합니다.
    SetActorEnableCollision(false);
    // 파괴된 선체에 FFT 부력이 다시 힘을 주지 않게 합니다.
    if (IsValid(FFTBuoyancy))
    // 부력 갱신을 정리합니다.
    {
        // FFT 부력을 끄면 컴포넌트 틱도 함께 멈춥니다.
        FFTBuoyancy->SetBuoyancyEnabled(false);
    // 부력 정리를 마칩니다.
    }
    // 파괴 뒤에는 FFT 부력 켜기를 다시 시도하지 않습니다.
    FFTSetupRetriesLeft = 0;
    // 유효한 선체의 물리 시뮬레이션을 중단합니다.
    if (IsValid(HullMesh))
    // 선체 정지를 처리합니다.
    {
        // 기존 파괴 동작처럼 선체 물리 시뮬레이션을 끕니다.
        HullMesh->SetSimulatePhysics(false);
    // 선체 정지를 마칩니다.
    }
    // 파괴 후에는 함선 갱신을 예약하지 않습니다.
    SetActorTickEnabled(false);
    // 기존처럼 5초 뒤 선체만 제거하며 이미 발사한 포탄은 유지합니다.
    SetLifeSpan(5.f);
    // 시차 발사 도중 파괴되면 아직 나가지 않은 포문은 취소합니다(이미 날아간 포탄은 유지).
    CancelPendingVolleyShots();
    // 파괴 잠금 덕분에 한 번만 실행되는 폭발 연출을 재생합니다(적 격침 연출 이벤트보다 먼저 호출).
    OnShipDestroyedFX(GetActorLocation());
    // 틱이 꺼져도 파생 함선의 화면 표시를 즉시 정리합니다.
    OnShipDisabled();
// 함수 처리를 마칩니다.
}

// 월드에서 빠질 때 남은 시차 발사 예약을 정리합니다.
void AShipBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
// 종료 정리를 시작합니다.
{
    // 아직 나가지 않은 포문 예약 타이머를 모두 해제합니다.
    CancelPendingVolleyShots();
    // 부모 클래스의 EndPlay 수명 주기 처리를 수행합니다.
    Super::EndPlay(EndPlayReason);
// 종료 정리를 마칩니다.
}

// 아직 발사되지 않은 시차 포문 예약을 모두 취소합니다.
void AShipBase::CancelPendingVolleyShots()
// 예약 취소를 시작합니다.
{
    // 월드가 남아 있을 때만 타이머 관리자에서 해제합니다.
    if (UWorld* World = GetWorld())
    // 타이머 해제를 처리합니다.
    {
        // 예약된 포문 타이머를 차례로 해제합니다.
        for (FTimerHandle& Handle : PendingVolleyShotTimers)
        // 개별 해제를 처리합니다.
        {
            // 남아 있는 예약을 해제하고 핸들을 무효화합니다.
            World->GetTimerManager().ClearTimer(Handle);
        // 개별 해제를 마칩니다.
        }
    // 타이머 해제를 마칩니다.
    }
    // 예약 목록을 비웁니다.
    PendingVolleyShotTimers.Reset();
// 예약 취소를 마칩니다.
}

// 공통 함선에는 별도의 화면 정리가 없습니다.
void AShipBase::OnShipDisabled()
// 파생 함선이 필요한 표시 정리만 확장합니다.
{
    // 기본 구현은 필수 정지 이후 추가 작업을 하지 않습니다.
}

// 이펙트와 소리를 지정 위치에 재생하는 공통 함수를 정의합니다.
void AShipBase::PlayCombatFXAtLocation(const UObject* WorldContext, UFXSystemAsset* Effect, float EffectScale,
    // 소리와 감쇠, 위치·회전 인자를 이어서 받습니다.
    USoundBase* Sound, USoundAttenuation* Attenuation, const FVector& Location, const FRotator& Rotation, float EffectLifetime)
// 시작 블록: 공통 연출 재생 함수를 정의합니다.
{
    // 수명 상한을 걸기 위해 생성한 이펙트 컴포넌트를 보관합니다.
    UFXSystemComponent* SpawnedFX = nullptr;
    // 월드 문맥이 없으면 재생하지 않습니다.
    if (!WorldContext)
    // 문맥 누락을 처리합니다.
    {
        // 재생을 건너뜁니다.
        return;
    // 문맥 누락 처리를 마칩니다.
    }

    // Cascade 파티클이면 엔진 모듈만으로 바로 생성합니다.
    if (UParticleSystem* Cascade = Cast<UParticleSystem>(Effect))
    // Cascade 재생을 처리합니다.
    {
        // 재생이 끝나면 자동 제거되는 이펙트를 위치·회전·배율로 생성합니다.
        SpawnedFX = UGameplayStatics::SpawnEmitterAtLocation(WorldContext, Cascade, Location, Rotation, FVector(FMath::Max(EffectScale, 0.01f)), true);
    // Cascade 재생을 마칩니다.
    }
    // Niagara 시스템이면 Niagara 모듈로 생성합니다.
    else if (UNiagaraSystem* Niagara = Cast<UNiagaraSystem>(Effect))
    // Niagara 재생을 처리합니다.
    {
        // 재생이 끝나면 자동 제거되는 이펙트를 위치·회전·배율로 생성합니다.
        SpawnedFX = UNiagaraFunctionLibrary::SpawnSystemAtLocation(WorldContext, Niagara, Location, Rotation, FVector(FMath::Max(EffectScale, 0.01f)), true);
    // Niagara 재생을 마칩니다.
    }

    // 반복형 템플릿(무한 루프 물보라 등)이 남지 않도록 수명 상한을 겁니다.
    UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
    // 생성에 성공했고 수명 상한이 설정된 경우만 처리합니다.
    if (SpawnedFX && World && EffectLifetime > 0.f)
    // 수명 상한 예약을 처리합니다.
    {
        // 이펙트가 먼저 사라져도 안전하도록 약한 참조로 잡습니다.
        TWeakObjectPtr<UFXSystemComponent> WeakFX(SpawnedFX);
        // 비활성화 예약 핸들을 준비합니다(반복하지 않으므로 보관하지 않습니다).
        FTimerHandle DeactivateHandle;
        // 상한 시간이 되면 새 입자 생성만 멈추고, 남은 입자가 사라지면 자동 제거가 동작합니다.
        World->GetTimerManager().SetTimer(DeactivateHandle, FTimerDelegate::CreateLambda([WeakFX]()
        // 비활성화 람다를 시작합니다.
        {
            // 아직 남아 있는 이펙트만 비활성화합니다.
            if (UFXSystemComponent* FX = WeakFX.Get()) { FX->Deactivate(); }
        // 비활성화 람다를 마칩니다.
        }), EffectLifetime, false);

        // 수명이 무한한 입자가 남는 템플릿에 대비한 강제 제거 예약 핸들을 준비합니다.
        FTimerHandle DestroyHandle;
        // 비활성화 3초 뒤에도 남아 있으면 컴포넌트를 제거합니다.
        World->GetTimerManager().SetTimer(DestroyHandle, FTimerDelegate::CreateLambda([WeakFX]()
        // 강제 제거 람다를 시작합니다.
        {
            // 아직 남아 있는 이펙트만 제거합니다.
            if (UFXSystemComponent* FX = WeakFX.Get()) { FX->DestroyComponent(); }
        // 강제 제거 람다를 마칩니다.
        }), EffectLifetime + 3.f, false);
    // 수명 상한 예약을 마칩니다.
    }

    // 소리 슬롯이 채워져 있으면 위치에서 한 번 재생합니다.
    if (Sound)
    // 소리 재생을 처리합니다.
    {
        // 감쇠 설정이 비어 있으면 사운드 자체의 감쇠 설정을 사용합니다.
        UGameplayStatics::PlaySoundAtLocation(WorldContext, Sound, Location, Rotation, 1.f, 1.f, 0.f, Attenuation);
    // 소리 재생을 마칩니다.
    }
// 종료 블록: 공통 연출 재생 함수를 정의합니다.
}

// 일제사격 발사 연출의 기본 구현을 정의합니다.
void AShipBase::OnCannonVolleyFired_Implementation(const TArray<FVector>& MuzzleLocations, FRotator FireRotation)
// 시작 블록: 발사 연출 기본 구현을 정의합니다.
{
    // 발사음 위치 계산에 쓸 포문 위치 합계를 보관합니다.
    FVector Sum = FVector::ZeroVector;
    // 실제로 포탄이 나간 포문마다 포연을 생성합니다.
    for (const FVector& Muzzle : MuzzleLocations)
    // 시작 블록: 포문별 연출을 처리합니다.
    {
        // 포문별 발사음 설정이면 포연과 함께 소리도 재생하고, 아니면 포연만 재생합니다.
        PlayCombatFXAtLocation(this, CannonFireEffect, CannonFireEffectScale, bPlayFireSoundPerMuzzle ? CannonFireSound.Get() : nullptr, CombatSoundAttenuation, Muzzle, FireRotation, CannonFireEffectLifetime);
        // 중앙 위치 계산을 위해 포문 위치를 더합니다.
        Sum += Muzzle;
    // 종료 블록: 포문별 연출을 처리합니다.
    }
    // 일제사격 한 번에 한 번만 재생하는 설정이면 포문들의 중앙에서 발사음을 재생합니다.
    if (!bPlayFireSoundPerMuzzle && MuzzleLocations.Num() > 0)
    // 중앙 발사음을 처리합니다.
    {
        // 이펙트 없이 소리만 재생합니다.
        PlayCombatFXAtLocation(this, nullptr, 1.f, CannonFireSound, CombatSoundAttenuation, Sum / MuzzleLocations.Num(), FireRotation);
    // 중앙 발사음 처리를 마칩니다.
    }
// 종료 블록: 발사 연출 기본 구현을 정의합니다.
}

// 함선 파괴 폭발 연출의 기본 구현을 정의합니다.
void AShipBase::OnShipDestroyedFX_Implementation(FVector DestroyedLocation)
// 시작 블록: 파괴 연출 기본 구현을 정의합니다.
{
    // 폭발 이펙트와 폭발음을 선체 위치에서 재생합니다.
    PlayCombatFXAtLocation(this, ShipDestroyedEffect, ShipDestroyedEffectScale, ShipDestroyedSound, CombatSoundAttenuation, DestroyedLocation, GetActorRotation(), ShipDestroyedEffectLifetime);
// 종료 블록: 파괴 연출 기본 구현을 정의합니다.
}

// 돛 출력 목표를 허용 범위 안으로 지정하는 처리 함수를 정의합니다.
void AShipBase::SetSailPower(float NewTargetPower)
// 시작 블록: 돛 출력 목표를 허용 범위 안으로 지정하는 처리 함수를 정의합니다.
{
    // 파괴된 함선은 돛·조향·닻 조작을 다시 시작하지 않습니다.
    if (IsShipDestroyed())
    // 차단 조건에 해당하는 호출을 처리합니다.
    {
        // 파괴된 함선의 추가 처리를 중단합니다.
        return;
    // 차단 처리를 마칩니다.
    }

	// 0~1 범위로 클램프 — 0은 돛 완전히 접힘(추진력 없음), 1은 최대 돛 전개
	TargetSailPower = FMath::Clamp(NewTargetPower, 0.f, 1.f);
// 종료 블록: 돛 출력 목표를 허용 범위 안으로 지정하는 처리 함수를 정의합니다.
}

// 좌우 조향 입력을 허용 범위 안으로 지정하는 처리 함수를 정의합니다.
void AShipBase::Turn(float TurnInput)
// 시작 블록: 좌우 조향 입력을 허용 범위 안으로 지정하는 처리 함수를 정의합니다.
{
    // 파괴된 함선은 돛·조향·닻 조작을 다시 시작하지 않습니다.
    if (IsShipDestroyed())
    // 차단 조건에 해당하는 호출을 처리합니다.
    {
        // 파괴된 함선의 추가 처리를 중단합니다.
        return;
    // 차단 처리를 마칩니다.
    }

	// -1~1 범위로 클램프 — 음수는 좌회전, 양수는 우회전 입력
	TargetTurnInput = FMath::Clamp(TurnInput, -1.f, 1.f);
// 종료 블록: 좌우 조향 입력을 허용 범위 안으로 지정하는 처리 함수를 정의합니다.
}

// 바람과 선체 또는 돛의 방향으로 추진 보정을 구하는 처리 함수를 정의합니다.
float AShipBase::ApplyWindModifier()
// 시작 블록: 바람과 선체 또는 돛의 방향으로 추진 보정을 구하는 처리 함수를 정의합니다.
{
    // StarizonOcean 바람이 있고 프로젝트가 돛 추진 모드 A일 때만 플러그인의 돛 정렬 계수를 쓰고, 그 밖에는 아래 기존 계산식을 그대로 씁니다.
    if (SailMesh)
    // 시작 블록: 돛 메시가 있을 때 플러그인 돛 정렬 계수를 시도합니다.
    {
        // 돛대 소켓의 현재 회전을 구합니다.
        const FRotator StarizonMastRotation = SailMesh->GetSocketRotation(MastSocketName);
        // 돛대 소켓의 수평 전방을 돛이 향한 방향으로 씁니다(기존 계산식의 요 차이 비교와 같은 기준입니다).
        const FVector StarizonSailForward = FRotator(0.f, StarizonMastRotation.Yaw, 0.f).Vector();
        // 플러그인 돛 정렬 계수를 받을 변수를 선언합니다.
        float StarizonFactor = 0.f;
        // 플러그인 바람이 있으면 그 계수를 추진 보정으로 돌려줍니다(기존 최소 정렬 하한은 유지합니다).
        if (WaterSurfaceQuery::TryGetStarizonSailFactor(this, StarizonSailForward, ReferenceWindStrength, MaxWindStrengthRatio, MinWindAlignment, StarizonFactor))
        // 시작 블록: 플러그인 바람 계수를 사용합니다.
        {
            // 플러그인 계수를 추진 보정으로 돌려줍니다.
            return StarizonFactor;
        // 종료 블록: 플러그인 바람 계수를 사용합니다.
        }
    // 종료 블록: 돛 메시가 있을 때 플러그인 돛 정렬 계수를 시도합니다.
    }

    // 바람 또는 돛 메시가 없어 추진 보정을 구할 수 없는 경우를 검사합니다.
    if (!CachedWindDirectionActor || !SailMesh)
    // 시작 블록: 바람 또는 돛 메시가 없어 추진 보정을 구할 수 없는 경우를 검사합니다.
    {
        // 바람 액터가 없으면 추진력 없음
        return 0.f;
    // 종료 블록: 바람 또는 돛 메시가 없어 추진 보정을 구할 수 없는 경우를 검사합니다.
    }

    // 풍향 액터의 현재 회전을 계산해 보관합니다.
    const FRotator WindRotation = CachedWindDirectionActor->GetActorRotation();
    // 돛대 소켓의 현재 회전을 계산해 보관합니다.
    const FRotator MastRotation = SailMesh->GetSocketRotation(MastSocketName);

    // Roll/Yaw 차이 중 더 정렬에 가까운 쪽을 채택
    const float RollDiff = FMath::Abs(FMath::Abs(WindRotation.Roll - MastRotation.Roll) - 180.f);
    // 풍향과 돛대의 요 차이를 -180~180도로 정규화해 ±180도 경계에서 정렬 오차가 커지는 문제를 막습니다.
    const float YawDiff = FMath::Abs(FMath::FindDeltaAngleDegrees(MastRotation.Yaw, WindRotation.Yaw));
    // 롤·요 비교 중 더 작은 정렬 오차를 계산해 보관합니다.
    const float BestDiff = FMath::Min(RollDiff, YawDiff);

    // 각도 차이(0~180)를 정렬도(1=순풍, 0=역풍)로 변환
    const float AlignmentFactor = 1.f - FMath::Clamp(BestDiff / 180.f, 0.f, 1.f);

    // 바람 액터의 실제 세기를 읽습니다.
    const float WindStrength = CachedWindDirectionActor->GetComponent()->Strength;
    // 기준 세기 대비 비율을 구하고 0~최대 비율로 제한합니다.
    const float StrengthRatio = FMath::Clamp(WindStrength / FMath::Max(ReferenceWindStrength, 0.01f), 0.f, FMath::Max(MaxWindStrengthRatio, 0.f));
    // 역풍에서도 최소 방향 효과가 남도록 정렬도를 보정합니다.
    const float MinAlignment = FMath::Clamp(MinWindAlignment, 0.f, 1.f);
    // 방향 효과는 역풍에서 최소값, 순풍에서 1입니다.
    const float DirectionEffect = MinAlignment + (1.f - MinAlignment) * AlignmentFactor;

    // 세기 비율과 방향 효과를 곱한 추진 보정을 반환합니다.
    return StrengthRatio * DirectionEffect;
// 종료 블록: 바람과 선체 또는 돛의 방향으로 추진 보정을 구하는 처리 함수를 정의합니다.
}

// 선체의 수평 전진 속도를 구합니다.
float AShipBase::GetForwardSpeed() const
// 파도에 의한 상하 운동은 제외하고 뱃머리 방향 성분만 사용합니다.
{
    // 수평 뱃머리 방향을 구합니다.
    const FVector FlatForward = FRotationMatrix(FRotator(0.f, GetActorRotation().Yaw, 0.f)).GetUnitAxis(EAxis::X);
    // 선체 속도의 뱃머리 방향 성분을 반환합니다.
    return FVector::DotProduct(GetVelocity(), FlatForward);
// 전진 속도 계산을 마칩니다.
}

// 거리별 명중률과 전투 레벨로 일제사격 탄퍼짐 반각을 구하는 처리 함수를 정의합니다.
float AShipBase::GetVolleySpreadHalfAngle(const FVector& MuzzleLocation, const FVector& FireDir) const
// 시작 블록: 거리별 명중률과 전투 레벨로 일제사격 탄퍼짐 반각을 구하는 처리 함수를 정의합니다.
{

    // ── 명중률 → 탄퍼짐 반각 ──────────────────────────────
    // 조준 방향으로 트레이스해 목표까지 거리 추정 → CalculateHitChance(거리) + 전투레벨 보너스
    float HitChance = 60.f;
    // 거리별 명중률을 구할 전투 컴포넌트와 월드가 있는지 확인합니다.
    if (Combat && GetWorld())
    // 시작 블록: 거리별 명중률을 구할 전투 컴포넌트와 월드가 있는지 확인합니다.
    {
        // 명중률용 조준 추적 결과를 보관할 변수를 선언합니다.
        FHitResult AimHit;
        // 함선과 비행 중인 포탄을 제외할 조준 추적 설정을 보관할 변수를 선언합니다.
        FCollisionQueryParams Q;
        // 조준 거리 추적에서 발사하는 함선 자신을 제외합니다.
        Q.AddIgnoredActor(this);
        // 비행 중인 포탄은 조준 대상에서 제외합니다. 제외하지 않으면 발사 직후
        // 목표 거리가 짧아져 미리보기와 다음 일제사격의 탄퍼짐이 달라질 수 있습니다.
        for (TActorIterator<ACannonballProjectile> It(GetWorld()); It; ++It)
        // 시작 블록: 거리별 명중률과 전투 레벨로 일제사격 탄퍼짐 반각을 구하는 처리
        {
            // 조준 거리 추적에서 현재 순회 중인 포탄을 제외합니다.
            Q.AddIgnoredActor(*It);
        // 종료 블록: 거리별 명중률과 전투 레벨로 일제사격 탄퍼짐 반각을 구하는 처리
        }
        // 조준 추적이 목표물에 닿았는지 여부를 계산해 보관합니다.
        const bool bHit = GetWorld()->LineTraceSingleByChannel(
            // 함포에서 최대 사거리까지 가시성 채널로 추적하여 목표 거리를 얻습니다.
            AimHit, MuzzleLocation, MuzzleLocation + FireDir * MaxCannonRange, ECC_Visibility, Q);
        // 추적 거리 또는 최대 사거리로 정한 목표 거리를 계산해 보관합니다.
        const float AimDistCm = bHit ? AimHit.Distance : MaxCannonRange;

        // 미터 단위로 전달
        HitChance = Combat->CalculateHitChance(AimDistCm / 100.f);
        // 해당 함선 종류에서 제공하는 명중률 보너스만 더합니다.
        HitChance += GetShipAccuracyBonus();
        // 함선 종류별 명중률 배수를 곱하되 기존 거리 공식의 하한 15는 유지합니다(기본 배수 1은 기존과 같음).
        HitChance = FMath::Max(HitChance * GetShipAccuracyMultiplier(), FMath::Min(HitChance, 15.f));
        // 최종 명중률을 0~100 범위로 제한합니다.
        HitChance = FMath::Clamp(HitChance, 0.f, 100.f);
    // 종료 블록: 거리별 명중률을 구할 전투 컴포넌트와 월드가 있는지 확인합니다.
    }

    // 명중률이 높을수록 좁아지는 탄퍼짐 반각을 라디안으로 반환합니다.
    return FMath::DegreesToRadians(MaxSpreadHalfAngleDegrees * (1.f - HitChance / 100.f));
// 종료 블록: 거리별 명중률과 전투 레벨로 일제사격 탄퍼짐 반각을 구하는 처리 함수를 정의합니다.
}

// 공통 함선은 플레이어 진행도에 따른 추가 명중률을 사용하지 않습니다.
float AShipBase::GetShipAccuracyBonus() const
// 적 함선이 플레이어 레벨을 상속받지 않도록 기본 보너스를 분리합니다.
{
    // 별도로 재정의하지 않은 함선은 거리별 기본 명중률만 사용합니다.
    return 0.f;
// 함수 처리를 마칩니다.
}

// 함포 위치별로 포탄을 생성하고 같은 일제사격끼리의 충돌을 제외하는 처리 함수를 정의합니다.
void AShipBase::SpawnVolley(USceneComponent* MuzzlePoint, FRotator AimOffset)
// 시작 블록: 함포 위치별로 포탄을 생성하고 같은 일제사격끼리의 충돌을 제외하는 처리 함수를 정의합니다.
{
    // 직접 호출된 일제사격도 함선 생존과 생성 준비를 확인합니다.
    if (IsShipDestroyed() || !IsValid(MuzzlePoint) || !ProjectileClass || !GetWorld())
    // 차단 조건에 해당하는 호출을 처리합니다.
    {
        // 파괴된 함선의 추가 처리를 중단합니다.
        return;
    // 차단 처리를 마칩니다.
    }

    // 현측 함포의 월드 발사 기준 위치를 계산해 보관합니다.
    const FVector MuzzleLocation = MuzzlePoint->GetComponentLocation();
    // 함포 기준 방향에 조준 보정을 더한 발사 회전을 계산해 보관합니다.
    const FRotator FireRotation = MuzzlePoint->GetComponentRotation() + AimOffset;
    // 포탄이 나아갈 발사 방향 단위 벡터를 계산해 보관합니다.
    const FVector FireDir = FireRotation.Vector();
    // 일제사격에 적용할 라디안 단위 탄퍼짐 반각을 계산해 보관합니다.
    const float SpreadHalfAngleRad = GetVolleySpreadHalfAngle(MuzzleLocation, FireDir);

    // 시차 발사가 켜져 있고 포문이 둘 이상이면 포문마다 약간씩 다른 시각에 발사합니다.
    if (bStaggerVolley && CannonMuzzleOffsets.Num() > 1)
    // 시차 발사를 처리합니다.
    {
        // 타이머 관리자를 가져옵니다.
        FTimerManager& TimerManager = GetWorldTimerManager();
        // 이미 끝난 예전 예약 핸들은 목록에서 정리합니다.
        PendingVolleyShotTimers.RemoveAll([&TimerManager](const FTimerHandle& Handle) { return !TimerManager.TimerExists(Handle); });

        // 발사 순서를 섞기 위해 포문 오프셋을 복사합니다.
        TArray<FVector> ShotOrder = CannonMuzzleOffsets;
        // 매번 같은 순서로 들리지 않도록 포문 순서를 무작위로 섞습니다.
        for (int32 i = ShotOrder.Num() - 1; i > 0; --i)
        // 섞기 한 단계를 처리합니다.
        {
            // 앞쪽 무작위 위치와 자리를 바꿉니다.
            ShotOrder.Swap(i, FMath::RandRange(0, i));
        // 섞기 한 단계를 마칩니다.
        }

        // 같은 일제사격 포탄끼리 충돌을 무시하도록 발사된 포탄을 공유 목록에 모읍니다.
        TSharedRef<TArray<TWeakObjectPtr<AActor>>> VolleyBalls = MakeShared<TArray<TWeakObjectPtr<AActor>>>();
        // 예약 실행 시점에 사라졌을 수 있는 기준점을 약하게 잡습니다.
        TWeakObjectPtr<USceneComponent> WeakMuzzle(MuzzlePoint);
        // 예약 실행 시점에 사라졌을 수 있는 함선을 약하게 잡습니다.
        TWeakObjectPtr<AShipBase> WeakThis(this);
        // 섞은 순서대로 포문별 발사 시각을 정합니다.
        for (int32 Order = 0; Order < ShotOrder.Num(); ++Order)
        // 포문별 예약을 처리합니다.
        {
            // 이번 포문의 배 로컬 오프셋을 보관합니다.
            const FVector LocalOffset = ShotOrder[Order];
            // 첫 발은 즉시, 이후는 순번 × 간격 ± 흔들림이며 음수 지연은 0으로 맞춥니다.
            const float Delay = (Order == 0) ? 0.f : FMath::Max(Order * FMath::Max(VolleyShotInterval, 0.f) + FMath::FRandRange(-VolleyShotJitter, VolleyShotJitter), 0.f);
            // 지연이 없으면 지금 바로 발사합니다(재장전 기록 기준인 첫 발 포함).
            if (Delay <= KINDA_SMALL_NUMBER)
            // 즉시 발사를 처리합니다.
            {
                // 현재 위치 기준으로 한 발을 생성합니다.
                FireVolleyShot(MuzzlePoint, LocalOffset, FireDir, FireRotation, SpreadHalfAngleRad, *VolleyBalls);
                // 다음 포문으로 넘어갑니다.
                continue;
            // 즉시 발사를 마칩니다.
            }
            // 예약 타이머 핸들을 준비합니다.
            FTimerHandle ShotHandle;
            // 지연 뒤 함선과 기준점이 살아 있을 때만 한 발을 생성합니다.
            TimerManager.SetTimer(ShotHandle, FTimerDelegate::CreateLambda([WeakThis, WeakMuzzle, LocalOffset, FireDir, FireRotation, SpreadHalfAngleRad, VolleyBalls]()
            // 예약 발사 람다를 시작합니다.
            {
                // 함선과 기준점이 모두 남아 있는지 확인합니다.
                AShipBase* Ship = WeakThis.Get();
                // 기준점을 꺼냅니다.
                USceneComponent* Muzzle = WeakMuzzle.Get();
                // 둘 다 유효할 때만 발사합니다(파괴 여부는 FireVolleyShot에서 다시 검사).
                if (Ship && Muzzle) { Ship->FireVolleyShot(Muzzle, LocalOffset, FireDir, FireRotation, SpreadHalfAngleRad, *VolleyBalls); }
            // 예약 발사 람다를 마칩니다.
            }), Delay, false);
            // 파괴·종료 때 취소할 수 있게 핸들을 보관합니다.
            PendingVolleyShotTimers.Add(ShotHandle);
        // 포문별 예약을 마칩니다.
        }
        // 시차 발사는 예약으로 끝나므로 동시 발사 경로를 건너뜁니다.
        return;
    // 시차 발사를 마칩니다.
    }

    // 포탄 소유자와 충돌 처리 방식을 지정할 생성 설정을 보관할 변수를 선언합니다.
    FActorSpawnParameters SpawnParams;
    // 생성되는 포탄의 소유자를 발사 함선으로 설정합니다.
    SpawnParams.Owner = this;
    // 발사 위치가 겹쳐도 포탄을 생성하도록 충돌 처리 방식을 지정합니다.
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    // 이번 일제사격에서 생성한 포탄 목록을 보관할 변수를 선언합니다.
    TArray<AActor*> VolleyBalls;
    // 포탄 생성에 성공한 포문 위치 목록(발사 연출용)을 보관할 변수를 선언합니다.
    TArray<FVector> FiredMuzzleLocations;
    // 지정 위치에서 탄퍼짐을 적용한 포탄 한 발을 생성하는 지역 함수를 만듭니다.
    auto SpawnOneShot = [&](const FVector& Loc)
    // 시작 블록: 지정 위치에서 탄퍼짐을 적용한 포탄 한 발을 생성하는 지역 함수를 만듭니다.
    {
        // 앞선 포탄의 생성 콜백에서 함선이 파괴되었으면 남은 포문은 발사하지 않습니다.
        if (IsShipDestroyed() || !GetWorld())
        // 일제사격 도중의 사망을 처리합니다.
        {
            // 이미 생성한 포탄은 유지하고 다음 생성만 생략합니다.
            return;
        // 발사 차단을 마칩니다.
        }
        // 명중률 반영 — 발사 방향을 반각 이내로 랜덤 편향
        const FVector ShotDir = (SpreadHalfAngleRad > KINDA_SMALL_NUMBER)
            // 탄퍼짐이 있으면 발사 방향 주위 원뿔 안에서 무작위 방향을 고릅니다.
            ? FMath::VRandCone(FireDir, SpreadHalfAngleRad)
            // 탄퍼짐이 없으면 원래 발사 방향을 그대로 사용합니다.
            : FireDir;
        // 계산한 위치와 방향으로 포탄을 생성하고 성공한 포탄만 처리합니다.
        if (AActor* Ball = GetWorld()->SpawnActor<ACannonballProjectile>(ProjectileClass, Loc, ShotDir.Rotation(), SpawnParams))
        // 시작 블록: 계산한 위치와 방향으로 포탄을 생성하고 성공한 포탄만 처리합니다.
        {
            // 생성에 성공한 포탄을 같은 일제사격 목록에 추가합니다.
            VolleyBalls.Add(Ball);
            // 실제로 포탄이 나간 포문 위치만 발사 연출 목록에 추가합니다.
            FiredMuzzleLocations.Add(Loc);
        // 종료 블록: 계산한 위치와 방향으로 포탄을 생성하고 성공한 포탄만 처리합니다.
        }
    // 종료 블록: 지정 위치에서 탄퍼짐을 적용한 포탄 한 발을 생성하는 지역 함수를 만듭니다.
    };

    // 개별 포문 오프셋이 없어 기준점 한 발로 대체해야 하는지 확인합니다.
    if (CannonMuzzleOffsets.Num() == 0)
    // 시작 블록: 개별 포문 오프셋이 없어 기준점 한 발로 대체해야 하는지 확인합니다.
    {
        // 포문 오프셋이 비어 있으면 현측 기준점에서 한 발 발사합니다.
        SpawnOneShot(MuzzleLocation);
    // 종료 블록: 개별 포문 오프셋이 없어 기준점 한 발로 대체해야 하는지 확인합니다.
    }
    // 함포 위치별로 포탄을 생성하고 같은 일제사격끼리의 충돌을 제외하는 처리에서 앞 조건이 성립하지 않는 경우를 처리합니다.
    else
    // 시작 블록: 함포 위치별로 포탄을 생성하고 같은 일제사격끼리의 충돌을 제외하는 처리에서 앞 조건이 성립하지 않는 경우를 처리합니다.
    {
        // 오프셋은 배의 앞뒤축 기준(로컬)
        for (const FVector& LocalOffset : CannonMuzzleOffsets)
        // 시작 블록: 함포 위치별로 포탄을 생성하고 같은 일제사격끼리의 충돌을 제외하는 처리
        {
            // 배 로컬 포문 오프셋을 월드로 변환한 위치에서 한 발 발사합니다.
            SpawnOneShot(MuzzleLocation + GetActorTransform().TransformVector(LocalOffset));
        // 종료 블록: 함포 위치별로 포탄을 생성하고 같은 일제사격끼리의 충돌을 제외하는 처리
        }
    // 종료 블록: 함포 위치별로 포탄을 생성하고 같은 일제사격끼리의 충돌을 제외하는 처리에서 앞 조건이 성립하지 않는 경우를 처리합니다.
    }

    // 한 발이라도 나갔으면 포연·발사음 연출을 한 번 실행합니다(플레이어·적 공통 경로).
    if (FiredMuzzleLocations.Num() > 0)
    // 발사 연출 호출을 처리합니다.
    {
        // 슬롯 기본 재생과 BP 추가 연출을 실행합니다.
        OnCannonVolleyFired(FiredMuzzleLocations, FireRotation);
    // 발사 연출 호출을 마칩니다.
    }

    // 같은 일제사격 포탄끼리는 충돌 무시 — 총구 근처에서 서로 부딪혀 터지거나 궤도가 튀는 것 방지
    for (AActor* A : VolleyBalls)
    // 시작 블록: 함포 위치별로 포탄을 생성하고 같은 일제사격끼리의 충돌을 제외하는 처리
    {
        // 같은 일제사격 포탄끼리의 충돌을 제외할 루트 물리 컴포넌트를 계산해 보관합니다.
        UPrimitiveComponent* APrim = A ? Cast<UPrimitiveComponent>(A->GetRootComponent()) : nullptr;
        // 충돌 제외를 설정할 루트 물리 컴포넌트가 없는 포탄은 건너뜁니다.
        if (!APrim) continue;
        // 현재 포탄과 충돌을 제외할 같은 일제사격 포탄들을 순회합니다.
        for (AActor* Other : VolleyBalls)
        // 시작 블록: 현재 포탄과 충돌을 제외할 같은 일제사격 포탄들을 순회합니다.
        {
            // 현재 포탄 자신을 제외한 유효한 같은 일제사격 포탄만 처리합니다.
            if (Other && Other != A)
            // 시작 블록: 현재 포탄 자신을 제외한 유효한 같은 일제사격 포탄만 처리합니다.
            {
                // 같은 일제사격에서 생성한 다른 포탄과 이동 충돌을 무시합니다.
                APrim->IgnoreActorWhenMoving(Other, true);
            // 종료 블록: 현재 포탄 자신을 제외한 유효한 같은 일제사격 포탄만 처리합니다.
            }
        // 종료 블록: 현재 포탄과 충돌을 제외할 같은 일제사격 포탄들을 순회합니다.
        }
    // 종료 블록: 함포 위치별로 포탄을 생성하고 같은 일제사격끼리의 충돌을 제외하는 처리
    }

// 종료 블록: 함포 위치별로 포탄을 생성하고 같은 일제사격끼리의 충돌을 제외하는 처리 함수를 정의합니다.
}

// 시차 발사 한 발을 생성하고 포연·발사음을 내는 처리 함수를 정의합니다.
void AShipBase::FireVolleyShot(USceneComponent* MuzzlePoint, const FVector& LocalOffset, const FVector& FireDir, const FRotator& FireRotation, float SpreadHalfAngleRad, TArray<TWeakObjectPtr<AActor>>& VolleyBalls)
// 한 발 발사를 시작합니다.
{
    // 발사 도중 파괴됐거나 생성 준비가 안 됐으면 아직 안 나간 포문은 쏘지 않습니다.
    if (IsShipDestroyed() || !IsValid(MuzzlePoint) || !ProjectileClass || !GetWorld())
    // 발사 차단을 처리합니다.
    {
        // 이 포문은 건너뜁니다.
        return;
    // 발사 차단을 마칩니다.
    }

    // 배가 움직여도 포문 뒤에서 나오지 않도록 현재 기준점과 선체 자세로 위치를 다시 계산합니다.
    const FVector Loc = MuzzlePoint->GetComponentLocation() + GetActorTransform().TransformVector(LocalOffset);
    // 명중률 반영 — 일제사격 시작 때 정한 발사 방향과 탄퍼짐 반각을 그대로 사용합니다.
    const FVector ShotDir = (SpreadHalfAngleRad > KINDA_SMALL_NUMBER) ? FMath::VRandCone(FireDir, SpreadHalfAngleRad) : FireDir;

    // 포탄 소유자와 충돌 처리 방식을 지정할 생성 설정을 준비합니다.
    FActorSpawnParameters SpawnParams;
    // 생성되는 포탄의 소유자를 발사 함선으로 설정합니다.
    SpawnParams.Owner = this;
    // 발사 위치가 겹쳐도 포탄을 생성하도록 충돌 처리 방식을 지정합니다.
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    // 계산한 위치와 방향으로 포탄을 생성합니다.
    AActor* Ball = GetWorld()->SpawnActor<ACannonballProjectile>(ProjectileClass, Loc, ShotDir.Rotation(), SpawnParams);
    // 생성에 실패하면 연출도 생략합니다.
    if (!Ball)
    // 생성 실패를 처리합니다.
    {
        // 이 포문은 끝냅니다.
        return;
    // 생성 실패 처리를 마칩니다.
    }

    // 새 포탄의 루트 물리 컴포넌트를 구합니다.
    UPrimitiveComponent* BallPrim = Cast<UPrimitiveComponent>(Ball->GetRootComponent());
    // 같은 일제사격에서 먼저 나간 포탄들과 서로 충돌을 무시합니다.
    for (const TWeakObjectPtr<AActor>& PrevWeak : VolleyBalls)
    // 이전 포탄별 처리를 시작합니다.
    {
        // 이미 사라진 포탄은 건너뜁니다.
        AActor* Prev = PrevWeak.Get();
        // 유효한 이전 포탄만 처리합니다.
        if (!Prev) continue;
        // 새 포탄이 이전 포탄을 무시하게 합니다.
        if (BallPrim) { BallPrim->IgnoreActorWhenMoving(Prev, true); }
        // 이전 포탄도 새 포탄을 무시하게 합니다.
        if (UPrimitiveComponent* PrevPrim = Cast<UPrimitiveComponent>(Prev->GetRootComponent())) { PrevPrim->IgnoreActorWhenMoving(Ball, true); }
    // 이전 포탄별 처리를 마칩니다.
    }
    // 새 포탄을 공유 목록에 추가합니다.
    VolleyBalls.Add(Ball);

    // 이 포문 한 곳의 포연과 발사음을 냅니다(위치가 하나라 설정과 무관하게 발마다 소리가 납니다).
    OnCannonVolleyFired(TArray<FVector>{ Loc }, FireRotation);
// 한 발 발사를 마칩니다.
}

// 재장전 상태를 확인하여 좌현 함포를 발사하는 처리 함수를 정의합니다.
void AShipBase::FireCannonLeft(FRotator AimOffset)
// 시작 블록: 재장전 상태를 확인하여 좌현 함포를 발사하는 처리 함수를 정의합니다.
{
    // 좌현 재장전이 끝나지 않았거나 발사에 필요한 클래스·기준점·월드가 없는지 검사합니다.
    if (!CanFireLeft() || !ProjectileClass || !LeftCannonPoint || !GetWorld())
    // 시작 블록: 좌현 재장전이 끝나지 않았거나 발사에 필요한 클래스·기준점·월드가 없는지 검사합니다.
    {
        // 재장전 상태를 확인하여 좌현 함포를 발사하는 처리를 이 지점에서 종료합니다.
        return;
    // 종료 블록: 좌현 재장전이 끝나지 않았거나 발사에 필요한 클래스·기준점·월드가 없는지 검사합니다.
    }

    // 생성 콜백이 재진입하기 전에 좌현 재장전을 시작합니다.
    LastFireTimeLeft = GetWorld()->GetRealTimeSeconds();
    // 살아 있는 동안에만 현측 포문마다 포탄을 생성합니다.
    SpawnVolley(LeftCannonPoint, AimOffset);
// 종료 블록: 재장전 상태를 확인하여 좌현 함포를 발사하는 처리 함수를 정의합니다.
}

// 재장전 상태를 확인하여 우현 함포를 발사하는 처리 함수를 정의합니다.
void AShipBase::FireCannonRight(FRotator AimOffset)
// 시작 블록: 재장전 상태를 확인하여 우현 함포를 발사하는 처리 함수를 정의합니다.
{
    // 우현 재장전이 끝나지 않았거나 발사에 필요한 클래스·기준점·월드가 없는지 검사합니다.
    if (!CanFireRight() || !ProjectileClass || !RightCannonPoint || !GetWorld())
    // 시작 블록: 우현 재장전이 끝나지 않았거나 발사에 필요한 클래스·기준점·월드가 없는지 검사합니다.
    {
        // 재장전 상태를 확인하여 우현 함포를 발사하는 처리를 이 지점에서 종료합니다.
        return;
    // 종료 블록: 우현 재장전이 끝나지 않았거나 발사에 필요한 클래스·기준점·월드가 없는지 검사합니다.
    }

    // 생성 콜백이 재진입하기 전에 우현 재장전을 시작합니다.
    LastFireTimeRight = GetWorld()->GetRealTimeSeconds();
    // 살아 있는 동안에만 현측 포문마다 포탄을 생성합니다.
    SpawnVolley(RightCannonPoint, AimOffset);
// 종료 블록: 재장전 상태를 확인하여 우현 함포를 발사하는 처리 함수를 정의합니다.
}

// 좌현 함포의 재장전 완료 여부 조회 함수를 정의합니다.
bool AShipBase::CanFireLeft() const
// 시작 블록: 좌현 함포의 재장전 완료 여부 조회 함수를 정의합니다.
{
    // 파괴된 함선이거나 재장전 시간을 조회할 월드가 없는지 검사합니다.
    if (IsShipDestroyed() || !GetWorld())
    // 시작 블록: 파괴된 함선이거나 재장전 시간을 조회할 월드가 없는지 검사합니다.
    {
        // 좌현 함포의 재장전 완료 여부 조회의 조건을 만족하지 못했음을 반환합니다.
        return false;
    // 종료 블록: 파괴된 함선이거나 재장전 시간을 조회할 월드가 없는지 검사합니다.
    }
    // 마지막 좌현 발사 이후 재장전 시간이 지났는지 반환합니다.
    return GetWorld()->GetRealTimeSeconds() - LastFireTimeLeft >= ReloadTime;
// 종료 블록: 좌현 함포의 재장전 완료 여부 조회 함수를 정의합니다.
}

// 우현 함포의 재장전 완료 여부 조회 함수를 정의합니다.
bool AShipBase::CanFireRight() const
// 시작 블록: 우현 함포의 재장전 완료 여부 조회 함수를 정의합니다.
{
    // 파괴된 함선이거나 재장전 시간을 조회할 월드가 없는지 검사합니다.
    if (IsShipDestroyed() || !GetWorld())
    // 시작 블록: 파괴된 함선이거나 재장전 시간을 조회할 월드가 없는지 검사합니다.
    {
        // 우현 함포의 재장전 완료 여부 조회의 조건을 만족하지 못했음을 반환합니다.
        return false;
    // 종료 블록: 파괴된 함선이거나 재장전 시간을 조회할 월드가 없는지 검사합니다.
    }
    // 마지막 우현 발사 이후 재장전 시간이 지났는지 반환합니다.
    return GetWorld()->GetRealTimeSeconds() - LastFireTimeRight >= ReloadTime;
// 종료 블록: 우현 함포의 재장전 완료 여부 조회 함수를 정의합니다.
}

// 닻을 내리며 전진 추진을 차단하는 처리 함수를 정의합니다.
void AShipBase::DropAnchor()
// 시작 블록: 닻을 내리며 전진 추진을 차단하는 처리 함수를 정의합니다.
{
    // 파괴된 함선은 돛·조향·닻 조작을 다시 시작하지 않습니다.
    if (IsShipDestroyed())
    // 차단 조건에 해당하는 호출을 처리합니다.
    {
        // 파괴된 함선의 추가 처리를 중단합니다.
        return;
    // 차단 처리를 마칩니다.
    }


    // 이미 내려가 있거나 커브 에셋이 없으면 무시
    if (bIsAnchorLowered || !AnchorCurve)
    // 시작 블록: 닻을 내리며 전진 추진을 차단하는 처리
    {
        // 닻을 내리며 전진 추진을 차단하는 처리를 이 지점에서 종료합니다.
        return;
    // 종료 블록: 닻을 내리며 전진 추진을 차단하는 처리
    }

    // 닻이 내려간 상태로 기록합니다.
    bIsAnchorLowered = true;
    // 전진 게이팅 — Tick()에서 이 값 보고 Force 적용 여부 판단
    bIsAnchorUntied = false;

    // 0 → 1 방향 재생 (하강)
    AnchorTimeline.PlayFromStart();
// 종료 블록: 닻을 내리며 전진 추진을 차단하는 처리 함수를 정의합니다.
}

// 닻을 올리며 전진 추진을 다시 허용하는 처리 함수를 정의합니다.
void AShipBase::RaiseAnchor()
// 시작 블록: 닻을 올리며 전진 추진을 다시 허용하는 처리 함수를 정의합니다.
{
    // 파괴된 함선은 돛·조향·닻 조작을 다시 시작하지 않습니다.
    if (IsShipDestroyed())
    // 차단 조건에 해당하는 호출을 처리합니다.
    {
        // 파괴된 함선의 추가 처리를 중단합니다.
        return;
    // 차단 처리를 마칩니다.
    }

    // 안 내려가 있거나 커브 에셋이 없으면 무시
    if (!bIsAnchorLowered || !AnchorCurve)
    // 시작 블록: 닻을 올리며 전진 추진을 다시 허용하는 처리
    {
        // 닻을 올리며 전진 추진을 다시 허용하는 처리를 이 지점에서 종료합니다.
        return;
    // 종료 블록: 닻을 올리며 전진 추진을 다시 허용하는 처리
    }

    // 닻이 올라간 상태로 기록합니다.
    bIsAnchorLowered = false;
    // 다시 전진 가능
    bIsAnchorUntied = true;

    // 현재 위치에서 거꾸로 재생 (상승)
    AnchorTimeline.Reverse();

// 종료 블록: 닻을 올리며 전진 추진을 다시 허용하는 처리 함수를 정의합니다.
}

// 타임라인 진행률에 맞춰 닻 사슬의 높이를 바꾸는 처리 함수를 정의합니다.
void AShipBase::UpdateAnchorProgress(float Value)
// 시작 블록: 타임라인 진행률에 맞춰 닻 사슬의 높이를 바꾸는 처리 함수를 정의합니다.
{
    // 닻 진행률을 반영할 사슬 기준점이 없는지 검사합니다.
    if (!AnchorChainRoot)
    // 시작 블록: 닻 진행률을 반영할 사슬 기준점이 없는지 검사합니다.
    {
        // 타임라인 진행률에 맞춰 닻 사슬의 높이를 바꾸는 처리를 이 지점에서 종료합니다.
        return;
    // 종료 블록: 닻 진행률을 반영할 사슬 기준점이 없는지 검사합니다.
    }

    // Value는 0(닻 올라감)~1(닻 완전히 내려감) — 이 값에 맞춰 체인 루트를 Z축으로 이동
    // 임시값: 실제 배 크기/수심 보고 조정 필요
    constexpr float AnchorDropDepth = 800.f;

    // 진행률에 맞춰 갱신할 닻 사슬의 상대 위치를 계산해 보관합니다.
    FVector NewLocation = AnchorChainRoot->GetRelativeLocation();
    // 닻 진행률을 0 높이와 최대 하강 깊이 사이의 위치로 변환합니다.
    NewLocation.Z = FMath::Lerp(0.f, -AnchorDropDepth, Value);
    // 계산한 높이로 닻 사슬 기준점을 이동합니다.
    AnchorChainRoot->SetRelativeLocation(NewLocation);

// 종료 블록: 타임라인 진행률에 맞춰 닻 사슬의 높이를 바꾸는 처리 함수를 정의합니다.
}

// 이 파일 안에서만 쓰는 자동 폰툰 기본값을 모읍니다.
namespace
// 시작 블록: 자동 폰툰 기본값을 정의합니다.
{
    // 길이 방향 폰툰 줄 수입니다(좌우 2줄이므로 전체 8개).
    constexpr int32 AutoPontoonRows = 4;
    // 폰툰을 선체 길이의 이 비율 안에 펼칩니다.
    constexpr double AutoPontoonLengthRatio = 0.8;
    // 좌우 폰툰 줄 사이 거리를 선체 폭의 이 비율로 둡니다.
    constexpr double AutoPontoonWidthRatio = 0.6;
    // 흘수선(폰툰 중심) 높이를 선체 높이의 이 비율로 둡니다.
    constexpr double AutoWaterlineHeightRatio = 0.3;
// 종료 블록: 자동 폰툰 기본값 정의를 마칩니다.
}

// 선체 메시 경계와 질량으로 폰툰 8개를 계산합니다.
TArray<FStarizonBuoyancyPontoon> AShipBase::BuildAutoFFTPontoons() const
// 시작 블록: 자동 폰툰 계산 함수를 정의합니다.
{
    // 계산한 폰툰을 담을 목록을 준비합니다.
    TArray<FStarizonBuoyancyPontoon> Result;
    // 선체가 없으면 빈 목록을 돌려줍니다.
    if (!IsValid(HullMesh))
    // 시작 블록: 선체가 없는 경우를 처리합니다.
    {
        // 빈 목록을 돌려줍니다.
        return Result;
    // 종료 블록: 선체가 없는 경우를 처리합니다.
    }
    // 폰툰 위치는 선체 메시 기준(예전 Water 부력 폰툰의 Relative Location과 같은 좌표)이므로 메시 경계를 읽습니다.
    const FBox MeshBox = HullMesh->GetStaticMesh() ? HullMesh->GetStaticMesh()->GetBoundingBox() : FBox(FVector::ZeroVector, FVector::ZeroVector);
    // 메시 단위를 월드 cm로 바꾸는 선체 배율을 읽습니다(0 배율은 아주 작은 값으로 막습니다).
    const FVector Scale = HullMesh->GetComponentScale().GetAbs().ComponentMax(FVector(KINDA_SMALL_NUMBER));
    // 메시 경계 크기를 월드 cm로 바꿉니다.
    const FVector SizeCm = MeshBox.GetSize() * Scale;
    // 전체 폰툰 수(좌우 2줄)를 계산합니다.
    const int32 Count = AutoPontoonRows * 2;
    // 물리 몸체의 질량(kg)을 계산합니다(에디터에서도 Mass 설정을 반영합니다). 읽지 못하면 1000kg으로 가정합니다.
    const double MassKg = HullMesh->CalculateMass() > 0.f ? HullMesh->CalculateMass() : 1000.0;
    // FFT 부력 설정의 물 밀도를 읽습니다.
    const double Density = IsValid(FFTBuoyancy) ? FFTBuoyancy->GetBuoyancySettings().WaterDensityKgPerM3 : 1000.0;
    // 정지 상태에서 모든 폰툰이 절반 잠길 때 질량을 떠받치는 반지름(m): Count x (2/3)πr³ x 밀도 = 질량.
    const double RadiusM = FMath::Pow(3.0 * MassKg / (2.0 * UE_DOUBLE_PI * Count * Density), 1.0 / 3.0);
    // 반지름을 cm로 바꾸고 플러그인 허용 범위(1~5000cm)로 제한합니다.
    const float RadiusCm = FMath::Clamp(float(RadiusM * 100.0), 1.f, 5000.f);
    // 폰툰 배치의 기준은 메시 경계 중심입니다(메시가 없으면 원점).
    const FVector CenterLocal = MeshBox.GetCenter();
    // 폰툰 중심 높이(메시 단위)는 선체 바닥에서 흘수선 높이만큼 위입니다.
    const double PontoonZLocal = MeshBox.Min.Z + SizeCm.Z * AutoWaterlineHeightRatio / Scale.Z;
    // 길이 방향으로 폰툰을 펼칠 전체 길이(cm)입니다.
    const double SpanXCm = SizeCm.X * AutoPontoonLengthRatio;
    // 좌우 줄의 중심선에서 떨어진 거리(cm)입니다.
    const double HalfYCm = SizeCm.Y * AutoPontoonWidthRatio * 0.5;
    // 길이 방향 줄마다 좌우 폰툰 두 개를 만듭니다.
    for (int32 Row = 0; Row < AutoPontoonRows; ++Row)
    // 시작 블록: 길이 방향 줄을 하나씩 만듭니다.
    {
        // 앞뒤로 같은 간격으로 놓습니다(cm).
        const double XCm = (-0.5 + double(Row) / double(AutoPontoonRows - 1)) * SpanXCm;
        // 좌현과 우현 폰툰을 만듭니다.
        for (const double Side : { -1.0, 1.0 })
        // 시작 블록: 좌우 폰툰을 하나씩 만듭니다.
        {
            // 새 폰툰을 준비합니다.
            FStarizonBuoyancyPontoon Pontoon;
            // 월드 cm 거리를 메시 단위로 바꿔 선체 기준 위치를 정합니다.
            Pontoon.LocalPosition = FVector(CenterLocal.X + XCm / Scale.X, CenterLocal.Y + Side * HalfYCm / Scale.Y, PontoonZLocal);
            // 반지름은 월드 cm입니다.
            Pontoon.RadiusCm = RadiusCm;
            // 목록에 더합니다.
            Result.Add(Pontoon);
        // 종료 블록: 좌우 폰툰을 하나씩 만듭니다.
        }
    // 종료 블록: 길이 방향 줄을 하나씩 만듭니다.
    }
    // 계산 근거를 로그로 남겨 값을 조절할 때 참고하게 합니다.
    UE_LOG(LogTemp, Log, TEXT("[StarizonBuoyancy] %s: hull pontoons %d, radius %.1f cm, mass %.0f kg, hull %.0f x %.0f x %.0f cm"),
        *GetName(), Result.Num(), RadiusCm, MassKg, SizeCm.X, SizeCm.Y, SizeCm.Z);
    // 계산한 목록을 돌려줍니다.
    return Result;
// 종료 블록: 자동 폰툰 계산 함수를 마칩니다.
}

// FFTBuoyancy 컴포넌트의 Pontoons 목록을 선체 기준 폰툰 8개로 채우는 에디터 버튼입니다.
void AShipBase::FillFFTPontoonsFromHull()
// 시작 블록: 선체 기준 폰툰 채우기 버튼 처리 함수를 정의합니다.
{
    // 부력 컴포넌트가 없으면 채울 곳이 없습니다.
    if (!IsValid(FFTBuoyancy))
    // 시작 블록: 부력 컴포넌트가 없는 경우를 처리합니다.
    {
        // 처리를 마칩니다.
        return;
    // 종료 블록: 부력 컴포넌트가 없는 경우를 처리합니다.
    }
    // 되돌리기(Ctrl+Z)와 저장 표시를 위해 컴포넌트 변경을 기록합니다.
    FFTBuoyancy->Modify();
    // 계산한 폰툰으로 컴포넌트 목록을 바꿉니다.
    FFTBuoyancy->SetPontoons(BuildAutoFFTPontoons());
// 종료 블록: 선체 기준 폰툰 채우기 버튼 처리 함수를 마칩니다.
}

// 월드의 FFT 바다 표면에 연결해 FFT 부력을 켭니다. 폰툰은 FFTBuoyancy 컴포넌트 목록을 그대로 씁니다.
bool AShipBase::SetupFFTBuoyancy()
// 시작 블록: FFT 부력 구성 함수를 정의합니다.
{
    // 부력 컴포넌트가 없으면 켤 수 없습니다.
    if (!IsValid(FFTBuoyancy))
    // 시작 블록: 부력 컴포넌트가 없는 경우를 처리합니다.
    {
        // 실패를 돌려줍니다.
        return false;
    // 종료 블록: 부력 컴포넌트가 없는 경우를 처리합니다.
    }
    // 이미 켜져 있으면 다시 구성하지 않습니다.
    if (FFTBuoyancy->IsBuoyancyEnabled())
    // 시작 블록: 이미 켜진 경우를 처리합니다.
    {
        // 성공을 돌려줍니다.
        return true;
    // 종료 블록: 이미 켜진 경우를 처리합니다.
    }
    // 배에서 가장 가까운 StarizonOcean 바다 표면을 찾습니다.
    AActor* Surface = WaterSurfaceQuery::FindStarizonSurface(GetWorld(), GetActorLocation());
    // 표면이 없으면 이 맵에서는 배가 뜨지 않으므로 오류로 알립니다.
    if (!Surface)
    // 시작 블록: 바다 표면이 없는 경우를 처리합니다.
    {
        // 마지막 시도에서만 오류 로그를 남깁니다.
        if (FFTSetupRetriesLeft <= 0)
        // 시작 블록: 마지막 시도의 오류 로그를 남깁니다.
        {
            // 맵에 StarizonOcean 바다 표면을 넣어야 한다고 알립니다.
            UE_LOG(LogTemp, Error, TEXT("[StarizonBuoyancy] %s: no StarizonOcean surface in this world. FFT buoyancy is off and the ship will not float. Place a StarizonOcean surface in the map."), *GetName());
        // 종료 블록: 마지막 시도의 오류 로그를 남깁니다.
        }
        // 실패를 돌려줍니다.
        return false;
    // 종료 블록: 바다 표면이 없는 경우를 처리합니다.
    }
    // 컴포넌트 목록의 폰툰이 절반 잠겼을 때 떠받치는 질량(kg)을 더해, 배 질량에 비해 너무 작으면 경고합니다.
    double SupportKg = 0.0;
    // 컴포넌트에 넣은 폰툰을 하나씩 더합니다.
    for (const FStarizonBuoyancyPontoon& Pontoon : FFTBuoyancy->GetPontoons())
    // 시작 블록: 폰툰별 부력을 더합니다.
    {
        // 반지름(m)으로 반구 부피 x 물 밀도를 더합니다.
        SupportKg += (2.0 / 3.0) * UE_DOUBLE_PI * FMath::Pow(Pontoon.RadiusCm / 100.0, 3.0) * FFTBuoyancy->GetBuoyancySettings().WaterDensityKgPerM3;
    // 종료 블록: 폰툰별 부력을 더합니다.
    }
    // 찾은 바다 표면을 부력의 수면 공급자로 지정합니다.
    FFTBuoyancy->SetSurfaceSource(Surface);
    // FFT 부력을 켭니다(물리 몸체가 아직 준비 전이면 실패하고 Tick에서 다시 시도합니다).
    const bool bEnabled = FFTBuoyancy->SetBuoyancyEnabled(true);
    // 성공하거나 마지막 시도일 때 결과를 로그로 남깁니다.
    if (bEnabled || FFTSetupRetriesLeft <= 0)
    // 시작 블록: 결과 로그를 남깁니다.
    {
        // 물리 몸체의 실제 질량을 읽습니다.
        const float MassKg = IsValid(HullMesh) ? HullMesh->CalculateMass() : 0.f;
        // 연결한 표면, 폰툰 수, 절반 잠김 지지 질량과 배 질량, 결과를 기록합니다.
        UE_LOG(LogTemp, Log, TEXT("[StarizonBuoyancy] %s: surface %s, pontoons %d, half-immersed support %.0f kg / mass %.0f kg -> %s"),
            *GetName(), *Surface->GetName(), FFTBuoyancy->GetPontoons().Num(), SupportKg, MassKg, bEnabled ? TEXT("enabled") : TEXT("rejected (HullMesh must simulate physics; check the Pontoons list)"));
        // 지지 질량이 배 질량의 절반도 안 되면 폰툰이 다 잠겨도 뜨지 못할 수 있다고 경고합니다.
        if (MassKg > 0.f && SupportKg < MassKg * 0.5)
        // 시작 블록: 폰툰이 너무 작은 경우를 경고합니다.
        {
            // 반지름을 키우거나 폰툰을 더하라고 알립니다.
            UE_LOG(LogTemp, Warning, TEXT("[StarizonBuoyancy] %s: pontoons are too small for the hull mass and the ship may sink. Enlarge Radius Cm, add pontoons, or press Fill FFT Pontoons From Hull."), *GetName());
        // 종료 블록: 폰툰이 너무 작은 경우를 경고합니다.
        }
    // 종료 블록: 결과 로그를 남깁니다.
    }
    // 켜졌는지 돌려줍니다.
    return bEnabled;
// 종료 블록: FFT 부력 구성 함수를 마칩니다.
}

// FFTBuoyancy 컴포넌트의 Pontoons 목록 끝에 폰툰 하나를 추가하는 에디터 버튼입니다.
void AShipBase::AddSingleFFTPontoon()
// 시작 블록: 폰툰 하나 추가 버튼 처리 함수를 정의합니다.
{
    // 부력 컴포넌트가 없으면 추가할 곳이 없습니다.
    if (!IsValid(FFTBuoyancy))
    // 시작 블록: 부력 컴포넌트가 없는 경우를 처리합니다.
    {
        // 처리를 마칩니다.
        return;
    // 종료 블록: 부력 컴포넌트가 없는 경우를 처리합니다.
    }
    // 선체 기준 계산값에서 흘수 높이와 반지름을 가져옵니다.
    const TArray<FStarizonBuoyancyPontoon> Auto = BuildAutoFFTPontoons();
    // 지금 컴포넌트에 있는 목록을 읽습니다.
    TArray<FStarizonBuoyancyPontoon> Pontoons = FFTBuoyancy->GetPontoons();
    // 플러그인 한도(32개)에 이미 닿았으면 더하지 않습니다.
    if (Pontoons.Num() >= 32 || Auto.IsEmpty())
    // 시작 블록: 더할 수 없는 경우를 처리합니다.
    {
        // 처리를 마칩니다.
        return;
    // 종료 블록: 더할 수 없는 경우를 처리합니다.
    }
    // 새 폰툰을 준비합니다.
    FStarizonBuoyancyPontoon Pontoon;
    // 선체 메시 중앙선(Y는 메시 중심)과 흘수 높이에 둡니다. X는 선체 중앙입니다.
    Pontoon.LocalPosition = FVector((Auto[0].LocalPosition.X + Auto.Last().LocalPosition.X) * 0.5, (Auto[0].LocalPosition.Y + Auto[1].LocalPosition.Y) * 0.5, Auto[0].LocalPosition.Z);
    // 반지름은 선체 기준 계산값과 같게 둡니다.
    Pontoon.RadiusCm = Auto[0].RadiusCm;
    // 목록 끝에 더합니다.
    Pontoons.Add(Pontoon);
    // 되돌리기(Ctrl+Z)와 저장 표시를 위해 컴포넌트 변경을 기록합니다.
    FFTBuoyancy->Modify();
    // 더한 목록을 컴포넌트에 넣습니다.
    FFTBuoyancy->SetPontoons(Pontoons);
// 종료 블록: 폰툰 하나 추가 버튼 처리 함수를 마칩니다.
}