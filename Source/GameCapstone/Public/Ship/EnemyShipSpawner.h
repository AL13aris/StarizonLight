// Fill out your copyright notice in the Description page of Project Settings.

// 이 헤더가 한 번만 포함되도록 막는다.
#pragma once

// 언리얼 기본 자료형을 사용한다.
#include "CoreMinimal.h"
// 월드에 배치하는 액터 기본 클래스를 사용한다.
#include "GameFramework/Actor.h"
// 자동 생성 리플렉션 코드를 포함하며 포함 목록의 마지막에 둔다.
#include "EnemyShipSpawner.generated.h"

// 생성할 적 함선 자료형을 전방 선언한다.
class AEnemyShipPawn;
// 입출항 판정에 쓰는 항구 액터를 전방 선언한다.
class APortArea;
// 항구 상태를 추적할 플레이어 배를 전방 선언한다.
class APlayerShipPawn;
// 생성 제외 볼륨 자료형을 전방 선언한다.
class AVolume;
// 수면 높이와 수심을 조회하는 워터 바디 컴포넌트를 전방 선언한다.
class UWaterBodyComponent;
// 화면 투영을 얻을 플레이어 컨트롤러를 전방 선언한다.
class APlayerController;
// 현재 조종 폰 자료형을 전방 선언한다.
class APawn;
// 화면 시야 부피 자료형을 전방 선언한다.
struct FConvexVolume;
// 충돌 검사 설정 자료형을 전방 선언한다.
struct FCollisionQueryParams;

// 격자 칸 하나의 결정적 배치 결과를 저장한다.
struct FEnemySpawnCellPlan
{
    // 이 칸의 배치 계산이 끝났는지 기록한다.
    bool bPlanned = false;
    // 이 칸에 적이 배치되는지 기록한다.
    bool bHasEnemy = false;
    // 다음에 시험할 후보 번호를 기록한다.
    int32 NextCandidate = 0;
    // 배치가 정해진 수면 위치를 저장한다.
    FVector Location = FVector::ZeroVector;
    // 배치가 정해진 선수 방향을 저장한다.
    float Yaw = 0.f;
    // 거리 정리 때 기억한 체력이며 음수면 기억하지 않은 상태다.
    float RememberedHealth = -1.f;
};

// 스포너가 실체화한 적 한 척의 관리 정보를 저장한다.
struct FEnemySpawnActiveEntry
{
    // 실체화한 적 함선을 약한 참조로 저장한다.
    TWeakObjectPtr<AEnemyShipPawn> Ship;
    // 이 적이 속한 격자 칸을 저장한다.
    FIntPoint Cell = FIntPoint::ZeroValue;
    // 이 적을 생성한 항차 번호를 저장한다.
    int32 Voyage = 0;
};

// 후보 위치가 배치 검사에서 탈락한 원인이다.
enum class EEnemySpawnPlacementFail : uint8
{
    // 통과했다.
    None,
    // 수면이 없거나 수심이 부족하다.
    Water,
    // 항구 금지 반경 안이다.
    Port,
    // 제외 볼륨 안이다.
    Volume,
    // 선체 둘레 지점이 물이 아니거나 얕다.
    Ring,
    // 위에서 내린 지형 검사에 걸렸다(육지·얕은 바닥).
    Terrain,
    // 선체 반경 구 검사에 장애물이 걸렸다.
    Obstacle
};

