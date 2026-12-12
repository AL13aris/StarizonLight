// ShipPawn.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "ShipPawn.h"
// Components/StaticMeshComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Components/StaticMeshComponent.h"
// GameFramework/SpringArmComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "GameFramework/SpringArmComponent.h"
// Camera/CameraComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Camera/CameraComponent.h"
// Components/InputComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Components/InputComponent.h"
// GameFramework/PlayerController.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "GameFramework/PlayerController.h"
// Engine/LocalPlayer.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Engine/LocalPlayer.h"
// EnhancedInputComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "EnhancedInputComponent.h"
// EnhancedInputSubsystems.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "EnhancedInputSubsystems.h"
// InputMappingContext.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "InputMappingContext.h"
// InputAction.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "InputAction.h"
// Engine/Engine.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Engine/Engine.h"

// 물리 추진과 풍향 배율을 사용하는 별도 함선 폰의 생성자를 정의합니다.
AShipPawn::AShipPawn()
// 시작 블록: 물리 추진과 풍향 배율을 사용하는 별도 함선 폰의 생성자를 정의합니다.
{
	// 함선 이동과 시점을 매 프레임 갱신하도록 액터 틱을 켭니다.
	PrimaryActorTick.bCanEverTick = true;

	// 별도 함선 폰의 물리 루트 메시를 기본 하위 컴포넌트로 생성합니다.
	ShipMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShipMesh"));
	// 물리 선체 메시를 액터의 루트로 지정합니다.
	SetRootComponent(ShipMesh);
	// 별도 함선 폰의 물리 루트 메시의 물리 시뮬레이션을 켭니다.
	ShipMesh->SetSimulatePhysics(true);

	// 별도 함선 폰의 추적 카메라 암을 기본 하위 컴포넌트로 생성합니다.
	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	// 별도 함선 폰의 추적 카메라 암을 ShipMesh에 부착해 부모 움직임을 따르게 합니다.
	SpringArm->SetupAttachment(ShipMesh);
	// 별도 함선 폰의 기본 카메라 거리를 1500cm로 지정합니다.
	SpringArm->TargetArmLength = 1500.f;
	// 별도 함선 폰의 카메라가 기본으로 25도 아래를 내려다보게 합니다.
	SpringArm->SetRelativeRotation(FRotator(-25.f, 0.f, 0.f));
	// 별도 함선 폰의 카메라가 이동을 부드럽게 따라가도록 지연을 켭니다.
	SpringArm->bEnableCameraLag = true;
	// 별도 함선 폰의 카메라 암이 장애물 때문에 길이를 줄이는 검사를 끕니다.
	SpringArm->bDoCollisionTest = false;

	// 별도 함선 폰의 카메라를 기본 하위 컴포넌트로 생성합니다.
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	// 별도 함선 폰의 카메라를 SpringArm에 부착해 부모 움직임을 따르게 합니다.
	Camera->SetupAttachment(SpringArm);

	// [삭제 예정] 배 자동 빙의 — 6.1 BoardShip()/ExitShip()과 충돌, 탑승 시점에 명시적으로 Possess 하도록 변경 예정
	AutoPossessPlayer = EAutoReceiveInput::Player0;
// 종료 블록: 물리 추진과 풍향 배율을 사용하는 별도 함선 폰의 생성자를 정의합니다.
}

// 게임 시작 시 구성 요소와 초기 상태를 준비하는 처리 함수를 정의합니다.
void AShipPawn::BeginPlay()
// 시작 블록: 게임 시작 시 구성 요소와 초기 상태를 준비하는 처리 함수를 정의합니다.
{
	// 부모 클래스의 게임 시작 시 구성 요소와 초기 상태를 준비하는 처리를 먼저 수행합니다.
	Super::BeginPlay();

	// 함선을 조종하는 플레이어 컨트롤러가 있는지 확인합니다.
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	// 시작 블록: 함선을 조종하는 플레이어 컨트롤러가 있는지 확인합니다.
	{
		// 입력 매핑을 추가할 로컬 플레이어 서브시스템을 조회하기 시작합니다.
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			// 현재 로컬 플레이어에서 강화 입력 서브시스템을 찾아 매핑 연결을 준비합니다.
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		// 시작 블록: 현재 로컬 플레이어에서 강화 입력 서브시스템을 찾아 매핑 연결을 준비합니다.
		{
			// 배 입력 매핑 에셋이 지정된 경우에만 등록합니다.
			if (ShipMappingContext)
			// 시작 블록: 배 입력 매핑 에셋이 지정된 경우에만 등록합니다.
			{
				// 로컬 플레이어에 배 조작 입력 매핑을 우선순위 0으로 추가합니다.
				Subsystem->AddMappingContext(ShipMappingContext, 0);
			// 종료 블록: 배 입력 매핑 에셋이 지정된 경우에만 등록합니다.
			}
		// 종료 블록: 현재 로컬 플레이어에서 강화 입력 서브시스템을 찾아 매핑 연결을 준비합니다.
		}
	// 종료 블록: 함선을 조종하는 플레이어 컨트롤러가 있는지 확인합니다.
	}
// 종료 블록: 게임 시작 시 구성 요소와 초기 상태를 준비하는 처리 함수를 정의합니다.
}

