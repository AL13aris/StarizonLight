// 저작권 표기는 프로젝트 설정의 설명 항목에서 작성한다.


// LLM/LlamaServerLauncherSubsystem.h의 타입과 API 선언을 포함한다.
#include "LLM/LlamaServerLauncherSubsystem.h"
// LLMConfigData.h의 타입과 API 선언을 포함한다.
#include "LLMConfigData.h"
// Misc/Paths.h의 타입과 API 선언을 포함한다.
#include "Misc/Paths.h"
// HAL/PlatformProcess.h의 타입과 API 선언을 포함한다.
#include "HAL/PlatformProcess.h"
// HAL/PlatformMisc.h의 타입과 API 선언을 포함한다.
#include "HAL/PlatformMisc.h"
// UObject/UObjectGlobals.h의 타입과 API 선언을 포함한다.
#include "UObject/UObjectGlobals.h"

// Windows에서만 Job Object API를 사용한다.
#if PLATFORM_WINDOWS
// Windows 헤더의 매크로가 언리얼 타입과 충돌하지 않도록 허용 구간을 연다.
#include "Windows/AllowWindowsPlatformTypes.h"
// CreateJobObject 등 Win32 API 선언을 포함한다.
#include "Windows/WindowsHWrapper.h"
// Windows 헤더 허용 구간을 닫는다.
#include "Windows/HideWindowsPlatformTypes.h"
// Windows 전용 포함 구간을 마친다.
#endif

// 고아 서버 종료와 서버 종료 대기에 쓰는 보조 값을 이 파일 안에서만 사용한다.
namespace LlamaLauncherPrivate
// 보조 값 범위를 시작한다.
{
	// 종료 요청 후 프로세스가 내려가 VRAM·포트를 놓을 때까지 기다릴 최대 시간(초)을 지정한다.
	constexpr float ServerStopWaitSeconds = 5.f;
	// 종료 확인 사이에 쉬는 시간(초)을 지정한다.
	constexpr float ServerStopPollSeconds = 0.05f;

	// 종료 요청한 프로세스가 내려갈 때까지 최대 시간만큼 기다리고 내려갔는지 반환한다.
	static bool WaitForProcessExit(FProcHandle& Handle)
	// 대기 처리 범위를 시작한다.
	{
		// 기다린 누적 시간을 0초로 시작한다.
		float Waited = 0.f;
		// 프로세스가 아직 실행 중이고 최대 시간 전이면 계속 기다린다.
		while (FPlatformProcess::IsProcRunning(Handle) && Waited < ServerStopWaitSeconds)
		// 반복 범위를 시작한다.
		{
			// 짧게 쉬어 다른 처리를 막지 않으면서 상태를 다시 확인한다.
			FPlatformProcess::Sleep(ServerStopPollSeconds);
			// 쉰 시간만큼 누적 대기 시간을 늘린다.
			Waited += ServerStopPollSeconds;
		// 반복 범위를 마친다.
		}
		// 최종적으로 프로세스가 내려갔는지 반환한다.
		return !FPlatformProcess::IsProcRunning(Handle);
	// 대기 처리 범위를 마친다.
	}
// 보조 값 범위를 마친다.
}

