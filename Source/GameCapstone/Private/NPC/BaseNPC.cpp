// 프로젝트 설정의 설명 페이지에서 저작권 고지를 작성한다.


// NPC/BaseNPC.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "NPC/BaseNPC.h"
// Blueprint/UserWidget.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Blueprint/UserWidget.h"
// GameFramework/PlayerController.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "GameFramework/PlayerController.h"
// Kismet/GameplayStatics.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Kismet/GameplayStatics.h"

// 액터의 기본값을 초기화한다.
// 기본 NPC의 매 프레임 갱신 설정을 초기화한다.
ABaseNPC::ABaseNPC()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
 	// 이 캐릭터가 매 프레임 Tick을 호출하도록 허용한다. 프레임 갱신이 불필요하면 끌 수 있다.
	// 액터가 매 프레임 Tick을 실행할 수 있도록 허용한다.
	PrimaryActorTick.bCanEverTick = true;

// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 게임 시작 또는 액터 생성 후 초기화를 수행한다.
// 플레이 시작 시 부모 초기화와 이 클래스의 시작 준비를 수행한다.
void ABaseNPC::BeginPlay()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 부모 클래스의 플레이 시작 초기화를 먼저 수행한다.
	Super::BeginPlay();
	
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// NPC 종료 시 현재 대화 위젯을 제거하고 참조를 비운 뒤 부모 종료 처리를 수행한다.
void ABaseNPC::EndPlay(const EEndPlayReason::Type EndPlayReason)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 현재 대화 위젯이 유효할 때만 제거를 시도한다.
	if (IsValid(ActiveDialogueWidget))
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// NPC 종료 시 현재 대화창을 화면과 부모에서 제거한다.
		ActiveDialogueWidget->RemoveFromParent();
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}
	// 정리한 대화 위젯 참조를 비운다.
	ActiveDialogueWidget = nullptr;
	// 정리 후 부모 클래스에도 플레이 종료 사유를 전달한다.
	Super::EndPlay(EndPlayReason);
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 매 프레임 기본 갱신을 수행한다.
// 부모 클래스에 프레임 경과 시간을 전달해 기본 갱신을 이어 간다.
void ABaseNPC::Tick(float DeltaTime)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 프레임 경과 시간을 부모 클래스의 갱신에 전달한다.
	Super::Tick(DeltaTime);

// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 상호작용을 요청한 액터를 받아 NPC 대화 흐름을 시작한다.
void ABaseNPC::OnInteract_Implementation(AActor* InstigatorActor)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 이 NPC의 대화창을 열거나 이미 열린 창을 유지한다.
	ZoomToNPC();
	// 이후 구체적인 대화 시작은 자식 클래스(AMerchantNPC, AMainQuestNPC)가 처리
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 같은 NPC의 대화창 중복을 막고 생성·초기화한 대화 위젯을 화면에 표시한다.
void ABaseNPC::ZoomToNPC()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 대화 진행 또는 재고 갱신의 현재 결과를 지정한 로그 수준으로 출력한다.
	UE_LOG(LogTemp, Log, TEXT("ZoomToNPC 호출됨: %s"), *GetName());
	// 생성할 대화 위젯 클래스가 지정되지 않았는지 확인한다.
	if (!DialogueWidgetClass)
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 대화 진행 또는 재고 갱신의 현재 결과를 지정한 로그 수준으로 출력한다.
		UE_LOG(LogTemp, Warning, TEXT("[NPCDialogue] No DialogueWidgetClass on %s."), *GetName());
		// 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
		return;
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}

	// 유효한 대화창이 이미 화면에 있으면 중복 생성을 막는다.
	if (IsValid(ActiveDialogueWidget) && ActiveDialogueWidget->IsInViewport())
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
		return;
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}

	// 싱글플레이의 소유 컨트롤러를 사용하며 위젯 입력 노드도 같은 컨트롤러를 사용한다.
	// 첫 번째 로컬 플레이어 컨트롤러를 위젯의 소유자로 가져온다.
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	// 위젯을 소유할 플레이어 컨트롤러가 없으면 처리를 끝낸다.
	if (!PC) return;

	// 지정 클래스의 대화 위젯을 플레이어 컨트롤러 소유로 생성한다.
	ActiveDialogueWidget = CreateWidget<UUserWidget>(PC, DialogueWidgetClass);
	// 위젯 생성 결과가 유효하지 않으면 화면 추가를 중단한다.
	if (!IsValid(ActiveDialogueWidget)) return;

	// BP_MerchantTestNPC는 화면 추가 전 이 이벤트에서 자기 자신을 위젯에 전달한다.
	// 새 위젯을 화면에 추가하기 전에 블루프린트 초기화 이벤트를 호출한다.
	OnDialogueWidgetCreated(ActiveDialogueWidget);
	// 초기화 이벤트 후에도 위젯과 NPC가 유효한 상태인지 다시 확인한다.
	if (IsValid(ActiveDialogueWidget) && !IsActorBeingDestroyed())
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 초기화한 대화 위젯을 플레이어 화면에 표시한다.
		ActiveDialogueWidget->AddToViewport();
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}


