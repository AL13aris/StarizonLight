// Fill out your copyright notice in the Description page of Project Settings.


// 자기 헤더를 가장 먼저 포함한다.
#include "Ship/EnemyShipSpawner.h"
// 생성할 적 함선 클래스를 사용한다.
#include "Ship/EnemyShipPawn.h"
// 적 AI 상태를 조회한다.
#include "Ship/EnemyShipAIController.h"
// 교전 상태와 격침 방송, 로그 카테고리를 사용한다.
#include "Ship/NavalCombatSubsystem.h"
// 항구 판정 대상인 플레이어 배를 사용한다.
#include "Ship/PlayerShipPawn.h"
// 재등장 체력 기억에 전투 컴포넌트를 사용한다.
#include "Ship/CombatComponent.h"
// 입출항 판정에 항구 액터를 사용한다.
#include "SystemManager/PortArea.h"
// 이어하기 항구 복원 대기 상태를 확인한다.
#include "SystemManager/StarizonGameInstance.h"
// 항구 입항 영역 박스를 사용한다.
#include "Components/BoxComponent.h"
// 충돌 검사 설정을 사용한다.
#include "CollisionQueryParams.h"
// 월드와 충돌 검사를 사용한다.
#include "Engine/World.h"
// 로컬 플레이어 화면 투영을 사용한다.
#include "Engine/LocalPlayer.h"
// 뷰포트 정보를 사용한다.
#include "Engine/GameViewportClient.h"
// 화면 시야 부피를 사용한다.
#include "ConvexVolume.h"
// 화면 투영 데이터를 사용한다.
#include "SceneView.h"
// 월드 액터 순회를 사용한다.
#include "EngineUtils.h"
// 생성 제외 볼륨을 사용한다.
#include "GameFramework/Volume.h"
// 플레이어 컨트롤러를 사용한다.
#include "GameFramework/PlayerController.h"
// 결정적 난수를 사용한다.
#include "Math/RandomStream.h"
// 타이머를 사용한다.
#include "TimerManager.h"
// 갱신 종료 시 진단 요약을 남기는 범위 종료 처리를 사용한다.
#include "Misc/ScopeExit.h"
// 워터 바디 액터를 사용한다.
#include "WaterBodyActor.h"
// 워터 바디 수면 조회를 사용한다.
#include "WaterBodyComponent.h"
// 워터 바디 조회 결과 자료형을 사용한다.
#include "WaterBodyTypes.h"

// 기본값을 설정한다.
AEnemyShipSpawner::AEnemyShipSpawner()
{
	// 타이머로 갱신하므로 매 프레임 Tick은 끈다.
	PrimaryActorTick.bCanEverTick = false;
	// 에디터에서 위치를 볼 수 있도록 기본 루트를 만든다.
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

// 게임 시작 시 격침 방송을 구독하고 갱신을 시작한다.
void AEnemyShipSpawner::BeginPlay()
{
	// 부모 시작 처리를 먼저 수행한다.
	Super::BeginPlay();
	// 게임 월드가 아니면 아무것도 하지 않는다.
	if (!GetWorld() || !GetWorld()->IsGameWorld())
	{
		return;
	}
	// 격침 방송을 구독해 그 항차의 칸을 소진 처리한다.
	if (UNavalCombatSubsystem* NavalCombat = GetWorld()->GetSubsystem<UNavalCombatSubsystem>())
	{
		NavalCombat->OnEnemyDestroyed.AddUniqueDynamic(this, &AEnemyShipSpawner::HandleEnemyDestroyed);
	}
	// 설정을 검사하고 타이머를 시작한다.
	StartSpawning();
}

// 종료 시 타이머와 구독을 정리한다.
void AEnemyShipSpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 갱신 타이머를 멈춘다.
	GetWorldTimerManager().ClearTimer(UpdateTimer);
	// 격침 방송 구독을 해제한다.
	if (UWorld* World = GetWorld())
	{
		if (UNavalCombatSubsystem* NavalCombat = World->GetSubsystem<UNavalCombatSubsystem>())
		{
			NavalCombat->OnEnemyDestroyed.RemoveDynamic(this, &AEnemyShipSpawner::HandleEnemyDestroyed);
		}
	}
	// 항구 방송 구독을 해제한다.
	for (const TWeakObjectPtr<APortArea>& Port : BoundPorts)
	{
		if (APortArea* PortActor = Port.Get())
		{
			PortActor->OnPortEntered.RemoveDynamic(this, &AEnemyShipSpawner::HandlePortStateChanged);
			PortActor->OnPortExited.RemoveDynamic(this, &AEnemyShipSpawner::HandlePortStateChanged);
		}
	}
	BoundPorts.Reset();
	// 관리 목록을 비운다. 레벨 종료 시 액터는 월드와 함께 정리된다.
	ActiveEnemies.Reset();
	// 부모 종료 처리를 수행한다.
	Super::EndPlay(EndPlayReason);
}

