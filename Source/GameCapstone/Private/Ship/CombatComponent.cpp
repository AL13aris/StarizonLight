// Fill out your copyright notice in the Description page of Project Settings.


#include "Ship/CombatComponent.h"
#include "Ship/Damageable.h"

// Sets default values for this component's properties
UCombatComponent::UCombatComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void UCombatComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
}


// Called every frame
void UCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

void UCombatComponent::ApplyDamage(float Amount)
{
	CurrentHealth -= Amount;

	CurrentHealth = FMath::Max(CurrentHealth, 0);

	if (CurrentHealth <= 0)
	{
		if (GetOwner() && GetOwner()->Implements<UDamageable>())
		{
			IDamageable::Execute_OnDestroyed(GetOwner());
		}
	}
}

float UCombatComponent::CalculateHitChance(float Distance) const
{
	float HitChance = 90 - (0.25 * Distance);
	HitChance = FMath::Max(HitChance, 40.f);

	return HitChance;
}

float UCombatComponent::GetAccuracyBonus(int32 CombatLevel) const
{
	float BonusLevel = CombatLevel * 1;

	BonusLevel = FMath::Min(BonusLevel, 20.f);


	return BonusLevel;
}

