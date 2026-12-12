// 플레이어와 공통 선체 기능을 공유하는 적 함선의 기본 설정을 선언합니다.

// 같은 헤더가 여러 번 포함되어도 선언을 한 번만 읽습니다.
#pragma once

// 기본 형식과 수학 도구를 포함합니다.
#include "CoreMinimal.h"
// 선체·부력·함포·피해 처리를 제공하는 공통 함선을 포함합니다.
#include "Ship/ShipBase.h"
// 격침 통 보상 테이블에 해상 통 생성기의 보상 항목 구조체를 재사용합니다.
#include "Items/SeaBarrelSpawner.h"
// 언리얼 헤더 도구가 생성한 리플렉션 선언을 마지막으로 포함합니다.
#include "EnemyShipPawn.generated.h"

// 적 함선의 블루프린트 파생 클래스를 만들 수 있게 등록합니다.
UCLASS(Blueprintable)
// 기존 함선 동작을 상속하고 적 전용 체력과 명중률 설정을 추가합니다.
class GAMECAPSTONE_API AEnemyShipPawn : public AShipBase
// 적 함선 클래스 선언을 시작합니다.
{
    // 언리얼의 생성과 리플렉션 코드를 삽입합니다.
    GENERATED_BODY()

// 외부에서 사용할 생성자와 조회 함수를 공개합니다.
public:
    // 플레이어 자동 빙의를 끄고 시험용 적 함선의 기본값을 준비합니다.
    AEnemyShipPawn();

    // 현재 체력을 블루프린트에서 조회할 수 있게 합니다.
    UFUNCTION(BlueprintPure, Category = "Enemy Ship|Combat")
    // 상속받은 전투 컴포넌트의 현재 체력을 반환합니다.
    float GetEnemyCurrentHealth() const;

    // 실제 적용된 최대 체력을 블루프린트에서 조회할 수 있게 합니다.
    UFUNCTION(BlueprintPure, Category = "Enemy Ship|Combat")
    // 초기화된 전투 컴포넌트의 최대 체력을 반환합니다.
    float GetEnemyMaxHealth() const;

    // 체력 바에 사용할 비율을 블루프린트에서 조회할 수 있게 합니다.
    UFUNCTION(BlueprintPure, Category = "Enemy Ship|Combat")
    // 현재 체력을 최대 체력으로 나누어 0에서 1 사이로 반환합니다.
    float GetEnemyHealthRatio() const;

    // 원래 해역의 기준 위치가 준비되었는지 블루프린트에 공개합니다.
    UFUNCTION(BlueprintPure, Category = "Enemy Ship|Home")
    // 게임 초기화에서 복귀 기준을 기록했는지 반환합니다.
    bool HasHomeTransform() const { return bHasHomeTransform; }

    // 이후 AI가 복귀 기준을 읽을 수 있게 합니다.
    UFUNCTION(BlueprintPure, Category = "Enemy Ship|Home")
    // 배치 또는 생성 완료 시점의 위치·회전·크기를 반환합니다.
    FTransform GetHomeTransform() const { return HomeTransform; }

// 에디터에서 적 함선 종류별로 조절할 기본값을 공개합니다.
public:
    // 적 함선 BP의 시작 최대 체력을 설정하며 실제 값은 초기화 때 전투 컴포넌트에 적용합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|Combat", meta = (ClampMin = "1.0", UIMin = "1.0"))
    // 공통 함선과 같은 600 체력으로 시험을 시작합니다.
    float EnemyMaxHealth = 600.f;

    // 플레이어 진행도와 독립적인 적 전투 레벨을 설정합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|Combat", meta = (ClampMin = "0", UIMin = "0"))
    // 기본 0은 거리별 기본 명중률만 사용하며 레벨 보너스는 기존 규칙대로 최대 20입니다.
    int32 EnemyCombatLevel = 0;

    // 플레이어가 해역 밖으로 나갔을 때 추격할 수 있는 누적 시간입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (ClampMin = "0.0", Units = "s", ToolTip = "해역 밖 추격 시간이 이 값에 도달하면 원래 위치로 복귀합니다. 누적은 원래 위치 도착 시 초기화되며, 피격·근접 재교전 때는 최소 유예 시간만큼 되돌립니다. 30초는 시험값입니다."))
    // 추격 제한 시간은 사용자 확정값이 아닌 30초 시험값으로 준비합니다.
    float ChaseTimeLimit = 30.f;

    // AI가 원래 해역 도착을 판정할 수평 거리입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (ClampMin = "0.0", Units = "cm", ToolTip = "복귀 중 원래 위치와의 수평 거리가 이 값 이하가 되면 정지하고, 체력이 줄었으면 회복 상태로 들어갑니다."))
    // 복귀 위치와의 수평 거리 10미터를 초기 시험값으로 준비합니다.
    float ReturnAcceptanceRadius = 1000.f;

    // 복귀를 완료한 생존 함선에만 적용하는 초당 회복량입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (ClampMin = "0.0", ToolTip = "원래 위치에 도착한 뒤 회복 상태에서 초당 회복하는 체력입니다. 최대 체력에서 멈추며 사망한 배를 부활시키지 않습니다."))
    // 초당 체력 15 회복을 초기 시험값으로 준비합니다.
    float RecoveryHealthPerSecond = 15.f;

    // 복귀 기준점을 중심으로 한 원래 해역의 수평 반경입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (ClampMin = "0.0", Units = "cm", ToolTip = "플레이어 함선이 이 반경 안에 머물면 교전하고, 밖으로 나가면 추격 제한 시간이 흐릅니다."))
    // 150미터를 초기 시험값으로 준비합니다.
    float TerritoryRadius = 15000.f;

    // 플레이어 함선이 해역 안에 연속으로 머물러야 교전을 시작하는 시간입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (ClampMin = "0.0", Units = "s"))
    // 2초 체류를 초기 시험값으로 준비합니다.
    float DetectDwellTime = 2.f;

    // 접근·추격할 때의 돛 출력(0~1)입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    // 돛을 모두 펴서 접근합니다.
    float ApproachSailPower = 1.f;

    // 이 거리 안으로 접근하면 표적을 현측에 두는 기동으로 바꿉니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (ClampMin = "0.0", Units = "cm"))
    // 80미터를 초기 시험값으로 준비합니다.
    float EngageHoldDistance = 8000.f;

    // 현측 기동 중 목표 속도에 도달할 때까지 쓰는 최대 돛 출력(0~1)입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    // 실제 돛은 목표 속도에 맞춰 이 값과 최소 조향 돛 사이에서 조절됩니다.
    float EngageHoldSailPower = 0.6f;

    // 현측 기동 중 유지하려는 전진 속도(cm/s)입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (ClampMin = "0.0", Units = "cm/s"))
    // 초속 7미터로 천천히 옆구리를 맞춥니다.
    float BroadsideTargetSpeed = 700.f;

    // 속도를 줄일 때도 조향 토크가 남도록 유지하는 최소 돛 출력입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    // 돛이 0이면 조향도 멈추므로 0.15를 남깁니다.
    float MinSteerSailPower = 0.15f;

    // 교전 중 플레이어가 해역 반경 + 이 여유를 넘어야 추격으로 바뀝니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (ClampMin = "0.0", Units = "cm"))
    // 경계에서 교전·추격이 반복되지 않도록 30미터 여유를 둡니다.
    float TerritoryExitMargin = 3000.f;

    // 피격·근접으로 재교전할 때 보장하는 최소 추격 시간(초)입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (ClampMin = "0.0", Units = "s"))
    // 재교전 직후 바로 추격 제한에 걸리지 않도록 10초를 보장합니다.
    float ReengageChaseGrace = 10.f;

    // 복귀 중 플레이어 함선이 이 거리 안이면 다시 교전합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (ClampMin = "0.0", Units = "cm"))
    // 80미터를 초기 시험값으로 준비합니다.
    float ReturnReengageDistance = 8000.f;

    // 원래 해역으로 돌아갈 때의 돛 출력(0~1)입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    // 중간 출력으로 복귀합니다.
    float ReturnSailPower = 0.6f;

    // 목표와의 각도 차가 이 값 이상이면 최대 조향을 사용합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (ClampMin = "1.0", Units = "deg"))
    // 45도부터 최대 조향입니다.
    float SteeringFullAngle = 45.f;

    // 근접 시 표적을 현측에 두려고 할 때 유지하려는 거리입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (ClampMin = "0.0", Units = "cm"))
    // 50미터를 초기 시험값으로 준비합니다.
    float PreferredBroadsideDistance = 5000.f;

    // 현측 진행 방향을 거리 유지용으로 기울이는 최대 각도입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (ClampMin = "0.0", ClampMax = "80.0", Units = "deg"))
    // 멀면 30도 다가가고 가까우면 30도 멀어집니다.
    float BroadsideAngleAdjust = 30.f;

    // 적이 발사를 시도하는 최대 수평 거리입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (ClampMin = "0.0", Units = "cm"))
    // 200미터를 초기 시험값으로 준비합니다.
    float EnemyFireRange = 20000.f;

    // 표적 방향이 현측 정면(좌우 90도)에서 이 각도 안에 있어야 발사합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (ClampMin = "1.0", ClampMax = "89.0", Units = "deg"))
    // 현측 기준 좌우 25도를 초기 시험값으로 준비합니다.
    float FireArcHalfAngle = 25.f;

    // 탄도 계산 결과에 허용하는 최소 앙각입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (Units = "deg"))
    // 10도 아래까지 허용합니다.
    float MinAimPitch = -10.f;

    // 탄도 계산 결과에 허용하는 최대 앙각입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (Units = "deg"))
    // 30도 위까지 허용합니다.
    float MaxAimPitch = 30.f;

    // 적 명중률에 곱하는 배수이며 낮을수록 탄퍼짐이 커집니다(플레이어 무영향).
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (ClampMin = "0.0", ClampMax = "1.0", ToolTip = "적 명중률 = (거리 공식 + 적 레벨 보너스) × 이 값, 단 거리 공식 하한 15는 유지합니다. 0.6이면 110m에서 일제사격당 평균 1~2발 명중을 목표로 합니다."))
    // 0.6을 초기 시험값으로 사용합니다.
    float EnemyAccuracyMultiplier = 0.6f;

    // 적 일제사격 사이의 최소 간격(초)이며 좌우 현측이 함께 쓰는 배 전체 쿨다운입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (ClampMin = "0.0", Units = "s", ToolTip = "좌우 어느 쪽으로 쏘든 마지막 발사 후 이 시간이 지나야 다음 일제사격을 합니다. 기존 현측별 재장전(ReloadTime)보다 길면 이 값이 우선합니다."))
    // 6초를 초기 시험값으로 사용합니다.
    float EnemyVolleyCooldown = 6.f;

    // 사거리·현측 각도 조건이 이 시간 동안 연속으로 유지돼야 발사합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|AI Settings", meta = (ClampMin = "0.0", Units = "s", ToolTip = "조건이 깨지거나 현측이 바뀌면 처음부터 다시 셉니다. 지나치는 순간 즉시 쏘는 것을 막습니다."))
    // 0.75초를 초기 시험값으로 사용합니다.
    float EnemyAimHoldTime = 0.75f;

    // 공통 피해 처리 뒤 AI에 피격을 알려 대기·복귀 중에도 교전하게 합니다.
    virtual void ApplyDamage_Implementation(float DamageAmount) override;

    // 표적이 사거리·현측 각도 안이고 재장전이 끝났으면 탄도 앙각을 계산해 해당 현측을 발사합니다.
    bool TryFireAtTarget(const AActor* Target);

    // 살아 있는 적 함선의 체력을 회복하고 실제 회복량을 반환합니다.
    float RestoreEnemyHealth(float Amount);

    // 현재 체력이 최대 체력에 도달했는지 확인합니다.
    bool IsEnemyHealthFull() const;

    // 돛 목표·현재값, 조향, 바람 보정, 추진력, 닻, 속도를 진단 로그용 한 줄로 만듭니다.
    FString GetMovementDebugText();

