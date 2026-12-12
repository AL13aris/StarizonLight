// 같은 헤더가 여러 번 포함되어도 선언을 한 번만 읽게 합니다.
#pragma once

// CoreMinimal.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "CoreMinimal.h"
// GameFramework/Pawn.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "GameFramework/Pawn.h"
// InputActionValue.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "InputActionValue.h"
// 언리얼 헤더 도구가 생성한 ShipPawn 리플렉션 선언을 포함합니다.
#include "ShipPawn.generated.h"

// UStaticMeshComponent 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class UStaticMeshComponent;
// USpringArmComponent 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class USpringArmComponent;
// UCameraComponent 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class UCameraComponent;
// UInputMappingContext 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class UInputMappingContext;
// UInputAction 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class UInputAction;

// 아래 class GAMECAPSTONE_API AShipPawn : public APawn 형식을 언리얼 클래스 정보에 등록합니다.
UCLASS()
// 물리 추진과 풍향 배율을 사용하는 별도 함선 폰 클래스를 선언합니다.
class GAMECAPSTONE_API AShipPawn : public APawn
// 시작 블록: 물리 추진과 풍향 배율을 사용하는 별도 함선 폰 클래스를 선언합니다.
{
	// 현재 클래스의 리플렉션과 생성에 필요한 언리얼 생성 코드를 삽입합니다.
	GENERATED_BODY()

// 외부 호출부가 사용할 함수와 상태의 공개 범위를 시작합니다.
public:
	// 물리 추진과 풍향 배율을 사용하는 별도 함선 폰의 생성자를 선언합니다.
	AShipPawn();

// 파생 클래스에서 사용할 구성 요소와 내부 처리의 보호 범위를 시작합니다.
protected:
	// 게임 시작 시 구성 요소와 초기 상태를 준비하는 처리 함수를 선언합니다.
	virtual void BeginPlay() override;

// 외부 호출부가 사용할 함수와 상태의 공개 범위를 시작합니다.
public:
	// 프레임마다 함선 상태를 갱신하는 처리 함수를 선언합니다.
	virtual void Tick(float DeltaTime) override;
	// 함선 조작 입력과 입력 매핑을 연결하는 처리 함수를 선언합니다.
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

// 컴포넌트

	// 별도 함선 폰의 물리 루트 메시를 편집기와 블루프린트에 읽기용으로 노출합니다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Components")
	// 별도 함선 폰의 물리 루트 메시를 보관할 변수를 선언합니다.
	TObjectPtr<UStaticMeshComponent> ShipMesh;

	// 별도 함선 폰의 추적 카메라 암을 편집기와 블루프린트에 읽기용으로 노출합니다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Components")
	// 별도 함선 폰의 추적 카메라 암을 보관할 변수를 선언합니다.
	TObjectPtr<USpringArmComponent> SpringArm;

	// 별도 함선 폰의 카메라를 편집기와 블루프린트에 읽기용으로 노출합니다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Components")
	// 별도 함선 폰의 카메라를 보관할 변수를 선언합니다.
	TObjectPtr<UCameraComponent> Camera;

// 입력

	// 배 조종에 사용할 강화 입력 매핑을 편집기에서 조절하고 블루프린트에서는 읽을 수 있게 노출합니다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship|Input")
	// 배 조종에 사용할 강화 입력 매핑을 보관할 변수를 선언합니다.
	TObjectPtr<UInputMappingContext> ShipMappingContext;

	// 별도 함선 폰의 추진 입력 액션을 편집기에서 조절하고 블루프린트에서는 읽을 수 있게 노출합니다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship|Input")
	// 별도 함선 폰의 추진 입력 액션을 보관할 변수를 선언합니다.
	TObjectPtr<UInputAction> ThrottleAction;

	// 별도 함선 폰의 조향 입력 액션을 편집기에서 조절하고 블루프린트에서는 읽을 수 있게 노출합니다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship|Input")
	// 별도 함선 폰의 조향 입력 액션을 보관할 변수를 선언합니다.
	TObjectPtr<UInputAction> TurnAction;


	// 전진 추진력
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Movement")
	// 별도 함선 폰의 전진·후진 추진력 계수를 계산해 보관합니다.
	float MoveForce = 800000.f;

	// 최대 전진 속도 제한
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Movement")
	// 별도 함선 폰의 기본 수평 최고 속도를 계산해 보관합니다.
	float MaxSpeed = 1500.f;

	// 회전 속도
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Movement")
	// 별도 함선 폰의 최대 좌우 회전 속도를 계산해 보관합니다.
	float TurnSpeed = 30.f;

// 바람

	// 수평 풍향을 나타내는 회전 각도를 편집기에서 조절하고 블루프린트에서도 수정할 수 있게 노출합니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Wind")
	// 수평 풍향을 나타내는 회전 각도를 계산해 보관합니다.
	float WindDirectionYaw = 0.f;

	// 순풍일 때 적용할 최대 속도 배율을 편집기에서 조절하고 블루프린트에서도 수정할 수 있게 노출합니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Wind")
	// 순풍일 때 적용할 최대 속도 배율을 계산해 보관합니다.
	float MaxWindBonus = 1.5f;

	// 역풍일 때 적용할 최소 속도 배율을 편집기에서 조절하고 블루프린트에서도 수정할 수 있게 노출합니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Wind")
	// 역풍일 때 적용할 최소 속도 배율을 계산해 보관합니다.
	float MinWindPenalty = 0.5f;

	// 현재 보간 중인 풍향 속도 배율을 편집기와 블루프린트에 읽기용으로 노출합니다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Wind")
	// 현재 보간 중인 풍향 속도 배율을 계산해 보관합니다.
	float CurrentWindMultiplier = 1.f;

// 상태 값

	// 현재 적용 중인 돛 출력 또는 전개율을 편집기와 블루프린트에 읽기용으로 노출합니다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Movement")
	// 현재 적용 중인 돛 출력 또는 전개율을 계산해 보관합니다.
	float CurrentSailPower = 0.f;

	// 현재 적용 중인 좌우 조향 입력을 편집기와 블루프린트에 읽기용으로 노출합니다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Movement")
	// 현재 적용 중인 좌우 조향 입력을 계산해 보관합니다.
	float CurrentTurnInput = 0.f;

	// 돛 출력 목표를 허용 범위 안으로 지정하는 처리를 블루프린트 호출 노드로 노출합니다.
	UFUNCTION(BlueprintCallable, Category = "Ship")
	// 돛 출력 목표를 허용 범위 안으로 지정하는 처리 함수를 선언합니다.
	void SetSailPower(float Value);

	// 좌우 조향 입력을 허용 범위 안으로 지정하는 처리를 블루프린트 호출 노드로 노출합니다.
	UFUNCTION(BlueprintCallable, Category = "Ship")
	// 좌우 조향 입력을 허용 범위 안으로 지정하는 처리 함수를 선언합니다.
	void Turn(float Value);

	// 바람과 선체 또는 돛의 방향으로 추진 보정을 구하는 처리를 블루프린트 호출 노드로 노출합니다.
	UFUNCTION(BlueprintCallable, Category = "Ship")
	// 바람과 선체 또는 돛의 방향으로 추진 보정을 구하는 처리 함수를 선언합니다.
	void ApplyWindModifier(float DeltaTime);

// 이 클래스 내부에서만 사용할 입력 처리의 비공개 범위를 시작합니다.
private:
	// 지속 중인 추진 입력을 돛 출력에 전달하는 처리 함수를 선언합니다.
	void OnThrottle(const FInputActionValue& Value);
	// 추진 입력이 끝나면 돛 출력을 지우는 처리 함수를 선언합니다.
	void OnThrottleCompleted(const FInputActionValue& Value);
	// 지속 중인 조향 입력을 회전에 전달하는 처리 함수를 선언합니다.
	void OnTurn(const FInputActionValue& Value);
	// 조향 입력이 끝나면 회전 입력을 지우는 처리 함수를 선언합니다.
	void OnTurnCompleted(const FInputActionValue& Value);
// 종료 블록: 물리 추진과 풍향 배율을 사용하는 별도 함선 폰 클래스를 선언합니다.
};