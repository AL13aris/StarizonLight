// 프로젝트 설정의 설명 페이지에서 저작권 고지를 작성한다.

// 이 헤더의 중복 포함을 막는다.
#pragma once

// CoreMinimal.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "CoreMinimal.h"
// UObject/Interface.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "UObject/Interface.h"
// Player/StarizonTypes.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Player/StarizonTypes.h"
// 언리얼 헤더 도구의 자동 생성 코드를 포함하며 헤더 포함 목록의 마지막에 둔다.
#include "QuestGiver.generated.h"

// 인터페이스 등록용 클래스이며 실제 기능 선언은 아래 C++ 인터페이스에 둔다.
// 인터페이스의 언리얼 등록용 형식에 필요한 최소 API를 생성한다.
UINTERFACE(MinimalAPI)
// 퀘스트 제공 인터페이스를 언리얼에 등록하는 형식을 정의한다.
class UQuestGiver : public UInterface
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 언리얼 리플렉션과 객체 등록에 필요한 자동 생성 코드를 삽입한다.
	GENERATED_BODY()
// 구조체·클래스 또는 초기화 목록의 정의를 마친다.
};

// 현재 퀘스트 조회와 새 제안 요청을 구현할 C++ 인터페이스를 정의한다.
class GAMECAPSTONE_API IQuestGiver
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 언리얼 리플렉션과 객체 등록에 필요한 자동 생성 코드를 삽입한다.
	GENERATED_BODY()

	// 이 클래스를 상속해 인터페이스를 구현하며 필요한 함수 선언을 이곳에 둔다.
// 외부에서도 접근할 수 있는 멤버의 선언 영역이다.
public:
	// C++ 기본 구현과 블루프린트 재정의를 지원하는 이벤트로 등록한다.
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Quest")
	// 현재 표시할 퀘스트 정보를 조회하는 인터페이스 함수다.
	FQuestData GetCurrentQuest();

	// C++ 기본 구현과 블루프린트 재정의를 지원하는 이벤트로 등록한다.
	UFUNCTION(BlueprintNativeEvent, Category = "Quest")
	// 상인에게 현재 방문의 제안 조회·준비를 요청하는 인터페이스 함수다.
	void RequestNewQuest();
// 구조체·클래스 또는 초기화 목록의 정의를 마친다.
};