// 프레임마다 함선 상태를 갱신하는 처리 함수를 정의합니다.
void AShipPawn::Tick(float DeltaTime)
// 시작 블록: 프레임마다 함선 상태를 갱신하는 처리 함수를 정의합니다.
{
	// 부모 클래스의 프레임마다 함선 상태를 갱신하는 처리를 먼저 수행합니다.
	Super::Tick(DeltaTime);

	// 물리 선체가 없거나 시뮬레이션 중이 아니면 이동 계산을 중단합니다.
	if (!ShipMesh || !ShipMesh->IsSimulatingPhysics())
	// 시작 블록: 물리 선체가 없거나 시뮬레이션 중이 아니면 이동 계산을 중단합니다.
	{
		// 프레임마다 함선 상태를 갱신하는 처리를 이 지점에서 종료합니다.
		return;
	// 종료 블록: 물리 선체가 없거나 시뮬레이션 중이 아니면 이동 계산을 중단합니다.
	}

	// 풍향 보정 배율 계산
	ApplyWindModifier(DeltaTime);

	// 전진/후진
	// 뱃머리 방향 수평화
	FVector ForwardDir = GetActorForwardVector();
	// 뱃머리 방향의 수직 성분을 제거해 수평으로만 추진합니다.
	ForwardDir.Z = 0.f;
	// 수평 추진 방향을 길이 1인 단위 벡터로 만듭니다.
	ForwardDir.Normalize();

	// 현재 수평 속도
	const FVector CurrentVel = ShipMesh->GetPhysicsLinearVelocity();
	// 상하 움직임을 제외한 수평 속도를 계산해 보관합니다.
	const FVector HorizontalVel = FVector(CurrentVel.X, CurrentVel.Y, 0.f);

	// 최대 속도 제한: 아직 최대속도 안 넘었을 때만 힘을 가함
	const float MaxAllowedSpeed = MaxSpeed * CurrentWindMultiplier;
	// 수평 속도가 한계 미만이거나 돛 출력이 0일 때만 추진력 적용 경로로 들어갑니다.
	if (HorizontalVel.Size() < MaxAllowedSpeed || CurrentSailPower == 0.f)
	// 시작 블록: 수평 속도가 한계 미만이거나 돛 출력이 0일 때만 추진력 적용 경로로 들어갑니다.
	{
		// 선체에 적용할 최종 추진력 벡터를 계산해 보관합니다.
		const FVector Force = ForwardDir * CurrentSailPower * MoveForce;
		// 돛 출력과 전후 방향을 반영한 추진력을 물리 선체에 가합니다.
		ShipMesh->AddForce(Force);
	// 종료 블록: 수평 속도가 한계 미만이거나 돛 출력이 0일 때만 추진력 적용 경로로 들어갑니다.
	}

	// 좌우 회전
	FVector AngVel = ShipMesh->GetPhysicsAngularVelocityInDegrees();
	// 조향 입력으로 수직축 회전 속도를 정하고 나머지 각속도는 보존합니다.
	AngVel.Z = CurrentTurnInput * TurnSpeed;
	// 조향을 반영한 각속도를 물리 선체에 적용합니다.
	ShipMesh->SetPhysicsAngularVelocityInDegrees(AngVel);

	// 디버그
	if (GEngine)
	// 시작 블록: 프레임마다 함선 상태를 갱신하는 처리
	{
		// 같은 키의 화면 메시지를 매 프레임 갱신해 바람 배율을 표시합니다.
		GEngine->AddOnScreenDebugMessage(1, 0.f, FColor::Orange,
			// 현재 바람 배율을 소수 둘째 자리까지 디버그 문구로 만듭니다.
			FString::Printf(TEXT("WindMultiplier: %.2f"), CurrentWindMultiplier));
		// 별도의 화면 메시지 키로 현재 속도와 한계를 표시합니다.
		GEngine->AddOnScreenDebugMessage(2, 0.f, FColor::Green,
			// 수평 현재 속도와 바람 반영 최고 속도를 디버그 문구로 만듭니다.
			FString::Printf(TEXT("Speed: %.0f / %.0f"), HorizontalVel.Size(), MaxAllowedSpeed));
	// 종료 블록: 프레임마다 함선 상태를 갱신하는 처리
	}
// 종료 블록: 프레임마다 함선 상태를 갱신하는 처리 함수를 정의합니다.
}

