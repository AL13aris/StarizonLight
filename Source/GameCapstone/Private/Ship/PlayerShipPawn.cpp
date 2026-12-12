// 프로젝트 설정의 설명 페이지에 저작권 정보를 작성합니다.


// Ship/PlayerShipPawn.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Ship/PlayerShipPawn.h"
// GameFramework/SpringArmComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "GameFramework/SpringArmComponent.h"
// Camera/CameraComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Camera/CameraComponent.h"
// Camera/CameraTypes.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Camera/CameraTypes.h"
// Components/ArrowComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Components/ArrowComponent.h"
// EnhancedInputComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "EnhancedInputComponent.h"
// EnhancedInputSubsystems.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "EnhancedInputSubsystems.h"
// InputActionValue.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "InputActionValue.h"
// GameFramework/PlayerController.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "GameFramework/PlayerController.h"
// Player/PlayerCharacter.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Player/PlayerCharacter.h"
// Engine/World.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Engine/World.h"
// Components/SceneComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Components/SceneComponent.h"
// Kismet/GameplayStatics.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Kismet/GameplayStatics.h"
// Ship/CannonballProjectile.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Ship/CannonballProjectile.h"
// ProceduralMeshComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "ProceduralMeshComponent.h"
// GameFramework/ProjectileMovementComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "GameFramework/ProjectileMovementComponent.h"
// Components/SphereComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Components/SphereComponent.h"
// Components/CapsuleComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Components/CapsuleComponent.h"
// GameFramework/CharacterMovementComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "GameFramework/CharacterMovementComponent.h"
// Materials/MaterialInterface.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Materials/MaterialInterface.h"
// UObject/ConstructorHelpers.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "UObject/ConstructorHelpers.h"
// EngineUtils.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "EngineUtils.h"
// WaterBodyActor.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "WaterBodyActor.h"
// WaterBodyComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "WaterBodyComponent.h"
// 파도를 포함한 수면 조회 보조 함수를 사용할 수 있게 포함합니다.
#include "Ship/WaterSurfaceQuery.h"
// Components/BoxComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Components/BoxComponent.h"
// Components/StaticMeshComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Components/StaticMeshComponent.h"
// SystemManager/StarizonGameInstance.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "SystemManager/StarizonGameInstance.h"
// 플레이어 전투 레벨의 명중률 보너스를 계산할 전투 컴포넌트를 포함합니다.
#include "Ship/CombatComponent.h"
// Items/FloatingBarrel.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Items/FloatingBarrel.h"
// Engine/OverlapResult.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Engine/OverlapResult.h"
// 적 전투 공용 로그 카테고리(LogEnemyCombat) 선언을 포함합니다.
#include "Ship/NavalCombatSubsystem.h"
// 카메라 기준 높이에 선체 메쉬 bounds를 읽기 위해 포함합니다.
#include "Engine/StaticMesh.h"
// 항해 환경음 재생 컴포넌트를 사용하기 위해 포함합니다.
#include "Components/AudioComponent.h"
// 환경음 사운드 기본 형식을 사용하기 위해 포함합니다.
#include "Sound/SoundBase.h"
// 사운드 웨이브의 Looping 설정을 확인하기 위해 포함합니다.
#include "Sound/SoundWave.h"
// 선체 내구도 위젯을 생성하고 화면에 추가하기 위해 포함합니다.
#include "Blueprint/UserWidget.h"
// 블루프린트 호출 문맥에서 월드를 얻기 위해 엔진 전역 객체를 포함합니다.
#include "Engine/Engine.h"

// 이 파일 내부에서만 쓰는 보조 함수의 범위를 시작합니다.
namespace
{
    // 임포트 전이라 에셋이 없어도 오류 없이 nullptr를 돌려받도록 조용히 불러옵니다.
    USoundBase* LoadDefaultShipSound(const TCHAR* ObjectPath)
    {
        // 실패 시 로그를 남기지 않는 옵션으로 사운드 에셋을 찾습니다.
        return LoadObject<USoundBase>(nullptr, ObjectPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
    }

    // 루프용 사운드 웨이브에 Looping이 꺼져 있으면 경고를 남깁니다.
    void WarnIfSoundNotLooping(const USoundBase* Sound)
    {
        // MetaSound 등 사운드 웨이브가 아닌 형식은 자체 루프 설정을 따르므로 검사하지 않습니다.
        const USoundWave* Wave = Cast<USoundWave>(Sound);
        // 루프가 꺼진 웨이브만 경고합니다.
        if (Wave && !Wave->bLooping)
        {
            // 에셋 이름과 함께 Looping 체크 안내를 기록합니다.
            UE_LOG(LogEnemyCombat, Warning, TEXT("[PlayerShip] Ambient sound %s is not set to Looping; it will stop after one play."), *Wave->GetName());
        }
    }
}

// 카메라·조준·승하선·통 회수를 담당하는 플레이어 함선 폰의 생성자를 정의합니다.
APlayerShipPawn::APlayerShipPawn()
// 시작 블록: 카메라·조준·승하선·통 회수를 담당하는 플레이어 함선 폰의 생성자를 정의합니다.
{
    // 통 검색과 회수 가능 거리를 정하는 배 주변 박스를 기본 하위 컴포넌트로 생성합니다.
    BarrelPickupArea = CreateDefaultSubobject<UBoxComponent>(TEXT("BarrelPickupArea"));
    // 통 검색과 회수 가능 거리를 정하는 배 주변 박스를 루트 선체에 부착해 부모 움직임을 따르게 합니다.
    BarrelPickupArea->SetupAttachment(RootComponent);
    // 통 검색과 회수 가능 거리를 정하는 배 주변 박스의 기본 반크기를 (700.f, 500.f, 400.f)cm로 지정합니다.
    BarrelPickupArea->SetBoxExtent(FVector(700.f, 500.f, 400.f));
    // 통 검색과 회수 가능 거리를 정하는 배 주변 박스의 충돌을 꺼 물리 또는 검색 대상으로 사용하지 않습니다.
    BarrelPickupArea->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    // 통 검색과 회수 가능 거리를 정하는 배 주변 박스의 자동 겹침 이벤트 생성을 끕니다.
    BarrelPickupArea->SetGenerateOverlapEvents(false);
    // 통 검색과 회수 가능 거리를 정하는 배 주변 박스가 내비게이션 경로 생성에 영향을 주지 않게 합니다.
    BarrelPickupArea->SetCanEverAffectNavigation(false);
    // 통 검색과 회수 가능 거리를 정하는 배 주변 박스를 게임 중에는 범위 가이드로 표시하지 않습니다.
    BarrelPickupArea->SetHiddenInGame(true);
    // 통 검색과 회수 가능 거리를 정하는 배 주변 박스가 편집기 배치 시 장애물로 취급되지 않게 합니다.
    BarrelPickupArea->bShouldCollideWhenPlacing = false;
    // 통 검색과 회수 가능 거리를 정하는 배 주변 박스의 형상이 선체 물리 바디에 자동 용접되지 않게 합니다.
    BarrelPickupArea->BodyInstance.bAutoWeld = false;
    // 통 검색과 회수 가능 거리를 정하는 배 주변 박스를 편집기에서 구별하기 쉬운 가이드 색으로 표시합니다.
    BarrelPickupArea->ShapeColor = FColor(255, 190, 60);
    // 통 검색과 회수 가능 거리를 정하는 배 주변 박스의 편집기 범위 가이드 선 두께를 2로 지정합니다.
    BarrelPickupArea->SetLineThickness(2.f);

    // 해상 탑승과 지정 하선에 사용할 갑판 발 위치 마커를 기본 하위 컴포넌트로 생성합니다.
    DisembarkPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("DisembarkPoint"));
    // 해상 탑승과 지정 하선에 사용할 갑판 발 위치 마커를 루트 선체에 부착해 부모 움직임을 따르게 합니다.
    DisembarkPoint->SetupAttachment(RootComponent);
    // 수영 중 배 옆에서 탑승할 수 있는 범위 박스를 기본 하위 컴포넌트로 생성합니다.
    WaterBoardingArea = CreateDefaultSubobject<UBoxComponent>(TEXT("WaterBoardingArea"));
    // 수영 중 배 옆에서 탑승할 수 있는 범위 박스를 루트 선체에 부착해 부모 움직임을 따르게 합니다.
    WaterBoardingArea->SetupAttachment(RootComponent);
    // 수영 중 배 옆에서 탑승할 수 있는 범위 박스의 기본 반크기를 (700.f, 400.f, 300.f)cm로 지정합니다.
    WaterBoardingArea->SetBoxExtent(FVector(700.f, 400.f, 300.f));
    // 수영 중 배 옆에서 탑승할 수 있는 범위 박스에는 물리 반응 없이 공간 질의만 허용합니다.
    WaterBoardingArea->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    // 수영 중 배 옆에서 탑승할 수 있는 범위 박스의 객체 유형을 WorldDynamic으로 지정합니다.
    WaterBoardingArea->SetCollisionObjectType(ECC_WorldDynamic);
    // 수영 중 배 옆에서 탑승할 수 있는 범위 박스가 기본적으로 모든 충돌 채널을 무시하게 합니다.
    WaterBoardingArea->SetCollisionResponseToAllChannels(ECR_Ignore);
    // 수영 중 배 옆에서 탑승할 수 있는 범위 박스가 Pawn 채널과는 막지 않고 겹치도록 설정합니다.
    WaterBoardingArea->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    // 입력 시 형상 겹침을 직접 검사하므로 겹침 이벤트를 끕니다.
    WaterBoardingArea->SetGenerateOverlapEvents(false);
    // 수영 중 배 옆에서 탑승할 수 있는 범위 박스가 내비게이션 경로 생성에 영향을 주지 않게 합니다.
    WaterBoardingArea->SetCanEverAffectNavigation(false);
    // 수영 중 배 옆에서 탑승할 수 있는 범위 박스가 편집기 배치 시 장애물로 취급되지 않게 합니다.
    WaterBoardingArea->bShouldCollideWhenPlacing = false;
    // 수영 중 배 옆에서 탑승할 수 있는 범위 박스의 형상이 선체 물리 바디에 자동 용접되지 않게 합니다.
    WaterBoardingArea->BodyInstance.bAutoWeld = false;
    // 수영 중 배 옆에서 탑승할 수 있는 범위 박스를 게임 중에는 범위 가이드로 표시하지 않습니다.
    WaterBoardingArea->SetHiddenInGame(true);
    // 수영 중 배 옆에서 탑승할 수 있는 범위 박스를 편집기에서 구별하기 쉬운 가이드 색으로 표시합니다.
    WaterBoardingArea->ShapeColor = FColor(0, 180, 255);
    // 수영 중 배 옆에서 탑승할 수 있는 범위 박스의 편집기 범위 가이드 선 두께를 2로 지정합니다.
    WaterBoardingArea->SetLineThickness(2.f);
    // 예측된 탄도 면과 테두리를 그리는 절차 메시를 기본 하위 컴포넌트로 생성합니다.
    AimTrajectoryMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("AimTrajectoryMesh"));
    // 예측된 탄도 면과 테두리를 그리는 절차 메시를 루트 선체에 부착해 부모 움직임을 따르게 합니다.
    AimTrajectoryMesh->SetupAttachment(RootComponent);
    // 조준 메시가 선체의 위치·회전·크기를 모두 상속하게 합니다.
    AimTrajectoryMesh->SetAbsolute(false, false, false);
    // 예측된 탄도 면과 테두리를 그리는 절차 메시의 충돌을 꺼 물리 또는 검색 대상으로 사용하지 않습니다.
    AimTrajectoryMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    // 예측된 탄도 면과 테두리를 그리는 절차 메시의 자동 겹침 이벤트 생성을 끕니다.
    AimTrajectoryMesh->SetGenerateOverlapEvents(false);
    // 예측된 탄도 면과 테두리를 그리는 절차 메시가 그림자를 만들지 않게 합니다.
    AimTrajectoryMesh->SetCastShadow(false);
    // 예측된 탄도 면과 테두리를 그리는 절차 메시를 숨깁니다.
    AimTrajectoryMesh->SetVisibility(false);
    // 생성자에서 사용할 기본 조준 궤적 머티리얼 에셋을 찾습니다.
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> AimMaterial(
        // 기존 조준 궤적 머티리얼의 에셋 경로를 조회에 사용합니다.
        TEXT("/Game/_Main/02_Blueprints/Ship/Player/Material/M_CannonAimTrajectory.M_CannonAimTrajectory"));
    // 탄도 면에 사용할 표시 머티리얼을 계산해 보관합니다.
    AimTrajectoryMaterial = AimMaterial.Object;
    // 일반 시점의 거리와 회전을 담당하는 스프링암을 기본 하위 컴포넌트로 생성합니다.
    CameraArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
    // AShipBase 생성자에서 RootComponent가 이미 ShipMesh로 설정돼 있어야 함
    CameraArm->SetupAttachment(RootComponent);
    // 일반 시점의 초기 스프링암 길이를 최대 줌 거리로 설정합니다.
    CameraArm->TargetArmLength = MaxZoomDistance;
    // 일반 시점 스프링암이 플레이어 컨트롤러의 시점 회전을 사용하게 합니다.
    CameraArm->bUsePawnControlRotation = true;
    // 선체의 좌우 기울기가 추적 카메라의 롤로 전달되지 않게 합니다.
    CameraArm->bInheritRoll = false;

    // 플레이어가 보는 함선 카메라를 기본 하위 컴포넌트로 생성합니다.
    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    // 플레이어가 보는 함선 카메라를 CameraArm, USpringArmComponent::SocketName에 부착해 부모 움직임을 따르게 합니다.
    FollowCamera->SetupAttachment(CameraArm, USpringArmComponent::SocketName);
    // 카메라 자체에서는 컨트롤 회전을 다시 적용하지 않고 부모 암 또는 조준 변환을 따릅니다.
    FollowCamera->bUsePawnControlRotation = false;

    // 조준 카메라 마커 (우현 기준). 뷰포트에서 옮겨서 위치/방향 조정.
    AimCameraArrow = CreateDefaultSubobject<UArrowComponent>(TEXT("AimCameraArrow"));
    // 우현 기준 조준 카메라의 위치와 방향 마커를 루트 선체에 부착해 부모 움직임을 따르게 합니다.
    AimCameraArrow->SetupAttachment(RootComponent);
    // 우현 기준 조준 카메라 마커의 기본 위치와 각도를 지정합니다.
    AimCameraArrow->SetRelativeLocationAndRotation(FVector(300.f, 700.f, 150.f), FRotator(-12.f, 90.f, 0.f));
// 게임 중엔 안 그려짐(bHiddenInGame 기본 true). 런타임에 트랜스폼만 읽으므로 컴포넌트 자체는 유지.
#if WITH_EDITORONLY_DATA
    // 편집기의 조준 카메라 화살표를 밝은 파란색으로 표시합니다.
    AimCameraArrow->ArrowColor = FColor(80, 180, 255);
    // 편집기에서 조준 위치 화살표를 찾기 쉽도록 표시 크기를 키웁니다.
    AimCameraArrow->ArrowSize = 2.f;
// 편집기 전용 조준 화살표 설정의 조건부 컴파일 범위를 끝냅니다.
#endif

    // 파도·바람 루프 컴포넌트를 생성합니다.
    OceanWavesAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("OceanWavesAudio"));
    // 파도·바람 루프 컴포넌트를 선체 루트에 부착합니다.
    OceanWavesAudio->SetupAttachment(RootComponent);
    // 조종을 시작할 때만 재생하도록 자동 재생을 끕니다.
    OceanWavesAudio->bAutoActivate = false;
    // 조종자가 듣는 배경 환경음이므로 거리 감쇠 없이 2D로 재생합니다.
    OceanWavesAudio->bAllowSpatialization = false;

    // 선체 삐걱임 루프 컴포넌트를 생성합니다.
    HullCreakAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("HullCreakAudio"));
    // 선체 삐걱임 루프 컴포넌트를 선체 루트에 부착합니다.
    HullCreakAudio->SetupAttachment(RootComponent);
    // 조종을 시작할 때만 재생하도록 자동 재생을 끕니다.
    HullCreakAudio->bAutoActivate = false;
    // 조종자가 듣는 배경 환경음이므로 거리 감쇠 없이 2D로 재생합니다.
    HullCreakAudio->bAllowSpatialization = false;
    // 기본 사운드는 생성자에서 불러오지 않습니다. 시작 시점 로드가 실패하면 null이 굳어 BP에도 저장되지 않으므로, 재생 직전에 대체 로드합니다.
// 종료 블록: 카메라·조준·승하선·통 회수를 담당하는 플레이어 함선 폰의 생성자를 정의합니다.
}

// 프레임마다 함선 상태를 갱신하는 처리 함수를 정의합니다.
void APlayerShipPawn::Tick(float DeltaTime)
// 시작 블록: 프레임마다 함선 상태를 갱신하는 처리 함수를 정의합니다.
{
    // 부모 클래스의 프레임마다 함선 상태를 갱신하는 처리를 먼저 수행합니다.
    Super::Tick(DeltaTime);

    // 부모 틱의 콜백 중 파괴되었어도 조준과 통 탐색을 이어가지 않습니다.
    if (IsShipDestroyed())
    // 파괴된 함선의 플레이어 갱신을 중단합니다.
    {
        // 파괴 시 표시는 네이티브 정리 지점에서 이미 제거했습니다.
        return;
    // 갱신 차단을 마칩니다.
    }

    // 조종 여부와 속도에 맞춰 파도·선체 환경음을 갱신합니다.
    UpdateShipAmbientAudio(DeltaTime);

    // 조종 중 시점 상하 제한과 선미 뒤 자동 복귀를 적용합니다.
    UpdateSailingCameraControl(DeltaTime);

    // 플레이어가 조종 중일 때만 Force Max·최고 속도 조정용 속도 로그를 1초 간격으로 남깁니다.
    if (bLogSpeedDebug && GetController() && GetWorld() && GetWorld()->GetTimeSeconds() - LastSpeedLogTime >= 1.0)
    // 속도 기록을 시작합니다.
    {
        // 출력 시각을 기록합니다.
        LastSpeedLogTime = GetWorld()->GetTimeSeconds();
        // 공통 계산과 같은 바람 보정을 구합니다.
        const float WindMultiplier = ApplyWindModifier();
        // 돛·바람·속도·추진력을 기록합니다(속도 상한 보정 전 추진력).
        UE_LOG(LogEnemyCombat, Log, TEXT("[PlayerShip] Move fwdSpeed=%.0f speed=%.0f maxSpeed=%.0f sail=%.2f wind=%.3f thrust=%.0f forceMax=%.0f"), GetForwardSpeed(), GetVelocity().Size2D(), MaxSpeed, CurrentSailPower, WindMultiplier, CurrentSailPower * ForceMax * WindMultiplier, ForceMax);
    // 속도 기록을 마칩니다.
    }

    // 월드가 유효하고 다음 통 안내 검색 시간이 되었는지 확인합니다.
    if (GetWorld() && GetWorld()->GetTimeSeconds() >= NextBarrelTargetRefreshTime)
    // 시작 블록: 월드가 유효하고 다음 통 안내 검색 시간이 되었는지 확인합니다.
    {
        // 현재 게임 시간을 기준으로 다음 통 안내 검색 시점을 계산합니다.
        NextBarrelTargetRefreshTime = GetWorld()->GetTimeSeconds()
            // 설정된 검색 간격을 더하되 최소 0.05초를 보장합니다.
            + FMath::Max(BarrelTargetRefreshInterval, 0.05f);
        // 가장 가까운 통으로 현재 안내 대상을 갱신하는 처리를 호출합니다.
        RefreshBarrelTarget();
    // 종료 블록: 월드가 유효하고 다음 통 안내 검색 시간이 되었는지 확인합니다.
    }

    // 카메라 갱신에 필요한 스프링암이 없는지 검사합니다.
    if (!CameraArm)
    // 시작 블록: 카메라 갱신에 필요한 스프링암이 없는지 검사합니다.
    {
        // 프레임마다 함선 상태를 갱신하는 처리를 이 지점에서 종료합니다.
        return;
    // 종료 블록: 카메라 갱신에 필요한 스프링암이 없는지 검사합니다.
    }

    // 조준 상태에 따라 0↔1 보간
    AimBlend = FMath::FInterpTo(AimBlend, bIsAiming ? 1.f : 0.f, DeltaTime, AimCameraBlendSpeed);

    // 조준 중이면 궤적 표시 또는 조준 각도 입력 경로를 선택합니다.
    if (bIsAiming)
    // 시작 블록: 조준 중이면 궤적 표시 또는 조준 각도 입력 경로를 선택합니다.
    {
        // 현재 함포 설정으로 수면·충돌까지의 조준 면을 예측하고 표시하는 처리 함수를 선언합니다.
        UpdateAimTrajectoryUI();
    // 종료 블록: 조준 중이면 궤적 표시 또는 조준 각도 입력 경로를 선택합니다.
    }
    // 프레임마다 함선 상태를 갱신하는 처리에서 앞 조건이 성립하지 않는 경우를 처리합니다.
    else
    // 시작 블록: 프레임마다 함선 상태를 갱신하는 처리에서 앞 조건이 성립하지 않는 경우를 처리합니다.
    {
        // 조준 궤적을 숨기고 예측 상태를 비우는 처리를 호출합니다.
        HideAimTrajectory();
    // 종료 블록: 프레임마다 함선 상태를 갱신하는 처리에서 앞 조건이 성립하지 않는 경우를 처리합니다.
    }

    // 스프링암 줌 거리는 항상 보간 (조준 중엔 카메라가 암에서 떨어져 나가므로 결과엔 영향 없음)
    CameraArm->TargetArmLength = FMath::FInterpTo(CameraArm->TargetArmLength, TargetZoomDistance, DeltaTime, ZoomInterpSpeed);
    // 어깨너머 구도: 카메라를 암 기준 오른쪽으로 빼고 조준 전환 비율만큼 줄여 조준 시점에서는 0이 되게 합니다.
    const float SideOffset = bShoulderFraming ? SailingSideOffsetRatio * CameraArm->TargetArmLength * (1.f - FMath::Clamp(AimBlend, 0.f, 1.f)) : 0.f;
    // 암 끝(소켓) 위치를 오른쪽으로 옮겨 배가 화면 왼쪽에 오게 합니다(시선 방향은 그대로 진행 방향).
    CameraArm->SocketOffset = FVector(0.f, SideOffset, 0.f);

    // 조준 시점 전환 비율이 남아 있고 조준 위치 마커가 있는지 확인합니다.
    if (AimBlend > KINDA_SMALL_NUMBER && AimCameraArrow)
    // 시작 블록: 조준 시점 전환 비율이 남아 있고 조준 위치 마커가 있는지 확인합니다.
    {
        // 조준 중(또는 복귀 중) — FollowCamera를 스프링암 소켓 ↔ 조준 화살표 위치 사이로 이동.
        // 화살표의 배 로컬 트랜스폼을 발사 쪽에 맞게 미러
        FTransform LocalXform = AimCameraArrow->GetRelativeTransform();
        // 좌현 조준이면 우현 기준 카메라 마커를 반사합니다.
        if (!bAimingRightSide)
        // 시작 블록: 좌현 조준이면 우현 기준 카메라 마커를 반사합니다.
        {
            // 좌현 조준용으로 반사할 로컬 위치를 계산해 보관합니다.
            FVector L = LocalXform.GetLocation();  L.Y = -L.Y;
            // 좌현 조준용으로 반사할 로컬 회전을 계산해 보관합니다.
            FRotator R = LocalXform.Rotator();     R.Yaw = -R.Yaw; R.Roll = -R.Roll;
            // 좌현용으로 반사한 위치를 조준 카메라 로컬 변환에 반영합니다.
            LocalXform.SetLocation(L);
            // 좌현용으로 반사한 회전을 조준 카메라 로컬 변환에 반영합니다.
            LocalXform.SetRotation(R.Quaternion());
        // 종료 블록: 좌현 조준이면 우현 기준 카메라 마커를 반사합니다.
        }

        // 배 트랜스폼 기준 월드 변환 + 마우스 조준 오프셋
        const FTransform WorldXform = LocalXform * GetActorTransform();
        // 마우스 조준 보정을 더할 카메라 회전을 계산해 보관합니다.
        FRotator AimRot = WorldXform.Rotator();
        // 좌우 조준 각도 보정값을 계산해 보관합니다.
        AimRot.Yaw   += AimYawOffset;
        // 상하 조준 각도 보정값을 계산해 보관합니다.
        AimRot.Pitch += AimPitchOffset;

        // 일반 시점의 스프링암 소켓 월드 변환을 계산해 보관합니다.
        const FTransform SocketXform = CameraArm->GetSocketTransform(USpringArmComponent::SocketName);
        // 일반 시점과 조준 시점 사이에서 보간한 카메라 위치를 계산해 보관합니다.
        const FVector BlendLoc = FMath::Lerp(SocketXform.GetLocation(), WorldXform.GetLocation(), AimBlend);
        // 일반 시점과 조준 시점 사이에서 보간한 카메라 회전을 계산해 보관합니다.
        const FQuat   BlendRot = FQuat::Slerp(SocketXform.GetRotation(), AimRot.Quaternion(), AimBlend);
        // 일반 시점과 조준 시점 사이에서 보간한 카메라 위치·회전을 적용합니다.
        FollowCamera->SetWorldLocationAndRotation(BlendLoc, BlendRot);
    // 종료 블록: 조준 시점 전환 비율이 남아 있고 조준 위치 마커가 있는지 확인합니다.
    }
    // 프레임마다 함선 상태를 갱신하는 처리에서 앞 조건이 성립하지 않는 경우를 처리합니다.
    else
    // 시작 블록: 프레임마다 함선 상태를 갱신하는 처리에서 앞 조건이 성립하지 않는 경우를 처리합니다.
    {
        // 평상시 — FollowCamera는 스프링암 소켓에 딱 붙음
        FollowCamera->SetRelativeLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);
    // 종료 블록: 프레임마다 함선 상태를 갱신하는 처리에서 앞 조건이 성립하지 않는 경우를 처리합니다.
    }