// 설정을 검사하고 갱신 타이머를 시작한다.
bool AEnemyShipSpawner::StartSpawning()
{
	// 꺼져 있으면 시작하지 않는다.
	if (!bSpawnEnabled)
	{
		UE_LOG(LogEnemyCombat, Log, TEXT("[EnemySpawner] %s disabled (bSpawnEnabled=false)."), *GetName());
		return false;
	}
	// 필수 설정과 거리 순서를 검사한다.
	FString Error;
	if (!EnemyShipClass)
	{
		Error = TEXT("EnemyShipClass is not set (assign BP_EnemyShipPawn)");
	}
	else if (MaxSpawnDistance <= MinSpawnDistance)
	{
		Error = TEXT("MaxSpawnDistance must be greater than MinSpawnDistance");
	}
	else if (DespawnDistance <= MaxSpawnDistance)
	{
		Error = TEXT("DespawnDistance must be greater than MaxSpawnDistance");
	}
	else if (CellSize <= 2.f * ShipClearanceRadius)
	{
		Error = TEXT("CellSize must be greater than twice ShipClearanceRadius");
	}
	if (!Error.IsEmpty())
	{
		bStopped = true;
		UE_LOG(LogEnemyCombat, Warning, TEXT("[EnemySpawner] %s stopped: %s."), *GetName(), *Error);
		return false;
	}
	// 같은 월드에서 이미 동작 중인 다른 스포너가 있으면 중복 생성을 막는다.
	for (TActorIterator<AEnemyShipSpawner> It(GetWorld()); It; ++It)
	{
		if (*It != this && !It->bStopped && It->UpdateTimer.IsValid())
		{
			bStopped = true;
			UE_LOG(LogEnemyCombat, Warning, TEXT("[EnemySpawner] %s stopped: another spawner (%s) already runs in this world."), *GetName(), *It->GetName());
			return false;
		}
	}
	// 시작 시점의 배치 설정을 기록한다.
	StartedSeed = WorldSeed;
	StartedVersion = GenerationVersion;
	StartedCellSize = CellSize;
	// 주기 갱신을 시작한다.
	GetWorldTimerManager().SetTimer(UpdateTimer, this, &AEnemyShipSpawner::UpdateSpawner, UpdateInterval, true);
	UE_LOG(LogEnemyCombat, Log, TEXT("[EnemySpawner] Started %s class=%s cell=%.0fm chance=%.0f%% range=%.0f..%.0fm despawn=%.0fm maxActive=%d portExclusion=%.0fm voyage=%d"),
		*GetName(), *GetNameSafe(EnemyShipClass.Get()), CellSize / 100.f, CellSpawnChance * 100.f, MinSpawnDistance / 100.f, MaxSpawnDistance / 100.f,
		DespawnDistance / 100.f, MaxActiveEnemies, PortExclusionRadius / 100.f, VoyageIndex);
	return true;
}

// 칸·후보 번호·용도별 값을 섞어 결정적 시드를 만든다.
uint32 AEnemyShipSpawner::MakeCellSeed(const FIntPoint& Cell, int32 Candidate, uint32 Salt) const
{
	uint32 Hash = GetTypeHash(StartedSeed);
	Hash = HashCombine(Hash, GetTypeHash(StartedVersion));
	Hash = HashCombine(Hash, GetTypeHash(VoyageIndex));
	Hash = HashCombine(Hash, GetTypeHash(Cell.X));
	Hash = HashCombine(Hash, GetTypeHash(Cell.Y));
	Hash = HashCombine(Hash, GetTypeHash(Candidate));
	return HashCombine(Hash, Salt);
}

// 워터 바디 목록과 지형 검사 시작 높이를 한 번 준비한다.
bool AEnemyShipSpawner::EnsurePlacementContext()
{
	// 이미 준비됐고 워터 바디가 유효하면 그대로 쓴다.
	WaterBodies.RemoveAll([](const TWeakObjectPtr<UWaterBodyComponent>& Body) { return !Body.IsValid(); });
	if (bPlacementContextReady && !WaterBodies.IsEmpty())
	{
		return true;
	}
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}
	WaterBodies.Reset();
	// 지형 검사는 최소한 스포너 높이 위에서 시작한다.
	TerrainTraceTop = GetActorLocation().Z + ObstacleCheckHeight;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		// 워터 바디는 수면 조회 목록에 넣는다.
		if (AWaterBody* WaterActor = Cast<AWaterBody>(*It))
		{
			if (UWaterBodyComponent* Body = WaterActor->GetWaterBodyComponent())
			{
				WaterBodies.Add(Body);
			}
			continue;
		}
		// 배를 막는 정적 충돌물의 가장 높은 위치를 지형 검사 시작 높이로 쓴다.
		TInlineComponentArray<UPrimitiveComponent*> Components;
		It->GetComponents(Components);
		for (const UPrimitiveComponent* Component : Components)
		{
			if (Component && Component->IsQueryCollisionEnabled() && Component->GetCollisionObjectType() == ECC_WorldStatic
				&& Component->GetCollisionResponseToChannel(ECC_PhysicsBody) == ECR_Block)
			{
				const double Top = Component->Bounds.GetBox().Max.Z;
				if (FMath::IsFinite(Top))
				{
					TerrainTraceTop = FMath::Max(TerrainTraceTop, Top + 100.);
				}
			}
		}
	}
	bPlacementContextReady = !WaterBodies.IsEmpty();
	if (!bPlacementContextReady)
	{
		UE_LOG(LogEnemyCombat, Warning, TEXT("[EnemySpawner] No WaterBody found; cannot place enemies."));
	}
	return bPlacementContextReady;
}

// 후보 위치에서 가장 높은 유효 수면을 찾는다.
bool AEnemyShipSpawner::FindWaterSurface(const FVector& Candidate, FVector& OutSurface) const
{
	bool bFound = false;
	const EWaterBodyQueryFlags Flags = EWaterBodyQueryFlags::ComputeLocation | EWaterBodyQueryFlags::ComputeDepth;
	for (const TWeakObjectPtr<UWaterBodyComponent>& WeakBody : WaterBodies)
	{
		UWaterBodyComponent* Water = WeakBody.Get();
		if (!Water)
		{
			continue;
		}
		// 워터 바디의 수면과 수심을 조회한다.
		const auto Query = Water->TryQueryWaterInfoClosestToWorldLocation(Candidate, Flags);
		if (!Query.HasValue() || Query.GetValue().IsInExclusionVolume())
		{
			continue;
		}
		const FWaterBodyQueryResult& Info = Query.GetValue();
		const FVector Plane = Info.GetWaterPlaneLocation();
		const float Depth = Info.GetWaterPlaneDepth();
		// 수심이 부족하면 얕은 곳으로 보고 제외한다.
		if (Plane.ContainsNaN() || !FMath::IsFinite(Depth) || Depth < MinWaterDepth)
		{
			continue;
		}
		// 수면 바로 아래 지점이 실제 물 충돌 영역 안인지 확인한다.
		const FVector Probe(Candidate.X, Candidate.Y, Plane.Z - 10.f);
		if (Water->IsWorldLocationInExclusionVolume(Probe))
		{
			continue;
		}
		bool bInside = false;
		for (UPrimitiveComponent* Collision : Water->GetCollisionComponents())
		{
			if (Collision && Collision->IsQueryCollisionEnabled()
				&& Collision->OverlapComponent(Probe, FQuat::Identity, FCollisionShape::MakeSphere(5.f)))
			{
				bInside = true;
				break;
			}
		}
		if (bInside && (!bFound || Plane.Z > OutSurface.Z))
		{
			OutSurface = FVector(Candidate.X, Candidate.Y, Plane.Z);
			bFound = true;
		}
	}
	return bFound;
}

