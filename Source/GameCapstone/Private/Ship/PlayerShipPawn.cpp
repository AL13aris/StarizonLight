// Fill out your copyright notice in the Description page of Project Settings.


#include "Ship/PlayerShipPawn.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "GameFramework/PlayerController.h"
#include "Player/PlayerCharacter.h"

APlayerShipPawn::APlayerShipPawn()
{
    CameraArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
    CameraArm->SetupAttachment(RootComponent); // AShipBase 생성자에서 RootComponent가 이미 ShipMesh로 설정돼 있어야 함
    CameraArm->TargetArmLength = MaxZoomDistance;
    CameraArm->bUsePawnControlRotation = true;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraArm, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;

}

void APlayerShipPawn::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (CameraArm)
    {
        CameraArm->TargetArmLength = FMath::FInterpTo(CameraArm->TargetArmLength, TargetZoomDistance, DeltaTime, ZoomInterpSpeed);
    }
}

void APlayerShipPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        EnhancedInput->BindAction(IA_Sail, ETriggerEvent::Started, this, &APlayerShipPawn::HandleSailInput); // Triggered → Started
        EnhancedInput->BindAction(IA_Turn, ETriggerEvent::Triggered, this, &APlayerShipPawn::HandleTurnInput);
        EnhancedInput->BindAction(IA_Turn, ETriggerEvent::Completed, this, &APlayerShipPawn::HandleTurnInput); // 추가 — 놓으면 값 0으로 들어옴
        EnhancedInput->BindAction(IA_FireCannon, ETriggerEvent::Started, this, &APlayerShipPawn::FireAimedCannon);
        EnhancedInput->BindAction(IA_Aim, ETriggerEvent::Started, this, &APlayerShipPawn::HandleAimStarted);
        EnhancedInput->BindAction(IA_Aim, ETriggerEvent::Completed, this, &APlayerShipPawn::HandleAimCompleted);
        EnhancedInput->BindAction(IA_Anchor, ETriggerEvent::Started, this, &APlayerShipPawn::HandleAnchorToggle);
        EnhancedInput->BindAction(IA_Zoom, ETriggerEvent::Triggered, this, &APlayerShipPawn::HandleZoomInput);
        EnhancedInput->BindAction(IA_Look, ETriggerEvent::Triggered, this, &APlayerShipPawn::HandleLookInput);
        EnhancedInput->BindAction(IA_Interact, ETriggerEvent::Started, this, &APlayerShipPawn::HandleExitShip);
    }

    // 배를 Possess하는 시점에 입력 매핑 컨텍스트도 배용으로 전환
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
        {
            Subsystem->AddMappingContext(ShipMappingContext, 0);
        }
    }
}

void APlayerShipPawn::OnInteract_Implementation(AActor* InstigatorActor)
{
    if (APlayerCharacter* Player = Cast<APlayerCharacter>(InstigatorActor))
    {
        BoardShip(Player);
    }
}

void APlayerShipPawn::ZoomIn()
{
    TargetZoomDistance = FMath::Clamp(TargetZoomDistance - ZoomStep, MinZoomDistance, MaxZoomDistance);
}

void APlayerShipPawn::ZoomOut()
{
    TargetZoomDistance = FMath::Clamp(TargetZoomDistance + ZoomStep, MinZoomDistance, MaxZoomDistance);
}

void APlayerShipPawn::ResetZoom()
{
    TargetZoomDistance = MaxZoomDistance;
}

void APlayerShipPawn::FireAimedCannon()
{
    const FVector ShipForward = GetActorForwardVector();
    const FVector CameraForward = FollowCamera ? FollowCamera->GetForwardVector() : ShipForward;
    const float Side = FVector::CrossProduct(ShipForward, CameraForward).Z;

    const FRotator AimOffset(AimPitchOffset, AimYawOffset, 0.f);

    if (Side >= 0.f)
    {
        FireCannonRight(AimOffset);
    }
    else
    {
        FireCannonLeft(AimOffset);
    }
}


