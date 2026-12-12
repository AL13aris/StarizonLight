// 저작권 표기는 프로젝트 설정의 설명 항목에서 작성한다.


// SystemManager/WorldTimeSubsystem.h의 타입과 API 선언을 포함한다.
#include "SystemManager/WorldTimeSubsystem.h"

// 현실 시간으로 게임 분을 누적하고 날짜 경과를 통지하는 함수의 구현을 정의한다.
void UWorldTimeSubsystem::Tick(float DeltaTime)
// 현실 시간으로 게임 분을 누적하고 날짜 경과를 통지하는 처리 범위를 시작한다.
{
	// 실시간 1초 = 게임 내 GameMinutesPerRealSecond 분
	// 이번 프레임의 현실 경과 초에 게임 시간 배율을 곱해 누적 게임 분에 더한다.
	AccumulatedGameMinutes += DeltaTime * GameMinutesPerRealSecond;

	// 하루(1440분) 경과 시 날짜 증가
	// 누적 시간이 하루 이상이면 남은 날짜 경과를 빠짐없이 반복 처리한다.
	while (AccumulatedGameMinutes >= MinutesPerDay)
	// 현실 시간으로 게임 분을 누적하고 날짜 경과를 통지하는 처리 범위를 시작한다.
	{
		// 처리한 하루의 분 수를 누적 시간에서 빼고 다음 날의 나머지 시간을 남긴다.
		AccumulatedGameMinutes -= MinutesPerDay;
		// 현재 게임 날짜를 1 증가시킨다.
		++CurrentDay;
		// 게임 날짜 변경 알림: 구독자에게 상태 변경이나 처리 결과를 통지한다.
		OnGameDayChanged.Broadcast(CurrentDay);
	// 현실 시간으로 게임 분을 누적하고 날짜 경과를 통지하는 처리 범위를 마친다.
	}
// 현실 시간으로 게임 분을 누적하고 날짜 경과를 통지하는 처리 범위를 마친다.
}

// 지정 일수만큼 날짜를 진행하며 매일 알림을 발생하는 함수의 구현을 정의한다.
void UWorldTimeSubsystem::AdvanceDays(int32 Days)
// 지정 일수만큼 날짜를 진행하며 매일 알림을 발생하는 처리 범위를 시작한다.
{
	// 요청한 일수만큼 날짜 진행과 변경 알림을 반복한다.
	for (int32 d = 0; d < Days; ++d)
	// 지정 일수만큼 날짜를 진행하며 매일 알림을 발생하는 처리 범위를 시작한다.
	{
		// 현재 게임 날짜를 1 증가시킨다.
		++CurrentDay;
		// 게임 날짜 변경 알림: 구독자에게 상태 변경이나 처리 결과를 통지한다.
		OnGameDayChanged.Broadcast(CurrentDay);
	// 지정 일수만큼 날짜를 진행하며 매일 알림을 발생하는 처리 범위를 마친다.
	}
// 지정 일수만큼 날짜를 진행하며 매일 알림을 발생하는 처리 범위를 마친다.
}