// 진단 요약 한 구간 동안의 집계다.
struct FEnemySpawnerDiagnostics
{
    // 갱신 횟수다.
    int32 Updates = 0;
    // 조종 폰이 없어 건너뛴 횟수다.
    int32 SkipNoPawn = 0;
    // 항구 복원 대기로 건너뛴 횟수다.
    int32 SkipPortRestore = 0;
    // 입항 중이라 건너뛴 횟수다.
    int32 SkipHarbor = 0;
    // 동시 활성 상한에 걸린 횟수다.
    int32 SkipAtCap = 0;
    // 수면 정보 준비 실패 횟수다.
    int32 SkipNoContext = 0;
    // 화면 시야 계산 실패 횟수다.
    int32 SkipNoFrustum = 0;
    // 새로 계산한 칸 수다.
    int32 CellsPlanned = 0;
    // 확률에서 탈락한 칸 수다.
    int32 CellsChanceRejected = 0;
    // 적 위치가 정해진 칸 수다.
    int32 CellsWithEnemy = 0;
    // 확률은 통과했지만 유효 후보가 없던 칸 수다.
    int32 CellsNoValidSpot = 0;
    // 칸 계산 중 원인별 후보 탈락 수다(EEnemySpawnPlacementFail 순서).
    int32 PlanFail[7] = {};
    // 실체화 직전 원인별 탈락 수다(EEnemySpawnPlacementFail 순서).
    int32 ActivationFail[7] = {};
    // 거리 띠 밖이라 미룬 수다.
    int32 ActOutOfBand = 0;
    // 화면 안 근거리라 미룬 수다.
    int32 ActCameraGate = 0;
    // 다른 적과 너무 가까워 미룬 수다.
    int32 ActSpacing = 0;
    // 격침된 칸이라 건너뛴 수다.
    int32 ActDefeated = 0;
    // 생성 성공 수다.
    int32 Spawned = 0;
    // 생성 호출 실패 수다.
    int32 SpawnFailed = 0;
};

// 해상 통처럼 맵 전역에 결정적으로 적을 배치하고 플레이어 근처만 실체화하는 관리자다.
UCLASS()
class GAMECAPSTONE_API AEnemyShipSpawner : public AActor
{
	GENERATED_BODY()

public:
	// 기본값과 구성 요소를 설정한다.
	AEnemyShipSpawner();

	// 생성할 적 함선 클래스이며 레벨 배치 후 BP_EnemyShipPawn을 지정한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner")
	TSubclassOf<AEnemyShipPawn> EnemyShipClass;

	// 꺼 두면 아무것도 생성하지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner")
	bool bSpawnEnabled = true;

	// 배치 위치를 재현하는 월드 시드다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Distribution")
	int32 WorldSeed = 24680;

	// 배치 규칙을 바꿀 때 올리는 생성 버전이다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Distribution", meta = (ClampMin = "1"))
	int32 GenerationVersion = 1;

	// 맵 전역을 나누는 격자 칸 한 변의 길이다(기본 1000m).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Distribution", meta = (ClampMin = "10000", Units = "cm"))
	float CellSize = 100000.f;

	// 칸마다 적이 배치될 확률이다(0~1, 기본 35%).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Distribution", meta = (ClampMin = "0", ClampMax = "1"))
	float CellSpawnChance = 0.35f;

	// 칸 안에서 유효한 수면 위치를 찾기 위해 시험할 최대 후보 수다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Distribution", meta = (ClampMin = "1", ClampMax = "64"))
	int32 MaxCandidateAttempts = 12;

	// 스포너가 관리하지 않는 수동 배치 적까지 포함한 동시 활성 적 상한이다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Activation", meta = (ClampMin = "0", ClampMax = "8"))
	int32 MaxActiveEnemies = 2;

	// 플레이어로부터 이 거리 안에서는 새로 실체화하지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Activation", meta = (ClampMin = "0", Units = "cm"))
	float MinSpawnDistance = 45000.f;

	// 플레이어로부터 이 거리 밖의 배치는 실체화하지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Activation", meta = (ClampMin = "1000", Units = "cm"))
	float MaxSpawnDistance = 80000.f;

	// 이 거리보다 멀어진 대기·회복 상태의 적만 정리한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Activation", meta = (ClampMin = "1000", Units = "cm"))
	float DespawnDistance = 120000.f;

	// 적 사이 최소 수평 간격이며 수동 배치 적도 포함한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Activation", meta = (ClampMin = "0", Units = "cm"))
	float MinEnemySpacing = 40000.f;

	// 참이면 거리 정리 후 다시 나타날 때 체력을 가득 채운다. 거짓이면 정리 직전 체력을 기억한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Activation")
	bool bRestoreFullHealthOnReappear = true;

	// 갱신 주기다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Activation", meta = (ClampMin = "0.2", Units = "s"))
	float UpdateInterval = 1.f;