void APlayerShipPawn::BoardShip(APlayerCharacter* BoardingPlayer)
{
    if (!BoardingPlayer || BoardedPlayer)
    {
        return; // 이미 누가 타고 있으면 무시
    }

    BoardedPlayer = BoardingPlayer;

    // 애니메이션 없이 숨김 처리
    BoardedPlayer->SetActorHiddenInGame(true);
    BoardedPlayer->SetActorEnableCollision(false);
    BoardedPlayer->SetActorTickEnabled(false);

    if (APlayerController* PC = Cast<APlayerController>(BoardedPlayer->GetController()))
    {
        PC->Possess(this); // 이 시점에 SetupPlayerInputComponent가 다시 호출되며 ShipMappingContext가 추가됨
    }
}

void APlayerShipPawn::ExitShip()
{
    if (!BoardedPlayer)
    {
        return;
    }

    APlayerController* PC = Cast<APlayerController>(GetController());

    // 플레이어를 배 위치 근처로 이동시켜서 재소환 (안 하면 예전 위치에서 갑자기 나타남)
    const FVector ExitLocation = GetActorLocation() + GetActorForwardVector() * 200.f + FVector(0.f, 0.f, 100.f);
    BoardedPlayer->SetActorLocation(ExitLocation);

    BoardedPlayer->SetActorHiddenInGame(false);
    BoardedPlayer->SetActorEnableCollision(true);
    BoardedPlayer->SetActorTickEnabled(true);

    if (PC)
    {
        if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
        {
            Subsystem->RemoveMappingContext(ShipMappingContext);
        }

        PC->Possess(BoardedPlayer);
    }

    BoardedPlayer = nullptr;
}

void APlayerShipPawn::HandleSailInput(const FInputActionValue& Value)
{
    const float Direction = Value.Get<float>(); // W=+1, S=-1
    SetSailPower(TargetSailPower + Direction * SailStepSize);
}

void APlayerShipPawn::HandleTurnInput(const FInputActionValue& Value)
{
    Turn(Value.Get<float>());
}

void APlayerShipPawn::HandleAimStarted(const FInputActionValue& Value)
{
    bIsAiming = true;
    OnAimStateChanged(true);
}

void APlayerShipPawn::HandleAimCompleted(const FInputActionValue& Value)
{
    bIsAiming = false;
    AimYawOffset = 0.f;
    AimPitchOffset = 0.f;
    OnAimStateChanged(false);
}

void APlayerShipPawn::HandleAnchorToggle(const FInputActionValue& Value)
{
    if (bIsAnchorLowered)
    {
        RaiseAnchor();
    }
    else
    {
        DropAnchor();
    }
}

void APlayerShipPawn::HandleZoomInput(const FInputActionValue& Value)
{
    const float ScrollValue = Value.Get<float>();
    if (ScrollValue > 0.f)
    {
        ZoomIn();
    }
    else if (ScrollValue < 0.f)
    {
        ZoomOut();
    }
}

void APlayerShipPawn::HandleLookInput(const FInputActionValue& Value)
{
    const FVector2D LookAxis = Value.Get<FVector2D>();

    if (bIsAiming)
    {
        const float DeltaTime = GetWorld()->GetDeltaSeconds();
        AimYawOffset = FMath::Clamp(AimYawOffset + LookAxis.X * AimAdjustSpeed * DeltaTime, -AimAdjustRange, AimAdjustRange);
        AimPitchOffset = FMath::Clamp(AimPitchOffset - LookAxis.Y * AimAdjustSpeed * DeltaTime, -AimAdjustRange, AimAdjustRange);
        OnAimTrajectoryUpdated(AimYawOffset, AimPitchOffset);
    }
    else
    {
        AddControllerYawInput(LookAxis.X);
        AddControllerPitchInput(-LookAxis.Y);
    }
}

void APlayerShipPawn::HandleExitShip(const FInputActionValue& Value)
{
    ExitShip();
}