// 종료 블록: 프레임마다 함선 상태를 갱신하는 처리 함수를 정의합니다.
}

// 최종 카메라 롤을 제거해 수평 시야를 유지하는 처리 함수를 정의합니다.
void APlayerShipPawn::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
// 시작 블록: 최종 카메라 롤을 제거해 수평 시야를 유지하는 처리 함수를 정의합니다.
{
    // 부모 클래스의 최종 카메라 롤을 제거해 수평 시야를 유지하는 처리를 먼저 수행합니다.
    Super::CalcCamera(DeltaTime, OutResult);
    // 조준 카메라 보간 결과까지 포함해 최종 시야를 수평으로 맞춥니다.
    // 조준과 마우스 시점을 유지하도록 피치·요 방향, 위치, 시야각은 보존합니다.
    OutResult.Rotation.Roll = 0.f;
    // 최종 카메라 위치 아래의 수면 높이를 구하고, 물을 찾지 못하면 선체 원점 높이를 기준으로 씁니다.
    float SurfaceZ = static_cast<float>(GetActorLocation().Z);
    // 수면 질의를 시도합니다(실패하면 선체 기준 유지).
    GetCameraWaterSurfaceZ(OutResult.Location, SurfaceZ);
    // 카메라가 내려갈 수 있는 최저 높이를 구합니다.
    const float MinZ = SurfaceZ + MinCameraHeightAboveWater;
    // 일반·조준 시점 모두 수면 아래로 내려가지 않게 높이를 올립니다.
    if (OutResult.Location.Z < MinZ)
    // 수면 아래 방지를 시작합니다.
    {
        // 최저 높이로 올립니다.
        OutResult.Location.Z = MinZ;
    // 수면 아래 방지를 마칩니다.
    }
// 종료 블록: 최종 카메라 롤을 제거해 수평 시야를 유지하는 처리 함수를 정의합니다.
}

// 지정 위치의 수면 높이를 구합니다.
bool APlayerShipPawn::GetCameraWaterSurfaceZ(const FVector& Location, float& OutSurfaceZ)
// 처음 찾은 물 컴포넌트를 재사용합니다.
{
    // 캐시한 물 컴포넌트가 없으면 월드에서 찾습니다.
    if (!CameraWater.IsValid() && GetWorld())
    // 물 탐색을 시작합니다.
    {
        // 월드의 물 액터를 순회합니다.
        for (TActorIterator<AWaterBody> It(GetWorld()); It; ++It)
        // 물 액터 검사를 시작합니다.
        {
            // 수면 질의 결과를 받을 변수를 준비합니다.
            FVector Surface, Normal, Velocity; float Depth = 0.f;
            // 물 컴포넌트를 읽습니다.
            UWaterBodyComponent* Water = It->GetWaterBodyComponent();
            // 이 위치에서 수면을 질의할 수 있으면 기억합니다.
            // 파도를 포함한 수면 조회 보조 함수로 바꿉니다(기존 GetWaterSurfaceInfoAtLocation은 파도 없는 평균 수면만 돌려줍니다).
            if (Water && WaterSurfaceQuery::GetSurfaceInfoWithWaves(Water, Location, Surface, Normal, Velocity, Depth))
            // 물 컴포넌트를 기억합니다.
            { CameraWater = Water; break; }
        // 물 액터 검사를 마칩니다.
        }
    // 물 탐색을 마칩니다.
    }
    // 물 컴포넌트가 없으면 실패합니다.
    UWaterBodyComponent* Water = CameraWater.Get();
    // 유효성을 확인합니다.
    if (!Water)
    // 물 없음을 처리합니다.
    {
        // 실패를 반환합니다.
        return false;
    // 물 없음 처리를 마칩니다.
    }
    // 수면 질의 결과를 받을 변수를 준비합니다.
    FVector Surface, Normal, Velocity; float Depth = 0.f;
    // 수면 높이를 질의합니다.
    // 파도를 포함한 수면 조회 보조 함수로 바꿉니다(기존 GetWaterSurfaceInfoAtLocation은 파도 없는 평균 수면만 돌려줍니다).
    if (!WaterSurfaceQuery::GetSurfaceInfoWithWaves(Water, Location, Surface, Normal, Velocity, Depth))
    // 질의 실패를 처리합니다.
    {
        // 실패를 반환합니다.
        return false;
    // 질의 실패 처리를 마칩니다.
    }
    // 수면 높이를 반환합니다.
    OutSurfaceZ = static_cast<float>(Surface.Z);
    // 성공을 반환합니다.
    return true;
// 수면 높이 질의를 마칩니다.
}

// 조종 중 시점 상하 제한과 자동 복귀를 적용합니다.
void APlayerShipPawn::UpdateSailingCameraControl(float DeltaTime)
// 이 배를 조종하는 플레이어 컨트롤러에만 적용하므로 하선 후 캐릭터 시점은 영향받지 않습니다.
{
    // 조종 중인 플레이어 컨트롤러를 찾습니다.
    APlayerController* PC = Cast<APlayerController>(GetController());
    // 조종 중이 아니거나 조준 중이면 처리하지 않습니다(조준은 별도 보정값 사용).
    if (!PC || !GetWorld() || bIsAiming)
    // 처리 생략을 시작합니다.
    {
        // 처리를 마칩니다.
        return;
    // 처리 생략을 마칩니다.
    }
    // 현재 컨트롤 회전을 읽습니다.
    FRotator Control = PC->GetControlRotation();
    // 상하 각도를 -180~180으로 정규화합니다.
    Control.Pitch = FRotator::NormalizeAxis(Control.Pitch);
    // 좌우 각도를 -180~180으로 정규화합니다.
    Control.Yaw = FRotator::NormalizeAxis(Control.Yaw);
    // 원래 값을 보관해 변경 여부를 판단합니다.
    const FRotator Original = Control;
    // 입력이 일정 시간 없고 배가 앞으로 움직이면 선미 뒤 시점으로 천천히 되돌립니다.
    if (bAutoRecenterCamera && GetWorld()->GetTimeSeconds() - LastLookInputTime >= AutoRecenterDelay && GetForwardSpeed() >= AutoRecenterMinSpeed)
    // 자동 복귀를 시작합니다.
    {
        // 목표 시점은 뱃머리 방향, 탑승 기본 내려다보기 각도입니다.
        const FRotator Desired(BoardingCameraPitch, FRotator::NormalizeAxis(GetActorRotation().Yaw), 0.f);
        // 현재 시점에서 목표로 천천히 보간합니다.
        Control = FMath::RInterpTo(Control, Desired, DeltaTime, AutoRecenterSpeed);
    // 자동 복귀를 마칩니다.
    }
    // 배를 조종하는 동안만 상하 각도를 제한해 카메라가 수면 쪽으로 내려가지 않게 합니다.
    Control.Pitch = FMath::Clamp(Control.Pitch, FMath::Min(ShipCameraPitchMin, ShipCameraPitchMax), FMath::Max(ShipCameraPitchMin, ShipCameraPitchMax));
    // 롤은 항상 0으로 둡니다.
    Control.Roll = 0.f;
    // 바뀐 경우에만 적용합니다.
    if (!Control.Equals(Original, 0.01f))
    // 적용을 시작합니다.
    {
        // 컨트롤 회전을 갱신합니다.
        PC->SetControlRotation(Control);
    // 적용을 마칩니다.
    }
// 시점 제어를 마칩니다.
}

// 카메라 암에 항해 카메라 설정을 적용합니다.
void APlayerShipPawn::ApplySailingCameraArmSettings()
// 빙의할 때마다 다시 적용되므로 BP 값 변경이 바로 반영됩니다.
{
    // 카메라 암이 없으면 처리하지 않습니다.
    if (!CameraArm)
    // 암 누락을 처리합니다.
    {
        // 처리를 마칩니다.
        return;
    // 암 누락 처리를 마칩니다.
    }
    // 선체 피벗이 용골·수면 아래에 있을 수 있으므로 기본은 선체 메쉬 bounds의 윗면(갑판 높이)을 기준으로 삼습니다.
    float BaseHeight = 0.f;
    // 선체 bounds 기준을 쓰고 선체 메쉬가 있으면 윗면 높이를 구합니다.
    if (bCameraHeightFromHullBounds && HullMesh && HullMesh->GetStaticMesh())
    // 선체 높이 계산을 시작합니다.
    {
        // 메쉬 로컬 bounds를 읽습니다.
        const FBoxSphereBounds MeshBounds = HullMesh->GetStaticMesh()->GetBounds();
        // 로컬 윗면 높이에 선체 Z 배율을 곱해 피벗 기준 높이로 바꿉니다.
        BaseHeight = static_cast<float>((MeshBounds.Origin.Z + MeshBounds.BoxExtent.Z) * HullMesh->GetComponentScale().Z);
    // 선체 높이 계산을 마칩니다.
    }
    // 선체 길이 기준 줌 범위를 쓰고 선체 메쉬가 있으면 줌 거리를 다시 정합니다.
    if (bZoomFromHullBounds && HullMesh && HullMesh->GetStaticMesh())
    // 줌 범위 계산을 시작합니다.
    {
        // 메쉬 로컬 bounds를 읽습니다.
        const FBoxSphereBounds MeshBounds = HullMesh->GetStaticMesh()->GetBounds();
        // 배율을 반영한 선체 수평 길이(가로·세로 중 긴 쪽)를 구합니다.
        const FVector Scale = HullMesh->GetComponentScale();
        // 앞뒤 길이를 구합니다.
        const float LengthX = static_cast<float>(MeshBounds.BoxExtent.X * 2.0 * FMath::Abs(Scale.X));
        // 좌우 길이를 구합니다.
        const float LengthY = static_cast<float>(MeshBounds.BoxExtent.Y * 2.0 * FMath::Abs(Scale.Y));
        // 메쉬 축 방향과 무관하게 긴 쪽을 선체 길이로 씁니다.
        const float HullLength = FMath::Max(LengthX, LengthY);
        // 선체 길이가 유효하면 줌 범위를 바꿉니다.
        if (HullLength > 100.f)
        // 줌 범위 적용을 시작합니다.
        {
            // 가까운 비율과 먼 비율의 순서를 맞춥니다.
            const float NearRatio = FMath::Min(SailingZoomHullRatioMin, SailingZoomHullRatioMax);
            // 먼 비율을 구합니다.
            const float FarRatio = FMath::Max(SailingZoomHullRatioMin, SailingZoomHullRatioMax);
            // 가장 가까운 줌 거리를 정합니다.
            MinZoomDistance = HullLength * NearRatio;
            // 가장 먼 줌 거리를 정합니다.
            MaxZoomDistance = HullLength * FarRatio;
            // 탑승 시 기본은 가장 먼 거리(배 전체가 보이는 거리)로 둡니다.
            TargetZoomDistance = MaxZoomDistance;
            // 계산 결과를 기록합니다.
            UE_LOG(LogEnemyCombat, Log, TEXT("[PlayerShip] Camera zoom from hull length=%.0f -> %.0f~%.0f"), HullLength, MinZoomDistance, MaxZoomDistance);
        // 줌 범위 적용을 마칩니다.
        }
    // 줌 범위 계산을 마칩니다.
    }
    // 암이 바라보는 지점을 선체 윗면(또는 원점) + 추적 높이로 올려 선미 위쪽 시점을 만듭니다(월드 위쪽 기준).
    CameraArm->TargetOffset = FVector(0.f, 0.f, BaseHeight + CameraTargetHeight);
    // 적용한 높이를 확인할 수 있게 기록합니다.
    UE_LOG(LogEnemyCombat, Log, TEXT("[PlayerShip] Camera target height=%.0f (hullTop=%.0f + %.0f) armLocation=%s"), BaseHeight + CameraTargetHeight, BaseHeight, CameraTargetHeight, *CameraArm->GetRelativeLocation().ToString());
    // 위치 지연 사용 여부를 적용합니다.
    CameraArm->bEnableCameraLag = bUseCameraLag;
    // 회전 지연 사용 여부를 적용합니다.
    CameraArm->bEnableCameraRotationLag = bUseCameraLag;
    // 위치 지연 속도를 적용합니다.
    CameraArm->CameraLagSpeed = CameraLagSpeed;
    // 회전 지연 속도를 적용합니다.
    CameraArm->CameraRotationLagSpeed = CameraRotationLagSpeed;
// 암 설정 적용을 마칩니다.
}

// 함선 조작 입력과 입력 매핑을 연결하는 처리 함수를 정의합니다.
void APlayerShipPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
// 시작 블록: 함선 조작 입력과 입력 매핑을 연결하는 처리 함수를 정의합니다.
{
    // 부모 클래스의 함선 조작 입력과 입력 매핑을 연결하는 처리를 먼저 수행합니다.
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    // 기존 블루프린트 인스턴스에도 컨트롤러 시점의 피치·요 사용을 적용하고,
    // 선체의 물리 롤이 추적 카메라를 기울이지 않도록 합니다.
    if (CameraArm)
    // 시작 블록: 함선 조작 입력과 입력 매핑을 연결하는 처리
    {
        // 일반 시점 스프링암이 플레이어 컨트롤러의 시점 회전을 사용하게 합니다.
        CameraArm->bUsePawnControlRotation = true;
        // 컨트롤 회전의 위아래 시점 각도를 스프링암에 반영합니다.
        CameraArm->bInheritPitch = true;
        // 컨트롤 회전의 좌우 시점 각도를 스프링암에 반영합니다.
        CameraArm->bInheritYaw = true;
        // 선체의 좌우 기울기가 추적 카메라의 롤로 전달되지 않게 합니다.
        CameraArm->bInheritRoll = false;
        // 수평화를 위해 롤을 제거할 스프링암 상대 회전을 계산해 보관합니다.
        FRotator ArmRotation = CameraArm->GetRelativeRotation();
        // 기존 블루프린트 스프링암에 남은 롤 각도를 제거합니다.
        ArmRotation.Roll = 0.f;
        // 롤을 제거한 스프링암 상대 회전을 적용합니다.
        CameraArm->SetRelativeRotation(ArmRotation);
        // 선미 위쪽 추적 높이와 카메라 지연 설정을 적용합니다.
        ApplySailingCameraArmSettings();
    // 종료 블록: 함선 조작 입력과 입력 매핑을 연결하는 처리
    }
    // 시점 회전 정책을 적용할 추적 카메라가 있는지 확인합니다.
    if (FollowCamera)
    // 시작 블록: 시점 회전 정책을 적용할 추적 카메라가 있는지 확인합니다.
    {
        // 카메라 자체에서는 컨트롤 회전을 다시 적용하지 않고 부모 암 또는 조준 변환을 따릅니다.
        FollowCamera->bUsePawnControlRotation = false;
    // 종료 블록: 시점 회전 정책을 적용할 추적 카메라가 있는지 확인합니다.
    }

    // 함선 입력을 강화 입력 컴포넌트에 연결할 수 있는지 확인합니다.
    if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    // 시작 블록: 함선 입력을 강화 입력 컴포넌트에 연결할 수 있는지 확인합니다.
    {
        // 지속 입력 대신 눌림 시작에만 돛 단계를 변경합니다.
        EnhancedInput->BindAction(IA_Sail, ETriggerEvent::Started, this, &APlayerShipPawn::HandleSailInput);
        // 좌우 조향 입력 액션의 지속 입력를 HandleTurnInput 함수에 연결합니다.
        EnhancedInput->BindAction(IA_Turn, ETriggerEvent::Triggered, this, &APlayerShipPawn::HandleTurnInput);
        // 추가 — 놓으면 값 0으로 들어옴
        EnhancedInput->BindAction(IA_Turn, ETriggerEvent::Completed, this, &APlayerShipPawn::HandleTurnInput);
        // 함포 발사 입력 액션의 누르기 시작를 FireAimedCannon 함수에 연결합니다.
        EnhancedInput->BindAction(IA_FireCannon, ETriggerEvent::Started, this, &APlayerShipPawn::FireAimedCannon);
        // 조준 모드 입력 액션의 누르기 시작를 HandleAimStarted 함수에 연결합니다.
        EnhancedInput->BindAction(IA_Aim, ETriggerEvent::Started, this, &APlayerShipPawn::HandleAimStarted);
        // 조준 모드 입력 액션의 입력 종료를 HandleAimCompleted 함수에 연결합니다.
        EnhancedInput->BindAction(IA_Aim, ETriggerEvent::Completed, this, &APlayerShipPawn::HandleAimCompleted);
        // 닻 올림·내림 전환 입력 액션의 누르기 시작를 HandleAnchorToggle 함수에 연결합니다.
        EnhancedInput->BindAction(IA_Anchor, ETriggerEvent::Started, this, &APlayerShipPawn::HandleAnchorToggle);
        // 카메라 줌 입력 액션의 지속 입력를 HandleZoomInput 함수에 연결합니다.
        EnhancedInput->BindAction(IA_Zoom, ETriggerEvent::Triggered, this, &APlayerShipPawn::HandleZoomInput);
        // 시점 또는 조준 각도를 움직이는 입력 액션의 지속 입력를 HandleLookInput 함수에 연결합니다.
        EnhancedInput->BindAction(IA_Look, ETriggerEvent::Triggered, this, &APlayerShipPawn::HandleLookInput);
        // 통 회수 또는 하선을 요청하는 상호작용 입력 액션의 누르기 시작를 HandleExitShip 함수에 연결합니다.
        EnhancedInput->BindAction(IA_Interact, ETriggerEvent::Started, this, &APlayerShipPawn::HandleExitShip);
    // 종료 블록: 함선 입력을 강화 입력 컴포넌트에 연결할 수 있는지 확인합니다.
    }

    // 배를 Possess하는 시점에 입력 매핑 컨텍스트도 배용으로 전환
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    // 시작 블록: 함선을 조종하는 플레이어 컨트롤러가 있는지 확인합니다.
    {
        // 현재 플레이어의 강화 입력 서브시스템이 있어 매핑을 변경할 수 있는지 확인합니다.
        if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
        // 시작 블록: 현재 플레이어의 강화 입력 서브시스템이 있어 매핑을 변경할 수 있는지 확인합니다.
        {
            // 로컬 플레이어에 배 조작 입력 매핑을 우선순위 0으로 추가합니다.
            Subsystem->AddMappingContext(ShipMappingContext, 0);
        // 종료 블록: 현재 플레이어의 강화 입력 서브시스템이 있어 매핑을 변경할 수 있는지 확인합니다.
        }
    // 종료 블록: 함선을 조종하는 플레이어 컨트롤러가 있는지 확인합니다.
    }
// 종료 블록: 함선 조작 입력과 입력 매핑을 연결하는 처리 함수를 정의합니다.
}

