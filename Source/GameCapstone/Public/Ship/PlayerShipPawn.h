// 프로젝트 설정의 설명 페이지에 저작권 정보를 작성합니다.

// 같은 헤더가 여러 번 포함되어도 선언을 한 번만 읽게 합니다.
#pragma once

// CoreMinimal.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "CoreMinimal.h"
// Ship/ShipBase.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Ship/ShipBase.h"
// Player/Interactable.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Player/Interactable.h"
// 언리얼 헤더 도구가 생성한 PlayerShipPawn 리플렉션 선언을 포함합니다.
#include "PlayerShipPawn.generated.h"




// USpringArmComponent 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class USpringArmComponent;
// UCameraComponent 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class UCameraComponent;
// UArrowComponent 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class UArrowComponent;
// UBoxComponent 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class UBoxComponent;
// APlayerCharacter 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class APlayerCharacter;
// UInputAction 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class UInputAction;
// UInputMappingContext 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class UInputMappingContext;
// UProceduralMeshComponent 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class UProceduralMeshComponent;
// UMaterialInterface 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class UMaterialInterface;
// UWaterBodyComponent 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class UWaterBodyComponent;
// AFloatingBarrel 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class AFloatingBarrel;
// UAudioComponent 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class UAudioComponent;
// USoundBase 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class USoundBase;
// FInputActionValue 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
struct FInputActionValue;
// 선체 배치 겹침 결과 목록을 참조로 받을 수 있도록 형식을 미리 알립니다.
struct FOverlapResult;