// 함선 조작 입력과 입력 매핑을 연결하는 처리 함수를 정의합니다.
void AShipPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
// 시작 블록: 함선 조작 입력과 입력 매핑을 연결하는 처리 함수를 정의합니다.
{
	// 부모 클래스의 함선 조작 입력과 입력 매핑을 연결하는 처리를 먼저 수행합니다.
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// 별도 함선 폰 입력을 강화 입력 컴포넌트에 연결할 수 있는지 확인합니다.
	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	// 시작 블록: 별도 함선 폰 입력을 강화 입력 컴포넌트에 연결할 수 있는지 확인합니다.
	{
		// 추진 입력 액션이 지정된 경우에만 입력 이벤트를 연결합니다.
		if (ThrottleAction)
		// 시작 블록: 추진 입력 액션이 지정된 경우에만 입력 이벤트를 연결합니다.
		{
			// 별도 함선 폰의 추진 입력 액션의 지속 입력를 OnThrottle 함수에 연결합니다.
			EIC->BindAction(ThrottleAction, ETriggerEvent::Triggered, this, &AShipPawn::OnThrottle);
			// 별도 함선 폰의 추진 입력 액션의 입력 종료를 OnThrottleCompleted 함수에 연결합니다.
			EIC->BindAction(ThrottleAction, ETriggerEvent::Completed, this, &AShipPawn::OnThrottleCompleted);
		// 종료 블록: 추진 입력 액션이 지정된 경우에만 입력 이벤트를 연결합니다.
		}
		// 조향 입력 액션이 지정된 경우에만 입력 이벤트를 연결합니다.
		if (TurnAction)
		// 시작 블록: 조향 입력 액션이 지정된 경우에만 입력 이벤트를 연결합니다.
		{
			// 별도 함선 폰의 조향 입력 액션의 지속 입력를 OnTurn 함수에 연결합니다.
			EIC->BindAction(TurnAction, ETriggerEvent::Triggered, this, &AShipPawn::OnTurn);
			// 별도 함선 폰의 조향 입력 액션의 입력 종료를 OnTurnCompleted 함수에 연결합니다.
			EIC->BindAction(TurnAction, ETriggerEvent::Completed, this, &AShipPawn::OnTurnCompleted);
		// 종료 블록: 조향 입력 액션이 지정된 경우에만 입력 이벤트를 연결합니다.
		}
	// 종료 블록: 별도 함선 폰 입력을 강화 입력 컴포넌트에 연결할 수 있는지 확인합니다.
	}
// 종료 블록: 함선 조작 입력과 입력 매핑을 연결하는 처리 함수를 정의합니다.
}

// 입력 콜백

// 지속 중인 추진 입력을 돛 출력에 전달하는 처리 함수를 정의합니다.
void AShipPawn::OnThrottle(const FInputActionValue& Value)
// 시작 블록: 지속 중인 추진 입력을 돛 출력에 전달하는 처리 함수를 정의합니다.
{
	// 돛 출력 목표를 허용 범위 안으로 지정하는 처리를 호출합니다.
	SetSailPower(Value.Get<float>());
// 종료 블록: 지속 중인 추진 입력을 돛 출력에 전달하는 처리 함수를 정의합니다.
}

// 추진 입력이 끝나면 돛 출력을 지우는 처리 함수를 정의합니다.
void AShipPawn::OnThrottleCompleted(const FInputActionValue& Value)
// 시작 블록: 추진 입력이 끝나면 돛 출력을 지우는 처리 함수를 정의합니다.
{
	// 현재 돛 출력을 0으로 초기화합니다.
	CurrentSailPower = 0.f;
// 종료 블록: 추진 입력이 끝나면 돛 출력을 지우는 처리 함수를 정의합니다.
}