// 상호작용한 플레이어의 승선을 시작하는 처리 함수를 정의합니다.
void APlayerShipPawn::OnInteract_Implementation(AActor* InstigatorActor)
// 시작 블록: 상호작용한 플레이어의 승선을 시작하는 처리 함수를 정의합니다.
{
    // 승선 상호작용 요청자와 함선를 로그에 남깁니다.
    UE_LOG(LogTemp, Log, TEXT("[ShipBoard] OnInteract ship=%s instigator=%s"),
        // 함선과 상호작용 요청자의 이름을 로그 인수로 전달합니다.
        *GetName(), *GetNameSafe(InstigatorActor));
    // 상호작용 요청자가 플레이어 캐릭터인 경우에만 승선을 시도합니다.
    if (APlayerCharacter* Player = Cast<APlayerCharacter>(InstigatorActor))
    // 시작 블록: 상호작용 요청자가 플레이어 캐릭터인 경우에만 승선을 시도합니다.
    {
        // 캐릭터 상태를 보관하고 배로 조종권을 전환하는 처리를 호출합니다.
        BoardShip(Player);
    // 종료 블록: 상호작용 요청자가 플레이어 캐릭터인 경우에만 승선을 시도합니다.
    }
// 종료 블록: 상호작용한 플레이어의 승선을 시작하는 처리 함수를 정의합니다.
}

// 카메라 목표 거리를 줄이는 처리 함수를 정의합니다.
void APlayerShipPawn::ZoomIn()
// 시작 블록: 카메라 목표 거리를 줄이는 처리 함수를 정의합니다.
{
    // 카메라의 목표 줌 거리를 계산해 보관합니다.
    TargetZoomDistance = FMath::Clamp(TargetZoomDistance - ZoomStep, MinZoomDistance, MaxZoomDistance);
// 종료 블록: 카메라 목표 거리를 줄이는 처리 함수를 정의합니다.
}

// 카메라 목표 거리를 늘리는 처리 함수를 정의합니다.
void APlayerShipPawn::ZoomOut()
// 시작 블록: 카메라 목표 거리를 늘리는 처리 함수를 정의합니다.
{
    // 카메라의 목표 줌 거리를 계산해 보관합니다.
    TargetZoomDistance = FMath::Clamp(TargetZoomDistance + ZoomStep, MinZoomDistance, MaxZoomDistance);
// 종료 블록: 카메라 목표 거리를 늘리는 처리 함수를 정의합니다.
}

// 카메라 목표 거리를 최대 거리로 되돌리는 처리 함수를 정의합니다.
void APlayerShipPawn::ResetZoom()
// 시작 블록: 카메라 목표 거리를 최대 거리로 되돌리는 처리 함수를 정의합니다.
{
    // 카메라의 목표 줌 거리를 계산해 보관합니다.
    TargetZoomDistance = MaxZoomDistance;
// 종료 블록: 카메라 목표 거리를 최대 거리로 되돌리는 처리 함수를 정의합니다.
}

// 카메라 시선이 함선의 우현을 향하는지 판별하는 처리 함수를 정의합니다.
bool APlayerShipPawn::IsCameraOnRightSide() const
// 시작 블록: 카메라 시선이 함선의 우현을 향하는지 판별하는 처리 함수를 정의합니다.
{
    // 좌우현 판정에 사용할 뱃머리 방향을 계산해 보관합니다.
    const FVector ShipForward = GetActorForwardVector();
    // 카메라 또는 대체 뱃머리 시선 방향을 계산해 보관합니다.
    const FVector CameraForward = FollowCamera ? FollowCamera->GetForwardVector() : ShipForward;
    // 뱃머리와 시선의 외적 부호로 카메라가 우현 쪽인지 반환합니다.
    return FVector::CrossProduct(ShipForward, CameraForward).Z >= 0.f;
// 종료 블록: 카메라 시선이 함선의 우현을 향하는지 판별하는 처리 함수를 정의합니다.
}

// 조준 궤적을 숨기고 예측 상태를 비우는 처리 함수를 정의합니다.
void APlayerShipPawn::HideAimTrajectory()
// 시작 블록: 조준 궤적을 숨기고 예측 상태를 비우는 처리 함수를 정의합니다.
{
    // 조준 메시가 있으면 표시를 끕니다.
    if (AimTrajectoryMesh) AimTrajectoryMesh->SetVisibility(false);
    // 이전 조준 면의 목표 정점을 비웁니다.
    TrajectoryTargetVertices.Reset();
    // 다음 조준 표시에서 즉시 탄도를 다시 예측하도록 시점을 초기화합니다.
    NextTrajectoryUpdateTime = 0.f;
// 종료 블록: 조준 궤적을 숨기고 예측 상태를 비우는 처리 함수를 정의합니다.
}

// 플레이어가 함선을 조종하기 시작하면 선체 내구도 위젯을 띄우는 처리 함수를 정의합니다.
void APlayerShipPawn::PossessedBy(AController* NewController)
// 시작 블록: 승선 시 체력바 표시를 정의합니다.
{
    // 부모의 조종 시작 처리(컨트롤러 등록·BP Possessed 이벤트)를 먼저 수행합니다.
    Super::PossessedBy(NewController);
    // 사람 플레이어가 조종할 때만 체력바를 띄웁니다.
    if (APlayerController* PC = Cast<APlayerController>(NewController))
    // 시작 블록: 플레이어 컨트롤러 확인을 정의합니다.
    {
        // 조종 중인 플레이어 화면에 체력바를 띄웁니다.
        ShowShipHealthWidget(PC);
    // 종료 블록: 플레이어 컨트롤러 확인을 정의합니다.
    }
// 종료 블록: 승선 시 체력바 표시를 정의합니다.
}

// 조종 중인 플레이어 화면에 체력바를 한 번만 띄우는 처리 함수를 정의합니다.
void APlayerShipPawn::ShowShipHealthWidget(APlayerController* PC)
// 시작 블록: 체력바 생성을 정의합니다.
{
    // 위젯 클래스가 없거나, 로컬 플레이어가 아니거나, 이미 띄웠으면 아무것도 하지 않습니다.
    if (!ShipHealthWidgetClass || !PC || !PC->IsLocalController() || IsValid(ShipHealthWidget)) return;
    // 파괴된 배에 다시 탈 일은 없지만 방어적으로 표시하지 않습니다.
    if (IsShipDestroyed()) return;
    // 위젯 소유자를 이 플레이어로 지정해 위젯의 Get Owning Player Pawn이 이 배를 가리키게 합니다.
    ShipHealthWidget = CreateWidget<UUserWidget>(PC, ShipHealthWidgetClass);
    // 생성에 실패하면 경고를 남기고 끝냅니다.
    if (!ShipHealthWidget)
    // 시작 블록: 생성 실패 처리를 정의합니다.
    {
        // 실패한 위젯 클래스를 로그에 남깁니다.
        UE_LOG(LogTemp, Warning, TEXT("[PlayerShip] Failed to create ship health widget %s"), *GetNameSafe(ShipHealthWidgetClass.Get()));
        // 처리를 끝냅니다.
        return;
    // 종료 블록: 생성 실패 처리를 정의합니다.
    }
    // 화면에 추가합니다.
    ShipHealthWidget->AddToViewport(ShipHealthWidgetZOrder);
// 종료 블록: 체력바 생성을 정의합니다.
}

// 띄운 체력바를 화면에서 제거하고 참조를 비우는 처리 함수를 정의합니다.
void APlayerShipPawn::HideShipHealthWidget()
// 시작 블록: 체력바 제거를 정의합니다.
{
    // 유효한 위젯이 있으면 화면에서 뗍니다.
    if (IsValid(ShipHealthWidget)) ShipHealthWidget->RemoveFromParent();
    // 다음 승선 때 새로 만들도록 참조를 비웁니다.
    ShipHealthWidget = nullptr;
// 종료 블록: 체력바 제거를 정의합니다.
}

// 함선 조종 종료 시 조준과 통 안내를 정리하는 처리 함수를 정의합니다.
void APlayerShipPawn::UnPossessed()
// 시작 블록: 함선 조종 종료 시 조준과 통 안내를 정리하는 처리 함수를 정의합니다.
{
    // 하선하면 체력바를 화면에서 제거합니다.
    HideShipHealthWidget();
    // 통 대상의 변경과 소멸을 블루프린트 안내에 알리는 처리를 호출합니다.
    SetBarrelTarget(nullptr);
    // 통 안내 대상을 다시 즉시 검색할 수 있도록 갱신 시각을 초기화합니다.
    NextBarrelTargetRefreshTime = 0.0;
    // 조준 모드를 해제합니다.
    bIsAiming = false;
    // 좌우 조준 각도 보정값을 계산해 보관합니다.
    AimYawOffset = AimPitchOffset = 0.f;
    // 조준 궤적을 숨기고 예측 상태를 비우는 처리를 호출합니다.
    HideAimTrajectory();
    // HideOnAim 태그가 있는 구성 요소의 표시를 전환하는 처리를 호출합니다.
    SetAimObstructionHidden(false);
    // 하선 즉시 항해 환경음을 페이드 아웃합니다.
    StopShipAmbientAudio();
    // 부모 클래스의 함선 조종 종료 시 조준과 통 안내를 정리하는 처리를 먼저 수행합니다.
    Super::UnPossessed();
// 종료 블록: 함선 조종 종료 시 조준과 통 안내를 정리하는 처리 함수를 정의합니다.
}

// 함선 종료 시 통 안내와 부모 생명주기를 정리하는 처리 함수를 정의합니다.
void APlayerShipPawn::EndPlay(const EEndPlayReason::Type EndPlayReason)
// 시작 블록: 함선 종료 시 통 안내와 부모 생명주기를 정리하는 처리 함수를 정의합니다.
{
    // 배가 제거되거나 맵이 바뀌면 체력바도 함께 제거합니다.
    HideShipHealthWidget();
    // 통 대상의 변경과 소멸을 블루프린트 안내에 알리는 처리를 호출합니다.
    SetBarrelTarget(nullptr);
    // 부모 클래스의 함선 종료 시 통 안내와 부모 생명주기를 정리하는 처리를 먼저 수행합니다.
    Super::EndPlay(EndPlayReason);
// 종료 블록: 함선 종료 시 통 안내와 부모 생명주기를 정리하는 처리 함수를 정의합니다.
}

