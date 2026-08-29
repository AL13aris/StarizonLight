#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "InputActionValue.h"
#include "ShipPawn.generated.h"

class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;

UCLASS()
class GAMECAPSTONE_API AShipPawn : public APawn
{
	GENERATED_BODY()

public:
	AShipPawn();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	//컴포넌트

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Components")
	TObjectPtr<UStaticMeshComponent> ShipMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Components")
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Components")
	TObjectPtr<UCameraComponent> Camera;

	//입력

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship|Input")
	TObjectPtr<UInputMappingContext> ShipMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship|Input")
	TObjectPtr<UInputAction> ThrottleAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship|Input")
	TObjectPtr<UInputAction> TurnAction;


	// 전진 추진력
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Movement")
	float MoveForce = 800000.f;

	// 최대 전진 속도 제한
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Movement")
	float MaxSpeed = 1500.f;

	// 회전 속도
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Movement")
	float TurnSpeed = 30.f;

	//바람

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Wind")
	float WindDirectionYaw = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Wind")
	float MaxWindBonus = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Wind")
	float MinWindPenalty = 0.5f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Wind")
	float CurrentWindMultiplier = 1.f;

	//상태 값

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Movement")
	float CurrentSailPower = 0.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Movement")
	float CurrentTurnInput = 0.f;

	UFUNCTION(BlueprintCallable, Category = "Ship")
	void SetSailPower(float Value);

	UFUNCTION(BlueprintCallable, Category = "Ship")
	void Turn(float Value);

	UFUNCTION(BlueprintCallable, Category = "Ship")
	void ApplyWindModifier(float DeltaTime);

private:
	void OnThrottle(const FInputActionValue& Value);
	void OnThrottleCompleted(const FInputActionValue& Value);
	void OnTurn(const FInputActionValue& Value);
	void OnTurnCompleted(const FInputActionValue& Value);
};