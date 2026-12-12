// 저작권 표기는 프로젝트 설정의 설명 항목에서 작성한다.

// 이 헤더가 한 번만 포함되도록 중복 선언을 막는다.
#pragma once

// CoreMinimal.h의 타입과 API 선언을 포함한다.
#include "CoreMinimal.h"
// GameFramework/Actor.h의 타입과 API 선언을 포함한다.
#include "GameFramework/Actor.h"
// TimerManager.h의 타입과 API 선언을 포함한다.
#include "TimerManager.h"
// 언리얼 리플렉션 도구가 생성한 타입 등록 코드를 포함한다.
#include "PortArea.generated.h"

// UBoxComponent 타입을 전방 선언해 포인터 참조를 허용한다.
class UBoxComponent;
// UArrowComponent 타입을 전방 선언해 포인터 참조를 허용한다.
class UArrowComponent;
// APlayerCharacter 타입을 전방 선언해 포인터 참조를 허용한다.
class APlayerCharacter;
// UPrimitiveComponent 타입을 전방 선언해 포인터 참조를 허용한다.
class UPrimitiveComponent;
// APlayerShipPawn 타입을 전방 선언해 포인터 참조를 허용한다.
class APlayerShipPawn;
// UAudioComponent 타입을 전방 선언해 포인터 참조를 허용한다.
class UAudioComponent;
// USoundBase 타입을 전방 선언해 포인터 참조를 허용한다.
class USoundBase;

// PortShipEvent용 다중 구독 델리게이트 타입을 선언한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPortShipEvent, FName, PortID, APlayerShipPawn*, Ship);