// 현재 함포 설정으로 수면·충돌까지의 조준 면을 예측하고 표시하는 처리 함수를 정의합니다.
void APlayerShipPawn::UpdateAimTrajectoryUI()
// 시작 블록: 현재 함포 설정으로 수면·충돌까지의 조준 면을 예측하고 표시하는 처리 함수를 정의합니다.
{
    // 현재 발사 현측에 해당하는 함포 기준점을 계산해 보관합니다.
    USceneComponent* Muzzle = bAimingRightSide ? RightCannonPoint : LeftCannonPoint;
    // 실제 포탄 설정을 읽기 위한 클래스 기본 객체를 계산해 보관합니다.
    const ACannonballProjectile* CDO = ProjectileClass ? ProjectileClass->GetDefaultObject<ACannonballProjectile>() : nullptr;
    // 포탄 예측 또는 캐릭터 이동에 사용할 이동 컴포넌트를 계산해 보관합니다.
    const UProjectileMovementComponent* Movement = CDO ? CDO->FindComponentByClass<UProjectileMovementComponent>() : nullptr;
    // 포탄 충돌 또는 통 감지에 사용할 구체 컴포넌트를 계산해 보관합니다.
    const USphereComponent* Sphere = CDO ? CDO->FindComponentByClass<USphereComponent>() : nullptr;
    // 월드·함포·포탄 설정·머티리얼·플레이어 조종 중 하나라도 없으면 궤적 표시를 중단합니다.
    if (IsShipDestroyed() || !GetWorld() || !Muzzle || !Movement || !Sphere || !AimTrajectoryMaterial || !IsPlayerControlled())
    // 시작 블록: 월드·함포·포탄 설정·머티리얼·플레이어 조종 중 하나라도 없으면 궤적 표시를 중단합니다.
    {
        // 조준 궤적을 숨기고 예측 상태를 비우는 처리를 호출합니다.
        HideAimTrajectory();
        // 현재 함포 설정으로 수면·충돌까지의 조준 면을 예측하고 표시하는 처리를 이 지점에서 종료합니다.
        return;
    // 종료 블록: 월드·함포·포탄 설정·머티리얼·플레이어 조종 중 하나라도 없으면 궤적 표시를 중단합니다.
    }

    // 월드 공간에서 예측하고 배 로컬 공간에서 표시합니다. 자식 메시가
    // 예측 갱신 사이에도 함선 카메라처럼 부력과 물리 움직임을 즉시 따릅니다.
    // 절대 변환으로 만들어진 기존 블루프린트 인스턴스의 설정도 다시 맞춥니다.
    AimTrajectoryMesh->SetAbsolute(false, false, false);
    // 조준 메시를 선체 루트와 같은 로컬 기준 변환으로 맞춥니다.
    AimTrajectoryMesh->SetRelativeTransform(FTransform::Identity);
    // 첫 번째 조준 메시 섹션에 궤적 머티리얼을 적용합니다.
    AimTrajectoryMesh->SetMaterial(0, AimTrajectoryMaterial);
    // 예측된 탄도 면과 테두리를 그리는 절차 메시를 표시합니다.
    AimTrajectoryMesh->SetVisibility(true);
    // 충돌 예측은 초당 20회이며 표시는 최신 예측을 배 로컬 공간에서
    // 매 프레임 따릅니다. 형상 변화만 보간하며 선체 움직임을
    // 오래된 월드 위치와 보간해 카메라 기준으로 떨리는 현상을 방지합니다.
    auto UpdateDisplayedVertices = [&]()
    // 시작 블록: 현재 함포 설정으로 수면·충돌까지의 조준 면을 예측하고 표시하는 처리
    {
        // 현재 표시 중인 조준 메시의 첫 번째 섹션을 계산해 보관합니다.
        FProcMeshSection* Section = AimTrajectoryMesh->GetProcMeshSection(0);
        // 표시 섹션이 없거나 정점 수가 다르면 보간 갱신을 건너뜁니다.
        if (!Section || Section->ProcVertexBuffer.Num() != TrajectoryTargetVertices.Num()) return;
        // 이번 프레임에 부드럽게 표시할 조준 정점 목록을 보관할 변수를 선언합니다.
        TArray<FVector> DisplayVertices;
        // 목표 정점 수만큼 표시 배열 용량을 미리 확보합니다.
        DisplayVertices.Reserve(TrajectoryTargetVertices.Num());
        // 두 값 사이의 보간 비율을 계산해 보관합니다.
        const float Alpha = 1.f - FMath::Exp(-20.f * GetWorld()->GetDeltaSeconds());
        // 표시 정점과 목표 정점을 같은 인덱스로 순회해 보간합니다.
        for (int32 I = 0; I < TrajectoryTargetVertices.Num(); ++I)
        // 시작 블록: 표시 정점과 목표 정점을 같은 인덱스로 순회해 보간합니다.
        {
            // 현재 표시 정점에서 새 목표 정점으로 부드럽게 이동할 위치를 계산합니다.
            DisplayVertices.Add(FMath::Lerp(Section->ProcVertexBuffer[I].Position,
                // 같은 인덱스의 목표 위치와 프레임 보간 비율을 적용해 표시 정점을 추가합니다.
                TrajectoryTargetVertices[I], Alpha));
        // 종료 블록: 표시 정점과 목표 정점을 같은 인덱스로 순회해 보간합니다.
        }
        // 기존 법선을 유지하기 위한 빈 법선 배열을 보관할 변수를 선언합니다.
        const TArray<FVector> EmptyNormals;
        // 기존 UV를 유지하기 위한 빈 텍스처 좌표 배열을 보관할 변수를 선언합니다.
        const TArray<FVector2D> EmptyUV;
        // 기존 색상을 유지하기 위한 빈 정점 색상 배열을 보관할 변수를 선언합니다.
        const TArray<FLinearColor> EmptyColors;
        // 기존 접선을 유지하기 위한 빈 접선 배열을 보관할 변수를 선언합니다.
        const TArray<FProcMeshTangent> EmptyTangents;
        // 메시 연결 구조는 유지하며 첫 섹션의 표시 정점 위치를 갱신합니다.
        AimTrajectoryMesh->UpdateMeshSection_LinearColor(0, DisplayVertices, EmptyNormals,
            // 빈 부가 배열로 기존 속성을 유지하고 정점 색상의 추가 변환을 요청하지 않습니다.
            EmptyUV, EmptyColors, EmptyTangents, false);
    // 종료 블록: 현재 함포 설정으로 수면·충돌까지의 조준 면을 예측하고 표시하는 처리
    };
    // 갱신 주기를 판정할 현재 게임 시간을 계산해 보관합니다.
    const float Now = GetWorld()->GetTimeSeconds();
    // 다음 충돌 예측 시점 전에는 표시 정점 보간만 수행합니다.
    if (Now < NextTrajectoryUpdateTime)
    // 시작 블록: 다음 충돌 예측 시점 전에는 표시 정점 보간만 수행합니다.
    {
        // 최신 탄도 목표를 향해 표시 정점만 부드럽게 갱신합니다.
        UpdateDisplayedVertices();
        // 현재 함포 설정으로 수면·충돌까지의 조준 면을 예측하고 표시하는 처리를 이 지점에서 종료합니다.
        return;
    // 종료 블록: 다음 충돌 예측 시점 전에는 표시 정점 보간만 수행합니다.
    }
    // 다음 충돌 예측을 0.05초 뒤로 예약해 초당 20회로 제한합니다.
    NextTrajectoryUpdateTime = Now + 0.05f;

    // 조준 예측의 월드 발사 기준 위치를 계산해 보관합니다.
    const FVector Origin = Muzzle->GetComponentLocation();
    // 함포 방향과 마우스 조준 보정을 합친 발사 방향을 계산해 보관합니다.
    const FVector Direction = (Muzzle->GetComponentRotation() + FRotator(AimPitchOffset, AimYawOffset, 0.f)).Vector();
    // 발사 방향에 수직인 일제사격의 가로 방향을 계산해 보관합니다.
    FVector Across = FVector::VectorPlaneProject(GetActorForwardVector(), Direction).GetSafeNormal();
    // 선수 방향 투영이 사라지면 발사 방향과 월드 위쪽의 외적으로 가로축을 대신 구합니다.
    if (Across.IsNearlyZero()) Across = FVector::CrossProduct(Direction, FVector::UpVector).GetSafeNormal();
    // 탄도 면 시작 폭의 첫쪽 포문 위치를 계산해 보관합니다.
    FVector First = Origin, Last = Origin;
    // 포문 범위를 정하는 최소 가로 투영값을 계산해 보관합니다.
    double MinProjection = DBL_MAX, MaxProjection = -DBL_MAX;
    // 각 포문의 오프셋을 조사해 탄도 면의 시작 폭을 구합니다.
    for (const FVector& Offset : CannonMuzzleOffsets)
    // 시작 블록: 각 포문의 오프셋을 조사해 탄도 면의 시작 폭을 구합니다.
    {
        // 선체 변환을 반영한 포문 월드 오프셋을 계산해 보관합니다.
        const FVector WorldOffset = GetActorTransform().TransformVector(Offset);
        // 포문 오프셋을 탄도 면 가로축에 투영한 값을 계산해 보관합니다.
        const double Projection = FVector::DotProduct(WorldOffset, Across);
        // 더 작은 가로 투영값을 가진 포문을 탄도 면의 첫 가장자리로 선택합니다.
        if (Projection < MinProjection) { MinProjection = Projection; First = Origin + WorldOffset; }
        // 더 큰 가로 투영값을 가진 포문을 탄도 면의 반대 가장자리로 선택합니다.
        if (Projection > MaxProjection) { MaxProjection = Projection; Last = Origin + WorldOffset; }
    // 종료 블록: 각 포문의 오프셋을 조사해 탄도 면의 시작 폭을 구합니다.
    }
    // 명중률을 반영한 예측 탄퍼짐 반각을 계산해 보관합니다.
    const float Spread = GetVolleySpreadHalfAngle(Origin, Direction);
    // 포탄 수명에서 제한한 탄도 예측 시간을 계산해 보관합니다.
    const float Duration = FMath::Clamp(CDO->GetLifeSpanSeconds(), 0.05f, 30.f);
    // 포탄 기본 객체에서 읽은 초기 비행 속도를 계산해 보관합니다.
    const float Speed = Movement->InitialSpeed > 0.f ? Movement->InitialSpeed : Movement->Velocity.Size();
    // 포탄의 중력 배율을 반영한 월드 중력 벡터를 계산해 보관합니다.
    const FVector Gravity(0, 0, GetWorld()->GetGravityZ() * Movement->ProjectileGravityScale);
    // 실제 충돌 또는 감지 구체의 스케일 반영 반지름을 계산해 보관합니다.
    const float Radius = Sphere->GetScaledSphereRadius();

    // 바다가 포탄 스윕을 막지 않을 수 있으므로 질의한 수면을 표시 종점으로 사용합니다.
    // 발사 후 파도와 움직이는 표적은 바뀔 수 있으며 이 표시는 현재 상태의 예측입니다.
    if (!TrajectoryWater.IsValid())
    // 시작 블록: 현재 함포 설정으로 수면·충돌까지의 조준 면을 예측하고 표시하는 처리
    {
        // 월드의 물 액터를 순회해 탄도 종점에 사용할 수면을 찾습니다.
        for (TActorIterator<AWaterBody> It(GetWorld()); It; ++It)
        // 시작 블록: 월드의 물 액터를 순회해 탄도 종점에 사용할 수면을 찾습니다.
        {
            // 수면 위치·법선·유속·수심 조회 결과를 받을 변수를 준비합니다.
            FVector Surface, Normal, Velocity; float Depth = 0.f;
            // 탄도 종점 질의에 사용할 물 컴포넌트를 계산해 보관합니다.
            UWaterBodyComponent* Water = It->GetWaterBodyComponent();
            // 발사 지점의 수면 정보를 조회할 수 있는 물 컴포넌트를 찾습니다.
            // 파도를 포함한 수면 조회 보조 함수로 바꿉니다(기존 GetWaterSurfaceInfoAtLocation은 파도 없는 평균 수면만 돌려줍니다).
            if (Water && WaterSurfaceQuery::GetSurfaceInfoWithWaves(Water, Origin, Surface, Normal, Velocity, Depth))
            // 수면 질의가 가능한 첫 물 컴포넌트를 기억하고 탐색을 끝냅니다.
            { TrajectoryWater = Water; break; }
        // 종료 블록: 월드의 물 액터를 순회해 탄도 종점에 사용할 수면을 찾습니다.
        }
    // 종료 블록: 현재 함포 설정으로 수면·충돌까지의 조준 면을 예측하고 표시하는 처리
    }
    // 캐릭터 또는 포탄 등 자신을 제외하는 공간 질의 설정을 계산해 보관합니다.
    FCollisionQueryParams Query(SCENE_QUERY_STAT(CannonAimPreview), false, this);
    // 배에 숨겨 둔 플레이어 캐릭터를 궤적 충돌 예측에서 제외합니다.
    if (BoardedPlayer) Query.AddIgnoredActor(BoardedPlayer);
    // 비행 중인 포탄 전체를 궤적 충돌 예측 대상에서 제외합니다.
    for (TActorIterator<ACannonballProjectile> It(GetWorld()); It; ++It) Query.AddIgnoredActor(*It);
    // 실제 충돌 컴포넌트와 같은 채널 반응 설정을 계산해 보관합니다.
    const FCollisionResponseParams Responses(Sphere->GetCollisionResponseToChannels());

    // 비행 시간 방향으로 나눌 탄도 격자의 행 수를 계산해 보관합니다.
    constexpr int32 Rows = 97;
    // 탄퍼짐 방향으로 나눌 탄도 격자의 열 수를 계산해 보관합니다.
    constexpr int32 Columns = 7;
    // 월드 공간 탄도 면 격자의 정점 목록을 보관할 변수를 선언합니다.
    TArray<FVector> Grid;
    // 모든 행과 열에 해당하는 탄도 격자 정점 공간을 만듭니다.
    Grid.SetNum(Rows * Columns);
    // 탄퍼짐 폭을 나눈 각 열의 포탄 경로를 예측합니다.
    for (int32 Column = 0; Column < Columns; ++Column)
    // 시작 블록: 탄퍼짐 폭을 나눈 각 열의 포탄 경로를 예측합니다.
    {
        // 탄퍼짐 가로축에서 현재 열이 차지하는 0~1 비율을 계산해 보관합니다.
        const float U = float(Column) / (Columns - 1);
        // 현재 열에 해당하는 좌우 탄퍼짐 각도를 계산해 보관합니다.
        const float Angle = FMath::Lerp(-Spread, Spread, U);
        // 현재 적분 단계의 포탄 위치를 계산해 보관합니다.
        FVector Position = FMath::Lerp(First, Last, U);
        // 탄도 적분 중인 현재 속도 벡터를 계산해 보관합니다.
        FVector Velocity = (Direction * FMath::Cos(Angle) + Across * FMath::Sin(Angle)) * Speed;
        // 실제 포탄의 속도 상한이 있으면 초기 예측 속도에도 적용합니다.
        if (Movement->MaxSpeed > 0.f) Velocity = Velocity.GetClampedToMaxSize(Movement->MaxSpeed);
        // 현재 탄퍼짐 열의 첫 점에 해당 포문의 시작 위치를 기록합니다.
        Grid[Column] = Position;
        // 충돌 또는 수면 도달로 해당 탄도가 끝났는지 여부를 계산해 보관합니다.
        bool bStopped = false;
        // 탄도 격자 행 하나에 해당하는 비행 시간을 계산해 보관합니다.
        const float RowTime = Duration / (Rows - 1);
        // 행 사이를 더 잘게 나눌 적분 횟수를 계산해 보관합니다.
        const int32 Substeps = FMath::Max(1, FMath::CeilToInt(RowTime * 30.f));
        // 탄도 적분 한 단계의 시간 간격을 계산해 보관합니다.
        const float Dt = RowTime / Substeps;
        // 시작점 다음 행부터 시간에 따른 탄도 위치를 적분합니다.
        for (int32 Row = 1; Row < Rows; ++Row)
        // 시작 블록: 시작점 다음 행부터 시간에 따른 탄도 위치를 적분합니다.
        {
            // 충돌로 멈추기 전까지 행 사이의 짧은 시간 간격을 적분합니다.
            for (int32 Step = 0; Step < Substeps && !bStopped; ++Step)
            // 시작 블록: 충돌로 멈추기 전까지 행 사이의 짧은 시간 간격을 적분합니다.
            {
                // 중력 가속도를 반영한 다음 단계 속도를 계산해 보관합니다.
                FVector NewVelocity = Velocity + Gravity * Dt;
                // 중력을 반영한 다음 속도도 실제 포탄의 최대 속도로 제한합니다.
                if (Movement->MaxSpeed > 0.f) NewVelocity = NewVelocity.GetClampedToMaxSize(Movement->MaxSpeed);
                // 이번 적분 단계에서 예측한 다음 포탄 위치를 계산해 보관합니다.
                FVector Next = Position + (Velocity + NewVelocity) * (0.5f * Dt);
                // 공간 추적에서 반환할 충돌 정보를 보관할 변수를 선언합니다.
                FHitResult Hit;
                // 현재 위치와 다음 위치 사이에서 포탄 구체의 충돌을 검사합니다.
                if (GetWorld()->SweepSingleByChannel(Hit, Position, Next, FQuat::Identity,
                    // 실제 포탄 구체 크기와 충돌 반응을 사용해 다음 위치까지 스윕합니다.
                    Sphere->GetCollisionObjectType(), FCollisionShape::MakeSphere(Radius), Query, Responses))
                // 시작 블록: 실제 포탄 구체 크기와 충돌 반응을 사용해 다음 위치까지 스윕합니다.
                {
                    // 예측 다음 위치를 실제 스윕 충돌 시의 구체 중심 위치로 맞춥니다.
                    Next = Hit.Location;
                    // 충돌 또는 수면 도달 이후 이 탄도 열의 적분을 멈춥니다.
                    bStopped = true;
                // 종료 블록: 실제 포탄 구체 크기와 충돌 반응을 사용해 다음 위치까지 스윕합니다.
                }
                // 기억해 둔 물 컴포넌트가 아직 유효하면 수면 도달을 검사합니다.
                if (UWaterBodyComponent* Water = TrajectoryWater.Get())
                // 시작 블록: 기억해 둔 물 컴포넌트가 아직 유효하면 수면 도달을 검사합니다.
                {
                    // 수면 질의가 반환할 물의 유속을 계산해 보관합니다.
                    FVector Surface, Normal, WaterVelocity; float Depth = 0.f;
                    // 예측 다음 위치의 수면 정보를 가져올 수 있는지 검사합니다.
                    // 파도를 포함한 수면 조회 보조 함수로 바꿉니다(기존 GetWaterSurfaceInfoAtLocation은 파도 없는 평균 수면만 돌려줍니다). 예측 단계마다 호출되므로 비용이 크면 마지막 인자에 false를 줘 평균 수면으로 되돌릴 수 있습니다.
                    if (WaterSurfaceQuery::GetSurfaceInfoWithWaves(Water, Next, Surface, Normal, WaterVelocity, Depth)
                        // 다음 포탄 중심이 수면 위 반지름 높이까지 내려왔는지도 확인합니다.
                        && Next.Z <= Surface.Z + Radius)
                    // 시작 블록: 다음 포탄 중심이 수면 위 반지름 높이까지 내려왔는지도 확인합니다.
                    {
                        // 포탄 구체 중심이 닿는 수면 위 높이를 계산해 보관합니다.
                        const double PlaneZ = Surface.Z + Radius;
                        // 두 값 사이의 보간 비율을 계산해 보관합니다.
                        const double Alpha = Position.Z > PlaneZ && Position.Z > Next.Z
                            // 하강 구간에서 수면 교차 비율을 0~1로 구하고 교차를 구할 수 없으면 시작점을 사용합니다.
                            ? FMath::Clamp((Position.Z - PlaneZ) / (Position.Z - Next.Z), 0.0, 1.0) : 0.0;
                        // 직전 위치와 예측 위치 사이에서 수면에 닿는 지점을 보간합니다.
                        Next = FMath::Lerp(Position, Next, Alpha);
                        // 포탄 구체의 중심 높이를 수면 위 반지름 높이에 정확히 맞춥니다.
                        Next.Z = PlaneZ;
                        // 충돌 또는 수면 도달 이후 이 탄도 열의 적분을 멈춥니다.
                        bStopped = true;
                    // 종료 블록: 다음 포탄 중심이 수면 위 반지름 높이까지 내려왔는지도 확인합니다.
                    }
                // 종료 블록: 기억해 둔 물 컴포넌트가 아직 유효하면 수면 도달을 검사합니다.
                }
                // 검증된 다음 위치를 다음 적분 단계의 시작점으로 넘깁니다.
                Position = Next;
                // 중력을 반영한 속도를 다음 적분 단계에 넘깁니다.
                Velocity = NewVelocity;
            // 종료 블록: 충돌로 멈추기 전까지 행 사이의 짧은 시간 간격을 적분합니다.
            }
            // 현재 시간 행과 탄퍼짐 열의 예측 위치를 격자에 기록합니다.
            Grid[Row * Columns + Column] = Position;
        // 종료 블록: 시작점 다음 행부터 시간에 따른 탄도 위치를 적분합니다.
        }
        // 표시 가능한 경로를 따라 표본을 재배치합니다. 충돌 위치가 반복되면
        // 먼 테두리가 뭉치고 수면 도달 이후에 대부분의 메시 정점이 낭비되기 때문입니다.
        TArray<FVector> Path;
        // 탄도 경로의 각 점까지 누적된 거리를 보관할 변수를 선언합니다.
        TArray<double> Distances;
        // 시간 행 수만큼 경로 점 배열 용량을 미리 확보합니다.
        Path.Reserve(Rows);
        // 시간 행 수만큼 누적 거리 배열 용량을 미리 확보합니다.
        Distances.Reserve(Rows);
        // 탄도 경로의 누적 길이를 계산해 보관합니다.
        double Length = 0.0;
        // 모든 비행 시간 행을 순회해 탄도 경로 또는 메시 데이터를 구성합니다.
        for (int32 Row = 0; Row < Rows; ++Row)
        // 시작 블록: 모든 비행 시간 행을 순회해 탄도 경로 또는 메시 데이터를 구성합니다.
        {
            // 탄도 격자에서 꺼낸 경로 점을 계산해 보관합니다.
            const FVector Point = Grid[Row * Columns + Column];
            // 첫 점 이후부터 이전 점과의 거리를 더해 경로 누적 길이를 계산합니다.
            if (Row > 0) Length += FVector::Distance(Point, Path.Last());
            // 현재 격자 위치를 재표본화할 경로에 추가합니다.
            Path.Add(Point);
            // 현재 경로 점까지의 누적 길이를 기록합니다.
            Distances.Add(Length);
        // 종료 블록: 모든 비행 시간 행을 순회해 탄도 경로 또는 메시 데이터를 구성합니다.
        }
        // 목표 거리가 포함되는 경로 구간 인덱스를 계산해 보관합니다.
        int32 Segment = 1;
        // 모든 비행 시간 행을 순회해 탄도 경로 또는 메시 데이터를 구성합니다.
        for (int32 Row = 0; Row < Rows; ++Row)
        // 시작 블록: 모든 비행 시간 행을 순회해 탄도 경로 또는 메시 데이터를 구성합니다.
        {
            // 재표본화할 점의 목표 누적 거리를 계산해 보관합니다.
            const double Distance = Length * Row / (Rows - 1);
            // 목표 누적 거리가 들어 있는 경로 구간까지 인덱스를 전진시킵니다.
            while (Segment < Rows - 1 && Distances[Segment] < Distance) ++Segment;
            // 재표본화에 사용할 경로 구간 길이를 계산해 보관합니다.
            const double Span = Distances[Segment] - Distances[Segment - 1];
            // 두 값 사이의 보간 비율을 계산해 보관합니다.
            const double Alpha = Span > UE_SMALL_NUMBER ? (Distance - Distances[Segment - 1]) / Span : 0.0;
            // 누적 거리로 찾은 구간 안에서 균등한 표시용 정점을 다시 배치합니다.
            Grid[Row * Columns + Column] = FMath::Lerp(Path[Segment - 1], Path[Segment], Alpha);
        // 종료 블록: 모든 비행 시간 행을 순회해 탄도 경로 또는 메시 데이터를 구성합니다.
        }
    // 종료 블록: 탄퍼짐 폭을 나눈 각 열의 포탄 경로를 예측합니다.
    }

    // 채움 면과 테두리를 함께 구성할 정점 목록을 계산해 보관합니다.
    TArray<FVector> Vertices = Grid;
    // 절차 메시 삼각형의 정점 인덱스 목록을 보관할 변수를 선언합니다.
    TArray<int32> Triangles;
    // 절차 메시의 법선 배열을 보관할 변수를 선언합니다.
    TArray<FVector> Normals;
    // 절차 메시의 텍스처 좌표 목록을 보관할 변수를 선언합니다.
    TArray<FVector2D> UV;
    // 채움 면과 테두리의 색상·투명도 목록을 보관할 변수를 선언합니다.
    TArray<FLinearColor> Colors;
    // 절차 메시의 접선 배열을 보관할 변수를 선언합니다.
    TArray<FProcMeshTangent> Tangents;
    // 모든 비행 시간 행을 순회해 탄도 경로 또는 메시 데이터를 구성합니다.
    for (int32 Row = 0; Row < Rows; ++Row)
    // 시작 블록: 모든 비행 시간 행을 순회해 탄도 경로 또는 메시 데이터를 구성합니다.
    {
        // 현재 시간 행의 모든 탄퍼짐 열 정점을 처리합니다.
        for (int32 Col = 0; Col < Columns; ++Col)
        // 시작 블록: 현재 시간 행의 모든 탄퍼짐 열 정점을 처리합니다.
        {
            // 격자 열·행 위치를 0~1 텍스처 좌표로 변환해 추가합니다.
            UV.Add(FVector2D(float(Col) / (Columns - 1), float(Row) / (Rows - 1)));
            // 조준 면 내부에 밝은 색과 제한된 채움 불투명도를 지정합니다.
            Colors.Add(FLinearColor(0.85f, 0.92f, 1.f, FMath::Clamp(TrajectoryFillOpacity, 0.f, 1.f)));
            // 마지막 행과 열을 제외한 격자 칸에만 채움 삼각형을 만듭니다.
            if (Row < Rows - 1 && Col < Columns - 1)
            // 시작 블록: 마지막 행과 열을 제외한 격자 칸에만 채움 삼각형을 만듭니다.
            {
                // 현재 격자 칸의 네 모서리 정점 인덱스를 계산합니다.
                const int32 A = Row * Columns + Col, B = A + 1, C = A + Columns, D = C + 1;
                // 격자 사각형을 두 삼각형으로 연결해 채움 면을 만듭니다.
                Triangles.Append({A, C, B, B, C, D});
            // 종료 블록: 마지막 행과 열을 제외한 격자 칸에만 채움 삼각형을 만듭니다.
            }
        // 종료 블록: 현재 시간 행의 모든 탄퍼짐 열 정점을 처리합니다.
        }
    // 종료 블록: 모든 비행 시간 행을 순회해 탄도 경로 또는 메시 데이터를 구성합니다.
    }
    // 테두리는 카메라 방향과 무관하게 같은 탄도 면 위에 놓습니다.
    auto AddBorder = [&](int32 A, int32 B, int32 InnerA, int32 InnerB)
    // 시작 블록: 현재 함포 설정으로 수면·충돌까지의 조준 면을 예측하고 표시하는 처리
    {
        // 테두리 구간의 첫 끝점을 계산해 보관합니다.
        const FVector P = Grid[A], Q = Grid[B];
        // 첫 끝점에서 면 안쪽을 향하는 방향을 계산해 보관합니다.
        const FVector InP = Grid[InnerA] - P, InQ = Grid[InnerB] - Q;
        // 최소 폭을 보장한 조준 테두리 두께를 계산해 보관합니다.
        const float Width = FMath::Max(1.f, TrajectoryEdgeWidth);
        // 새 테두리 정점이 시작될 배열 인덱스를 계산해 보관합니다.
        const int32 Base = Vertices.Num();
        // 테두리 겹침을 줄이기 위한 작은 위쪽 오프셋을 계산해 보관합니다.
        const FVector Lift(0, 0, 1.f);
        // 겹침을 줄이도록 띄운 테두리 바깥쪽 두 정점을 추가하기 시작합니다.
        Vertices.Append({P + Lift, Q + Lift,
            // 첫 끝점에서 안쪽 간격의 45%를 넘지 않는 폭으로 테두리 안쪽 정점을 만듭니다.
            P + InP.GetSafeNormal() * FMath::Min(double(Width), InP.Size() * 0.45) + Lift,
            // 반대 끝점에도 같은 폭 제한을 적용해 테두리의 네 정점을 완성합니다.
            Q + InQ.GetSafeNormal() * FMath::Min(double(Width), InQ.Size() * 0.45) + Lift});
        // 추가한 테두리 사각형을 두 삼각형으로 연결합니다.
        Triangles.Append({Base, Base + 2, Base + 1, Base + 1, Base + 2, Base + 3});
        // 새 테두리 사각형의 네 정점에 표시 속성을 추가합니다.
        for (int32 I = 0; I < 4; ++I)
        // 시작 블록: 새 테두리 사각형의 네 정점에 표시 속성을 추가합니다.
        {
            // 테두리 정점에는 기본 텍스처 좌표를 추가합니다.
            UV.Add(FVector2D::ZeroVector);
            // 테두리 정점에 밝은 색과 제한된 테두리 불투명도를 지정합니다.
            Colors.Add(FLinearColor(0.9f, 0.95f, 1.f, FMath::Clamp(TrajectoryEdgeOpacity, 0.f, 1.f)));
        // 종료 블록: 새 테두리 사각형의 네 정점에 표시 속성을 추가합니다.
        }
    // 종료 블록: 현재 함포 설정으로 수면·충돌까지의 조준 면을 예측하고 표시하는 처리
    };
    // 탄도 면의 양쪽 긴 테두리를 인접 시간 행마다 만듭니다.
    for (int32 Row = 0; Row < Rows - 1; ++Row)
    // 시작 블록: 탄도 면의 양쪽 긴 테두리를 인접 시간 행마다 만듭니다.
    {
        // 탄도 면의 한쪽 긴 가장자리에 안쪽 열을 기준으로 테두리를 만듭니다.
        AddBorder(Row * Columns, (Row + 1) * Columns, Row * Columns + 1, (Row + 1) * Columns + 1);
        // 탄도 면의 반대쪽 긴 가장자리 구간을 지정합니다.
        AddBorder(Row * Columns + Columns - 1, (Row + 2) * Columns - 1,
            // 반대쪽 가장자리 바로 안쪽 열을 테두리 폭 방향으로 지정합니다.
            Row * Columns + Columns - 2, (Row + 2) * Columns - 2);
    // 종료 블록: 탄도 면의 양쪽 긴 테두리를 인접 시간 행마다 만듭니다.
    }
    // 도착 지점 쪽 가로 테두리를 인접 열 구간마다 만듭니다.
    for (int32 Col = 0; Col < Columns - 1; ++Col)
        // 탄도 면의 도착 지점 쪽 가로 테두리 구간을 지정합니다.
        AddBorder((Rows - 1) * Columns + Col, (Rows - 1) * Columns + Col + 1,
            // 도착 지점 이전 행을 테두리의 안쪽 방향으로 지정합니다.
            (Rows - 1) * Columns + Col - Columns, (Rows - 1) * Columns + Col + 1 - Columns);

    // 월드 공간 예측과 테두리 폭을 자식 메시와 동일한 변환으로
    // 한 번 변환하여 선체 스케일이 있어도 월드 크기를 유지합니다.
    const FTransform MeshTransform = AimTrajectoryMesh->GetComponentTransform();
    // 월드 공간의 표시 정점을 하나씩 배 로컬 좌표로 바꿉니다.
    for (FVector& Vertex : Vertices)
    // 시작 블록: 월드 공간의 표시 정점을 하나씩 배 로컬 좌표로 바꿉니다.
    {
        // 월드 예측 정점을 선체에 붙은 표시 메시의 로컬 좌표로 변환합니다.
        Vertex = MeshTransform.InverseTransformPosition(Vertex);
    // 종료 블록: 월드 공간의 표시 정점을 하나씩 배 로컬 좌표로 바꿉니다.
    }

    // 격자 연결을 고정해 매 프레임 장면 프록시를 다시 만들지 않고 정점 버퍼를 갱신합니다.
    const bool bFirstPreviewFrame = TrajectoryTargetVertices.Num() != Vertices.Num();
    // 배 로컬 좌표로 저장한 조준 면의 목표 정점을 계산해 보관합니다.
    TrajectoryTargetVertices = Vertices;
    // 조준 메시 섹션이 아직 없으면 처음 생성합니다.
    if (AimTrajectoryMesh->GetNumSections() == 0)
        // 첫 조준 면 섹션을 정점·삼각형·색상으로 만들며 충돌은 생성하지 않습니다.
        AimTrajectoryMesh->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UV, Colors, Tangents, false);
    // 정점 수가 달라진 첫 표시 프레임에는 새 위치를 즉시 적용합니다.
    else if (bFirstPreviewFrame)
        // 첫 표시 상태에서는 새 예측 정점을 메시 섹션에 즉시 적용합니다.
        AimTrajectoryMesh->UpdateMeshSection_LinearColor(0, Vertices, Normals, UV, Colors, Tangents, false);
    // 현재 함포 설정으로 수면·충돌까지의 조준 면을 예측하고 표시하는 처리에서 앞 조건이 성립하지 않는 경우를 처리합니다.
    else
        // 최신 탄도 목표를 향해 표시 정점만 부드럽게 갱신합니다.
        UpdateDisplayedVertices();
// 종료 블록: 현재 함포 설정으로 수면·충돌까지의 조준 면을 예측하고 표시하는 처리 함수를 정의합니다.
}
// 플레이어 배의 명중률에만 플레이어 진행도를 반영합니다.
float APlayerShipPawn::GetShipAccuracyBonus() const
// 공통 함선과 적 함선은 이 플레이어 전용 조회를 사용하지 않습니다.
{
    // 저장된 플레이어 전투 레벨을 제공하는 게임 인스턴스를 조회합니다.
    const UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    // 기존 플레이어 계산을 유지하고 필요한 객체가 없으면 보너스를 더하지 않습니다.
    return IsValid(Combat) && IsValid(GI) ? Combat->GetAccuracyBonus(GI->GetCombatLevel()) : 0.f;
// 함수 처리를 마칩니다.
}

