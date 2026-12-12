// 프로젝트 설정의 설명 페이지에서 저작권 고지를 작성한다.

// 이 헤더의 중복 포함을 막는다.
#pragma once

// CoreMinimal.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "CoreMinimal.h"
// NPC/BaseNPC.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "NPC/BaseNPC.h"
// 화자와 문장을 담은 대사 줄 구조체를 사용한다.
// Player/StarizonTypes.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Player/StarizonTypes.h"
// 언리얼 헤더 도구의 자동 생성 코드를 포함하며 헤더 포함 목록의 마지막에 둔다.
#include "MainQuestNPC.generated.h"

// 이 클래스를 언리얼 리플렉션 시스템에 등록한다.
UCLASS()
// 고정 JSON 대사를 단계별로 진행하는 메인 퀘스트 NPC 클래스를 정의한다.
class GAMECAPSTONE_API AMainQuestNPC : public ABaseNPC
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 언리얼 리플렉션과 객체 등록에 필요한 자동 생성 코드를 삽입한다.
	GENERATED_BODY()
// 외부에서도 접근할 수 있는 멤버의 선언 영역이다.
public:
	// 레벨 인스턴스별로 편집하고 블루프린트에서 읽을 수 있는 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MainQuest")
	// 메인 퀘스트 단계 표가 찾는 NPC 식별자(기본 King, GuildMaster)를 보관한다.
	FName MainQuestNPCID = NAME_None;

	// 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	// JSON에서 읽은 화자·대사 줄을 보관한다(호환용, 진행은 MainQuestManager가 담당).
	TArray<FDialogueLine> ScriptedLines;

	// 블루프린트 실행 핀으로 호출할 수 있는 함수로 등록한다.
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	// 지정한 JSON 파일에서 화자와 대사 배열을 읽어 대사 목록을 구성한다.
	void LoadDialogueFromJson(FString FilePath);

	// 블루프린트 실행 핀으로 호출할 수 있는 함수로 등록한다.
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	// 이 NPC의 식별자로 메인 퀘스트 관리자에 대화·보고를 위임한다.
	void PlayDialogueSequence();

	// ==== 메인 퀘스트 빚 상환 ====

	// 채권자 여부를 블루프린트 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "MainQuest|Debt")
	// 이 NPC의 식별자가 관리자에 설정된 채권자와 일치하는지 반환한다.
	bool IsDebtCreditor() const;

	// 상환 가능 여부를 블루프린트 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "MainQuest|Debt")
	// 채권자이고 상환 단계이며 다른 상환을 처리 중이지 않으면 참을 반환한다.
	bool CanRepayDebt() const;

	// 남은 빚 조회를 블루프린트 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "MainQuest|Debt")
	// 관리자의 남은 빚을 반환하고 관리자가 없으면 0을 반환한다.
	int32 GetDebtRemaining() const;

	// 빚 총액 조회를 블루프린트 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "MainQuest|Debt")
	// 관리자의 빚 총액을 반환하고 관리자가 없으면 0을 반환한다.
	int32 GetDebtTotal() const;

	// 블루프린트 실행 핀으로 호출할 수 있는 함수로 등록한다.
	UFUNCTION(BlueprintCallable, Category = "MainQuest|Debt")
	// 골드로 빚을 갚는다(Amount<=0이면 가진 만큼 전부). 실제 상환액과 실패 이유를 출력한다.
	bool RepayDebt(int32 Amount, int32& OutPaid, FString& FailReason);

	// 상환 창 표시를 블루프린트에서 구현할 이벤트로 등록한다.
	UFUNCTION(BlueprintImplementableEvent, Category = "MainQuest|Debt")
	// 대사 재생 중이 아닌 채권자 상호작용에서 빚 상환 창을 요청한다.
	void OnDebtRepaymentRequested();

	// IInteractable 재정의 — 대화 또는 빚 상환 창 요청
	// 상호작용을 요청한 액터를 받아 NPC 대화 흐름을 시작한다.
	virtual void OnInteract_Implementation(AActor* InstigatorActor) override;

// 이 클래스 내부에서만 접근할 멤버의 선언 영역이다.
private:
	// 골드 차감 알림 중 같은 NPC의 상환이 재진입하는 것을 막는다.
	bool bRepayInProgress = false;

	// 언리얼이 이 멤버의 참조와 직렬화를 관리하도록 속성으로 등록한다.
	UPROPERTY()
	// 다음에 출력할 대사 줄의 인덱스를 0부터 관리한다.
	int32 CurrentLineIndex = 0;

// 이 클래스와 파생 클래스에서 접근할 멤버의 선언 영역이다.
protected:
	// 플레이 시작 시 부모 초기화와 이 클래스의 시작 준비를 수행한다.
	virtual void BeginPlay() override;
// 구조체·클래스 또는 초기화 목록의 정의를 마친다.
};
