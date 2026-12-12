// 프로젝트 설정의 설명 페이지에서 저작권 고지를 작성한다.

// 이 헤더의 중복 포함을 막는다.
#pragma once

// CoreMinimal.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "CoreMinimal.h"
// GameFramework/Character.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "GameFramework/Character.h"
// GameFramework/CharacterMovementComponent.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "GameFramework/CharacterMovementComponent.h"

// 언리얼 헤더 도구의 자동 생성 코드를 포함하며 헤더 포함 목록의 마지막에 둔다.
#include "PlayerCharacter.generated.h"

// USpringArmComponent 자료형을 포인터·참조 선언에 사용하도록 전방 선언한다.
class USpringArmComponent;
// UCameraComponent 자료형을 포인터·참조 선언에 사용하도록 전방 선언한다.
class UCameraComponent;
// USphereComponent 자료형을 포인터·참조 선언에 사용하도록 전방 선언한다.
class USphereComponent;
// UInputAction 자료형을 포인터·참조 선언에 사용하도록 전방 선언한다.
class UInputAction;
// UInputMappingContext 자료형을 포인터·참조 선언에 사용하도록 전방 선언한다.
class UInputMappingContext;
// UWaterBodyComponent 자료형을 포인터·참조 선언에 사용하도록 전방 선언한다.
class UWaterBodyComponent;
// FInputActionValue 자료형을 포인터·참조 선언에 사용하도록 전방 선언한다.
struct FInputActionValue;

// 워터 바디 기반 수면 이동을 새 에셋·파일 없이 캐릭터와 같은 파일에서 정의한다.
// 이 클래스를 언리얼 리플렉션 시스템에 등록한다.
UCLASS()
// 워터 바디 수면을 따라 이동하는 캐릭터 이동 컴포넌트를 정의한다.
class GAMECAPSTONE_API UPlayerSurfaceMovementComponent : public UCharacterMovementComponent
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 언리얼 리플렉션과 객체 등록에 필요한 자동 생성 코드를 삽입한다.
    GENERATED_BODY()

// 외부에서도 접근할 수 있는 멤버의 선언 영역이다.
public:
    // 수면 이동에 사용할 수영 속도와 감속·이동 가능 설정을 초기화한다.
    UPlayerSurfaceMovementComponent();
    // 기본 이동 갱신 전에 현재 수면 수영 상태를 갱신한다.
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
        // 현재 틱 함수 정보를 받고 엔진의 컴포넌트 갱신을 재정의한다.
        FActorComponentTickFunction* ThisTickFunction) override;
    // 수면 수영 중에는 별도 물리 볼륨의 수영 전환이 수면 상태를 덮어쓰지 않게 한다.
    virtual void PhysicsVolumeChanged(APhysicsVolume* NewVolume) override;

    // 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swimming|Surface")
    // 워터 바디를 이용한 수면 수영 기능의 사용 여부를 지정한다.
    bool bEnableSurfaceSwimming = true;

    // 캡슐 중심보다 높은 수면 위치를 캡슐 반높이에 대한 비율로 지정한다.
    // 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swimming|Surface",
        // 앞선 속성에 에디터 입력 범위와 명시된 단위 메타데이터를 적용한다.
        meta = (ClampMin = "0.2", ClampMax = "0.8"))
    // 캡슐 반높이에 대한 수면 잠김 비율을 기본 0.4로 지정한다.
    float SurfaceImmersionRatio = 0.4f;

    // 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swimming|Surface",
        // 앞선 속성에 에디터 입력 범위와 명시된 단위 메타데이터를 적용한다.
        meta = (ClampMin = "0.1"))
    // 목표 수면 높이로 따라가는 지수 보간 속도를 기본 4로 지정한다.
    float SurfaceFollowRate = 4.f;

    // 에디터 편집과 블루프린트 읽기·쓰기가 가능한 속성으로 등록한다.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swimming|Surface",
        // 앞선 속성에 에디터 입력 범위와 명시된 단위 메타데이터를 적용한다.
        meta = (ClampMin = "1.0", Units = "cm/s"))
    // 수면 추종의 최대 수직 속도를 센티미터/초 단위로 제한한다.
    float MaxSurfaceVerticalSpeed = 300.f;

// 이 클래스와 파생 클래스에서 접근할 멤버의 선언 영역이다.
protected:
    // 수평 입력 이동과 제한된 수직 수면 추종을 충돌 검사·계단 오르기와 함께 계산한다.
    virtual void PhysSwimming(float DeltaTime, int32 Iterations) override;

