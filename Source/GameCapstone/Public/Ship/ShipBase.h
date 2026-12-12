// 프로젝트 설정의 설명 페이지에 저작권 정보를 작성합니다.

// 같은 헤더가 여러 번 포함되어도 선언을 한 번만 읽게 합니다.
#pragma once

// CoreMinimal.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "CoreMinimal.h"
// GameFramework/Pawn.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "GameFramework/Pawn.h"
// Components/TimelineComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Components/TimelineComponent.h"
// Damageable.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Damageable.h"
// FFT 전용 부력 컴포넌트와 폰툰 구조체(FStarizonBuoyancyPontoon)를 속성으로 쓰기 위해 포함합니다.
#include "Buoyancy/StarizonBuoyancyComponent.h"
// 언리얼 헤더 도구가 생성한 ShipBase 리플렉션 선언을 포함합니다.
#include "ShipBase.generated.h"

// UStaticMeshComponent 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class UStaticMeshComponent;
// USkeletalMeshComponent 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class USkeletalMeshComponent;
// UCombatComponent 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class UCombatComponent;
// USceneComponent 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class USceneComponent;
// ACannonballProjectile 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class ACannonballProjectile;
// UCurveFloat 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class UCurveFloat;
// AWindDirectionalSource 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class AWindDirectionalSource;
// 이펙트 슬롯(Cascade·Niagara 공통 부모) 포인터를 선언할 수 있도록 형식을 미리 알립니다.
class UFXSystemAsset;
// 사운드 슬롯 포인터를 선언할 수 있도록 형식을 미리 알립니다.
class USoundBase;
// 사운드 감쇠 설정 포인터를 선언할 수 있도록 형식을 미리 알립니다.
class USoundAttenuation;

