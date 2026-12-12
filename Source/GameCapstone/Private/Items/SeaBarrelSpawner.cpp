// 생성 관리자의 클래스 선언과 설정 자료형을 사용한다.
#include "Items/SeaBarrelSpawner.h"
// 실제로 생성할 통 클래스와 내용물 초기화 함수를 사용한다.
#include "Items/FloatingBarrel.h"
// 충돌 검사에서 검색할 대상과 무시할 액터를 지정한다.
#include "CollisionQueryParams.h"
// 생성 해역의 범위를 나타내는 박스 컴포넌트를 사용한다.
#include "Components/BoxComponent.h"
// 통 클래스의 루트가 정적 메쉬인지 검사한다.
#include "Components/StaticMeshComponent.h"
// 정적 메쉬 에셋의 물리 충돌 정보를 확인한다.
#include "Engine/StaticMesh.h"
// 현재 월드에서 충돌 검사와 통 액터 생성을 수행한다.
#include "Engine/World.h"
// 화면 투영에 필요한 실제 게임 뷰포트를 얻는다.
#include "Engine/GameViewportClient.h"
// 로컬 플레이어의 카메라 투영 정보를 읽는다.
#include "Engine/LocalPlayer.h"
// 시야 영역과 통 주변 구의 겹침을 검사한다.
#include "ConvexVolume.h"
// 현재 화면의 시야·투영 행렬을 사용한다.
#include "SceneView.h"
// 현재 월드의 물 영역·통·생성 관리자를 순회한다.
#include "EngineUtils.h"
// 통을 생성하지 않을 제외 볼륨을 검사한다.
#include "GameFramework/Volume.h"
// 현재 조종 Pawn을 찾을 플레이어 컨트롤러를 사용한다.
#include "GameFramework/PlayerController.h"
// 조종 Pawn의 월드 위치를 읽는다.
#include "GameFramework/Pawn.h"
// 배 탑승과 하선 뒤에도 실제 항구 겹침을 추적한다.
#include "Ship/PlayerShipPawn.h"
// 실제 입출항 박스와 항구 이벤트를 사용한다.
#include "SystemManager/PortArea.h"
// 저장 항구 복원 중에는 생성과 항차 전이를 보류한다.
#include "SystemManager/StarizonGameInstance.h"
// 고정 시드로 재현 가능한 난수 스트림을 만든다.
#include "Math/RandomStream.h"
// 통 메쉬에 단순 충돌 형상이 있는지 확인한다.
#include "PhysicsEngine/BodySetup.h"
// 함수 실행 중 상태를 바꾸고 종료 시 되돌리는 가드를 사용한다.
#include "Templates/UnrealTemplate.h"
// 게임 시작 후 잠시 기다렸다가 생성하는 타이머를 사용한다.
#include "TimerManager.h"
// 월드에 배치된 물 영역 액터를 찾는다.
#include "WaterBodyActor.h"
// 물 영역 컴포넌트에서 수면·깊이·충돌 범위를 조회한다.
#include "WaterBodyComponent.h"
// 물 조회 플래그와 수면 조회 결과 자료형을 사용한다.
#include "WaterBodyTypes.h"
// 전투 중 입출항 판정을 보류하기 위해 해상 전투 서브시스템을 사용한다.
#include "Ship/NavalCombatSubsystem.h"

// 해역 생성 관리자의 컴포넌트와 기본 설정을 만드는 생성자다.
ASeaBarrelSpawner::ASeaBarrelSpawner()
// 생성자의 초기 설정 범위를 시작한다.
{
    // 한 번만 생성하므로 매 프레임 실행되는 액터 틱을 사용하지 않는다.
    PrimaryActorTick.bCanEverTick = false;
    // 생성 범위를 편집할 박스 컴포넌트를 기본 하위 객체로 만든다.
    SpawnArea = CreateDefaultSubobject<UBoxComponent>(TEXT("SpawnArea"));
    // 박스를 액터 루트로 삼아 액터 이동·회전·크기로 해역을 조절한다.
    SetRootComponent(SpawnArea);
    // 박스의 반폭을 X·Y 5000cm, Z 500cm로 설정한다.
    SpawnArea->InitBoxExtent(FVector(5000.f, 5000.f, 500.f));
    // 이 박스는 범위 계산용이므로 물리·쿼리 충돌을 모두 끈다.
    SpawnArea->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    // 박스에 접근해도 오버랩 이벤트를 발생시키지 않는다.
    SpawnArea->SetGenerateOverlapEvents(false);
    // 생성 범위 박스가 길찾기 정보를 바꾸지 않게 한다.
    SpawnArea->SetCanEverAffectNavigation(false);
    // 게임 화면에서는 생성 범위 박스를 숨긴다.
    SpawnArea->SetHiddenInGame(true);
    // 에디터에서 생성 범위를 식별하기 쉽도록 청록색으로 표시한다.
    SpawnArea->ShapeColor = FColor(0, 200, 255);
    // 에디터에서 박스 윤곽선을 읽기 쉽도록 두껍게 표시한다.
    SpawnArea->SetLineThickness(2.f);

    // 아래 값은 시험용 초기 밸런스이며 생성 관리자 BP나 배치 인스턴스에서 바꿀 수 있다.
    // 밀의 등장 가중치와 수량 범위를 담을 항목을 만든다.
    FSeaBarrelLootEntry Wheat;
    // 기존 인벤토리에서 사용하는 밀 품목 ID를 지정한다.
    Wheat.ItemID = TEXT("Wheat");
    // 밀의 상대 등장 가중치를 60으로 둔다.
    Wheat.Weight = 60.f;
    // 밀이 선택되면 최소 5개를 지급하도록 설정한다.
    Wheat.MinQuantity = 5;
    // 밀이 선택되면 최대 15개를 지급하도록 설정한다.
    Wheat.MaxQuantity = 15;
    // 완성한 밀 항목을 추첨 목록에 넣는다.
    LootTable.Add(Wheat);
    // 천의 등장 가중치와 수량 범위를 담을 항목을 만든다.
    FSeaBarrelLootEntry Cloth;
    // 기존 인벤토리에서 사용하는 천 품목 ID를 지정한다.
    Cloth.ItemID = TEXT("Cloth");
    // 천의 상대 등장 가중치를 40으로 둔다.
    Cloth.Weight = 40.f;
    // 천이 선택되면 최소 2개를 지급하도록 설정한다.
    Cloth.MinQuantity = 2;
    // 천이 선택되면 최대 8개를 지급하도록 설정한다.
    Cloth.MaxQuantity = 8;
    // 완성한 천 항목을 추첨 목록에 넣는다.
    LootTable.Add(Cloth);
// 생성자의 초기 설정을 끝낸다.
}

// 게임 시작 시 자동 생성 타이머를 준비하는 함수다.
void ASeaBarrelSpawner::BeginPlay()
// 게임 시작 처리 범위를 시작한다.
{
    // 부모 액터의 기본 게임 시작 처리를 실행한다.
    Super::BeginPlay();
    // 시작 시 자동 생성 옵션이 켜져 있는지 확인한다.
    if (bGenerateOnBeginPlay)
    // 자동 생성 옵션이 켜진 경우의 처리를 시작한다.
    {
        // 배치된 Water 액터 초기화를 잠시 기다리며 플레이어나 메인맵에 의존하지 않는다.
        // 시작 지연은 최소 0.01초로 보정하고 비정상 실수 값이면 0.25초를 사용한다.
        const float Delay = FMath::IsFinite(StartupDelay) ? FMath::Max(0.01f, StartupDelay) : 0.25f;
        // 이 액터의 시작 타이머를 월드 타이머 관리자에 등록한다.
        GetWorldTimerManager().SetTimer(StartupTimer, this,
            // 지연 뒤 생성 함수를 한 번 호출하도록 지정하며 반복 실행은 끈다.
            &ASeaBarrelSpawner::HandleStartupGeneration, Delay, false);
    // 자동 생성 타이머 등록을 끝낸다.
    }
// 게임 시작 처리를 끝낸다.
}

// 시작 지연 타이머가 호출하는 진입 함수다.
void ASeaBarrelSpawner::HandleStartupGeneration()
// 타이머 콜백 처리를 시작한다.
{
    // 설정 검증과 후보 검사까지 포함한 실제 통 생성을 요청한다.
    GenerateBarrels();
// 타이머 콜백 처리를 끝낸다.
}

// 액터 제거나 월드 종료 시 타이머와 생성한 통을 정리하는 함수다.
void ASeaBarrelSpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
// 관리자 종료 처리를 시작한다.
{
    // 종료 중에는 반복 생성 작업이 다시 시작되지 않게 한다.
    bNearbyStopped = true;
    // 최초 실행 예약을 취소한다.
    GetWorldTimerManager().ClearTimer(StartupTimer);
    // 주변 구역 반복 갱신도 취소한다.
    GetWorldTimerManager().ClearTimer(NearbyTimer);
    // 살아 있는 항구의 이벤트 연결을 제거한다.
    for (const TWeakObjectPtr<APortArea>& WeakPort : BoundPorts)
    // 구독했던 항구 하나를 정리한다.
    {
        // 이미 언로드된 항구는 건너뛴다.
        if (APortArea* Port = WeakPort.Get())
        // 두 입출항 이벤트의 연결을 해제한다.
        {
            // 입항 알림을 더 이상 받지 않는다.
            Port->OnPortEntered.RemoveDynamic(this, &ASeaBarrelSpawner::HandlePortStateChanged);
            // 출항 알림도 더 이상 받지 않는다.
            Port->OnPortExited.RemoveDynamic(this, &ASeaBarrelSpawner::HandlePortStateChanged);
        // 항구 이벤트 해제를 마친다.
        }
    // 전체 구독 해제를 마친다.
    }
    // 항구와 배의 약한 참조를 비운다.
    BoundPorts.Reset();
    // 이전 월드의 배를 보관하지 않는다.
    TrackedShip.Reset();
    // 남은 통을 회수로 처리하지 않고 정리한다.
    ClearActiveBarrels();
    // 기본 액터 종료 처리를 이어간다.
    Super::EndPlay(EndPlayReason);
// 관리자 종료 처리를 마친다.
}

// 생성 클래스와 배치·내용물 설정을 검사한다.
bool ASeaBarrelSpawner::ValidateSettings(FString& OutError) const
// 설정 검증 범위를 시작한다.
{
    // 사용자가 지정한 통 생성 클래스를 얻는다.
    const UClass* Class = BarrelClass.Get();
    // 클래스가 없거나 생성할 수 없는 추상·폐기·교체된 클래스인지 검사한다.
    if (!Class || Class->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists))
        // 실제로 생성 가능한 통 BP를 지정해야 한다는 오류를 남긴다.
        OutError = TEXT("Set Barrel Class to a concrete FloatingBarrel BP with its mesh assigned.");
    // 목표 생성 개수가 허용 범위인 1개부터 200개 사이인지 검사한다.
    else if (TargetBarrelCount < 1 || TargetBarrelCount > 200
        // 시도 횟수가 목표 개수 이상·5000 이하이고 생성 버전이 양수인지 함께 검사한다.
        || MaxCandidateAttempts < TargetBarrelCount || MaxCandidateAttempts > 5000 || GenerationVersion < 1)
        // 개수·시도 횟수·버전의 허용 범위를 오류 메시지로 남긴다.
        OutError = TEXT("Count must be 1..200; attempts must be count..5000; version must be positive.");
    // 통 간격이 유한한 양수인지 검사한다.
    else if (!FMath::IsFinite(MinBarrelSpacing) || MinBarrelSpacing <= 0.f
        // 최소 수심이 유한한 양수인지 이어서 검사한다.
        || !FMath::IsFinite(MinWaterDepth) || MinWaterDepth <= 0.f
        // 주변 장애물을 검사할 반경이 유한한 양수인지 이어서 검사한다.
        || !FMath::IsFinite(SpawnClearanceRadius) || SpawnClearanceRadius <= 0.f
        // 수면 위 장애물 검사 높이가 유한한 양수인지 이어서 검사한다.
        || !FMath::IsFinite(ObstacleCheckHeight) || ObstacleCheckHeight <= 0.f
        // 수면 기준 생성 높이가 유한하고 절댓값 1000cm 이내인지 검사한다.
        || !FMath::IsFinite(SpawnHeightOffset) || FMath::Abs(SpawnHeightOffset) > 1000.f)
        // 거리 또는 생성 높이 설정이 잘못되었다는 오류를 남긴다.
        OutError = TEXT("Placement distances must be finite and positive; height offset must be within +/-1000 cm.");
    // 생성 박스가 존재하고 그 변환에 비정상 수치가 없는지 검사한다.
    else if (!SpawnArea || SpawnArea->GetComponentTransform().ContainsNaN()
        // 실제 크기를 반영한 생성 박스의 X·Y 반폭이 양수인지 검사한다.
        || SpawnArea->GetScaledBoxExtent().X <= 0.f || SpawnArea->GetScaledBoxExtent().Y <= 0.f
        // 박스가 거의 수평인지 확인하여 기울어진 해역 생성을 막는다.
        || FVector::DotProduct(SpawnArea->GetUpVector(), FVector::UpVector) < 0.999f)
        // 박스 범위와 수평 배치를 수정해야 한다는 오류를 남긴다.
        OutError = TEXT("SpawnArea must have positive XY extents and remain horizontal (yaw is allowed).");
    // 물 영역을 직접 지정했다면 유효하고 같은 월드에 속하는지 검사한다.
    else if (WaterBody && (!IsValid(WaterBody) || WaterBody->GetWorld() != GetWorld()))
        // 현재 월드의 물 영역을 지정해야 한다는 오류를 남긴다.
        OutError = TEXT("Assigned Water Body must belong to this world.");
    // 기본 생성 설정을 통과했으면 통 외형과 내용물 설정을 검사한다.
    else
    // 통 클래스와 내용물의 추가 검증 범위를 시작한다.
    {
        // 통을 생성하지 않고도 기본 외형을 확인할 클래스 기본 객체를 얻는다.
        const AFloatingBarrel* Defaults = Class->GetDefaultObject<AFloatingBarrel>();
        // 기본 객체의 루트가 정적 메쉬 컴포넌트인지 확인한다.
        const UStaticMeshComponent* Mesh = Defaults ? Cast<UStaticMeshComponent>(Defaults->GetRootComponent()) : nullptr;
        // 루트에 메쉬가 지정되어 있으면 해당 에셋의 충돌 설정을 얻는다.
        const UBodySetup* Body = Mesh && Mesh->GetStaticMesh() ? Mesh->GetStaticMesh()->GetBodySetup() : nullptr;
        // 충돌 설정이 없거나 단순 충돌 형상이 전혀 없는지 검사한다.
        if (!Body || Body->AggGeom.GetElementCount() == 0)
        // 부력용 물리 형상이 준비되지 않은 경우의 실패 처리를 시작한다.
        {
            // 메쉬와 단순 충돌이 있는 기존 통 BP를 지정하라는 오류를 남긴다.
            OutError = TEXT("Barrel Class needs a static mesh root with simple collision. Assign the existing BP_FloatingBarrel, not the native empty class.");
            // 통 외형이 준비되지 않았으므로 설정 검증을 실패로 끝낸다.
            return false;
        // 물리 형상 검증의 실패 처리를 끝낸다.
        }
        // 추첨에 사용할 가중치 합을 계산할 변수를 준비한다.
        double TotalWeight = 0.;
        // 등록된 모든 내용물 후보를 순회한다.
        for (const FSeaBarrelLootEntry& Entry : LootTable)
        // 내용물 후보 하나의 검증을 시작한다.
        {
            // 가중치가 비정상 실수 값이거나 음수인지 검사한다.
            if (!FMath::IsFinite(Entry.Weight) || Entry.Weight < 0.f)
            // 가중치가 잘못된 경우의 실패 처리를 시작한다.
            {
                // 가중치는 유한한 0 이상 값이어야 한다는 오류를 남긴다.
                OutError = TEXT("Loot weights must be finite and nonnegative.");
                // 잘못된 가중치로 추첨하지 않도록 검증을 실패로 끝낸다.
                return false;
            // 가중치 오류 처리를 끝낸다.
            }
            // 가중치가 0이면 비활성 항목이므로 나머지 검사를 건너뛴다.
            if (Entry.Weight == 0.f) continue;
            // 활성 품목의 ID가 비어 있거나 최소 수량이 1보다 작은지 검사한다.
            if (Entry.ItemID.IsNone() || Entry.MinQuantity < 1
                // 최대 수량이 최소보다 작거나 100만을 넘는지도 검사한다.
                || Entry.MaxQuantity < Entry.MinQuantity || Entry.MaxQuantity > 1000000)
            // 품목 ID 또는 수량 범위가 잘못된 경우의 처리를 시작한다.
            {
                // 활성 품목에 필요한 ID와 수량 범위를 오류로 남긴다.
                OutError = TEXT("Enabled loot needs an Item ID and quantity range 1 <= min <= max <= 1000000.");
                // 잘못된 내용물로 생성하지 않도록 검증을 실패로 끝낸다.
                return false;
            // 품목 ID·수량 범위의 오류 처리를 끝낸다.
            }
            // 유효한 활성 항목의 가중치를 합산한다.
            TotalWeight += Entry.Weight;
        // 현재 내용물 항목의 검증을 끝낸다.
        }
        // 가중치 합이 비정상 값이거나 선택할 양수 가중치가 없는지 검사한다.
        if (!FMath::IsFinite(TotalWeight) || TotalWeight <= 0.)
            // 추첨 가능한 양수 가중치 항목이 필요하다는 오류를 남긴다.
            OutError = TEXT("Loot Table must contain at least one entry with positive weight.");
    // 통 클래스와 내용물의 추가 검증을 끝낸다.
    }
    // 오류 설명이 비어 있으면 모든 설정이 유효하다고 반환한다.
    return OutError.IsEmpty();