// 플레이어 배가 받은 피해와 체력 변화를 기록합니다.
void APlayerShipPawn::ApplyDamage_Implementation(float DamageAmount)
// 체력 계산과 사망 판정은 부모와 전투 컴포넌트에 그대로 맡깁니다.
{
    // 피해 전 체력을 기록하며 전투 컴포넌트가 없으면 0으로 봅니다.
    const float HealthBefore = IsValid(Combat) ? Combat->CurrentHealth : 0.f;
    // 기존 피해 위임과 1회 사망 처리를 실행합니다.
    Super::ApplyDamage_Implementation(DamageAmount);
    // 피해 후 체력을 읽습니다.
    const float HealthAfter = IsValid(Combat) ? Combat->CurrentHealth : 0.f;
    // 최대 체력을 읽습니다.
    const float MaxHealth = IsValid(Combat) ? Combat->MaxHealth : 0.f;
    // 요청 피해량, 실제 체력 변화, 파괴 여부를 기록합니다(공격자 정보는 현재 피해 인터페이스에 없음).
    UE_LOG(LogEnemyCombat, Log, TEXT("[PlayerShip] Damaged amount=%.1f health=%.1f -> %.1f / %.1f destroyed=%d ship=%s"), DamageAmount, HealthBefore, HealthAfter, MaxHealth, IsShipDestroyed() ? 1 : 0, *GetName());
// 피해 기록을 마칩니다.
}

// 파괴된 플레이어 배의 조준과 통 안내를 즉시 정리합니다.
void APlayerShipPawn::OnShipDisabled()
// 틱을 중단한 프레임에도 남아 있는 표시를 제거합니다.
{
    // 부모의 추가 정리 지점을 실행합니다.
    Super::OnShipDisabled();
    // 플레이어 함선 격침을 패배로 확정하고(적과 동시 격침도 패배) 지연 후 결과 화면을 띄웁니다.
    if (UNavalCombatSubsystem* NavalCombat = GetWorld() ? GetWorld()->GetSubsystem<UNavalCombatSubsystem>() : nullptr)
    // 패배 통보를 시작합니다.
    {
        // 결과 화면 위젯 클래스와 지연 시간을 함께 전달합니다.
        NavalCombat->NotifyPlayerShipDestroyed(this, DefeatWidgetClass, DefeatScreenDelay);
    // 패배 통보를 마칩니다.
    }
    // 조준 종료 알림이 필요한 상태였는지 보관합니다.
    const bool bWasAiming = bIsAiming;
    // 새 조준 상태를 먼저 차단합니다.
    bIsAiming = false;
    // 이전 조준의 좌우 보정을 비웁니다.
    AimYawOffset = 0.f;
    // 이전 조준의 상하 보정을 비웁니다.
    AimPitchOffset = 0.f;
    // 조준 궤적과 예측 상태를 제거합니다.
    HideAimTrajectory();
    // 조준 중 숨긴 선체 구성 요소를 다시 표시합니다.
    SetAimObstructionHidden(false);
    // 통 안내를 비우고 파괴된 배에서 회수하지 못하게 합니다.
    SetBarrelTarget(nullptr);
    // 틱이 멈춘 파괴 상태에서도 항해 환경음이 남지 않게 페이드 아웃합니다.
    StopShipAmbientAudio();
    // 통 안내 콜백에서 액터를 제거하지 않았고 조준 중이었을 때만 종료를 알립니다.
    if (bWasAiming && IsValid(this) && !IsActorBeingDestroyed())
    // 기존 조준 표시를 종료합니다.
    {
        // 블루프린트는 이후 파괴 이벤트에서 필요한 연출을 이어갈 수 있습니다.
        OnAimStateChanged(false);
    // 조준 종료 알림을 마칩니다.
    }
// 함수 처리를 마칩니다.
}

// 고정된 조준 현측 또는 현재 시선 쪽의 함포를 발사하는 처리 함수를 정의합니다.
void APlayerShipPawn::FireAimedCannon()
// 시작 블록: 고정된 조준 현측 또는 현재 시선 쪽의 함포를 발사하는 처리 함수를 정의합니다.
{
    // 조준 중이면 시작 시점에 고정한 쪽으로, 아니면 실시간 카메라 방향으로 판별
    const bool bRight = bIsAiming ? bAimingRightSide : IsCameraOnRightSide();

    // 마우스 조정값으로 만든 함포 조준 회전을 계산해 보관합니다.
    const FRotator AimOffset(AimPitchOffset, AimYawOffset, 0.f);

    // 우현으로 선택된 경우 우현 함포 발사 경로를 사용합니다.
    if (bRight)
    // 시작 블록: 우현으로 선택된 경우 우현 함포 발사 경로를 사용합니다.
    {
        // 재장전 상태를 확인하여 우현 함포를 발사하는 처리를 호출합니다.
        FireCannonRight(AimOffset);
    // 종료 블록: 우현으로 선택된 경우 우현 함포 발사 경로를 사용합니다.
    }
    // 고정된 조준 현측 또는 현재 시선 쪽의 함포를 발사하는 처리에서 앞 조건이 성립하지 않는 경우를 처리합니다.
    else
    // 시작 블록: 고정된 조준 현측 또는 현재 시선 쪽의 함포를 발사하는 처리에서 앞 조건이 성립하지 않는 경우를 처리합니다.
    {
        // 재장전 상태를 확인하여 좌현 함포를 발사하는 처리를 호출합니다.
        FireCannonLeft(AimOffset);
    // 종료 블록: 고정된 조준 현측 또는 현재 시선 쪽의 함포를 발사하는 처리에서 앞 조건이 성립하지 않는 경우를 처리합니다.
    }
// 종료 블록: 고정된 조준 현측 또는 현재 시선 쪽의 함포를 발사하는 처리 함수를 정의합니다.
}


// 배 옆 수영 중인 캐릭터가 안전하게 탑승할 수 있는지 검사하는 처리 함수를 정의합니다.
bool APlayerShipPawn::CanBoardFromWater(const APlayerCharacter* Player) const
// 시작 블록: 배 옆 수영 중인 캐릭터가 안전하게 탑승할 수 있는지 검사하는 처리 함수를 정의합니다.
{
    // 캐릭터가 유효하고 수영 중인지 수면 탑승 조건 검사를 시작합니다.
    if (!IsValid(Player) || !Player->GetCharacterMovement()->IsSwimming()
        // 수면 탑승 박스가 없거나 질의 충돌이 꺼져 있는 경우도 거절 조건에 포함합니다.
        || !WaterBoardingArea || !WaterBoardingArea->IsQueryCollisionEnabled()
        // 이미 탑승자나 컨트롤러가 있거나 선체가 없는 경우를 거절합니다.
        || IsValid(BoardedPlayer) || GetController() || !HullMesh
        // 선체 질의 충돌 또는 월드가 없는 경우까지 포함해 수면 탑승을 거절합니다.
        || !HullMesh->IsQueryCollisionEnabled() || !GetWorld()) return false;

    // 항구 복귀·레벨 정보를 확인할 게임 인스턴스를 계산해 보관합니다.
    const UStarizonGameInstance* GI = GetWorld()->GetGameInstance<UStarizonGameInstance>();
    // 저장된 항구 복귀 배치가 진행 중이면 승선이나 통 회수를 허용하지 않습니다.
    if (GI && GI->IsPortRestorePending()) return false;
    // 탑승·하선 안전 검사용 캐릭터 캡슐을 계산해 보관합니다.
    const UCapsuleComponent* Capsule = Player->GetCapsuleComponent();
    // 플레이어 캡슐이 배 옆 수면 탑승 박스와 실제로 겹치는지 검사합니다.
    if (!WaterBoardingArea->OverlapComponent(Player->GetActorLocation(), FQuat::Identity,
        // 실제 캐릭터 크기의 캡슐로 수면 탑승 범위와 겹치는지 검사합니다.
        FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(), Capsule->GetScaledCapsuleHalfHeight())))
        // MakeCapsule의 조건을 만족하지 못했음을 반환합니다.
        return false;

    // 수영 중인 캐릭터와 배 사이의 부두·지형·다른 액터를 뚫고 승선하지 못하게 합니다.
    const FVector Deck = DisembarkPoint ? DisembarkPoint->GetComponentLocation() : GetActorLocation();
    // 캐릭터 또는 포탄 등 자신을 제외하는 공간 질의 설정을 계산해 보관합니다.
    FCollisionQueryParams Query(SCENE_QUERY_STAT(WaterBoardingSight), false, Player);
    // 공간 추적에서 반환할 충돌 정보를 보관할 변수를 선언합니다.
    FHitResult Hit;
    // 수영 중인 캐릭터에서 갑판까지의 진입 경로가 막혔는지 추적합니다.
    const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, Player->GetActorLocation(),
        // 갑판 발 위치에서 캡슐 반높이만큼 올린 중심을 시야 추적 종점으로 사용합니다.
        Deck + FVector::UpVector * Capsule->GetScaledCapsuleHalfHeight(),
        // 캐릭터의 충돌 객체 유형과 자신 제외 설정으로 추적합니다.
        Capsule->GetCollisionObjectType(), Query,
        // 캐릭터 캡슐의 실제 충돌 반응을 탑승 경로 검사에 적용합니다.
        FCollisionResponseParams(Capsule->GetCollisionResponseToChannels()));
    // 경로가 막히지 않았거나 처음 닿은 대상이 이 배이면 탑승 접근을 허용합니다.
    return !bBlocked || Hit.GetActor() == this;
// 종료 블록: 배 옆 수영 중인 캐릭터가 안전하게 탑승할 수 있는지 검사하는 처리 함수를 정의합니다.
}

// 캐릭터 캡슐로 보행 가능하고 비어 있는 갑판 위치를 찾는 처리 함수를 정의합니다.
bool APlayerShipPawn::FindSafeDeckLocation(APlayerCharacter* Player, const FVector& DesiredFeet,
    // 안전 위치·갑판 충돌·실패 이유를 출력 참조로 받는 갑판 검사 매개변수를 완성합니다.
    FVector& OutLocation, FHitResult& OutDeckHit, FString& OutFailReason) const
// 시작 블록: 안전 위치·갑판 충돌·실패 이유를 출력 참조로 받는 갑판 검사 매개변수를 완성합니다.
{
    // 캐릭터나 월드가 유효하지 않으면 안전한 갑판 검사에 실패합니다.
    if (!IsValid(Player) || !GetWorld()) return false;
    // 탑승·하선 안전 검사용 캐릭터 캡슐을 계산해 보관합니다.
    UCapsuleComponent* Capsule = Player->GetCapsuleComponent();
    // 포탄 예측 또는 캐릭터 이동에 사용할 이동 컴포넌트를 계산해 보관합니다.
    UCharacterMovementComponent* Movement = Player->GetCharacterMovement();
    // 캐릭터 캡슐의 스케일 반영 반높이를 계산해 보관합니다.
    const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
    // 캐릭터 크기를 반영한 충돌 질의 캡슐을 계산해 보관합니다.
    const FCollisionShape Shape = FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(), HalfHeight);
    // 실제 충돌 컴포넌트와 같은 채널 반응 설정을 계산해 보관합니다.
    const FCollisionResponseParams Responses(Capsule->GetCollisionResponseToChannels());
    // 캐릭터 또는 포탄 등 자신을 제외하는 공간 질의 설정을 계산해 보관합니다.
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ShipDisembark), false, Player);
    // 원하는 발 위치에서 계산한 캡슐 중심을 계산해 보관합니다.
    const FVector Center = DesiredFeet + FVector::UpVector * HalfHeight;
    // 캡슐 하향 추적으로 갑판을 찾았는지 여부를 계산해 보관합니다.
    const bool bFoundDeck = GetWorld()->SweepSingleByChannel(OutDeckHit,
        // 목표 캡슐 중심의 위 100cm에서 아래 200cm까지 갑판을 찾습니다.
        Center + FVector::UpVector * 100.f, Center - FVector::UpVector * 200.f,
        // 회전 없는 캐릭터 캡슐과 실제 채널 반응으로 갑판을 스윕합니다.
        FQuat::Identity, Capsule->GetCollisionObjectType(), Shape, Query, Responses);
    // 갑판을 찾지 못했거나 시작부터 끼었거나 이 배가 아닌 곳에 닿았는지 검사합니다.
    if (!bFoundDeck || OutDeckHit.bStartPenetrating || OutDeckHit.GetActor() != this
        // 이동 컴포넌트 기준으로 보행할 수 없는 경사면도 하선 실패로 처리합니다.
        || !Movement->IsWalkable(OutDeckHit))
    // 시작 블록: 이동 컴포넌트 기준으로 보행할 수 없는 경사면도 하선 실패로 처리합니다.
    {
        // 안전한 갑판 충돌을 찾지 못한 이유를 사용자 안내 문구로 저장합니다.
        OutFailReason = TEXT("갑판의 안전한 하선 위치를 찾지 못했습니다. DisembarkPoint와 갑판 충돌을 확인하세요.");
        // 캐릭터 캡슐로 보행 가능하고 비어 있는 갑판 위치를 찾는 처리의 조건을 만족하지 못했음을 반환합니다.
        return false;
    // 종료 블록: 이동 컴포넌트 기준으로 보행할 수 없는 경사면도 하선 실패로 처리합니다.
    }
    // 찾은 갑판 충돌 중심보다 2.5cm 높여 접촉 오차를 피할 하선 위치를 정합니다.
    OutLocation = OutDeckHit.Location + FVector::UpVector * 2.5f;
    // 최종 하선 캡슐 위치가 다른 장애물과 막히는 겹침을 만드는지 검사합니다.
    if (GetWorld()->OverlapBlockingTestByChannel(OutLocation, FQuat::Identity,
        // 캐릭터 캡슐 형상과 실제 채널 반응으로 하선 위치의 장애물을 검사합니다.
        Capsule->GetCollisionObjectType(), Shape, Query, Responses))
    // 시작 블록: 캐릭터 캡슐 형상과 실제 채널 반응으로 하선 위치의 장애물을 검사합니다.
    {
        // 하선 지점이 장애물과 겹치는 이유를 사용자 안내 문구로 저장합니다.
        OutFailReason = TEXT("하선 위치에 장애물이 있습니다. 갑판 복귀 지점을 조정하세요.");
        // 캐릭터 캡슐로 보행 가능하고 비어 있는 갑판 위치를 찾는 처리의 조건을 만족하지 못했음을 반환합니다.
        return false;
    // 종료 블록: 캐릭터 캡슐 형상과 실제 채널 반응으로 하선 위치의 장애물을 검사합니다.
    }
    // 캐릭터 캡슐로 보행 가능하고 비어 있는 갑판 위치를 찾는 처리의 모든 검사를 통과했음을 반환합니다.
    return true;
// 종료 블록: 안전 위치·갑판 충돌·실패 이유를 출력 참조로 받는 갑판 검사 매개변수를 완성합니다.
}

// 캐릭터 상태를 보관하고 배로 조종권을 전환하는 처리 함수를 정의합니다.
void APlayerShipPawn::BoardShip(APlayerCharacter* BoardingPlayer)
// 시작 블록: 캐릭터 상태를 보관하고 배로 조종권을 전환하는 처리 함수를 정의합니다.
{
    // 파괴된 배에서는 조준·회수·승하선 요청을 실행하지 않습니다.
    if (IsShipDestroyed())
    // 파괴된 함선의 요청을 처리합니다.
    {
        // 추가 동작을 차단합니다.
        return;
    // 파괴 상태 검사를 마칩니다.
    }

    // 유효한 승선 요청인지와 기존 탑승자·조종자가 없는지 확인합니다.
    if (!IsValid(BoardingPlayer) || IsValid(BoardedPlayer) || GetController()
        // 선체가 없거나 질의 충돌이 없는 경우도 승선 거절 조건에 포함합니다.
        || !HullMesh || !HullMesh->IsQueryCollisionEnabled())
    // 시작 블록: 선체가 없거나 질의 충돌이 없는 경우도 승선 거절 조건에 포함합니다.
    {
        // 승선 검사 또는 조종권 전환 결과를 로그에 남깁니다.
        UE_LOG(LogTemp, Warning, TEXT("[ShipBoard] Rejected player=%s boarded=%s"),
            // 승선 요청자와 기존 탑승자의 이름을 로그 인수로 전달합니다.
            *GetNameSafe(BoardingPlayer), *GetNameSafe(BoardedPlayer));
        // 이미 누가 타고 있으면 무시
        return;
    // 종료 블록: 선체가 없거나 질의 충돌이 없는 경우도 승선 거절 조건에 포함합니다.
    }

    // 승선 요청 캐릭터를 조종하는 플레이어 컨트롤러를 계산해 보관합니다.
    APlayerController* BoardingController = Cast<APlayerController>(BoardingPlayer->GetController());
    // 승선 요청 캐릭터에 플레이어 컨트롤러가 없는 경우를 검사합니다.
    if (!BoardingController)
    // 시작 블록: 승선 요청 캐릭터에 플레이어 컨트롤러가 없는 경우를 검사합니다.
    {
        // 승선 검사 또는 조종권 전환 결과를 로그에 남깁니다.
        UE_LOG(LogTemp, Warning, TEXT("[ShipBoard] No PlayerController on %s"), *GetNameSafe(BoardingPlayer));
        // 캐릭터 상태를 보관하고 배로 조종권을 전환하는 처리를 이 지점에서 종료합니다.
        return;
    // 종료 블록: 승선 요청 캐릭터에 플레이어 컨트롤러가 없는 경우를 검사합니다.
    }
    // 승선 요청 캐릭터의 이동 컴포넌트를 계산해 보관합니다.
    UCharacterMovementComponent* BoardingMovement = BoardingPlayer->GetCharacterMovement();
    // 승선 요청 당시 수영 중인지 여부를 계산해 보관합니다.
    const bool bFromWater = BoardingMovement->IsSwimming();
    // 캐릭터 캡슐의 스케일 반영 반높이를 계산해 보관합니다.
    const float HalfHeight = BoardingPlayer->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    // 승선 위치를 기억할 캐릭터의 발 좌표를 계산해 보관합니다.
    FVector Feet = BoardingPlayer->GetActorLocation() - FVector::UpVector * HalfHeight;
    // 수영 상태에서 승선했으면 접근 범위와 복귀 갑판을 추가 검증합니다.
    if (bFromWater)
    // 시작 블록: 수영 상태에서 승선했으면 접근 범위와 복귀 갑판을 추가 검증합니다.
    {
        // 배 옆 수면 탑승 조건을 통과하지 못하면 승선을 중단합니다.
        if (!CanBoardFromWater(BoardingPlayer))
        // 시작 블록: 배 옆 수면 탑승 조건을 통과하지 못하면 승선을 중단합니다.
        {
            // 승선·하선 또는 통 회수 실패 이유를 해당 플레이어에게 화면 메시지로 알립니다.
            BoardingController->ClientMessage(TEXT("배 옆 탑승 범위 안에서 다시 시도하세요."));
            // 캐릭터 상태를 보관하고 배로 조종권을 전환하는 처리를 이 지점에서 종료합니다.
            return;
        // 종료 블록: 배 옆 수면 탑승 조건을 통과하지 못하면 승선을 중단합니다.
        }
        // 수면 탑승 후 복귀할 수 있는 검증된 갑판 캡슐 위치를 보관할 변수를 선언합니다.
        FVector SafeDeckLocation;
        // 보행 가능한 갑판 충돌 결과를 보관할 변수를 선언합니다.
        FHitResult DeckHit;
        // 승하선 실패 이유를 전달할 문구를 계산해 보관합니다.
        FString FailReason = TEXT("배의 DisembarkPoint를 안전한 갑판 위에 배치하세요.");
        // 갑판 마커가 없거나 안전한 복귀 위치를 찾지 못하면 수면 탑승을 거절합니다.
        if (!DisembarkPoint || !FindSafeDeckLocation(BoardingPlayer,
            // 지정 갑판 마커에서 안전한 캡슐 위치와 충돌 결과 또는 실패 이유를 구합니다.
            DisembarkPoint->GetComponentLocation(), SafeDeckLocation, DeckHit, FailReason))
        // 시작 블록: 지정 갑판 마커에서 안전한 캡슐 위치와 충돌 결과 또는 실패 이유를 구합니다.
        {
            // 승선 검사 또는 조종권 전환 결과를 로그에 남깁니다.
            UE_LOG(LogTemp, Warning, TEXT("[ShipBoard] Water boarding rejected ship=%s reason=%s"),
                // 함선 이름과 승선 거절 이유를 로그 인수로 전달합니다.
                *GetName(), *FailReason);
            // 승선·하선 또는 통 회수 실패 이유를 해당 플레이어에게 화면 메시지로 알립니다.
            BoardingController->ClientMessage(FailReason);
            // 캐릭터 상태를 보관하고 배로 조종권을 전환하는 처리를 이 지점에서 종료합니다.
            return;
        // 종료 블록: 지정 갑판 마커에서 안전한 캡슐 위치와 충돌 결과 또는 실패 이유를 구합니다.
        }
        // 승선 위치를 기억할 캐릭터의 발 좌표를 계산해 보관합니다.
        Feet = SafeDeckLocation - FVector::UpVector * HalfHeight;
    // 종료 블록: 수영 상태에서 승선했으면 접근 범위와 복귀 갑판을 추가 검증합니다.
    }

    // 조종권 전환 실패 시 복구할 이전 이동 모드를 계산해 보관합니다.
    const EMovementMode PreviousMode = BoardingMovement->MovementMode;
    // 실패 시 복구할 사용자 이동 모드를 계산해 보관합니다.
    const uint8 PreviousCustomMode = BoardingMovement->CustomMovementMode;
    // 실패 시 다시 연결할 캐릭터 이동 기반 컴포넌트를 계산해 보관합니다.
    UPrimitiveComponent* PreviousBase = BoardingPlayer->GetMovementBase();
    // 실패 시 복구할 이동 기반의 본 이름을 계산해 보관합니다.
    const FName PreviousBaseBone = BoardingPlayer->GetBasedMovement().BoneName;
    // 실패 시 복원할 캐릭터의 이전 숨김 상태를 계산해 보관합니다.
    const bool bWasHidden = BoardingPlayer->IsHidden();
    // 실패 시 복원할 캐릭터의 이전 충돌 상태를 계산해 보관합니다.
    const bool bHadCollision = BoardingPlayer->GetActorEnableCollision();
    // 실패 시 복원할 캐릭터의 이전 틱 활성 상태를 계산해 보관합니다.
    const bool bWasTickEnabled = BoardingPlayer->IsActorTickEnabled();

    // 조종권을 전환할 승선 캐릭터를 함선에 기억합니다.
    BoardedPlayer = BoardingPlayer;
    // 수면에서 승선했는지 기억해 하선 시 지정 갑판을 사용하게 합니다.
    bBoardedFromWater = bFromWater;
    // 현재 발 위치를 움직이는 함선을 기준으로 한 로컬 좌표로 보관합니다.
    BoardingFeetLocal = GetActorTransform().InverseTransformPosition(Feet);
    // 승선 캐릭터의 기존 이동 속도를 즉시 멈춥니다.
    BoardingMovement->StopMovementImmediately();
    // 배 조종 중 숨겨진 캐릭터가 따로 이동하지 못하게 합니다.
    BoardingMovement->DisableMovement();
    // 승선 캐릭터와 기존 바닥의 이동 기반 연결을 해제합니다.
    BoardingPlayer->SetBase(nullptr);

    // 애니메이션 없이 숨김 처리
    BoardedPlayer->SetActorHiddenInGame(true);
    // 배 조종 중 숨긴 캐릭터가 선체와 충돌하지 않게 합니다.
    BoardedPlayer->SetActorEnableCollision(false);
    // 배 조종 중 숨긴 캐릭터의 액터 틱을 끕니다.
    BoardedPlayer->SetActorTickEnabled(false);

    // 승선 캐릭터의 플레이어 컨트롤러를 얻어 조종권 전환을 시도합니다.
    if (APlayerController* PC = Cast<APlayerController>(BoardedPlayer->GetController()))
    // 시작 블록: 승선 캐릭터의 플레이어 컨트롤러를 얻어 조종권 전환을 시도합니다.
    {
        // 이 시점에 SetupPlayerInputComponent가 다시 호출되며 ShipMappingContext가 추가됨
        PC->Possess(this);
        // 조종권이 실제로 이 배에 연결되었을 때만 초기 시점을 맞춥니다.
        if (PC->GetPawn() == this)
        // 시작 블록: 조종권이 실제로 이 배에 연결되었을 때만 초기 시점을 맞춥니다.
        {
            // 빙의 시 선체의 현재 피치·롤이 컨트롤 회전에 복사될 수 있습니다.
            // 승선 직후에는 선미 뒤·위에서 뱃머리 방향을 내려다보게 하고(피치 0이면 암이 선체 원점 높이=수면 근처로 내려감) 이후 마우스 시점은 허용합니다.
            PC->SetControlRotation(FRotator(FMath::Clamp(BoardingCameraPitch, ShipCameraPitchMin, ShipCameraPitchMax), GetActorRotation().Yaw, 0.f));
            // 탑승 직후 자동 복귀가 바로 시작되지 않도록 입력 시각을 지금으로 둡니다.
            LastLookInputTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
        // 종료 블록: 조종권이 실제로 이 배에 연결되었을 때만 초기 시점을 맞춥니다.
        }
        // 배로 조종권이 실제 전환되었는지 여부를 계산해 보관합니다.
        const bool bPossessed = PC->GetPawn() == this;
        // 승선 검사 또는 조종권 전환 결과를 로그에 남깁니다.
        UE_LOG(LogTemp, Log, TEXT("[ShipBoard] Possess result=%s pawn=%s fromWater=%s"),
            // 빙의 성공 여부와 실제 조종 중인 폰 이름을 로그로 전달합니다.
            bPossessed ? TEXT("Success") : TEXT("Failed"), *GetNameSafe(PC->GetPawn()),
            // 수면에서 승선했는지 여부를 로그로 전달합니다.
            bFromWater ? TEXT("true") : TEXT("false"));
        // 조종권 전환에 실패했으면 캐릭터 상태를 승선 전으로 되돌립니다.
        if (!bPossessed)
        // 시작 블록: 조종권 전환에 실패했으면 캐릭터 상태를 승선 전으로 되돌립니다.
        {
            // 조종권 전환 실패 시 승선 전 숨김 상태를 복원합니다.
            BoardingPlayer->SetActorHiddenInGame(bWasHidden);
            // 조종권 전환 실패 시 승선 전 충돌 상태를 복원합니다.
            BoardingPlayer->SetActorEnableCollision(bHadCollision);
            // 조종권 전환 실패 시 승선 전 틱 상태를 복원합니다.
            BoardingPlayer->SetActorTickEnabled(bWasTickEnabled);
            // 실패 시 일반 이동 모드와 사용자 이동 모드를 함께 복원합니다.
            BoardingMovement->SetMovementMode(PreviousMode, PreviousCustomMode);
            // 실패 시 기존 이동 기반 컴포넌트와 본 연결을 복원합니다.
            BoardingPlayer->SetBase(PreviousBase, PreviousBaseBone);
            // 함선이 기억하는 탑승 캐릭터 참조를 해제합니다.
            BoardedPlayer = nullptr;
            // 수면 탑승 이력을 초기화합니다.
            bBoardedFromWater = false;
            // 조종권이 원래 캐릭터에 없으면 캐릭터를 다시 빙의합니다.
            if (PC->GetPawn() != BoardingPlayer) PC->Possess(BoardingPlayer);
            // 승선·하선 또는 통 회수 실패 이유를 해당 플레이어에게 화면 메시지로 알립니다.
            PC->ClientMessage(TEXT("배 조종 전환에 실패했습니다. 다시 탑승하세요."));
        // 종료 블록: 조종권 전환에 실패했으면 캐릭터 상태를 승선 전으로 되돌립니다.
        }
    // 종료 블록: 승선 캐릭터의 플레이어 컨트롤러를 얻어 조종권 전환을 시도합니다.
    }
// 종료 블록: 캐릭터 상태를 보관하고 배로 조종권을 전환하는 처리 함수를 정의합니다.
}