// 상속받은 초기화·명중률·파괴 정리 지점을 확장합니다.
protected:
    // 부모의 사망 구독과 자동 AI 빙의보다 먼저 적 체력과 복귀 기준을 초기화합니다.
    virtual void PostInitializeComponents() override;
    // 블루프린트 시작 처리 후 실제 초기 상태를 로그로 확인합니다.
    virtual void BeginPlay() override;
    // 플레이어 게임 인스턴스를 읽지 않고 적 전투 레벨의 보너스만 반환합니다.
    virtual float GetShipAccuracyBonus() const override;
    // 적 전용 명중률 배수(EnemyAccuracyMultiplier)를 반환합니다.
    virtual float GetShipAccuracyMultiplier() const override;
    // 공통 선체 정지가 완료된 뒤 적 함선의 파괴 로그를 한 번 남깁니다.
    virtual void OnShipDisabled() override;

// 침몰 연출 설정과 효과 연결 지점을 공개합니다.
public:
    // 격침 후 수면 아래로 가라앉는 데 걸리는 시간(초)이며 끝나면 선체를 제거합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|Sinking", meta = (ClampMin = "0.1", Units = "s"))
    // 6초에 걸쳐 가라앉습니다(기존 5초 제거를 대체).
    float SinkDuration = 6.f;

    // 침몰이 끝날 때까지 내려가는 깊이(cm)입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|Sinking", meta = (ClampMin = "0.0", Units = "cm"))
    // 15미터 아래로 내려갑니다.
    float SinkDepth = 1500.f;

    // 침몰하며 옆으로 기우는 최대 각도(도)이며 좌우 방향은 무작위입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|Sinking", meta = (ClampMin = "0.0", ClampMax = "90.0", Units = "deg"))
    // 25도까지 기웁니다.
    float SinkRollDegrees = 25.f;

    // 침몰하며 뱃머리가 들리거나 숙여지는 최대 각도(도)이며 방향은 무작위입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|Sinking", meta = (ClampMin = "0.0", ClampMax = "60.0", Units = "deg"))
    // 10도까지 기웁니다.
    float SinkPitchDegrees = 10.f;

    // 침몰 시작 시 블루프린트에서 폭발음·이펙트·잔해 등을 붙일 수 있는 이벤트입니다(효과음 세션 연결 지점).
    UFUNCTION(BlueprintImplementableEvent, Category = "Enemy Ship|Sinking")
    // 격침 위치를 전달합니다.
    void OnEnemySinkingStarted(FVector SinkLocation);

    // 격침 위치에 뿌릴 통 블루프린트 클래스입니다(기존 FloatingBarrel 상속 BP 지정).
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|Wreck Loot")
    // 비어 있으면 격침 통을 생성하지 않습니다.
    TSubclassOf<AFloatingBarrel> WreckBarrelClass;

    // 격침 위치에 생성할 통 개수입니다(골드 통 포함).
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|Wreck Loot", meta = (ClampMin = "0", ClampMax = "20"))
    // 5개를 기본으로 생성합니다.
    int32 WreckBarrelCount = 5;

    // 격침 위치를 중심으로 통을 흩뿌리는 수평 반경(cm)입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|Wreck Loot", meta = (ClampMin = "0.0", Units = "cm"))
    // 15미터 안에 흩뿌립니다.
    float WreckScatterRadius = 1500.f;

    // 통을 선체 위치보다 얼마나 높이 생성할지(cm)이며 떨어진 뒤 부력으로 수면에 뜹니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|Wreck Loot", meta = (Units = "cm"))
    // 2미터 위에서 떨어뜨립니다.
    float WreckSpawnHeightOffset = 200.f;

    // 골드 통 개수이며 나머지는 보상 테이블에서 뽑습니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|Wreck Loot", meta = (ClampMin = "0", ClampMax = "20"))
    // 5개 중 1개를 골드 통으로 만듭니다.
    int32 WreckGoldBarrelCount = 1;

    // 골드 통 하나의 최소 골드입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|Wreck Loot", meta = (ClampMin = "1"))
    // 최소 50골드입니다.
    int32 WreckGoldMin = 50;

    // 골드 통 하나의 최대 골드입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|Wreck Loot", meta = (ClampMin = "1"))
    // 최대 150골드입니다.
    int32 WreckGoldMax = 150;

    // 골드 외 통의 보상 테이블(가중치·최소/최대 수량)입니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|Wreck Loot")
    // 기본값은 해상 통 생성기와 같은 밀 60(5~15)·천 40(2~8)입니다.
    TArray<FSeaBarrelLootEntry> WreckLootTable;

    // 격침 통이 회수되지 않으면 사라지기까지의 시간(초)이며 0이면 맵을 다시 불러올 때까지 유지합니다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Ship|Wreck Loot", meta = (ClampMin = "0.0", Units = "s"))
    // 사용자 미결정이라 3분을 기본값으로 넣었습니다.
    float WreckBarrelLifetime = 180.f;