// 설정 검증 함수를 끝낸다.
}

// 후보 번호와 용도별 구분값으로 재현 가능한 32비트 시드를 만드는 함수다.
uint32 ASeaBarrelSpawner::MakeCandidateSeed(int32 CandidateIndex, uint32 StreamSalt) const
// 고정 구역의 기존 시드 호출을 유지한다.
{
    // 기존 RegionCoordinate를 명시적인 구역 시드 계산에 전달한다.
    return MakeRegionCandidateSeed(RegionCoordinate, CandidateIndex, StreamSalt);
// 고정 구역 시드 전달을 마친다.
}

// 구역과 후보 번호에 따른 독립적인 난수를 계산한다.
uint32 ASeaBarrelSpawner::MakeRegionCandidateSeed(const FIntPoint& Region, int32 CandidateIndex, uint32 StreamSalt) const
// 구역 시드 계산을 시작한다.
{
    // 고정 크기 정수로 시드를 혼합한다.
    uint32 Hash = 2166136261u;
    // 월드 시드와 생성 버전을 부호 없는 32비트 값으로 준비한다.
    const uint32 Values[] = {static_cast<uint32>(WorldSeed), static_cast<uint32>(GenerationVersion),
        // 구역 X·Y 좌표도 시드 입력에 포함하여 지역을 구분한다.
        static_cast<uint32>(Region.X), static_cast<uint32>(Region.Y),
        // 고정 후보 번호와 스트림 용도값을 포함하여 후보와 추첨 용도를 구분한다.
        static_cast<uint32>(CandidateIndex), StreamSalt};
    // 준비한 시드 입력 정수들을 정해진 순서대로 순회한다.
    for (uint32 Value : Values)
    // 입력 정수 하나를 해시에 반영하는 범위를 시작한다.
    {
        // 각 32비트 정수를 낮은 바이트부터 네 번 나누어 처리한다.
        for (uint32 Byte = 0; Byte < 4; ++Byte)
        // 한 바이트의 해시 혼합을 시작한다.
        {
            // 현재 바이트를 추출하여 기존 해시에 XOR로 섞는다.
            Hash ^= (Value >> (Byte * 8)) & 0xffu;
            // FNV 혼합 상수를 곱하고 32비트 정수 범위에서 결과를 순환시킨다.
            Hash *= 16777619u;
        // 현재 바이트의 혼합을 끝낸다.
        }
    // 현재 입력 정수의 혼합을 끝낸다.
    }
    // 같은 입력에서 같은 결과를 내는 최종 시드를 반환한다.
    // 주변 모드에만 항차 번호를 추가해 고정 모드의 기존 결과를 유지한다.
    if (bGenerateAroundPlayer)
    // 새 항차를 고정 후보 시드에 반영한다.
    {
        // 항차를 네 바이트로 나누어 기존 정수 혼합 규칙을 적용한다.
        for (uint32 Byte = 0; Byte < 4; ++Byte)
        // 한 바이트를 혼합한다.
        {
            // 항차의 해당 바이트를 현재 해시에 반영한다.
            Hash ^= (static_cast<uint32>(VoyageIndex) >> (Byte * 8)) & 0xffu;
            // 다음 입력과 구분되도록 해시를 갱신한다.
            Hash *= 16777619u;
        // 바이트 혼합을 마친다.
        }
    // 항차 반영을 마친다.
    }
    // 후보별로 완성한 시드를 반환한다.
    return Hash;
// 후보별 시드 계산 함수를 끝낸다.
}

// 후보 번호로 품목을 고르고 품목 ID를 출력하는 함수 선언을 시작한다.
void ASeaBarrelSpawner::ChooseLoot(int32 CandidateIndex, FName& OutItemID, int32& OutQuantity, bool& bOutTradeGood) const
// 기존 고정 구역 보상 선택을 전달한다.
{
    // 기존 좌표를 사용해 같은 보상 규칙을 호출한다.
    ChooseRegionLoot(RegionCoordinate, CandidateIndex, OutItemID, OutQuantity, bOutTradeGood);
// 고정 구역 보상 전달을 마친다.
}

// 지정된 구역과 후보의 품목 및 수량을 선택한다.
void ASeaBarrelSpawner::ChooseRegionLoot(const FIntPoint& Region, int32 CandidateIndex, FName& OutItemID, int32& OutQuantity, bool& bOutTradeGood) const
// 구역 보상 선택을 시작한다.
{
    // 품목 선택에 다른 용도와 독립된 시드를 사용한다.
    FRandomStream ItemRandom(static_cast<int32>(MakeRegionCandidateSeed(Region, CandidateIndex, 0x4c4f4f54u)));
    // 수량 선택에는 다른 구분값을 사용하여 품목 추첨 난수와 분리한다.
    FRandomStream QuantityRandom(static_cast<int32>(MakeRegionCandidateSeed(Region, CandidateIndex, 0x51545931u)));
    // 전체 품목 가중치 합을 계산할 변수를 초기화한다.
    double TotalWeight = 0.;
    // 목록의 상대 가중치를 모두 더해 추첨 구간의 전체 길이를 구한다.
    for (const FSeaBarrelLootEntry& Entry : LootTable) TotalWeight += Entry.Weight;
    // 0 이상 1 미만 난수를 전체 가중치 구간으로 환산한다.
    const double Draw = static_cast<double>(ItemRandom.GetFraction()) * TotalWeight;
    // 품목별 구간 끝을 찾기 위한 누적 가중치를 초기화한다.
    double Cumulative = 0.;
    // 선택 결과를 담을 품목 참조를 아직 없는 상태로 둔다.
    const FSeaBarrelLootEntry* Selected = nullptr;
    // 품목 목록을 등록된 순서대로 순회한다.
    for (const FSeaBarrelLootEntry& Entry : LootTable)
    // 현재 품목의 가중치 구간을 검사하기 시작한다.
    {
        // 양수 가중치가 아닌 비활성 품목은 선택 대상에서 제외한다.
        if (Entry.Weight <= 0.f) continue;
        // 상한 근처 반올림에 대비하여 마지막 양수 가중치 항목도 선택 후보로 남긴다.
        Selected = &Entry;
        // 현재 품목의 가중치를 더해 해당 구간의 끝을 구한다.
        Cumulative += Entry.Weight;
        // 추첨값이 현재 구간 안이면 이 품목을 확정하고 반복을 멈춘다.
        if (Draw < Cumulative) break;
    // 품목별 구간 검사를 끝낸다.
    }
    // 생성 전에 목록을 검증했으므로 선택 결과가 반드시 존재해야 한다.
    check(Selected);
    // 선택한 품목의 ID를 호출자에게 전달한다.
    OutItemID = Selected->ItemID;
    // 선택 품목의 최소·최대 수량을 모두 포함하는 범위에서 수량을 뽑는다.
    OutQuantity = QuantityRandom.RandRange(Selected->MinQuantity, Selected->MaxQuantity);
    // 항목의 교역품 여부를 전달하되 골드는 항상 교역품에서 제외한다.
    bOutTradeGood = Selected->bIsTradeGood && OutItemID != FName(TEXT("gold"));
// 내용물 추첨 함수를 끝낸다.
}

// 후보 위치가 유효한 물 영역에 속하는지 찾는 함수 선언을 시작한다.
bool ASeaBarrelSpawner::FindWaterSurface(const FVector& Candidate,
    // 검사할 물 영역 목록을 받아 수면 위치를 출력하고 설정은 변경하지 않는다.
    const TArray<UWaterBodyComponent*>& Bodies, FVector& OutSurface) const
// 물 영역 검색 처리를 시작한다.
{
    // 아직 유효한 수면을 찾지 못한 상태로 시작한다.
    bool bFound = false;
    // 시간에 따라 달라지는 파도 높이를 제외하고 평균 수면으로 초기 위치를 결정한다.
    // 물 조회에서 위치와 수심을 요청하고 파도 포함 플래그는 사용하지 않는다.
    const EWaterBodyQueryFlags Flags = EWaterBodyQueryFlags::ComputeLocation | EWaterBodyQueryFlags::ComputeDepth;
    // 후보가 들어갈 수 있는 물 영역 컴포넌트를 순회한다.
    for (UWaterBodyComponent* Water : Bodies)
    // 현재 물 영역에 대한 검사를 시작한다.
    {
        // 후보 위치의 물 정보를 안전하게 조회한다.
        const auto Query = Water->TryQueryWaterInfoClosestToWorldLocation(Candidate, Flags);
        // 조회에 실패했거나 물 제외 영역에 해당하면 다음 물 영역을 검사한다.
        if (!Query.HasValue() || Query.GetValue().IsInExclusionVolume()) continue;
        // 유효한 조회 결과를 참조한다.
        const FWaterBodyQueryResult& Info = Query.GetValue();
        // 파도 영향을 제외한 기준 수면 위치를 얻는다.
        const FVector Plane = Info.GetWaterPlaneLocation();
        // 요청한 기준 수면의 깊이를 얻는다.
        const float Depth = Info.GetWaterPlaneDepth();
        // 비정상 위치·수심이나 최소 수심 미만이면 해당 물 영역을 사용하지 않는다.
        if (Plane.ContainsNaN() || !FMath::IsFinite(Depth) || Depth < MinWaterDepth) continue;
        // 후보의 XY를 유지하며 평균 수면 아래 10cm에 실제 물 영역 확인점을 둔다.
        const FVector Probe(Candidate.X, Candidate.Y, Plane.Z - 10.f);
        // 확인점이 Water 제외 영역 안이면 이 물 영역을 건너뛴다.
        if (Water->IsWorldLocationInExclusionVolume(Probe)) continue;
        // 실제 물 충돌 범위 안인지 나타내는 값을 초기화한다.
        bool bInside = false;
        // 물 영역을 구성하는 충돌 컴포넌트를 순회한다.
        for (UPrimitiveComponent* Collision : Water->GetCollisionComponents())
        // 물 충돌 컴포넌트 하나의 범위 검사를 시작한다.
        {
            // 충돌 컴포넌트가 존재하며 공간 조회가 가능한지 확인한다.
            if (Collision && Collision->IsQueryCollisionEnabled()
                // 확인점의 반경 5cm 구가 실제 물 충돌 형상과 겹치는지 검사한다.
                && Collision->OverlapComponent(Probe, FQuat::Identity, FCollisionShape::MakeSphere(5.f)))
            // 확인점이 물 형상과 겹친 경우의 처리를 시작한다.
            {
                // 후보 위치가 실제 물 영역에 포함된다고 기록한다.
                bInside = true;
                // 이 물 영역의 포함 여부를 알았으므로 충돌 컴포넌트 순회를 멈춘다.
                break;
            // 물 영역 포함 확인 처리를 끝낸다.
            }
        // 충돌 컴포넌트의 범위 검사를 끝낸다.
        }
        // 물 안에 있으며 첫 결과이거나 더 높은 수면을 찾았는지 검사한다.
        if (bInside && (!bFound || Plane.Z > OutSurface.Z))
        // 최종 사용할 수면 후보를 갱신하는 범위를 시작한다.
        {
            // 입력 후보의 XY와 선택한 수면 높이 Z를 출력 위치로 저장한다.
            OutSurface = FVector(Candidate.X, Candidate.Y, Plane.Z);
            // 유효한 수면을 찾았다고 기록한다.
            bFound = true;
        // 선택 수면의 갱신을 끝낸다.
        }
    // 현재 물 영역의 검사를 끝낸다.
    }
    // 적어도 하나의 유효한 수면을 찾았는지 반환한다.
    return bFound;
// 물 영역 검색 함수를 끝낸다.
}