// 선체 주변까지 깊은 물이고 육지·장애물이 없는지 확인한다.
bool AEnemyShipSpawner::IsShipPlacementValid(const FVector& Surface, const FCollisionQueryParams& Params, bool bIncludeDynamic, EEnemySpawnPlacementFail* OutFail) const
{
	// 실패 원인을 호출자에게 알리는 보조 함수다.
	const auto Fail = [OutFail](EEnemySpawnPlacementFail Reason)
	{
		if (OutFail)
		{
			*OutFail = Reason;
		}
		return false;
	};
	if (OutFail)
	{
		*OutFail = EEnemySpawnPlacementFail::None;
	}
	UWorld* World = GetWorld();
	if (!World)
	{
		return Fail(EEnemySpawnPlacementFail::Water);
	}
	// 제외 볼륨 안이면 거부한다.
	for (AVolume* Volume : ExclusionVolumes)
	{
		if (IsValid(Volume) && Volume->EncompassesPoint(Surface, ShipClearanceRadius))
		{
			return Fail(EEnemySpawnPlacementFail::Volume);
		}
	}
	// 선체 반경 둘레 네 지점도 같은 높이의 깊은 물이어야 한다.
	static const FVector2D RingOffsets[] = { FVector2D(1.0, 0.0), FVector2D(-1.0, 0.0), FVector2D(0.0, 1.0), FVector2D(0.0, -1.0) };
	for (const FVector2D& Offset : RingOffsets)
	{
		const FVector Ring = Surface + FVector(Offset.X * ShipClearanceRadius, Offset.Y * ShipClearanceRadius, 0.f);
		FVector RingSurface;
		if (!FindWaterSurface(Ring, RingSurface) || FMath::Abs(RingSurface.Z - Surface.Z) > 200.f)
		{
			return Fail(EEnemySpawnPlacementFail::Ring);
		}
	}
	// 배를 막는 첫 충돌 대상을 찾고, 진단용으로 액터·컴포넌트 이름을 남긴다.
	const auto FindSolidHit = [](const TArray<FHitResult>& Hits, FString& OutBlocker)
	{
		for (const FHitResult& Hit : Hits)
		{
			const UPrimitiveComponent* Component = Hit.GetComponent();
			if (Component && Component->GetCollisionResponseToChannel(ECC_PhysicsBody) == ECR_Block)
			{
				OutBlocker = FString::Printf(TEXT("%s.%s(z=%.0f)"), *GetNameSafe(Hit.GetActor()), *Component->GetName(), Hit.ImpactPoint.Z);
				return true;
			}
		}
		return false;
	};
	// 위에서 최소 수심까지 정적 지형이 걸리면 육지나 얕은 바닥으로 본다.
	TArray<FHitResult> Hits;
	const FVector TerrainStart(Surface.X, Surface.Y, FMath::Max(TerrainTraceTop, Surface.Z + ObstacleCheckHeight));
	World->LineTraceMultiByObjectType(Hits, TerrainStart, Surface - FVector(0.f, 0.f, MinWaterDepth), FCollisionObjectQueryParams(ECC_WorldStatic), Params);
	if (FindSolidHit(Hits, LastTerrainBlocker))
	{
		return Fail(EEnemySpawnPlacementFail::Terrain);
	}
	// 선체 반경 구를 내려 주변 장애물을 확인한다. 구 바닥이 최소 수심까지 닿도록 끝 높이를 정한다.
	FCollisionObjectQueryParams Objects(ECC_WorldStatic);
	if (bIncludeDynamic)
	{
		Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
		Objects.AddObjectTypesToQuery(ECC_PhysicsBody);
		Objects.AddObjectTypesToQuery(ECC_Pawn);
	}
	Hits.Reset();
	const FVector SweepStart = Surface + FVector(0.f, 0.f, ObstacleCheckHeight + ShipClearanceRadius);
	const FVector SweepEnd = Surface + FVector(0.f, 0.f, ShipClearanceRadius - MinWaterDepth);
	World->SweepMultiByObjectType(Hits, SweepStart, SweepEnd, FQuat::Identity, Objects, FCollisionShape::MakeSphere(ShipClearanceRadius), Params);
	if (FindSolidHit(Hits, LastObstacleBlocker))
	{
		return Fail(EEnemySpawnPlacementFail::Obstacle);
	}
	return true;
}

// 배치 실패 원인을 칸 계산용 또는 실체화용 집계에 더한다.
void AEnemyShipSpawner::CountPlacementFail(EEnemySpawnPlacementFail Fail, bool bAtActivation)
{
	const int32 Index = static_cast<int32>(Fail);
	if (Index <= 0 || Index >= 7)
	{
		return;
	}
	if (bAtActivation)
	{
		++Diag.ActivationFail[Index];
	}
	else
	{
		++Diag.PlanFail[Index];
	}
}

// 항구 위치나 입항 영역에서 금지 반경 안인지 확인한다.
bool AEnemyShipSpawner::IsNearPort(const FVector& Location) const
{
	const double RadiusSquared = FMath::Square(static_cast<double>(PortExclusionRadius));
	for (const TWeakObjectPtr<APortArea>& WeakPort : BoundPorts)
	{
		const APortArea* Port = WeakPort.Get();
		if (!Port)
		{
			continue;
		}
		// 항구 액터 위치 기준 수평 거리를 확인한다.
		if (FVector::DistSquared2D(Location, Port->GetActorLocation()) < RadiusSquared)
		{
			return true;
		}
		// 입항 영역 박스까지의 수평 거리를 확인한다.
		if (IsValid(Port->ArrivalArea.Get()))
		{
			const FBox Box = Port->ArrivalArea->Bounds.GetBox();
			const FVector Flat(Location.X, Location.Y, Box.GetCenter().Z);
			if (Box.ComputeSquaredDistanceToPoint(Flat) < RadiusSquared)
			{
				return true;
			}
		}
	}
	return false;
}

