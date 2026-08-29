// Fill out your copyright notice in the Description page of Project Settings.

#include "Player/PlayerCharacter.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/SphereComponent.h" 
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Player/Interactable.h"
#include "Player/InventorySubsystem.h"
#include "SystemManager/StarizonGameInstance.h"
#include "SystemManager/WorldTimeSubsystem.h"

// Sets default values
APlayerCharacter::APlayerCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	CameraArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
	
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));

	InteractionDetector = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionDetector"));

	CameraArm->SetupAttachment(RootComponent);

	FollowCamera->SetupAttachment(CameraArm);

	InteractionDetector->SetupAttachment(RootComponent);

	InteractionDetector->SetSphereRadius(150.f);

	InteractionDetector->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	CameraArm->TargetArmLength = 300.0f;  // 카메라가 캐릭터로부터 얼마나 떨어질지
	CameraArm->bUsePawnControlRotation = true;  // 컨트롤러(마우스) 회전을 따라가게

	InteractionDetector->OnComponentBeginOverlap.AddDynamic(this, &APlayerCharacter::OnOverlapBegin);
	InteractionDetector->OnComponentEndOverlap.AddDynamic(this, &APlayerCharacter::OnOverlapEnd);

}

// Called when the game starts or when spawned
void APlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void APlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void APlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}
	// 3단계: 함수 바인딩
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Move, Look — Triggered (누르고 있는 동안 계속)
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Move);
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Look);

		// Interact — Triggered
		EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &APlayerCharacter::Interact);

		// Jump — Started/Completed (누를 때/뗄 때, DoJumpStart/DoJumpEnd로)
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &APlayerCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &APlayerCharacter::DoJumpEnd);
	}

}

void APlayerCharacter::Move(const FInputActionValue& Value)
{
	FVector2D MovementVector = Value.Get<FVector2D>();

	DoMove(MovementVector.X, MovementVector.Y);
}

void APlayerCharacter::Look(const FInputActionValue& Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void APlayerCharacter::Interact()
{
	if (CurrentInteractable != nullptr)
	{
		IInteractable::Execute_OnInteract(CurrentInteractable, this);
	}
}

void APlayerCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		//컨트롤러의 회전값 Yaw 가져오기

		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		//회전 기준으로 앞 방향 오른쪽 방향 구하기
		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void APlayerCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(-Pitch);
	}

}

void APlayerCharacter::DoJumpStart()
{
	Super::Jump();
}

void APlayerCharacter::DoJumpEnd()
{
	Super::StopJumping();
}

void APlayerCharacter::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (OtherActor && OtherActor->Implements<UInteractable>())
	{
		CurrentInteractable = OtherActor;
	}

}

void APlayerCharacter::OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (OtherActor == CurrentInteractable)
	{
		CurrentInteractable = nullptr;
	}
}

// ===== 디버그 콘솔 명령 (테스트 전용) =====

void APlayerCharacter::Debug_AddItem(FName ItemID, int32 Qty)
{
	UInventorySubsystem* Inv = GetGameInstance() ? GetGameInstance()->GetSubsystem<UInventorySubsystem>() : nullptr;
	if (!Inv)
	{
		UE_LOG(LogTemp, Error, TEXT("Debug_AddItem: InventorySubsystem 없음"));
		return;
	}
	Inv->AddItem(ItemID, Qty);
	UE_LOG(LogTemp, Log, TEXT("Debug_AddItem: %s +%d (현재 %d)"), *ItemID.ToString(), Qty, Inv->GetItemCount(ItemID));
}

void APlayerCharacter::Debug_PrintInventory()
{
	UInventorySubsystem* Inv = GetGameInstance() ? GetGameInstance()->GetSubsystem<UInventorySubsystem>() : nullptr;
	if (!Inv)
	{
		UE_LOG(LogTemp, Error, TEXT("Debug_PrintInventory: InventorySubsystem 없음"));
		return;
	}
	UE_LOG(LogTemp, Log, TEXT("===== 인벤토리 ====="));
	for (const FItemSlot& Slot : Inv->GetAllItems())
	{
		UE_LOG(LogTemp, Log, TEXT("  %s x%d (거래품=%s)"), *Slot.ItemID.ToString(), Slot.Quantity, Slot.bIsTradeGood ? TEXT("O") : TEXT("X"));
	}
	UE_LOG(LogTemp, Log, TEXT("==================="));
}

void APlayerCharacter::Debug_CompleteQuest(FName MerchantID)
{
	UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
	if (!GI)
	{
		UE_LOG(LogTemp, Error, TEXT("Debug_CompleteQuest: StarizonGameInstance 아님"));
		return;
	}
	FQuestData Completed;
	FString FailReason;
	const bool bOK = GI->TryCompleteQuest(MerchantID, Completed, FailReason);
	UE_LOG(LogTemp, Log, TEXT("Debug_CompleteQuest(%s): %s%s"),
		*MerchantID.ToString(), bOK ? TEXT("성공") : TEXT("실패 - "), bOK ? TEXT("") : *FailReason);
}

void APlayerCharacter::Debug_SkipDay(int32 Days)
{
	UWorldTimeSubsystem* Time = GetGameInstance() ? GetGameInstance()->GetSubsystem<UWorldTimeSubsystem>() : nullptr;
	if (!Time)
	{
		UE_LOG(LogTemp, Error, TEXT("Debug_SkipDay: WorldTimeSubsystem 없음"));
		return;
	}
	Time->AdvanceDays(FMath::Max(1, Days));
	UE_LOG(LogTemp, Log, TEXT("Debug_SkipDay: %d일 경과 → 현재 Day %d"), FMath::Max(1, Days), Time->GetCurrentDay());
}