// 안전한 갑판 위치로 캐릭터와 조종권을 복귀시키는 처리 함수를 정의합니다.
void APlayerShipPawn::ExitShip()
// 시작 블록: 안전한 갑판 위치로 캐릭터와 조종권을 복귀시키는 처리 함수를 정의합니다.
{
    // 파괴된 배에서는 조준·회수·승하선 요청을 실행하지 않습니다.
    if (IsShipDestroyed())
    // 파괴된 함선의 요청을 처리합니다.
    {
        // 추가 동작을 차단합니다.
        return;
    // 파괴 상태 검사를 마칩니다.
    }

    // 적 함선과 교전·추격 중이면 하선을 막습니다(통 회수는 이 함수 앞에서 계속 허용).
    if (const UNavalCombatSubsystem* NavalCombat = GetWorld() ? GetWorld()->GetSubsystem<UNavalCombatSubsystem>() : nullptr; NavalCombat && NavalCombat->IsPlayerInCombat())
    // 전투 중 하선 요청을 처리합니다.
    {
        // 조종 중인 플레이어에게 이유를 알립니다.
        if (APlayerController* CombatPC = Cast<APlayerController>(GetController()))
        // 안내를 시작합니다.
        {
            // 화면 메시지로 전투 중임을 알립니다.
            CombatPC->ClientMessage(TEXT("전투 중에는 하선할 수 없습니다."));
        // 안내를 마칩니다.
        }
        // 차단 사실을 로그에 남깁니다.
        UE_LOG(LogEnemyCombat, Log, TEXT("[PlayerShip] Exit blocked: in combat ship=%s"), *GetName());
        // 하선하지 않습니다.
        return;
    // 전투 중 하선 차단을 마칩니다.
    }

    // 유효한 탑승 캐릭터가 없으면 하선 처리를 시작하지 않습니다.
    if (!IsValid(BoardedPlayer))
    // 시작 블록: 유효한 탑승 캐릭터가 없으면 하선 처리를 시작하지 않습니다.
    {
        // 안전한 갑판 위치로 캐릭터와 조종권을 복귀시키는 처리를 이 지점에서 종료합니다.
        return;
    // 종료 블록: 유효한 탑승 캐릭터가 없으면 하선 처리를 시작하지 않습니다.
    }

    // 현재 함선을 조종하는 플레이어 컨트롤러를 얻습니다.
    APlayerController* PC = Cast<APlayerController>(GetController());
    // 플레이어 컨트롤러나 월드가 없으면 하선을 중단합니다.
    if (!PC || !GetWorld()) return;

    // 움직이는 배 기준 승선 위치 또는 블루프린트의 지정 갑판 마커로 복귀합니다.
    const FVector DesiredFeet = (bUseCustomDisembarkPoint || bBoardedFromWater) && DisembarkPoint
        // 지정 하선 또는 수면 탑승이면 갑판 마커의 발 위치를 선택합니다.
        ? DisembarkPoint->GetComponentLocation()
        // 그 외에는 승선 시 기억한 발 위치를 현재 배 위치로 변환합니다.
        : GetActorTransform().TransformPosition(BoardingFeetLocal);
    // 포탄 예측 또는 캐릭터 이동에 사용할 이동 컴포넌트를 계산해 보관합니다.
    UCharacterMovementComponent* Movement = BoardedPlayer->GetCharacterMovement();
    // 보행 가능한 갑판 충돌 결과를 보관할 변수를 선언합니다.
    FHitResult DeckHit;
    // 안전 검사가 완료된 캐릭터 하선 위치를 보관할 변수를 선언합니다.
    FVector ExitLocation;
    // 승하선 실패 이유를 전달할 문구를 보관할 변수를 선언합니다.
    FString FailReason;
    // 선택한 발 위치에서 안전한 하선 캡슐 위치를 찾지 못했는지 검사합니다.
    if (!FindSafeDeckLocation(BoardedPlayer, DesiredFeet, ExitLocation, DeckHit, FailReason))
    // 시작 블록: 선택한 발 위치에서 안전한 하선 캡슐 위치를 찾지 못했는지 검사합니다.
    {
        // 승선·하선 또는 통 회수 실패 이유를 해당 플레이어에게 화면 메시지로 알립니다.
        PC->ClientMessage(FailReason);
        // 안전한 갑판 위치로 캐릭터와 조종권을 복귀시키는 처리를 이 지점에서 종료합니다.
        return;
    // 종료 블록: 선택한 발 위치에서 안전한 하선 캡슐 위치를 찾지 못했는지 검사합니다.
    }
    // 하선 후 캐릭터와 시점이 향할 수평 각도를 계산해 보관합니다.
    const float ExitYaw = (bUseCustomDisembarkPoint || bBoardedFromWater) && DisembarkPoint
        // 지정 마커를 쓰면 그 방향을, 아니면 현재 선수 방향을 하선 시선으로 사용합니다.
        ? DisembarkPoint->GetComponentRotation().Yaw : GetActorRotation().Yaw;
    // 안전하게 검증된 갑판 위치와 수평 회전으로 캐릭터를 옮깁니다.
    BoardedPlayer->SetActorLocationAndRotation(ExitLocation, FRotator(0.f, ExitYaw, 0.f),
        // 별도 스윕 없이 검증된 위치로 물리 순간이동합니다.
        false, nullptr, ETeleportType::TeleportPhysics);

    // 하선한 플레이어 캐릭터를 다시 표시합니다.
    BoardedPlayer->SetActorHiddenInGame(false);
    // 하선한 플레이어 캐릭터의 충돌을 다시 켭니다.
    BoardedPlayer->SetActorEnableCollision(true);
    // 하선한 플레이어 캐릭터의 액터 틱을 다시 켭니다.
    BoardedPlayer->SetActorTickEnabled(true);
    // 하선 배치 직후 캐릭터의 이전 속도를 지웁니다.
    Movement->StopMovementImmediately();
    // 갑판 위 캐릭터를 보행 모드로 전환합니다.
    Movement->SetMovementMode(MOVE_Walking);
    // 이동 컴포넌트에 방금 위치를 순간이동했음을 알립니다.
    Movement->bJustTeleported = true;
    // 캐릭터가 움직이는 갑판을 따라가도록 검사된 바닥을 이동 기반으로 연결합니다.
    BoardedPlayer->SetBase(DeckHit.GetComponent(), DeckHit.BoneName);

    // 컨트롤러가 있을 때 배 입력을 제거하고 캐릭터 조종을 복구합니다.
    if (PC)
    // 시작 블록: 컨트롤러가 있을 때 배 입력을 제거하고 캐릭터 조종을 복구합니다.
    {
        // 현재 플레이어의 강화 입력 서브시스템이 있어 매핑을 변경할 수 있는지 확인합니다.
        if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
        // 시작 블록: 현재 플레이어의 강화 입력 서브시스템이 있어 매핑을 변경할 수 있는지 확인합니다.
        {
            // 하선하면서 배 조작 입력 매핑을 제거합니다.
            Subsystem->RemoveMappingContext(ShipMappingContext);
        // 종료 블록: 현재 플레이어의 강화 입력 서브시스템이 있어 매핑을 변경할 수 있는지 확인합니다.
        }

        // 플레이어 조종권을 함선에서 원래 캐릭터로 돌려줍니다.
        PC->Possess(BoardedPlayer);
        // 하선 방향을 바라보도록 컨트롤러 시점을 수평으로 맞춥니다.
        PC->SetControlRotation(FRotator(0.f, ExitYaw, 0.f));
    // 종료 블록: 컨트롤러가 있을 때 배 입력을 제거하고 캐릭터 조종을 복구합니다.
    }

    // 함선이 기억하는 탑승 캐릭터 참조를 해제합니다.
    BoardedPlayer = nullptr;
    // 수면 탑승 이력을 초기화합니다.
    bBoardedFromWater = false;
// 종료 블록: 안전한 갑판 위치로 캐릭터와 조종권을 복귀시키는 처리 함수를 정의합니다.
}

// 한 번의 돛 입력으로 전개 목표를 한 단계 바꾸는 처리 함수를 정의합니다.
void APlayerShipPawn::HandleSailInput(const FInputActionValue& Value)
// 시작 블록: 한 번의 돛 입력으로 전개 목표를 한 단계 바꾸는 처리 함수를 정의합니다.
{
    // W=+1, S=-1
    // 함포 방향과 마우스 조준 보정을 합친 발사 방향을 계산해 보관합니다.
    const float Direction = Value.Get<float>();
    // 끝 단계에서 더 누른 입력이나 파괴 후 입력을 구분하려고 변경 전 목표를 보관합니다.
    const float PreviousTargetSailPower = TargetSailPower;
    // 돛 출력 목표를 허용 범위 안으로 지정하는 처리를 호출합니다.
    SetSailPower(TargetSailPower + Direction * SailStepSize);
    // 돛 단계가 바뀌었는데 BP 슬롯이 비어 있으면 기본 경로에서 한 번 불러옵니다.
    if (!SailFlapSound && !FMath::IsNearlyEqual(PreviousTargetSailPower, TargetSailPower))
    {
        // 같은 이름으로 임포트한 돛 펄럭임 원샷을 찾습니다.
        SailFlapSound = LoadDefaultShipSound(TEXT("/Game/_Main/10_SFX/Ambient/SFX_SailFlap.SFX_SailFlap"));
    }
    // 돛 단계가 실제로 바뀐 경우에만 펄럭임 소리를 한 번 재생합니다.
    if (SailFlapSound && !FMath::IsNearlyEqual(PreviousTargetSailPower, TargetSailPower))
    {
        // 조종자에게 들리는 조작 반응음이므로 2D로 재생합니다.
        UGameplayStatics::PlaySound2D(this, SailFlapSound, SailFlapVolume);
    }
// 종료 블록: 한 번의 돛 입력으로 전개 목표를 한 단계 바꾸는 처리 함수를 정의합니다.
}

// 조종 여부에 맞춰 환경음을 시작·정지하고 속도에 따라 볼륨을 갱신하는 처리 함수를 정의합니다.
void APlayerShipPawn::UpdateShipAmbientAudio(float DeltaTime)
{
    // 플레이어가 이 배를 조종 중일 때만 환경음을 재생합니다.
    const bool bShouldPlay = IsPlayerControlled();
    // 조종이 끝났으면 재생 중인 환경음을 멈춥니다.
    if (!bShouldPlay)
    {
        // 이미 멈춘 상태면 아무것도 하지 않습니다.
        StopShipAmbientAudio();
        // 갱신을 마칩니다.
        return;
    }

    // 조종을 막 시작했으면 두 루프를 페이드 인으로 시작합니다.
    if (!bShipAmbientPlaying)
    {
        // 재생 상태로 표시해 다음 틱부터 볼륨만 갱신합니다.
        bShipAmbientPlaying = true;
        // BP 슬롯이 비어 있으면 파도·바람 루프를 기본 경로에서 한 번 불러옵니다.
        if (!OceanWavesSound)
        {
            // 같은 이름으로 임포트한 파도·바람 루프를 찾습니다.
            OceanWavesSound = LoadDefaultShipSound(TEXT("/Game/_Main/10_SFX/Ambient/Amb_OceanWaves_Loop.Amb_OceanWaves_Loop"));
        }
        // BP 슬롯이 비어 있으면 선체 삐걱임 루프를 기본 경로에서 한 번 불러옵니다.
        if (!HullCreakSound)
        {
            // 같은 이름으로 임포트한 선체 삐걱임 루프를 찾습니다.
            HullCreakSound = LoadDefaultShipSound(TEXT("/Game/_Main/10_SFX/Ambient/Amb_HullCreak_Loop.Amb_HullCreak_Loop"));
        }
        // 사운드가 하나도 없으면 임포트 누락을 한 번만 알립니다.
        if (!OceanWavesSound && !HullCreakSound && !bWarnedMissingAmbientSound)
        {
            // 경고를 한 번만 남기도록 표시합니다.
            bWarnedMissingAmbientSound = true;
            // 기본 경로에 에셋이 없다는 안내를 기록합니다.
            UE_LOG(LogEnemyCombat, Warning, TEXT("[PlayerShip] Ambient sounds not found. Import Amb_OceanWaves_Loop / Amb_HullCreak_Loop into /Game/_Main/10_SFX/Ambient/ or assign them in the ship BP."));
        }
        // 파도·바람 루프와 선체 삐걱임 루프를 같은 방식으로 시작합니다.
        const TPair<UAudioComponent*, USoundBase*> Loops[] = { { OceanWavesAudio.Get(), OceanWavesSound.Get() }, { HullCreakAudio.Get(), HullCreakSound.Get() } };
        // 각 루프를 순서대로 처리합니다.
        for (const TPair<UAudioComponent*, USoundBase*>& Loop : Loops)
        {
            // 컴포넌트나 사운드가 없으면 그 루프만 건너뜁니다.
            if (!Loop.Key || !Loop.Value)
            {
                // 다음 루프로 넘어갑니다.
                continue;
            }
            // Looping이 꺼진 웨이브면 경고를 남깁니다.
            WarnIfSoundNotLooping(Loop.Value);
            // 재생할 사운드를 지정합니다.
            Loop.Key->SetSound(Loop.Value);
            // 끊김 없이 들어오도록 페이드 인으로 재생합니다.
            Loop.Key->FadeIn(AmbientFadeTime, 1.f);
        }
    }

    // 현재 속도를 최고 속도 대비 0~1 비율로 구합니다.
    const float TargetSpeedAlpha = FMath::Clamp(FMath::Abs(GetForwardSpeed()) / FMath::Max(GetMaxSpeed(), 1.f), 0.f, 1.f);
    // 급가속 때 볼륨이 튀지 않도록 천천히 따라갑니다.
    AmbientSpeedAlpha = FMath::FInterpTo(AmbientSpeedAlpha, TargetSpeedAlpha, DeltaTime, 1.5f);
    // 파도 컴포넌트가 있으면 속도에 맞춘 볼륨을 적용합니다.
    if (OceanWavesAudio)
    {
        // 정지~최고 속도 사이 파도 볼륨을 보간해 적용합니다.
        OceanWavesAudio->SetVolumeMultiplier(FMath::Lerp(OceanWavesVolumeMin, OceanWavesVolumeMax, AmbientSpeedAlpha));
    }
    // 선체 컴포넌트가 있으면 속도에 맞춘 볼륨을 적용합니다.
    if (HullCreakAudio)
    {
        // 정지~최고 속도 사이 선체 삐걱임 볼륨을 보간해 적용합니다.
        HullCreakAudio->SetVolumeMultiplier(FMath::Lerp(HullCreakVolumeMin, HullCreakVolumeMax, AmbientSpeedAlpha));
    }
}

// 환경음 두 개를 페이드 아웃으로 멈추는 처리 함수를 정의합니다.
void APlayerShipPawn::StopShipAmbientAudio()
{
    // 재생 중이 아니면 중복 페이드를 하지 않습니다.
    if (!bShipAmbientPlaying)
    {
        // 처리를 마칩니다.
        return;
    }
    // 정지 상태로 표시합니다.
    bShipAmbientPlaying = false;
    // 파도 루프가 재생 중이면 페이드 아웃 후 멈춥니다.
    if (OceanWavesAudio && OceanWavesAudio->IsPlaying())
    {
        // 지정 시간 동안 줄인 뒤 정지합니다.
        OceanWavesAudio->FadeOut(AmbientFadeTime, 0.f);
    }
    // 선체 루프가 재생 중이면 페이드 아웃 후 멈춥니다.
    if (HullCreakAudio && HullCreakAudio->IsPlaying())
    {
        // 지정 시간 동안 줄인 뒤 정지합니다.
        HullCreakAudio->FadeOut(AmbientFadeTime, 0.f);
    }
}

// 입력 축 값을 함선 조향으로 전달하는 처리 함수를 정의합니다.
void APlayerShipPawn::HandleTurnInput(const FInputActionValue& Value)
// 시작 블록: 입력 축 값을 함선 조향으로 전달하는 처리 함수를 정의합니다.
{
    // 좌우 조향 입력을 허용 범위 안으로 지정하는 처리를 호출합니다.
    Turn(Value.Get<float>());
// 종료 블록: 입력 축 값을 함선 조향으로 전달하는 처리 함수를 정의합니다.
}

// 조준 방향을 고정하고 조준 표시를 시작하는 처리 함수를 정의합니다.
void APlayerShipPawn::HandleAimStarted(const FInputActionValue& Value)
// 시작 블록: 조준 방향을 고정하고 조준 표시를 시작하는 처리 함수를 정의합니다.
{
    // 파괴된 배에서는 조준·회수·승하선 요청을 실행하지 않습니다.
    if (IsShipDestroyed())
    // 파괴된 함선의 요청을 처리합니다.
    {
        // 추가 동작을 차단합니다.
        return;
    // 파괴 상태 검사를 마칩니다.
    }

    // 다음 조준 표시에서 즉시 탄도를 다시 예측하도록 시점을 초기화합니다.
    NextTrajectoryUpdateTime = 0.f;
    // 조준 모드를 활성화합니다.
    bIsAiming = true;
    // 조준 시작 시점의 카메라 방향으로 발사 쪽 고정
    bAimingRightSide = IsCameraOnRightSide();
    // 좌우 조준 각도 보정값을 계산해 보관합니다.
    AimYawOffset = 0.f;
    // 상하 조준 각도 보정값을 계산해 보관합니다.
    AimPitchOffset = 0.f;
    // HideOnAim 태그가 있는 구성 요소의 표시를 전환하는 처리를 호출합니다.
    SetAimObstructionHidden(true);
    // 조준 시작·종료를 블루프린트 UI에 알리는 이벤트를 호출합니다.
    OnAimStateChanged(true);
// 종료 블록: 조준 방향을 고정하고 조준 표시를 시작하는 처리 함수를 정의합니다.
}

