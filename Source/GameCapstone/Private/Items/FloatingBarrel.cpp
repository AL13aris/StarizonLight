// 프로젝트 설정의 설명 페이지에서 저작권 정보를 작성할 수 있습니다.


// 이 통 액터의 클래스 선언과 설정 변수를 포함합니다.
#include "Items/FloatingBarrel.h"
// 생성 구역에 회수 사실을 먼저 기록해 재방문 시 같은 통의 재지급을 막습니다.
#include "Items/SeaBarrelSpawner.h"
// 언리얼 Water 플러그인의 부력 컴포넌트를 사용합니다.
#include "BuoyancyComponent.h"
// StarizonOcean 브리지 등록 보조 함수를 사용할 수 있게 포함합니다.
#include "Ship/WaterSurfaceQuery.h"
// 기존 블루프린트와 호환되는 장면 컴포넌트를 사용합니다.
#include "Components/SceneComponent.h"
// 통의 외형과 물리 몸체를 담당하는 정적 메쉬 컴포넌트를 사용합니다.
#include "Components/StaticMeshComponent.h"
// 배가 회수 대상을 찾을 때 검사할 구체 컴포넌트를 사용합니다.
#include "Components/SphereComponent.h"
// 게임 인스턴스에서 인벤토리 서브시스템을 가져옵니다.
#include "Engine/GameInstance.h"
// 메쉬 에셋의 경계 상자와 충돌 데이터를 읽습니다.
#include "Engine/StaticMesh.h"
// 현재 월드와 중력 정보를 사용합니다.
#include "Engine/World.h"
// 메쉬에 단순 충돌 형상이 있는지 확인합니다.
#include "PhysicsEngine/BodySetup.h"
// 통의 내용물을 기존 인벤토리에 지급합니다.
#include "Player/InventorySubsystem.h"
// 회수를 요청한 액터가 플레이어 배인지 확인합니다.
#include "Ship/PlayerShipPawn.h"
// 아이템 ID를 화면에 표시할 이름으로 변환합니다.
#include "SystemManager/StarizonGameInstance.h"

