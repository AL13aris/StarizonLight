#include "ShipPawn.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "Engine/Engine.h"

AShipPawn::AShipPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	ShipMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShipMesh"));
	SetRootComponent(ShipMesh);
	ShipMesh->SetSimulatePhysics(true);

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(ShipMesh);
	SpringArm->TargetArmLength = 1500.f;
	SpringArm->SetRelativeRotation(FRotator(-25.f, 0.f, 0.f));
	SpringArm->bEnableCameraLag = true;
	SpringArm->bDoCollisionTest = false;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm);

	// [삭제 예정] 배 자동 빙의 — 6.1 BoardShip()/ExitShip()과 충돌, 탑승 시점에 명시적으로 Possess 하도록 변경 예정
	AutoPossessPlayer = EAutoReceiveInput::Player0;
}

void AShipPawn::BeginPlay()
{
	Super::BeginPlay();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (ShipMappingContext)
			{
				Subsystem->AddMappingContext(ShipMappingContext, 0);
			}
		}
	}
}

void AShipPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!ShipMesh || !ShipMesh->IsSimulatingPhysics())
	{
		return;
	}

	// 풍향 보정 배율 계산
	ApplyWindModifier(DeltaTime);

	// 전진/후진
	// 뱃머리 방향 수평화
	FVector ForwardDir = GetActorForwardVector();
	ForwardDir.Z = 0.f;
	ForwardDir.Normalize();

	// 현재 수평 속도
	const FVector CurrentVel = ShipMesh->GetPhysicsLinearVelocity();
	const FVector HorizontalVel = FVector(CurrentVel.X, CurrentVel.Y, 0.f);

	// 최대 속도 제한: 아직 최대속도 안 넘었을 때만 힘을 가함
	const float MaxAllowedSpeed = MaxSpeed * CurrentWindMultiplier;
	if (HorizontalVel.Size() < MaxAllowedSpeed || CurrentSailPower == 0.f)
	{
		const FVector Force = ForwardDir * CurrentSailPower * MoveForce;
		ShipMesh->AddForce(Force);
	}

	// 좌우 회전
	FVector AngVel = ShipMesh->GetPhysicsAngularVelocityInDegrees();
	AngVel.Z = CurrentTurnInput * TurnSpeed;
	ShipMesh->SetPhysicsAngularVelocityInDegrees(AngVel);

	// 디버그
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(1, 0.f, FColor::Orange,
			FString::Printf(TEXT("WindMultiplier: %.2f"), CurrentWindMultiplier));
		GEngine->AddOnScreenDebugMessage(2, 0.f, FColor::Green,
			FString::Printf(TEXT("Speed: %.0f / %.0f"), HorizontalVel.Size(), MaxAllowedSpeed));
	}
}

void AShipPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (ThrottleAction)
		{
			EIC->BindAction(ThrottleAction, ETriggerEvent::Triggered, this, &AShipPawn::OnThrottle);
			EIC->BindAction(ThrottleAction, ETriggerEvent::Completed, this, &AShipPawn::OnThrottleCompleted);
		}
		if (TurnAction)
		{
			EIC->BindAction(TurnAction, ETriggerEvent::Triggered, this, &AShipPawn::OnTurn);
			EIC->BindAction(TurnAction, ETriggerEvent::Completed, this, &AShipPawn::OnTurnCompleted);
		}
	}
}

//입력 콜백

void AShipPawn::OnThrottle(const FInputActionValue& Value)
{
	SetSailPower(Value.Get<float>());
}

void AShipPawn::OnThrottleCompleted(const FInputActionValue& Value)
{
	CurrentSailPower = 0.f;
}

void AShipPawn::OnTurn(const FInputActionValue& Value)
{
	Turn(Value.Get<float>());
}

void AShipPawn::OnTurnCompleted(const FInputActionValue& Value)
{
	CurrentTurnInput = 0.f;
}

void AShipPawn::SetSailPower(float Value)
{
	CurrentSailPower = FMath::Clamp(Value, -1.f, 1.f);
}

void AShipPawn::Turn(float Value)
{
	CurrentTurnInput = FMath::Clamp(Value, -1.f, 1.f);
}

void AShipPawn::ApplyWindModifier(float DeltaTime)
{
	const FVector WindDir = FRotationMatrix(FRotator(0.f, WindDirectionYaw, 0.f)).GetUnitAxis(EAxis::X);

	FVector ForwardDir = GetActorForwardVector();
	ForwardDir.Z = 0.f;
	ForwardDir.Normalize();

	const float Dot = FVector::DotProduct(ForwardDir, WindDir);

	const float TargetMultiplier = FMath::GetMappedRangeValueClamped(
		FVector2D(-1.f, 1.f),
		FVector2D(MinWindPenalty, MaxWindBonus),
		Dot
	);

	CurrentWindMultiplier = FMath::FInterpTo(CurrentWindMultiplier, TargetMultiplier, DeltaTime, 2.f);
}