// Fill out your copyright notice in the Description page of Project Settings.


#include "LLM/LlamaServerLauncherSubsystem.h"
#include "LLMConfigData.h"
#include "Misc/Paths.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformMisc.h"
#include "UObject/UObjectGlobals.h"

void ULlamaServerLauncherSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (!bAutoLaunchServer)
	{
		UE_LOG(LogTemp, Log, TEXT("LlamaServerLauncher: bAutoLaunchServer=false, 서버를 실행하지 않습니다. (llama-server를 직접 실행해두세요)"));
		return;
	}

	// 1학기 검증된 경로 그대로 재사용 — 실제 에셋 위치가 다르면 이 경로를 수정할 것
	ConfigAsset = Cast<ULLMConfigData>(StaticLoadObject(
		ULLMConfigData::StaticClass(), nullptr,
		TEXT("/Game/_Main/04_LLM/Models/DA_LLMConfig")));

	if (!ConfigAsset)
	{
		UE_LOG(LogTemp, Error, TEXT("LlamaServerLauncher: DA_LLMConfig 에셋을 찾을 수 없습니다. 경로를 확인하세요."));
		return;
	}

	StartLLMServer();

}

void ULlamaServerLauncherSubsystem::Deinitialize()
{

	if (ServerProcessHandle.IsValid() && FPlatformProcess::IsProcRunning(ServerProcessHandle))
	{
		FPlatformProcess::TerminateProc(ServerProcessHandle);
		FPlatformProcess::CloseProc(ServerProcessHandle);
		UE_LOG(LogTemp, Log, TEXT("LlamaServerLauncher: 서버가 안전하게 종료되었습니다."));
	}
	Super::Deinitialize();
}

void ULlamaServerLauncherSubsystem::StartLLMServer()
{
	if(!ConfigAsset)
	{
		UE_LOG(LogTemp, Error, TEXT("LlamaServerLauncher: ConfigAsset이 없습니다."));
		return;
	}

	// GPU 자동 감지 (1학기 검증 로직 그대로 재사용)
	bool bUseGPU = false;
	FString GPUBrandName = FPlatformMisc::GetPrimaryGPUBrand().ToUpper();

	if (GPUBrandName.IsEmpty() || GPUBrandName.Contains(TEXT("GENERIC")))
	{
		FString CudaPath = FPlatformMisc::GetEnvironmentVariable(TEXT("CUDA_PATH"));
		if (!CudaPath.IsEmpty())
		{
			bUseGPU = true;
			GPUBrandName = TEXT("NVIDIA CUDA (환경변수로 감지)");
		}
	}
	else if (GPUBrandName.Contains(TEXT("NVIDIA")) || GPUBrandName.Contains(TEXT("GEFORCE")))
	{
		bUseGPU = true;
	}

	UE_LOG(LogTemp, Log, TEXT("LlamaServerLauncher: GPU 감지 [%s] -> %s 모드"), *GPUBrandName, bUseGPU ? TEXT("CUDA") : TEXT("CPU"));

	const FString SubFolder = bUseGPU ? TEXT("CUDA") : TEXT("CPU");
	const FString BinaryPath = FPaths::ConvertRelativePathToFull(
		FPaths::ProjectDir() + FString::Printf(TEXT("Binaries/Win64/LlamaCPP/%s/llama-server.exe"), *SubFolder));
	const FString ModelPath = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() + ConfigAsset->ModelPath);

	// GPULayers는 에셋 값 사용. CPU 모드에서는 -ngl 0 고정(GPU 미사용이 맞으므로 에셋 값 무시)
	const FString Arguments = bUseGPU
		? FString::Printf(TEXT("-m \"%s\" --port 8080 -ngl %d -c 8192 --threads 16"), *ModelPath, ConfigAsset->GPULayers)
		: FString::Printf(TEXT("-m \"%s\" --port 8080 -ngl 0 -c 8192 --threads 8"), *ModelPath);

	ServerProcessHandle = FPlatformProcess::CreateProc(*BinaryPath, *Arguments, false, false, false, nullptr, 0, nullptr, nullptr);

	if (ServerProcessHandle.IsValid())
	{
		UE_LOG(LogTemp, Log, TEXT("LlamaServerLauncher: [%s 모드] 서버 구동 성공 (GPULayers=%d)"), *SubFolder, ConfigAsset->GPULayers);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("LlamaServerLauncher: 서버 실행 실패. 경로 확인: %s"), *BinaryPath);
	}
}
