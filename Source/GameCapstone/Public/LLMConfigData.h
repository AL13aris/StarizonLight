// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LLMConfigData.generated.h"

/**
 * LLM을 관리하기 위한 데이터 에셋
 */
UCLASS()
class GAMECAPSTONE_API ULLMConfigData : public UDataAsset
{
	GENERATED_BODY()
    // 콘텐츠 브라우저에서 보기
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLM Settings")
    FString ModelPath = TEXT("_Main/04_LLM/Models/NVIDIA-Nemotron-3-Nano-4B-Q4_K_M.gguf");

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLM Settings")
    int32 GPULayers = 99;
};
