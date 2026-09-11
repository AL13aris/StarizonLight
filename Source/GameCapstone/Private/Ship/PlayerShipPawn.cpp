// Fill out your copyright notice in the Description page of Project Settings.


#include "Ship/PlayerShipPawn.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/ArrowComponent.h"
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

    // 조준 카메라 마커 (우현 기준). 뷰포트에서 옮겨서 위치/방향 조정.
    AimCameraArrow = CreateDefaultSubobject<UArrowComponent>(TEXT("AimCameraArrow"));
    AimCameraArrow->SetupAttachment(RootComponent);
    AimCameraArrow->SetRelativeLocationAndRotation(FVector(300.f, 700.f, 150.f), FRotator(-12.f, 90.f, 0.f));
    // 게임 중엔 안 그려짐(bHiddenInGame 기본 true). 런타임에 트랜스폼만 읽으므로 컴포넌트 자체는 유지.
#if WITH_EDITORONLY_DATA
    AimCameraArrow->ArrowColor = FColor(80, 180, 255);
    AimCameraArrow->ArrowSize = 2.f;
#endif
}

void APlayerShipPawn::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!CameraArm)
    {
        return;
    }

    // 조준 상태에 따라 0↔1 보간
    AimBlend = FMath::FInterpTo(AimBlend, bIsAiming ? 1.f : 0.f, DeltaTime, AimCameraBlendSpeed);

    // 스프링암 줌 거리는 항상 보간 (조준 중엔 카메라가 암에서 떨어져 나가므로 결과엔 영향 없음)
    CameraArm->TargetArmLength = FMath::FInterpTo(CameraArm->TargetArmLength, TargetZoomDistance, DeltaTime, ZoomInterpSpeed);

    if (AimBlend > KINDA_SMALL_NUMBER && AimCameraArrow)
    {
        // 조준 중(또는 복귀 중) — FollowCamera를 스프링암 소켓 ↔ 조준 화살표 위치 사이로 이동.
        // 화살표의 배 로컬 트랜스폼을 발사 쪽에 맞게 미러
        FTransform LocalXform = AimCameraArrow->GetRelativeTransform();
        if (!bAimingRightSide)
        {
            FVector L = LocalXform.GetLocation();  L.Y = -L.Y;
            FRotator R = LocalXform.Rotator();     R.Yaw = -R.Yaw; R.Roll = -R.Roll;
            LocalXform.SetLocation(L);
            LocalXform.SetRotation(R.Quaternion());
        }

        // 배 트랜스폼 기준 월드 변환 + 마우스 조준 오프셋
        const FTransform WorldXform = LocalXform * GetActorTransform();
        FRotator AimRot = WorldXform.Rotator();
        AimRot.Yaw   += AimYawOffset;
        AimRot.Pitch += AimPitchOffset;

        const FTransform SocketXform = CameraArm->GetSocketTransform(USpringArmComponent::SocketName);
        const FVector BlendLoc = FMath::Lerp(SocketXform.GetLocation(), WorldXform.GetLocation(), AimBlend);
        const FQuat   BlendRot = FQuat::Slerp(SocketXform.GetRotation(), AimRot.Quaternion(), AimBlend);
        FollowCamera->SetWorldLocationAndRotation(BlendLoc, BlendRot);
    }
    else
    {
        // 평상시 — FollowCamera는 스프링암 소켓에 딱 붙음
        FollowCamera->SetRelativeLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);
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

    // [진단 — 검증 후 제거] BP에서 Input 슬롯이 채워졌는지 확인
    UE_LOG(LogTemp, Warning, TEXT("[Ship Input] IMC=%s | Sail=%s Turn=%s FireCannon=%s Aim=%s Look=%s Anchor=%s Zoom=%s Interact=%s"),
        ShipMappingContext ? TEXT("O") : TEXT("NULL"),
        IA_Sail ? TEXT("O") : TEXT("NULL"), IA_Turn ? TEXT("O") : TEXT("NULL"),
        IA_FireCannon ? TEXT("O") : TEXT("NULL"), IA_Aim ? TEXT("O") : TEXT("NULL"),
        IA_Look ? TEXT("O") : TEXT("NULL"), IA_Anchor ? TEXT("O") : TEXT("NULL"),
        IA_Zoom ? TEXT("O") : TEXT("NULL"), IA_Interact ? TEXT("O") : TEXT("NULL"));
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

bool APlayerShipPawn::IsCameraOnRightSide() const
{
    const FVector ShipForward = GetActorForwardVector();
    const FVector CameraForward = FollowCamera ? FollowCamera->GetForwardVector() : ShipForward;
    return FVector::CrossProduct(ShipForward, CameraForward).Z >= 0.f;
}

void APlayerShipPawn::FireAimedCannon()
{
    // 조준 중이면 시작 시점에 고정한 쪽으로, 아니면 실시간 카메라 방향으로 판별
    const bool bRight = bIsAiming ? bAimingRightSide : IsCameraOnRightSide();

    const FRotator AimOffset(AimPitchOffset, AimYawOffset, 0.f);

    UE_LOG(LogTemp, Warning, TEXT("[FireAimedCannon] 호출됨 → %s (조준중=%d, Yaw=%.1f Pitch=%.1f)"),
        bRight ? TEXT("우현(Right)") : TEXT("좌현(Left)"), bIsAiming, AimYawOffset, AimPitchOffset);

    if (bRight)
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
    bAimingRightSide = IsCameraOnRightSide(); // 조준 시작 시점의 카메라 방향으로 발사 쪽 고정
    AimYawOffset = 0.f;
    AimPitchOffset = 0.f;
    SetAimObstructionHidden(true);
    OnAimStateChanged(true);
    UE_LOG(LogTemp, Warning, TEXT("[Aim] 조준 시작 → %s현. 카메라가 발사 방향으로 전환됨"),
        bAimingRightSide ? TEXT("우") : TEXT("좌"));
}

void APlayerShipPawn::HandleAimCompleted(const FInputActionValue& Value)
{
    bIsAiming = false;
    AimYawOffset = 0.f;
    AimPitchOffset = 0.f;
    SetAimObstructionHidden(false);
    OnAimStateChanged(false);
}

void APlayerShipPawn::SetAimObstructionHidden(bool bShouldHide)
{
    TArray<USceneComponent*> Comps;
    GetComponents<USceneComponent>(Comps);
    for (USceneComponent* C : Comps)
    {
        if (C && C->ComponentHasTag(TEXT("HideOnAim")))
        {
            C->SetVisibility(!bShouldHide, /*bPropagateToChildren=*/true);
        }
    }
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