// 서브시스템 초기 상태를 준비하는 함수의 구현을 정의한다.
void ULlamaServerLauncherSubsystem::Initialize(FSubsystemCollectionBase& Collection)
// 서브시스템 초기 상태를 준비하는 처리 범위를 시작한다.
{
	// 부모 클래스의 Initialize 수명 주기 처리를 수행한다.
	Super::Initialize(Collection);

	// 서버 자동 실행이 꺼져 있으면 사용자가 직접 실행한 서버를 사용하도록 초기화를 종료한다.
	if (!bAutoLaunchServer)
	// 서브시스템 초기 상태를 준비하는 처리 범위를 시작한다.
	{
		// 서브시스템 초기 상태를 준비하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
		UE_LOG(LogTemp, Log, TEXT("LlamaServerLauncher: bAutoLaunchServer=false, 서버를 실행하지 않습니다. (llama-server를 직접 실행해두세요)"));
		// 서브시스템 초기 상태를 준비하는 작업을 이 지점에서 종료한다.
		return;
	// 서브시스템 초기 상태를 준비하는 처리 범위를 마친다.
	}

	// 1학기 검증된 경로 그대로 재사용 — 실제 에셋 위치가 다르면 이 경로를 수정할 것
	// LLM 서버 설정 에셋에 필요한 객체나 조회 결과를 확보한다.
	ConfigAsset = Cast<ULLMConfigData>(StaticLoadObject(
		// 불러올 에셋의 타입을 LLM 설정 데이터로 지정하고 외부 객체는 지정하지 않는다.
		ULLMConfigData::StaticClass(), nullptr,
		// 모델 경로와 GPU 레이어 설정을 보관한 LLM 설정 에셋 경로를 지정한다.
		TEXT("/Game/_Main/04_LLM/Models/DA_LLMConfig")));

	// 서버 설정 에셋을 찾지 못했으면 오류를 기록하고 실행 준비를 중단한다.
	if (!ConfigAsset)
	// 서브시스템 초기 상태를 준비하는 처리 범위를 시작한다.
	{
		// 서브시스템 초기 상태를 준비하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
		UE_LOG(LogTemp, Error, TEXT("LlamaServerLauncher: DA_LLMConfig 에셋을 찾을 수 없습니다. 경로를 확인하세요."));
		// 서브시스템 초기 상태를 준비하는 작업을 이 지점에서 종료한다.
		return;
	// 서브시스템 초기 상태를 준비하는 처리 범위를 마친다.
	}

	// GPU 환경에 맞는 llama 서버 실행 파일과 인자로 프로세스를 시작하는 처리를 호출한다.
	StartLLMServer();

// 서브시스템 초기 상태를 준비하는 처리 범위를 마친다.
}

// 서브시스템 종료 시 외부 서버 자원을 정리하는 함수의 구현을 정의한다.
void ULlamaServerLauncherSubsystem::Deinitialize()
// 서브시스템 종료 시 외부 서버 자원을 정리하는 처리 범위를 시작한다.
{
	// [2026-11-24] 서버 종료·대기·핸들 정리와 Job Object 해제를 한 곳에서 수행한다.
	StopLLMServer();
	// 부모 클래스의 Deinitialize 수명 주기 처리를 수행한다.
	Super::Deinitialize();
// 서브시스템 종료 시 외부 서버 자원을 정리하는 처리 범위를 마친다.
}