// 아래 class GAMECAPSTONE_API AShipBase : public APawn, public IDamageable 형식을 언리얼 클래스 정보에 등록합니다.
UCLASS()
// 부력·돛 추진·함포·닻을 공유하는 함선 기반 폰 클래스를 선언합니다.
class GAMECAPSTONE_API AShipBase : public APawn, public IDamageable
// 시작 블록: 부력·돛 추진·함포·닻을 공유하는 함선 기반 폰 클래스를 선언합니다.
{
	// 현재 클래스의 리플렉션과 생성에 필요한 언리얼 생성 코드를 삽입합니다.
	GENERATED_BODY()

// 외부 호출부가 사용할 함수와 상태의 공개 범위를 시작합니다.
public:
	// 함선 폰의 기본 구성과 값을 초기화합니다.
	AShipBase();

// 파생 클래스에서 사용할 구성 요소와 내부 처리의 보호 범위를 시작합니다.
protected:
	// 힌트: 여기서 Sail/Turn 보간 + AnchorTimeline.TickTimeline + Force/Torque 적용까지 처리
	// (자식은 Super::Tick 호출 후 자기 것 추가)
	// 게임 시작 또는 생성 시 초기화하는 함수입니다.
	virtual void BeginPlay() override;
    // 블루프린트 시작 이벤트 전에 체력 소진과 필수 정지를 연결합니다.
    virtual void PostInitializeComponents() override;
    // 월드에서 빠질 때 아직 나가지 않은 시차 포문 예약을 정리합니다.
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    // 사망 시 선체의 필수 정지를 한 번만 수행합니다.
    void HandleCombatDeath();
    // 월드의 FFT 바다 표면을 찾아 FFT 전용 부력을 켭니다. 폰툰은 FFTBuoyancy 컴포넌트의 Pontoons 목록을 그대로 씁니다. 켜지면 true를 돌려줍니다.
    bool SetupFFTBuoyancy();
    // 선체 메시 경계와 질량으로 폰툰 8개(좌우 2줄 x 길이 방향 4개)를 계산합니다.
    TArray<FStarizonBuoyancyPontoon> BuildAutoFFTPontoons() const;
    // FFTBuoyancy 컴포넌트의 Pontoons 목록을 선체 크기·질량으로 계산한 8개로 채우는 에디터 버튼입니다. 채운 뒤 컴포넌트 목록에서 하나씩 고치면 됩니다.
    UFUNCTION(CallInEditor, Category = "Buoyancy|FFT")
    // 선체 기준 폰툰으로 부력 컴포넌트 목록을 채웁니다.
    void FillFFTPontoonsFromHull();
    // FFTBuoyancy 컴포넌트의 Pontoons 목록 끝에 폰툰 하나를 선체 중앙선의 흘수 높이에 추가하는 에디터 버튼입니다. 추가한 뒤 위치를 옮기면 됩니다.
    UFUNCTION(CallInEditor, Category = "Buoyancy|FFT")
    // 폰툰 하나를 부력 컴포넌트 목록에 추가합니다.
    void AddSingleFFTPontoon();
    // FFT 부력 켜기에 실패했을 때 Tick에서 다시 시도할 남은 횟수입니다.
    int32 FFTSetupRetriesLeft = 0;
    // 필수 정지 뒤 파생 함선의 조준 표시 등을 정리하는 네이티브 확장 지점입니다.
    virtual void OnShipDisabled();
    // 파괴 정지를 이미 처리했는지 기록하여 반복 부모 호출도 무시합니다.
    bool bHasProcessedDestruction = false;

// 외부 호출부가 사용할 함수와 상태의 공개 범위를 시작합니다.
public:
	// 매 프레임 호출되는 갱신 함수입니다.
	virtual void Tick(float DeltaTime) override;



	// ── 피해 처리 인터페이스 구현 ──
	virtual void ApplyDamage_Implementation(float DamageAmount) override;
	// 파괴된 함선의 조작과 충돌을 끄고 소멸을 예약하는 처리 함수를 선언합니다.
	virtual void OnDestroyed_Implementation() override;

    // 함선의 파괴 상태를 블루프린트에도 공개합니다.
    UFUNCTION(BlueprintPure, Category = "Combat")
    // 체력 소진이나 액터 제거가 시작된 함선인지 확인합니다.
    bool IsShipDestroyed() const;


// ── 구성 요소 ──
protected:
    // 부력과 추진력·토크를 받는 루트 선체 메시를 편집기에서 확인할 수 있게 노출합니다.
    UPROPERTY(VisibleAnywhere, Category = "Ship")
    // 배 몸체 — 루트, 물리(부력/힘/토크) 적용 대상
    UStaticMeshComponent* HullMesh;

    // 돛 방향을 판정하는 스켈레탈 메시를 편집기에서 확인할 수 있게 노출합니다.
    UPROPERTY(VisibleAnywhere, Category = "Ship")
    // 돛대(SK_Mast) — 바람 정렬 판정용
    USkeletalMeshComponent* SailMesh;

    // FFT 파도로 부력을 계산하는 컴포넌트를 편집기에서 확인할 수 있게 노출합니다(Water 부력 대신 씁니다).
    UPROPERTY(VisibleAnywhere, Category = "Ship")
    // FFT 전용 부력 컴포넌트를 보관할 변수를 선언합니다.
    UStarizonBuoyancyComponent* FFTBuoyancy;

    // 내구도와 명중률을 관리하는 전투 컴포넌트를 편집기에서 확인할 수 있게 노출합니다.
    UPROPERTY(VisibleAnywhere, Category = "Combat")
    // 내구도와 명중률을 관리하는 전투 컴포넌트를 보관할 변수를 선언합니다.
    UCombatComponent* Combat;

    // 좌현 함포 발사 기준점을 편집기에서 확인할 수 있게 노출합니다.
    UPROPERTY(VisibleAnywhere, Category = "Combat")
    // 좌현 함포 발사 기준점을 보관할 변수를 선언합니다.
    USceneComponent* LeftCannonPoint;

    // 우현 함포 발사 기준점을 편집기에서 확인할 수 있게 노출합니다.
    UPROPERTY(VisibleAnywhere, Category = "Combat")
    // 우현 함포 발사 기준점을 보관할 변수를 선언합니다.
    USceneComponent* RightCannonPoint;

    // 닻 사슬 연출을 이동시킬 기준점을 편집기에서 확인할 수 있게 노출합니다.
    UPROPERTY(VisibleAnywhere, Category = "Anchor")
    // 닻 사슬 연출을 이동시킬 기준점을 보관할 변수를 선언합니다.
    USceneComponent* AnchorChainRoot;

// ── 돛과 이동 ──
public:
    // 돛 출력 목표를 허용 범위 안으로 지정하는 처리 함수를 선언합니다.
    void SetSailPower(float NewTargetPower);
    // 보간된 돛 전개율이며 0은 접힘, 1은 완전 전개입니다. 돛 애니메이션 블루프린트가 읽습니다.
    UFUNCTION(BlueprintPure, Category = "Ship|Sail")
    // 돛 애니메이션에 사용할 보간된 전개율 조회 함수를 정의합니다.
    float GetCurrentSailPower() const { return CurrentSailPower; }

    // 좌우 조향 입력을 허용 범위 안으로 지정하는 처리 함수를 선언합니다.
    void Turn(float TurnInput);
    // 바람 세기 비율 × 방향 효과(0~약 1.5)로 추진 보정을 구하며 파생 함선이 재정의할 수 있습니다.
    virtual float ApplyWindModifier();
    // 선체의 수평 전진 속도(cm/s)를 반환하며 후진 중이면 음수입니다.
    UFUNCTION(BlueprintPure, Category = "Ship|Sail")
    // 최고 속도 상한과 AI 속도 조절이 같은 값을 쓰도록 공개합니다.
    float GetForwardSpeed() const;
    // 설정된 최고 속도(cm/s)를 반환합니다.
    float GetMaxSpeed() const { return MaxSpeed; }

// 파생 클래스에서 사용할 구성 요소와 내부 처리의 보호 범위를 시작합니다.
protected:
    // 돛과 조향이 목표 입력을 따라가는 보간 속도를 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Movement")
    // 돛과 조향이 목표 입력을 따라가는 보간 속도를 계산해 보관합니다.
    float InputInterpSpeed = 3.0f;

    // 돛 전개 목표값을 계산해 보관합니다.
    float TargetSailPower = 0.f;
    // 현재 적용 중인 돛 출력 또는 전개율을 계산해 보관합니다.
    float CurrentSailPower = 0.f;
    // 좌우 조향 목표 입력을 계산해 보관합니다.
    float TargetTurnInput = 0.f;
    // 현재 적용 중인 좌우 조향 입력을 계산해 보관합니다.
    float CurrentTurnInput = 0.f;

    // 돛 추진의 최대 힘 계수를 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Movement")
    // 돛 추진의 최대 힘 계수를 계산해 보관합니다.
    float ForceMax = 0.f;

    // 선체 무게중심 대비 추진력 적용 높이를 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Movement")
    // 힘 적용 지점의 Z 오프셋 — 음수일수록 아래에 걸림
    float ForceApplyOffsetZ = -200.f;

    // 조향 토크의 크기 계수를 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Movement")
    // 조향 토크 계수 (bAccelChange=true라 각가속도 도/초²로 직접 작용)
    float TurnTorqueStrength = 10.f;

    // 선체 롤·피치의 최대 허용 기울기를 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Movement")
    // 롤/피치 최대 허용 각도(도) — 넘으면 강제로 되돌림
    float MaxTiltAngle = 20.f;

    // 기울어진 선체를 수평으로 복원하는 토크 계수를 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Movement")
    // 기울어진 각도에 비례해 원위치로 되돌리는 힘의 세기
    float SelfRightingStrength = 5.f;

    // 수평 전진 속도 상한(cm/s)이며 상한의 90퍼센트부터 추진력을 줄여 상한에서 0이 됩니다.
    UPROPERTY(EditDefaultsOnly, Category = "Movement", meta = (ClampMin = "0.0", Units = "cm/s", ToolTip = "0이면 상한 없음. 상한의 90%부터 추진을 줄이기 시작해 상한에서 추진이 0이 됩니다."))
    // 초속 15미터(시속 54킬로미터)를 초기 시험값으로 사용합니다.
    float MaxSpeed = 1500.f;

    // 바람 액터 Strength를 이 값으로 나눠 세기 비율로 바꿉니다(기준 세기에서 비율 1).
    UPROPERTY(EditDefaultsOnly, Category = "Wind", meta = (ClampMin = "0.01"))
    // 현재 맵의 바람 세기 10을 기준으로 합니다.
    float ReferenceWindStrength = 10.f;

    // 세기 비율의 최대값이며 기준보다 센 바람의 가속을 제한합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Wind", meta = (ClampMin = "0.0"))
    // 기준 세기의 1.5배까지만 반영합니다.
    float MaxWindStrengthRatio = 1.5f;

    // 역풍(정렬도 0)에서도 남는 방향 효과이며 순풍(정렬도 1)에서는 1입니다.
    UPROPERTY(EditDefaultsOnly, Category = "Wind", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    // 역풍에서도 순풍 추진의 30퍼센트를 유지합니다.
    float MinWindAlignment = 0.3f;

    // 바람 정렬을 비교할 돛대 소켓 이름을 편집기에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditAnywhere, Category = "Wind")
    // 바람 정렬을 비교할 돛대 소켓 이름을 보관할 변수를 선언합니다.
    FName MastSocketName;

    // 추진 계산에 재사용할 풍향 액터를 계산해 보관합니다.
    AWindDirectionalSource* CachedWindDirectionActor = nullptr;

// ── 전투와 함포 ──
public:
    // 재장전 상태를 확인하여 좌현 함포를 발사하는 처리 함수를 선언합니다.
    void FireCannonLeft(FRotator AimOffset = FRotator::ZeroRotator);
    // 재장전 상태를 확인하여 우현 함포를 발사하는 처리 함수를 선언합니다.
    void FireCannonRight(FRotator AimOffset = FRotator::ZeroRotator);

// 파생 클래스에서 사용할 구성 요소와 내부 처리의 보호 범위를 시작합니다.
protected:
    // 같은 현측 함포의 재장전 시간을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Combat")
    // 같은 현측 함포의 재장전 시간을 계산해 보관합니다.
    float ReloadTime = 3.0f;

    // 함포 발사 위치들 — 좌/우 기준점(LeftCannonPoint/RightCannonPoint)에서 배의 앞뒤축 기준 로컬 오프셋.
    // 목록의 각 위치에서 포탄이 1발씩 나감 (브로드사이드). 비어 있으면 기준점에서 1발.
    // 예: 뱃머리~배꼬리 5문 → { (400,0,0),(200,0,0),(0,0,0),(-200,0,0),(-400,0,0) }
    UPROPERTY(EditDefaultsOnly, Category = "Combat")
    // 현측 발사 기준점에서 각 포문까지의 배 로컬 오프셋 목록을 보관할 변수를 선언합니다.
    TArray<FVector> CannonMuzzleOffsets;

    // 명중률(UCombatComponent::CalculateHitChance) 계산용 조준 트레이스 최대 사거리(cm). 목표 못 맞히면 이 거리로 간주
    UPROPERTY(EditDefaultsOnly, Category = "Combat")
    // 명중률 계산용 조준 추적의 최대 거리를 계산해 보관합니다.
    float MaxCannonRange = 40000.f;

    // 명중률 0%일 때의 탄퍼짐 반각(도). 명중률이 높을수록 이 값에 비례해 좁아짐 (100%면 0)
    UPROPERTY(EditDefaultsOnly, Category = "Combat")
    // 명중률이 0일 때 적용할 최대 탄퍼짐 반각을 계산해 보관합니다.
    float MaxSpreadHalfAngleDegrees = 7.f;

    // 참이면 일제사격의 포문들이 동시에 나가지 않고 짧은 시차를 두고 차례로 발사하며, 발마다 포연·발사음을 냅니다.
    UPROPERTY(EditDefaultsOnly, Category = "Combat|Volley")
    // 일제사격 시차 발사 사용 여부를 보관합니다.
    bool bStaggerVolley = true;

    // 시차 발사에서 앞 포문과 다음 포문 사이의 기본 간격(초)을 노출합니다. 첫 발은 항상 즉시 나갑니다.
    UPROPERTY(EditDefaultsOnly, Category = "Combat|Volley", meta = (ClampMin = "0.0", Units = "s", EditCondition = "bStaggerVolley"))
    // 포문 사이 기본 발사 간격을 보관합니다.
    float VolleyShotInterval = 0.08f;

    // 시차 발사의 각 포문 지연에 더하는 무작위 ±흔들림(초)을 노출합니다. 결과 지연이 음수면 0으로 맞춥니다.
    UPROPERTY(EditDefaultsOnly, Category = "Combat|Volley", meta = (ClampMin = "0.0", Units = "s", EditCondition = "bStaggerVolley"))
    // 포문별 지연의 무작위 흔들림 폭을 보관합니다.
    float VolleyShotJitter = 0.03f;

    // 아직 발사되지 않은 시차 포문의 예약 타이머 목록을 보관합니다.
    TArray<FTimerHandle> PendingVolleyShotTimers;
    // 아직 발사되지 않은 시차 포문 예약을 모두 취소합니다(이미 날아간 포탄은 유지).
    void CancelPendingVolleyShots();
    // 시차 발사 한 발을 현재 선체 위치 기준으로 생성하고 포연·발사음을 냅니다.
    void FireVolleyShot(class USceneComponent* MuzzlePoint, const FVector& LocalOffset, const FVector& FireDir, const FRotator& FireRotation, float SpreadHalfAngleRad, TArray<TWeakObjectPtr<AActor>>& VolleyBalls);

    // 마지막 좌현 발사의 실제 시간을 계산해 보관합니다.
    float LastFireTimeLeft = -100.f;
    // 마지막 우현 발사의 실제 시간을 계산해 보관합니다.
    float LastFireTimeRight = -100.f;

    // 좌현 함포의 재장전 완료 여부 조회 함수를 선언합니다.
    bool CanFireLeft() const;
    // 우현 함포의 재장전 완료 여부 조회 함수를 선언합니다.
    bool CanFireRight() const;

    // 포문 오프셋마다 한 발씩 생성하며, 오프셋이 없으면 기준점에서 한 발 생성합니다.
    void SpawnVolley(class USceneComponent* MuzzlePoint, FRotator AimOffset);
    // 거리별 명중률과 전투 레벨로 일제사격 탄퍼짐 반각을 구하는 처리 함수를 선언합니다.
    float GetVolleySpreadHalfAngle(const FVector& MuzzleLocation, const FVector& FireDir) const;
    // 함선 종류에 맞는 추가 명중률을 제공하며 공통 함선은 플레이어 레벨을 읽지 않습니다.
    virtual float GetShipAccuracyBonus() const;
    // 함선 종류별 명중률 배수이며 공통·플레이어 함선은 1로 기존 명중률을 그대로 씁니다.
    virtual float GetShipAccuracyMultiplier() const { return 1.f; }

    // 함포가 생성할 포탄 클래스를 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Combat")
    // 함포가 생성할 포탄 클래스를 보관할 변수를 선언합니다.
    TSubclassOf<ACannonballProjectile> ProjectileClass;

// ── 전투 연출 슬롯: 슬롯만 채워도 재생되며 블루프린트 이벤트로 추가 연출 가능 ──
public:
    // 이펙트(Cascade·Niagara 모두 즉시 생성)와 소리를 위치에 재생하는 공통 함수를 선언합니다. 빈 슬롯은 건너뜁니다.
    // EffectLifetime이 0보다 크면 그 시간 뒤 이펙트를 비활성화하고 잠시 뒤 제거해 반복형 템플릿이 남지 않게 합니다(0이면 템플릿 그대로).
    static void PlayCombatFXAtLocation(const UObject* WorldContext, UFXSystemAsset* Effect, float EffectScale,
        // 소리와 감쇠, 위치·회전, 이펙트 수명 상한 인자를 이어서 받습니다.
        USoundBase* Sound, USoundAttenuation* Attenuation, const FVector& Location, const FRotator& Rotation, float EffectLifetime = 0.f);

protected:
    // 일제사격 때 포문마다 생성할 포연 이펙트를 노출합니다(추천: ShipOfTheLine/Particle/P_Smoke).
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|FX")
    // 포문 포연 이펙트를 보관합니다.
    TObjectPtr<UFXSystemAsset> CannonFireEffect;

    // 포연 이펙트 크기 배율을 노출합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|FX", meta = (ClampMin = "0.01"))
    // 포연 이펙트 크기 배율을 보관합니다(P_Smoke 기본 크기가 작아 3배로 시작).
    float CannonFireEffectScale = 3.f;

    // 포연 이펙트를 강제로 끝낼 시간(초)을 노출합니다. 0이면 템플릿 자체 수명을 따릅니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|FX", meta = (ClampMin = "0.0", Units = "s"))
    // 포연 이펙트 수명 상한을 보관합니다.
    float CannonFireEffectLifetime = 3.f;

    // 일제사격 한 번에 재생할 발사음을 노출합니다(추천: Cannon_SFX_Start_Cue).
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|FX")
    // 발사음을 보관합니다.
    TObjectPtr<USoundBase> CannonFireSound;

    // 시차 발사(bStaggerVolley)를 끈 경우에만 쓰입니다. 참이면 포문마다 발사음을 재생하고, 거짓이면 일제사격 중앙에서 한 번만 재생합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|FX")
    // 포문별 발사음 재생 여부를 보관합니다.
    bool bPlayFireSoundPerMuzzle = false;

    // 함선 파괴 순간 선체 위치에 생성할 폭발 이펙트를 노출합니다(추천: P_Smoke 크게 또는 별도 폭발 에셋).
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|FX")
    // 파괴 폭발 이펙트를 보관합니다.
    TObjectPtr<UFXSystemAsset> ShipDestroyedEffect;

    // 파괴 폭발 이펙트 크기 배율을 노출합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|FX", meta = (ClampMin = "0.01"))
    // 파괴 폭발 이펙트 크기 배율을 보관합니다.
    float ShipDestroyedEffectScale = 3.f;

    // 파괴 폭발 이펙트를 강제로 끝낼 시간(초)을 노출합니다. 0이면 템플릿 자체 수명을 따릅니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|FX", meta = (ClampMin = "0.0", Units = "s"))
    // 파괴 폭발 이펙트 수명 상한을 보관합니다.
    float ShipDestroyedEffectLifetime = 6.f;

    // 함선 파괴 순간 재생할 폭발음을 노출합니다(추천: Boom_SFX_END_Cue).
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|FX")
    // 파괴 폭발음을 보관합니다.
    TObjectPtr<USoundBase> ShipDestroyedSound;

    // 발사음·폭발음에 공통으로 적용할 감쇠 설정이며 비우면 각 사운드 자체 설정을 씁니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|FX")
    // 함선 전투 소리 감쇠 설정을 보관합니다.
    TObjectPtr<USoundAttenuation> CombatSoundAttenuation;

    // 일제사격 직후 실제로 포탄이 생성된 포문 위치들로 연출을 실행하며 BP에서 재정의 후 Parent 호출로 기본 연출을 유지할 수 있게 노출합니다.
    UFUNCTION(BlueprintNativeEvent, Category = "Combat|FX")
    // 포문 위치 목록과 발사 회전을 받아 발사 연출을 실행하는 이벤트 함수를 선언합니다.
    void OnCannonVolleyFired(const TArray<FVector>& MuzzleLocations, FRotator FireRotation);

    // 함선 파괴 처리에서 한 번만 호출되는 폭발 연출 이벤트를 BP에서 재정의할 수 있게 노출합니다(플레이어·적 공통).
    UFUNCTION(BlueprintNativeEvent, Category = "Combat|FX")
    // 파괴 위치를 받아 폭발 연출을 실행하는 이벤트 함수를 선언합니다.
    void OnShipDestroyedFX(FVector DestroyedLocation);

// ── 닻 ──
public:
    // 닻을 내리며 전진 추진을 차단하는 처리 함수를 선언합니다.
    void DropAnchor();
    // 닻을 올리며 전진 추진을 다시 허용하는 처리 함수를 선언합니다.
    void RaiseAnchor();

// 파생 클래스에서 사용할 구성 요소와 내부 처리의 보호 범위를 시작합니다.
protected:
    // 닻이 내려간 상태 여부를 계산해 보관합니다.
    bool bIsAnchorLowered = false;
    // 전진 추진을 허용하는 닻 해제 상태를 계산해 보관합니다.
    bool bIsAnchorUntied = true;

    // 닻 사슬 이동에 사용할 진행 곡선을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Anchor")
    // 닻 사슬 이동에 사용할 진행 곡선을 보관할 변수를 선언합니다.
    UCurveFloat* AnchorCurve;

    // 닻 내림·올림 진행을 재생하는 타임라인을 보관할 변수를 선언합니다.
    FTimeline AnchorTimeline;

    // 타임라인 진행률에 맞춰 닻 사슬의 높이를 바꾸는 처리를 델리게이트와 리플렉션에서 찾을 수 있는 함수로 등록합니다.
    UFUNCTION()
    // 타임라인 진행률에 맞춰 닻 사슬의 높이를 바꾸는 처리 함수를 선언합니다.
    void UpdateAnchorProgress(float Value);
// 종료 블록: 부력·돛 추진·함포·닻을 공유하는 함선 기반 폰 클래스를 선언합니다.
};