// 설정 검증부터 통 생성과 결과 기록까지 수행하는 진입 함수다.
int32 ASeaBarrelSpawner::GenerateFixedBarrels()
// 통 생성 작업 범위를 시작한다.
{
    // 생성 관리자가 속한 현재 월드를 얻는다.
    UWorld* World = GetWorld();
    // 유효한 실행 월드인지, 종료 중이 아닌지, 생성 권한이 있는지 검사한다.
    if (!World || !World->IsGameWorld() || World->bIsTearingDown || !HasAuthority()
        // 이미 생성 중이거나 이 관리자의 생성이 완료된 경우도 함께 차단한다.
        || bIsGenerating || bHasGenerated)
        // 다시 생성하지 않고 현재까지 기록한 생성 개수만 반환한다.
        return GeneratedRecords.Num();

    // 설정 검증 실패 이유를 담을 문자열을 준비한다.
    FString Error;
    // 사용자가 지정한 생성·내용물·통 클래스 설정을 검사한다.
    if (!ValidateSettings(Error))
    // 설정이 유효하지 않을 때의 처리를 시작한다.
    {
        // 어느 생성 관리자의 어떤 설정이 잘못되었는지 경고 로그로 남긴다.
        UE_LOG(LogTemp, Warning, TEXT("[SeaBarrelSpawner] %s: %s"), *GetName(), *Error);
        // 설정을 고친 뒤 명시적으로 다시 호출할 수 있도록 생성 완료로 표시하지 않는다.
        return 0;
    // 설정 검증 실패 처리를 끝낸다.
    }

    // 통 ID는 시드·버전·구역을 기준으로 하므로 동일 영역을 중복 담당하는 관리자는 거절한다.
    // 같은 월드의 모든 해역 생성 관리자를 순회한다.
    for (TActorIterator<ASeaBarrelSpawner> It(World); It; ++It)
    // 다른 생성 관리자와의 ID 범위 중복 검사를 시작한다.
    {
        // 자기 자신이 아닌 관리자가 같은 월드 시드와 생성 버전을 쓰는지 확인한다.
        if (*It != this && It->WorldSeed == WorldSeed && It->GenerationVersion == GenerationVersion
            // 구역 좌표까지 같으면 통 ID가 충돌할 수 있다고 판단한다.
            && (It->bGenerateAroundPlayer || It->RegionCoordinate == RegionCoordinate))
        // 중복 구역을 발견했을 때의 처리를 시작한다.
        {
            // 서로 다른 구역 좌표가 필요하다는 경고 로그를 준비한다.
            UE_LOG(LogTemp, Warning, TEXT("[SeaBarrelSpawner] Duplicate RegionCoordinate %d,%d. Assign a unique coordinate to each spawner."),
                // 충돌한 구역의 X·Y 좌표를 로그에 전달한다.
                RegionCoordinate.X, RegionCoordinate.Y);
            // ID가 중복된 통을 만들지 않고 생성을 중단한다.
            return 0;
        // 중복 구역의 실패 처리를 끝낸다.
        }
    // 현재 생성 관리자와의 중복 검사를 끝낸다.
    }

    // 함수 안에서 재진입을 막고 함수 종료 시 생성 중 상태를 자동 복원한다.
    TGuardValue<bool> GenerationGuard(bIsGenerating, true);
    // 후보 검증에 사용할 물 영역 컴포넌트 목록을 준비한다.
    TArray<UWaterBodyComponent*> Bodies;
    // 단순 충돌 검사 조건을 만들고 생성 관리자 자신은 조회에서 제외한다.
    FCollisionQueryParams Params(SCENE_QUERY_STAT(SeaBarrelPlacement), false, this);
    // 물 감지용 볼륨은 별도의 장애물 검사에서 고체 장애물로 취급하지 않는다.
    // 현재 로드된 물 영역 액터를 순회한다.
    for (TActorIterator<AWaterBody> It(World); It; ++It)
    // 물 영역 수집과 장애물 검사 제외 설정을 시작한다.
    {
        // 물 액터 전체를 고체 장애물 조회에서 무시하도록 등록한다.
        Params.AddIgnoredActor(*It);
        // 물 영역을 따로 지정하지 않았거나 지정한 액터와 일치하고 컴포넌트가 있는지 검사한다.
        if ((!WaterBody || *It == WaterBody.Get()) && It->GetWaterBodyComponent())
            // 조건에 맞는 물 영역 컴포넌트를 수면 조회 목록에 넣는다.
            Bodies.Add(It->GetWaterBodyComponent());
    // 현재 물 영역에 대한 수집 처리를 끝낸다.
    }
    // 물 영역 검사 순서를 일정하게 만들기 위한 정렬 비교 함수를 지정한다.
    Bodies.Sort([](const UWaterBodyComponent& A, const UWaterBodyComponent& B)
    // 두 물 영역의 정렬 순서를 비교하는 함수를 시작한다.
    {
        // 컴포넌트 경로 문자열 순서로 검사 순서를 결정한다.
        return A.GetPathName() < B.GetPathName();
    // 정렬 비교 함수와 물 영역 목록 정렬을 끝낸다.
    });
    // 조회할 물 영역이 하나도 없는지 검사한다.
    if (Bodies.IsEmpty())
    // 물 영역을 찾지 못한 경우의 처리를 시작한다.
    {
        // 물 액터 배치·지정 후 다시 생성하라는 경고를 남긴다.
        UE_LOG(LogTemp, Warning, TEXT("[SeaBarrelSpawner] %s: no loaded Water Body. Place/assign WaterBodyOcean or WaterBodyLake and retry Generate Barrels."), *GetName());
        // 물 영역이 준비되면 다시 시도할 수 있도록 완료 표시 없이 반환한다.
        return 0;
    // 물 영역이 없는 경우의 처리를 끝낸다.
    }
    // 사용자가 지정한 제외 볼륨을 순회한다.
    for (AVolume* Volume : ExclusionVolumes)
        // 유효한 제외 볼륨은 전용 범위 검사로 처리하므로 장애물 조회에서는 무시한다.
        if (IsValid(Volume)) Params.AddIgnoredActor(Volume);

    // 다른 구역의 초기 생성 위치도 간격 기준에 보존하고 아래에서 현재 통 위치를 함께 고려한다.
    // 새 통과 충분한 간격을 유지해야 하는 기존 위치 목록을 만든다.
    TArray<FVector> Occupied;
    // 같은 월드의 모든 해역 생성 관리자를 순회한다.
    for (TActorIterator<ASeaBarrelSpawner> It(World); It; ++It)
        // 각 관리자의 기록에서 최초 생성 위치를 모아 회수·물리 이동 뒤에도 간격 기준을 남긴다.
        for (const FSeaBarrelSpawnRecord& Record : It->GeneratedRecords) Occupied.Add(Record.InitialLocation);
    // 현재 월드에 실제로 존재하는 통 액터들도 순회한다.
    for (TActorIterator<AFloatingBarrel> It(World); It; ++It)
        // 수동 배치 통과 현재 움직인 통의 위치를 간격 검사 목록에 추가한다.
        Occupied.Add(It->GetActorLocation());

    // 장애물 후보를 수집할 충돌 객체 종류 목록을 준비한다.
    FCollisionObjectQueryParams Objects;
    // 지형·부두 같은 정적 객체를 검색 대상에 넣는다.
    Objects.AddObjectTypesToQuery(ECC_WorldStatic);
    // 동적으로 움직이는 일반 객체도 검색 대상에 넣는다.
    Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
    // 물리 시뮬레이션 객체도 검색 대상에 넣는다.
    Objects.AddObjectTypesToQuery(ECC_PhysicsBody);
    // 플레이어나 배처럼 Pawn으로 분류된 객체도 검색 대상에 넣는다.
    Objects.AddObjectTypesToQuery(ECC_Pawn);
    // 바다 수심 조회가 육지 아래에서도 양수를 돌려줄 수 있으므로 별도의 지형 광선 검사가 필요하다.
    // 높은 섬 내부에서 검사를 시작하지 않도록 로드된 정적 충돌 경계보다 위에서 광선을 내린다.
    // 우선 생성 박스 높이와 검사 높이를 합해 지형 광선 시작 높이를 정한다.
    double TerrainTraceTop = SpawnArea->GetComponentLocation().Z + ObstacleCheckHeight;
    // 현재 로드된 모든 액터를 순회하며 더 높은 지형·구조물을 찾는다.
    for (TActorIterator<AActor> It(World); It; ++It)
    // 액터 하나의 정적 충돌 경계 검사를 시작한다.
    {
        // 물 액터는 고체 지형이 아니므로 경계 높이 계산에서 제외한다.
        if (It->IsA<AWaterBody>()) continue;
        // 현재 액터의 프리미티브 컴포넌트를 담을 임시 목록을 준비한다.
        TInlineComponentArray<UPrimitiveComponent*> Components;
        // 액터에서 충돌 가능한 종류의 컴포넌트를 수집한다.
        It->GetComponents(Components);
        // 수집한 컴포넌트를 하나씩 검사한다.
        for (const UPrimitiveComponent* Component : Components)
        // 컴포넌트 하나의 지형 경계 검사를 시작한다.
        {
            // 공간 조회가 켜진 컴포넌트인지 확인한다.
            if (Component->IsQueryCollisionEnabled()
                // 그 컴포넌트가 정적 월드 객체인지 이어서 확인한다.
                && Component->GetCollisionObjectType() == ECC_WorldStatic
                // PhysicsBody를 막는 실제 고체 장애물인지 이어서 확인한다.
                && Component->GetCollisionResponseToChannel(ECC_PhysicsBody) == ECR_Block)
            // 조건에 맞는 고체 장애물의 높이를 반영하는 범위를 시작한다.
            {
                // 월드 좌표 충돌 컴포넌트 경계의 최상단 높이를 얻는다.
                const double Top = Component->Bounds.GetBox().Max.Z;
                // 유효한 높이면 그보다 100cm 위까지 광선 시작 높이를 올린다.
                if (FMath::IsFinite(Top)) TerrainTraceTop = FMath::Max(TerrainTraceTop, Top + 100.);
            // 현재 장애물의 높이 반영을 끝낸다.
            }
        // 현재 컴포넌트의 지형 경계 검사를 끝낸다.
        }
    // 현재 액터의 정적 충돌 경계 검사를 끝낸다.
    }
    // 지형 광선은 정적 월드 객체만 검사하도록 구성한다.
    FCollisionObjectQueryParams TerrainObjects(ECC_WorldStatic);
    // 조회 결과 중 실제로 PhysicsBody를 막는 고체가 있는지 판단하는 함수를 만든다.
    const auto HasSolidHit = [](const TArray<FHitResult>& Hits)
    // 고체 충돌 결과 판별 함수의 범위를 시작한다.
    {
        // 쿼리가 돌려준 모든 접촉 결과를 순회한다.
        for (const FHitResult& Hit : Hits)
        // 접촉 결과 하나의 고체 여부 검사를 시작한다.
        {
            // 접촉한 실제 컴포넌트를 얻는다.
            const UPrimitiveComponent* Component = Hit.GetComponent();
            // 컴포넌트가 존재하고 PhysicsBody 채널을 막는지 검사한다.
            if (Component && Component->GetCollisionResponseToChannel(ECC_PhysicsBody) == ECR_Block)
                // 고체 장애물을 하나라도 찾으면 곧바로 참을 반환한다.
                return true;
        // 현재 접촉 결과의 검사를 끝낸다.
        }
        // 끝까지 고체를 찾지 못했으면 거짓을 반환한다.
        return false;
    // 고체 결과 판별 함수를 끝낸다.
    };
    // 생성 박스의 스케일 적용 전 로컬 반폭을 얻는다.
    const FVector Extent = SpawnArea->GetUnscaledBoxExtent();
    // 로컬 후보 좌표를 월드 좌표로 바꿀 박스 변환을 보관한다.
    const FTransform AreaTransform = SpawnArea->GetComponentTransform();
    // 반복 검사에서 제곱근 계산 없이 비교하도록 최소 간격을 제곱한다.
    const double SpacingSquared = FMath::Square(static_cast<double>(MinBarrelSpacing));
    // 후보 시도 수와 물·제외·간격·장애물·생성 실패 사유별 개수를 초기화한다.
    int32 NoWater = 0, Excluded = 0, TooClose = 0, Blocked = 0, SpawnFailed = 0, Attempted = 0;
    // 실제 후보 검사에 진입하면 0개 결과라도 완료로 잠가 회수 뒤 같은 지역을 다시 채우지 않는다.
    bHasGenerated = true;

    // 고정 후보 번호 0부터 순서대로 생성 후보를 검사한다.
    for (int32 CandidateIndex = 0;
        // 최대 시도 수나 목표 생성 개수에 도달하면 멈추고 후보 번호는 계속 증가시킨다.
        CandidateIndex < MaxCandidateAttempts && GeneratedRecords.Num() < TargetBarrelCount; ++CandidateIndex)
    // 생성 후보 하나의 검사와 생성 범위를 시작한다.
    {
        // 이번 후보를 시도 횟수에 포함한다.
        ++Attempted;
        // 위치 전용 구분값으로 내용물과 독립적인 후보 위치 난수 스트림을 만든다.
        FRandomStream PositionRandom(static_cast<int32>(MakeCandidateSeed(CandidateIndex, 0x504f5331u)));
        // 난수 호출 순서를 명확히 하려고 X와 Y 추첨을 함수 인자 안에 함께 넣지 않는다.
        // 박스의 로컬 X 반폭 안에서 후보 X 좌표를 뽑는다.
        const float LocalX = PositionRandom.FRandRange(-Extent.X, Extent.X);
        // 이어서 로컬 Y 반폭 안에서 후보 Y 좌표를 뽑는다.
        const float LocalY = PositionRandom.FRandRange(-Extent.Y, Extent.Y);
        // 박스 위치·회전·스케일을 반영해 후보 XY를 월드 좌표로 변환한다.
        const FVector Candidate = AreaTransform.TransformPosition(FVector(LocalX, LocalY, 0.f));
        // 물 조회가 채울 수면 위치를 초기화한다.
        FVector Surface = FVector::ZeroVector;
        // 유효한 물과 수심을 찾지 못하면 물 탈락 개수를 올리고 다음 후보로 간다.
        if (!FindWaterSurface(Candidate, Bodies, Surface)) { ++NoWater; continue; }

        // 사용자 제외 볼륨에 걸렸는지 나타내는 값을 초기화한다.
        bool bExcluded = false;
        // 등록된 제외 볼륨들을 순회한다.
        for (AVolume* Volume : ExclusionVolumes)
        // 제외 볼륨 하나와 후보 위치를 비교하기 시작한다.
        {
            // 볼륨이 유효하며 현재 월드에 속하는지 확인한다.
            if (IsValid(Volume) && Volume->GetWorld() == World
                // 생성 여유 반경을 포함한 수면 후보가 제외 볼륨에 걸리는지 검사한다.
                && Volume->EncompassesPoint(Surface, SpawnClearanceRadius))
            // 제외 영역에 걸린 경우의 처리를 시작한다.
            {
                // 현재 후보를 제외 대상으로 표시한다.
                bExcluded = true;
                // 제외 볼륨 하나에만 걸려도 탈락하므로 나머지 검사를 멈춘다.
                break;
            // 제외 대상 표시 처리를 끝낸다.
            }
        // 현재 제외 볼륨의 검사를 끝낸다.
        }
        // 제외된 후보 개수를 올리고 다음 후보로 이동한다.
        if (bExcluded) { ++Excluded; continue; }
        // 기존 통과 너무 가까운지 나타내는 값을 초기화한다.
        bool bTooClose = false;
        // 기존 생성 위치와 실제 통 위치를 모두 순회한다.
        for (const FVector& Other : Occupied)
        // 기존 위치 하나와 후보 사이의 간격 검사를 시작한다.
        {
            // 높이를 제외한 XY 거리의 제곱이 최소 간격보다 작은지 검사한다.
            if (FVector::DistSquared2D(Surface, Other) < SpacingSquared)
            // 최소 간격을 만족하지 못한 경우의 처리를 시작한다.
            {
                // 현재 후보가 다른 통과 너무 가깝다고 표시한다.
                bTooClose = true;
                // 하나라도 간격을 위반하면 나머지 위치 검사를 멈춘다.
                break;
            // 간격 위반 표시 처리를 끝낸다.
            }
        // 현재 기존 위치와의 간격 검사를 끝낸다.
        }
        // 간격으로 탈락한 개수를 올리고 다음 후보로 이동한다.
        if (bTooClose) { ++TooClose; continue; }

        // 지형 광선과 구 이동 검사의 접촉 결과를 담을 배열을 준비한다.
        TArray<FHitResult> Hits;
        // 후보 XY를 유지한 채 지형 광선 시작 좌표를 만들기 시작한다.
        const FVector TerrainStart(Surface.X, Surface.Y,
            // 전체 정적 경계 위와 수면 위 검사 높이 중 더 높은 곳에서 광선을 시작한다.
            FMath::Max(TerrainTraceTop, Surface.Z + ObstacleCheckHeight));
        // 높은 곳에서 최소 수심까지 수직 광선을 내려 지형·부두를 검사한다.
        World->LineTraceMultiByObjectType(Hits, TerrainStart, Surface - FVector(0.f, 0.f, MinWaterDepth),
            // 정적 객체 필터와 앞서 지정한 무시 대상을 광선 검사에 적용한다.
            TerrainObjects, Params);
        // 광선이 고체에 닿으면 장애물 탈락 개수를 올리고 다음 후보로 간다.
        if (HasSolidHit(Hits)) { ++Blocked; continue; }
        // 다음 주변 부피 검사를 위해 광선 접촉 결과를 비운다.
        Hits.Reset();
        // 생성 높이 오프셋까지 고려하여 수면 위 구 이동 검사 시작점을 정한다.
        const FVector Start = Surface + FVector(0.f, 0.f, ObstacleCheckHeight + FMath::Abs(SpawnHeightOffset));
        // 최소 수심과 높이 오프셋을 고려하여 구 이동 검사 끝점을 정한다.
        const FVector End = Surface - FVector(0.f, 0.f, MinWaterDepth + FMath::Abs(SpawnHeightOffset));
        // 후보 주변에서 구를 위에서 아래로 이동시켜 검색 대상 객체와 접촉하는지 검사한다.
        World->SweepMultiByObjectType(Hits, Start, End, FQuat::Identity, Objects,
            // 설정한 여유 반경의 구와 무시 대상 조건을 공간 검사에 사용한다.
            FCollisionShape::MakeSphere(SpawnClearanceRadius), Params);
        // 객체 쿼리에는 오버랩 전용 트리거도 나오므로 실제 고체 여부를 별도로 가린다.
        // 구가 고체에 닿으면 장애물 탈락 개수를 올리고 다음 후보로 간다.
        if (HasSolidHit(Hits)) { ++Blocked; continue; }

        // 이번 통에 넣을 품목 ID 출력 변수를 준비한다.
        FName ItemID;
        // 이번 통에 넣을 수량 출력 변수를 초기화한다.
        int32 Quantity = 0;
        // 이번 통 내용물의 교역품 여부 출력 변수를 초기화한다.
        bool bTradeGood = false;
        // 이 후보 번호의 독립 난수로 품목과 수량을 결정한다.
        ChooseLoot(CandidateIndex, ItemID, Quantity, bTradeGood);
        // 통을 식별할 문자열을 이름 값으로 만들기 시작한다.
        const FName BarrelID(*FString::Printf(TEXT("Barrel_%d_%d_%d_%d_%d"),
            // 시드·버전·구역 X·Y·고정 후보 번호를 조합하여 통 ID를 구성한다.
            WorldSeed, GenerationVersion, RegionCoordinate.X, RegionCoordinate.Y, CandidateIndex));
        // 평균 수면에 설정된 오프셋을 더해 실제 생성 위치를 정한다.
        const FVector Location = Surface + FVector(0.f, 0.f, SpawnHeightOffset);
        // 통의 방향을 고르는 별도 난수 스트림을 만든다.
        FRandomStream RotationRandom(static_cast<int32>(MakeCandidateSeed(CandidateIndex, 0x59415731u)));
        // 임의의 수평 회전과 확정 위치로 생성 변환을 만든다.
        const FTransform Transform(FRotator(0.f, RotationRandom.FRandRange(0.f, 360.f), 0.f), Location);
        // 내용물을 먼저 넣을 수 있도록 BP 구성과 게임 시작 완료를 미룬 통을 생성한다.
        AFloatingBarrel* Barrel = World->SpawnActorDeferred<AFloatingBarrel>(BarrelClass, Transform,
            // 이 관리자를 소유자로 지정하고 Instigator 없이 사전 검증 위치에 강제 생성한다.
            this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn,
            // 생성 변환의 스케일을 적용하는 방식으로 지연 생성을 요청한다.
            ESpawnActorScaleMethod::OverrideRootScale);
        // 액터 생성 자체가 실패하면 실패 수를 올리고 다음 후보로 이동한다.
        if (!Barrel) { ++SpawnFailed; continue; }
        // 통의 구성 완료 전에 고유 ID·품목·수량·교역품 여부를 한 번 초기화한다.
        if (!Barrel->InitializeGeneratedLoot(BarrelID, ItemID, Quantity, bTradeGood))
        // 내용물 초기화에 실패했을 때의 정리 범위를 시작한다.
        {
            // 정상적인 내용물을 받지 못한 미완성 통 액터를 제거한다.
            Barrel->Destroy();
            // 해당 후보를 액터 생성 실패 수에 포함한다.
            ++SpawnFailed;
            // 현재 통의 생성을 완료하지 않고 다음 후보를 검사한다.
            continue;
        // 내용물 초기화 실패 처리를 끝낸다.
        }
        // 확정 변환으로 BP 구성과 생성 절차를 완료하여 통의 시작 처리가 진행되게 한다.
        Barrel->FinishSpawning(Transform);
        // 생성 완료 과정에서 이미 제거된 통은 실패로 기록하고 건너뛴다.
        if (!IsValid(Barrel) || Barrel->IsActorBeingDestroyed()) { ++SpawnFailed; continue; }
        // 생성된 통의 실제 루트를 물리 검사 가능한 컴포넌트로 얻는다.
        const UPrimitiveComponent* PhysicsRoot = Cast<UPrimitiveComponent>(Barrel->GetRootComponent());
        // 루트가 없거나 물리 시뮬레이션 시작에 실패했는지 검사한다.
        if (!PhysicsRoot || !PhysicsRoot->IsSimulatingPhysics())
        // 부유에 필요한 물리가 시작되지 않은 경우의 처리를 시작한다.
        {
            // 보이지 않거나 뜨지 못하는 실패 통을 월드에서 제거한다.
            Barrel->Destroy();
            // 실패한 통을 생성 실패 개수에 포함한다.
            ++SpawnFailed;
            // 통 BP의 루트·단순 충돌 확인이 필요하며 이번 생성을 중단한다는 경고를 남긴다.
            UE_LOG(LogTemp, Warning, TEXT("[SeaBarrelSpawner] Barrel BP could not start physics. Check root/simple collision; generation stopped."));
            // 앞선 성공 기록이 없을 때만 재시도를 허용하고 이미 생성했다면 중복 생성을 막는다.
            bHasGenerated = !GeneratedRecords.IsEmpty();
            // 같은 잘못된 클래스로 나머지 통을 계속 만들지 않도록 후보 반복을 중단한다.
            break;
        // 물리 시작 실패 처리를 끝낸다.
        }

        // 관리자 종료 시 정리할 수 있도록 성공한 통의 약한 참조를 저장한다.
        ActiveBarrels.Add(BarrelID, Barrel);
        // 직접 생성한 통은 최소 간격으로 검사하므로 이후 고체 쿼리에서는 무시한다.
        Params.AddIgnoredActor(Barrel);
        // 다음 후보가 이번 통과 간격을 유지하도록 생성 위치를 점유 목록에 넣는다.
        Occupied.Add(Location);
        // 최초 생성 결과를 남길 기록 구조체를 만든다.
        FSeaBarrelSpawnRecord Record;
        // 기록에 통의 고유 ID를 저장한다.
        Record.BarrelID = BarrelID;
        // 중간 후보가 탈락해도 당겨지지 않는 원래 후보 번호를 저장한다.
        Record.CandidateIndex = CandidateIndex;
        // 물리 이동 전의 최초 생성 위치를 저장한다.
        Record.InitialLocation = Location;
        // 생성 시 결정한 품목 ID를 기록한다.
        Record.ItemID = ItemID;
        // 생성 시 결정한 수량을 기록한다.
        Record.Quantity = Quantity;
        // 회수 후에도 비교할 수 있도록 생성 결과 목록에 기록을 추가한다.
        Record.bIsTradeGood = bTradeGood;
        // ID를 실제 최초 기록 인덱스에 연결한다.
        RecordIndexByID.Add(BarrelID, GeneratedRecords.Add(Record));
        // 통별 상세 로그 옵션이 켜져 있는지 확인한다.
        if (bLogEachBarrel)
            // 통 ID·초기 위치·내용물을 보여 주는 로그 형식을 지정한다.
            UE_LOG(LogTemp, Log, TEXT("[SeaBarrelSpawner] id=%s location=%s item=%s quantity=%d"),
                // 확정 ID·위치·품목·수량을 로그 출력 인자로 전달한다.
                *BarrelID.ToString(), *Location.ToString(), *ItemID.ToString(), Quantity);
    // 현재 후보의 검사와 생성 처리를 끝낸다.
    }
    // 전체 생성 개수·시도 수·탈락 사유와 소진 저장 미구현 상태를 요약하는 로그를 준비한다.
    UE_LOG(LogTemp, Log, TEXT("[SeaBarrelSpawner] %s generated=%d/%d attempts=%d rejected(water=%d excluded=%d spacing=%d obstacle=%d spawn=%d). No persistent depletion yet."),
        // 관리자 이름과 이번 생성의 결과 통계를 요약 로그에 전달한다.
        *GetName(), GeneratedRecords.Num(), TargetBarrelCount, Attempted, NoWater, Excluded, TooClose, Blocked, SpawnFailed);
    // 회수 뒤 재호출해도 변하지 않는 최초 성공 생성 개수를 반환한다.
    return GeneratedRecords.Num();
// 통 생성 진입 함수를 끝낸다.
}


