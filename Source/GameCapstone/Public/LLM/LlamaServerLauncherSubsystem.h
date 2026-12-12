// 저작권 표기는 프로젝트 설정의 설명 항목에서 작성한다.

// 이 헤더가 한 번만 포함되도록 중복 선언을 막는다.
#pragma once

// CoreMinimal.h의 타입과 API 선언을 포함한다.
#include "CoreMinimal.h"
// Subsystems/GameInstanceSubsystem.h의 타입과 API 선언을 포함한다.
#include "Subsystems/GameInstanceSubsystem.h"
// 언리얼 리플렉션 도구가 생성한 타입 등록 코드를 포함한다.
#include "LlamaServerLauncherSubsystem.generated.h"




// 다음 클래스를 언리얼 객체 타입으로 등록한다.
UCLASS()
// ULlamaServerLauncherSubsystem 타입을 정의하고 멤버 선언 범위를 준비한다.
class GAMECAPSTONE_API ULlamaServerLauncherSubsystem : public UGameInstanceSubsystem
// LlamaServerLauncherSubsystem 상태를 관리하는 처리 범위를 시작한다.
{
	// 이 타입의 리플렉션·직렬화에 필요한 생성 코드를 삽입한다.
	GENERATED_BODY()

// 외부 호출에 공개할 멤버 영역을 시작한다.
public:
	// 서브시스템 초기 상태를 준비하는 함수의 인터페이스를 선언한다.
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	// 서브시스템 종료 시 외부 서버 자원을 정리하는 함수의 인터페이스를 선언한다.
	virtual void Deinitialize() override;

	// 에디터에서 팀원별로 켜고 끌 수 있는 스위치. 컴퓨터가 llama.cpp를 못 돌리는 팀원은 꺼두면 됨
	// LLM 서버 자동 실행 여부를 에디터에서 조정할 수 있는 속성으로 공개한다.
	UPROPERTY(EditDefaultsOnly, Category = "LLM")
	// LLM 서버 자동 실행 여부를 참으로 설정한다.
	bool bAutoLaunchServer = true;

// 이 클래스 내부에서만 사용할 상태와 보조 함수를 선언한다.
private:
	// LLM 서버 프로세스 핸들을 보관할 변수를 선언한다.
	FProcHandle ServerProcessHandle;

	// DA_LLMConfig 데이터 에셋 — ModelPath, GPULayers 값을 여기서 읽어옴
	// LLM 서버 설정 에셋을 언리얼 속성으로 관리한다.
	UPROPERTY()
	// ULLMConfigData 타입을 전방 선언해 포인터 참조를 허용한다.
	class ULLMConfigData* ConfigAsset;

	// [2026-11-24] 에디터 크래시로 부모가 죽어도 OS가 서버를 함께 종료하도록 묶는 Windows Job Object 핸들(HANDLE)을 보관한다.
	void* ServerJobHandle = nullptr;

	// GPU 환경에 맞는 llama 서버 실행 파일과 인자로 프로세스를 시작하는 함수의 인터페이스를 선언한다.
	void StartLLMServer();

	// [2026-11-24] 이 프로젝트의 LlamaCPP 폴더(CPU/CUDA)에서 실행된 llama-server.exe 고아 프로세스만 찾아 종료하는 함수의 인터페이스를 선언한다.
	void TerminateOrphanServers() const;

	// [2026-11-24] 방금 실행한 서버 프로세스를 부모 종료 시 함께 종료되는 Job Object에 넣는 함수의 인터페이스를 선언한다.
	void AttachServerToKillOnCloseJob();

	// [2026-11-24] 보관한 서버 프로세스를 종료하고 내려갈 때까지 잠시 기다린 뒤 핸들을 정리하는 함수의 인터페이스를 선언한다.
	void StopLLMServer();

// LlamaServerLauncherSubsystem 상태를 관리하는 처리 범위를 마친다.
};
