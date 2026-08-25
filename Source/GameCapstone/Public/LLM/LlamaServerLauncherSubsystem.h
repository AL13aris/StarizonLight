// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LlamaServerLauncherSubsystem.generated.h"

/**
 * 
 */
UCLASS()
class GAMECAPSTONE_API ULlamaServerLauncherSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** 에디터에서 팀원별로 켜고 끌 수 있는 스위치. 컴퓨터가 llama.cpp를 못 돌리는 팀원은 꺼두면 됨 */
	UPROPERTY(EditDefaultsOnly, Category = "LLM")
	bool bAutoLaunchServer = true;

private:
	FProcHandle ServerProcessHandle;

	/** DA_LLMConfig 데이터 에셋 — ModelPath, GPULayers 값을 여기서 읽어옴 */
	UPROPERTY()
	class ULLMConfigData* ConfigAsset;

	void StartLLMServer();
	
};