// 회수로 기록하지 않고 현재 액터만 정리한다.
void ASeaBarrelSpawner::ClearActiveBarrels()
// 현재 처리 범위를 시작한다.
{
    // 제거 콜백이 맵을 바꾸더라도 안전한 목록을 만든다.
    TArray<TWeakObjectPtr<AFloatingBarrel>> ToDestroy;
    // 현재 활성 참조를 잠시 복사한다.
    ActiveBarrels.GenerateValueArray(ToDestroy);
    // 제거 중 회수 요청을 허용하지 않도록 소유 목록부터 비운다.
    ActiveBarrels.Reset();
    // 살아 있는 소유 통만 정리한다.
    for (const TWeakObjectPtr<AFloatingBarrel>& WeakBarrel : ToDestroy)
    // 현재 처리 범위를 시작한다.
    {
        // 이미 회수되거나 제거된 액터는 건너뛴다.
        if (AFloatingBarrel* Barrel = WeakBarrel.Get())
            // 비활성화는 지급이나 소진 상태 변경을 하지 않는다.
            Barrel->Destroy();
    // 현재 처리 범위를 마친다.
    }
// 현재 처리 범위를 마친다.
}

// 지급 전에 ID의 소진 상태를 잠근다.
bool ASeaBarrelSpawner::NotifyBarrelCollected(AFloatingBarrel* Barrel)
// 현재 처리 범위를 시작한다.
{
    // 다른 소유자나 종료된 통의 요청을 거절한다.
    if (!IsValid(Barrel) || Barrel->IsActorBeingDestroyed() || Barrel->GetOwner() != this || !HasAuthority())
        // 이 관리자가 소유한 유효 통만 지급할 수 있다.
        return false;
    // 생성 때 설정한 원래 ID를 사용한다.
    const FName ID = Barrel->GeneratedBarrelID;
    // 단일 최초 기록을 찾는다.
    const int32* Index = RecordIndexByID.Find(ID);
    // 해당 ID의 실제 활성 액터를 찾는다.
    const TWeakObjectPtr<AFloatingBarrel>* Active = ActiveBarrels.Find(ID);
    // ID와 액터가 동시에 일치해야 한다.
    if (!Index || !GeneratedRecords.IsValidIndex(*Index) || !Active || Active->Get() != Barrel)
        // 오래된 액터나 임의 ID에는 지급을 허용하지 않는다.
        return false;
    // 같은 항차에서 유지할 상태를 참조한다.
    FSeaBarrelSpawnRecord& Record = GeneratedRecords[*Index];
    // 이미 지급된 ID의 재진입을 막는다.
    if (Record.BarrelID != ID || Record.bCollected)
        // 중복 지급 요청을 거절한다.
        return false;
    // 인벤토리 지급 전에 소진 상태를 확정한다.
    Record.bCollected = true;
    // 회수될 액터를 활성 상한 계산에서 제외한다.
    ActiveBarrels.Remove(ID);
    // 기존 FloatingBarrel 지급 절차를 계속한다.
    return true;
// 현재 처리 범위를 마친다.
}