// 통의 기본 컴포넌트와 물리 설정을 구성하는 생성자입니다.
AFloatingBarrel::AFloatingBarrel()
// 생성자 구현을 시작합니다.
{
    // 부력 계산은 Water의 부력 관리자가 수행하므로 통 자체의 매 프레임 호출은 끕니다.
    PrimaryActorTick.bCanEverTick = false;

    // 통의 외형과 물리 몸체로 사용할 메쉬 컴포넌트를 만듭니다.
    BarrelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BarrelMesh"));
    // 부력 컴포넌트가 물리 대상을 찾을 수 있도록 메쉬를 액터의 루트로 지정합니다.
    SetRootComponent(BarrelMesh);
    // 부력에 따라 통이 이동하고 회전할 수 있게 설정합니다.
    BarrelMesh->SetMobility(EComponentMobility::Movable);
    // 통 메쉬에 물리 시뮬레이션을 요청합니다.
    BarrelMesh->SetSimulatePhysics(true);
    // 통에 중력을 적용하여 부력과 균형을 이루게 합니다.
    BarrelMesh->SetEnableGravity(true);
    // 선형 이동 속도를 감쇠시켜 불필요한 미끄러짐을 줄입니다.
    BarrelMesh->SetLinearDamping(0.5f);
    // 회전 속도를 감쇠시켜 과도한 회전을 줄입니다.
    BarrelMesh->SetAngularDamping(2.f);
    // 이 통이 길찾기용 내비게이션 지형에 영향을 주지 않게 합니다.
    BarrelMesh->SetCanEverAffectNavigation(false);

    // 기존 컴포넌트 이름은 유지하되, 예전처럼 메쉬를 장면 루트 아래에 두지는 않습니다.
    // 기존 블루프린트의 참조를 유지할 호환용 장면 컴포넌트를 만듭니다.
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    // 호환용 컴포넌트가 물리 메쉬를 따라가게 연결합니다.
    SceneRoot->SetupAttachment(BarrelMesh);
    // 호환용 컴포넌트도 이동 가능한 상태로 둡니다.
    SceneRoot->SetMobility(EComponentMobility::Movable);
    // 기존 외형 루트 이름을 유지할 호환용 컴포넌트를 만듭니다.
    VisualRoot = CreateDefaultSubobject<USceneComponent>(TEXT("VisualRoot"));
    // 기존 외형 루트를 호환용 장면 컴포넌트 아래에 연결합니다.
    VisualRoot->SetupAttachment(SceneRoot);

    // 회수 대상 판정에 사용할 구체 컴포넌트를 만듭니다.
    PickupSphere = CreateDefaultSubobject<USphereComponent>(TEXT("PickupSphere"));
    // 통이 물리 이동할 때 회수 판정 구체도 함께 움직이게 합니다.
    PickupSphere->SetupAttachment(BarrelMesh);
    // 메쉬 크기를 반영하기 전의 기본 구체 반경을 60cm로 지정합니다.
    PickupSphere->InitSphereRadius(60.f);
    // 감지 구체를 통 메쉬의 물리 몸체에 자동으로 합치지 않습니다.
    PickupSphere->BodyInstance.bAutoWeld = false;
    // 회수 구체가 길찾기 지형에 영향을 주지 않게 합니다.
    PickupSphere->SetCanEverAffectNavigation(false);
    // 게임 화면에서는 감지 구체를 숨깁니다.
    PickupSphere->SetHiddenInGame(true);
    // 배치할 때 충돌이 꺼진 상태에서도 구체 충돌을 강제로 사용하지 않습니다.
    PickupSphere->bShouldCollideWhenPlacing = false;

    // 물 위에서 통을 떠 있게 하는 부력 컴포넌트를 만듭니다.
    Buoyancy = CreateDefaultSubobject<UBuoyancyComponent>(TEXT("Buoyancy"));
    // 언리얼 5.7의 동기 부력 경로는 메쉬 스케일을 적용하여 로컬 폰툰 위치를 변환합니다.
    // 두 경로 모두 반경은 월드 단위를 사용하므로, 위치 스케일이 중복 적용되지 않도록 동기 경로로 고정합니다.
    // 메쉬 스케일 처리 방식이 일정하도록 동기 부력 계산을 사용합니다.
    Buoyancy->bUseAsyncPath = false;
    // 폰툰 좌표를 질량중심 기준으로 추가 이동하지 않고 지정한 로컬 위치를 사용합니다.
    Buoyancy->BuoyancyData.bCenterPontoonsOnCOM = false;
    // 물속의 이동과 회전에 물의 저항을 적용합니다.
    Buoyancy->BuoyancyData.bApplyDragForcesInWater = true;
    // 이 바다 통에는 강의 흐름을 따르는 추가 힘을 적용하지 않습니다.
    Buoyancy->BuoyancyData.bApplyRiverForces = false;
    // 물 감지는 유지하면서 배를 막지 않는 충돌 응답을 설정합니다.
    ConfigureCollision();
// 생성자 구현을 마칩니다.
}

// 통의 물리 몸체와 회수 구체의 충돌 설정을 적용합니다.
void AFloatingBarrel::ConfigureCollision()
// 충돌 설정 함수의 구현을 시작합니다.
{
    // 부력에는 물리 몸체가 필요하지만, 어떤 채널에서도 배를 막거나 밀어내면 안 됩니다.
    // WorldStatic과의 겹침은 프로젝트의 WaterBodyCollision 영역을 감지하기 위해 유지합니다.
    // 통 메쉬에서 공간 검사와 물리 시뮬레이션을 모두 사용합니다.
    BarrelMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    // 통 메쉬를 물리 몸체 유형으로 분류합니다.
    BarrelMesh->SetCollisionObjectType(ECC_PhysicsBody);
    // 우선 모든 채널을 무시하여 다른 물체를 물리적으로 막지 않게 합니다.
    BarrelMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
    // 물 영역 감지에 필요한 정적 월드 채널과는 겹침만 허용합니다.
    BarrelMesh->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Overlap);
    // WaterBody에 들어가거나 나갈 때 겹침 이벤트를 발생시킵니다.
    BarrelMesh->SetGenerateOverlapEvents(true);

    // 회수 구체는 공간 검사에만 사용하고 물리 충돌에는 사용하지 않습니다.
    PickupSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    // 배의 대상 검색이 찾을 수 있도록 회수 구체를 동적 월드 유형으로 분류합니다.
    PickupSphere->SetCollisionObjectType(ECC_WorldDynamic);
    // 회수 구체가 다른 물체를 막거나 불필요하게 감지하지 않도록 기본 응답을 무시로 설정합니다.
    PickupSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
    // 폰 채널에 대해서는 물리 차단 없이 겹침 응답만 허용합니다.
    PickupSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    // 회수 판정은 배의 명시적인 공간 검사로 수행하므로 구체의 자동 겹침 이벤트는 끕니다.
    PickupSphere->SetGenerateOverlapEvents(false);