// GPU 환경에 맞는 llama 서버 실행 파일과 인자로 프로세스를 시작하는 함수의 구현을 정의한다.
void ULlamaServerLauncherSubsystem::StartLLMServer()
// GPU 환경에 맞는 llama 서버 실행 파일과 인자로 프로세스를 시작하는 처리 범위를 시작한다.
{
	// 모델 경로와 실행 설정이 없으면 서버를 시작하지 않는다.
	if(!ConfigAsset)
	// GPU 환경에 맞는 llama 서버 실행 파일과 인자로 프로세스를 시작하는 처리 범위를 시작한다.
	{
		// GPU 환경에 맞는 llama 서버 실행 파일과 인자로 프로세스를 시작하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
		UE_LOG(LogTemp, Error, TEXT("LlamaServerLauncher: ConfigAsset이 없습니다."));
		// GPU 환경에 맞는 llama 서버 실행 파일과 인자로 프로세스를 시작하는 작업을 이 지점에서 종료한다.
		return;
	// GPU 환경에 맞는 llama 서버 실행 파일과 인자로 프로세스를 시작하는 처리 범위를 마친다.
	}

	// GPU 자동 감지 (1학기 검증 로직 그대로 재사용)
	// GPU 서버 실행 여부를 거짓으로 설정한다.
	bool bUseGPU = false;
	// GPU 제조사 이름을 조회하고 문자열 비교를 위해 대문자로 통일한다.
	FString GPUBrandName = FPlatformMisc::GetPrimaryGPUBrand().ToUpper();

	// GPU 이름이 비어 있거나 일반 장치로만 표시되면 CUDA 환경 변수로 추가 확인한다.
	if (GPUBrandName.IsEmpty() || GPUBrandName.Contains(TEXT("GENERIC")))
	// GPU 환경에 맞는 llama 서버 실행 파일과 인자로 프로세스를 시작하는 처리 범위를 시작한다.
	{
		// GPU 이름을 확정하지 못한 경우 사용할 CUDA 설치 환경 변수 경로를 읽는다.
		FString CudaPath = FPlatformMisc::GetEnvironmentVariable(TEXT("CUDA_PATH"));
		// CUDA 설치 환경 변수가 있으면 GPU 실행 모드를 선택한다.
		if (!CudaPath.IsEmpty())
		// GPU 환경에 맞는 llama 서버 실행 파일과 인자로 프로세스를 시작하는 처리 범위를 시작한다.
		{
			// GPU 서버 실행 여부를 참으로 설정한다.
			bUseGPU = true;
			// 대문자로 정규화한 GPU 이름을 코드에 지정된 문자열로 설정한다.
			GPUBrandName = TEXT("NVIDIA CUDA (환경변수로 감지)");
		// GPU 환경에 맞는 llama 서버 실행 파일과 인자로 프로세스를 시작하는 처리 범위를 마친다.
		}
	// GPU 환경에 맞는 llama 서버 실행 파일과 인자로 프로세스를 시작하는 처리 범위를 마친다.
	}
	// GPU 이름에서 NVIDIA 또는 GEFORCE를 확인하면 CUDA 실행 모드를 선택한다.
	else if (GPUBrandName.Contains(TEXT("NVIDIA")) || GPUBrandName.Contains(TEXT("GEFORCE")))
	// GPU 환경에 맞는 llama 서버 실행 파일과 인자로 프로세스를 시작하는 처리 범위를 시작한다.
	{
		// GPU 서버 실행 여부를 참으로 설정한다.
		bUseGPU = true;
	// GPU 환경에 맞는 llama 서버 실행 파일과 인자로 프로세스를 시작하는 처리 범위를 마친다.
	}

	// GPU 환경에 맞는 llama 서버 실행 파일과 인자로 프로세스를 시작하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
	UE_LOG(LogTemp, Log, TEXT("LlamaServerLauncher: GPU 감지 [%s] -> %s 모드"), *GPUBrandName, bUseGPU ? TEXT("CUDA") : TEXT("CPU"));

	// CPU 또는 CUDA 실행 폴더를 bUseGPU ? TEXT("CUDA") : TEXT("CPU")으로 설정한다.
	const FString SubFolder = bUseGPU ? TEXT("CUDA") : TEXT("CPU");
	// LLM 서버 실행 파일 절대 경로를 상대 경로에서 절대 경로로 변환한다.
	const FString BinaryPath = FPaths::ConvertRelativePathToFull(
		// 프로젝트 실행 폴더에서 선택한 CPU 또는 CUDA 서버의 경로를 구성한다.
		FPaths::ProjectDir() + FString::Printf(TEXT("Binaries/Win64/LlamaCPP/%s/llama-server.exe"), *SubFolder));
	// LLM 모델 절대 경로를 상대 경로에서 절대 경로로 변환한다.
	const FString ModelPath = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() + ConfigAsset->ModelPath);

	// [2026-11-24] 논문 벤치마크와 같이 추론(thinking) 모드를 명시적으로 끈다(기본 auto는 템플릿에 따라 켜질 수 있음).
	// GPULayers는 에셋 값 사용. CPU 모드에서는 -ngl 0 고정(GPU 미사용이 맞으므로 에셋 값 무시)
	// LLM 서버 실행 인자를 결정할 분기 기준으로 GPU 서버 실행 여부를 사용한다.
	const FString Arguments = bUseGPU
		// 조건 결과에 따라 사용할 FString::Printf(TEXT("-m \"%s\" --port 8080 -ngl %d -c 8192 --threads 16 --reasoning off"), *ModelPath, ConfigAsset->GPULayers) 값을 지정한다.
		? FString::Printf(TEXT("-m \"%s\" --port 8080 -ngl %d -c 8192 --threads 16 --reasoning off"), *ModelPath, ConfigAsset->GPULayers)
		// 조건 결과에 따라 사용할 FString::Printf(TEXT("-m \"%s\" --port 8080 -ngl 0 -c 8192 --threads 8 --reasoning off"), *ModelPath) 값을 지정한다.
		: FString::Printf(TEXT("-m \"%s\" --port 8080 -ngl 0 -c 8192 --threads 8 --reasoning off"), *ModelPath);

	// [2026-11-24] 에디터 크래시 등으로 남은 이전 서버가 8080 포트와 VRAM을 잡고 있지 않도록 이 프로젝트 경로의 서버만 먼저 정리한다.
	TerminateOrphanServers();

	// 지정한 실행 파일과 인자로 LLM 서버를 콘솔 창 없이 백그라운드에서 시작하고 프로세스 핸들을 보관한다.
	ServerProcessHandle = FPlatformProcess::CreateProc(*BinaryPath, *Arguments, false, true, true, nullptr, 0, nullptr, nullptr);

	// 서버 실행으로 유효한 프로세스 핸들을 얻었으면 실행 성공을 기록한다.
	if (ServerProcessHandle.IsValid())
	// GPU 환경에 맞는 llama 서버 실행 파일과 인자로 프로세스를 시작하는 처리 범위를 시작한다.
	{
		// [2026-11-24] 부모(에디터·게임)가 비정상 종료돼도 서버가 함께 내려가도록 Job Object에 넣는다.
		AttachServerToKillOnCloseJob();
		// GPU 환경에 맞는 llama 서버 실행 파일과 인자로 프로세스를 시작하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
		UE_LOG(LogTemp, Log, TEXT("LlamaServerLauncher: [%s 모드] 서버 구동 성공 (GPULayers=%d)"), *SubFolder, ConfigAsset->GPULayers);
	// GPU 환경에 맞는 llama 서버 실행 파일과 인자로 프로세스를 시작하는 처리 범위를 마친다.
	}
	// 앞선 조건이 성립하지 않은 경우에 수행할 처리를 선택한다.
	else
	// GPU 환경에 맞는 llama 서버 실행 파일과 인자로 프로세스를 시작하는 처리 범위를 시작한다.
	{
		// GPU 환경에 맞는 llama 서버 실행 파일과 인자로 프로세스를 시작하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
		UE_LOG(LogTemp, Error, TEXT("LlamaServerLauncher: 서버 실행 실패. 경로 확인: %s"), *BinaryPath);
	// GPU 환경에 맞는 llama 서버 실행 파일과 인자로 프로세스를 시작하는 처리 범위를 마친다.
	}
