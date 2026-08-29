// Fill out your copyright notice in the Description page of Project Settings.


#include "SystemManager/WorldTimeSubsystem.h"

void UWorldTimeSubsystem::Tick(float DeltaTime)
{
	// 실시간 1초 = 게임 내 GameMinutesPerRealSecond 분
	AccumulatedGameMinutes += DeltaTime * GameMinutesPerRealSecond;

	// 하루(1440분) 경과 시 날짜 증가
	while (AccumulatedGameMinutes >= MinutesPerDay)
	{
		AccumulatedGameMinutes -= MinutesPerDay;
		++CurrentDay;
		OnGameDayChanged.Broadcast(CurrentDay);
	}
}

void UWorldTimeSubsystem::AdvanceDays(int32 Days)
{
	for (int32 d = 0; d < Days; ++d)
	{
		++CurrentDay;
		OnGameDayChanged.Broadcast(CurrentDay);
	}
}