// 충돌 설정 함수의 구현을 마칩니다.
}

// 배치하거나 생성 설정을 갱신할 때 크기와 부력 값을 반영합니다.
void AFloatingBarrel::OnConstruction(const FTransform& Transform)
// 생성 설정 함수의 구현을 시작합니다.
{
    // 부모 액터의 생성 설정 처리를 먼저 수행합니다.
    Super::OnConstruction(Transform);
    // 현재 메쉬와 클래스 설정에 맞게 크기와 폰툰을 다시 계산합니다.
    ApplySizeAndBuoyancySettings();
// 생성 설정 함수의 구현을 마칩니다.
}

// 통의 크기, 회수 범위, 부력 계산값을 한 번에 설정합니다.
void AFloatingBarrel::ApplySizeAndBuoyancySettings()
// 크기와 부력 설정 함수의 구현을 시작합니다.
{
    // 설정된 배율을 0.1배부터 10배 사이로 제한합니다.
    const float SafeScale = FMath::Clamp(BarrelScale, 0.1f, 10.f);
    // 기존 스케일에 곱하지 않고 절대 균일 스케일을 지정하여 반복 적용 시 크기가 누적되지 않게 합니다.
    SetActorScale3D(FVector(SafeScale));
    // 설정을 갱신할 때도 동기 부력 계산 경로를 유지합니다.
    Buoyancy->bUseAsyncPath = false;
    // 자동 생성한 로컬 폰툰 위치에 추가 질량중심 보정을 적용하지 않습니다.
    Buoyancy->BuoyancyData.bCenterPontoonsOnCOM = false;
    // 이전 폰툰 목록을 비워 설정 변경 때 폰툰이 중복 추가되지 않게 합니다.
    Buoyancy->BuoyancyData.Pontoons.Reset();

    // 현재 통에 지정된 정적 메쉬 에셋을 가져옵니다.
    const UStaticMesh* Mesh = BarrelMesh->GetStaticMesh();
    // 메쉬가 아직 지정되지 않았으면 크기 기반 계산을 중단합니다.
    if (!Mesh) return;

    // 메쉬의 로컬 경계 상자를 가져옵니다.
    const FBox Bounds = Mesh->GetBoundingBox();
    // 로컬 경계 상자의 중심을 구합니다.
    const FVector Center = Bounds.GetCenter();
    // 각 축 방향으로 경계 상자 크기의 절반을 구합니다.
    const FVector Extent = Bounds.GetExtent();
    // 폰툰 구체의 월드 반경이 최소 5cm가 되도록 계산을 시작합니다.
    const float Radius = FMath::Max(5.f,
        // 가로와 세로 중 작은 반크기에 실제 배율과 0.8을 적용하여 반경을 구합니다.
        static_cast<float>(FMath::Min(Extent.X, Extent.Y)) * SafeScale * 0.8f);
    // 메쉬 중심에 사용자가 설정한 로컬 높이 보정을 더합니다.
    const FVector PontoonCenter = Center + FVector(0.f, 0.f, PontoonHeightOffset);
    // 메쉬 중심의 X축 양쪽에 폰툰을 배치합니다.
    for (int32 XSign : {-1, 1})
    // X축 양쪽 배치 반복을 시작합니다.
    {
        // 각 X축 위치에서 Y축 양쪽에도 폰툰을 배치합니다.
        for (int32 YSign : {-1, 1})
        // Y축 양쪽 배치 반복을 시작합니다.
        {
            // 위치는 메쉬 로컬 좌표를 사용하고 구체 반경에만 월드 스케일을 직접 반영합니다.
            // 계산한 반경과 중심을 바탕으로 폰툰 하나를 추가합니다.
            Buoyancy->AddCustomPontoon(Radius, PontoonCenter
                // 가로와 세로 반크기의 절반씩 떨어진 네 위치 중 현재 위치를 지정합니다.
                + FVector(XSign * Extent.X * 0.5f, YSign * Extent.Y * 0.5f, 0.f));
        // 현재 X축 위치의 Y축 양쪽 배치를 마칩니다.
        }
    // 총 네 개의 폰툰 배치를 마칩니다.
    }

    // 에셋의 기준점이 중심이 아니라 바닥에 있어도 보이는 메쉬를 회수 구체가 감싸게 합니다.
    // 회수 구체의 중심을 메쉬의 로컬 경계 중심으로 옮깁니다.
    PickupSphere->SetRelativeLocation(Center);
    // 회수 구체 자체의 추가 배율을 없애 부모 메쉬의 배율만 따르게 합니다.
    PickupSphere->SetRelativeScale3D(FVector::OneVector);
    // 로컬 경계 상자를 감싸는 반경을 사용하되 최소 30cm를 유지합니다.
    PickupSphere->SetSphereRadius(FMath::Max(30.f, static_cast<float>(Extent.Size())));

    // 통의 질량을 최소 0.1kg로 제한합니다.
    const float MassKg = FMath::Max(BarrelMassKg, 0.1f);
    // 월드의 중력 크기를 읽고 월드가 없으면 기본값 980cm/s²를 사용합니다.
    const float Gravity = GetWorld() ? FMath::Abs(GetWorld()->GetGravityZ()) : 980.f;
    // 질량과 중력 가속도를 곱하여 중력이 가하는 힘의 크기를 구합니다.
    const float Weight = MassKg * Gravity;
    // 엔진이 분배하는 폰툰 가중치의 합은 폰툰 개수가 아니라 1입니다.
    // 폰툰 네 개가 부력을 네 배로 만든다고 가정하지 않고, 같은 구체들이 절반 잠긴 상태를 기준으로 보정합니다.
    // 폰툰 구체가 절반 잠겼을 때의 부피를 구합니다.
    const float HalfSphereVolume = (2.f * PI / 3.f) * Radius * Radius * Radius;
    // 절반 잠긴 폰툰의 부력이 중력과 균형을 이루도록 기본 부력 계수를 구합니다.
    Buoyancy->BuoyancyData.BuoyancyCoefficient = Weight / HalfSphereVolume
        // 사용자가 지정한 부력 강도를 0.1부터 4 사이로 제한하여 반영합니다.
        * FMath::Clamp(FloatStrength, 0.1f, 4.f);
    // 폰툰 가중치 적용 전 부력 계산의 상한을 중력 크기의 네 배로 설정합니다.
    Buoyancy->BuoyancyData.MaxBuoyantForce = Weight * 4.f;
    // 질량, 중력, 폰툰 반경에 따라 수직 속도의 1차 감쇠 계수를 정합니다.
    Buoyancy->BuoyancyData.BuoyancyDamp = 2.f * MassKg * FMath::Sqrt(Gravity / Radius);
    // 수직 속도의 제곱에 비례하는 2차 감쇠 계수를 지정합니다.
    Buoyancy->BuoyancyData.BuoyancyDamp2 = 1.f;
    // 메쉬가 자동 계산한 질량 대신 설정한 통의 질량을 사용합니다.
    BarrelMesh->SetMassOverrideInKg(NAME_None, MassKg, true);
// 크기와 부력 설정 함수의 구현을 마칩니다.
}