// GPU 환경에 맞는 llama 서버 실행 파일과 인자로 프로세스를 시작하는 처리 범위를 마친다.
}

// [2026-11-24] 이 프로젝트의 LlamaCPP 폴더에서 실행된 llama-server.exe 고아 프로세스만 찾아 종료하는 함수의 구현을 정의한다.
void ULlamaServerLauncherSubsystem::TerminateOrphanServers() const
// 고아 서버 정리 처리 범위를 시작한다.
{
	// 정리 대상을 이 프로젝트가 실행하는 CPU·CUDA 두 실행 파일 경로로만 한정한다(다른 폴더의 llama 프로세스는 건드리지 않는다).
	TArray<FString> OwnedBinaryPaths;
	// CPU와 CUDA 하위 폴더 이름을 순회한다.
	for (const TCHAR* SubFolder : { TEXT("CPU"), TEXT("CUDA") })
	// 경로 목록 구성 범위를 시작한다.
	{
		// 실행할 때와 같은 방식으로 절대 경로를 만든다.
		FString OwnedPath = FPaths::ConvertRelativePathToFull(
			// 프로젝트 실행 폴더의 서버 경로를 구성한다.
			FPaths::ProjectDir() + FString::Printf(TEXT("Binaries/Win64/LlamaCPP/%s/llama-server.exe"), SubFolder));
		// 구분자를 / 로 통일해 비교할 수 있게 한다.
		FPaths::NormalizeFilename(OwnedPath);
		// 비교 대상 목록에 추가한다.
		OwnedBinaryPaths.Add(MoveTemp(OwnedPath));
	// 경로 목록 구성 범위를 마친다.
	}

	// 현재 실행 중인 전체 프로세스 목록의 스냅샷을 만든다.
	FPlatformProcess::FProcEnumerator ProcEnumerator;
	// 스냅샷의 다음 프로세스가 있는 동안 반복한다.
	while (ProcEnumerator.MoveNext())
	// 프로세스 검사 범위를 시작한다.
	{
		// 현재 프로세스의 정보를 읽는다.
		const FPlatformProcess::FProcEnumInfo ProcInfo = ProcEnumerator.GetCurrent();
		// 실행 파일 이름이 llama-server.exe가 아니면 경로 조회 없이 건너뛴다.
		if (!ProcInfo.GetName().Equals(TEXT("llama-server.exe"), ESearchCase::IgnoreCase))
		// 건너뛰기 범위를 시작한다.
		{
			// 다음 프로세스로 넘어간다.
			continue;
		// 건너뛰기 범위를 마친다.
		}

		// 실행 파일의 전체 경로를 읽는다(권한 문제로 비어 있을 수 있다).
		FString FullPath = ProcInfo.GetFullPath();
		// 구분자를 / 로 통일한다.
		FPaths::NormalizeFilename(FullPath);
		// 이 프로젝트 경로의 서버인지 대소문자 무시로 비교한다.
		const bool bOwnedServer = OwnedBinaryPaths.ContainsByPredicate([&FullPath](const FString& OwnedPath)
		// 비교 람다 범위를 시작한다.
		{
			// 경로가 정확히 같을 때만 참을 반환한다.
			return !FullPath.IsEmpty() && FullPath.Equals(OwnedPath, ESearchCase::IgnoreCase);
		// 비교 람다 범위를 마친다.
		});
		// 이 프로젝트의 서버가 아니면 다른 사용자·도구의 llama 프로세스이므로 건너뛴다.
		if (!bOwnedServer)
		// 건너뛰기 범위를 시작한다.
		{
			// 경로를 알 수 없거나 다른 경로인 경우를 기록만 한다.
			UE_LOG(LogTemp, Log, TEXT("LlamaServerLauncher: 다른 경로의 llama-server는 건드리지 않습니다. PID=%u Path=%s"), ProcInfo.GetPID(), *FullPath);
			// 다음 프로세스로 넘어간다.
			continue;
		// 건너뛰기 범위를 마친다.
		}

		// 종료할 고아 프로세스의 핸들을 연다.
		FProcHandle OrphanHandle = FPlatformProcess::OpenProcess(ProcInfo.GetPID());
		// 핸들을 열 수 없으면 경고를 남기고 건너뛴다.
		if (!OrphanHandle.IsValid())
		// 실패 처리 범위를 시작한다.
		{
			// 사용자가 작업 관리자에서 직접 종료할 수 있도록 PID를 남긴다.
			UE_LOG(LogTemp, Warning, TEXT("LlamaServerLauncher: 이전 서버 핸들을 열 수 없습니다. 작업 관리자에서 종료하세요. PID=%u"), ProcInfo.GetPID());
			// 다음 프로세스로 넘어간다.
			continue;
		// 실패 처리 범위를 마친다.
		}

		// 이전 실행이 남긴 서버를 종료한다.
		FPlatformProcess::TerminateProc(OrphanHandle);
		// 새 서버가 같은 포트·VRAM을 쓰기 전에 이전 서버가 내려갈 때까지 기다린다.
		const bool bStopped = LlamaLauncherPrivate::WaitForProcessExit(OrphanHandle);
		// 종료 결과를 PID와 함께 기록한다.
		UE_LOG(LogTemp, Warning, TEXT("LlamaServerLauncher: 이전 실행이 남긴 llama-server를 정리했습니다. PID=%u 종료확인=%s"), ProcInfo.GetPID(), bStopped ? TEXT("예") : TEXT("시간 초과"));
		// 연 핸들을 닫는다.
		FPlatformProcess::CloseProc(OrphanHandle);
	// 프로세스 검사 범위를 마친다.
	}
// 고아 서버 정리 처리 범위를 마친다.
}