// 조준 상태를 해제하고 가려 둔 선체 요소를 복원하는 처리 함수를 정의합니다.
void APlayerShipPawn::HandleAimCompleted(const FInputActionValue& Value)
// 시작 블록: 조준 상태를 해제하고 가려 둔 선체 요소를 복원하는 처리 함수를 정의합니다.
{
    // 조준 궤적을 숨기고 예측 상태를 비우는 처리를 호출합니다.
    HideAimTrajectory();
    // 조준 모드를 해제합니다.
    bIsAiming = false;
    // 좌우 조준 각도 보정값을 계산해 보관합니다.
    AimYawOffset = 0.f;
    // 상하 조준 각도 보정값을 계산해 보관합니다.
    AimPitchOffset = 0.f;
    // HideOnAim 태그가 있는 구성 요소의 표시를 전환하는 처리를 호출합니다.
    SetAimObstructionHidden(false);
    // 조준 시작·종료를 블루프린트 UI에 알리는 이벤트를 호출합니다.
    OnAimStateChanged(false);
// 종료 블록: 조준 상태를 해제하고 가려 둔 선체 요소를 복원하는 처리 함수를 정의합니다.
}

// HideOnAim 태그가 있는 구성 요소의 표시를 전환하는 처리 함수를 정의합니다.
void APlayerShipPawn::SetAimObstructionHidden(bool bShouldHide)
// 시작 블록: HideOnAim 태그가 있는 구성 요소의 표시를 전환하는 처리 함수를 정의합니다.
{
    // 조준 가림 태그를 검사할 장면 컴포넌트 목록을 보관할 변수를 선언합니다.
    TArray<USceneComponent*> Comps;
    // 조준 시 가릴 태그를 찾기 위해 함선의 장면 컴포넌트를 모읍니다.
    GetComponents<USceneComponent>(Comps);
    // 함선의 각 장면 컴포넌트에서 조준 가림 태그를 검사합니다.
    for (USceneComponent* C : Comps)
    // 시작 블록: 함선의 각 장면 컴포넌트에서 조준 가림 태그를 검사합니다.
    {
        // 유효하고 조준 가림 태그가 있는 컴포넌트만 표시 상태를 바꿉니다.
        if (C && C->ComponentHasTag(TEXT("HideOnAim")))
        // 시작 블록: 유효하고 조준 가림 태그가 있는 컴포넌트만 표시 상태를 바꿉니다.
        {
            // 자식 구성 요소까지 표시 상태를 전파합니다.
            C->SetVisibility(!bShouldHide, true);
        // 종료 블록: 유효하고 조준 가림 태그가 있는 컴포넌트만 표시 상태를 바꿉니다.
        }
    // 종료 블록: 함선의 각 장면 컴포넌트에서 조준 가림 태그를 검사합니다.
    }
// 종료 블록: HideOnAim 태그가 있는 구성 요소의 표시를 전환하는 처리 함수를 정의합니다.
}

// 현재 닻 상태에 따라 올리기와 내리기를 전환하는 처리 함수를 정의합니다.
void APlayerShipPawn::HandleAnchorToggle(const FInputActionValue& Value)
// 시작 블록: 현재 닻 상태에 따라 올리기와 내리기를 전환하는 처리 함수를 정의합니다.
{
    // 닻이 내려가 있으면 올리고 그렇지 않으면 내립니다.
    if (bIsAnchorLowered)
    // 시작 블록: 닻이 내려가 있으면 올리고 그렇지 않으면 내립니다.
    {
        // 닻을 올리며 전진 추진을 다시 허용하는 처리를 호출합니다.
        RaiseAnchor();
    // 종료 블록: 닻이 내려가 있으면 올리고 그렇지 않으면 내립니다.
    }
    // 현재 닻 상태에 따라 올리기와 내리기를 전환하는 처리에서 앞 조건이 성립하지 않는 경우를 처리합니다.
    else
    // 시작 블록: 현재 닻 상태에 따라 올리기와 내리기를 전환하는 처리에서 앞 조건이 성립하지 않는 경우를 처리합니다.
    {
        // 닻을 내리며 전진 추진을 차단하는 처리를 호출합니다.
        DropAnchor();
    // 종료 블록: 현재 닻 상태에 따라 올리기와 내리기를 전환하는 처리에서 앞 조건이 성립하지 않는 경우를 처리합니다.
    }
// 종료 블록: 현재 닻 상태에 따라 올리기와 내리기를 전환하는 처리 함수를 정의합니다.
}

// 휠 입력 방향에 맞춰 카메라 줌을 바꾸는 처리 함수를 정의합니다.
void APlayerShipPawn::HandleZoomInput(const FInputActionValue& Value)
// 시작 블록: 휠 입력 방향에 맞춰 카메라 줌을 바꾸는 처리 함수를 정의합니다.
{
    // 확대·축소 방향을 판별할 휠 입력 값을 계산해 보관합니다.
    const float ScrollValue = Value.Get<float>();
    // 양수 휠 입력이면 카메라를 가까이 당깁니다.
    if (ScrollValue > 0.f)
    // 시작 블록: 양수 휠 입력이면 카메라를 가까이 당깁니다.
    {
        // 카메라 목표 거리를 줄이는 처리를 호출합니다.
        ZoomIn();
    // 종료 블록: 양수 휠 입력이면 카메라를 가까이 당깁니다.
    }
    // 음수 휠 입력이면 카메라를 멀리 보냅니다.
    else if (ScrollValue < 0.f)
    // 시작 블록: 음수 휠 입력이면 카메라를 멀리 보냅니다.
    {
        // 카메라 목표 거리를 늘리는 처리를 호출합니다.
        ZoomOut();
    // 종료 블록: 음수 휠 입력이면 카메라를 멀리 보냅니다.
    }
// 종료 블록: 휠 입력 방향에 맞춰 카메라 줌을 바꾸는 처리 함수를 정의합니다.
}

// 마우스 입력을 조준 각도 또는 일반 시점에 반영하는 처리 함수를 정의합니다.
void APlayerShipPawn::HandleLookInput(const FInputActionValue& Value)
// 시작 블록: 마우스 입력을 조준 각도 또는 일반 시점에 반영하는 처리 함수를 정의합니다.
{
    // 마우스 좌우·상하 시점 입력 축을 계산해 보관합니다.
    const FVector2D LookAxis = Value.Get<FVector2D>();
    // 실제 시점 입력이 있으면 자동 복귀 대기 시간을 다시 셉니다.
    if (!LookAxis.IsNearlyZero() && GetWorld())
    // 입력 시각 기록을 시작합니다.
    {
        // 마지막 입력 시각을 기록합니다.
        LastLookInputTime = GetWorld()->GetTimeSeconds();
    // 입력 시각 기록을 마칩니다.
    }

    // 조준 중이면 궤적 표시 또는 조준 각도 입력 경로를 선택합니다.
    if (bIsAiming)
    // 시작 블록: 조준 중이면 궤적 표시 또는 조준 각도 입력 경로를 선택합니다.
    {
        // 조준 각도 변화가 프레임 시간에 비례하도록 이번 프레임 간격을 읽습니다.
        const float DeltaTime = GetWorld()->GetDeltaSeconds();
        // 좌우 조준 각도 보정값을 계산해 보관합니다.
        AimYawOffset = FMath::Clamp(AimYawOffset + LookAxis.X * AimAdjustSpeed * DeltaTime, -AimAdjustRange, AimAdjustRange);
        // 상하 조준 각도 보정값을 계산해 보관합니다.
        AimPitchOffset = FMath::Clamp(AimPitchOffset - LookAxis.Y * AimAdjustSpeed * DeltaTime, -AimAdjustRange, AimAdjustRange);
        // 변경된 조준 각도를 블루프린트 UI에 알리는 이벤트를 호출합니다.
        OnAimTrajectoryUpdated(AimYawOffset, AimPitchOffset);
    // 종료 블록: 조준 중이면 궤적 표시 또는 조준 각도 입력 경로를 선택합니다.
    }
    // 마우스 입력을 조준 각도 또는 일반 시점에 반영하는 처리에서 앞 조건이 성립하지 않는 경우를 처리합니다.
    else
    // 시작 블록: 마우스 입력을 조준 각도 또는 일반 시점에 반영하는 처리에서 앞 조건이 성립하지 않는 경우를 처리합니다.
    {
        // 일반 시점에서 마우스 좌우 입력을 컨트롤러 요 회전에 전달합니다.
        AddControllerYawInput(LookAxis.X);
        // 일반 시점에서 마우스 상하 입력을 반전해 컨트롤러 피치에 전달합니다.
        AddControllerPitchInput(-LookAxis.Y);
    // 종료 블록: 마우스 입력을 조준 각도 또는 일반 시점에 반영하는 처리에서 앞 조건이 성립하지 않는 경우를 처리합니다.
    }
// 종료 블록: 마우스 입력을 조준 각도 또는 일반 시점에 반영하는 처리 함수를 정의합니다.
}

// 통 회수를 우선하고 대상이 없을 때 하선하는 상호작용 처리 함수를 정의합니다.
void APlayerShipPawn::HandleExitShip(const FInputActionValue& Value)
// 시작 블록: 통 회수를 우선하고 대상이 없을 때 하선하는 상호작용 처리 함수를 정의합니다.
{
    // 파괴된 배에서는 조준·회수·승하선 요청을 실행하지 않습니다.
    if (IsShipDestroyed())
    // 파괴된 함선의 요청을 처리합니다.
    {
        // 추가 동작을 차단합니다.
        return;
    // 파괴 상태 검사를 마칩니다.
    }

    // 입력 직전에 통 안내가 표시되고 있었는지 여부를 계산해 보관합니다.
    const bool bWasShowingBarrel = bHadBarrelTarget;
    // 입력 순간에는 마지막 주기 검색 결과를 그대로 쓰지 않고 다시 조회합니다.
    RefreshBarrelTarget();
    // 입력 직후 다시 찾은 유효한 통이 있으면 하선보다 회수를 먼저 처리합니다.
    if (AFloatingBarrel* Barrel = GetCurrentFloatingBarrel())
    // 시작 블록: 입력 직후 다시 찾은 유효한 통이 있으면 하선보다 회수를 먼저 처리합니다.
    {
        // TryCollect가 네이티브 회수 조건을 검사하고 외형 연출은 OnCollected에서 처리합니다.
        // 회수가 실패해도 이번 입력을 소비하여 같은 입력으로 하선하지 않게 합니다.
        if (!Barrel->TryCollect(this))
        // 시작 블록: 통 회수를 우선하고 대상이 없을 때 하선하는 상호작용 처리
        {
            // 함선을 조종하는 플레이어 컨트롤러가 있는지 확인합니다.
            if (APlayerController* PC = Cast<APlayerController>(GetController()))
                // 승선·하선 또는 통 회수 실패 이유를 해당 플레이어에게 화면 메시지로 알립니다.
                PC->ClientMessage(TEXT("통을 회수하지 못했습니다. 거리와 내용물 설정을 확인하세요."));
        // 종료 블록: 통 회수를 우선하고 대상이 없을 때 하선하는 상호작용 처리
        }
        // 가장 가까운 통으로 현재 안내 대상을 갱신하는 처리를 호출합니다.
        RefreshBarrelTarget();
        // 통 회수를 우선하고 대상이 없을 때 하선하는 상호작용 처리를 이 지점에서 종료합니다.
        return;
    // 종료 블록: 입력 직후 다시 찾은 유효한 통이 있으면 하선보다 회수를 먼저 처리합니다.
    }
    // 안내하던 통이 방금 사라지거나 멀어졌으면 다음 입력에만 하선을 허용합니다.
    if (bWasShowingBarrel) return;
    // 안전한 갑판 위치로 캐릭터와 조종권을 복귀시키는 처리를 호출합니다.
    ExitShip();
// 종료 블록: 통 회수를 우선하고 대상이 없을 때 하선하는 상호작용 처리 함수를 정의합니다.
}

// 현재 안내 대상 중 여전히 회수 가능한 통 조회 함수를 정의합니다.
AFloatingBarrel* APlayerShipPawn::GetCurrentFloatingBarrel() const
// 시작 블록: 현재 안내 대상 중 여전히 회수 가능한 통 조회 함수를 정의합니다.
{
    // 유효성과 회수 가능 여부를 확인할 통 액터를 계산해 보관합니다.
    AFloatingBarrel* Barrel = CurrentFloatingBarrel.Get();
    // 참조가 유효하고 아직 회수 가능한 통만 반환합니다.
    return IsValid(Barrel) && Barrel->IsAvailable() ? Barrel : nullptr;
// 종료 블록: 현재 안내 대상 중 여전히 회수 가능한 통 조회 함수를 정의합니다.
}

// 회수 대상의 안내 문구 조회 함수를 정의합니다.
FText APlayerShipPawn::GetBarrelInteractionText() const
// 시작 블록: 회수 대상의 안내 문구 조회 함수를 정의합니다.
{
    // 유효성과 회수 가능 여부를 확인할 통 액터를 계산해 보관합니다.
    const AFloatingBarrel* Barrel = GetCurrentFloatingBarrel();
    // 회수 대상이 있으면 그 안내 문구를, 없으면 빈 문구를 반환합니다.
    return Barrel ? Barrel->GetInteractionText() : FText::GetEmpty();
// 종료 블록: 회수 대상의 안내 문구 조회 함수를 정의합니다.
}

// 지급 직전에도 조종 상태·거리·가림을 재검사하는 처리 함수를 정의합니다.
bool APlayerShipPawn::CanCollectBarrel(const AFloatingBarrel* Barrel) const
// 시작 블록: 지급 직전에도 조종 상태·거리·가림을 재검사하는 처리 함수를 정의합니다.
{
    // 플레이어 조종·월드·회수 박스가 준비되어 있는지 회수 조건 검사를 시작합니다.
    if (IsShipDestroyed() || !IsPlayerControlled() || !GetWorld() || !BarrelPickupArea
        // 다른 월드의 통이나 이미 소진·파괴된 통을 회수 대상에서 제외합니다.
        || !IsValid(Barrel) || Barrel->GetWorld() != GetWorld() || !Barrel->IsAvailable())
        // 지급 직전에도 조종 상태·거리·가림을 재검사하는 처리의 조건을 만족하지 못했음을 반환합니다.
        return false;

    // 항구 복귀·레벨 정보를 확인할 게임 인스턴스를 계산해 보관합니다.
    const UStarizonGameInstance* GI = GetWorld()->GetGameInstance<UStarizonGameInstance>();
    // 저장된 항구 복귀 배치가 진행 중이면 승선이나 통 회수를 허용하지 않습니다.
    if (GI && GI->IsPortRestorePending()) return false;

    // 회수 대상 통의 감지 구체를 가져와 배의 회수 박스와 직접 겹침 검사에 사용합니다.
    const USphereComponent* Sphere = Barrel->GetPickupSphere();
    // 통 감지 구체와 질의 충돌 및 액터 충돌이 활성화되어 있는지 검사합니다.
    if (!Sphere || !Sphere->IsQueryCollisionEnabled() || !Barrel->GetActorEnableCollision()
        // 통의 실제 감지 구체가 배 회수 박스와 겹치는지 직접 검사합니다.
        || !Sphere->OverlapComponent(BarrelPickupArea->GetComponentLocation(),
            // 회수 박스의 월드 회전과 스케일 반영 크기를 통 구체의 겹침 검사에 사용합니다.
            BarrelPickupArea->GetComponentQuat(), FCollisionShape::MakeBox(BarrelPickupArea->GetScaledBoxExtent())))
        // 지급 직전에도 조종 상태·거리·가림을 재검사하는 처리의 조건을 만족하지 못했음을 반환합니다.
        return false;

    // 가림 없는 회수 경로를 요구하도록 설정된 경우에만 경로를 추적합니다.
    if (bRequireClearBarrelPath)
    // 시작 블록: 가림 없는 회수 경로를 요구하도록 설정된 경우에만 경로를 추적합니다.
    {
        // 수면 위에서 배 자신과 회수 대상 통을 제외하고 가림을 검사합니다.
        FVector Start = BarrelPickupArea->GetComponentLocation();
        // 통 회수 가림 검사의 도착점을 계산해 보관합니다.
        FVector End = Sphere->GetComponentLocation();
        // 통 감지 구체 중심보다 150cm 높은 지점에서 가림을 검사합니다.
        End.Z += 150.f;
        // 검사 시작 높이도 종점과 맞춰 수평 경로로 확인합니다.
        Start.Z = End.Z;
        // 통 검색 또는 가림 검사에서 무시할 액터 설정을 계산해 보관합니다.
        FCollisionQueryParams Params(SCENE_QUERY_STAT(BarrelPickupSight), false, this);
        // 통 자체 메시가 회수 경로를 막는 대상으로 잡히지 않게 제외합니다.
        Params.AddIgnoredActor(Barrel);
        // 숨겨 둔 탑승 캐릭터를 통 회수 경로 검사에서 제외합니다.
        if (BoardedPlayer) Params.AddIgnoredActor(BoardedPlayer);
        // 공간 추적에서 반환할 충돌 정보를 보관할 변수를 선언합니다.
        FHitResult Hit;
        // 배와 통 사이 수평 가시성 경로가 장애물에 막혔는지 검사합니다.
        if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
            // 지급 직전에도 조종 상태·거리·가림을 재검사하는 처리의 조건을 만족하지 못했음을 반환합니다.
            return false;
    // 종료 블록: 가림 없는 회수 경로를 요구하도록 설정된 경우에만 경로를 추적합니다.
    }
    // 지급 직전에도 조종 상태·거리·가림을 재검사하는 처리의 모든 검사를 통과했음을 반환합니다.
    return true;
// 종료 블록: 지급 직전에도 조종 상태·거리·가림을 재검사하는 처리 함수를 정의합니다.
}

// 회수 박스 안에서 가장 가까운 유효 통을 찾는 처리 함수를 정의합니다.
AFloatingBarrel* APlayerShipPawn::FindNearestFloatingBarrel() const
// 시작 블록: 회수 박스 안에서 가장 가까운 유효 통을 찾는 처리 함수를 정의합니다.
{
    // 조종 중이 아니거나 검색에 필요한 월드·박스가 없으면 대상 없음으로 반환합니다.
    if (IsShipDestroyed() || !IsPlayerControlled() || !GetWorld() || !BarrelPickupArea) return nullptr;

    // 회수 박스 안에서 찾은 겹침 결과 목록을 보관할 변수를 선언합니다.
    TArray<FOverlapResult> Overlaps;
    // 통 감지용 객체 유형 질의 설정을 보관할 변수를 선언합니다.
    FCollisionObjectQueryParams Objects;
    // 통 감지 구체가 사용하는 WorldDynamic 객체 유형만 검색합니다.
    Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
    // 통 검색 또는 가림 검사에서 무시할 액터 설정을 계산해 보관합니다.
    const FCollisionQueryParams Params(SCENE_QUERY_STAT(BarrelPickupSearch), false, this);
    // 배 회수 박스의 월드 위치에서 주변 객체의 겹침 결과를 수집합니다.
    GetWorld()->OverlapMultiByObjectType(Overlaps, BarrelPickupArea->GetComponentLocation(),
        // 회수 박스의 회전과 WorldDynamic 검색 필터를 적용합니다.
        BarrelPickupArea->GetComponentQuat(), Objects,
        // 회수 박스의 스케일 반영 크기와 배 자신 제외 설정으로 검색을 마칩니다.
        FCollisionShape::MakeBox(BarrelPickupArea->GetScaledBoxExtent()), Params);

    // 현재까지 찾은 가장 가까운 회수 가능 통을 계산해 보관합니다.
    AFloatingBarrel* Nearest = nullptr;
    // 가장 가까운 통의 거리 제곱을 계산해 보관합니다.
    double BestDistanceSq = TNumericLimits<double>::Max();
    // 회수 박스의 겹침 결과를 하나씩 검사해 통 후보를 고릅니다.
    for (const FOverlapResult& Overlap : Overlaps)
    // 시작 블록: 회수 박스의 겹침 결과를 하나씩 검사해 통 후보를 고릅니다.
    {
        // 유효성과 회수 가능 여부를 확인할 통 액터를 계산해 보관합니다.
        AFloatingBarrel* Barrel = Cast<AFloatingBarrel>(Overlap.GetActor());
        // 거리·유효성·가림 조건을 통과하지 못한 통은 후보에서 건너뜁니다.
        if (!CanCollectBarrel(Barrel)) continue;
        // 검사 중인 통까지의 거리 제곱을 계산해 보관합니다.
        const double DistanceSq = FVector::DistSquared(BarrelPickupArea->GetComponentLocation(),
            // 통 감지 구체 중심까지의 거리 제곱으로 가까운 대상을 비교합니다.
            Barrel->GetPickupSphere()->GetComponentLocation());
        // 현재 통이 지금까지 선택한 통보다 가까운지 비교합니다.
        if (DistanceSq < BestDistanceSq
            // 거리가 거의 같으면 기존 안내 대상을 우선해 대상 전환 떨림을 줄입니다.
            || (FMath::IsNearlyEqual(DistanceSq, BestDistanceSq, 1.0) && Barrel == CurrentFloatingBarrel.Get()))
        // 시작 블록: 거리가 거의 같으면 기존 안내 대상을 우선해 대상 전환 떨림을 줄입니다.
        {
            // 더 가까운 통의 거리 제곱을 새로운 비교 기준으로 기록합니다.
            BestDistanceSq = DistanceSq;
            // 현재 검사한 통을 가장 가까운 회수 대상으로 선택합니다.
            Nearest = Barrel;
        // 종료 블록: 거리가 거의 같으면 기존 안내 대상을 우선해 대상 전환 떨림을 줄입니다.
        }
    // 종료 블록: 회수 박스의 겹침 결과를 하나씩 검사해 통 후보를 고릅니다.
    }
    // 모든 조건을 통과한 가장 가까운 통을 반환합니다.
    return Nearest;
// 종료 블록: 회수 박스 안에서 가장 가까운 유효 통을 찾는 처리 함수를 정의합니다.
}

// 가장 가까운 통으로 현재 안내 대상을 갱신하는 처리 함수를 정의합니다.
void APlayerShipPawn::RefreshBarrelTarget()
// 시작 블록: 가장 가까운 통으로 현재 안내 대상을 갱신하는 처리 함수를 정의합니다.
{
    // 통 대상의 변경과 소멸을 블루프린트 안내에 알리는 처리를 호출합니다.
    SetBarrelTarget(FindNearestFloatingBarrel());
// 종료 블록: 가장 가까운 통으로 현재 안내 대상을 갱신하는 처리 함수를 정의합니다.
}

