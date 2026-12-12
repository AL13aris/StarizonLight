// 프로젝트 설정의 설명 페이지에서 저작권 고지를 작성한다.

// 이 헤더의 중복 포함을 막는다.
#pragma once

// CoreMinimal.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "CoreMinimal.h"
// GameFramework/Character.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "GameFramework/Character.h"
// Player/Interactable.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Player/Interactable.h"
// 언리얼 헤더 도구의 자동 생성 코드를 포함하며 헤더 포함 목록의 마지막에 둔다.
#include "BaseNPC.generated.h"

// UUserWidget 자료형을 포인터·참조 선언에 사용하도록 전방 선언한다.
class UUserWidget;

// 이 클래스를 언리얼 리플렉션 시스템에 등록한다.
UCLASS()
// 캐릭터와 상호작용 인터페이스를 바탕으로 대화창을 관리하는 NPC 기본 클래스를 정의한다.
class GAMECAPSTONE_API ABaseNPC : public ACharacter, public IInteractable
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 언리얼 리플렉션과 객체 등록에 필요한 자동 생성 코드를 삽입한다.
	GENERATED_BODY()

// 외부에서도 접근할 수 있는 멤버의 선언 영역이다.
public:
	// 캐릭터 속성의 기본값을 초기화한다.
	// 기본 NPC의 매 프레임 갱신 설정을 초기화한다.
	ABaseNPC();


// 이 클래스와 파생 클래스에서 접근할 멤버의 선언 영역이다.
protected:
	// 게임 시작 또는 액터 생성 후 초기화를 수행한다.
	// 플레이 시작 시 부모 초기화와 이 클래스의 시작 준비를 수행한다.
	virtual void BeginPlay() override;
	// NPC 종료 시 현재 대화 위젯을 제거하고 참조를 비운 뒤 부모 종료 처리를 수행한다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

// 외부에서도 접근할 수 있는 멤버의 선언 영역이다.
public:
	// 매 프레임 기본 갱신을 수행한다.
	// 부모 클래스에 프레임 경과 시간을 전달해 기본 갱신을 이어 간다.
	virtual void Tick(float DeltaTime) override;

	// IInteractable 구현 — OnInteract_Implementation을 override
	// 상호작용을 요청한 액터를 받아 NPC 대화 흐름을 시작한다.
	virtual void OnInteract_Implementation(AActor* InstigatorActor) override;

	// 블루프린트 실행 핀으로 호출할 수 있는 함수로 등록한다.
	UFUNCTION(BlueprintCallable, Category = "NPC")
	// 같은 NPC의 대화창 중복을 막고 생성·초기화한 대화 위젯을 화면에 표시한다.
	void ZoomToNPC();

	// 새 위젯을 화면에 넣기 전에 이 NPC 정보로 초기화한다.
	// 블루프린트에서 동작을 구현할 이벤트로 등록한다.
	UFUNCTION(BlueprintImplementableEvent, Category = "NPC|Dialogue")
	// 화면에 추가하기 전 새 대화 위젯에 NPC 참조 등을 전달할 블루프린트 이벤트다.
	void OnDialogueWidgetCreated(UUserWidget* DialogueWidget);

	// 클래스 기본값에서 편집할 수 있는 속성으로 등록한다.
	UPROPERTY(EditDefaultsOnly, Category = "NPC")
	// 대화창 생성에 사용할 위젯 클래스를 보관한다.
	TSubclassOf<UUserWidget> DialogueWidgetClass;

// 이 클래스 내부에서만 접근할 멤버의 선언 영역이다.
private:
	// NPC마다 보이는 대화창 하나를 유지하며 닫은 창은 다음 상호작용 때 새로 만든다.
	// 실행 중 임시 속성으로 등록하며 지정한 블루프린트 접근 범위로 노출한다.
	UPROPERTY(Transient)
	// NPC당 현재 표시 중인 대화창을 추적해 중복 생성과 종료 후 잔존을 막는다.
	TObjectPtr<UUserWidget> ActiveDialogueWidget;

// 구조체·클래스 또는 초기화 목록의 정의를 마친다.
};