	// 한 번의 갱신에서 계산할 최대 칸 수다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Activation", meta = (ClampMin = "1", ClampMax = "16"))
	int32 MaxCellPlansPerUpdate = 4;

	// 참이면 화면 안에 보이는 가까운 위치에는 생성하지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Appearance")
	bool bUseCameraSpawnGate = true;

	// 화면 안 후보는 생성 거리 띠의 이 비율 지점보다 멀 때만 허용한다(기본 700m).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Appearance", meta = (ClampMin = "0", ClampMax = "1"))
	float VisibleSpawnDistanceRatio = 0.7142857f;

	// 화면 가장자리 바깥으로 넓혀 검사할 비율이다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Appearance", meta = (ClampMin = "0", ClampMax = "1"))
	float SpawnScreenMargin = 0.2f;

	// 화면 검사에 쓰는 선체 반경이다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Appearance", meta = (ClampMin = "0", Units = "cm"))
	float SpawnVisibilityRadius = 3000.f;

	// 항구 위치와 입항 영역에서 이 거리 안에는 배치하지 않는다(기본 600m).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Placement", meta = (ClampMin = "0", Units = "cm"))
	float PortExclusionRadius = 60000.f;

	// 선체 중심과 주변 확인 지점의 최소 수심이다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Placement", meta = (ClampMin = "1", Units = "cm"))
	float MinWaterDepth = 600.f;

	// 육지·장애물과 떨어져야 하는 선체 여유 반경이다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Placement", meta = (ClampMin = "100", Units = "cm"))
	float ShipClearanceRadius = 1500.f;

	// 장애물 검사를 수면 위 어디서부터 할지 정한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Placement", meta = (ClampMin = "1", Units = "cm"))
	float ObstacleCheckHeight = 1500.f;

	// 수면 높이에 더해 적 액터 원점을 놓을 높이다. 수동 배치 적의 수면 대비 높이에 맞춘다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Placement", meta = (ClampMin = "-2000", ClampMax = "2000", Units = "cm"))
	float SpawnHeightOffset = 0.f;

	// 추가로 생성을 막을 볼륨 목록이다.
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Enemy Spawner|Placement")
	TArray<TObjectPtr<AVolume>> ExclusionVolumes;

	// 칸 배치 결과를 하나씩 로그로 남긴다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Debug")
	bool bLogCellPlans = false;

