// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CombatComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class GAMECAPSTONE_API UCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UCombatComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	float CurrentHealth = 600.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	float MaxHealth = 600.f;


	UFUNCTION(BlueprintCallable, Category = "Combat")
	void ApplyDamage(float Amount);

	UFUNCTION(BlueprintPure, Category = "Combat")
	float CalculateHitChance(float Distance) const;

	UFUNCTION(BlueprintPure, Category = "Combat")
	float GetAccuracyBonus(int32 CombatLevel) const;


		
};