// 실제 입항과 출항 전이에만 반응한다.
void ASeaBarrelSpawner::SetHarborState(bool bInHarbor)
// 현재 처리 범위를 시작한다.
{
    // 고정 모드와 중복 상태 알림은 무시한다.
    if (!bGenerateAroundPlayer || bNearbyStopped || bIsInHarbor == bInHarbor)
        // 같은 상태의 반복 알림으로 보상을 다시 뽑지 않는다.
        return;
    // 다음 중복 알림을 구분할 상태를 먼저 기록한다.
    bIsInHarbor = bInHarbor;
    // 입항과 새 출항 모두 이전 항차의 활성 액터를 남기지 않는다.
    ClearActiveBarrels();
    // 입항 시 기록은 유지하고 생성만 멈춘다.
    if (bInHarbor)
        // 출항 전이까지 기존 회수 기록을 보관한다.
        return;
    // 항차 식별자가 되돌아가는 상황을 방지한다.
    if (VoyageIndex == MAX_int32)
    // 현재 처리 범위를 시작한다.
    {
        // ID를 재사용하는 대신 주변 생성을 중단한다.
        bNearbyStopped = true;
        // 중단 원인을 한 번 알린다.
        UE_LOG(LogTemp, Warning, TEXT("[SeaBarrelSpawner] Voyage limit reached; nearby generation stopped."));
        // 기존 기록을 유지한다.
        return;
    // 현재 처리 범위를 마친다.
    }
    // 실제 출항마다 다른 후보와 보상을 만들 시드를 바꾼다.
    ++VoyageIndex;
    // 새 항차는 구역 계획을 처음부터 계산한다.
    CachedCells.Reset();
    // 이전 항차의 소진 기록은 사용자 요청대로 새 항차에서 초기화한다.
    GeneratedRecords.Reset();
    // 이전 항차의 ID 조회도 제거한다.
    RecordIndexByID.Reset();
    // 활성 후보 순환 위치를 초기화한다.
    ActivationCursor = 0;
    // 구역 계획 순환 위치를 초기화한다.
    PlanningCursor = 0;
    // 새 항차의 구역 상한은 새로 계산한다.
    bCacheLimitWarned = false;
    // 새 항차 전이를 진단한다.
    UE_LOG(LogTemp, Log, TEXT("[SeaBarrelSpawner] Departed harbor; voyage=%d, previous barrels and records cleared."), VoyageIndex);
// 현재 처리 범위를 마친다.
}

// 기존 BP 진입점에서 두 모드를 선택한다.
int32 ASeaBarrelSpawner::GenerateBarrels()
// 현재 처리 범위를 시작한다.
{
    // 명시적으로 고정 모드를 선택한 경우 기존 흐름을 사용한다.
    if (!bGenerateAroundPlayer)
        // 한 구역의 최초 생성 결과를 반환한다.
        return GenerateFixedBarrels();
    // 주변 관리자를 한 번만 등록한다.
    if (!bHasGenerated && !StartNearbyGeneration())
        // Pawn이나 설정이 준비되지 않으면 현재 기록 수만 반환한다.
        return GeneratedRecords.Num();
    // 주변 모드에서는 누적 계획 수를 반환하며 타이머가 활성화를 맡는다.
    return GeneratedRecords.Num();
// 현재 처리 범위를 마친다.
}

// 작업량과 거리의 안전한 범위를 검사한다.
bool ASeaBarrelSpawner::ValidateNearbySettings(FString& OutError) const
// 현재 처리 범위를 시작한다.
{
    // 기존 통 BP와 수면·보상 설정 검증을 재사용한다.
    if (!ValidateSettings(OutError))
        // 유효하지 않은 기본 설정으로 계획하지 않는다.
        return false;
    // 경계 여유를 제외한 실제 구역이 남아야 한다.
    if (!FMath::IsFinite(CellSize) || CellSize < 1000.f || CellSize <= MinBarrelSpacing)
        // 잘못된 격자 설정을 설명한다.
        OutError = TEXT("Cell Size must be finite, >=1000 cm, and greater than Min Barrel Spacing.");
    // 생성 띠와 정리 여유가 유효해야 한다.
    else if (!FMath::IsFinite(MinSpawnDistance) || !FMath::IsFinite(MaxSpawnDistance) || !FMath::IsFinite(DespawnDistance) || MinSpawnDistance < 0.f || MaxSpawnDistance <= MinSpawnDistance || DespawnDistance <= MaxSpawnDistance)
        // 경계 깜빡임을 막을 거리 관계를 알린다.
        OutError = TEXT("Require 0 <= Min Spawn Distance < Max Spawn Distance < Despawn Distance, all finite.");
    // 매 갱신의 거리 검사를 최대 11곱하기11 구역으로 제한한다.
    else if (MaxSpawnDistance / CellSize > 4.f)
        // 과도한 구역 검색 설정을 거절한다.
        OutError = TEXT("Max Spawn Distance must be at most 4 * Cell Size to bound cell scans.");
    // 화면 기준 생성 옵션이 켜졌을 때 비율과 여유 반경의 유효 범위를 검사한다.
    else if (bUseCameraSpawnGate && (!FMath::IsFinite(VisibleSpawnDistanceRatio) || VisibleSpawnDistanceRatio < 0.f || VisibleSpawnDistanceRatio > 1.f
        // 화면 바깥 여유는 한쪽당 화면 크기의 0~100퍼센트로 제한한다.
        || !FMath::IsFinite(SpawnScreenMargin) || SpawnScreenMargin < 0.f || SpawnScreenMargin > 1.f
        // 비정상 구 검사나 지나치게 넓은 생성 제한을 막는다.
        || !FMath::IsFinite(SpawnVisibilityRadius) || SpawnVisibilityRadius < 0.f || SpawnVisibilityRadius > 10000.f))
        // 수정할 화면 기준 설정을 알린다.
        OutError = TEXT("Camera spawn gate: visible ratio/margin must be finite 0..1; radius finite 0..10000 cm.");
    // 액터와 구역 생성 예산을 제한한다.
    else if (MaxActiveBarrels < 1 || MaxActiveBarrels > 200 || MaxSpawnsPerUpdate < 1 || MaxSpawnsPerUpdate > 8 || MaxCellPlansPerUpdate < 1 || MaxCellPlansPerUpdate > 4)
        // 허용되는 예산 범위를 알린다.
        OutError = TEXT("Nearby budgets: active 1..200, spawn attempts 1..8, cell plans 1..4.");
    // 후보 검사와 캐시의 절대 상한을 검증한다.
    else if (MaxPlanCandidatesPerUpdate < 1 || MaxPlanCandidatesPerUpdate > 256 || MaxActivationChecksPerUpdate < 1 || MaxActivationChecksPerUpdate > 128 || MaxCachedCells < 1 || MaxCachedCells > 4096)
        // 무제한 메모리나 반복을 허용하지 않는다.
        OutError = TEXT("Nearby budgets: plan checks 1..256, activation checks 1..128, cached cells 1..4096.");
    // 너무 짧거나 잘못된 갱신 주기를 거절한다.
    else if (!FMath::IsFinite(NearbyUpdateInterval) || NearbyUpdateInterval < 0.1f)
        // 갱신 주기 오류를 알린다.
        OutError = TEXT("Nearby Update Interval must be finite and >= 0.1 seconds.");
    // 오류가 없을 때만 주변 모드를 시작한다.
    return OutError.IsEmpty();
// 현재 처리 범위를 마친다.
}

// 한 월드에 하나의 주변 관리자만 허용한다.
bool ASeaBarrelSpawner::StartNearbyGeneration()
// 현재 처리 범위를 시작한다.
{
    // 소유 월드와 권한을 확인한다.
    UWorld* World = GetWorld();
    // 편집기와 종료 월드에서는 생성하지 않는다.
    if (!World || !World->IsGameWorld() || World->bIsTearingDown || !HasAuthority() || bNearbyStopped)
        // 런타임 서버 권한에서만 진행한다.
        return false;
    // 설정 실패 사유를 보관한다.
    FString Error;
    // 주변 모드의 전체 설정을 검사한다.
    if (!ValidateNearbySettings(Error))
    // 현재 처리 범위를 시작한다.
    {
        // 잘못된 설정의 매초 경고를 방지한다.
        bNearbyStopped = true;
        // 사용자에게 수정할 설정을 알린다.
        UE_LOG(LogTemp, Warning, TEXT("[SeaBarrelSpawner] %s: %s"), *GetName(), *Error);
        // 이번 실행의 주변 생성을 중단한다.
        return false;
    // 현재 처리 범위를 마친다.
    }
    // 이미 시작된 관리자의 ID 소유권을 확인한다.
    for (TActorIterator<ASeaBarrelSpawner> It(World); It; ++It)
    // 현재 처리 범위를 시작한다.
    {
        // 자신과 아직 시작하지 않은 관리자는 제외한다.
        if (*It == this || It->IsActorBeingDestroyed() || !It->bHasGenerated)
            // 먼저 시작한 관리자만 소유권을 가진다.
            continue;
        // 주변 중복 또는 고정 모드와 같은 ID 영역을 방지한다.
        if (It->bGenerateAroundPlayer || (It->WorldSeed == WorldSeed && It->GenerationVersion == GenerationVersion))
        // 현재 처리 범위를 시작한다.
        {
            // 후발 관리자는 기존 통을 건드리지 않고 멈춘다.
            bNearbyStopped = true;
            // 중복 원인을 알린다.
            UE_LOG(LogTemp, Warning, TEXT("[SeaBarrelSpawner] %s disabled: another nearby manager or matching fixed generator already owns this world/seed."), *GetName());
            // 중복 계획과 지급을 만들지 않는다.
            return false;
        // 현재 처리 범위를 마친다.
        }
    // 현재 처리 범위를 마친다.
    }
    // 실행 중 ID를 바꾸는 편집을 검출할 기준을 저장한다.
    NearbyWorldSeed = WorldSeed;
    // 시작 버전을 기억한다.
    NearbyGenerationVersion = GenerationVersion;
    // 시작 격자 크기를 기억한다.
    NearbyCellSize = CellSize;
    // 주변 모드에서는 등록 완료를 표시한다.
    bHasGenerated = true;
    // Pawn이 없어도 매초 다시 조회한다.
    GetWorldTimerManager().SetTimer(NearbyTimer, this, &ASeaBarrelSpawner::UpdateNearbyGeneration, NearbyUpdateInterval, true);
    // 적용 설정과 저장 한계를 한 번 알린다.
    UE_LOG(LogTemp, Log, TEXT("[SeaBarrelSpawner] Nearby enabled: cell=%.0fcm range=%.0f..%.0fcm cleanup=%.0fcm active<=%d, voyage=%d; no cross-session depletion."), CellSize, MinSpawnDistance, MaxSpawnDistance, DespawnDistance, MaxActiveBarrels, VoyageIndex);
    // 이후 작업은 반복 타이머가 수행한다.
    return true;
// 현재 처리 범위를 마친다.
}


// 구역마다 반복하지 않고 갱신당 한 번 월드 배치 정보를 모은다.
bool ASeaBarrelSpawner::BuildNearbyPlacementContext(TArray<UWaterBodyComponent*>& Bodies, FCollisionQueryParams& Params, double& TerrainTraceTop) const
// 현재 처리 범위를 시작한다.
{
    // 현재 갱신에서 사용할 월드를 읽는다.
    UWorld* World = GetWorld();
    // 종료된 월드에서는 조회하지 않는다.
    if (!World)
        // 수면 정보가 준비되지 않은 것으로 처리한다.
        return false;
    // 기본 지형 검사 시작 높이를 준비한다.
    TerrainTraceTop = SpawnArea->GetComponentLocation().Z + ObstacleCheckHeight;
    // 물과 정적 장애물을 하나의 월드 순회에서 조사한다.
    for (TActorIterator<AActor> It(World); It; ++It)
    // 현재 처리 범위를 시작한다.
    {
        // 물 충돌은 고체 장애물 검사에서 제외한다.
        if (AWaterBody* WaterActor = Cast<AWaterBody>(*It))
        // 현재 처리 범위를 시작한다.
        {
            // 부력을 위한 Water 충돌을 장애물로 보지 않는다.
            Params.AddIgnoredActor(WaterActor);
            // 지정한 물 또는 현재 로드된 물 목록을 만든다.
            if ((!WaterBody || WaterActor == WaterBody.Get()) && WaterActor->GetWaterBodyComponent())
                // 이번 갱신의 모든 구역에서 수면 조회를 재사용한다.
                Bodies.Add(WaterActor->GetWaterBodyComponent());
            // 물에는 정적 지형 최고 높이 검사를 하지 않는다.
            continue;
        // 현재 처리 범위를 마친다.
        }
        // 이 액터의 충돌 컴포넌트를 임시로 보관한다.
        TInlineComponentArray<UPrimitiveComponent*> Components;
        // 정적 장애물의 bounds를 확인한다.
        It->GetComponents(Components);
        // 전체 지형보다 높은 시작 위치를 계산한다.
        for (const UPrimitiveComponent* Component : Components)
        // 현재 처리 범위를 시작한다.
        {
            // 물리 통을 막는 정적 지형만 포함한다.
            if (Component->IsQueryCollisionEnabled() && Component->GetCollisionObjectType() == ECC_WorldStatic && Component->GetCollisionResponseToChannel(ECC_PhysicsBody) == ECR_Block)
            // 현재 처리 범위를 시작한다.
            {
                // 컴포넌트 상단을 읽는다.
                const double Top = Component->Bounds.GetBox().Max.Z;
                // 잘못된 bounds가 검사 높이를 오염시키지 않게 한다.
                if (FMath::IsFinite(Top))
                    // 높은 섬 위에서부터 지형 검사를 시작한다.
                    TerrainTraceTop = FMath::Max(TerrainTraceTop, Top + 100.);
            // 현재 처리 범위를 마친다.
            }
        // 현재 처리 범위를 마친다.
        }
    // 현재 처리 범위를 마친다.
    }
    // 로드된 물의 조회 순서를 안정적으로 정렬한다.
    Bodies.Sort([](const UWaterBodyComponent& A, const UWaterBodyComponent& B)
    // 현재 처리 범위를 시작한다.
    {
        // 같은 상태에서 같은 물 선택 순서를 사용한다.
        return A.GetPathName() < B.GetPathName();
    // 물 목록 정렬을 마친다.
    });
    // 사용자 제외 볼륨 자체는 고체 쿼리에서 무시한다.
    for (AVolume* Volume : ExclusionVolumes)
        // 유효한 제외 볼륨만 등록한다.
        if (IsValid(Volume))
            // 제외 판정은 명시적인 영역 검사에서 처리한다.
            Params.AddIgnoredActor(Volume);
    // 물이 전혀 로드되지 않았으면 계획을 소진하지 않고 대기한다.
    return !Bodies.IsEmpty();
// 현재 처리 범위를 마친다.
}

