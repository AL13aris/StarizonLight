// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Player/Interactable.h"
#include "BaseNPC.generated.h"

UCLASS()
class GAMECAPSTONE_API ABaseNPC : public ACharacter, public IInteractable
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ABaseNPC();


protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// IInteractable 구현 — OnInteract_Implementation을 override
	virtual void OnInteract_Implementation(AActor* InstigatorActor) override;

	UFUNCTION(BlueprintCallable, Category = "NPC")
	void ZoomToNPC();

	UPROPERTY(EditDefaultsOnly, Category = "NPC")
	TSubclassOf<class UUserWidget> DialogueWidgetClass;

};
