// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "WorldTimeSubsystem.generated.h"

/**
 * 
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGameDayChanged, int32, NewDay);

UCLASS()
class GAMECAPSTONE_API UWorldTimeSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()
public:
	// ===== FTickableGameObject =====
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UWorldTimeSubsystem, STATGROUP_Tickables); }
	virtual bool IsTickableWhenPaused() const override { return false; }
	virtual bool IsTickableInEditor() const override { return false; }

	// ===== 시간 조회 =====

	/** 현재 게임 내 날짜 (일 단위, 0부터 시작) */
	UFUNCTION(BlueprintPure, Category = "Time")
	int32 GetCurrentDay() const { return CurrentDay; }

	/** 하루 중 경과 시간 (0.0 ~ 1.0, HUD 시계 표시용) */
	UFUNCTION(BlueprintPure, Category = "Time")
	float GetDayProgress() const { return AccumulatedGameMinutes / MinutesPerDay; }

	/** 세이브 로드 시 복원용 */
	void SetCurrentDay(int32 Day) { CurrentDay = Day; AccumulatedGameMinutes = 0.f; }

	/** 시간을 지정 일수만큼 강제로 진행 (여관 취침/디버그 등). 하루씩 OnGameDayChanged를 Broadcast함. */
	UFUNCTION(BlueprintCallable, Category = "Time")
	void AdvanceDays(int32 Days);

	// ===== 델리게이트 =====

	/** 게임 내 날짜가 바뀔 때마다 Broadcast — 상인 리필 계산(3.4) 등이 구독 */
	UPROPERTY(BlueprintAssignable, Category = "Time")
	FOnGameDayChanged OnGameDayChanged;

private:
	/** 배속: 실시간 1초 = 게임 내 N분. 기획 확정 전 임시값 10 (게임 1일 = 실시간 144초) */
	UPROPERTY(EditDefaultsOnly, Category = "Time")
	float GameMinutesPerRealSecond = 10.f;

	static constexpr float MinutesPerDay = 1440.f; // 24시간 × 60분

	int32 CurrentDay = 0;
	float AccumulatedGameMinutes = 0.f;
	
};
