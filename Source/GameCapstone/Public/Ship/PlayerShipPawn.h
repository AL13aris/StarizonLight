// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Ship/ShipBase.h"
#include "Player/Interactable.h"
#include "PlayerShipPawn.generated.h"

/**
 * 
 */
class USpringArmComponent;
class UCameraComponent;
class UArrowComponent;
class APlayerCharacter;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

UCLASS()
class GAMECAPSTONE_API APlayerShipPawn : public AShipBase, public IInteractable
{
	GENERATED_BODY()

public:
    APlayerShipPawn();

public:
    virtual void Tick(float DeltaTime) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    // ---- IInteractable ----
    virtual void OnInteract_Implementation(AActor* InstigatorActor) override;

    // ================= Components =================
protected:
    UPROPERTY(VisibleAnywhere, Category = "Camera")
    USpringArmComponent* CameraArm;

    UPROPERTY(VisibleAnywhere, Category = "Camera")
    UCameraComponent* FollowCamera;

    // 조준 카메라 마커 — 뷰포트에서 이 화살표를 원하는 위치/방향으로 옮기면 조준 시 카메라가 여기로 이동.
    // 우현 기준. 좌현 발사면 자동 미러(Y·Yaw·Roll 부호 반전).
    UPROPERTY(VisibleAnywhere, Category = "Camera")
    UArrowComponent* AimCameraArrow;

    // ================= Camera Zoom =================
public:
    void ZoomIn();
    void ZoomOut();
    void ResetZoom();

protected:
    UPROPERTY(EditDefaultsOnly, Category = "Camera")
    float ZoomStep = 500.f;
    UPROPERTY(EditDefaultsOnly, Category = "Camera")
    float MinZoomDistance = 3000.f;
    UPROPERTY(EditDefaultsOnly, Category = "Camera")
    float MaxZoomDistance = 6500.f;
    UPROPERTY(EditDefaultsOnly, Category = "Camera")
    float ZoomInterpSpeed = 5.f;

    float TargetZoomDistance = 6500.f;

    // ── 조준(IA_Aim) 중 카메라 ──
    // 조준하면 FollowCamera가 AimCameraArrow(발사하는 쪽, 좌현은 자동 미러) 위치/방향으로 이동.
    // 마우스로 조준 조절 시 그 위에 AimYaw/PitchOffset(±AimAdjustRange) 추가.
    UPROPERTY(EditDefaultsOnly, Category = "Camera")
    float AimCameraBlendSpeed = 6.f;      // 전환 속도

    float AimBlend = 0.f;                 // 0=평상시, 1=완전 조준뷰 (Tick에서 보간)

    // ================= Movement Input =================
protected:
    UPROPERTY(EditDefaultsOnly, Category = "Movement")
    float SailStepSize = 0.25f;

    // ================= Combat / Aiming =================
protected:
    UPROPERTY(EditDefaultsOnly, Category = "Combat")
    float AimAdjustRange = 15.f; // 좌우/상하 조준 가능 각도(도), 임시값

    UPROPERTY(EditDefaultsOnly, Category = "Combat")
    float AimAdjustSpeed = 60.f; // 마우스 입력 대비 조준 이동 속도, 임시값

    bool bIsAiming = false;
    bool bAimingRightSide = true;   // 조준 시작 시점의 좌/우현 판별을 고정 (오버헤드 카메라에선 실시간 판별 불가)
    float AimYawOffset = 0.f;
    float AimPitchOffset = 0.f;

    void FireAimedCannon();

    // 카메라 시선이 배 기준 우현 쪽인지 (CrossProduct(ShipForward, CameraForward).Z 부호)
    bool IsCameraOnRightSide() const;

    // 조준 중 시야를 가리는 컴포넌트 숨김/복원.
    // BP에서 거슬리는 메시(밧줄/삭구/마스트 등)에 컴포넌트 태그 "HideOnAim"을 달면 대상이 됨.
    void SetAimObstructionHidden(bool bShouldHide);

    // 블루프린트 쪽 UI(궤적선 위젯)가 이 이벤트들을 받아서 표시/숨김/갱신
    UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
    void OnAimStateChanged(bool bNowAiming);

    UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
    void OnAimTrajectoryUpdated(float YawOffset, float PitchOffset);

    // ================= Input Actions / Handlers =================
protected:
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    UInputMappingContext* ShipMappingContext;

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    UInputAction* IA_Sail;
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    UInputAction* IA_Turn;
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    UInputAction* IA_FireCannon;
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    UInputAction* IA_Aim;
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    UInputAction* IA_Anchor;
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    UInputAction* IA_Zoom;
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    UInputAction* IA_Look; // 6.1과 같은 에셋 재사용
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    UInputAction* IA_Interact; // 탑승 중엔 하선(ExitShip)에 재사용

    void HandleSailInput(const FInputActionValue& Value);
    void HandleTurnInput(const FInputActionValue& Value);
    void HandleAimStarted(const FInputActionValue& Value);
    void HandleAimCompleted(const FInputActionValue& Value);
    void HandleAnchorToggle(const FInputActionValue& Value);
    void HandleZoomInput(const FInputActionValue& Value);
    void HandleLookInput(const FInputActionValue& Value);
    void HandleExitShip(const FInputActionValue& Value);

    // ================= Board / Possess =================
public:
    void BoardShip(APlayerCharacter* BoardingPlayer);
    void ExitShip();

protected:
    UPROPERTY()
    APlayerCharacter* BoardedPlayer = nullptr;

};