// 계획은 정적 지형만 보고 실제 생성은 동적 장애물도 검사한다.
bool ASeaBarrelSpawner::IsPlacementClear(const FVector& Surface, double TerrainTraceTop, const FCollisionQueryParams& Params, bool bIncludeDynamic) const
// 현재 처리 범위를 시작한다.
{
    // 충돌 쿼리를 실행할 월드를 가져온다.
    UWorld* World = GetWorld();
    // 종료된 월드에서는 배치를 허용하지 않는다.
    if (!World)
        // 다음 갱신에서 다시 검사한다.
        return false;
    // 사용자 지정 금지 영역을 확인한다.
    for (AVolume* Volume : ExclusionVolumes)
        // 통의 검사 반지름까지 제외 영역에 포함되면 거절한다.
        if (IsValid(Volume) && Volume->GetWorld() == World && Volume->EncompassesPoint(Surface, SpawnClearanceRadius))
            // 제외 영역에는 계획과 실제 생성 모두 하지 않는다.
            return false;
    // 기존 PhysicsBody 차단 기준을 유지한다.
    const auto HasSolidHit = [](const TArray<FHitResult>& Hits)
    // 현재 처리 범위를 시작한다.
    {
        // Overlap 트리거와 고체 장애물을 구분한다.
        for (const FHitResult& Hit : Hits)
        // 현재 처리 범위를 시작한다.
        {
            // 실제 맞은 컴포넌트를 확인한다.
            const UPrimitiveComponent* Component = Hit.GetComponent();
            // 물리 통을 막는 대상만 장애물로 처리한다.
            if (Component && Component->GetCollisionResponseToChannel(ECC_PhysicsBody) == ECR_Block)
                // 하나라도 고체이면 배치를 보류한다.
                return true;
        // 현재 처리 범위를 마친다.
        }
        // Overlap만 있었다면 통과시킨다.
        return false;
    // 충돌 결과 판별 함수를 마친다.
    };
    // 섬과 부두의 정적 충돌을 먼저 검사한다.
    FCollisionObjectQueryParams TerrainObjects(ECC_WorldStatic);
    // 각 쿼리의 충돌 결과를 보관한다.
    TArray<FHitResult> Hits;
    // 높은 지형보다 위에서 아래로 검사한다.
    const FVector TerrainStart(Surface.X, Surface.Y, FMath::Max(TerrainTraceTop, Surface.Z + ObstacleCheckHeight));
    // 얕은 곳과 높은 육지가 수면을 덮는 상황을 확인한다.
    World->LineTraceMultiByObjectType(Hits, TerrainStart, Surface - FVector(0.f, 0.f, MinWaterDepth), TerrainObjects, Params);
    // 지형이 수면 주변을 막으면 생성하지 않는다.
    if (HasSolidHit(Hits))
        // 최초 계획 또는 현재 활성화를 거절한다.
        return false;
    // 최초 계획은 움직이지 않는 장애물만 사용한다.
    FCollisionObjectQueryParams Objects(ECC_WorldStatic);
    // 실제 액터를 만들기 직전에만 배와 동적 장애물을 확인한다.
    if (bIncludeDynamic)
    // 현재 처리 범위를 시작한다.
    {
        // 이동하는 장애물을 포함한다.
        Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
        // 현재 물리 물체를 포함한다.
        Objects.AddObjectTypesToQuery(ECC_PhysicsBody);
        // 현재 플레이어와 배를 포함한다.
        Objects.AddObjectTypesToQuery(ECC_Pawn);
    // 현재 처리 범위를 마친다.
    }
    // 앞선 지형 ray 결과를 비운다.
    Hits.Reset();
    // 통 위쪽 여유부터 검사한다.
    const FVector Start = Surface + FVector(0.f, 0.f, ObstacleCheckHeight + FMath::Abs(SpawnHeightOffset));
    // 필요한 수심까지 검사한다.
    const FVector End = Surface - FVector(0.f, 0.f, MinWaterDepth + FMath::Abs(SpawnHeightOffset));
    // 통 주변에 충분한 공간이 있는지 확인한다.
    World->SweepMultiByObjectType(Hits, Start, End, FQuat::Identity, Objects, FCollisionShape::MakeSphere(SpawnClearanceRadius), Params);
    // 동적 장애물은 계획을 바꾸지 않고 이번 생성만 보류한다.
    return !HasSolidHit(Hits);
// 현재 처리 범위를 마친다.
}

// 정해진 후보 번호를 이어 검사해 한 구역의 계획을 만든다.
void ASeaBarrelSpawner::PlanNearbyCell(const FIntPoint& Cell, const TArray<UWaterBodyComponent*>& Bodies, const FCollisionQueryParams& Params, double TerrainTraceTop, int32& RemainingChecks)
// 현재 처리 범위를 시작한다.
{
    // 이미 확보한 구역 캐시를 찾는다.
    FSeaBarrelCellState* State = CachedCells.Find(Cell);
    // 구역이 없거나 계획이 끝났다면 다시 뽑지 않는다.
    if (!State || State->bPlanComplete)
        // 회수한 수만큼 재충전하지 않는다.
        return;
    // 이웃 구역과의 최소 간격을 경계 양쪽에서 확보한다.
    const double Margin = static_cast<double>(MinBarrelSpacing) * 0.5;
    // 후보를 놓을 실제 내부 너비를 계산한다.
    const double Range = static_cast<double>(CellSize) - 2. * Margin;
    // 같은 구역의 간격 검사를 준비한다.
    const double SpacingSquared = FMath::Square(static_cast<double>(MinBarrelSpacing));
    // 전체 갱신 예산과 구역별 후보 상한을 모두 적용한다.
    while (RemainingChecks > 0 && State->NextCandidateIndex < MaxCandidateAttempts && State->RecordIndices.Num() < TargetBarrelCount)
    // 현재 처리 범위를 시작한다.
    {
        // 수면 검사를 시작하기 전에 예산을 소비한다.
        --RemainingChecks;
        // 탈락해도 고정 후보 번호를 다시 사용하지 않는다.
        const int32 CandidateIndex = State->NextCandidateIndex++;
        // 구역과 항차에 따른 위치 난수를 만든다.
        FRandomStream PositionRandom(static_cast<int32>(MakeRegionCandidateSeed(Cell, CandidateIndex, 0x504f5331u)));
        // 액터 위치와 무관한 고정 월드 격자 X를 계산한다.
        const double X = static_cast<double>(Cell.X) * CellSize + Margin + PositionRandom.GetFraction() * Range;
        // 음수 셀도 같은 규칙으로 Y를 계산한다.
        const double Y = static_cast<double>(Cell.Y) * CellSize + Margin + PositionRandom.GetFraction() * Range;
        // 실제 높이는 아래 수면 조회가 결정한다.
        const FVector Candidate(X, Y, SpawnArea->GetComponentLocation().Z);
        // 검증된 평균 수면을 받을 변수를 만든다.
        FVector Surface = FVector::ZeroVector;
        // 물 깊이·실제 물 충돌·정적 지형을 확인한다.
        if (!FindWaterSurface(Candidate, Bodies, Surface) || !IsPlacementClear(Surface, TerrainTraceTop, Params, false))
            // 육지나 금지 영역 후보는 이번 항차 계획에서 제외한다.
            continue;
        // 이미 계획한 같은 구역 통과의 간격을 검사한다.
        bool bTooClose = false;
        // 아직 액터가 없는 기록도 간격을 예약한다.
        for (int32 ExistingIndex : State->RecordIndices)
            // 회수 여부와 무관하게 최초 배치를 유지한다.
            if (FVector::DistSquared2D(Surface, GeneratedRecords[ExistingIndex].InitialLocation) < SpacingSquared)
                // 너무 가까운 후보는 사용하지 않는다.
                bTooClose = true;
        // 최소 25m 기본 간격을 지킨다.
        if (bTooClose)
            // 다음 고정 후보를 검사한다.
            continue;
        // 아직 액터를 만들지 않고 내용물과 위치만 기록한다.
        FSeaBarrelSpawnRecord Record;
        // 항차와 구역을 포함한 ID를 만든다.
        Record.BarrelID = FName(*FString::Printf(TEXT("Barrel_%d_%d_V%d_%d_%d_%d"), WorldSeed, GenerationVersion, VoyageIndex, Cell.X, Cell.Y, CandidateIndex));
        // 탈락 후보 때문에 번호를 당기지 않는다.
        Record.CandidateIndex = CandidateIndex;
        // 재활성화 시 사용할 최초 위치를 보관한다.
        Record.InitialLocation = Surface + FVector(0.f, 0.f, SpawnHeightOffset);
        // 보상은 계획 때 한 번 정한다.
        ChooseRegionLoot(Cell, CandidateIndex, Record.ItemID, Record.Quantity, Record.bIsTradeGood);
        // 같은 항차의 단일 기록 목록에 추가한다.
        const int32 RecordIndex = GeneratedRecords.Add(Record);
        // 지급 직전 ID 조회에 사용할 인덱스를 연결한다.
        RecordIndexByID.Add(Record.BarrelID, RecordIndex);
        // 구역에는 기록 인덱스만 보관한다.
        State->RecordIndices.Add(RecordIndex);
    // 현재 처리 범위를 마친다.
    }
    // 적게 생성된 구역도 후보가 소진되면 재추첨하지 않는다.
    State->bPlanComplete = State->NextCandidateIndex >= MaxCandidateAttempts || State->RecordIndices.Num() >= TargetBarrelCount;
// 현재 처리 범위를 마친다.
}

// 재방문 시에도 최초 계획의 위치와 보상으로 생성한다.
bool ASeaBarrelSpawner::SpawnRecordedBarrel(int32 RecordIndex)
// 현재 처리 범위를 시작한다.
{
    // 항차 전환으로 지워진 인덱스를 사용하지 않는다.
    if (!GeneratedRecords.IsValidIndex(RecordIndex))
        // 이번 생성 시도를 취소한다.
        return false;
    // BP 초기화 중 상태가 바뀌어도 원본 인덱스를 다시 참조하지 않게 복사한다.
    const FSeaBarrelSpawnRecord Record = GeneratedRecords[RecordIndex];
    // 생성 콜백 중 입항과 재출항이 연속 발생하는 경우를 구분한다.
    const int32 SpawnVoyage = VoyageIndex;
    // 회수한 통과 이미 살아 있는 통을 중복 생성하지 않는다.
    if (Record.bCollected || ActiveBarrels.Contains(Record.BarrelID))
        // 같은 ID는 동시에 하나만 활성화한다.
        return false;
    // 최초 위치에서 고정 구역 좌표를 복원한다.
    const FIntPoint Cell(FMath::FloorToInt(Record.InitialLocation.X / CellSize), FMath::FloorToInt(Record.InitialLocation.Y / CellSize));
    // 회전도 같은 항차와 후보에서 재현한다.
    FRandomStream RotationRandom(static_cast<int32>(MakeRegionCandidateSeed(Cell, Record.CandidateIndex, 0x59415731u)));
    // 초기 위치 복원 정책을 적용한다.
    const FTransform Transform(FRotator(0.f, RotationRandom.FRandRange(0.f, 360.f), 0.f), Record.InitialLocation);
    // 기존 통 BP를 지연 생성한다.
    AFloatingBarrel* Barrel = GetWorld()->SpawnActorDeferred<AFloatingBarrel>(BarrelClass, Transform, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn, ESpawnActorScaleMethod::OverrideRootScale);
    // 생성에 실패한 기록은 지우지 않는다.
    if (!Barrel)
        // 다음 순환에서 같은 기록을 재시도한다.
        return false;
    // BeginPlay 전에 계획된 보상을 확정한다.
    if (!Barrel->InitializeGeneratedLoot(Record.BarrelID, Record.ItemID, Record.Quantity, Record.bIsTradeGood))
    // 현재 처리 범위를 시작한다.
    {
        // 초기화 실패 액터를 정리한다.
        Barrel->Destroy();
        // 다른 후보 보상으로 교체하지 않는다.
        return false;
    // 현재 처리 범위를 마친다.
    }
    // 기존 메쉬·부력·센서 초기화를 완료한다.
    Barrel->FinishSpawning(Transform);
    // BP가 초기화 중 제거한 액터는 추적하지 않는다.
    if (!IsValid(Barrel) || Barrel->IsActorBeingDestroyed())
        // 기록은 남겨 둔다.
        return false;
    // 기존 물리 루트가 실제로 준비됐는지 확인한다.
    const UPrimitiveComponent* PhysicsRoot = Cast<UPrimitiveComponent>(Barrel->GetRootComponent());
    // 물리 실패나 초기화 중 항차 전환을 감지한다.
    if (!PhysicsRoot || !PhysicsRoot->IsSimulatingPhysics() || bIsInHarbor || bNearbyStopped || VoyageIndex != SpawnVoyage || !RecordIndexByID.Contains(Record.BarrelID))
    // 현재 처리 범위를 시작한다.
    {
        // 준비되지 않은 통을 월드에 남기지 않는다.
        Barrel->Destroy();
        // 실패한 시도도 이번 갱신의 생성 예산을 소비한다.
        return false;
    // 현재 처리 범위를 마친다.
    }
    // 이후 회수 요청은 이 포인터와 ID가 일치해야 한다.
    ActiveBarrels.Add(Record.BarrelID, Barrel);
    // 필요할 때만 개별 활성화 로그를 출력한다.
    if (bLogEachBarrel)
        // 최초 생성과 재방문을 같은 ID로 비교한다.
        UE_LOG(LogTemp, Log, TEXT("[SeaBarrelSpawner] activated id=%s location=%s item=%s quantity=%d active=%d"), *Record.BarrelID.ToString(), *Record.InitialLocation.ToString(), *Record.ItemID.ToString(), Record.Quantity, ActiveBarrels.Num());
    // 활성 상한에 포함될 액터가 준비됐다.
    return true;
// 현재 처리 범위를 마친다.
}


