// Fill out your copyright notice in the Description page of Project Settings.


#include "Ship/ShipBase.h"
#include "Engine/WindDirectionalSource.h"
#include "Components/WindDirectionalSourceComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Ship/CannonballProjectile.h"
#include "BuoyancyComponent.h"
#include "Ship/CombatComponent.h" // 6.2에서 만든 실제 경로에 맞게
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h" 

//AnchorCurve는 에디터에서 만들어야 하는 에셋이에요. 아직 없으면 
// 콘텐츠 브라우저에서 우클릭 → Miscellaneous → Curve → CurveFloat 선택해서 만들고, 
// 키를 (0, 0)과 (1, 1) 정도로 찍어두면 선형으로 동작

// Sets default values
AShipBase::AShipBase()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
    PrimaryActorTick.bCanEverTick = true;

    HullMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HullMesh"));
    RootComponent = HullMesh;

    SailMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SailMesh"));
    SailMesh->SetupAttachment(RootComponent);

    Buoyancy = CreateDefaultSubobject<UBuoyancyComponent>(TEXT("Buoyancy"));
    Combat = CreateDefaultSubobject<UCombatComponent>(TEXT("Combat"));

    LeftCannonPoint = CreateDefaultSubobject<USceneComponent>(TEXT("LeftCannonPoint"));
    LeftCannonPoint->SetupAttachment(RootComponent);

    RightCannonPoint = CreateDefaultSubobject<USceneComponent>(TEXT("RightCannonPoint"));
    RightCannonPoint->SetupAttachment(RootComponent);

    AnchorChainRoot = CreateDefaultSubobject<USceneComponent>(TEXT("AnchorChainRoot"));
    AnchorChainRoot->SetupAttachment(RootComponent);

}

// Called when the game starts or when spawned
void AShipBase::BeginPlay()
{
	
    Super::BeginPlay();

    TArray<AActor*> FoundWindActors;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), AWindDirectionalSource::StaticClass(), FoundWindActors);
    if (FoundWindActors.Num() > 0)
    {
        CachedWindDirectionActor = Cast<AWindDirectionalSource>(FoundWindActors[0]);
    }

    // FTimeline은 코드로 직접 바인딩해야 동작함 
    // (블루프린트 Timeline 노드가 대신 해주던 부분)
    if (AnchorCurve)
    {
        FOnTimelineFloat UpdateFunction;
        UpdateFunction.BindUFunction(this, FName("UpdateAnchorProgress"));
        AnchorTimeline.AddInterpFloat(AnchorCurve, UpdateFunction);
    }
	
}