// 이 클래스 내부에서만 접근할 멤버의 선언 영역이다.
private:
    // 워터 바디의 실제 영역을 검사하고 파도를 포함한 가장 높은 수면 높이를 찾는다.
    bool FindWaterSurface(float& OutSurfaceZ);
    // 수심·갑판·바닥·복원 상태를 바탕으로 보행·낙하·수면 수영 전환을 결정한다.
    void UpdateSurfaceSwimming();
    // 별도 수면 추종 수영이 활성화됐는지 기록한다.
    bool bSurfaceSwimming = false;
    // 최근 찾은 월드 수면 높이를 보관한다.
    float SurfaceZ = 0.f;
    // 워터 바디 목록을 다음에 갱신할 월드 시간을 보관한다.
    double NextWaterCacheRefresh = 0.0;
    // 스트리밍을 고려해 조회할 워터 바디를 약한 참조로 보관한다.
    TArray<TWeakObjectPtr<UWaterBodyComponent>> WaterBodies;
// 구조체·클래스 또는 초기화 목록의 정의를 마친다.
};

// 이 클래스를 언리얼 리플렉션 시스템에 등록한다.
UCLASS()
// 보행·수영·입력·상호작용을 담당하는 플레이어 캐릭터를 정의한다.
class GAMECAPSTONE_API APlayerCharacter : public ACharacter
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 언리얼 리플렉션과 객체 등록에 필요한 자동 생성 코드를 삽입한다.
	GENERATED_BODY()

// 외부에서도 접근할 수 있는 멤버의 선언 영역이다.
public:
	// 캐릭터 속성의 기본값을 초기화한다.
	// 수면 이동 컴포넌트와 카메라·상호작용 감지기를 구성한다.
	APlayerCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

// 이 클래스와 파생 클래스에서 접근할 멤버의 선언 영역이다.
protected:
	// 게임 시작 또는 액터 생성 후 초기화를 수행한다.
	// 플레이 시작 시 부모 초기화와 이 클래스의 시작 준비를 수행한다.
	virtual void BeginPlay() override;