// 이 파일 안에서만 쓰는 부력 방식 연결 함수를 모읍니다.
namespace
// 시작 블록: 이 파일 안에서만 쓰는 부력 방식 연결 함수를 정의합니다.
{
    // 통의 Water 부력을 StarizonOcean 브리지에 연결합니다. FFT 전용 부력으로 바꿀 때는 이 함수와 부력 설정 함수의 bUseAsyncPath 줄만 고치면 됩니다.
    void RegisterBarrelBuoyancyBackend(UBuoyancyComponent* WaterBuoyancy)
    // 시작 블록: 통 부력 방식 연결 함수를 정의합니다.
    {
        // 월드에 브리지가 없으면 아무 일도 하지 않으며, 소멸한 통은 브리지가 스스로 정리하므로 해제 처리가 필요하지 않습니다.
        WaterSurfaceQuery::RegisterWithStarizonBridge(WaterBuoyancy);
    // 종료 블록: 통 부력 방식 연결 함수를 마칩니다.
    }
// 종료 블록: 이 파일 안에서만 쓰는 부력 방식 연결 함수 정의를 마칩니다.
}

// 통이 실제 게임에서 동작하기 직전에 초기 상태를 확정합니다.
void AFloatingBarrel::BeginPlay()
// 게임 시작 처리의 구현을 시작합니다.
{
    // 생성 관리자가 내용물을 초기화한 통인지 확인합니다.
    if (!GeneratedBarrelID.IsNone())
    // 절차 생성 통의 내용물을 복원하는 블록을 시작합니다.
    {
        // 생성 관리자가 결정한 품목을 실제 지급 품목으로 다시 적용합니다.
        ItemID = GeneratedItemID;
        // 생성 관리자가 결정한 수량을 실제 지급 수량으로 다시 적용합니다.
        Quantity = GeneratedQuantity;
        // 생성 관리자가 결정한 교역품 여부를 다시 적용합니다.
        bIsTradeGood = bGeneratedTradeGood;
    // 생성 스크립트에서 변경했을 수 있는 내용물의 복원을 마칩니다.
    }
    // 컴포넌트의 BeginPlay가 물리 루트와 폰툰을 읽으므로 부모 BeginPlay 호출 전에 설정을 완료합니다.
    // 최종 메쉬와 설정으로 크기, 폰툰, 질량을 갱신합니다.
    ApplySizeAndBuoyancySettings();
    // 게임 시작 시에도 비차단 충돌과 물 감지 설정을 유지합니다.
    ConfigureCollision();
    // 물리 동작을 검사할 메쉬 에셋을 가져옵니다.
    const UStaticMesh* Mesh = BarrelMesh->GetStaticMesh();
    // 메쉬가 있으면 충돌 형상 정보를 가져옵니다.
    const UBodySetup* Body = Mesh ? Mesh->GetBodySetup() : nullptr;
    // 통 메쉬가 루트이고 충돌 데이터가 존재하는지 확인합니다.
    const bool bHasFloatBody = GetRootComponent() == BarrelMesh && Body
        // 물리 시뮬레이션에 사용할 단순 충돌 형상이 하나 이상 있는지도 확인합니다.
        && Body->AggGeom.GetElementCount() > 0;
    // 기본 물리 조건을 만족한 통에만 중력을 적용합니다.
    BarrelMesh->SetEnableGravity(bHasFloatBody);
    // 기본 물리 조건을 만족하면 물리 시뮬레이션 시작을 요청합니다.
    BarrelMesh->SetSimulatePhysics(bHasFloatBody);
    // PhysicsCore의 설정을 직접 조회하지 않고 Engine에 실제 시뮬레이션 가능 여부를 확인합니다.
    // 기본 조건뿐 아니라 실제 물리 시뮬레이션 상태도 확인합니다.
    const bool bCanFloat = bHasFloatBody && BarrelMesh->IsSimulatingPhysics();
    // 물리 동작이 가능한 통만 부력 계산 대상으로 허용합니다.
    Buoyancy->SetCanBeActive(bCanFloat);
    // 물리 시뮬레이션을 시작하지 못한 통을 처리합니다.
    if (!bCanFloat)
    // 물리 비활성화 처리를 시작합니다.
    {
        // 잘못 설정된 통이 중력 때문에 떨어지지 않도록 중력을 끕니다.
        BarrelMesh->SetEnableGravity(false);
        // 시작할 수 없는 물리 시뮬레이션 요청을 해제합니다.
        BarrelMesh->SetSimulatePhysics(false);
    // 물리 비활성화 처리를 마칩니다.
    }
    // 부모 액터와 부력 컴포넌트의 게임 시작 처리를 실행합니다.
    Super::BeginPlay();

    // 부력 동작 조건이 충족되지 않았으면 안내 로그를 남깁니다.
    if (!bCanFloat)
    // 부력 시작 실패 처리를 시작합니다.
    {
        // 메쉬 루트, 단순 충돌, 블루프린트 재컴파일을 확인하도록 경고합니다.
        UE_LOG(LogTemp, Warning, TEXT("[Barrel] %s cannot float: BarrelMesh must be the root with a mesh that supports physics simulation. Check its simple collision and recompile the child BP after the full Editor build."), *GetName());
        // 물리 동작이 불가능한 상태에서는 초기 물 감지와 깨우기를 진행하지 않습니다.
        return;
    // 부력 시작 실패 처리를 마칩니다.
    }
    // 월드에 StarizonOcean 브리지가 있으면 이 통의 Water 부력을 등록합니다(소멸한 통은 브리지가 스스로 정리하며, 브리지가 없으면 아무 일도 하지 않습니다).
    RegisterBarrelBuoyancyBackend(Buoyancy);
    // 시작부터 물속에 배치된 통도 물 영역과의 겹침을 확인하게 합니다.
    BarrelMesh->UpdateOverlaps();
    // 통의 물리 몸체를 깨워 부력과 중력 계산을 시작하게 합니다.
    BarrelMesh->WakeAllRigidBodies();
// 게임 시작 처리의 구현을 마칩니다.
}