// 칸 하나의 결정적 배치를 계산한다.
void AEnemyShipSpawner::PlanCell(const FIntPoint& Cell, FEnemySpawnCellPlan& Plan, const FCollisionQueryParams& Params)
{
	// 칸 단위 확률을 먼저 굴린다. 실패하면 이 항차에서 이 칸은 비어 있다.
	if (!Plan.bPlanned && Plan.NextCandidate == 0)
	{
		FRandomStream ChanceRandom(static_cast<int32>(MakeCellSeed(Cell, -1, 0x43484e43u)));
		const float Roll = ChanceRandom.GetFraction();
		++Diag.CellsPlanned;
		if (Roll >= CellSpawnChance)
		{
			Plan.bPlanned = true;
			Plan.bHasEnemy = false;
			++Diag.CellsChanceRejected;
			if (bLogCellPlans)
			{
				UE_LOG(LogEnemyCombat, Log, TEXT("[EnemySpawner] Cell=(%d,%d) voyage=%d empty by chance (roll=%.2f >= %.2f)"), Cell.X, Cell.Y, VoyageIndex, Roll, CellSpawnChance);
			}
			return;
		}
	}
	// 이 칸의 후보별 탈락 원인을 센다(칸별 상세 로그용).
	int32 CellFails[7] = {};
	// 칸 가장자리에 선체가 걸치지 않도록 여유를 둔다.
	const double Margin = static_cast<double>(ShipClearanceRadius);
	const double Range = static_cast<double>(CellSize) - 2. * Margin;
	while (Plan.NextCandidate < MaxCandidateAttempts)
	{
		const int32 Candidate = Plan.NextCandidate++;
		FRandomStream PositionRandom(static_cast<int32>(MakeCellSeed(Cell, Candidate, 0x454e4d59u)));
		const double X = static_cast<double>(Cell.X) * CellSize + Margin + PositionRandom.GetFraction() * Range;
		const double Y = static_cast<double>(Cell.Y) * CellSize + Margin + PositionRandom.GetFraction() * Range;
		const float Yaw = PositionRandom.FRandRange(0.f, 360.f);
		FVector Surface;
		// 수면·항구 금지·선체 여유를 모두 통과한 첫 후보를 쓴다.
		EEnemySpawnPlacementFail Fail = EEnemySpawnPlacementFail::None;
		if (!FindWaterSurface(FVector(X, Y, GetActorLocation().Z), Surface))
		{
			Fail = EEnemySpawnPlacementFail::Water;
		}
		else if (IsNearPort(Surface))
		{
			Fail = EEnemySpawnPlacementFail::Port;
		}
		else
		{
			IsShipPlacementValid(Surface, Params, false, &Fail);
		}
		if (Fail != EEnemySpawnPlacementFail::None)
		{
			CountPlacementFail(Fail, false);
			++CellFails[static_cast<int32>(Fail)];
			continue;
		}
		Plan.bPlanned = true;
		Plan.bHasEnemy = true;
		Plan.Location = Surface;
		Plan.Yaw = Yaw;
		++Diag.CellsWithEnemy;
		if (bLogCellPlans)
		{
			UE_LOG(LogEnemyCombat, Log, TEXT("[EnemySpawner] Planned cell=(%d,%d) voyage=%d location=%s candidate=%d"), Cell.X, Cell.Y, VoyageIndex, *Surface.ToString(), Candidate);
		}
		return;
	}
	// 후보를 모두 소진하면 이 칸은 비어 있는 것으로 확정한다.
	Plan.bPlanned = true;
	Plan.bHasEnemy = false;
	++Diag.CellsNoValidSpot;
	if (bLogCellPlans)
	{
		UE_LOG(LogEnemyCombat, Log, TEXT("[EnemySpawner] Cell=(%d,%d) voyage=%d no valid spot in %d candidates: water=%d port=%d volume=%d ring=%d terrain=%d obstacle=%d lastTerrain=%s lastObstacle=%s"),
			Cell.X, Cell.Y, VoyageIndex, MaxCandidateAttempts, CellFails[1], CellFails[2], CellFails[3], CellFails[4], CellFails[5], CellFails[6],
			LastTerrainBlocker.IsEmpty() ? TEXT("-") : *LastTerrainBlocker, LastObstacleBlocker.IsEmpty() ? TEXT("-") : *LastObstacleBlocker);
	}
}

// 구간 집계를 한 줄로 출력하고 비운다.
void AEnemyShipSpawner::LogDiagnostics(const FVector& Focus, int32 LiveEnemies)
{
	// 현재 항차의 칸 기록 상태를 센다.
	int32 PlansWithEnemy = 0;
	double NearestPlanned = -1.;
	for (const TPair<FIntPoint, FEnemySpawnCellPlan>& Pair : CellPlans)
	{
		if (Pair.Value.bPlanned && Pair.Value.bHasEnemy && !DefeatedCells.Contains(Pair.Key))
		{
			++PlansWithEnemy;
			const double Distance = FVector::Dist2D(Focus, Pair.Value.Location);
			if (NearestPlanned < 0. || Distance < NearestPlanned)
			{
				NearestPlanned = Distance;
			}
		}
	}
	const int32* PF = Diag.PlanFail;
	const int32* AF = Diag.ActivationFail;
	// 현재 조종 폰(보행 캐릭터 또는 배)과 항구 판정에 쓰는 플레이어 배를 남긴다.
	const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	UE_LOG(LogEnemyCombat, Log, TEXT("[EnemySpawner] Diag %s pawn=%s trackedShip=%s chance=%.2f voyage=%d harbor=%d live=%d/%d managed=%d | updates=%d skip(noPawn=%d restore=%d harbor=%d cap=%d noWater=%d noView=%d) | cells planned=%d chanceEmpty=%d enemy=%d noSpot=%d totalKnown=%d enemyKnown=%d nearestEnemyPlan=%.0fm | planFail(water=%d port=%d volume=%d ring=%d terrain=%d obstacle=%d) | activation(band=%d view=%d spacing=%d sunk=%d water=%d ring=%d terrain=%d obstacle=%d spawned=%d spawnFail=%d) | lastTerrain=%s lastObstacle=%s player=(%.0f,%.0f)m"),
		*GetName(), *GetNameSafe(PC ? PC->GetPawn() : nullptr), *GetNameSafe(TrackedShip.Get()), CellSpawnChance, VoyageIndex, bIsInHarbor ? 1 : 0, LiveEnemies, MaxActiveEnemies, ActiveEnemies.Num(),
		Diag.Updates, Diag.SkipNoPawn, Diag.SkipPortRestore, Diag.SkipHarbor, Diag.SkipAtCap, Diag.SkipNoContext, Diag.SkipNoFrustum,
		Diag.CellsPlanned, Diag.CellsChanceRejected, Diag.CellsWithEnemy, Diag.CellsNoValidSpot, CellPlans.Num(), PlansWithEnemy, NearestPlanned / 100.,
		PF[1], PF[2], PF[3], PF[4], PF[5], PF[6],
		Diag.ActOutOfBand, Diag.ActCameraGate, Diag.ActSpacing, Diag.ActDefeated, AF[1], AF[4], AF[5], AF[6], Diag.Spawned, Diag.SpawnFailed,
		LastTerrainBlocker.IsEmpty() ? TEXT("-") : *LastTerrainBlocker, LastObstacleBlocker.IsEmpty() ? TEXT("-") : *LastObstacleBlocker,
		Focus.X / 100., Focus.Y / 100.);
	Diag = FEnemySpawnerDiagnostics();
}