// 외부에서도 접근할 수 있는 멤버의 선언 영역이다.
public:
	// 매 프레임 기본 갱신을 수행한다.
	// 부모 클래스에 프레임 경과 시간을 전달해 기본 갱신을 이어 간다.
	virtual void Tick(float DeltaTime) override;

	// 플레이어 입력과 실행할 기능을 연결한다.
	// 로컬 입력 매핑을 적용하고 이동·시점·상호작용·점프 액션을 연결한다.
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	// 카메라 암
	// 컴포넌트 참조를 에디터에서 표시하고 블루프린트에서 읽을 수 있게 등록한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	// 카메라 거리와 회전을 제어하는 스프링 암을 보관한다.
	USpringArmComponent* CameraArm;

	// 카메라
	// 컴포넌트 참조를 에디터에서 표시하고 블루프린트에서 읽을 수 있게 등록한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	// 캐릭터를 따라가는 카메라 컴포넌트를 보관한다.
	UCameraComponent* FollowCamera;

	// 컴포넌트 참조를 에디터에서 표시하고 블루프린트에서 읽을 수 있게 등록한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	// 주변 상호작용 대상을 찾을 구체 감지기를 보관한다.
	USphereComponent* InteractionDetector;
	

	// 입력 액션과 매핑 설정이다.

	// 에디터에서 기본값과 배치 인스턴스 값을 편집할 수 있게 등록한다.
	UPROPERTY(EditAnywhere, Category = "Input")
	// 로컬 플레이어에게 적용할 기본 입력 매핑을 지정한다.
	UInputMappingContext* DefaultMappingContext;

	// 에디터에서 기본값과 배치 인스턴스 값을 편집할 수 있게 등록한다.
	UPROPERTY(EditAnywhere, Category = "Input")
	// 이동 축 입력 액션을 지정한다.
	UInputAction* MoveAction;

	// 에디터에서 기본값과 배치 인스턴스 값을 편집할 수 있게 등록한다.
	UPROPERTY(EditAnywhere, Category = "Input")
	// 상호작용 시작 입력 액션을 지정한다.
	UInputAction* InteractAction;

	// 에디터에서 기본값과 배치 인스턴스 값을 편집할 수 있게 등록한다.
	UPROPERTY(EditAnywhere, Category = "Input")
	// 점프 시작·종료 입력 액션을 지정한다.
	UInputAction* JumpAction;

	// 에디터에서 기본값과 배치 인스턴스 값을 편집할 수 있게 등록한다.
	UPROPERTY(EditAnywhere, Category = "Input")
	// 시점 회전 입력 액션을 지정한다.
	UInputAction* LookAction;

	// 언리얼이 이 멤버의 참조와 직렬화를 관리하도록 속성으로 등록한다.
	UPROPERTY()
	// 현재 우선 선택한 상호작용 대상 액터를 보관한다.
	AActor* CurrentInteractable;

	// 입력 액션의 2차원 이동 축을 읽어 캐릭터 이동 처리에 전달한다.
	void Move(const FInputActionValue& Value);

	// 시점 회전 입력을 처리한다.
	// 입력 액션의 2차원 시점 축을 읽어 카메라 회전 처리에 전달한다.
	void Look(const FInputActionValue& Value);

	// 블루프린트 실행 핀으로 호출할 수 있는 함수로 등록한다.
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	// 수영 중에는 재탑승 가능한 배를 찾고 지상에서는 겹친 상호작용 대상을 다시 선택한다.
	void Interact();

	// 블루프린트 실행 핀으로 호출할 수 있는 함수로 등록한다.
	UFUNCTION(BlueprintCallable, Category = "Input")
	// 컨트롤러의 수평 시점 방향을 기준으로 전후·좌우 이동 입력을 적용한다.
	virtual void DoMove(float Right, float Forward);

	// 블루프린트 실행 핀으로 호출할 수 있는 함수로 등록한다.
	UFUNCTION(BlueprintCallable, Category = "Input")
	// 컨트롤러에 수평 회전과 부호를 반전한 수직 회전 입력을 적용한다.
	virtual void DoLook(float Yaw, float Pitch);

	// 블루프린트 실행 핀으로 호출할 수 있는 함수로 등록한다.
	UFUNCTION(BlueprintCallable, Category = "Input")
	// 캐릭터 기본 점프를 시작한다.
	virtual void DoJumpStart();

	// 블루프린트 실행 핀으로 호출할 수 있는 함수로 등록한다.
	UFUNCTION(BlueprintCallable, Category = "Input")
	// 캐릭터 기본 점프의 추가 상승 입력을 끝낸다.
	virtual void DoJumpEnd();

	// 동적 이벤트 연결에 사용할 수 있도록 함수를 언리얼 리플렉션에 등록한다.
	UFUNCTION()
	// 겹침을 시작한 액터가 상호작용 인터페이스를 가지면 현재 대상으로 기억한다.
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	// 동적 이벤트 연결에 사용할 수 있도록 함수를 언리얼 리플렉션에 등록한다.
	UFUNCTION()
	// 현재 대상과 다른 컴포넌트도 더 이상 겹치지 않을 때만 대상 참조를 비운다.
	void OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	// ===== 디버그 콘솔 명령 (테스트 전용 — 검증 끝나면 제거) =====
	// 사용법: PIE 중 ` 키로 콘솔 열고 아래 명령 입력
	// Debug_AddItem food 22      → 인벤토리에 food 22개 추가
	// Debug_PrintInventory는 GameInstance의 공통 명령으로 보행·배 탑승 중 모두 사용한다.
	// Debug_CompleteQuest test_merchant → 해당 상인 퀘스트 완료 강제 시도

	// 게임 콘솔에서 이름과 인자를 입력해 실행할 수 있는 명령으로 등록한다.
	UFUNCTION(Exec)
	// 디버그 콘솔에서 지정 아이템을 인벤토리에 추가하고 결과를 출력한다.
	void Debug_AddItem(FName ItemID, int32 Qty);


	// 게임 콘솔에서 이름과 인자를 입력해 실행할 수 있는 명령으로 등록한다.
	UFUNCTION(Exec)
	// 디버그 콘솔에서 게임 인스턴스의 퀘스트 완료를 직접 시도하고 결과를 출력한다.
	void Debug_CompleteQuest(FName MerchantID);

	// Debug_SkipDay 3   → 게임 내 시간을 3일 강제로 넘김 (상인 재고 리필 확인용)
	// 게임 콘솔에서 이름과 인자를 입력해 실행할 수 있는 명령으로 등록한다.
	UFUNCTION(Exec)
	// 디버그 콘솔에서 하루 이상 날짜를 넘겨 날짜 이벤트와 재입고를 시험한다.
	void Debug_SkipDay(int32 Days);

// 구조체·클래스 또는 초기화 목록의 정의를 마친다.
};