// 통 대상의 변경과 소멸을 블루프린트 안내에 알리는 처리 함수를 정의합니다.
void APlayerShipPawn::SetBarrelTarget(AFloatingBarrel* NewTarget)
// 시작 블록: 통 대상의 변경과 소멸을 블루프린트 안내에 알리는 처리 함수를 정의합니다.
{
    // 새 통 대상이 유효한지 여부를 계산해 보관합니다.
    const bool bHasTarget = IsValid(NewTarget);
    // 약한 참조 대상이 파괴된 경우에도 안내 숨김 이벤트가 나가도록 존재 상태를 별도로 기억합니다.
    if (CurrentFloatingBarrel.Get() == NewTarget && bHadBarrelTarget == bHasTarget) return;
    // 새 회수 대상을 강한 소유권 없는 약한 참조로 기억합니다.
    CurrentFloatingBarrel = NewTarget;
    // 대상 존재 여부를 따로 기억해 파괴 시 안내 숨김도 감지합니다.
    bHadBarrelTarget = bHasTarget;
    // 통 대상 변경 시 블루프린트의 안내 표시를 갱신하는 이벤트를 호출합니다.
    OnBarrelTargetChanged(NewTarget, GetBarrelInteractionText());
// 종료 블록: 통 대상의 변경과 소멸을 블루프린트 안내에 알리는 처리 함수를 정의합니다.
}

// 실제 선체 충돌 형상으로 지정 위치·회전의 겹침을 조회하는 처리 함수를 정의합니다.
bool APlayerShipPawn::QueryHullPlacement(const FVector& Location, const FRotator& Rotation, const TArray<AActor*>& ExtraIgnoredActors,
    // 전체 겹침 결과·막힘 여부·막은 액터 이름을 출력 참조로 받습니다.
    TArray<FOverlapResult>& OutOverlaps, bool& bOutBlocked, FString& OutBlockerName) const
// 시작 블록: 선체 배치 겹침 조회를 정의합니다.
{
    // 이전 호출 결과가 남지 않도록 겹침 목록을 비웁니다.
    OutOverlaps.Reset();
    // 막힘 여부를 거짓으로 초기화합니다.
    bOutBlocked = false;
    // 막은 액터 이름을 비웁니다.
    OutBlockerName.Empty();
    // 이어하기 복귀와 같은 기준으로 루트 컴포넌트를 실제 선체 충돌 형상으로 사용합니다.
    const UPrimitiveComponent* Hull = Cast<UPrimitiveComponent>(GetRootComponent());
    // 선체나 월드가 없으면 조회할 수 없습니다.
    if (!Hull || !GetWorld())
    // 조회 불가 처리를 시작합니다.
    {
        // 조회 실패를 반환합니다.
        return false;
    // 조회 불가 처리를 마칩니다.
    }
    // 자기 배를 제외하는 선체 겹침 쿼리 조건을 만듭니다.
    FComponentQueryParams HullQuery(SCENE_QUERY_STAT(ShipPlacementHull), this);
    // 호출자가 지정한 추가 제외 액터를 차례로 처리합니다.
    for (AActor* Ignored : ExtraIgnoredActors)
    // 추가 제외 처리를 시작합니다.
    {
        // 유효한 액터만 겹침 검사에서 제외합니다.
        if (IsValid(Ignored)) HullQuery.AddIgnoredActor(Ignored);
    // 추가 제외 처리를 마칩니다.
    }
    // 제안 위치에서 실제 선체 형상의 모든 겹침을 선체 충돌 객체 유형으로 조회합니다.
    Hull->ComponentOverlapMulti(OutOverlaps, GetWorld(), Location, Rotation, Hull->GetCollisionObjectType(), HullQuery);
    // 겹침 결과의 각 항목을 차례로 확인합니다.
    for (const FOverlapResult& Overlap : OutOverlaps)
    // 막힘 확인을 시작합니다.
    {
        // 막는 장애물과 겹친 항목이 있으면 그 이름을 기록합니다.
        if (Overlap.bBlockingHit)
        // 막힘 기록을 시작합니다.
        {
            // 막힘 여부를 참으로 설정합니다.
            bOutBlocked = true;
            // 막은 액터 이름을 기록합니다(액터가 없으면 컴포넌트 이름).
            OutBlockerName = Overlap.GetActor() ? Overlap.GetActor()->GetName() : GetNameSafe(Overlap.GetComponent());
            // 첫 장애물만 기록하고 확인을 마칩니다.
            break;
        // 막힘 기록을 마칩니다.
        }
    // 막힘 확인을 마칩니다.
    }
    // 조회 성공을 반환합니다.
    return true;
// 종료 블록: 선체 배치 겹침 조회를 정의합니다.
}

// 월드의 유일한 플레이어 배를 찾아 현장 재배치를 요청하는 정적 함수를 정의합니다.
bool APlayerShipPawn::ResetPlayerShipNearby(const UObject* WorldContextObject, FString& FailReason)
// 시작 블록: 재배치 요청 처리를 정의합니다.
{
    // 실패 이유를 비웁니다.
    FailReason.Empty();
    // 호출 문맥에서 월드를 얻습니다.
    UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
    // 월드가 없으면 실패합니다.
    if (!World)
    // 월드 없음 처리를 시작합니다.
    {
        // 실패 이유를 설정합니다.
        FailReason = TEXT("월드를 찾지 못해 함선을 재배치할 수 없습니다.");
        // 실패를 반환합니다.
        return false;
    // 월드 없음 처리를 마칩니다.
    }
    // 보행·조종 상태와 관계없이 월드에서 플레이어 배를 찾기 위한 참조를 초기화합니다.
    APlayerShipPawn* Ship = nullptr;
    // 월드의 플레이어 배를 차례로 확인합니다.
    for (TActorIterator<APlayerShipPawn> It(World); It; ++It)
    // 배 탐색을 시작합니다.
    {
        // 이미 찾은 배가 있는데 또 발견되면 대상을 정할 수 없습니다.
        if (Ship)
        // 중복 배 처리를 시작합니다.
        {
            // 실패 이유를 설정합니다.
            FailReason = TEXT("플레이어 배가 여러 척이라 재배치할 배를 정할 수 없습니다.");
            // 실패를 반환합니다.
            return false;
        // 중복 배 처리를 마칩니다.
        }
        // 찾은 배를 기억합니다.
        Ship = *It;
    // 배 탐색을 마칩니다.
    }
    // 배가 없으면 실패합니다.
    if (!Ship)
    // 배 없음 처리를 시작합니다.
    {
        // 실패 이유를 설정합니다.
        FailReason = TEXT("재배치할 플레이어 배를 찾지 못했습니다.");
        // 실패를 반환합니다.
        return false;
    // 배 없음 처리를 마칩니다.
    }
    // 실제 검사와 이동을 배에 맡깁니다.
    const bool bReset = Ship->TryResetShipNearby(FailReason);
    // 안내 메시지를 보낼 첫 번째 플레이어 컨트롤러를 얻습니다.
    if (APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0))
    // 안내를 시작합니다.
    {
        // 성공하면 쿨다운과 함께, 실패하면 이유를 화면 메시지로 알립니다.
        PC->ClientMessage(bReset ? FString::Printf(TEXT("함선을 바로 세워 재배치했습니다. (%.0f초 후 다시 사용 가능)"), Ship->ResetCooldownSeconds) : FailReason);
    // 안내를 마칩니다.
    }
    // 재배치 결과를 반환합니다.
    return bReset;
// 종료 블록: 재배치 요청 처리를 정의합니다.
}

// 쿨다운·파괴·갑판 위 캐릭터를 확인한 뒤 이 배를 근처 빈 수면에 똑바로 다시 놓는 처리 함수를 정의합니다.
bool APlayerShipPawn::TryResetShipNearby(FString& FailReason)
// 시작 블록: 현장 재배치 처리를 정의합니다.
{
    // 실패 이유를 비웁니다.
    FailReason.Empty();
    // 파괴된 배는 재배치하지 않습니다.
    if (IsShipDestroyed())
    // 파괴된 배 처리를 시작합니다.
    {
        // 실패 이유를 설정합니다.
        FailReason = TEXT("파괴된 배는 재배치할 수 없습니다.");
        // 실패를 반환합니다.
        return false;
    // 파괴된 배 처리를 마칩니다.
    }
    // 월드나 선체가 없으면 처리할 수 없습니다.
    if (!GetWorld() || !HullMesh)
    // 구성 요소 없음 처리를 시작합니다.
    {
        // 실패 이유를 설정합니다.
        FailReason = TEXT("배의 충돌 구성 요소를 확인하세요.");
        // 실패를 반환합니다.
        return false;
    // 구성 요소 없음 처리를 마칩니다.
    }
    // 이어하기 위치 복원 중에는 배 위치를 바꾸지 않습니다.
    if (const UStarizonGameInstance* GI = Cast<UStarizonGameInstance>(GetGameInstance()); GI && GI->IsPortRestorePending())
    // 복원 대기 처리를 시작합니다.
    {
        // 실패 이유를 설정합니다.
        FailReason = TEXT("이어하기 위치 복원 중에는 함선을 재배치할 수 없습니다.");
        // 실패를 반환합니다.
        return false;
    // 복원 대기 처리를 마칩니다.
    }
    // 보행 중인 캐릭터가 이 배 갑판을 바닥으로 삼고 있으면 배만 옮겨져 공중·물에 남으므로 차단합니다.
    if (const APlayerController* LocalPC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
    // 갑판 위 캐릭터 확인을 시작합니다.
    {
        // 보행 중인 플레이어 캐릭터를 얻습니다(조종 중이면 폰이 배라서 해당 없음).
        const ACharacter* Walker = Cast<ACharacter>(LocalPC->GetPawn());
        // 캐릭터가 서 있는 바닥 컴포넌트를 얻습니다.
        const UPrimitiveComponent* WalkerBase = Walker ? Walker->GetMovementBase() : nullptr;
        // 바닥의 소유자가 이 배이면 차단합니다.
        if (WalkerBase && WalkerBase->GetOwner() == this)
        // 갑판 위 차단을 시작합니다.
        {
            // 실패 이유를 설정합니다.
            FailReason = TEXT("배 갑판 위에서는 재배치할 수 없습니다. 배를 조종하거나 배에서 내린 뒤 다시 시도하세요.");
            // 실패를 반환합니다.
            return false;
        // 갑판 위 차단을 마칩니다.
        }
    // 갑판 위 캐릭터 확인을 마칩니다.
    }
    // 현재 월드 시간을 읽습니다.
    const double Now = GetWorld()->GetTimeSeconds();
    // 마지막 재배치 이후 쿨다운이 지나지 않았으면 남은 시간을 알립니다(전투 중에도 같은 쿨다운을 적용).
    if (LastShipResetTime >= 0.0 && Now - LastShipResetTime < ResetCooldownSeconds)
    // 쿨다운 처리를 시작합니다.
    {
        // 남은 대기 시간을 초 단위로 계산합니다.
        const float Remaining = static_cast<float>(ResetCooldownSeconds - (Now - LastShipResetTime));
        // 실패 이유에 남은 시간을 넣습니다.
        FailReason = FString::Printf(TEXT("함선 재배치는 %.0f초 후에 다시 사용할 수 있습니다."), FMath::CeilToFloat(Remaining));
        // 실패를 반환합니다.
        return false;
    // 쿨다운 처리를 마칩니다.
    }

    // 현재 선수 방향(Yaw)만 유지하고 Pitch·Roll은 0으로 둔 복구 회전을 만듭니다.
    const FRotator ResetRotation(0.f, GetActorRotation().Yaw, 0.f);
    // 찾은 복구 위치를 받을 변수를 준비합니다.
    FVector ResetLocation = FVector::ZeroVector;
    // 현재 위치부터 주변까지 비어 있는 깊은 수면 위치를 찾지 못하면 실패를 알립니다(쿨다운은 소모하지 않음).
    if (!FindShipResetLocation(ResetRotation, ResetLocation, FailReason))
    // 실패 처리를 시작합니다.
    {
        // 실패 이유를 로그에 남깁니다.
        UE_LOG(LogEnemyCombat, Warning, TEXT("[PlayerShip] Reset failed ship=%s reason=%s"), *GetName(), *FailReason);
        // 실패를 반환합니다.
        return false;
    // 실패 처리를 마칩니다.
    }
    // 이동 전 위치를 로그용으로 기억합니다.
    const FVector OldLocation = GetActorLocation();
    // 이동 전 회전을 로그용으로 기억합니다.
    const FRotator OldRotation = GetActorRotation();
    // 물리 상태를 순간 이동으로 옮겨 찾은 위치에 똑바로 놓습니다.
    if (!SetActorLocationAndRotation(ResetLocation, ResetRotation, false, nullptr, ETeleportType::TeleportPhysics))
    // 이동 실패 처리를 시작합니다.
    {
        // 이동 실패를 로그에 남깁니다.
        UE_LOG(LogEnemyCombat, Warning, TEXT("[PlayerShip] Reset move failed ship=%s"), *GetName());
        // 실패 이유를 설정합니다.
        FailReason = TEXT("배를 다시 놓지 못했습니다. 잠시 후 다시 시도하세요.");
        // 실패를 반환합니다.
        return false;
    // 이동 실패 처리를 마칩니다.
    }
    // 선체가 물리 시뮬레이션 중이면 남은 이동·회전 속도를 지웁니다.
    if (HullMesh->IsSimulatingPhysics())
    // 속도 초기화를 시작합니다.
    {
        // 선체의 직선 속도를 0으로 지정합니다.
        HullMesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
        // 선체의 회전 속도를 0으로 지정합니다.
        HullMesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
    // 속도 초기화를 마칩니다.
    }
    // 남은 조향 입력을 지웁니다(돛 전개 상태는 유지).
    Turn(0.f);
    // 성공한 복구 시각을 기록해 쿨다운을 시작합니다.
    LastShipResetTime = Now;
    // 복구 결과를 로그에 남깁니다.
    UE_LOG(LogEnemyCombat, Log, TEXT("[PlayerShip] Reset ship=%s from=(%s) rot=(%s) to=(%s) yaw=%.1f"),
        // 이전 위치·회전과 새 위치·선수 방향을 로그 인자로 전달합니다.
        *GetName(), *OldLocation.ToCompactString(), *OldRotation.ToCompactString(), *ResetLocation.ToCompactString(), ResetRotation.Yaw);
    // 성공을 반환합니다.
    return true;
// 종료 블록: 현장 재배치 처리를 정의합니다.
}

// 현재 위치부터 주변 거리·방향 순서로 겹치지 않는 깊은 수면 위치를 찾는 처리 함수를 정의합니다.
bool APlayerShipPawn::FindShipResetLocation(const FRotator& Rotation, FVector& OutLocation, FString& OutFailReason)
// 시작 블록: 복구 위치 탐색을 정의합니다.
{
    // 실패 이유를 비웁니다.
    OutFailReason.Empty();
    // 현재 위치를 탐색 기준점으로 기억합니다.
    const FVector Origin = GetActorLocation();
    // 카메라용 수면 조회를 한 번 호출해 사용할 물 컴포넌트 캐시를 채웁니다.
    float IgnoredSurfaceZ = 0.f;
    // 반환값은 쓰지 않고 캐시만 채웁니다.
    GetCameraWaterSurfaceZ(Origin, IgnoredSurfaceZ);
    // 캐시된 물 컴포넌트를 읽습니다.
    UWaterBodyComponent* Water = CameraWater.Get();
    // 물을 찾지 못하면 실패합니다.
    if (!Water || !GetWorld())
    // 물 없음 처리를 시작합니다.
    {
        // 실패 이유를 설정합니다.
        OutFailReason = TEXT("근처 수면을 찾지 못해 배를 복구할 수 없습니다.");
        // 실패를 반환합니다.
        return false;
    // 물 없음 처리를 마칩니다.
    }

    // 선체 겹침 검사에서 추가로 제외할 액터 목록을 준비합니다(숨겨 둔 탑승 캐릭터).
    TArray<AActor*> HullIgnored;
    // 탑승 캐릭터가 있으면 제외 목록에 넣습니다.
    if (IsValid(BoardedPlayer)) HullIgnored.Add(BoardedPlayer);
    // 육지·얕은 곳 검사에서 자기 배를 제외하는 쿼리 조건을 만듭니다.
    FCollisionQueryParams GroundQuery(SCENE_QUERY_STAT(ShipResetGround), false, this);
    // 수면 자체의 충돌은 지형으로 보지 않도록 물 액터를 제외합니다.
    GroundQuery.AddIgnoredActor(Water->GetOwner());
    // 탑승 캐릭터도 지형 검사에서 제외합니다.
    if (IsValid(BoardedPlayer)) GroundQuery.AddIgnoredActor(BoardedPlayer);
    // 수평 선수 방향 벡터를 계산합니다.
    const FVector Forward = FRotator(0.f, Rotation.Yaw, 0.f).Vector();
    // 수면이 없는 후보 수를 셉니다.
    int32 NoWaterCount = 0;
    // 육지·얕은 곳 후보 수를 셉니다.
    int32 LandCount = 0;
    // 선체가 막힌 후보 수를 셉니다.
    int32 BlockedCount = 0;
    // 0번 고리는 현재 위치, 그 뒤는 설정한 주변 거리 순서로 탐색합니다.
    for (int32 Ring = 0; Ring <= ResetSearchRadii.Num(); ++Ring)
    // 고리 탐색을 시작합니다.
    {
        // 이번 고리의 거리를 정합니다(현재 위치는 0).
        const float Radius = Ring == 0 ? 0.f : FMath::Max(0.f, ResetSearchRadii[Ring - 1]);
        // 이번 고리에서 확인할 방향 수를 정합니다(현재 위치는 1개).
        const int32 DirectionCount = Ring == 0 ? 1 : FMath::Max(1, ResetSearchDirections);
        // 방향마다 후보 위치를 확인합니다.
        for (int32 DirIndex = 0; DirIndex < DirectionCount; ++DirIndex)
        // 방향 후보 확인을 시작합니다.
        {
            // 선수 방향을 기준으로 이번 방향을 회전해 구합니다.
            const FVector Dir = Forward.RotateAngleAxis(360.f * DirIndex / DirectionCount, FVector::UpVector);
            // 수평 후보 위치를 계산합니다.
            const FVector Candidate = Origin + Dir * Radius;
            // 수면 조회 결과를 받을 변수를 준비합니다.
            FVector Surface, Normal, Velocity; float Depth = 0.f;
            // 파도를 뺀 평균 수면을 기준으로 높이를 정합니다(물 제외 영역은 실패).
            if (!WaterSurfaceQuery::GetSurfaceInfoWithWaves(Water, Candidate, Surface, Normal, Velocity, Depth, false))
            // 수면 없음 처리를 시작합니다.
            {
                // 수면 없음 후보 수를 늘립니다.
                ++NoWaterCount;
                // 다음 후보로 넘어갑니다.
                continue;
            // 수면 없음 처리를 마칩니다.
            }
            // 수면 위 검사 시작점을 계산합니다.
            const FVector ProbeStart(Candidate.X, Candidate.Y, Surface.Z + ResetLandProbeHeight);
            // 수면 아래 최소 깊이 지점을 계산합니다.
            const FVector ProbeEnd(Candidate.X, Candidate.Y, Surface.Z - ResetMinWaterDepth);
            // 지형 검사 결과를 받을 변수를 준비합니다.
            FHitResult GroundHit;
            // 그 사이에 정적 지형(섬·부두·얕은 바닥)이 있으면 육지로 보고 건너뜁니다.
            if (GetWorld()->LineTraceSingleByChannel(GroundHit, ProbeStart, ProbeEnd, ECC_WorldStatic, GroundQuery))
            // 육지 처리를 시작합니다.
            {
                // 육지 후보 수를 늘립니다.
                ++LandCount;
                // 다음 후보로 넘어갑니다.
                continue;
            // 육지 처리를 마칩니다.
            }
            // 선체 루트를 평균 수면 + 조정 높이에 둔 배치 위치를 계산합니다.
            const FVector Placement(Candidate.X, Candidate.Y, Surface.Z + ResetRootHeightAboveWater);
            // 선체 겹침 결과를 받을 변수를 준비합니다.
            TArray<FOverlapResult> Overlaps;
            // 막힘 여부를 받을 변수를 준비합니다.
            bool bBlocked = false;
            // 막은 액터 이름을 받을 변수를 준비합니다.
            FString BlockerName;
            // 공용 선체 겹침 검사를 할 수 없으면 실패합니다.
            if (!QueryHullPlacement(Placement, Rotation, HullIgnored, Overlaps, bBlocked, BlockerName))
            // 검사 불가 처리를 시작합니다.
            {
                // 실패 이유를 설정합니다.
                OutFailReason = TEXT("배의 충돌 구성 요소를 확인하세요.");
                // 실패를 반환합니다.
                return false;
            // 검사 불가 처리를 마칩니다.
            }
            // 선체가 다른 물체와 겹치면 다음 후보로 넘어갑니다.
            if (bBlocked)
            // 막힘 처리를 시작합니다.
            {
                // 막힌 후보 수를 늘립니다.
                ++BlockedCount;
                // 진단용으로 막은 대상을 상세 로그에 남깁니다.
                UE_LOG(LogEnemyCombat, Verbose, TEXT("[PlayerShip] Reset candidate blocked ring=%d dir=%d by=%s"), Ring, DirIndex, *BlockerName);
                // 다음 후보로 넘어갑니다.
                continue;
            // 막힘 처리를 마칩니다.
            }
            // 비어 있는 깊은 수면 위치를 반환합니다.
            OutLocation = Placement;
            // 성공을 반환합니다.
            return true;
        // 방향 후보 확인을 마칩니다.
        }
    // 고리 탐색을 마칩니다.
    }
    // 모든 후보가 실패한 이유를 개수와 함께 안내합니다.
    OutFailReason = FString::Printf(TEXT("근처에 배를 놓을 빈 수면이 없습니다(육지·얕은 곳 %d, 막힘 %d, 수면 없음 %d). 조금 이동한 뒤 다시 시도하세요."),
        // 후보 실패 개수를 안내 인자로 전달합니다.
        LandCount, BlockedCount, NoWaterCount);
    // 실패를 반환합니다.
    return false;
// 종료 블록: 복구 위치 탐색을 정의합니다.
}
