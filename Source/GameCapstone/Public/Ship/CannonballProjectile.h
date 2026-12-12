// 프로젝트 설정의 설명 페이지에 저작권 정보를 작성합니다.

// 같은 헤더가 여러 번 포함되어도 선언을 한 번만 읽게 합니다.
#pragma once

// CoreMinimal.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "CoreMinimal.h"
// GameFramework/Actor.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "GameFramework/Actor.h"
// 언리얼 헤더 도구가 생성한 CannonballProjectile 리플렉션 선언을 포함합니다.
#include "CannonballProjectile.generated.h"

// USphereComponent 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class USphereComponent;
// UStaticMeshComponent 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class UStaticMeshComponent;
// UProjectileMovementComponent 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class UProjectileMovementComponent;
// 이펙트 슬롯(Cascade·Niagara 공통 부모) 포인터를 선언할 수 있도록 형식을 미리 알립니다.
class UFXSystemAsset;
// 사운드 슬롯 포인터를 선언할 수 있도록 형식을 미리 알립니다.
class USoundBase;
// 사운드 감쇠 설정 포인터를 선언할 수 있도록 형식을 미리 알립니다.
class USoundAttenuation;
// 수면 질의에 사용할 물 컴포넌트 포인터를 선언할 수 있도록 형식을 미리 알립니다.
class UWaterBodyComponent;
// 비행 꼬리 이펙트 컴포넌트(Cascade·Niagara 공통 부모) 포인터를 선언할 수 있도록 형식을 미리 알립니다.
class UFXSystemComponent;
// 비행 소리 컴포넌트 포인터를 선언할 수 있도록 형식을 미리 알립니다.
class UAudioComponent;

// 포탄이 무엇에 부딪혔는지 연출 슬롯 선택과 블루프린트에 알리는 종류를 정의합니다.
UENUM(BlueprintType)
// 포탄 충돌 대상의 종류를 나타내는 열거형을 선언합니다.
enum class ECannonballImpactType : uint8
// 시작 블록: 포탄 충돌 대상의 종류를 나타내는 열거형을 선언합니다.
{
    // 피해를 받을 수 있는 함선 등 IDamageable 대상에 명중했습니다.
    Ship        UMETA(DisplayName = "Ship"),
    // 바다 수면에 떨어졌습니다.
    Water       UMETA(DisplayName = "Water"),
    // 지형·건물 등 피해를 받지 않는 대상에 부딪혔습니다.
    Other       UMETA(DisplayName = "Other")
// 종료 블록: 포탄 충돌 대상의 종류를 나타내는 열거형을 선언합니다.
};


