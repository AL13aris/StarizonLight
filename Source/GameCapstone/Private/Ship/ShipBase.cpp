// Fill out your copyright notice in the Description page of Project Settings.


#include "Ship/ShipBase.h"
#include "Engine/WindDirectionalSource.h"
#include "Components/WindDirectionalSourceComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Ship/CannonballProjectile.h"
#include "BuoyancyComponent.h"
#include "Ship/CombatComponent.h" // 6.2에서 만든 실제 경로에 맞게
#include "SystemManager/StarizonGameInstance.h" // 전투 레벨(명중률 보너스)
#include "Engine/World.h"
#include "CollisionQueryParams.h"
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

    // 기본 브로드사이드 5문 (뱃머리~배꼬리). BP에서 배 크기에 맞게 조정.
    CannonMuzzleOffsets = {
        FVector(400.f, 0.f, 0.f),
        FVector(200.f, 0.f, 0.f),
        FVector(0.f,   0.f, 0.f),
        FVector(-200.f, 0.f, 0.f),
        FVector(-400.f, 0.f, 0.f)
    };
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

void AShipBase::SpawnVolley(USceneComponent* MuzzlePoint, FRotator AimOffset)
{
    const FVector MuzzleLocation = MuzzlePoint->GetComponentLocation();
    const FRotator FireRotation = MuzzlePoint->GetComponentRotation() + AimOffset;
    const FVector FireDir = FireRotation.Vector();

    // ── 명중률 → 탄퍼짐 반각 ──────────────────────────────
    // 조준 방향으로 트레이스해 목표까지 거리 추정 → CalculateHitChance(거리) + 전투레벨 보너스
    float HitChance = 60.f;
    if (Combat && GetWorld())
    {
        FHitResult AimHit;
        FCollisionQueryParams Q;
        Q.AddIgnoredActor(this);
        const bool bHit = GetWorld()->LineTraceSingleByChannel(
            AimHit, MuzzleLocation, MuzzleLocation + FireDir * MaxCannonRange, ECC_Visibility, Q);
        const float AimDistCm = bHit ? AimHit.Distance : MaxCannonRange;

        HitChance = Combat->CalculateHitChance(AimDistCm / 100.f); // 미터 단위로 전달
        if (const UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>())
        {
            HitChance += Combat->GetAccuracyBonus(GI->GetCombatLevel());
        }
        HitChance = FMath::Clamp(HitChance, 0.f, 100.f);
    }

    const float SpreadHalfAngleDeg = MaxSpreadHalfAngleDegrees * (1.f - HitChance / 100.f);
    const float SpreadHalfAngleRad = FMath::DegreesToRadians(SpreadHalfAngleDeg);

    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = this;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    TArray<AActor*> VolleyBalls;
    auto SpawnOneShot = [&](const FVector& Loc)
    {
        // 명중률 반영 — 발사 방향을 반각 이내로 랜덤 편향
        const FVector ShotDir = (SpreadHalfAngleRad > KINDA_SMALL_NUMBER)
            ? FMath::VRandCone(FireDir, SpreadHalfAngleRad)
            : FireDir;
        if (AActor* Ball = GetWorld()->SpawnActor<ACannonballProjectile>(ProjectileClass, Loc, ShotDir.Rotation(), SpawnParams))
        {
            VolleyBalls.Add(Ball);
        }
    };

    if (CannonMuzzleOffsets.Num() == 0)
    {
        SpawnOneShot(MuzzleLocation);
    }
    else
    {
        // 오프셋은 배의 앞뒤축 기준(로컬)
        for (const FVector& LocalOffset : CannonMuzzleOffsets)
        {
            SpawnOneShot(MuzzleLocation + GetActorTransform().TransformVector(LocalOffset));
        }
    }

    // 같은 일제사격 포탄끼리는 충돌 무시 — 총구 근처에서 서로 부딪혀 터지거나 궤도가 튀는 것 방지
    for (AActor* A : VolleyBalls)
    {
        UPrimitiveComponent* APrim = A ? Cast<UPrimitiveComponent>(A->GetRootComponent()) : nullptr;
        if (!APrim) continue;
        for (AActor* Other : VolleyBalls)
        {
            if (Other && Other != A)
            {
                APrim->IgnoreActorWhenMoving(Other, true);
            }
        }
    }

    // [진단 — 검증 후 제거]
    UE_LOG(LogTemp, Warning, TEXT("[SpawnVolley] %d발 | 명중률=%.0f%% → 탄퍼짐 반각=%.1f도"),
        FMath::Max(1, CannonMuzzleOffsets.Num()), HitChance, SpreadHalfAngleDeg);
}

void AShipBase::FireCannonLeft(FRotator AimOffset)
{
    // [진단 — 검증 후 원래 한 줄 조건으로 되돌릴 것]
    if (!CanFireLeft())   { UE_LOG(LogTemp, Warning, TEXT("[FireCannonLeft] 재장전 중 (ReloadTime=%.1f)"), ReloadTime); return; }
    if (!ProjectileClass) { UE_LOG(LogTemp, Warning, TEXT("[FireCannonLeft] ProjectileClass NULL — BP Combat 카테고리 확인")); return; }
    if (!LeftCannonPoint) { UE_LOG(LogTemp, Warning, TEXT("[FireCannonLeft] LeftCannonPoint NULL")); return; }
    if (!GetWorld())      { return; }

    SpawnVolley(LeftCannonPoint, AimOffset);
    LastFireTimeLeft = GetWorld()->GetRealTimeSeconds();
}

void AShipBase::FireCannonRight(FRotator AimOffset)
{
    // [진단 — 검증 후 원래 한 줄 조건으로 되돌릴 것]
    if (!CanFireRight())   { UE_LOG(LogTemp, Warning, TEXT("[FireCannonRight] 재장전 중 (ReloadTime=%.1f)"), ReloadTime); return; }
    if (!ProjectileClass)  { UE_LOG(LogTemp, Warning, TEXT("[FireCannonRight] ProjectileClass NULL — BP Combat 카테고리 확인")); return; }
    if (!RightCannonPoint) { UE_LOG(LogTemp, Warning, TEXT("[FireCannonRight] RightCannonPoint NULL")); return; }
    if (!GetWorld())       { return; }

    SpawnVolley(RightCannonPoint, AimOffset);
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