// 생성 관리자가 통 ID와 품목을 전달하는 초기화 함수입니다.
bool AFloatingBarrel::InitializeGeneratedLoot(FName InBarrelID, FName InItemID,
    // 생성 관리자가 결정한 수량과 교역품 여부도 입력받습니다.
    int32 InQuantity, bool bInIsTradeGood)
// 생성된 내용물 초기화 함수의 구현을 시작합니다.
{
    // 이미 게임이 시작됐거나 파괴 중이거나 회수된 통의 재초기화를 막습니다.
    if (HasActorBegunPlay() || IsActorBeingDestroyed() || bIsCollected
        // 이미 초기화된 통이나 유효한 통 ID가 없는 요청을 거부합니다.
        || !GeneratedBarrelID.IsNone() || InBarrelID.IsNone()
        // 품목이 없거나 수량이 양수가 아닌 요청도 거부합니다.
        || InItemID.IsNone() || InQuantity <= 0)
    // 초기화 불가 조건의 처리를 시작합니다.
    {
        // 내용물을 변경하지 않고 초기화 실패를 반환합니다.
        return false;
    // 초기화 불가 조건의 처리를 마칩니다.
    }

    // 생성 관리자가 부여한 고유 통 ID를 보관합니다.
    GeneratedBarrelID = InBarrelID;
    // 품목을 실제 지급 변수와 게임 시작 시 복원할 변수에 함께 저장합니다.
    GeneratedItemID = ItemID = InItemID;
    // 수량을 실제 지급 변수와 게임 시작 시 복원할 변수에 함께 저장합니다.
    GeneratedQuantity = Quantity = InQuantity;
    // 골드는 교역품에서 제외하고, 그 결과를 지급용과 복원용 변수에 함께 저장합니다.
    bGeneratedTradeGood = bIsTradeGood = InItemID != FName(TEXT("gold")) && bInIsTradeGood;
    // 생성된 내용물의 초기화가 완료되었음을 반환합니다.
    return true;
// 생성된 내용물 초기화 함수의 구현을 마칩니다.
}