// 계산된 칸 배치를 실제 적 액터로 만든다.
bool AEnemyShipSpawner::SpawnCellEnemy(const FIntPoint& Cell, FEnemySpawnCellPlan& Plan)
{
	UWorld* World = GetWorld();
	if (!World || !EnemyShipClass)
	{
		return false;
	}
	// 생성 위치가 곧 적의 원래 위치(Home)가 된다.
	const FTransform Transform(FRotator(0.f, Plan.Yaw, 0.f), Plan.Location + FVector(0.f, 0.f, SpawnHeightOffset));
	AEnemyShipPawn* Ship = World->SpawnActorDeferred<AEnemyShipPawn>(EnemyShipClass, Transform, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Ship)
	{
		UE_LOG(LogEnemyCombat, Warning, TEXT("[EnemySpawner] Spawn failed cell=(%d,%d)."), Cell.X, Cell.Y);
		return false;
	}
	Ship->FinishSpawning(Transform);
	if (!IsValid(Ship) || Ship->IsActorBeingDestroyed() || Ship->IsShipDestroyed())
	{
		return false;
	}
	// 체력 기억 옵션이면 정리 직전 체력으로 되돌린다.
	if (!bRestoreFullHealthOnReappear && Plan.RememberedHealth > 0.f)
	{
		if (UCombatComponent* Combat = Ship->FindComponentByClass<UCombatComponent>())
		{
			Combat->CurrentHealth = FMath::Clamp(Plan.RememberedHealth, 1.f, Combat->MaxHealth);
		}
	}
	Plan.RememberedHealth = -1.f;
	// 관리 목록에 추가한다.
	FEnemySpawnActiveEntry Entry;
	Entry.Ship = Ship;
	Entry.Cell = Cell;
	Entry.Voyage = VoyageIndex;
	ActiveEnemies.Add(Entry);
	UE_LOG(LogEnemyCombat, Log, TEXT("[EnemySpawner] Spawned %s cell=(%d,%d) voyage=%d location=%s health=%.0f managed=%d"),
		*Ship->GetName(), Cell.X, Cell.Y, VoyageIndex, *Transform.GetLocation().ToString(), Ship->GetEnemyCurrentHealth(), ActiveEnemies.Num());
	return true;
}

// 대기·회복 상태만 정리할 수 있다. 교전·추격·복귀·파괴 상태는 정리하지 않는다.
bool AEnemyShipSpawner::CanDespawnEnemy(const AEnemyShipPawn* Ship)
{
	if (!IsValid(Ship) || Ship->IsShipDestroyed())
	{
		return false;
	}
	const AEnemyShipAIController* AI = Cast<AEnemyShipAIController>(Ship->GetController());
	if (!AI)
	{
		return true;
	}
	const EEnemyShipAIState State = AI->GetAIState();
	return State == EEnemyShipAIState::Idle || State == EEnemyShipAIState::Recover;
}

// 관리 중인 적 하나를 정리한다.
void AEnemyShipSpawner::DespawnEntry(const FEnemySpawnActiveEntry& Entry)
{
	AEnemyShipPawn* Ship = Entry.Ship.Get();
	if (!Ship)
	{
		return;
	}
	// 체력 기억 옵션이면 같은 항차의 칸 기록에 남긴다.
	if (!bRestoreFullHealthOnReappear && Entry.Voyage == VoyageIndex)
	{
		if (FEnemySpawnCellPlan* Plan = CellPlans.Find(Entry.Cell))
		{
			Plan->RememberedHealth = Ship->GetEnemyCurrentHealth();
		}
	}
	UE_LOG(LogEnemyCombat, Log, TEXT("[EnemySpawner] Despawned %s cell=(%d,%d) voyage=%d health=%.0f"), *Ship->GetName(), Entry.Cell.X, Entry.Cell.Y, Entry.Voyage, Ship->GetEnemyCurrentHealth());
	// 자동 생성된 AI 컨트롤러가 남지 않도록 함께 제거한다.
	AController* Controller = Ship->GetController();
	Ship->Destroy();
	if (IsValid(Controller) && !Controller->IsA<APlayerController>())
	{
		Controller->Destroy();
	}
}

// 교전 중이 아닌 관리 적을 모두 정리한다.
void AEnemyShipSpawner::DespawnIdleEnemies(const TCHAR* Reason)
{
	int32 Removed = 0;
	for (int32 Index = ActiveEnemies.Num() - 1; Index >= 0; --Index)
	{
		const FEnemySpawnActiveEntry Entry = ActiveEnemies[Index];
		if (!Entry.Ship.IsValid())
		{
			ActiveEnemies.RemoveAtSwap(Index);
			continue;
		}
		if (CanDespawnEnemy(Entry.Ship.Get()))
		{
			ActiveEnemies.RemoveAtSwap(Index);
			DespawnEntry(Entry);
			++Removed;
		}
	}
	UE_LOG(LogEnemyCombat, Log, TEXT("[EnemySpawner] %s: removed %d idle enemies, kept %d in combat."), Reason, Removed, ActiveEnemies.Num());
}

