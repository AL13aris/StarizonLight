// Fill out your copyright notice in the Description page of Project Settings.


#include "NPC/BaseNPC.h"
#include "Blueprint/UserWidget.h"

// Sets default values
ABaseNPC::ABaseNPC()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void ABaseNPC::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void ABaseNPC::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ABaseNPC::OnInteract_Implementation(AActor* InstigatorActor)
{
	ZoomToNPC();
	// 이후 구체적인 대화 시작은 자식 클래스(AMerchantNPC, AMainQuestNPC)가 처리
}

void ABaseNPC::ZoomToNPC()
{
	UE_LOG(LogTemp, Log, TEXT("ZoomToNPC 호출됨: %s"), *GetName());
	// 1. DialogueWidgetClass가 실제로 할당되어 있는지 확인 (없으면 그냥 리턴)
	
	if (DialogueWidgetClass)
	{
		// 2. CreateWidget(플레이어의 컨트롤러, DialogueWidgetClass)로 위젯 인스턴스 생성
		UUserWidget* DialogueWidget = CreateWidget<UUserWidget>(GetWorld(), DialogueWidgetClass);
		if (DialogueWidget)
		{
			// 3. 생성된 위젯의 AddToViewport() 호출해서 화면에 띄움
			DialogueWidget->AddToViewport();
		}
	}
  
  

}


