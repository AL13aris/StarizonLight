// 저작권 표기는 프로젝트 설정의 설명 항목에서 작성한다.

// 이 헤더가 한 번만 포함되도록 중복 선언을 막는다.
#pragma once

// CoreMinimal.h의 타입과 API 선언을 포함한다.
#include "CoreMinimal.h"
// Subsystems/GameInstanceSubsystem.h의 타입과 API 선언을 포함한다.
#include "Subsystems/GameInstanceSubsystem.h"
// Tickable.h의 타입과 API 선언을 포함한다.
#include "Tickable.h"
// 언리얼 리플렉션 도구가 생성한 타입 등록 코드를 포함한다.
#include "WorldTimeSubsystem.generated.h"




// 게임 날짜 변경 알림용 다중 구독 델리게이트 타입을 선언한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGameDayChanged, int32, NewDay);

// 다음 클래스를 언리얼 객체 타입으로 등록한다.
UCLASS()
// UWorldTimeSubsystem 타입을 정의하고 멤버 선언 범위를 준비한다.
class GAMECAPSTONE_API UWorldTimeSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
// WorldTimeSubsystem 상태를 관리하는 처리 범위를 시작한다.
{
	// 이 타입의 리플렉션·직렬화에 필요한 생성 코드를 삽입한다.
	GENERATED_BODY()
// 외부 호출에 공개할 멤버 영역을 시작한다.
public:
	// ===== 매 프레임 호출되는 게임 객체 인터페이스 =====
	// 현실 시간으로 게임 분을 누적하고 날짜 경과를 통지하는 함수의 인터페이스를 선언한다.
	virtual void Tick(float DeltaTime) override;
	// 틱 수행 시간 측정용 식별자를 제공하는 함수의 인터페이스를 선언한다.
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UWorldTimeSubsystem, STATGROUP_Tickables); }
	// 일시 정지 중 틱 허용 여부를 지정하는 함수의 인터페이스를 선언한다.
	virtual bool IsTickableWhenPaused() const override { return false; }
	// 에디터 틱 허용 여부를 지정하는 함수의 인터페이스를 선언한다.
	virtual bool IsTickableInEditor() const override { return false; }

	// ===== 시간 조회 =====

	// 현재 게임 내 날짜 (일 단위, 0부터 시작)
	// 현재 게임 날짜를 조회하는 함수를 블루프린트의 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "Time")
	// 현재 게임 날짜를 조회하는 함수의 인터페이스를 선언한다.
	int32 GetCurrentDay() const { return CurrentDay; }

	// 하루 중 경과 시간 (0.0 ~ 1.0, HUD 시계 표시용)
	// 하루 중 경과 비율을 조회하는 함수를 블루프린트의 값 조회에 노출한다.
	UFUNCTION(BlueprintPure, Category = "Time")
	// 누적 게임 분을 하루의 분 수로 나누어 현재 하루의 진행 비율을 반환한다.
	float GetDayProgress() const { return AccumulatedGameMinutes / MinutesPerDay; }

	// 세이브 로드 시 복원용
	// 게임 날짜를 지정하고 분 누적을 초기화하는 함수의 인터페이스를 선언한다.
	void SetCurrentDay(int32 Day) { CurrentDay = Day; AccumulatedGameMinutes = 0.f; }

	// 시간을 지정 일수만큼 강제로 진행 (여관 취침/디버그 등). 하루씩 OnGameDayChanged를 Broadcast함.
	// 지정 일수만큼 날짜를 진행하며 매일 알림을 발생하는 함수를 블루프린트 호출에 노출한다.
	UFUNCTION(BlueprintCallable, Category = "Time")
	// 지정 일수만큼 날짜를 진행하며 매일 알림을 발생하는 함수의 인터페이스를 선언한다.
	void AdvanceDays(int32 Days);

	// ===== 델리게이트 =====

	// 게임 내 날짜가 바뀔 때마다 Broadcast — 상인 리필 계산(3.4) 등이 구독
	// 게임 날짜 변경 알림을 블루프린트에서 이벤트를 구독할 수 있도록 공개한다.
	UPROPERTY(BlueprintAssignable, Category = "Time")
	// 게임 날짜 변경 알림을 보관할 변수를 선언한다.
	FOnGameDayChanged OnGameDayChanged;

// 이 클래스 내부에서만 사용할 상태와 보조 함수를 선언한다.
private:
	// 배속: 실시간 1초 = 게임 내 N분. 2026-11-24 사용자 결정으로 2 (게임 1일 = 실시간 720초 = 12분)
	// 현실 1초당 진행할 게임 분을 에디터에서 조정할 수 있는 속성으로 공개한다.
	UPROPERTY(EditDefaultsOnly, Category = "Time")
	// 현실 1초당 진행할 게임 분을 2.f으로 설정한다.
	float GameMinutesPerRealSecond = 2.f;

	// 24시간 × 60분
	// 게임 하루의 분 수를 1440.f으로 설정한다.
	static constexpr float MinutesPerDay = 1440.f;

	// 현재 게임 날짜를 0으로 설정한다.
	int32 CurrentDay = 0;
	// 하루 내 누적 게임 분을 0.f으로 설정한다.
	float AccumulatedGameMinutes = 0.f;

// WorldTimeSubsystem 상태를 관리하는 처리 범위를 마친다.
};