// 적 격침 방송을 받아 그 항차의 칸을 소진 처리한다.
void AEnemyShipSpawner::HandleEnemyDestroyed(AEnemyShipPawn* EnemyShip)
{
	for (int32 Index = ActiveEnemies.Num() - 1; Index >= 0; --Index)
	{
		if (ActiveEnemies[Index].Ship.Get() != EnemyShip)
		{
			continue;
		}
		const FEnemySpawnActiveEntry Entry = ActiveEnemies[Index];
		ActiveEnemies.RemoveAtSwap(Index);
		// 같은 항차에서 생성한 적이면 그 칸을 이번 항차 동안 다시 생성하지 않는다.
		if (Entry.Voyage == VoyageIndex)
		{
			DefeatedCells.Add(Entry.Cell);
		}
		UE_LOG(LogEnemyCombat, Log, TEXT("[EnemySpawner] Enemy sunk %s cell=(%d,%d) voyage=%d; cell depleted for this voyage. managed=%d"),
			*GetNameSafe(EnemyShip), Entry.Cell.X, Entry.Cell.Y, Entry.Voyage, ActiveEnemies.Num());
		return;
	}
}

// 항구 겹침 방송을 받아 상태를 다시 계산한다.
void AEnemyShipSpawner::HandlePortStateChanged(FName PortID, APlayerShipPawn* Ship)
{
	if (bStopped || !GetWorld())
	{
		return;
	}
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	RefreshHarborState(PC ? PC->GetPawn() : nullptr);
}

// 플레이어 배가 어느 항구 입항 영역에든 겹치는지 다시 계산한다.
void AEnemyShipSpawner::RefreshHarborState(APawn* CurrentPawn)
{
	UWorld* World = GetWorld();
	if (!World || World->bIsTearingDown || bStopped)
	{
		return;
	}
	// 이어하기 항구 복원 중에는 판정하지 않는다.
	const UStarizonGameInstance* GI = Cast<UStarizonGameInstance>(GetGameInstance());
	if (GI && (GI->IsPortRestorePending() || !GI->GetPortRestoreError().IsEmpty()))
	{
		return;
	}
	// 조종 중인 배를 우선 추적하고, 없으면 월드의 유일한 플레이어 배를 찾는다.
	if (APlayerShipPawn* CurrentShip = Cast<APlayerShipPawn>(CurrentPawn))
	{
		TrackedShip = CurrentShip;
	}
	if (!TrackedShip.IsValid() || TrackedShip->GetWorld() != World)
	{
		TrackedShip.Reset();
		APlayerShipPawn* OnlyShip = nullptr;
		for (TActorIterator<APlayerShipPawn> It(World); It; ++It)
		{
			if (It->IsActorBeingDestroyed())
			{
				continue;
			}
			if (OnlyShip)
			{
				return;
			}
			OnlyShip = *It;
		}
		TrackedShip = OnlyShip;
	}
	// 항구 목록을 갱신하고 방송을 구독한다(항구 금지 반경 계산에도 사용).
	BoundPorts.RemoveAll([](const TWeakObjectPtr<APortArea>& Port) { return !Port.IsValid(); });
	bool bAnyHarbor = false;
	for (TActorIterator<APortArea> It(World); It; ++It)
	{
		APortArea* Port = *It;
		if (Port->IsActorBeingDestroyed() || Port->PortID.IsNone() || !IsValid(Port->ArrivalArea.Get()))
		{
			continue;
		}
		if (!BoundPorts.Contains(TWeakObjectPtr<APortArea>(Port)))
		{
			Port->OnPortEntered.AddUniqueDynamic(this, &AEnemyShipSpawner::HandlePortStateChanged);
			Port->OnPortExited.AddUniqueDynamic(this, &AEnemyShipSpawner::HandlePortStateChanged);
			BoundPorts.Add(Port);
		}
		if (TrackedShip.IsValid())
		{
			bAnyHarbor |= Port->ArrivalArea->IsOverlappingActor(TrackedShip.Get());
		}
	}
	if (!TrackedShip.IsValid())
	{
		return;
	}
	// 전투 중에는 입출항 상태를 바꾸지 않는다(통 스포너와 같은 규칙).
	if (const UNavalCombatSubsystem* NavalCombat = World->GetSubsystem<UNavalCombatSubsystem>(); NavalCombat && NavalCombat->IsPlayerInCombat())
	{
		return;
	}
	SetHarborState(bAnyHarbor);
}

// 입항이면 대기 적을 정리하고 생성을 멈추며, 출항이면 새 항차를 시작한다.
void AEnemyShipSpawner::SetHarborState(bool bInHarbor)
{
	if (bStopped || bIsInHarbor == bInHarbor)
	{
		return;
	}
	bIsInHarbor = bInHarbor;
	if (bInHarbor)
	{
		DespawnIdleEnemies(TEXT("Entered harbor"));
		return;
	}
	// 출항: 남은 대기 적을 정리하고 항차 번호와 배치·격침 기록을 새로 시작한다.
	DespawnIdleEnemies(TEXT("Departed harbor"));
	if (VoyageIndex == MAX_int32)
	{
		bStopped = true;
		UE_LOG(LogEnemyCombat, Warning, TEXT("[EnemySpawner] Voyage limit reached; spawner stopped."));
		return;
	}
	++VoyageIndex;
	CellPlans.Reset();
	DefeatedCells.Reset();
	UE_LOG(LogEnemyCombat, Log, TEXT("[EnemySpawner] Departed harbor; voyage=%d, cell plans and sunk records cleared."), VoyageIndex);
}