// 아래 class GAMECAPSTONE_API APlayerShipPawn : public AShipBase, public IInteractable 형식을 언리얼 클래스 정보에 등록합니다.
UCLASS()
// 카메라·조준·승하선·통 회수를 담당하는 플레이어 함선 폰 클래스를 선언합니다.
class GAMECAPSTONE_API APlayerShipPawn : public AShipBase, public IInteractable
// 시작 블록: 카메라·조준·승하선·통 회수를 담당하는 플레이어 함선 폰 클래스를 선언합니다.
{
	// 현재 클래스의 리플렉션과 생성에 필요한 언리얼 생성 코드를 삽입합니다.
	GENERATED_BODY()

// 외부 호출부가 사용할 함수와 상태의 공개 범위를 시작합니다.
public:
    // 카메라·조준·승하선·통 회수를 담당하는 플레이어 함선 폰의 생성자를 선언합니다.
    APlayerShipPawn();

// 외부 호출부가 사용할 함수와 상태의 공개 범위를 시작합니다.
public:
    // 프레임마다 함선 상태를 갱신하는 처리 함수를 선언합니다.
    virtual void Tick(float DeltaTime) override;
    // 최종 카메라 롤을 제거해 수평 시야를 유지하는 처리 함수를 선언합니다.
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
    // 함선 조작 입력과 입력 매핑을 연결하는 처리 함수를 선언합니다.
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    // ── 상호작용 인터페이스 구현 ──
    virtual void OnInteract_Implementation(AActor* InstigatorActor) override;

// ── 구성 요소 ──
protected:
    // 일반 시점의 거리와 회전을 담당하는 스프링암을 편집기에서 확인할 수 있게 노출합니다.
    UPROPERTY(VisibleAnywhere, Category = "Camera")
    // 일반 시점의 거리와 회전을 담당하는 스프링암을 보관할 변수를 선언합니다.
    USpringArmComponent* CameraArm;

    // 플레이어가 보는 함선 카메라를 편집기에서 확인할 수 있게 노출합니다.
    UPROPERTY(VisibleAnywhere, Category = "Camera")
    // 플레이어가 보는 함선 카메라를 보관할 변수를 선언합니다.
    UCameraComponent* FollowCamera;

    // 조준 카메라 마커 — 뷰포트에서 이 화살표를 원하는 위치/방향으로 옮기면 조준 시 카메라가 여기로 이동.
    // 우현 기준. 좌현 발사면 자동 미러(Y·Yaw·Roll 부호 반전).
    UPROPERTY(VisibleAnywhere, Category = "Camera")
    // 우현 기준 조준 카메라의 위치와 방향 마커를 보관할 변수를 선언합니다.
    UArrowComponent* AimCameraArrow;

    // 예측된 탄도 면과 테두리를 그리는 절차 메시를 편집기에서 확인할 수 있게 노출합니다.
    UPROPERTY(VisibleAnywhere, Category = "Combat|Trajectory")
    // 예측된 탄도 면과 테두리를 그리는 절차 메시를 보관할 변수를 선언합니다.
    UProceduralMeshComponent* AimTrajectoryMesh;

    // 탄도 면에 사용할 표시 머티리얼을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Combat|Trajectory")
    // 탄도 면에 사용할 표시 머티리얼을 보관할 변수를 선언합니다.
    UMaterialInterface* AimTrajectoryMaterial;

    // 조준 면 내부의 불투명도를 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Combat|Trajectory", meta = (ClampMin = "0", ClampMax = "1"))
    // 조준 면 내부의 불투명도를 계산해 보관합니다.
    float TrajectoryFillOpacity = 0.10f;

    // 조준 면 테두리의 불투명도를 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Combat|Trajectory", meta = (ClampMin = "0", ClampMax = "1"))
    // 조준 면 테두리의 불투명도를 계산해 보관합니다.
    float TrajectoryEdgeOpacity = 0.65f;

    // 조준 면 테두리의 월드 공간 폭을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Combat|Trajectory", meta = (ClampMin = "1", ClampMax = "100"))
    // 조준 면 테두리의 월드 공간 폭을 계산해 보관합니다.
    float TrajectoryEdgeWidth = 18.f;
    // 다음 탄도 충돌 예측을 수행할 게임 시간을 계산해 보관합니다.
    float NextTrajectoryUpdateTime = 0.f;
    // 배 로컬 좌표로 형상만 보간하여 선체의 움직임을 지연시키지 않습니다.
    TArray<FVector> TrajectoryTargetVertices;
    // 탄도 종점을 구할 때 재사용하는 수면 컴포넌트 약한 참조를 보관할 변수를 선언합니다.
    TWeakObjectPtr<UWaterBodyComponent> TrajectoryWater;

    // 미리보기는 수평 탄퍼짐 단면이며 무작위 상하 탄퍼짐 전체를 보장하지 않습니다.
    void HideAimTrajectory();
    // 플레이어가 함선을 조종하기 시작하면 선체 내구도 위젯을 띄우는 처리 함수를 선언합니다.
    virtual void PossessedBy(AController* NewController) override;
    // 함선 조종 종료 시 조준과 통 안내를 정리하는 처리 함수를 선언합니다.
    virtual void UnPossessed() override;
    // 함선 종료 시 통 안내와 부모 생명주기를 정리하는 처리 함수를 선언합니다.
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

// ── 항해 환경음 ──
protected:
    // 조종 중에만 재생하는 2D 파도·바람 루프 컴포넌트를 편집기에서 확인할 수 있게 노출합니다.
    UPROPERTY(VisibleAnywhere, Category = "Audio|Ambient")
    // 파도·바람 루프 재생 컴포넌트를 보관할 변수를 선언합니다.
    TObjectPtr<UAudioComponent> OceanWavesAudio;

    // 조종 중에만 재생하는 2D 선체 삐걱임 루프 컴포넌트를 편집기에서 확인할 수 있게 노출합니다.
    UPROPERTY(VisibleAnywhere, Category = "Audio|Ambient")
    // 선체 삐걱임 루프 재생 컴포넌트를 보관할 변수를 선언합니다.
    TObjectPtr<UAudioComponent> HullCreakAudio;

    // 파도·바람 루프 사운드이며 기본값은 /Game/_Main/10_SFX/Ambient/Amb_OceanWaves_Loop입니다. MetaSound Source로 바꿔도 됩니다.
    UPROPERTY(EditDefaultsOnly, Category = "Audio|Ambient")
    // 파도·바람 루프 사운드 에셋을 보관할 변수를 선언합니다.
    TObjectPtr<USoundBase> OceanWavesSound;

    // 선체 삐걱임 루프 사운드이며 기본값은 /Game/_Main/10_SFX/Ambient/Amb_HullCreak_Loop입니다.
    UPROPERTY(EditDefaultsOnly, Category = "Audio|Ambient")
    // 선체 삐걱임 루프 사운드 에셋을 보관할 변수를 선언합니다.
    TObjectPtr<USoundBase> HullCreakSound;

    // 돛 단계가 실제로 바뀔 때 한 번 재생할 사운드이며 기본값은 /Game/_Main/10_SFX/Ambient/SFX_SailFlap입니다.
    UPROPERTY(EditDefaultsOnly, Category = "Audio|Ambient")
    // 돛 펄럭임 원샷 사운드 에셋을 보관할 변수를 선언합니다.
    TObjectPtr<USoundBase> SailFlapSound;

    // 조종 시작·종료 때 환경음이 커지고 작아지는 시간(초)을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Audio|Ambient", meta = (ClampMin = "0.0", Units = "s"))
    // 환경음 페이드 시간을 보관합니다.
    float AmbientFadeTime = 1.5f;

    // 정지 상태의 파도 볼륨 배율입니다. 속도가 최고 속도에 가까워질수록 최대 배율로 올라갑니다.
    UPROPERTY(EditDefaultsOnly, Category = "Audio|Ambient", meta = (ClampMin = "0.0"))
    // 정지 상태 파도 볼륨 배율을 보관합니다.
    float OceanWavesVolumeMin = 0.5f;

    // 최고 속도에서의 파도 볼륨 배율을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Audio|Ambient", meta = (ClampMin = "0.0"))
    // 최고 속도 파도 볼륨 배율을 보관합니다.
    float OceanWavesVolumeMax = 1.0f;

    // 정지 상태의 선체 삐걱임 볼륨 배율을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Audio|Ambient", meta = (ClampMin = "0.0"))
    // 정지 상태 선체 삐걱임 볼륨 배율을 보관합니다.
    float HullCreakVolumeMin = 0.3f;

    // 최고 속도에서의 선체 삐걱임 볼륨 배율을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Audio|Ambient", meta = (ClampMin = "0.0"))
    // 최고 속도 선체 삐걱임 볼륨 배율을 보관합니다.
    float HullCreakVolumeMax = 0.8f;

    // 돛 펄럭임 원샷의 볼륨 배율을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Audio|Ambient", meta = (ClampMin = "0.0"))
    // 돛 펄럭임 볼륨 배율을 보관합니다.
    float SailFlapVolume = 1.0f;

    // 조종 여부에 맞춰 환경음을 시작·정지하고 속도에 따라 볼륨을 갱신하는 처리 함수를 선언합니다.
    void UpdateShipAmbientAudio(float DeltaTime);
    // 환경음 두 개를 페이드 아웃으로 멈추는 처리 함수를 선언합니다.
    void StopShipAmbientAudio();

    // 현재 환경음을 재생 중인지 보관합니다.
    bool bShipAmbientPlaying = false;
    // 부드럽게 보간한 속도 비율(0~1)을 보관합니다.
    float AmbientSpeedAlpha = 0.f;
    // 사운드 누락 경고를 한 번만 남겼는지 보관합니다.
    bool bWarnedMissingAmbientSound = false;

// ── 카메라 줌 ──
public:
    // 카메라 목표 거리를 줄이는 처리 함수를 선언합니다.
    void ZoomIn();
    // 카메라 목표 거리를 늘리는 처리 함수를 선언합니다.
    void ZoomOut();
    // 카메라 목표 거리를 최대 거리로 되돌리는 처리 함수를 선언합니다.
    void ResetZoom();

// 파생 클래스에서 사용할 구성 요소와 내부 처리의 보호 범위를 시작합니다.
protected:
    // 줌 입력 한 단계의 거리 변화량을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Camera")
    // 줌 입력 한 단계의 거리 변화량을 계산해 보관합니다.
    float ZoomStep = 500.f;
    // 카메라가 가까워질 수 있는 최소 거리를 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Camera")
    // 카메라가 가까워질 수 있는 최소 거리를 계산해 보관합니다.
    float MinZoomDistance = 3000.f;
    // 카메라가 멀어질 수 있는 최대 거리를 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Camera")
    // 카메라가 멀어질 수 있는 최대 거리를 계산해 보관합니다.
    float MaxZoomDistance = 6500.f;
    // 현재 카메라 거리가 목표를 따라가는 보간 속도를 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Camera")
    // 현재 카메라 거리가 목표를 따라가는 보간 속도를 계산해 보관합니다.
    float ZoomInterpSpeed = 5.f;

    // 카메라의 목표 줌 거리를 계산해 보관합니다.
    float TargetZoomDistance = 6500.f;

    // ── 조준(IA_Aim) 중 카메라 ──
    // 조준하면 FollowCamera가 AimCameraArrow(발사하는 쪽, 좌현은 자동 미러) 위치/방향으로 이동.
    // 마우스로 조준 조절 시 그 위에 AimYaw/PitchOffset(±AimAdjustRange) 추가.
    UPROPERTY(EditDefaultsOnly, Category = "Camera")
    // 전환 속도
    float AimCameraBlendSpeed = 6.f;

    // 0=평상시, 1=완전 조준뷰 (Tick에서 보간)
    float AimBlend = 0.f;

    // ── 항해 카메라(선미 위 추적) ──
    // 탑승 직후 카메라가 선미 뒤에서 내려다보는 상하 각도(도, 음수=내려다봄)입니다.
    UPROPERTY(EditDefaultsOnly, Category = "Camera|Sailing", meta = (Units = "deg"))
    // 거의 수평에 가깝게 8도 내려다보며 시작합니다(자동 복귀 목표 각도로도 사용).
    float BoardingCameraPitch = -8.f;

    // 카메라를 배 오른쪽으로 빼서 배가 화면 왼쪽에 크게 보이는 어깨너머 구도를 사용할지 정합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Camera|Sailing")
    // 기본으로 켭니다.
    bool bShoulderFraming = true;

    // 오른쪽으로 빼는 거리 = 현재 암 길이 × 이 비율이며 멀어질수록 더 옆으로 빠집니다.
    UPROPERTY(EditDefaultsOnly, Category = "Camera|Sailing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    // 암 길이의 30퍼센트만큼 오른쪽으로 뺍니다.
    float SailingSideOffsetRatio = 0.3f;

    // 줌 범위를 선체 길이 기준으로 자동 계산할지 정합니다(끄면 MinZoomDistance/MaxZoomDistance 값 사용).
    UPROPERTY(EditDefaultsOnly, Category = "Camera|Sailing")
    // 배가 화면을 크게 채우도록 기본으로 켭니다.
    bool bZoomFromHullBounds = true;

    // 가장 가까운 줌 거리 = 선체 길이 × 이 비율입니다.
    UPROPERTY(EditDefaultsOnly, Category = "Camera|Sailing", meta = (ClampMin = "0.2"))
    // 선체 길이의 1.2배입니다.
    float SailingZoomHullRatioMin = 1.2f;

    // 가장 먼 줌 거리(탑승 시 기본 거리) = 선체 길이 × 이 비율입니다.
    UPROPERTY(EditDefaultsOnly, Category = "Camera|Sailing", meta = (ClampMin = "0.2"))
    // 선체 길이의 1.6배입니다.
    float SailingZoomHullRatioMax = 1.6f;

    // 배를 조종하는 동안 허용하는 최소 상하 각도(도)입니다.
    UPROPERTY(EditDefaultsOnly, Category = "Camera|Sailing", meta = (Units = "deg"))
    // 40도까지 내려다볼 수 있습니다.
    float ShipCameraPitchMin = -40.f;

    // 배를 조종하는 동안 허용하는 최대 상하 각도(도)이며 크면 카메라가 수면 쪽으로 내려갑니다.
    UPROPERTY(EditDefaultsOnly, Category = "Camera|Sailing", meta = (Units = "deg"))
    // 5도까지만 올려다볼 수 있습니다.
    float ShipCameraPitchMax = 5.f;

    // 카메라 기준 높이를 선체 메쉬 bounds 윗면(갑판 높이)에서 잴지 정합니다. 끄면 선체 피벗(원점)에서 잽니다.
    UPROPERTY(EditDefaultsOnly, Category = "Camera|Sailing")
    // 선체 피벗이 용골·수면 아래여도 갑판 위를 기준으로 하도록 기본으로 켭니다.
    bool bCameraHeightFromHullBounds = true;

    // 카메라 암이 바라보는 지점을 기준 높이(선체 윗면 또는 원점)보다 더 높이는 값(cm)입니다.
    UPROPERTY(EditDefaultsOnly, Category = "Camera|Sailing", meta = (Units = "cm"))
    // 갑판보다 5미터 위를 기준으로 추적합니다.
    float CameraTargetHeight = 500.f;

    // 카메라 위치 지연을 사용할지 정합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Camera|Sailing")
    // 파도에 흔들리는 선체를 부드럽게 따라갑니다.
    bool bUseCameraLag = true;

    // 카메라 위치 지연 속도이며 낮을수록 더 늦게 따라옵니다.
    UPROPERTY(EditDefaultsOnly, Category = "Camera|Sailing", meta = (ClampMin = "0.1"))
    // 초기 시험값 6입니다.
    float CameraLagSpeed = 6.f;

    // 카메라 회전 지연 속도이며 낮을수록 마우스 회전이 부드럽지만 늦습니다.
    UPROPERTY(EditDefaultsOnly, Category = "Camera|Sailing", meta = (ClampMin = "0.1"))
    // 초기 시험값 10입니다.
    float CameraRotationLagSpeed = 10.f;

    // 카메라가 수면보다 최소 이만큼 위에 있도록 막는 높이(cm)입니다.
    UPROPERTY(EditDefaultsOnly, Category = "Camera|Sailing", meta = (ClampMin = "0.0", Units = "cm"))
    // 수면 위 1.5미터 아래로 내려가지 않습니다.
    float MinCameraHeightAboveWater = 150.f;

    // 시점 입력이 없고 배가 움직이면 시점을 선미 뒤로 천천히 되돌릴지 정합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Camera|Sailing")
    // 기본으로 켭니다.
    bool bAutoRecenterCamera = true;

    // 마지막 시점 입력 후 자동 복귀를 시작하기까지의 시간(초)입니다.
    UPROPERTY(EditDefaultsOnly, Category = "Camera|Sailing", meta = (ClampMin = "0.0", Units = "s"))
    // 2초 뒤부터 복귀합니다.
    float AutoRecenterDelay = 2.f;

    // 자동 복귀 보간 속도이며 낮을수록 천천히 돌아옵니다.
    UPROPERTY(EditDefaultsOnly, Category = "Camera|Sailing", meta = (ClampMin = "0.0"))
    // 초기 시험값 1.5입니다.
    float AutoRecenterSpeed = 1.5f;

    // 자동 복귀를 시작할 최소 전진 속도(cm/s)이며 멈춰 있을 때는 되돌리지 않습니다.
    UPROPERTY(EditDefaultsOnly, Category = "Camera|Sailing", meta = (ClampMin = "0.0", Units = "cm/s"))
    // 초속 2미터 이상일 때만 복귀합니다.
    float AutoRecenterMinSpeed = 200.f;

    // 마지막 시점 입력 시각(게임 시간)입니다.
    double LastLookInputTime = -1000.0;
    // 카메라 수면 높이 질의에 재사용할 물 컴포넌트입니다.
    TWeakObjectPtr<UWaterBodyComponent> CameraWater;
    // 지정 위치의 수면 높이를 구하고 실패하면 거짓을 반환합니다.
    bool GetCameraWaterSurfaceZ(const FVector& Location, float& OutSurfaceZ);
    // 조종 중 시점 상하 제한과 자동 복귀를 적용합니다.
    void UpdateSailingCameraControl(float DeltaTime);
    // 카메라 암에 항해 카메라 높이·지연 설정을 적용합니다.
    void ApplySailingCameraArmSettings();

// ── 이동 입력 ──
protected:
    // 한 번의 입력으로 바꿀 돛 전개율 단계를 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Movement")
    // 한 번의 입력으로 바꿀 돛 전개율 단계를 계산해 보관합니다.
    float SailStepSize = 0.25f;

    // 플레이어 함선 격침(패배) 시 띄울 결과 화면 위젯 클래스입니다(사용자가 만든 WBP 지정).
    UPROPERTY(EditDefaultsOnly, Category = "Combat|Defeat")
    // 비어 있으면 패배 이벤트만 알리고 화면은 띄우지 않습니다.
    TSubclassOf<class UUserWidget> DefeatWidgetClass;

    // 격침 후 결과 화면을 띄우기까지 기다리는 시간(초)입니다.
    UPROPERTY(EditDefaultsOnly, Category = "Combat|Defeat", meta = (ClampMin = "0.0", Units = "s"))
    // 선체가 사라지기(5초) 전 침몰을 잠시 보여 줍니다.
    float DefeatScreenDelay = 2.5f;

    // 승선 중 화면에 표시할 선체 내구도 위젯 클래스입니다(사용자가 만든 WBP_ShipHealth 지정).
    UPROPERTY(EditDefaultsOnly, Category = "UI")
    // 비어 있으면 체력바를 띄우지 않습니다.
    TSubclassOf<class UUserWidget> ShipHealthWidgetClass;

    // 체력바를 다른 HUD보다 아래에 그리도록 화면 순서를 노출합니다(패배 화면은 100).
    UPROPERTY(EditDefaultsOnly, Category = "UI")
    // 화면 추가 순서를 보관합니다.
    int32 ShipHealthWidgetZOrder = 0;

    // 현재 화면에 띄운 체력바 위젯을 보관합니다.
    UPROPERTY(Transient)
    // 하선·종료 때 제거할 체력바 위젯입니다.
    TObjectPtr<class UUserWidget> ShipHealthWidget;

    // 조종 중인 플레이어 화면에 체력바를 한 번만 띄웁니다.
    void ShowShipHealthWidget(APlayerController* PC);
    // 띄운 체력바를 화면에서 제거하고 참조를 비웁니다.
    void HideShipHealthWidget();

    // Force Max·최고 속도 조정용 1초 간격 속도 로그를 출력할지 정합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Movement|Debug")
    // 조정이 끝나면 BP에서 끌 수 있습니다.
    bool bLogSpeedDebug = true;
    // 마지막 속도 로그 시각입니다.
    double LastSpeedLogTime = -1000.0;

// 피해 처리 경로를 외부 호출과 같은 공개 범위로 둡니다.
public:
    // 공통 피해 처리 뒤 피해량과 체력 변화를 적 전투 로그에 남깁니다.
    virtual void ApplyDamage_Implementation(float DamageAmount) override;

// ── 전투와 조준 ──
protected:
    // 플레이어 배에만 저장된 전투 레벨의 명중률 보너스를 적용합니다.
    virtual float GetShipAccuracyBonus() const override;
    // 파괴 시 조준과 통 안내를 틱과 무관하게 즉시 정리합니다.
    virtual void OnShipDisabled() override;
    // 마우스로 조정할 수 있는 조준 각도의 한계를 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Combat")
    // 좌우/상하 조준 가능 각도(도), 임시값
    float AimAdjustRange = 15.f;

    // 마우스 입력에 적용할 조준 각도 변화 속도를 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Combat")
    // 마우스 입력 대비 조준 이동 속도, 임시값
    float AimAdjustSpeed = 60.f;

    // 현재 조준 모드 여부를 계산해 보관합니다.
    bool bIsAiming = false;
    // 조준 시작 시점의 좌/우현 판별을 고정 (오버헤드 카메라에선 실시간 판별 불가)
    bool bAimingRightSide = true;
    // 좌우 조준 각도 보정값을 계산해 보관합니다.
    float AimYawOffset = 0.f;
    // 상하 조준 각도 보정값을 계산해 보관합니다.
    float AimPitchOffset = 0.f;

    // 고정된 조준 현측 또는 현재 시선 쪽의 함포를 발사하는 처리 함수를 선언합니다.
    void FireAimedCannon();

    // 카메라 시선이 배 기준 우현 쪽인지 (CrossProduct(ShipForward, CameraForward).Z 부호)
    bool IsCameraOnRightSide() const;

    // 월드 공간의 반투명 일제사격 조준 면. 실제 발사 설정과 수평 퍼짐을 반영한다.
    // 수면/충돌 지점까지 표시하며, 무작위 상하 퍼짐의 전체 부피를 표현하지는 않는다.
    void UpdateAimTrajectoryUI();

    // 조준 중 시야를 가리는 컴포넌트 숨김/복원.
    // BP에서 거슬리는 메시(밧줄/삭구/마스트 등)에 컴포넌트 태그 "HideOnAim"을 달면 대상이 됨.
    void SetAimObstructionHidden(bool bShouldHide);

    // 블루프린트 쪽 UI(궤적선 위젯)가 이 이벤트들을 받아서 표시/숨김/갱신
    UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
    // 조준 시작·종료를 블루프린트 UI에 알리는 이벤트 함수를 선언합니다.
    void OnAimStateChanged(bool bNowAiming);

    // 변경된 조준 각도를 블루프린트 UI에 알리는 이벤트를 블루프린트에서 구현할 이벤트로 등록합니다.
    UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
    // 변경된 조준 각도를 블루프린트 UI에 알리는 이벤트 함수를 선언합니다.
    void OnAimTrajectoryUpdated(float YawOffset, float PitchOffset);

// ── 바다 통 상호작용 ──
public:
    // 현재 안내 대상 중 여전히 회수 가능한 통 조회를 블루프린트의 순수 조회 노드로 노출합니다.
    UFUNCTION(BlueprintPure, Category = "Interaction|Barrel")
    // 현재 안내 대상 중 여전히 회수 가능한 통 조회 함수를 선언합니다.
    AFloatingBarrel* GetCurrentFloatingBarrel() const;

    // 회수 대상의 안내 문구 조회를 블루프린트의 순수 조회 노드로 노출합니다.
    UFUNCTION(BlueprintPure, Category = "Interaction|Barrel")
    // 회수 대상의 안내 문구 조회 함수를 선언합니다.
    FText GetBarrelInteractionText() const;

    // 지급 직전에도 재검사하여 오래된 UI 참조로 먼 통을 회수하지 못하게 합니다.
    bool CanCollectBarrel(const AFloatingBarrel* Barrel) const;

    // 새 대상이 없으면 안내를 숨깁니다. 함선 블루프린트에서 기존 UI와 연결합니다.
    UFUNCTION(BlueprintImplementableEvent, Category = "Interaction|Barrel")
    // 통 대상 변경 시 블루프린트의 안내 표시를 갱신하는 이벤트 함수를 선언합니다.
    void OnBarrelTargetChanged(AFloatingBarrel* NewTarget, const FText& PromptText);

// 파생 클래스에서 사용할 구성 요소와 내부 처리의 보호 범위를 시작합니다.
protected:
    // 편집 가능한 범위 형상이며 물리나 겹침 이벤트 대신 명시적 공간 질의에 사용합니다.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction|Barrel")
    // 통 검색과 회수 가능 거리를 정하는 배 주변 박스를 보관할 변수를 선언합니다.
    UBoxComponent* BarrelPickupArea;

    // 통 안내 대상을 다시 검색할 시간 간격을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Interaction|Barrel", meta = (ClampMin = "0.05"))
    // 통 안내 대상을 다시 검색할 시간 간격을 계산해 보관합니다.
    float BarrelTargetRefreshInterval = 0.15f;

    // 통까지 가림 없는 경로를 요구할지 여부를 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Interaction|Barrel")
    // 통까지 가림 없는 경로를 요구할지 여부를 계산해 보관합니다.
    bool bRequireClearBarrelPath = true;

    // 회수 박스 안에서 가장 가까운 유효 통을 찾는 처리 함수를 선언합니다.
    AFloatingBarrel* FindNearestFloatingBarrel() const;
    // 가장 가까운 통으로 현재 안내 대상을 갱신하는 처리 함수를 선언합니다.
    void RefreshBarrelTarget();
    // 통 대상의 변경과 소멸을 블루프린트 안내에 알리는 처리 함수를 선언합니다.
    void SetBarrelTarget(AFloatingBarrel* NewTarget);

    // 현재 통 안내 대상의 약한 참조를 보관할 변수를 선언합니다.
    TWeakObjectPtr<AFloatingBarrel> CurrentFloatingBarrel;
    // 대상이 파괴되어도 안내 숨김을 판단할 이전 대상 존재 여부를 계산해 보관합니다.
    bool bHadBarrelTarget = false;
    // 통 안내 대상을 다음에 갱신할 게임 시간을 계산해 보관합니다.
    double NextBarrelTargetRefreshTime = 0.0;

// ── 입력 액션과 처리 함수 ──
protected:
    // 배 조종에 사용할 강화 입력 매핑을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    // 배 조종에 사용할 강화 입력 매핑을 보관할 변수를 선언합니다.
    UInputMappingContext* ShipMappingContext;

    // 돛 전개 단계를 조작하는 입력 액션을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    // 돛 전개 단계를 조작하는 입력 액션을 보관할 변수를 선언합니다.
    UInputAction* IA_Sail;
    // 좌우 조향 입력 액션을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    // 좌우 조향 입력 액션을 보관할 변수를 선언합니다.
    UInputAction* IA_Turn;
    // 함포 발사 입력 액션을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    // 함포 발사 입력 액션을 보관할 변수를 선언합니다.
    UInputAction* IA_FireCannon;
    // 조준 모드 입력 액션을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    // 조준 모드 입력 액션을 보관할 변수를 선언합니다.
    UInputAction* IA_Aim;
    // 닻 올림·내림 전환 입력 액션을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    // 닻 올림·내림 전환 입력 액션을 보관할 변수를 선언합니다.
    UInputAction* IA_Anchor;
    // 카메라 줌 입력 액션을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    // 카메라 줌 입력 액션을 보관할 변수를 선언합니다.
    UInputAction* IA_Zoom;
    // 시점 또는 조준 각도를 움직이는 입력 액션을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    // 6.1과 같은 에셋 재사용
    UInputAction* IA_Look;
    // 통 회수 또는 하선을 요청하는 상호작용 입력 액션을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    // 가까운 통 회수 우선, 대상이 없으면 기존 하선
    UInputAction* IA_Interact;

    // 한 번의 돛 입력으로 전개 목표를 한 단계 바꾸는 처리 함수를 선언합니다.
    void HandleSailInput(const FInputActionValue& Value);
    // 입력 축 값을 함선 조향으로 전달하는 처리 함수를 선언합니다.
    void HandleTurnInput(const FInputActionValue& Value);
    // 조준 방향을 고정하고 조준 표시를 시작하는 처리 함수를 선언합니다.
    void HandleAimStarted(const FInputActionValue& Value);
    // 조준 상태를 해제하고 가려 둔 선체 요소를 복원하는 처리 함수를 선언합니다.
    void HandleAimCompleted(const FInputActionValue& Value);
    // 현재 닻 상태에 따라 올리기와 내리기를 전환하는 처리 함수를 선언합니다.
    void HandleAnchorToggle(const FInputActionValue& Value);
    // 휠 입력 방향에 맞춰 카메라 줌을 바꾸는 처리 함수를 선언합니다.
    void HandleZoomInput(const FInputActionValue& Value);
    // 마우스 입력을 조준 각도 또는 일반 시점에 반영하는 처리 함수를 선언합니다.
    void HandleLookInput(const FInputActionValue& Value);
    // 통 회수를 우선하고 대상이 없을 때 하선하는 상호작용 처리 함수를 선언합니다.
    void HandleExitShip(const FInputActionValue& Value);

// ── 현장 복구(뒤집힘·끼임) ──
protected:
    // 현장 복구를 다시 쓸 수 있을 때까지의 대기 시간(초)을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Movement|Reset", meta = (ClampMin = "0.0", Units = "s"))
    // 현장 복구 쿨다운을 10초로 설정합니다.
    float ResetCooldownSeconds = 10.f;
    // 복구 후 선체 루트를 평균 수면보다 얼마나 높이 둘지(cm) 클래스 기본값에서 조절할 수 있게 노출합니다. 음수면 수면 아래입니다.
    UPROPERTY(EditDefaultsOnly, Category = "Movement|Reset", meta = (Units = "cm"))
    // 선체 루트의 수면 대비 높이를 0cm로 설정합니다(정상 부유 시 루트 높이에 맞춰 조정).
    float ResetRootHeightAboveWater = 0.f;
    // 현재 위치가 막혔을 때 차례로 찾아볼 주변 거리(cm) 목록을 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Movement|Reset")
    // 주변 탐색 거리 목록을 10m·20m·40m로 설정합니다.
    TArray<float> ResetSearchRadii = { 1000.f, 2000.f, 4000.f };
    // 거리마다 찾아볼 방향 수를 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Movement|Reset", meta = (ClampMin = "1", ClampMax = "32"))
    // 거리마다 8방향을 찾아보도록 설정합니다.
    int32 ResetSearchDirections = 8;
    // 수면 아래로 이 깊이(cm) 안에 지형이 있으면 육지·얕은 곳으로 보고 후보에서 뺍니다.
    UPROPERTY(EditDefaultsOnly, Category = "Movement|Reset", meta = (ClampMin = "0.0", Units = "cm"))
    // 최소 물 깊이를 400cm로 설정합니다.
    float ResetMinWaterDepth = 400.f;
    // 수면 위로 이 높이(cm)부터 아래로 지형을 검사해 수면 위로 솟은 섬·부두도 후보에서 뺍니다.
    UPROPERTY(EditDefaultsOnly, Category = "Movement|Reset", meta = (ClampMin = "0.0", Units = "cm"))
    // 지형 검사 시작 높이를 수면 위 5000cm로 설정합니다.
    float ResetLandProbeHeight = 5000.f;
    // 마지막 현장 복구 성공 시각(월드 시간)을 보관하며 음수는 아직 사용하지 않음을 뜻합니다.
    double LastShipResetTime = -1.0;
    // 현재 위치부터 주변 거리·방향 순서로 겹치지 않는 깊은 수면 위치를 찾는 처리 함수를 선언합니다.
    bool FindShipResetLocation(const FRotator& Rotation, FVector& OutLocation, FString& OutFailReason);

// ── 승하선과 조종권 ──
public:
    // 캐릭터 상태를 보관하고 배로 조종권을 전환하는 처리 함수를 선언합니다.
    void BoardShip(APlayerCharacter* BoardingPlayer);
    // 안전한 갑판 위치로 캐릭터와 조종권을 복귀시키는 처리 함수를 선언합니다.
    void ExitShip();

    // 배 옆 범위 박스 안에서 수영 중인 캐릭터만 이 탑승 경로를 사용할 수 있습니다.
    bool CanBoardFromWater(const APlayerCharacter* Player) const;

    // 실제 선체 충돌 형상으로 지정 위치·회전의 겹침을 조회합니다(항구 이어하기·배 불러오기·현장 복구 공용).
    // 선체를 조회할 수 없으면 거짓을 반환하고, 막는 물체가 있으면 bOutBlocked와 그 이름을 채웁니다.
    bool QueryHullPlacement(const FVector& Location, const FRotator& Rotation, const TArray<AActor*>& ExtraIgnoredActors,
        // 전체 겹침 결과·막힘 여부·막은 액터 이름을 출력 참조로 돌려주는 선언을 마칩니다.
        TArray<FOverlapResult>& OutOverlaps, bool& bOutBlocked, FString& OutBlockerName) const;

    // ESC 메뉴의 "함선 재배치" 버튼용: 보행·조종 상태와 관계없이 월드의 플레이어 배를 찾아 근처 빈 수면에 똑바로 다시 놓습니다.
    // 실패하면 거짓과 함께 FailReason에 안내 문구를 돌려줍니다(쿨다운·파괴·갑판 위 캐릭터·빈 수면 없음 등).
    UFUNCTION(BlueprintCallable, Category = "Ship|Reset", meta = (WorldContext = "WorldContextObject"))
    // 월드의 유일한 플레이어 배를 찾아 현장 재배치를 요청하는 정적 함수를 선언합니다.
    static bool ResetPlayerShipNearby(const UObject* WorldContextObject, FString& FailReason);

    // 쿨다운·파괴·갑판 위 캐릭터를 확인한 뒤 이 배를 근처 빈 수면에 똑바로 다시 놓는 처리 함수를 선언합니다.
    bool TryResetShipNearby(FString& FailReason);

// 파생 클래스에서 사용할 구성 요소와 내부 처리의 보호 범위를 시작합니다.
protected:
    // 수면 높이에서 선체 주변으로 크기와 위치를 조절합니다. 배나 플레이어를 막지 않는 겹침 범위입니다.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Boarding")
    // 수영 중 배 옆에서 탑승할 수 있는 범위 박스를 보관할 변수를 선언합니다.
    UBoxComponent* WaterBoardingArea;

    // 캐릭터 캡슐로 보행 가능하고 비어 있는 갑판 위치를 찾는 처리 함수를 정의합니다.
    bool FindSafeDeckLocation(APlayerCharacter* Player, const FVector& DesiredFeet,
        // 안전 위치·갑판 충돌·실패 이유를 출력 참조로 돌려주는 갑판 검사 선언을 마칩니다.
        FVector& OutLocation, FHitResult& OutDeckHit, FString& OutFailReason) const;

    // 이번 승선이 수영 상태에서 이루어졌는지 여부를 계산해 보관합니다.
    bool bBoardedFromWater = false;

    // 해상 탑승에는 필수이며 일반 갑판 탑승에는 선택 사항입니다. 원점은 발 위치입니다.
    UPROPERTY(VisibleAnywhere, Category = "Boarding")
    // 해상 탑승과 지정 하선에 사용할 갑판 발 위치 마커를 보관할 변수를 선언합니다.
    UArrowComponent* DisembarkPoint;

    // 일반 승선 후에도 지정 갑판 마커로 하선할지 여부를 클래스 기본값에서 조절할 수 있게 노출합니다.
    UPROPERTY(EditDefaultsOnly, Category = "Boarding")
    // 일반 승선 후에도 지정 갑판 마커로 하선할지 여부를 계산해 보관합니다.
    bool bUseCustomDisembarkPoint = false;

    // 움직이는 배를 기준으로 기억한 승선 시 발 위치를 계산해 보관합니다.
    FVector BoardingFeetLocal = FVector::ZeroVector;

    // 배에 탑승해 숨겨 둔 플레이어 캐릭터를 가비지 수집이 추적하는 언리얼 속성으로 등록합니다.
    UPROPERTY()
    // 배에 탑승해 숨겨 둔 플레이어 캐릭터를 계산해 보관합니다.
    APlayerCharacter* BoardedPlayer = nullptr;

// 종료 블록: 카메라·조준·승하선·통 회수를 담당하는 플레이어 함선 폰 클래스를 선언합니다.
};
