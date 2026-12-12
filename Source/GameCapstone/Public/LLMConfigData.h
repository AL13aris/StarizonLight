// 프로젝트 설정의 설명 페이지에서 저작권 고지를 작성한다.

// 이 헤더의 중복 포함을 막는다.
#pragma once

// CoreMinimal.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "CoreMinimal.h"
// Engine/DataAsset.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Engine/DataAsset.h"
// 언리얼 헤더 도구의 자동 생성 코드를 포함하며 헤더 포함 목록의 마지막에 둔다.
#include "LLMConfigData.generated.h"

 // LLM을 관리하기 위한 데이터 에셋
// 이 클래스를 언리얼 리플렉션 시스템에 등록한다.
UCLASS()
// LLM 모델 경로와 GPU 사용 설정을 담는 데이터 에셋을 정의한다.
class GAMECAPSTONE_API ULLMConfigData : public UDataAsset
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 언리얼 리플렉션과 객체 등록에 필요한 자동 생성 코드를 삽입한다.
	GENERATED_BODY()
    // 콘텐츠 브라우저에서 보기
// 외부에서도 접근할 수 있는 멤버의 선언 영역이다.
public:
    // 에디터에서 편집하고 블루프린트에서는 읽을 수 있는 속성으로 등록한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLM Settings")
    // 로컬 LLM 모델 파일의 콘텐츠 기준 상대 경로 기본값을 보관한다.
    FString ModelPath = TEXT("_Main/04_LLM/Models/NVIDIA-Nemotron-3-Nano-4B-Q4_K_M.gguf");

    // 에디터에서 편집하고 블루프린트에서는 읽을 수 있는 속성으로 등록한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLM Settings")
    // GPU에 올릴 모델 레이어 수의 기본값을 99로 설정한다.
    int32 GPULayers = 99;
// 구조체·클래스 또는 초기화 목록의 정의를 마친다.
};