// 실제 화면 투영을 가장자리 여유만큼 넓힌 시야 부피를 만든다.
bool AEnemyShipSpawner::BuildSpawnViewFrustum(APlayerController* PlayerController, FConvexVolume& OutFrustum) const
{
	ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	if (!LocalPlayer || !LocalPlayer->ViewportClient || !LocalPlayer->ViewportClient->Viewport)
	{
		return false;
	}
	FSceneViewProjectionData ProjectionData;
	if (!LocalPlayer->GetProjectionData(LocalPlayer->ViewportClient->Viewport, ProjectionData) || !ProjectionData.IsValidViewRectangle())
	{
		return false;
	}
	FMatrix ViewProjection = ProjectionData.ComputeViewProjectionMatrix();
	if (ViewProjection.ContainsNaN())
	{
		return false;
	}
	// 화면 좌우·상하를 여유 비율만큼 넓힌다.
	const double ScreenScale = 1. / (1. + 2. * SpawnScreenMargin);
	for (int32 Row = 0; Row < 4; ++Row)
	{
		ViewProjection.M[Row][0] *= ScreenScale;
		ViewProjection.M[Row][1] *= ScreenScale;
	}
	GetViewFrustumBounds(OutFrustum, ViewProjection, true, true);
	return OutFrustum.Planes.Num() >= 4;
}