// Called every frame
void AShipBase::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // 입력값(Target)을 실제 반영값(Current)으로 서서히 근접시킴
    // — 급조작 방지, InputInterpSpeed가 클수록 반응이 빠름
    CurrentSailPower = FMath::FInterpTo(CurrentSailPower, TargetSailPower, DeltaTime, InputInterpSpeed);
    CurrentTurnInput = FMath::FInterpTo(CurrentTurnInput, TargetTurnInput, DeltaTime, InputInterpSpeed);

    // FTimeline은 자동 재생되지 않으므로
    // 매 프레임 직접 갱신해줘야 닻 연출이 진행됨
    AnchorTimeline.TickTimeline(DeltaTime);

    // 돛이 펴져 있어야만 조향/추진 가능
    // (돛 접힌 상태에선 배가 반응 안 해야 자연스러움)
    if (CurrentSailPower > 0.f)
    {
        // Z축(Yaw) 방향 토크 적용 — CurrentTurnInput(-1~1)에 계수를 곱해 회전 각가속도로 변환
        // bAccelChange=true이므로 질량 무시, 값이 곧 도/초² 단위
        HullMesh->AddTorqueInDegrees(FVector(0.f, 0.f, CurrentTurnInput * TurnTorqueStrength), NAME_None, true);

        // 닻이 내려가 있으면(bIsAnchorUntied == false)
        // 전진은 막되, 조향(제자리 회전)은 허용
        if (bIsAnchorUntied)
        {
            // 바람 정렬도(순풍일수록 1에 가까움) × 바람 액터의 실제 Strength로 계산된 추진력
            const float WindMultiplier = ApplyWindModifier();
            // 배가 파도에 피칭/롤링해도 추진력은 항상 수평(Yaw만 반영)으로 적용
            const FRotator YawOnlyRotation(0.f, GetActorRotation().Yaw, 0.f);
            const FVector FlatForward = FRotationMatrix(YawOnlyRotation).GetUnitAxis(EAxis::X);
            // 전진 방향(뱃머리) × 돛 전개율 × 최대 추진력 × 바람 추진력 = 최종 추진력
            const FVector Force = FlatForward * CurrentSailPower * ForceMax * WindMultiplier;

            // 오프셋을 배의 로컬 좌표계 기준으로 변환 — 배가 기울어도 힘 적용 지점이 항상 선체 기준 아래를 가리키게 함
            const FVector LocalOffset = GetActorRotation().RotateVector(FVector(0.f, 0.f, ForceApplyOffsetZ));
            const FVector ForceLocation = HullMesh->GetComponentLocation() + LocalOffset;
            HullMesh->AddForceAtLocation(Force, ForceLocation);
        }
    }

    // 롤/피치를 원래(수평) 상태로 되돌리는 복원 토크 — 기울어진 각도에 비례해서 반대로 밀어줌
    FRotator CurrentRotation = GetActorRotation();
    const FVector RestoringTorque = FVector(-CurrentRotation.Roll, -CurrentRotation.Pitch, 0.f) * SelfRightingStrength;
    HullMesh->AddTorqueInDegrees(RestoringTorque, NAME_None, true);
    // 그래도 순간적으로 각도를 넘어서는 경우를 대비한 최종 안전장치 (하드 클램프)
    bool bNeedsClamp = false;

    if (FMath::Abs(CurrentRotation.Roll) > MaxTiltAngle)
    {
        CurrentRotation.Roll = FMath::Clamp(CurrentRotation.Roll, -MaxTiltAngle, MaxTiltAngle);
        bNeedsClamp = true;
    }

    if (FMath::Abs(CurrentRotation.Pitch) > MaxTiltAngle)
    {
        CurrentRotation.Pitch = FMath::Clamp(CurrentRotation.Pitch, -MaxTiltAngle, MaxTiltAngle);
        bNeedsClamp = true;
    }

    if (bNeedsClamp)
    {
        SetActorRotation(CurrentRotation);
        HullMesh->SetPhysicsAngularVelocityInDegrees(FVector(0.f, 0.f, HullMesh->GetPhysicsAngularVelocityInDegrees().Z));
    }

}

void AShipBase::ApplyDamage_Implementation(float DamageAmount)
{
    if (Combat)
    {
        Combat->ApplyDamage(DamageAmount);
    }
    if (Combat->CurrentHealth <= 0.f)
    {
        OnDestroyed_Implementation();
    }
}

void AShipBase::OnDestroyed_Implementation()
{
    // 침몰 연출/이펙트는 아직 미정 — 일단 최소한으로 조작 불가 상태 + 지연 소멸
    TargetSailPower = 0.f;
    CurrentSailPower = 0.f;      // 더 이상 조향/추진 안 되게
    SetActorEnableCollision(false);

    if (HullMesh)
    {
        HullMesh->SetSimulatePhysics(false); // 물리 시뮬레이션 정지
    }

    SetLifeSpan(5.f); // 5초 뒤 액터 소멸 — 나중에 침몰 애니메이션/이펙트로 교체
}

void AShipBase::SetSailPower(float NewTargetPower)
{
    // 0~1 범위로 클램프 — 0은 돛 완전히 접힘(추진력 없음), 1은 최대 돛 전개
	TargetSailPower = FMath::Clamp(NewTargetPower, 0.f, 1.f);
}

void AShipBase::Turn(float TurnInput)
{
    // -1~1 범위로 클램프 — 음수는 좌회전, 양수는 우회전 입력
	TargetTurnInput = FMath::Clamp(TurnInput, -1.f, 1.f);
}