// 항구 하나의 이벤트가 아닌 현재 모든 항구 겹침으로 입출항을 결정한다.
bool ASeaBarrelSpawner::RefreshHarborState(APawn* CurrentPawn)
// 현재 처리 범위를 시작한다.
{
    // 항구와 배가 속한 현재 월드를 가져온다.
    UWorld* World = GetWorld();
    // 종료 중에는 항차를 바꾸지 않는다.
    if (!World || World->bIsTearingDown || bNearbyStopped)
        // 다음 갱신에서만 다시 확인한다.
        return false;
    // 저장된 항구 복원 상태를 확인한다.
    const UStarizonGameInstance* GI = Cast<UStarizonGameInstance>(GetGameInstance());
    // 복원 이동을 실제 출항으로 오해하지 않도록 기다린다.
    if (GI && (GI->IsPortRestorePending() || !GI->GetPortRestoreError().IsEmpty()))
        // 복원 완료 또는 오류 해결 전 생성과 항차 전이를 보류한다.
        return false;
    // 현재 배를 조종하면 그 배가 가장 명확한 기준이다.
    if (APlayerShipPawn* CurrentShip = Cast<APlayerShipPawn>(CurrentPawn))
        // 이후 보행 중에도 같은 배를 추적한다.
        TrackedShip = CurrentShip;
    // 첫 시작이나 배 교체 뒤에는 유일한 배만 선택한다.
    if (!TrackedShip.IsValid() || TrackedShip->GetWorld() != World)
    // 현재 처리 범위를 시작한다.
    {
        // 다른 월드 또는 제거된 배의 참조를 비운다.
        TrackedShip.Reset();
        // 유일한 배 후보를 찾는다.
        APlayerShipPawn* OnlyShip = nullptr;
        // 임의의 여러 배 중 하나를 선택하지 않는다.
        for (TActorIterator<APlayerShipPawn> It(World); It; ++It)
        // 현재 처리 범위를 시작한다.
        {
            // 제거 예정인 배는 후보에서 제외한다.
            if (It->IsActorBeingDestroyed())
                // 유효한 배만 센다.
                continue;
            // 두 번째 배가 있으면 탑승 전에는 소유 배를 확정할 수 없다.
            if (OnlyShip)
                // 실제 조종 배가 확인될 때까지 기다린다.
                return false;
            // 현재 유일한 배 후보를 보관한다.
            OnlyShip = *It;
        // 현재 처리 범위를 마친다.
        }
        // 배가 하나일 때만 초기 항구 상태를 조회한다.
        TrackedShip = OnlyShip;
    // 현재 처리 범위를 마친다.
    }
    // 배가 없는 준비 단계에서는 출항으로 판정하지 않는다.
    if (!TrackedShip.IsValid())
        // 다음 타이머에서 다시 찾는다.
        return false;
    // 언로드된 항구 참조를 누적하지 않는다.
    BoundPorts.RemoveAll([](const TWeakObjectPtr<APortArea>& Port)
    // 현재 처리 범위를 시작한다.
    {
        // 살아 있는 구독만 보관한다.
        return !Port.IsValid();
    // 만료된 항구 참조 제거를 마친다.
    });
    // 하나 이상의 항구와 겹치는지 집계한다.
    bool bAnyHarbor = false;
    // 새로 로드된 항구까지 매 갱신에 포함한다.
    for (TActorIterator<APortArea> It(World); It; ++It)
    // 현재 처리 범위를 시작한다.
    {
        // 현재 항구 액터를 읽는다.
        APortArea* Port = *It;
        // 구성되지 않거나 종료된 항구는 제외한다.
        if (Port->IsActorBeingDestroyed() || Port->PortID.IsNone() || !IsValid(Port->ArrivalArea.Get()))
            // 실제로 입출항을 감지하는 항구만 사용한다.
            continue;
        // 새 항구에만 두 이벤트를 연결한다.
        if (!BoundPorts.Contains(TWeakObjectPtr<APortArea>(Port)))
        // 현재 처리 범위를 시작한다.
        {
            // 구독 전에 이미 입항한 상태도 아래 실제 겹침으로 보완한다.
            Port->OnPortEntered.AddUniqueDynamic(this, &ASeaBarrelSpawner::HandlePortStateChanged);
            // 이벤트는 전체 집계 재확인의 신호로만 사용한다.
            Port->OnPortExited.AddUniqueDynamic(this, &ASeaBarrelSpawner::HandlePortStateChanged);
            // 종료 시 해제할 항구를 기억한다.
            BoundPorts.Add(Port);
        // 현재 처리 범위를 마친다.
        }
        // 중첩 항구 중 하나라도 겹치면 계속 입항 상태다.
        bAnyHarbor |= Port->ArrivalArea->IsOverlappingActor(TrackedShip.Get());
    // 현재 처리 범위를 마친다.
    }
    // 적 함선과 교전·추격 중이면 입출항 판정을 바꾸지 않고 기존 항구 상태를 유지한다(전투 종료 후 다음 갱신에서 반영).
    if (const UNavalCombatSubsystem* NavalCombat = World->GetSubsystem<UNavalCombatSubsystem>(); NavalCombat && NavalCombat->IsPlayerInCombat())
        // 통 생성 갱신은 기존 항구 상태로 계속 진행한다.
        return !bNearbyStopped;
    // 같은 상태의 반복 호출은 항차를 초기화하지 않는다.
    SetHarborState(bAnyHarbor);
    // 실제 항구 상태 확인이 끝났음을 알린다.
    return !bNearbyStopped;
// 현재 처리 범위를 마친다.
}

// 입출항 이벤트마다 현재 전체 겹침을 재확인한다.
void ASeaBarrelSpawner::HandlePortStateChanged(FName PortID, APlayerShipPawn* Ship)
// 현재 처리 범위를 시작한다.
{
    // 고정 모드와 종료 중인 관리자는 이벤트를 처리하지 않는다.
    if (!bGenerateAroundPlayer || bNearbyStopped || !GetWorld())
        // 추가 액터나 항차를 만들지 않는다.
        return;
    // 현재 조종 배가 바뀌었는지도 함께 반영한다.
    APlayerController* PC = GetWorld()->GetFirstPlayerController();
    // 이벤트 PortID 하나나 저장 LastPortID로 출항을 판단하지 않는다.
    RefreshHarborState(PC ? PC->GetPawn() : nullptr);
// 현재 처리 범위를 마친다.
}

// 현재 렌더링에 사용하는 화면 투영을 확장해 생성 보류 영역을 만든다.
bool ASeaBarrelSpawner::BuildSpawnViewFrustum(APlayerController* PlayerController, FConvexVolume& OutFrustum) const
// 카메라 정보 수집을 시작한다.
{
    // 이 단일 플레이어 화면을 소유한 로컬 플레이어를 찾는다.
    ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
    // 화면이 아직 준비되지 않았다면 이번 생성만 보류한다.
    if (!LocalPlayer || !LocalPlayer->ViewportClient || !LocalPlayer->ViewportClient->Viewport)
        // 잘못된 카메라를 가정해 눈앞에 생성하지 않는다.
        return false;
    // 종횡비와 카메라 위치·회전을 포함한 실제 투영 정보를 준비한다.
    FSceneViewProjectionData ProjectionData;
    // 화면 초기화·최소화 등으로 유효한 투영이 없으면 다음 갱신을 기다린다.
    if (!LocalPlayer->GetProjectionData(LocalPlayer->ViewportClient->Viewport, ProjectionData) || !ProjectionData.IsValidViewRectangle())
        // 거리 정리와 항구 상태는 이 함수 호출 전에 계속 처리한다.
        return false;
    // 월드 위치를 클립 공간으로 바꾸는 행렬을 계산한다.
    FMatrix ViewProjection = ProjectionData.ComputeViewProjectionMatrix();
    // 잘못된 카메라 행렬로 모든 후보가 시야 밖이라고 판단하지 않는다.
    if (ViewProjection.ContainsNaN())
        // 정상 카메라가 복원될 때까지 대기한다.
        return false;
    // 양쪽 가장자리에 같은 여유를 더하므로 전체 폭은 비율의 두 배만큼 늘린다.
    const double ScreenScale = 1. / (1. + 2. * SpawnScreenMargin);
    // 비대칭 투영과 직교 카메라도 처리하도록 두 클립 좌표의 모든 계수를 조절한다.
    for (int32 Row = 0; Row < 4; ++Row)
    // 현재 행의 가로·세로 클립 좌표를 확장한다.
    {
        // 가로 클립 좌표를 줄여 더 넓은 월드 영역을 화면 안으로 취급한다.
        ViewProjection.M[Row][0] *= ScreenScale;
        // 세로도 같은 여유를 적용하며 깊이와 원근 나눗셈 좌표는 유지한다.
        ViewProjection.M[Row][1] *= ScreenScale;
    // 행렬 확장을 끝낸다.
    }
    // 언리얼의 역방향 깊이 투영과 유효한 근·원거리 평면을 그대로 사용한다.
    GetViewFrustumBounds(OutFrustum, ViewProjection, true, true);
    // 최소한 네 측면이 구성돼야 안전하게 화면 밖을 판단할 수 있다.
    return OutFrustum.Planes.Num() >= 4;
// 시야 부피 생성을 끝낸다.
}