// 침몰 진행 상태를 숨깁니다.
private:
    // 격침 위치 주변에 골드 통과 보상 테이블 통을 생성합니다.
    void SpawnWreckBarrels(const FVector& Center);
    // 보상 테이블에서 가중치로 품목과 수량을 하나 뽑습니다.
    bool DrawWreckLoot(FName& OutItemID, int32& OutQuantity, bool& bOutTradeGood) const;
    // 일정 간격으로 침몰 위치와 기울기를 갱신합니다.
    void UpdateSinking();
    // 침몰 갱신 타이머입니다.
    FTimerHandle SinkTimer;
    // 침몰 시작 위치입니다.
    FVector SinkStartLocation = FVector::ZeroVector;
    // 침몰 시작 회전입니다.
    FRotator SinkStartRotation = FRotator::ZeroRotator;
    // 침몰 시작 게임 시각입니다.
    double SinkStartTime = 0.0;
    // 이번 침몰의 좌우 기울기 방향(+1/-1)입니다.
    float SinkRollSign = 1.f;
    // 이번 침몰의 앞뒤 기울기 방향(+1/-1)입니다.
    float SinkPitchSign = 1.f;

// 실행 중 초기화 상태를 외부에서 덮어쓰지 못하게 보관합니다.
private:
    // 에디터 에셋에 저장하지 않는 실행 중 초기화 잠금을 선언합니다.
    UPROPERTY(Transient)
    // 반복 초기화로 체력을 되채우거나 복귀 위치를 바꾸지 않게 합니다.
    bool bRuntimeInitialized = false;

    // 기록된 복귀 기준의 유효 여부를 실행 중에만 보관합니다.
    UPROPERTY(Transient)
    // 게임 월드에서 초기화되기 전에는 복귀 기준을 사용할 수 없습니다.
    bool bHasHomeTransform = false;

    // 복귀 기준을 실행 중에만 보관하고 편집기 디버깅에서 확인하게 합니다.
    UPROPERTY(VisibleInstanceOnly, Transient, Category = "Enemy Ship|Home")
    // 실제 위치는 초기화 때 기록하며 초기 항등 변환은 유효한 복귀점으로 취급하지 않습니다.
    FTransform HomeTransform = FTransform::Identity;

    // 마지막 적 일제사격 시각(게임 시간)이며 좌우 공통 쿨다운에 사용합니다.
    double LastEnemyVolleyTime = -1000.0;
    // 사격 조건이 처음 충족된 시각이며 조건이 깨지면 -1로 초기화합니다.
    double AimReadyStartTime = -1.0;
    // 조준 중인 현측(1 오른쪽, -1 왼쪽, 0 없음)이며 바뀌면 조준 유지를 다시 셉니다.
    int32 AimReadySide = 0;
// 적 함선 클래스 선언을 마칩니다.
};