	// 현재 항차 번호이며 출항할 때마다 1 늘어난다.
	UPROPERTY(Transient, VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy Spawner|Results")
	int32 VoyageIndex = 0;

	// 생성 실패 원인 요약을 주기적으로 로그에 남긴다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Debug")
	bool bLogDiagnostics = true;

	// 진단 요약 로그 간격이다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Debug", meta = (ClampMin = "1", Units = "s"))
	float DiagnosticLogInterval = 10.f;

	// 스포너가 지금 관리 중인 적 수를 반환한다.
	UFUNCTION(BlueprintPure, Category = "Enemy Spawner")
	int32 GetManagedEnemyCount() const { return ActiveEnemies.Num(); }

protected:
	// 게임 시작 시 갱신 타이머를 시작한다.
	virtual void BeginPlay() override;
	// 종료 시 타이머와 구독을 정리한다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// 설정을 검사하고 갱신을 시작한다.
	bool StartSpawning();
	// 주기 갱신의 본체다.
	void UpdateSpawner();
	// 항구 상태를 다시 계산하고 바뀌었으면 처리한다.
	void RefreshHarborState(APawn* CurrentPawn);
	// 입항·출항 상태 변화를 적용한다.
	void SetHarborState(bool bInHarbor);
	// 항구 겹침 방송을 받는다.
	UFUNCTION()
	void HandlePortStateChanged(FName PortID, APlayerShipPawn* Ship);
	// 적 격침 방송을 받는다.
	UFUNCTION()
	void HandleEnemyDestroyed(AEnemyShipPawn* EnemyShip);
	// 칸 하나의 결정적 배치를 계산한다.
	void PlanCell(const FIntPoint& Cell, FEnemySpawnCellPlan& Plan, const FCollisionQueryParams& Params);
	// 진단 요약을 출력하고 구간 집계를 비운다.
	void LogDiagnostics(const FVector& Focus, int32 LiveEnemies);
	// 계산된 칸 배치를 실제 액터로 만든다.
	bool SpawnCellEnemy(const FIntPoint& Cell, FEnemySpawnCellPlan& Plan);
	// 관리 중인 적 하나를 정리하며 필요하면 체력을 기억한다.
	void DespawnEntry(const FEnemySpawnActiveEntry& Entry);
	// 교전 중이 아닌 관리 적을 모두 정리한다.
	void DespawnIdleEnemies(const TCHAR* Reason);
	// 정리해도 되는 AI 상태인지 확인한다.
	static bool CanDespawnEnemy(const AEnemyShipPawn* Ship);
	// 칸과 후보 번호로 결정적 시드를 만든다.
	uint32 MakeCellSeed(const FIntPoint& Cell, int32 Candidate, uint32 Salt) const;
	// 수면과 워터 바디 목록, 지형 검사 높이를 준비한다.
	bool EnsurePlacementContext();
	// 후보 위치의 수면을 찾는다.
	bool FindWaterSurface(const FVector& Candidate, FVector& OutSurface) const;
	// 선체 주변까지 깊은 물이고 육지·장애물이 없는지 확인한다.
	bool IsShipPlacementValid(const FVector& Surface, const FCollisionQueryParams& Params, bool bIncludeDynamic, EEnemySpawnPlacementFail* OutFail = nullptr) const;
	// 배치 실패 원인을 진단 집계에 더한다.
	void CountPlacementFail(EEnemySpawnPlacementFail Fail, bool bAtActivation);
	// 항구 금지 반경 안인지 확인한다.
	bool IsNearPort(const FVector& Location) const;
	// 화면 시야 부피를 만든다.
	bool BuildSpawnViewFrustum(APlayerController* PlayerController, FConvexVolume& OutFrustum) const;

	// 갱신 타이머 핸들이다.
	FTimerHandle UpdateTimer;
	// 칸별 배치 결과다(현재 항차).
	TMap<FIntPoint, FEnemySpawnCellPlan> CellPlans;
	// 현재 항차에서 격침된 칸이다.
	TSet<FIntPoint> DefeatedCells;
	// 스포너가 실체화한 적 목록이다.
	TArray<FEnemySpawnActiveEntry> ActiveEnemies;
	// 수면 조회용 워터 바디 컴포넌트 목록이다.
	TArray<TWeakObjectPtr<UWaterBodyComponent>> WaterBodies;
	// 지형 검사 시작 높이다.
	double TerrainTraceTop = 0.;
	// 구독한 항구 목록이다.
	TArray<TWeakObjectPtr<APortArea>> BoundPorts;
	// 항구 판정 대상 플레이어 배다.
	TWeakObjectPtr<APlayerShipPawn> TrackedShip;
	// 현재 입항 상태다.
	bool bIsInHarbor = false;
	// 설정 오류나 중복으로 멈췄는지 기록한다.
	bool bStopped = false;
	// 갱신 재진입을 막는다.
	bool bIsUpdating = false;
	// 수면·지형 검사 준비를 마쳤는지 기록한다.
	bool bPlacementContextReady = false;
	// 시작 시점의 시드다(실행 중 변경 감지용).
	int32 StartedSeed = 0;
	// 시작 시점의 생성 버전이다(실행 중 변경 감지용).
	int32 StartedVersion = 0;
	// 시작 시점의 칸 크기다(실행 중 변경 감지용).
	float StartedCellSize = 0.f;
	// 진단 요약 구간 집계다.
	FEnemySpawnerDiagnostics Diag;
	// 마지막 진단 요약 출력 시각이다.
	double LastDiagnosticTime = -1.0;
	// 마지막으로 배치를 막은 지형 충돌 대상 이름이다.
	mutable FString LastTerrainBlocker;
	// 마지막으로 배치를 막은 장애물 충돌 대상 이름이다.
	mutable FString LastObstacleBlocker;
};
