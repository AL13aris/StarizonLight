// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Components/TimelineComponent.h"
#include "Damageable.h"
#include "ShipBase.generated.h"

class UStaticMeshComponent;
class USkeletalMeshComponent;
class UBuoyancyComponent;
class UCombatComponent;
class USceneComponent;
class ACannonballProjectile;
class UCurveFloat;
class AWindDirectionalSource;

UCLASS()
class GAMECAPSTONE_API AShipBase : public APawn, public IDamageable
{
	GENERATED_BODY()

public:
	// Sets default values for this pawn's properties
	AShipBase();

protected:
	// 힌트: 여기서 Sail/Turn 보간 + AnchorTimeline.TickTimeline + Force/Torque 적용까지 처리 
	// (자식은 Super::Tick 호출 후 자기 것 추가)
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	

	// ---- IDamageable ----
	virtual void ApplyDamage_Implementation(float DamageAmount) override;
	virtual void OnDestroyed_Implementation() override;


    // ================= Components =================
protected:
    UPROPERTY(VisibleAnywhere, Category = "Ship")
    UStaticMeshComponent* HullMesh; // 배 몸체 — 루트, 물리(부력/힘/토크) 적용 대상

    UPROPERTY(VisibleAnywhere, Category = "Ship")
    USkeletalMeshComponent* SailMesh; // 돛대(SK_Mast) — 바람 정렬 판정용

    UPROPERTY(VisibleAnywhere, Category = "Ship")
    UBuoyancyComponent* Buoyancy;

    UPROPERTY(VisibleAnywhere, Category = "Combat")
    UCombatComponent* Combat;

    UPROPERTY(VisibleAnywhere, Category = "Combat")
    USceneComponent* LeftCannonPoint;

    UPROPERTY(VisibleAnywhere, Category = "Combat")
    USceneComponent* RightCannonPoint;

    UPROPERTY(VisibleAnywhere, Category = "Anchor")
    USceneComponent* AnchorChainRoot;

    // ================= Sail / Movement =================
public:
    void SetSailPower(float NewTargetPower);
    void Turn(float TurnInput);
    float ApplyWindModifier();

protected:
    UPROPERTY(EditDefaultsOnly, Category = "Movement")
    float InputInterpSpeed = 3.0f;

    float TargetSailPower = 0.f;
    float CurrentSailPower = 0.f;
    float TargetTurnInput = 0.f;
    float CurrentTurnInput = 0.f;

    UPROPERTY(EditDefaultsOnly, Category = "Movement")
    float ForceMax = 0.f;

    UPROPERTY(EditDefaultsOnly, Category = "Movement")
    float ForceApplyOffsetZ = -200.f; // 힘 적용 지점의 Z 오프셋 — 음수일수록 아래에 걸림
    
    UPROPERTY(EditDefaultsOnly, Category = "Movement")
    float TurnTorqueStrength = 10.f; // 조향 토크 계수 (bAccelChange=true라 각가속도 도/초²로 직접 작용)

    UPROPERTY(EditDefaultsOnly, Category = "Movement")
    float MaxTiltAngle = 20.f; // 롤/피치 최대 허용 각도(도) — 넘으면 강제로 되돌림

    UPROPERTY(EditDefaultsOnly, Category = "Movement")
    float SelfRightingStrength = 5.f; // 기울어진 각도에 비례해 원위치로 되돌리는 힘의 세기

    UPROPERTY(EditAnywhere, Category = "Wind")
    FName MastSocketName;

    AWindDirectionalSource* CachedWindDirectionActor = nullptr;

    // ================= Combat / Cannons =================
public:
    void FireCannonLeft(FRotator AimOffset = FRotator::ZeroRotator);
    void FireCannonRight(FRotator AimOffset = FRotator::ZeroRotator);

protected:
    UPROPERTY(EditDefaultsOnly, Category = "Combat")
    float ReloadTime = 3.0f;

    // 함포 발사 위치들 — 좌/우 기준점(LeftCannonPoint/RightCannonPoint)에서 배의 앞뒤축 기준 로컬 오프셋.
    // 목록의 각 위치에서 포탄이 1발씩 나감 (브로드사이드). 비어 있으면 기준점에서 1발.
    // 예: 뱃머리~배꼬리 5문 → { (400,0,0),(200,0,0),(0,0,0),(-200,0,0),(-400,0,0) }
    UPROPERTY(EditDefaultsOnly, Category = "Combat")
    TArray<FVector> CannonMuzzleOffsets;

    // 명중률(UCombatComponent::CalculateHitChance) 계산용 조준 트레이스 최대 사거리(cm). 목표 못 맞히면 이 거리로 간주
    UPROPERTY(EditDefaultsOnly, Category = "Combat")
    float MaxCannonRange = 40000.f;

    // 명중률 0%일 때의 탄퍼짐 반각(도). 명중률이 높을수록 이 값에 비례해 좁아짐 (100%면 0)
    UPROPERTY(EditDefaultsOnly, Category = "Combat")
    float MaxSpreadHalfAngleDegrees = 7.f;

    float LastFireTimeLeft = -100.f;
    float LastFireTimeRight = -100.f;

    bool CanFireLeft() const;
    bool CanFireRight() const;

    // 지정 기준점에서 ShotsPerVolley발을 부채꼴로 스폰
    void SpawnVolley(class USceneComponent* MuzzlePoint, FRotator AimOffset);

    UPROPERTY(EditDefaultsOnly, Category = "Combat")
    TSubclassOf<ACannonballProjectile> ProjectileClass;

    // ================= Anchor =================
public:
    void DropAnchor();
    void RaiseAnchor();

protected:
    bool bIsAnchorLowered = false;
    bool bIsAnchorUntied = true;

    UPROPERTY(EditDefaultsOnly, Category = "Anchor")
    UCurveFloat* AnchorCurve;

    FTimeline AnchorTimeline;

    UFUNCTION()
    void UpdateAnchorProgress(float Value);
};