// 한 번의 갱신에서 정리·계획·생성 예산을 각각 적용한다.
void ASeaBarrelSpawner::UpdateNearbyGeneration()
// 현재 처리 범위를 시작한다.
{
    // 이번 타이머의 실행 월드를 확인한다.
    UWorld* World = GetWorld();
    // 종료·중복·재진입 상황에서는 아무 작업도 하지 않는다.
    if (!World || World->bIsTearingDown || !HasAuthority() || !bGenerateAroundPlayer || bNearbyStopped || bIsGenerating)
        // 다음 정상 갱신을 기다린다.
        return;
    // 실행 중 바뀐 잘못된 설정도 검출한다.
    FString Error;
    // 동일 항차의 ID 좌표계를 실행 중 변경하지 못하게 한다.
    if (!ValidateNearbySettings(Error) || WorldSeed != NearbyWorldSeed || GenerationVersion != NearbyGenerationVersion || CellSize != NearbyCellSize)
    // 현재 처리 범위를 시작한다.
    {
        // 안전하지 않은 재해석 대신 생성 작업을 중단한다.
        bNearbyStopped = true;
        // 설정 실패를 매초 반복하지 않는다.
        GetWorldTimerManager().ClearTimer(NearbyTimer);
        // 재시작이 필요한 이유를 알린다.
        UE_LOG(LogTemp, Warning, TEXT("[SeaBarrelSpawner] Nearby stopped: restart after changing seed/version/cell size or invalid settings. %s"), *Error);
        // 기존 소진 기록은 삭제하지 않는다.
        return;
    // 현재 처리 범위를 마친다.
    }
    // 이 단일 플레이어 게임의 현재 컨트롤러를 찾는다.
    APlayerController* PC = World->GetFirstPlayerController();
    // 보행이면 캐릭터, 탑승이면 배를 중심으로 사용한다.
    APawn* Pawn = PC ? PC->GetPawn() : nullptr;
    // 조종 Pawn이 없는 초기화 단계에서는 대기한다.
    if (!IsValid(Pawn))
        // 반복 타이머는 계속 유지한다.
        return;
    // 생성 중 재귀 호출을 막는다.
    TGuardValue<bool> GenerationGuard(bIsGenerating, true);
    // 복원 대기와 실제 입항 중에는 생성하지 않는다.
    if (!RefreshHarborState(Pawn) || bIsInHarbor)
        // 출항이 확인된 후 다음 갱신에서 진행한다.
        return;
    // 콜백이 항차를 바꾸면 이전 후보 인덱스를 더 이상 사용하지 않는다.
    const int32 UpdateVoyage = VoyageIndex;
    // 거리 기준은 현재 조종 Pawn의 실제 위치다.
    const FVector Focus = Pawn->GetActorLocation();
    // 격자 좌표 정수 변환 범위를 지킨다.
    if (Focus.ContainsNaN() || FMath::Abs(Focus.X / CellSize) > MAX_int32 - 10. || FMath::Abs(Focus.Y / CellSize) > MAX_int32 - 10.)
        // 유효한 위치로 복귀할 때까지 기다린다.
        return;
    // 멀어진 통의 제거 거리를 준비한다.
    const double CleanupSquared = FMath::Square(static_cast<double>(DespawnDistance));
    // 맵 순회 중 제거 콜백이 발생하지 않도록 모아 둔다.
    TArray<TWeakObjectPtr<AFloatingBarrel>> ToDestroy;
    // 활성 통 상한 안의 참조만 정리한다.
    for (auto It = ActiveBarrels.CreateIterator(); It; ++It)
    // 현재 처리 범위를 시작한다.
    {
        // 살아 있는 액터인지 확인한다.
        AFloatingBarrel* Barrel = It.Value().Get();
        // 실제 통이 충분히 멀어졌을 때만 정리한다.
        if (!Barrel || Barrel->IsActorBeingDestroyed() || FVector::DistSquared2D(Focus, Barrel->GetActorLocation()) > CleanupSquared)
        // 현재 처리 범위를 시작한다.
        {
            // 아직 살아 있으면 순회 뒤 제거할 목록에 넣는다.
            if (Barrel && !Barrel->IsActorBeingDestroyed())
                // 제거는 회수 상태를 바꾸지 않는다.
                ToDestroy.Add(Barrel);
            // 만료되거나 멀어진 활성 참조를 제거한다.
            It.RemoveCurrent();
        // 현재 처리 범위를 마친다.
        }
    // 현재 처리 범위를 마친다.
    }
    // 참조 정리가 끝난 뒤 실제 액터를 제거한다.
    for (const TWeakObjectPtr<AFloatingBarrel>& WeakBarrel : ToDestroy)
        // 다른 콜백에서 먼저 제거됐는지 다시 확인한다.
        if (AFloatingBarrel* Barrel = WeakBarrel.Get())
            // 최초 계획과 보상은 계속 캐시에 남긴다.
            Barrel->Destroy();
    // 제거 콜백에서 입항 또는 새 출항이 발생했다면 이번 갱신을 끝낸다.
    if (bIsInHarbor || bNearbyStopped || VoyageIndex != UpdateVoyage)
        // 새 항차는 다음 타이머에서 새 후보 목록으로 진행한다.
        return;
    // 활성 상한에 도달하면 구역 계획과 월드 충돌 정보 수집도 다음 갱신으로 미룬다.
    if (ActiveBarrels.Num() >= MaxActiveBarrels)
        // 기존 통은 계속 유지하고 불필요한 전체 월드 순회를 하지 않는다.
        return;
    // 이번 갱신의 모든 후보에서 같은 화면 기준을 사용한다.
    FConvexVolume SpawnViewFrustum;
    // 카메라가 준비되기 전에는 계획·생성을 미루되 앞선 거리 정리는 유지한다.
    if (bUseCameraSpawnGate && !BuildSpawnViewFrustum(PC, SpawnViewFrustum))
        // 다음 타이머 갱신에서 화면을 다시 확인한다.
        return;
    // 화면 안 후보도 띠의 바깥쪽에서는 허용해 전방 바다가 계속 비는 현상을 피한다.
    const double VisibleMinDistance = FMath::Lerp(static_cast<double>(MinSpawnDistance), static_cast<double>(MaxSpawnDistance), static_cast<double>(VisibleSpawnDistanceRatio));
    // 모든 후보에서 재사용할 화면 안 생성의 최소 거리 제곱을 구한다.
    const double VisibleMinDistanceSquared = FMath::Square(VisibleMinDistance);
    // 음수 월드 좌표도 올바른 고정 구역에 배정한다.
    const FIntPoint Center(FMath::FloorToInt(Focus.X / CellSize), FMath::FloorToInt(Focus.Y / CellSize));
    // 경계와 교차하는 구역까지 검사한다.
    const int32 Radius = FMath::CeilToInt(MaxSpawnDistance / CellSize) + 1;
    // 후보 활성화의 최대 거리를 준비한다.
    const double MaxDistanceSquared = FMath::Square(static_cast<double>(MaxSpawnDistance));
    // 이번 중심 주변 구역만 임시 목록에 넣는다.
    TArray<FIntPoint> NearbyCells;
    // 설정 검사로 최대 11열까지만 훑는다.
    for (int32 X = -Radius; X <= Radius; ++X)
    // 현재 처리 범위를 시작한다.
    {
        // 설정 검사로 최대 11행까지만 훑는다.
        for (int32 Y = -Radius; Y <= Radius; ++Y)
        // 현재 처리 범위를 시작한다.
        {
            // 후보 구역의 고정 좌표를 만든다.
            const FIntPoint Cell(Center.X + X, Center.Y + Y);
            // 구역의 왼쪽 월드 경계를 구한다.
            const double MinX = static_cast<double>(Cell.X) * CellSize;
            // 구역의 아래쪽 월드 경계를 구한다.
            const double MinY = static_cast<double>(Cell.Y) * CellSize;
            // 구역 사각형과 플레이어 사이의 최소 거리를 계산한다.
            const FVector Closest(FMath::Clamp(Focus.X, MinX, MinX + CellSize), FMath::Clamp(Focus.Y, MinY, MinY + CellSize), Focus.Z);
            // 생성 거리와 교차하는 구역만 사용한다.
            if (FVector::DistSquared2D(Focus, Closest) <= MaxDistanceSquared)
                // 멀리 떨어진 구역은 계획하거나 순환 검사하지 않는다.
                NearbyCells.Add(Cell);
        // 현재 처리 범위를 마친다.
        }
    // 현재 처리 범위를 마친다.
    }
    // 가까운 구역부터 안정적인 순서를 만든다.
    NearbyCells.Sort([Center](const FIntPoint& A, const FIntPoint& B)
    // 현재 처리 범위를 시작한다.
    {
        // 큰 좌표에서도 제곱 거리 오버플로를 피한다.
        const int64 AX = static_cast<int64>(A.X) - Center.X;
        // 중심과의 Y 차이를 구한다.
        const int64 AY = static_cast<int64>(A.Y) - Center.Y;
        // 비교 구역의 X 차이를 구한다.
        const int64 BX = static_cast<int64>(B.X) - Center.X;
        // 비교 구역의 Y 차이를 구한다.
        const int64 BY = static_cast<int64>(B.Y) - Center.Y;
        // 첫 구역의 중심 기준 정수 거리를 구한다.
        const int64 ADistance = AX * AX + AY * AY;
        // 둘째 구역의 중심 기준 정수 거리를 구한다.
        const int64 BDistance = BX * BX + BY * BY;
        // 동률에서는 고정 좌표 순서를 사용한다.
        return ADistance != BDistance ? ADistance < BDistance : (A.X != B.X ? A.X < B.X : A.Y < B.Y);
    // 주변 구역 정렬을 마친다.
    });
    // 검사할 구역이 없으면 종료한다.
    if (NearbyCells.IsEmpty())
        // 빈 배열로 나머지 연산을 하지 않는다.
        return;
    // 이번 갱신에서 재사용할 물 목록을 만든다.
    TArray<UWaterBodyComponent*> Bodies;
    // 모든 계획과 활성화에 같은 충돌 설정을 사용한다.
    FCollisionQueryParams Params(SCENE_QUERY_STAT(SeaBarrelNearby), false, this);
    // 한 번 계산한 지형 최고 높이를 재사용한다.
    double TerrainTraceTop = 0.;
    // 물이 준비되지 않았으면 후보를 소진하지 않는다.
    if (!BuildNearbyPlacementContext(Bodies, Params, TerrainTraceTop))
        // 다음 갱신에서 물 로드를 다시 확인한다.
        return;
    // 전체 후보 검사 예산을 공유한다.
    int32 RemainingPlanChecks = MaxPlanCandidatesPerUpdate;
    // 실제로 계획한 구역 수를 센다.
    int32 PlannedCells = 0;
    // 완료 구역을 건너뛰는 순회에도 상한을 둔다.
    int32 CellsVisited = 0;
    // 중심 이동으로 구역 목록 크기가 바뀌어도 유효한 순환 위치를 유지한다.
    PlanningCursor %= NearbyCells.Num();
    // 구역·후보 예산 중 하나라도 소진되면 멈춘다.
    while (CellsVisited < NearbyCells.Num() && PlannedCells < MaxCellPlansPerUpdate && RemainingPlanChecks > 0)
    // 현재 처리 범위를 시작한다.
    {
        // 이번에 계획할 구역을 순환 선택한다.
        const FIntPoint Cell = NearbyCells[PlanningCursor];
        // 막힌 구역 뒤의 구역도 다음 차례에 처리한다.
        PlanningCursor = (PlanningCursor + 1) % NearbyCells.Num();
        // 완료된 구역도 순회 비용에 포함한다.
        ++CellsVisited;
        // 처음 방문한 구역은 상한 안에서만 등록한다.
        if (!CachedCells.Contains(Cell))
        // 현재 처리 범위를 시작한다.
        {
            // 항차의 메모리 상한을 넘기지 않는다.
            if (CachedCells.Num() >= MaxCachedCells)
            // 현재 처리 범위를 시작한다.
            {
                // 같은 한도 경고를 매초 반복하지 않는다.
                if (!bCacheLimitWarned)
                    // 기존 회수 기록을 지우지 않는 정책을 알린다.
                    UE_LOG(LogTemp, Warning, TEXT("[SeaBarrelSpawner] Cell cache limit=%d reached; new cells paused until next departure, existing depletion retained."), MaxCachedCells);
                // 이후에는 기존 캐시 구역만 처리한다.
                bCacheLimitWarned = true;
                // 새 구역 계획을 안전하게 중단한다.
                continue;
            // 현재 처리 범위를 마친다.
            }
            // 기록이 없는 새 구역의 계획 상태를 만든다.
            CachedCells.Add(Cell);
        // 현재 처리 범위를 마친다.
        }
        // 이미 계획이 끝난 구역은 재충전하지 않는다.
        if (CachedCells.FindChecked(Cell).bPlanComplete)
            // 다음 미완료 구역을 선택한다.
            continue;
        // 이번 갱신의 구역 계획 예산을 소비한다.
        ++PlannedCells;
        // 실제 액터와 독립적인 최초 계획을 진행한다.
        PlanNearbyCell(Cell, Bodies, Params, TerrainTraceTop, RemainingPlanChecks);
    // 현재 처리 범위를 마친다.
    }
    // 현재 주변 구역의 최초 기록만 순환 검사한다.
    TArray<int32> NearbyRecords;
    // 멀어진 구역의 모든 기록을 매초 훑지 않는다.
    for (const FIntPoint& Cell : NearbyCells)
        // 아직 계획하지 않은 구역은 건너뛴다.
        if (const FSeaBarrelCellState* State = CachedCells.Find(Cell))
            // 후보 ID를 재추첨하지 않고 기존 인덱스를 사용한다.
            NearbyRecords.Append(State->RecordIndices);
    // 후보가 없거나 활성 상한에 도달하면 생성하지 않는다.
    if (NearbyRecords.IsEmpty() || ActiveBarrels.Num() >= MaxActiveBarrels)
        // 기존 통은 가까워져도 계속 유지한다.
        return;
    // 수동 배치 통과 다른 고정 생성기의 실제 통도 간격 검사에 포함한다.
    TArray<FVector> Occupied;
    // 통 위치 목록은 갱신당 한 번만 만든다.
    for (TActorIterator<AFloatingBarrel> It(World); It; ++It)
        // 숨겨진 회수 완료 통은 제외한다.
        if (It->IsAvailable())
            // 움직인 통의 현재 위치로 충돌 간격을 확인한다.
            Occupied.Add(It->GetActorLocation());
    // 눈앞 생성 금지 거리를 준비한다.
    const double MinDistanceSquared = FMath::Square(static_cast<double>(MinSpawnDistance));
    // 실제 통 사이의 최소 간격을 준비한다.
    const double SpacingSquared = FMath::Square(static_cast<double>(MinBarrelSpacing));
    // 한 갱신에 같은 후보를 반복 검사하지 않는다.
    const int32 CheckCount = FMath::Min(MaxActivationChecksPerUpdate, NearbyRecords.Num());
    // 실패한 생성 호출까지 포함해 실제 액터 작업량을 제한한다.
    int32 SpawnAttempts = 0;
    // 현재 목록에 맞게 순환 위치를 맞춘다.
    ActivationCursor %= NearbyRecords.Num();
    // 검사·생성·활성 개수 상한을 동시에 지킨다.
    for (int32 Check = 0; Check < CheckCount && SpawnAttempts < MaxSpawnsPerUpdate && ActiveBarrels.Num() < MaxActiveBarrels; ++Check)
    // 현재 처리 범위를 시작한다.
    {
        // 이전 갱신 다음 후보부터 순환 검사한다.
        const int32 Index = NearbyRecords[ActivationCursor];
        // 실패하거나 가까운 후보도 순환 위치를 진행시킨다.
        ActivationCursor = (ActivationCursor + 1) % NearbyRecords.Num();
        // 콜백으로 기록이 사라졌거나 항차가 바뀌었다면 오래된 인덱스를 읽지 않는다.
        if (!GeneratedRecords.IsValidIndex(Index) || bIsInHarbor || bNearbyStopped || VoyageIndex != UpdateVoyage)
            // 현재 후보 목록을 버리고 다음 갱신에서 다시 구성한다.
            break;
        // 최초 위치와 보상을 그대로 읽는다.
        const FSeaBarrelSpawnRecord& Record = GeneratedRecords[Index];
        // 회수된 후보나 현재 살아 있는 후보는 건너뛴다.
        if (Record.bCollected || ActiveBarrels.Contains(Record.BarrelID))
            // 빈자리를 다른 후보로 보충하지 않는다.
            continue;
        // 현재 플레이어와 최초 위치 사이의 거리를 계산한다.
        const double DistanceSquared = FVector::DistSquared2D(Focus, Record.InitialLocation);
        // 새 통은 300~700m 기본 범위 안에서만 생성한다.
        if (DistanceSquared < MinDistanceSquared || DistanceSquared > MaxDistanceSquared)
            // 가까운 후보의 계획과 보상은 나중을 위해 유지한다.
            continue;
        // 화면과 여유 영역에 걸친 후보는 기본 600m보다 멀어질 때까지 생성을 미룬다.
        if (bUseCameraSpawnGate && DistanceSquared < VisibleMinDistanceSquared && SpawnViewFrustum.IntersectSphere(Record.InitialLocation, SpawnVisibilityRadius))
            // 소진하거나 보상을 다시 정하지 않고 순환 커서로 다음 후보를 검사한다.
            continue;
        // 다른 실제 통의 접근 여부를 검사한다.
        bool bTooClose = false;
        // 이 갱신에서 먼저 생성한 통도 포함한다.
        for (const FVector& Other : Occupied)
            // 서로 다른 생성기의 통도 기본 25m 간격을 유지한다.
            if (FVector::DistSquared2D(Record.InitialLocation, Other) < SpacingSquared)
                // 가까운 통이 떠나기 전까지 보류한다.
                bTooClose = true;
        // 현재 물리 위치가 배치를 방해하면 기다린다.
        if (bTooClose)
            // ID와 보상을 교체하지 않는다.
            continue;
        // 최초 계획의 평균 수면 위치를 복원한다.
        const FVector ExpectedSurface = Record.InitialLocation - FVector(0.f, 0.f, SpawnHeightOffset);
        // 현재 로드된 물에서 다시 확인할 수면을 준비한다.
        FVector Surface = FVector::ZeroVector;
        // 물과 동적 장애물이 현재도 유효한지 확인한다.
        if (!FindWaterSurface(ExpectedSurface, Bodies, Surface) || FMath::Abs(Surface.Z - ExpectedSurface.Z) > 1. || !IsPlacementClear(Surface, TerrainTraceTop, Params, true))
            // 동적 장애물이나 변경된 수면은 같은 기록의 재시도로 처리한다.
            continue;
        // BP 초기화 콜백 뒤에도 참조를 안전하게 사용한다.
        const FVector PlannedLocation = Record.InitialLocation;
        // 실제 생성 호출 전에 예산을 소비한다.
        ++SpawnAttempts;
        // 최초 내용물을 그대로 설정해 통을 생성한다.
        if (SpawnRecordedBarrel(Index))
            // 같은 갱신의 다음 통도 실제 최소 간격을 지키게 한다.
            Occupied.Add(PlannedLocation);
        // BP 초기화 중 입항이나 중단이 발생하면 남은 작업을 멈춘다.
        if (bIsInHarbor || bNearbyStopped || VoyageIndex != UpdateVoyage)
            // 새 항차의 기록과 이전 후보 목록을 섞지 않는다.
            break;
    // 현재 처리 범위를 마친다.
    }
// 현재 처리 범위를 마친다.
}