// 지속 중인 조향 입력을 회전에 전달하는 처리 함수를 정의합니다.
void AShipPawn::OnTurn(const FInputActionValue& Value)
// 시작 블록: 지속 중인 조향 입력을 회전에 전달하는 처리 함수를 정의합니다.
{
	// 좌우 조향 입력을 허용 범위 안으로 지정하는 처리를 호출합니다.
	Turn(Value.Get<float>());
// 종료 블록: 지속 중인 조향 입력을 회전에 전달하는 처리 함수를 정의합니다.
}

// 조향 입력이 끝나면 회전 입력을 지우는 처리 함수를 정의합니다.
void AShipPawn::OnTurnCompleted(const FInputActionValue& Value)
// 시작 블록: 조향 입력이 끝나면 회전 입력을 지우는 처리 함수를 정의합니다.
{
	// 입력 종료 후 조향 값이 남지 않도록 0으로 만듭니다.
	CurrentTurnInput = 0.f;
// 종료 블록: 조향 입력이 끝나면 회전 입력을 지우는 처리 함수를 정의합니다.
}

// 돛 출력 목표를 허용 범위 안으로 지정하는 처리 함수를 정의합니다.
void AShipPawn::SetSailPower(float Value)
// 시작 블록: 돛 출력 목표를 허용 범위 안으로 지정하는 처리 함수를 정의합니다.
{
	// 후진 -1에서 전진 1 사이로 돛 출력을 제한합니다.
	CurrentSailPower = FMath::Clamp(Value, -1.f, 1.f);
// 종료 블록: 돛 출력 목표를 허용 범위 안으로 지정하는 처리 함수를 정의합니다.
}

// 좌우 조향 입력을 허용 범위 안으로 지정하는 처리 함수를 정의합니다.
void AShipPawn::Turn(float Value)
// 시작 블록: 좌우 조향 입력을 허용 범위 안으로 지정하는 처리 함수를 정의합니다.
{
	// 좌회전 -1에서 우회전 1 사이로 조향 입력을 제한합니다.
	CurrentTurnInput = FMath::Clamp(Value, -1.f, 1.f);
// 종료 블록: 좌우 조향 입력을 허용 범위 안으로 지정하는 처리 함수를 정의합니다.
}

// 바람과 선체 또는 돛의 방향으로 추진 보정을 구하는 처리 함수를 정의합니다.
void AShipPawn::ApplyWindModifier(float DeltaTime)
// 시작 블록: 바람과 선체 또는 돛의 방향으로 추진 보정을 구하는 처리 함수를 정의합니다.
{
	// 풍향 각도에서 구한 수평 바람 방향을 계산해 보관합니다.
	const FVector WindDir = FRotationMatrix(FRotator(0.f, WindDirectionYaw, 0.f)).GetUnitAxis(EAxis::X);

	// 뱃머리가 향하는 수평 추진 방향을 계산해 보관합니다.
	FVector ForwardDir = GetActorForwardVector();
	// 뱃머리 방향의 수직 성분을 제거해 수평으로만 추진합니다.
	ForwardDir.Z = 0.f;
	// 수평 추진 방향을 길이 1인 단위 벡터로 만듭니다.
	ForwardDir.Normalize();

	// 뱃머리와 풍향의 정렬 정도를 나타내는 내적을 계산해 보관합니다.
	const float Dot = FVector::DotProduct(ForwardDir, WindDir);

	// 풍향에 맞춰 목표로 삼을 속도 배율을 계산해 보관합니다.
	const float TargetMultiplier = FMath::GetMappedRangeValueClamped(
		// 풍향 내적의 입력 범위를 정반대 -1에서 일치 1로 지정합니다.
		FVector2D(-1.f, 1.f),
		// 내적을 역풍 최소 배율에서 순풍 최대 배율로 대응시킵니다.
		FVector2D(MinWindPenalty, MaxWindBonus),
		// 계산한 풍향 내적을 배율 변환의 입력값으로 전달합니다.
		Dot
	// 풍향 정렬도에서 목표 속도 배율을 구하는 호출을 마칩니다.
	);

	// 바람 속도 배율을 목표값으로 서서히 보간해 급격한 속도 변화를 줄입니다.
	CurrentWindMultiplier = FMath::FInterpTo(CurrentWindMultiplier, TargetMultiplier, DeltaTime, 2.f);
// 종료 블록: 바람과 선체 또는 돛의 방향으로 추진 보정을 구하는 처리 함수를 정의합니다.
}