float AShipBase::ApplyWindModifier()
{
    if (!CachedWindDirectionActor || !SailMesh)
    {
        return 0.f; // 바람 액터가 없으면 추진력 없음
    }

    const FRotator WindRotation = CachedWindDirectionActor->GetActorRotation();
    const FRotator MastRotation = SailMesh->GetSocketRotation(MastSocketName);

    // Roll/Yaw 차이 중 더 정렬에 가까운 쪽을 채택
    const float RollDiff = FMath::Abs(FMath::Abs(WindRotation.Roll - MastRotation.Roll) - 180.f);
    const float YawDiff = FMath::Abs(WindRotation.Yaw - MastRotation.Yaw);
    const float BestDiff = FMath::Min(RollDiff, YawDiff);

    // 각도 차이(0~180)를 정렬도(1=순풍, 0=역풍)로 변환
    const float AlignmentFactor = 1.f - FMath::Clamp(BestDiff / 180.f, 0.f, 1.f);

    // 바람 액터의 실제 세기를 정렬도만큼만 반영
    const float WindStrength = CachedWindDirectionActor->GetComponent()->Strength;

    return WindStrength * AlignmentFactor;
}

void AShipBase::FireCannonLeft(FRotator AimOffset)
{
    if (!CanFireLeft() || !ProjectileClass || !LeftCannonPoint || !GetWorld())
    {
        return;
    }

    const FVector SpawnLocation = LeftCannonPoint->GetComponentLocation();
    const FRotator SpawnRotation = LeftCannonPoint->GetComponentRotation() + AimOffset;

    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = this;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    GetWorld()->SpawnActor<ACannonballProjectile>(ProjectileClass, SpawnLocation, SpawnRotation, SpawnParams);
    LastFireTimeLeft = GetWorld()->GetRealTimeSeconds();
}

void AShipBase::FireCannonRight(FRotator AimOffset)
{
    if (!CanFireRight() || !ProjectileClass || !RightCannonPoint || !GetWorld())
    {
        return;
    }

    const FVector SpawnLocation = RightCannonPoint->GetComponentLocation();
    const FRotator SpawnRotation = RightCannonPoint->GetComponentRotation() + AimOffset;

    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = this;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    GetWorld()->SpawnActor<ACannonballProjectile>(ProjectileClass, SpawnLocation, SpawnRotation, SpawnParams);
    LastFireTimeRight = GetWorld()->GetRealTimeSeconds();
}

bool AShipBase::CanFireLeft() const
{
    if (!GetWorld())
    {
        return false;
    }
    return GetWorld()->GetRealTimeSeconds() - LastFireTimeLeft >= ReloadTime;
}

bool AShipBase::CanFireRight() const
{
    if (!GetWorld())
    {
        return false;
    }
    return GetWorld()->GetRealTimeSeconds() - LastFireTimeRight >= ReloadTime;
}

void AShipBase::DropAnchor()
{

    // 이미 내려가 있거나 커브 에셋이 없으면 무시
    if (bIsAnchorLowered || !AnchorCurve)
    {
        return;
    }

    bIsAnchorLowered = true;
    bIsAnchorUntied = false; // 전진 게이팅 — Tick()에서 이 값 보고 Force 적용 여부 판단

    AnchorTimeline.PlayFromStart(); // 0 → 1 방향 재생 (하강)
}

void AShipBase::RaiseAnchor()
{
    // 안 내려가 있거나 커브 에셋이 없으면 무시
    if (!bIsAnchorLowered || !AnchorCurve)
    {
        return;
    }

    bIsAnchorLowered = false;
    bIsAnchorUntied = true; // 다시 전진 가능

    AnchorTimeline.Reverse(); // 현재 위치에서 거꾸로 재생 (상승)

}

void AShipBase::UpdateAnchorProgress(float Value)
{
    if (!AnchorChainRoot)
    {
        return;
    }

    // Value는 0(닻 올라감)~1(닻 완전히 내려감) — 이 값에 맞춰 체인 루트를 Z축으로 이동
    constexpr float AnchorDropDepth = 800.f; // 임시값: 실제 배 크기/수심 보고 조정 필요

    FVector NewLocation = AnchorChainRoot->GetRelativeLocation();
    NewLocation.Z = FMath::Lerp(0.f, -AnchorDropDepth, Value);
    AnchorChainRoot->SetRelativeLocation(NewLocation);

}