// [2026-11-24] 방금 실행한 서버 프로세스를 부모 종료 시 함께 종료되는 Job Object에 넣는 함수의 구현을 정의한다.
void ULlamaServerLauncherSubsystem::AttachServerToKillOnCloseJob()
// Job Object 연결 처리 범위를 시작한다.
{
// Windows에서만 Job Object를 사용한다.
#if PLATFORM_WINDOWS
	// 이름 없는 Job Object를 만든다. 이 핸들은 이 프로세스만 가지므로 프로세스가 죽으면 OS가 닫는다.
	HANDLE JobHandle = ::CreateJobObjectW(nullptr, nullptr);
	// 생성에 실패하면 고아 정리(다음 실행 시)만 남는다는 경고를 기록하고 종료한다.
	if (!JobHandle)
	// 실패 처리 범위를 시작한다.
	{
		// 오류 코드를 기록한다.
		UE_LOG(LogTemp, Warning, TEXT("LlamaServerLauncher: Job Object 생성 실패(%u). 크래시 시 서버가 남을 수 있습니다."), static_cast<uint32>(::GetLastError()));
		// 연결 처리를 끝낸다.
		return;
	// 실패 처리 범위를 마친다.
	}

	// Job 핸들이 모두 닫히면 안의 프로세스를 종료하는 제한 정보를 준비한다.
	JOBOBJECT_EXTENDED_LIMIT_INFORMATION LimitInfo = {};
	// 마지막 Job 핸들이 닫힐 때 프로세스를 함께 종료하도록 지정한다.
	LimitInfo.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
	// 제한 정보를 적용하고 서버 프로세스를 Job에 넣는다.
	const bool bAttached =
		// 제한 설정 성공 여부를 확인한다.
		::SetInformationJobObject(JobHandle, JobObjectExtendedLimitInformation, &LimitInfo, sizeof(LimitInfo))
		// 서버 프로세스 배정 성공 여부를 확인한다.
		&& ::AssignProcessToJobObject(JobHandle, ServerProcessHandle.Get());
	// 하나라도 실패하면 Job 핸들을 닫고 경고를 남긴다(아직 배정 전이므로 서버는 종료되지 않는다).
	if (!bAttached)
	// 실패 처리 범위를 시작한다.
	{
		// 오류 코드를 기록한다.
		UE_LOG(LogTemp, Warning, TEXT("LlamaServerLauncher: 서버를 Job Object에 넣지 못했습니다(%u). 크래시 시 서버가 남을 수 있으며 다음 실행에서 정리합니다."), static_cast<uint32>(::GetLastError()));
		// 쓰지 않는 Job 핸들을 닫는다.
		::CloseHandle(JobHandle);
		// 연결 처리를 끝낸다.
		return;
	// 실패 처리 범위를 마친다.
	}

	// 종료 시 닫을 수 있도록 Job 핸들을 보관한다.
	ServerJobHandle = JobHandle;
	// 연결 성공을 기록한다.
	UE_LOG(LogTemp, Log, TEXT("LlamaServerLauncher: 서버를 Job Object에 연결했습니다(부모 비정상 종료 시 함께 종료)."));
// Windows 전용 구간을 마친다.
#endif
// Job Object 연결 처리 범위를 마친다.
}

