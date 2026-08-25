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
    float AimYawOffset = 0.f;
    float AimPitchOffset = 0.f;

    void FireAimedCannon();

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
