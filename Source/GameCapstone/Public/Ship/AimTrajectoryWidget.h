// 프로젝트 설정의 설명 페이지에 저작권 정보를 작성합니다.

// 같은 헤더가 여러 번 포함되어도 선언을 한 번만 읽게 합니다.
#pragma once

// CoreMinimal.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "CoreMinimal.h"
// Blueprint/UserWidget.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Blueprint/UserWidget.h"
// 언리얼 헤더 도구가 생성한 AimTrajectoryWidget 리플렉션 선언을 포함합니다.
#include "AimTrajectoryWidget.generated.h"




// 아래 class GAMECAPSTONE_API UAimTrajectoryWidget : public UUserWidget 형식을 언리얼 클래스 정보에 등록합니다.
UCLASS()
// 함포 조준 궤적용 사용자 위젯의 형식 클래스를 선언합니다.
class GAMECAPSTONE_API UAimTrajectoryWidget : public UUserWidget
// 시작 블록: 함포 조준 궤적용 사용자 위젯의 형식 클래스를 선언합니다.
{
	// 현재 클래스의 리플렉션과 생성에 필요한 언리얼 생성 코드를 삽입합니다.
	GENERATED_BODY()

// 종료 블록: 함포 조준 궤적용 사용자 위젯의 형식 클래스를 선언합니다.
};