// 항구마다 서로 겹치지 않는 영역을 하나 배치하며 감지에 빙의 상태는 요구하지 않는다.
// 다음 클래스를 언리얼 객체 타입으로 등록한다.
UCLASS()
// APortArea 타입을 정의하고 멤버 선언 범위를 준비한다.
class GAMECAPSTONE_API APortArea : public AActor
// PortArea 상태를 관리하는 처리 범위를 시작한다.
{
	// 이 타입의 리플렉션·직렬화에 필요한 생성 코드를 삽입한다.
	GENERATED_BODY()

// 외부 호출에 공개할 멤버 영역을 시작한다.
public:
	// 항구 감지 영역과 복귀 배치 안내 컴포넌트를 구성하는 처리를 호출한다.
	APortArea();

	// 항구 입출항 감지 박스를 에디터에서 확인할 수 있는 속성으로 공개한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Port")
	// 항구 입출항 감지 박스를 보관할 변수를 선언한다.
	TObjectPtr<UBoxComponent> ArrivalArea;

	// 플레이 시작 전에 섬을 구분하는 고유 식별자를 지정한다.
	// 이 항구의 고유 식별자를 에디터에서 조정할 수 있는 속성으로 공개한다.
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Port")
	// 이 항구의 고유 식별자를 지정된 식별자 없음으로 설정한다.
	FName PortID = NAME_None;

	// 저장된 변환을 유지하는 기존 기준점이며 새 배치 조절은 PlayerReturnBox에서 한다.
	// 기존 플레이어 복귀 기준점을 에디터에서 확인할 수 있는 속성으로 공개한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Port|Return")
	// 기존 플레이어 복귀 기준점을 보관할 변수를 선언한다.
	TObjectPtr<UArrowComponent> PlayerReturnPoint;

	// 충돌을 막지 않는 시각적 배치 안내이며 바닥 중심이 플레이어 발 위치가 된다.
	// 플레이어 복귀 공간 안내 박스를 에디터에서 확인할 수 있는 속성으로 공개한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Port|Return")
	// 플레이어 복귀 공간 안내 박스를 보관할 변수를 선언한다.
	TObjectPtr<UBoxComponent> PlayerReturnBox;

	// 플레이어 박스의 방향 화살표이며 복귀 시 월드 수평 회전값을 사용한다.
	// 플레이어 복귀 방향 화살표를 에디터에서 확인할 수 있는 속성으로 공개한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Port|Return")
	// 플레이어 복귀 방향 화살표를 보관할 변수를 선언한다.
	TObjectPtr<UArrowComponent> PlayerReturnDirection;

	// 저장된 배 변환을 보존하기 위해 유지하는 기존 배 배치 기준점이다.
	// 기존 배 복귀 기준점을 에디터에서 확인할 수 있는 속성으로 공개한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Port|Return")
	// 기존 배 복귀 기준점을 보관할 변수를 선언한다.
	TObjectPtr<UArrowComponent> ShipReturnPoint;

	// 배 공간의 대략적 안내이며 중심은 선체 루트 위치이고 실제 선체 충돌 검사는 별도로 한다.
	// 배 복귀 공간 안내 박스를 에디터에서 확인할 수 있는 속성으로 공개한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Port|Return")
	// 배 복귀 공간 안내 박스를 보관할 변수를 선언한다.
	TObjectPtr<UBoxComponent> ShipReturnBox;

	// 배 박스에 붙인 방향 화살표이며 복귀 시 월드 수평 회전값을 사용한다.
	// 배 복귀 방향 화살표를 에디터에서 확인할 수 있는 속성으로 공개한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Port|Return")
	// 배 복귀 방향 화살표를 보관할 변수를 선언한다.
	TObjectPtr<UArrowComponent> ShipReturnDirection;

	// 각 항구의 플레이어와 배 복귀 표시를 모두 배치한 뒤 이 설정을 켠다.
	// 복귀 위치 배치 완료 여부를 에디터에서 조정할 수 있는 속성으로 공개한다.
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Port|Return")
	// 복귀 위치 배치 완료 여부를 거짓으로 설정한다.
	bool bReturnPointsConfigured = false;

	// 항구 환경음을 내는 3D 음원이며, 레벨에서 이 컴포넌트를 부두 쪽으로 옮겨 음원 위치를 정한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Port|Audio")
	// 항구 환경음 3D 재생 컴포넌트를 보관할 변수를 선언한다.
	TObjectPtr<UAudioComponent> HarborAmbientAudio;

	// 항구 루프 사운드이며 기본값은 /Game/_Main/10_SFX/Ambient/Amb_Harbor_Loop_Mono다. 항구마다 바꾸거나 MetaSound Source로 바꿔도 된다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Port|Audio")
	// 항구 루프 사운드 에셋을 보관할 변수를 선언한다.
	TObjectPtr<USoundBase> HarborAmbientSound;

	// 이 반경(cm) 안에서는 최대 볼륨으로 들린다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Port|Audio", meta = (ClampMin = "0.0", Units = "cm"))
	// 최대 볼륨 반경을 3000cm로 설정한다.
	float HarborAudioInnerRadius = 3000.f;

	// 최대 볼륨 반경 바깥에서 이 거리(cm)에 걸쳐 0까지 줄어든다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Port|Audio", meta = (ClampMin = "1.0", Units = "cm"))
	// 감쇠 거리를 12000cm로 설정한다.
	float HarborAudioFalloffDistance = 12000.f;

	// 항구 환경음의 볼륨 배율을 조정한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Port|Audio", meta = (ClampMin = "0.0"))
	// 볼륨 배율을 1로 설정한다.
	float HarborAmbientVolume = 1.f;

	// 이어하기 위치 복원 전용이며 일반 입항에서는 순간 이동이나 배 생성을 수행하지 않는다.
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 함수의 인터페이스를 선언한다.
	bool TryRestoreActors(APlayerCharacter* Player, APlayerShipPawn* Ship, FString& FailReason);
	// 복원된 배의 항구 겹침 확인을 예약하는 함수의 인터페이스를 선언한다.
	void RefreshAfterPortRestore();

	// 하선 상태에서 플레이어 배를 지정 항구의 ShipReturnBox 위치·ShipReturnDirection Yaw로 불러온다(상인 메뉴의 "배 불러오기" 버튼용).
	// 상인 BP에서는 MerchantRef의 HomePortID를 TargetPortID에 연결하며, 실패 시 FailReason에 안내 문구를 돌려준다.
	UFUNCTION(BlueprintCallable, Category = "Port|Recall", meta = (WorldContext = "WorldContextObject"))
	// 항구 식별자로 PortArea를 찾아 플레이어 배 불러오기를 요청하는 정적 함수의 인터페이스를 선언한다.
	static bool RecallPlayerShipToPort(const UObject* WorldContextObject, FName TargetPortID, FString& FailReason);

	// 조종 중·파괴·전투 중·배 위 탑승·위치 막힘을 검사한 뒤 배를 이 항구의 복귀 위치로 옮기는 함수의 인터페이스를 선언한다.
	bool TryRecallShip(APlayerCharacter* Player, APlayerShipPawn* Ship, FString& FailReason);

	// 배 입항 알림을 블루프린트에서 이벤트를 구독할 수 있도록 공개한다.
	UPROPERTY(BlueprintAssignable, Category = "Port")
	// 배 입항 알림을 보관할 변수를 선언한다.
	FPortShipEvent OnPortEntered;

	// 배 출항 알림을 블루프린트에서 이벤트를 구독할 수 있도록 공개한다.
	UPROPERTY(BlueprintAssignable, Category = "Port")
	// 배 출항 알림을 보관할 변수를 선언한다.
	FPortShipEvent OnPortExited;

// 이 클래스와 파생 클래스가 사용할 멤버 영역을 시작한다.
protected:
	// 항구 식별자 확인 후 겹침 알림과 초기 감지를 연결하는 함수의 인터페이스를 선언한다.
	virtual void BeginPlay() override;
	// 항구 타이머·겹침 알림·방문 캐시를 정리하는 함수의 구현을 정의한다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	// 감쇠 반경을 적용하고 항구 환경음 3D 루프를 시작하는 함수의 인터페이스를 선언한다.
	void StartHarborAmbientAudio();

// 이 클래스 내부에서만 사용할 상태와 보조 함수를 선언한다.
private:
	// 항구 영역 진입 알림을 배 단위 갱신으로 예약하는 함수를 언리얼 함수 시스템에 등록한다.
	UFUNCTION()
	// 항구 영역 진입 알림을 배 단위 갱신으로 예약하는 함수의 인터페이스를 선언한다.
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		// 영역과 겹친 상대 컴포넌트를 이 함수의 입력 또는 출력 인자로 선언한다.
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	// 항구 영역 이탈 알림을 배 단위 갱신으로 예약하는 함수를 언리얼 함수 시스템에 등록한다.
	UFUNCTION()
	// 항구 영역 이탈 알림을 배 단위 갱신으로 예약하는 함수의 인터페이스를 선언한다.
	void HandleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		// 영역과 겹친 상대 컴포넌트를 이 함수의 입력 또는 출력 인자로 선언한다.
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	// 이어하기 복귀와 배 불러오기가 함께 쓰는 배 복귀 위치 검사(설정·항구 범위·선체 겹침·이 항구 겹침) 함수의 인터페이스를 선언한다.
	bool CheckShipReturnPlacement(const APlayerShipPawn* Ship, AActor* IgnoredActor, FVector& OutLocation, FRotator& OutRotation, FString& FailReason) const;

	// 중복 예약 없이 다음 틱에 항구 겹침을 대조하는 함수의 인터페이스를 선언한다.
	void QueueOverlapRefresh();
	// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 함수의 인터페이스를 선언한다.
	void RefreshOverlappingShips();

	// 해상 전투 상태 변경 이벤트에 연결할 수 있도록 리플렉션에 등록한다.
	UFUNCTION()
	// 전투가 끝나면 항구 영역 안의 배를 다시 확인해 미뤄 둔 입항을 처리한다.
	void HandleCombatStateChanged(bool bInCombat);

	// 현재 방문 배의 약한 참조 집합을 보관할 변수를 선언한다.
	TSet<TWeakObjectPtr<APlayerShipPawn>> VisitingShips;
	// 항구 겹침 갱신 예약 핸들을 보관할 변수를 선언한다.
	FTimerHandle OverlapRefreshTimer;
	// 항구 겹침 갱신 예약 여부를 거짓으로 설정한다.
	bool bRefreshQueued = false;
// PortArea 상태를 관리하는 처리 범위를 마친다.
};