// [2026-11-24] 보관한 서버 프로세스를 종료하고 내려갈 때까지 잠시 기다린 뒤 핸들을 정리하는 함수의 구현을 정의한다.
void ULlamaServerLauncherSubsystem::StopLLMServer()
// 서버 종료 처리 범위를 시작한다.
{
	// 보관한 서버 핸들이 있으면 종료와 정리를 수행한다.
	if (ServerProcessHandle.IsValid())
	// 핸들 정리 범위를 시작한다.
	{
		// 서버가 아직 실행 중이면 종료하고 내려갈 때까지 기다린다(다음 PIE가 바로 시작해도 포트·VRAM이 비도록).
		if (FPlatformProcess::IsProcRunning(ServerProcessHandle))
		// 종료 범위를 시작한다.
		{
			// 실행 중인 LLM 서버 프로세스를 종료한다.
			FPlatformProcess::TerminateProc(ServerProcessHandle);
			// 종료 완료를 기다리고 결과를 기록한다.
			const bool bStopped = LlamaLauncherPrivate::WaitForProcessExit(ServerProcessHandle);
			// 서버 종료 결과를 기록한다.
			UE_LOG(LogTemp, Log, TEXT("LlamaServerLauncher: 서버가 종료되었습니다. 종료확인=%s"), bStopped ? TEXT("예") : TEXT("시간 초과"));
		// 종료 범위를 마친다.
		}
		// 서버가 이미 내려가 있어도 핸들은 해제한다.
		FPlatformProcess::CloseProc(ServerProcessHandle);
		// 핸들을 빈 값으로 되돌린다.
		ServerProcessHandle = FProcHandle();
	// 핸들 정리 범위를 마친다.
	}

// Windows에서만 Job 핸들을 닫는다.
#if PLATFORM_WINDOWS
	// 보관한 Job 핸들이 있으면 닫는다(남은 서버가 있으면 OS가 함께 종료한다).
	if (ServerJobHandle)
	// Job 정리 범위를 시작한다.
	{
		// Job 핸들을 닫는다.
		::CloseHandle(static_cast<HANDLE>(ServerJobHandle));
		// 보관 값을 비운다.
		ServerJobHandle = nullptr;
	// Job 정리 범위를 마친다.
	}
// Windows 전용 구간을 마친다.
#endif
// 서버 종료 처리 범위를 마친다.
}