// 주기 갱신: 관리 목록 정리 → 입출항 → 거리 정리 → 칸 배치 → 1척 실체화.
void AEnemyShipSpawner::UpdateSpawner()
{
	UWorld* World = GetWorld();
	if (!World || World->bIsTearingDown || bStopped || bIsUpdating)
	{
		return;
	}
	// 실행 중 배치 설정이 바뀌면 결정성이 깨지므로 멈춘다.
	if (WorldSeed != StartedSeed || GenerationVersion != StartedVersion || CellSize != StartedCellSize)
	{
		bStopped = true;
		GetWorldTimerManager().ClearTimer(UpdateTimer);
		UE_LOG(LogEnemyCombat, Warning, TEXT("[EnemySpawner] Stopped: seed/version/cell size changed at runtime; restart the level."));
		return;
	}
	TGuardValue<bool> UpdateGuard(bIsUpdating, true);
	// 진단 요약에 쓸 플레이어 위치와 살아 있는 적 수다.
	FVector DiagFocus = FVector::ZeroVector;
	int32 DiagLive = -1;
	++Diag.Updates;
	// 어느 경로로 끝나든 간격이 지나면 진단 요약을 남긴다.
	ON_SCOPE_EXIT
	{
		const double Now = World->GetTimeSeconds();
		if (bLogDiagnostics && (LastDiagnosticTime < 0. || Now - LastDiagnosticTime >= DiagnosticLogInterval))
		{
			LastDiagnosticTime = Now;
			LogDiagnostics(DiagFocus, DiagLive);
		}
	};
	APlayerController* PC = World->GetFirstPlayerController();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!IsValid(Pawn))
	{
		++Diag.SkipNoPawn;
		return;
	}
	DiagFocus = Pawn->GetActorLocation();
	// 이어하기 항구 복원 중이면 판정과 생성을 미룬다.
	if (const UStarizonGameInstance* GI = Cast<UStarizonGameInstance>(GetGameInstance()); GI && (GI->IsPortRestorePending() || !GI->GetPortRestoreError().IsEmpty()))
	{
		++Diag.SkipPortRestore;
		return;
	}
	// 파괴되었거나 사라진 관리 적을 목록에서 뺀다. 격침 방송을 놓친 경우에도 칸을 소진 처리한다.
	for (int32 Index = ActiveEnemies.Num() - 1; Index >= 0; --Index)
	{
		const FEnemySpawnActiveEntry& Entry = ActiveEnemies[Index];
		const AEnemyShipPawn* Ship = Entry.Ship.Get();
		if (!Ship || Ship->IsShipDestroyed())
		{
			if (Ship && Entry.Voyage == VoyageIndex)
			{
				DefeatedCells.Add(Entry.Cell);
			}
			ActiveEnemies.RemoveAtSwap(Index);
		}
	}
	// 입출항 상태를 갱신한다.
	RefreshHarborState(Pawn);
	if (bStopped || bIsInHarbor)
	{
		++Diag.SkipHarbor;
		return;
	}
	const FVector Focus = Pawn->GetActorLocation();
	if (Focus.ContainsNaN() || FMath::Abs(Focus.X / CellSize) > MAX_int32 - 10. || FMath::Abs(Focus.Y / CellSize) > MAX_int32 - 10.)
	{
		return;
	}
	// 멀어진 대기·회복 적만 정리한다. 교전·추격·복귀 중인 적은 남긴다.
	const double DespawnSquared = FMath::Square(static_cast<double>(DespawnDistance));
	for (int32 Index = ActiveEnemies.Num() - 1; Index >= 0; --Index)
	{
		const FEnemySpawnActiveEntry Entry = ActiveEnemies[Index];
		AEnemyShipPawn* Ship = Entry.Ship.Get();
		if (Ship && FVector::DistSquared2D(Focus, Ship->GetActorLocation()) > DespawnSquared && CanDespawnEnemy(Ship))
		{
			ActiveEnemies.RemoveAtSwap(Index);
			DespawnEntry(Entry);
		}
	}
	// 수동 배치 적까지 포함해 살아 있는 적 수와 위치를 모은다.
	TArray<FVector> LiveEnemyLocations;
	for (TActorIterator<AEnemyShipPawn> It(World); It; ++It)
	{
		if (!It->IsActorBeingDestroyed() && !It->IsShipDestroyed())
		{
			LiveEnemyLocations.Add(It->GetActorLocation());
		}
	}
	DiagLive = LiveEnemyLocations.Num();
	if (LiveEnemyLocations.Num() >= MaxActiveEnemies)
	{
		++Diag.SkipAtCap;
		return;
	}
	if (!EnsurePlacementContext())
	{
		++Diag.SkipNoContext;
		return;
	}
	// 시야 부피를 준비한다. 실패하면 이번 갱신은 생성하지 않는다.
	FConvexVolume SpawnViewFrustum;
	if (bUseCameraSpawnGate && !BuildSpawnViewFrustum(PC, SpawnViewFrustum))
	{
		++Diag.SkipNoFrustum;
		return;
	}
	// 충돌 검사에서 물과 제외 볼륨, 자기 자신을 무시한다.
	FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyShipSpawner), false, this);
	for (const TWeakObjectPtr<UWaterBodyComponent>& Body : WaterBodies)
	{
		if (Body.IsValid())
		{
			Params.AddIgnoredActor(Body->GetOwner());
		}
	}
	for (AVolume* Volume : ExclusionVolumes)
	{
		if (IsValid(Volume))
		{
			Params.AddIgnoredActor(Volume);
		}
	}
	// 생성 거리 안에 걸치는 칸을 가까운 순서로 모은다.
	const FIntPoint Center(FMath::FloorToInt(Focus.X / CellSize), FMath::FloorToInt(Focus.Y / CellSize));
	const int32 Radius = FMath::CeilToInt(MaxSpawnDistance / CellSize) + 1;
	const double MaxDistanceSquared = FMath::Square(static_cast<double>(MaxSpawnDistance));
	TArray<FIntPoint> NearbyCells;
	for (int32 X = -Radius; X <= Radius; ++X)
	{
		for (int32 Y = -Radius; Y <= Radius; ++Y)
		{
			const FIntPoint Cell(Center.X + X, Center.Y + Y);
			const double MinX = static_cast<double>(Cell.X) * CellSize;
			const double MinY = static_cast<double>(Cell.Y) * CellSize;
			const FVector Closest(FMath::Clamp(Focus.X, MinX, MinX + CellSize), FMath::Clamp(Focus.Y, MinY, MinY + CellSize), Focus.Z);
			if (FVector::DistSquared2D(Focus, Closest) <= MaxDistanceSquared)
			{
				NearbyCells.Add(Cell);
			}
		}
	}
	NearbyCells.Sort([Center](const FIntPoint& A, const FIntPoint& B)
	{
		const int64 AD = FMath::Square(static_cast<int64>(A.X) - Center.X) + FMath::Square(static_cast<int64>(A.Y) - Center.Y);
		const int64 BD = FMath::Square(static_cast<int64>(B.X) - Center.X) + FMath::Square(static_cast<int64>(B.Y) - Center.Y);
		return AD != BD ? AD < BD : (A.X != B.X ? A.X < B.X : A.Y < B.Y);
	});
	// 아직 계산하지 않은 칸을 예산만큼 계산한다. 기록은 항차 동안 유지되어 맵 전역에서 같은 결과를 낸다.
	int32 PlannedThisUpdate = 0;
	for (const FIntPoint& Cell : NearbyCells)
	{
		if (PlannedThisUpdate >= MaxCellPlansPerUpdate)
		{
			break;
		}
		FEnemySpawnCellPlan* Plan = CellPlans.Find(Cell);
		if (!Plan)
		{
			if (CellPlans.Num() >= 4096)
			{
				continue;
			}
			Plan = &CellPlans.Add(Cell);
		}
		if (Plan->bPlanned)
		{
			continue;
		}
		++PlannedThisUpdate;
		PlanCell(Cell, *Plan, Params);
	}
	// 실체화 조건을 통과한 가장 가까운 칸 하나만 생성한다.
	const double MinDistanceSquared = FMath::Square(static_cast<double>(MinSpawnDistance));
	const double VisibleMinDistance = FMath::Lerp(static_cast<double>(MinSpawnDistance), static_cast<double>(MaxSpawnDistance), static_cast<double>(VisibleSpawnDistanceRatio));
	const double VisibleMinDistanceSquared = FMath::Square(VisibleMinDistance);
	const double SpacingSquared = FMath::Square(static_cast<double>(MinEnemySpacing));
	for (const FIntPoint& Cell : NearbyCells)
	{
		FEnemySpawnCellPlan* Plan = CellPlans.Find(Cell);
		if (!Plan || !Plan->bPlanned || !Plan->bHasEnemy)
		{
			continue;
		}
		if (DefeatedCells.Contains(Cell))
		{
			++Diag.ActDefeated;
			continue;
		}
		// 이번 항차에서 이미 실체화된 칸이면 건너뛴다.
		const bool bAlreadyActive = ActiveEnemies.ContainsByPredicate([this, &Cell](const FEnemySpawnActiveEntry& Entry)
		{
			return Entry.Cell == Cell && Entry.Voyage == VoyageIndex;
		});
		if (bAlreadyActive)
		{
			continue;
		}
		// 플레이어와의 거리 띠를 확인한다.
		const double DistanceSquared = FVector::DistSquared2D(Focus, Plan->Location);
		if (DistanceSquared < MinDistanceSquared || DistanceSquared > MaxDistanceSquared)
		{
			++Diag.ActOutOfBand;
			continue;
		}
		// 가까운데 화면에 보이는 위치면 갑자기 나타나지 않도록 미룬다.
		if (bUseCameraSpawnGate && DistanceSquared < VisibleMinDistanceSquared && SpawnViewFrustum.IntersectSphere(Plan->Location, SpawnVisibilityRadius))
		{
			++Diag.ActCameraGate;
			continue;
		}
		// 다른 적(수동 배치 포함)과의 간격을 확인한다.
		const bool bTooClose = LiveEnemyLocations.ContainsByPredicate([Plan, SpacingSquared](const FVector& Other)
		{
			return FVector::DistSquared2D(Plan->Location, Other) < SpacingSquared;
		});
		if (bTooClose)
		{
			++Diag.ActSpacing;
			continue;
		}
		// 생성 직전에 수면 높이와 동적 장애물까지 다시 확인한다.
		FVector Surface;
		if (!FindWaterSurface(Plan->Location, Surface) || FMath::Abs(Surface.Z - Plan->Location.Z) > 50.f)
		{
			CountPlacementFail(EEnemySpawnPlacementFail::Water, true);
			continue;
		}
		EEnemySpawnPlacementFail Fail = EEnemySpawnPlacementFail::None;
		if (!IsShipPlacementValid(Surface, Params, true, &Fail))
		{
			CountPlacementFail(Fail, true);
			if (bLogCellPlans)
			{
				UE_LOG(LogEnemyCombat, Log, TEXT("[EnemySpawner] Activation blocked cell=(%d,%d) reason=%d lastObstacle=%s"), Cell.X, Cell.Y, static_cast<int32>(Fail), LastObstacleBlocker.IsEmpty() ? TEXT("-") : *LastObstacleBlocker);
			}
			continue;
		}
		if (SpawnCellEnemy(Cell, *Plan))
		{
			++Diag.Spawned;
		}
		else
		{
			++Diag.SpawnFailed;
		}
		return;
	}
}