// 아래 class GAMECAPSTONE_API ACannonballProjectile : public AActor 형식을 언리얼 클래스 정보에 등록합니다.
UCLASS()
// 충돌 구체와 이동 컴포넌트를 갖춘 함포 발사체 클래스를 선언합니다.
class GAMECAPSTONE_API ACannonballProjectile : public AActor
// 시작 블록: 충돌 구체와 이동 컴포넌트를 갖춘 함포 발사체 클래스를 선언합니다.
{
	// 현재 클래스의 리플렉션과 생성에 필요한 언리얼 생성 코드를 삽입합니다.
	GENERATED_BODY()

// 외부 호출부가 사용할 함수와 상태의 공개 범위를 시작합니다.
public:
	// 포탄 액터의 기본 구성과 이동 값을 초기화합니다.
	ACannonballProjectile();

	// 포탄 이동 컴포넌트에 설정된 초기 속도 조회를 블루프린트의 순수 함수로 노출합니다.
	UFUNCTION(BlueprintPure, Category = "Projectile")
	// 포탄 이동 컴포넌트의 초기 속도를 반환하는 함수를 선언합니다.
	float GetInitialSpeed() const;

	// 포탄 이동 컴포넌트의 중력 배율 조회를 블루프린트의 순수 함수로 노출합니다.
	UFUNCTION(BlueprintPure, Category = "Projectile")
	// 포탄 이동 컴포넌트의 중력 배율을 반환하는 함수를 선언합니다.
	float GetProjectileGravityScale() const;

	// 궤적 미리보기의 시뮬레이션 상한 시간을 실제 포탄 수명과 맞추기 위해 노출
	// (사거리÷속도 추정치보다 이게 진짜 상한 — 낮은 각도로 멀리 나가는 샷은 사거리 추정보다 오래 날아감)
	UFUNCTION(BlueprintPure, Category = "Projectile")
	// 궤적 예측 시간을 제한할 포탄 수명 조회 함수를 선언합니다.
	float GetLifeSpanSeconds() const;

// 파생 클래스에서 사용할 구성 요소와 내부 처리의 보호 범위를 시작합니다.
protected:
    // 게임 시작 시 구성 요소와 초기 상태를 준비하는 처리 함수를 선언합니다.
    virtual void BeginPlay() override;
    // 포탄이 사라질 때 비행 꼬리를 떼어 남은 입자가 자연스럽게 사라지게 합니다.
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    // 비행하는 동안 포탄을 따라다닐 꼬리 이펙트(Niagara 우선, Cascade도 지원)를 노출합니다. 비우면 재생하지 않습니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX")
    // 비행 꼬리 이펙트를 보관합니다.
    TObjectPtr<UFXSystemAsset> TrailEffect;

    // 비행 꼬리 이펙트 크기 배율을 노출합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX", meta = (ClampMin = "0.01"))
    // 비행 꼬리 이펙트 크기 배율을 보관합니다.
    float TrailEffectScale = 1.f;

    // 포탄이 사라진 뒤 꼬리 입자가 남아 있을 수 있는 최대 시간(초)을 노출합니다. 지나면 강제로 제거합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX", meta = (ClampMin = "0.0", Units = "s"))
    // 꼬리 잔상 최대 유지 시간을 보관합니다.
    float TrailFadeOutMaxTime = 3.f;

    // 재생 중인 꼬리 컴포넌트를 약하게 잡습니다(월드 설정 액터 소유라 포탄 제거 뒤에도 남아 사라질 수 있음).
    TWeakObjectPtr<UFXSystemComponent> ActiveTrail;

    // 비행하는 동안 포탄에 붙어 따라다닐 반복 소리(Looping 체크한 Sound Wave 권장)를 노출합니다. 비우면 재생하지 않습니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX")
    // 비행 소리를 보관합니다.
    TObjectPtr<USoundBase> FlightSound;

    // 비행 소리 감쇠 설정을 노출합니다. 비우면 사운드 자체 설정을 씁니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX")
    // 비행 소리 감쇠 설정을 보관합니다.
    TObjectPtr<USoundAttenuation> FlightSoundAttenuation;

    // 비행 소리 크기를 노출합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX", meta = (ClampMin = "0.0"))
    // 비행 소리 크기를 보관합니다.
    float FlightSoundVolume = 0.6f;

    // 일제 사격 때 포탄마다 소리가 똑같이 겹치지 않도록 줄 피치 무작위 폭(±)을 노출합니다. 0.08이면 0.92~1.08배입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX", meta = (ClampMin = "0.0", ClampMax = "0.5"))
    // 비행 소리 피치 무작위 폭을 보관합니다.
    float FlightSoundPitchJitter = 0.08f;

    // 비행 소리 시작 위치를 0~이 값(초) 사이에서 무작위로 고릅니다. 한 번 지나가는 소리(원샷)는 0, 반복 음원은 1.5 정도를 권장합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX", meta = (ClampMin = "0.0", Units = "s"))
    // 비행 소리 시작 위치 무작위 상한을 보관합니다.
    float FlightSoundRandomStartMax = 0.f;

    // 같은 배가 쏜 포탄은 이 시간(초) 안에 비행 소리를 한 번만 냅니다. 순차 일제 사격(약 0.4초)이 휘파람 하나로 들리게 합니다. 0이면 모든 포탄이 소리를 냅니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX", meta = (ClampMin = "0.0", Units = "s"))
    // 배당 비행 소리 최소 간격을 보관합니다.
    float FlightSoundMinIntervalPerShip = 0.6f;

    // 발사 후 비행 소리를 시작할 때까지 기다릴 시간(초)입니다. 발사 순간에는 포성만 들리고 날아가는 중간부터 휘파람이 들립니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX", meta = (ClampMin = "0.0", Units = "s"))
    // 비행 소리 시작 지연을 보관합니다.
    float FlightSoundStartDelay = 0.35f;

    // 비행 소리가 0에서 목표 크기까지 커지는 시간(초)입니다. 갑자기 튀어나오지 않게 합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX", meta = (ClampMin = "0.0", Units = "s"))
    // 비행 소리 페이드 인 시간을 보관합니다.
    float FlightSoundFadeInTime = 0.25f;

    // 지연 시작 타이머를 보관합니다.
    FTimerHandle FlightSoundTimer;

    // 비행 소리를 만들고 페이드 인으로 시작하는 처리 함수를 선언합니다.
    void StartFlightSound();

    // 재생 중인 비행 소리 컴포넌트를 약하게 잡습니다.
    TWeakObjectPtr<UAudioComponent> ActiveFlightAudio;

    // 포탄 충돌 상대에게 피해를 주고 포탄을 제거하는 처리를 델리게이트와 리플렉션에서 찾을 수 있는 함수로 등록합니다.
    UFUNCTION()
    // 포탄 충돌 상대에게 피해를 주고 포탄을 제거하는 처리 함수를 선언합니다.
    void OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

// 파생 클래스에서 사용할 구성 요소와 내부 처리의 보호 범위를 시작합니다.
protected:
    // 포탄의 충돌 판정을 전담하는 구체를 편집기에서 확인할 수 있게 노출합니다.
    UPROPERTY(VisibleAnywhere, Category = "Projectile")
    // 포탄의 충돌 판정을 전담하는 구체를 보관할 변수를 선언합니다.
    USphereComponent* CollisionComponent;

    // 포탄 외형을 표시하는 정적 메시를 편집기에서 확인할 수 있게 노출합니다.
    UPROPERTY(VisibleAnywhere, Category = "Projectile")
    // 포탄 외형을 표시하는 정적 메시를 보관할 변수를 선언합니다.
    UStaticMeshComponent* ProjectileMesh;

    // 포탄 속도와 중력을 적용하는 이동 컴포넌트를 편집기에서 확인할 수 있게 노출합니다.
    UPROPERTY(VisibleAnywhere, Category = "Projectile")
    // 포탄 속도와 중력을 적용하는 이동 컴포넌트를 보관할 변수를 선언합니다.
    UProjectileMovementComponent* ProjectileMovement;

    // 포탄 한 발이 전달할 피해량을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Projectile")
    // 포탄 한 발이 전달할 피해량을 계산해 보관합니다.
    float Damage = 25.f;

    // 포탄 생성 후 자동 소멸까지의 시간을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Projectile")
    // 포탄 생성 후 자동 소멸까지의 시간을 계산해 보관합니다.
    float LifeSpanSeconds = 12.f;

// ── 충돌 연출 슬롯: 슬롯만 채워도 재생되며 블루프린트 이벤트로 추가 연출 가능 ──
protected:
    // 함선 명중 위치에 생성할 이펙트(Cascade·Niagara 모두 슬롯만으로 재생)를 노출합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX")
    // 함선 명중 이펙트를 보관합니다.
    TObjectPtr<UFXSystemAsset> ShipHitEffect;

    // 함선 명중 때 기본 이펙트와 같은 위치·회전으로 함께 재생할 보조 이펙트(예: 나무 파편 + 불꽃)를 노출합니다. 비우면 재생하지 않습니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX")
    // 함선 명중 보조 이펙트를 보관합니다.
    TObjectPtr<UFXSystemAsset> ShipHitSecondaryEffect;

    // 함선 명중 보조 이펙트 크기 배율을 노출합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX", meta = (ClampMin = "0.01"))
    // 함선 명중 보조 이펙트 크기 배율을 보관합니다.
    float ShipHitSecondaryEffectScale = 0.3f;

    // 함선 명중 보조 이펙트를 강제로 끝낼 시간(초)을 노출합니다. 0이면 템플릿 자체 수명을 따릅니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX", meta = (ClampMin = "0.0", Units = "s"))
    // 함선 명중 보조 이펙트 수명 상한을 보관합니다.
    float ShipHitSecondaryEffectLifetime = 2.f;

    // 함선 명중 위치에서 재생할 소리를 노출합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX")
    // 함선 명중 소리를 보관합니다.
    TObjectPtr<USoundBase> ShipHitSound;

    // 함선 명중 때 ShipHitSound와 겹쳐 재생할 폭발음을 노출합니다. 비우면 재생하지 않습니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX")
    // 함선 명중 폭발음을 보관합니다.
    TObjectPtr<USoundBase> ShipHitExplosionSound;

    // 수면 낙하 위치에 생성할 물보라 이펙트를 노출합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX")
    // 수면 물보라 이펙트를 보관합니다.
    TObjectPtr<UFXSystemAsset> WaterSplashEffect;

    // 수면 낙하 위치에서 재생할 소리를 노출합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX")
    // 수면 낙하 소리를 보관합니다.
    TObjectPtr<USoundBase> WaterSplashSound;

    // 지형·건물 등 그 밖의 충돌 위치에 생성할 이펙트를 노출합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX")
    // 그 밖의 충돌 이펙트를 보관합니다.
    TObjectPtr<UFXSystemAsset> OtherImpactEffect;

    // 지형·건물 등 그 밖의 충돌 위치에서 재생할 소리를 노출합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX")
    // 그 밖의 충돌 소리를 보관합니다.
    TObjectPtr<USoundBase> OtherImpactSound;

    // 충돌 소리 3종에 공통으로 적용할 감쇠 설정이며 비우면 각 사운드 자체 설정을 씁니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX")
    // 충돌 소리 감쇠 설정을 보관합니다.
    TObjectPtr<USoundAttenuation> ImpactSoundAttenuation;

    // 함선 명중 이펙트 크기 배율을 노출합니다(기존 공통 ImpactEffectScale을 종류별로 분리).
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX", meta = (ClampMin = "0.01"))
    // 함선 명중 이펙트 크기 배율을 보관합니다.
    float ShipHitEffectScale = 1.f;

    // 수면 물보라 이펙트 크기 배율을 노출합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX", meta = (ClampMin = "0.01"))
    // 수면 물보라 이펙트 크기 배율을 보관합니다.
    float WaterSplashEffectScale = 1.f;

    // 그 밖의 충돌 이펙트 크기 배율을 노출합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX", meta = (ClampMin = "0.01"))
    // 그 밖의 충돌 이펙트 크기 배율을 보관합니다.
    float OtherImpactEffectScale = 1.f;

    // 함선 명중 이펙트를 강제로 끝낼 시간(초)을 노출합니다. 0이면 템플릿 자체 수명을 따릅니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX", meta = (ClampMin = "0.0", Units = "s"))
    // 함선 명중 이펙트 수명 상한을 보관합니다.
    float ShipHitEffectLifetime = 2.f;

    // 수면 물보라 이펙트를 강제로 끝낼 시간(초)을 노출합니다. 반복형 P_WaterSplash 계열이 남지 않게 합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX", meta = (ClampMin = "0.0", Units = "s"))
    // 수면 물보라 이펙트 수명 상한을 보관합니다.
    float WaterSplashEffectLifetime = 2.f;

    // 그 밖의 충돌 이펙트를 강제로 끝낼 시간(초)을 노출합니다. 0이면 템플릿 자체 수명을 따릅니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX", meta = (ClampMin = "0.0", Units = "s"))
    // 그 밖의 충돌 이펙트 수명 상한을 보관합니다.
    float OtherImpactEffectLifetime = 2.f;

    // 바다가 포탄을 막지 않아도 수면 통과를 감지해 물보라 연출 후 포탄을 제거할지 노출합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX")
    // 수면 낙하 감지 사용 여부를 보관합니다.
    bool bDetectWaterImpact = true;

    // 수면 낙하 감지 주기(초)를 노출합니다. 짧을수록 정확하지만 포탄마다 타이머가 돕니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX", meta = (ClampMin = "0.01", Units = "s"))
    // 수면 낙하 감지 주기를 보관합니다.
    float WaterCheckInterval = 0.05f;

    // 충돌 종류별 기본 연출(슬롯 재생)을 실행하며 BP에서 재정의하고 Parent 호출로 기본 연출을 유지할 수 있게 노출합니다.
    UFUNCTION(BlueprintNativeEvent, Category = "Projectile|FX")
    // 충돌 위치·법선·대상을 받아 연출하는 이벤트 함수를 선언합니다. 호출 직후 포탄은 제거됩니다.
    void OnCannonballImpact(ECannonballImpactType ImpactType, FVector ImpactLocation, FVector ImpactNormal, AActor* HitActor);

private:
    // 충돌 연출과 제거가 한 번만 일어나도록 잠그는 상태를 보관합니다.
    bool bHasImpacted = false;

    // 수면 낙하를 질의할 물 컴포넌트를 약하게 참조합니다.
    TWeakObjectPtr<UWaterBodyComponent> CachedWater;

    // 수면 낙하 감지 타이머를 보관합니다.
    FTimerHandle WaterCheckTimer;

    // 현재 위치가 수면 아래로 내려갔는지 주기적으로 검사하는 처리 함수를 선언합니다.
    void CheckWaterImpact();

    // 한 번만 연출을 실행하고 포탄을 제거하는 공통 처리 함수를 선언합니다.
    void HandleImpact(ECannonballImpactType ImpactType, const FVector& ImpactLocation, const FVector& ImpactNormal, AActor* HitActor);

// 종료 블록: 충돌 구체와 이동 컴포넌트를 갖춘 함포 발사체 클래스를 선언합니다.
};