// 이 통을 현재 회수할 수 있는 상태인지 확인합니다.
bool AFloatingBarrel::IsAvailable() const
// 회수 가능 상태 확인을 시작합니다.
{
    // 아직 회수되지 않았고 파괴 중도 아니며 숨겨지지 않은 통인지 확인합니다.
    return !bIsCollected && !IsActorBeingDestroyed() && !IsHidden()
        // 유효한 품목과 양수 수량이 있는 경우에만 회수 가능으로 반환합니다.
        && !ItemID.IsNone() && Quantity > 0;
// 회수 가능 상태 확인을 마칩니다.
}

// 기존 상호작용 인터페이스로 전달된 회수 요청을 처리합니다.
void AFloatingBarrel::OnInteract_Implementation(AActor* InstigatorActor)
// 상호작용 구현을 시작합니다.
{
    // 요청한 액터와 거리 등을 다시 확인하는 회수 함수로 연결합니다.
    TryCollect(InstigatorActor);
// 상호작용 구현을 마칩니다.
}

// 조건을 재검사한 뒤 통의 내용물을 한 번만 지급합니다.
bool AFloatingBarrel::TryCollect(AActor* InstigatorActor)
// 회수 처리 함수의 구현을 시작합니다.
{
    // 상호작용 요청 액터를 플레이어 배 타입으로 확인합니다.
    APlayerShipPawn* Ship = Cast<APlayerShipPawn>(InstigatorActor);
    // 통이 회수 불가능하거나 유효한 같은 월드의 배가 아니면 거부합니다.
    if (!IsAvailable() || !IsValid(Ship) || Ship->GetWorld() != GetWorld()
        // 배 쪽에서도 회수 범위와 대상 조건을 만족하는지 다시 검사합니다.
        || !Ship->CanCollectBarrel(this))
    // 회수 조건 불충족 처리를 시작합니다.
    {
        // 조건에 맞지 않으면 아이템을 지급하지 않고 종료합니다.
        return false;
    // 회수 조건 불충족 처리를 마칩니다.
    }

    // 현재 게임 인스턴스를 가져옵니다.
    UGameInstance* GI = GetGameInstance();
    // 게임 인스턴스가 있으면 기존 인벤토리 서브시스템을 가져옵니다.
    UInventorySubsystem* Inventory = GI ? GI->GetSubsystem<UInventorySubsystem>() : nullptr;
    // 인벤토리를 가져오지 못했는지 확인합니다.
    if (!Inventory)
    // 인벤토리 없음 처리를 시작합니다.
    {
        // 회수하지 못한 이유가 인벤토리 부재임을 로그에 남깁니다.
        UE_LOG(LogTemp, Warning, TEXT("[Barrel] Cannot collect %s: no inventory subsystem."), *GetName());
        // 통을 소진시키지 않고 회수 실패를 반환합니다.
        return false;
    // 인벤토리 없음 처리를 마칩니다.
    }

    // 콜백 중 값이 바뀌더라도 사용할 이번 지급 품목을 복사해 둡니다.
    const FName CollectedID = ItemID;
    // 이번에 지급할 수량도 별도로 보관합니다.
    const int32 CollectedQuantity = Quantity;
    // 골드도 같은 인벤토리에 저장하지만 교역품으로 분류하지는 않습니다.
    // 골드 예외를 반영하여 이번 지급의 교역품 여부를 확정합니다.
    const bool bCollectedTradeGood = CollectedID != FName(TEXT("gold")) && bIsTradeGood;
    // 지급 전 해당 품목의 보유 수량을 읽습니다.
    const int32 PreviousQuantity = Inventory->GetItemCount(CollectedID);
    // 기존 수량이 음수이거나 더한 결과가 정수 최대값을 넘는지 검사합니다.
    if (PreviousQuantity < 0 || PreviousQuantity > MAX_int32 - CollectedQuantity)
    // 수량 오류 처리를 시작합니다.
    {
        // 잘못된 수량 또는 정수 범위 초과 때문에 회수를 거부했음을 기록합니다.
        UE_LOG(LogTemp, Warning, TEXT("[Barrel] Cannot collect %s: inventory quantity overflow."), *GetName());
        // 아이템 지급과 통 소진을 수행하지 않고 종료합니다.
        return false;
    // 수량 오류 처리를 마칩니다.
    }

    // AddItem은 변경 알림을 즉시 보내므로, 알림 콜백보다 먼저 이 통을 회수 불가 상태로 잠급니다.
    // 절차 생성 통이면 자신을 만든 관리자에게 이번 실행의 소진 상태 기록을 요청합니다.
    ASeaBarrelSpawner* Spawner = Cast<ASeaBarrelSpawner>(GetOwner());
    // 관리자 기록이 이미 소진됐거나 현재 통과 일치하지 않으면 중복 지급을 거절합니다.
    if (Spawner && !Spawner->NotifyBarrelCollected(this))
    // 관리자에게서 회수 허가를 받지 못한 경우를 처리합니다.
    {
        // 거절된 통을 확인할 수 있도록 식별자를 진단 로그에 남깁니다.
        UE_LOG(LogTemp, Warning, TEXT("[Barrel] Cannot collect %s: generated record is not available."), *GetName());
        // 인벤토리를 변경하지 않고 회수 실패를 반환합니다.
        return false;
    // 중복 또는 불일치 기록의 거절 처리를 마칩니다.
    }

    // 재진입한 회수 요청이 같은 통을 다시 지급하지 못하게 표시합니다.
    bIsCollected = true;
    // 회수된 통의 부력 계산을 비활성화합니다.
    Buoyancy->SetCanBeActive(false);
    // 회수된 통의 물리 이동을 중지합니다.
    BarrelMesh->SetSimulatePhysics(false);
    // 통이 회수 대상 검색이나 물 겹침 검사에 다시 잡히지 않게 합니다.
    SetActorEnableCollision(false);
    // 지급 알림 처리 중에도 회수된 통이 화면에 남지 않게 숨깁니다.
    SetActorHiddenInGame(true);
    // 통의 액터 갱신 호출이 활성화돼 있더라도 중지합니다.
    SetActorTickEnabled(false);
    // 기존 인벤토리 기능으로 확정한 품목과 수량을 지급합니다.
    Inventory->AddItem(CollectedID, CollectedQuantity, bCollectedTradeGood);

    // 회수 대상, 요청한 배, 품목과 수량 변화를 출력할 로그 형식을 지정합니다.
    UE_LOG(LogTemp, Log, TEXT("[Barrel] Collected barrel=%s ship=%s item=%s quantity=%d before=%d after=%d"),
        // 통 이름, 배 이름, 품목 ID와 지급 수량을 로그에 전달합니다.
        *GetName(), *GetNameSafe(Ship), *CollectedID.ToString(), CollectedQuantity,
        // 지급 전 수량과 지급 후 현재 수량을 로그에 전달합니다.
        PreviousQuantity, Inventory->GetItemCount(CollectedID));
    // 지급 알림 처리 중 이미 파괴가 시작되지는 않았는지 확인합니다.
    if (!IsActorBeingDestroyed())
    // 아직 남아 있는 통의 마무리 처리를 시작합니다.
    {
        // 블루프린트에서 회수 효과를 실행할 수 있도록 회수 완료 이벤트를 호출합니다.
        OnCollected(Ship, CollectedID, CollectedQuantity);
        // 내용물을 지급한 통 액터를 제거합니다.
        Destroy();
    // 통의 마무리 처리를 마칩니다.
    }
    // 이번 회수와 아이템 지급이 완료되었음을 반환합니다.
    return true;
// 회수 처리 함수의 구현을 마칩니다.
}

// 회수 안내 UI에 표시할 텍스트를 만듭니다.
FText AFloatingBarrel::GetInteractionText() const
// 안내 텍스트 생성 함수의 구현을 시작합니다.
{
    // 표시 이름을 찾지 못했을 때 사용할 기본 문자열을 품목 ID로 정합니다.
    FString DisplayName = ItemID.ToString();
    // 프로젝트의 게임 인스턴스를 사용할 수 있는지 확인합니다.
    if (const UStarizonGameInstance* GI = Cast<UStarizonGameInstance>(GetGameInstance()))
        // 게임 인스턴스에 등록된 품목 표시 이름을 가져옵니다.
        DisplayName = GI->GetItemDisplayName(ItemID);
    // 현지화 가능한 회수 안내 문구에 품목 이름과 수량을 넣습니다.
    return FText::Format(NSLOCTEXT("FloatingBarrel", "CollectPrompt", "통 회수: {0} × {1}"),
        // 품목 표시 이름과 숫자 형식의 수량을 전달하여 완성된 텍스트를 반환합니다.
        FText::FromString(DisplayName), FText::AsNumber(Quantity));
// 안내 텍스트 생성 함수의 구현을 마칩니다.
}

