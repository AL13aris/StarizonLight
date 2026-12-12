// 저작권 표기는 프로젝트 설정의 설명 항목에서 작성한다.


// SystemManager/PortArea.h의 타입과 API 선언을 포함한다.
#include "SystemManager/PortArea.h"
// Components/BoxComponent.h의 타입과 API 선언을 포함한다.
#include "Components/BoxComponent.h"
// Components/ArrowComponent.h의 타입과 API 선언을 포함한다.
#include "Components/ArrowComponent.h"
// Components/CapsuleComponent.h의 타입과 API 선언을 포함한다.
#include "Components/CapsuleComponent.h"
// Components/PrimitiveComponent.h의 타입과 API 선언을 포함한다.
#include "Components/PrimitiveComponent.h"
// GameFramework/CharacterMovementComponent.h의 타입과 API 선언을 포함한다.
#include "GameFramework/CharacterMovementComponent.h"
// Player/PlayerCharacter.h의 타입과 API 선언을 포함한다.
#include "Player/PlayerCharacter.h"
// Engine/OverlapResult.h의 타입과 API 선언을 포함한다.
#include "Engine/OverlapResult.h"
// Engine/World.h의 타입과 API 선언을 포함한다.
#include "Engine/World.h"
// Ship/PlayerShipPawn.h의 타입과 API 선언을 포함한다.
#include "Ship/PlayerShipPawn.h"
// SystemManager/StarizonGameInstance.h의 타입과 API 선언을 포함한다.
#include "SystemManager/StarizonGameInstance.h"
// 입출항을 메인 퀘스트 목표에 알리기 위해 메인 퀘스트 관리자를 사용한다.
#include "SystemManager/MainQuestManager.h"
// 전투 중 입항 보류와 전투 종료 재검사를 위해 해상 전투 서브시스템을 포함한다.
#include "Ship/NavalCombatSubsystem.h"
// 입항 보류 안내 메시지를 보낼 플레이어 컨트롤러를 포함한다.
#include "GameFramework/PlayerController.h"
// 항구 환경음 3D 재생 컴포넌트를 사용하기 위해 포함한다.
#include "Components/AudioComponent.h"
// 항구 환경음 사운드 기본 형식을 사용하기 위해 포함한다.
#include "Sound/SoundBase.h"
// 사운드 웨이브의 Looping 설정을 확인하기 위해 포함한다.
#include "Sound/SoundWave.h"
// 배 불러오기에서 월드의 항구·플레이어 배를 순회하기 위해 액터 반복자를 포함한다.
#include "EngineUtils.h"
// 배 불러오기에서 첫 번째 플레이어 컨트롤러를 얻기 위해 포함한다.
#include "Kismet/GameplayStatics.h"
// 블루프린트 호출 문맥에서 월드를 얻기 위해 엔진 전역 객체를 포함한다.
#include "Engine/Engine.h"

// 항구 입출항과 복귀 진단에 사용할 이 파일 전용 로그 범주를 선언한다.
DEFINE_LOG_CATEGORY_STATIC(LogPortArea, Log, All);

// 항구 감지 영역과 복귀 배치 안내 컴포넌트를 구성하는 함수의 구현을 정의한다.
APortArea::APortArea()
// 항구 감지 영역과 복귀 배치 안내 컴포넌트를 구성하는 처리 범위를 시작한다.
{
	// PrimaryActorTick의 프레임 틱 사용 여부를 거짓으로 설정한다.
	PrimaryActorTick.bCanEverTick = false;
	// 항구 입출항 감지 박스 컴포넌트를 생성해 멤버에 보관한다.
	ArrivalArea = CreateDefaultSubobject<UBoxComponent>(TEXT("ArrivalArea"));
	// 항구 감지 박스를 액터 루트로 지정한다.
	SetRootComponent(ArrivalArea);
	// 항구 입출항 감지 박스: 초기 박스의 반쪽 크기를 설정한다.
	ArrivalArea->InitBoxExtent(FVector(10000.f, 10000.f, 5000.f));
	// 항구 입출항 감지 박스: 쿼리·물리 충돌 사용 방식을 지정한다.
	ArrivalArea->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	// 항구 입출항 감지 박스: 겹침 검사에 쓰는 충돌 객체 유형을 지정한다.
	ArrivalArea->SetCollisionObjectType(ECC_WorldDynamic);
	// 항구 입출항 감지 박스: 모든 충돌 채널에 대한 응답 방식을 지정한다.
	ArrivalArea->SetCollisionResponseToAllChannels(ECR_Overlap);
	// 항구 입출항 감지 박스: 겹침 알림 발생 여부를 지정한다.
	ArrivalArea->SetGenerateOverlapEvents(true);
	// 항구 입출항 감지 박스: 내비게이션 경로에 영향을 주는지 지정한다.
	ArrivalArea->SetCanEverAffectNavigation(false);

	// 기존 플레이어 복귀 기준점 컴포넌트를 생성해 멤버에 보관한다.
	PlayerReturnPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("PlayerReturnPoint"));
	// 기존 플레이어 복귀 기준점: 부모 컴포넌트에 부착한다.
	PlayerReturnPoint->SetupAttachment(ArrivalArea);
	// 기존 플레이어 복귀 기준점의 복귀 방향 화살표 색을 FColor::Green으로 설정한다.
	PlayerReturnPoint->ArrowColor = FColor::Green;
	// 기존 플레이어 복귀 기준점: 플레이 중 안내 컴포넌트 표시 여부를 지정한다.
	PlayerReturnPoint->SetHiddenInGame(true);
	// 저장된 기준점은 보존하고 표시용 방향은 박스에 붙인 화살표로 안내한다.
	// 기존 플레이어 복귀 기준점: 컴포넌트의 표시 여부를 지정한다.
	PlayerReturnPoint->SetVisibility(false);

	// 기존 발 위치 기준을 보존하도록 새 박스의 바닥 중심을 이전 화살표 원점에 맞춘다.
	// 플레이어 복귀 공간 안내 박스 컴포넌트를 생성해 멤버에 보관한다.
	PlayerReturnBox = CreateDefaultSubobject<UBoxComponent>(TEXT("PlayerReturnBox"));
	// 플레이어 복귀 공간 안내 박스: 부모 컴포넌트에 부착한다.
	PlayerReturnBox->SetupAttachment(PlayerReturnPoint);
	// 플레이어 복귀 공간 안내 박스: 초기 박스의 반쪽 크기를 설정한다.
	PlayerReturnBox->InitBoxExtent(FVector(50.f, 50.f, 100.f));
	// 플레이어 복귀 공간 안내 박스: 부모 기준 상대 위치를 지정한다.
	PlayerReturnBox->SetRelativeLocation(FVector(0.f, 0.f, 100.f));
	// 플레이어 복귀 공간 안내 박스: 쿼리·물리 충돌 사용 방식을 지정한다.
	PlayerReturnBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// 플레이어 복귀 공간 안내 박스: 모든 충돌 채널에 대한 응답 방식을 지정한다.
	PlayerReturnBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	// 플레이어 복귀 공간 안내 박스: 겹침 알림 발생 여부를 지정한다.
	PlayerReturnBox->SetGenerateOverlapEvents(false);
	// 플레이어 복귀 공간 안내 박스: 내비게이션 경로에 영향을 주는지 지정한다.
	PlayerReturnBox->SetCanEverAffectNavigation(false);
	// 플레이어 복귀 공간 안내 박스의 에디터 배치 시 충돌 검사 사용 여부를 거짓으로 설정한다.
	PlayerReturnBox->bShouldCollideWhenPlacing = false;
	// 플레이어 복귀 공간 안내 박스의 배치 안내 도형 색을 FColor::Green으로 설정한다.
	PlayerReturnBox->ShapeColor = FColor::Green;
	// 플레이어 복귀 공간 안내 박스: 안내 박스 외곽선 두께를 지정한다.
	PlayerReturnBox->SetLineThickness(2.f);
	// 플레이어 복귀 공간 안내 박스의 선택한 경우에만 안내 도형을 표시할지 여부를 거짓으로 설정한다.
	PlayerReturnBox->bDrawOnlyIfSelected = false;
	// 플레이어 복귀 공간 안내 박스: 플레이 중 안내 컴포넌트 표시 여부를 지정한다.
	PlayerReturnBox->SetHiddenInGame(true);

	// 플레이어 복귀 방향 화살표 컴포넌트를 생성해 멤버에 보관한다.
	PlayerReturnDirection = CreateDefaultSubobject<UArrowComponent>(TEXT("PlayerReturnDirection"));
	// 플레이어 복귀 방향 화살표: 부모 컴포넌트에 부착한다.
	PlayerReturnDirection->SetupAttachment(PlayerReturnBox);
	// 플레이어 복귀 방향 화살표의 복귀 방향 화살표 색을 FColor::Green으로 설정한다.
	PlayerReturnDirection->ArrowColor = FColor::Green;
	// 플레이어 복귀 방향 화살표: 복귀 방향 화살표의 표시 배율을 지정한다.
	PlayerReturnDirection->SetArrowSize(1.5f);
	// 플레이어 복귀 방향 화살표: 플레이 중 안내 컴포넌트 표시 여부를 지정한다.
	PlayerReturnDirection->SetHiddenInGame(true);

	// 기존 배 복귀 기준점 컴포넌트를 생성해 멤버에 보관한다.
	ShipReturnPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("ShipReturnPoint"));
	// 기존 배 복귀 기준점: 부모 컴포넌트에 부착한다.
	ShipReturnPoint->SetupAttachment(ArrivalArea);
	// 기존 배 복귀 기준점의 복귀 방향 화살표 색을 FColor::Cyan으로 설정한다.
	ShipReturnPoint->ArrowColor = FColor::Cyan;
	// 기존 배 복귀 기준점: 플레이 중 안내 컴포넌트 표시 여부를 지정한다.
	ShipReturnPoint->SetHiddenInGame(true);
	// 기존 배 복귀 기준점: 컴포넌트의 표시 여부를 지정한다.
	ShipReturnPoint->SetVisibility(false);

	// 배의 기존 루트 위치는 플레이어의 발 위치와 달리 박스 중심에 해당한다.
	// 이 박스는 조절 가능한 시각적 안내이며 실제 배치는 선체 충돌 형상으로 검사한다.
	// 배 복귀 공간 안내 박스 컴포넌트를 생성해 멤버에 보관한다.
	ShipReturnBox = CreateDefaultSubobject<UBoxComponent>(TEXT("ShipReturnBox"));
	// 배 복귀 공간 안내 박스: 부모 컴포넌트에 부착한다.
	ShipReturnBox->SetupAttachment(ShipReturnPoint);
	// 배 복귀 공간 안내 박스: 초기 박스의 반쪽 크기를 설정한다.
	ShipReturnBox->InitBoxExtent(FVector(500.f, 200.f, 200.f));
	// 배 복귀 공간 안내 박스: 쿼리·물리 충돌 사용 방식을 지정한다.
	ShipReturnBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// 배 복귀 공간 안내 박스: 모든 충돌 채널에 대한 응답 방식을 지정한다.
	ShipReturnBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	// 배 복귀 공간 안내 박스: 겹침 알림 발생 여부를 지정한다.
	ShipReturnBox->SetGenerateOverlapEvents(false);
	// 배 복귀 공간 안내 박스: 내비게이션 경로에 영향을 주는지 지정한다.
	ShipReturnBox->SetCanEverAffectNavigation(false);
	// 배 복귀 공간 안내 박스의 에디터 배치 시 충돌 검사 사용 여부를 거짓으로 설정한다.
	ShipReturnBox->bShouldCollideWhenPlacing = false;
	// 배 복귀 공간 안내 박스의 배치 안내 도형 색을 FColor::Cyan으로 설정한다.
	ShipReturnBox->ShapeColor = FColor::Cyan;
	// 배 복귀 공간 안내 박스: 안내 박스 외곽선 두께를 지정한다.
	ShipReturnBox->SetLineThickness(2.f);
	// 배 복귀 공간 안내 박스의 선택한 경우에만 안내 도형을 표시할지 여부를 거짓으로 설정한다.
	ShipReturnBox->bDrawOnlyIfSelected = false;
	// 배 복귀 공간 안내 박스: 플레이 중 안내 컴포넌트 표시 여부를 지정한다.
	ShipReturnBox->SetHiddenInGame(true);

	// 배 복귀 방향 화살표 컴포넌트를 생성해 멤버에 보관한다.
	ShipReturnDirection = CreateDefaultSubobject<UArrowComponent>(TEXT("ShipReturnDirection"));
	// 배 복귀 방향 화살표: 부모 컴포넌트에 부착한다.
	ShipReturnDirection->SetupAttachment(ShipReturnBox);
	// 배 복귀 방향 화살표의 복귀 방향 화살표 색을 FColor::Cyan으로 설정한다.
	ShipReturnDirection->ArrowColor = FColor::Cyan;
	// 배 복귀 방향 화살표: 복귀 방향 화살표의 표시 배율을 지정한다.
	ShipReturnDirection->SetArrowSize(3.f);
	// 배 복귀 방향 화살표: 복귀 방향 화살표의 길이를 지정한다.
	ShipReturnDirection->SetArrowLength(120.f);
	// 배 복귀 방향 화살표: 플레이 중 안내 컴포넌트 표시 여부를 지정한다.
	ShipReturnDirection->SetHiddenInGame(true);
	// 항구 환경음 3D 재생 컴포넌트를 생성해 멤버에 보관한다.
	HarborAmbientAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("HarborAmbientAudio"));
	// 항구 환경음 컴포넌트를 항구 감지 박스 중심에 부착한다.
	HarborAmbientAudio->SetupAttachment(ArrivalArea);
	// 감쇠 설정과 사운드 확인을 마친 BeginPlay에서 재생하도록 자동 재생을 끈다.
	HarborAmbientAudio->bAutoActivate = false;
	// 기본 사운드는 생성자에서 불러오지 않는다. 시작 시점 로드 실패로 null이 굳지 않도록 StartHarborAmbientAudio에서 대체 로드한다.
// 항구 감지 영역과 복귀 배치 안내 컴포넌트를 구성하는 처리 범위를 마친다.
}

// 항구 식별자 확인 후 겹침 알림과 초기 감지를 연결하는 함수의 구현을 정의한다.
void APortArea::BeginPlay()
// 항구 식별자 확인 후 겹침 알림과 초기 감지를 연결하는 처리 범위를 시작한다.
{
	// 부모 클래스의 BeginPlay 수명 주기 처리를 수행한다.
	Super::BeginPlay();
	// 항구 식별자 설정과 관계없이 항구 환경음을 먼저 시작한다.
	StartHarborAmbientAudio();
	// 항구 식별자가 지정되지 않았으면 입출항 감지를 시작하지 않는다.
	if (PortID.IsNone())
	// 항구 식별자 확인 후 겹침 알림과 초기 감지를 연결하는 처리 범위를 시작한다.
	{
		// 항구 식별자 확인 후 겹침 알림과 초기 감지를 연결하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
		UE_LOG(LogPortArea, Warning, TEXT("[Port] %s: PortID is None; arrival detection disabled."), *GetName());
		// 항구 식별자 확인 후 겹침 알림과 초기 감지를 연결하는 작업을 이 지점에서 종료한다.
		return;
	// 항구 식별자 확인 후 겹침 알림과 초기 감지를 연결하는 처리 범위를 마친다.
	}
	// 프로젝트 게임 인스턴스를 사용할 수 없으면 항구 저장 연동을 시작하지 않는다.
	if (!Cast<UStarizonGameInstance>(GetGameInstance()))
	// 항구 식별자 확인 후 겹침 알림과 초기 감지를 연결하는 처리 범위를 시작한다.
	{
		// 항구 식별자 확인 후 겹침 알림과 초기 감지를 연결하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
		UE_LOG(LogPortArea, Error, TEXT("[Port] %s: StarizonGameInstance is required; arrival detection disabled."), *GetName());
		// 항구 식별자 확인 후 겹침 알림과 초기 감지를 연결하는 작업을 이 지점에서 종료한다.
		return;
	// 항구 식별자 확인 후 겹침 알림과 초기 감지를 연결하는 처리 범위를 마친다.
	}
	// 항구 입출항 감지 박스: 이벤트 발생 시 호출할 함수를 연결한다.
	ArrivalArea->OnComponentBeginOverlap.AddDynamic(this, &APortArea::HandleBeginOverlap);
	// 항구 입출항 감지 박스: 이벤트 발생 시 호출할 함수를 연결한다.
	ArrivalArea->OnComponentEndOverlap.AddDynamic(this, &APortArea::HandleEndOverlap);
	// 해상 전투 서브시스템이 있으면 전투 종료 시 미뤄 둔 입항을 처리하도록 구독한다.
	if (UNavalCombatSubsystem* NavalCombat = GetWorld() ? GetWorld()->GetSubsystem<UNavalCombatSubsystem>() : nullptr)
	// 전투 상태 구독을 시작한다.
	{
		// 전투 시작·종료 이벤트에 처리 함수를 연결한다.
		NavalCombat->OnCombatStateChanged.AddUniqueDynamic(this, &APortArea::HandleCombatStateChanged);
	// 전투 상태 구독을 마친다.
	}
	// 레벨 시작 시 이미 항구 영역 안에 있는 배도 감지한다.
	// 중복 예약 없이 다음 틱에 항구 겹침을 대조하는 처리를 호출한다.
	QueueOverlapRefresh();
// 항구 식별자 확인 후 겹침 알림과 초기 감지를 연결하는 처리 범위를 마친다.
}

// 감쇠 반경을 적용하고 항구 환경음 3D 루프를 시작하는 함수의 구현을 정의한다.
void APortArea::StartHarborAmbientAudio()
// 항구 환경음 시작 처리 범위를 시작한다.
{
	// 컴포넌트가 없으면 처리하지 않는다.
	if (!HarborAmbientAudio)
	// 컴포넌트 누락 처리 범위를 시작한다.
	{
		// 시작을 중단한다.
		return;
	// 컴포넌트 누락 처리 범위를 마친다.
	}
	// 레벨·BP에서 지정하지 않았으면 기본 경로의 모노 항구 루프를 한 번 불러온다.
	if (!HarborAmbientSound)
	// 대체 로드 범위를 시작한다.
	{
		// 같은 이름으로 임포트한 항구 루프를 찾고, 없으면 로그 없이 nullptr가 된다.
		HarborAmbientSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/_Main/10_SFX/Ambient/Amb_Harbor_Loop_Mono.Amb_Harbor_Loop_Mono"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	// 대체 로드 범위를 마친다.
	}
	// 사운드가 없으면 경고만 남기고 재생하지 않는다.
	if (!HarborAmbientSound)
	// 사운드 누락 처리 범위를 시작한다.
	{
		// 임포트 경로 안내를 경고로 기록한다.
		UE_LOG(LogPortArea, Warning, TEXT("[Port] %s: Harbor ambient sound not found. Import Amb_Harbor_Loop_Mono into /Game/_Main/10_SFX/Ambient/ or assign HarborAmbientSound."), *GetName());
		// 시작을 중단한다.
		return;
	// 사운드 누락 처리 범위를 마친다.
	}
	// 루프가 꺼진 사운드 웨이브면 한 번만 재생되고 끝나므로 경고한다.
	if (const USoundWave* Wave = Cast<USoundWave>(HarborAmbientSound))
	// 루프 확인 범위를 시작한다.
	{
		// Looping이 꺼진 경우만 경고한다.
		if (!Wave->bLooping)
		// 루프 꺼짐 경고 범위를 시작한다.
		{
			// 에셋 이름과 함께 Looping 체크 안내를 기록한다.
			UE_LOG(LogPortArea, Warning, TEXT("[Port] %s: Harbor sound %s is not set to Looping."), *GetName(), *Wave->GetName());
		// 루프 꺼짐 경고 범위를 마친다.
		}
	// 루프 확인 범위를 마친다.
	}
	// 사운드 에셋의 감쇠 설정 대신 이 항구에서 지정한 반경을 사용한다.
	HarborAmbientAudio->bOverrideAttenuation = true;
	// 거리 감쇠를 켠다.
	HarborAmbientAudio->AttenuationOverrides.bAttenuate = true;
	// 방향감을 위해 3D 공간화를 켠다.
	HarborAmbientAudio->AttenuationOverrides.bSpatialize = true;
	// 구 형태 감쇠를 사용한다.
	HarborAmbientAudio->AttenuationOverrides.AttenuationShape = EAttenuationShape::Sphere;
	// 최대 볼륨 반경을 적용한다.
	HarborAmbientAudio->AttenuationOverrides.AttenuationShapeExtents = FVector(HarborAudioInnerRadius, 0.f, 0.f);
	// 반경 바깥 감쇠 거리를 적용한다.
	HarborAmbientAudio->AttenuationOverrides.FalloffDistance = HarborAudioFalloffDistance;
	// 볼륨 배율을 적용한다.
	HarborAmbientAudio->SetVolumeMultiplier(HarborAmbientVolume);
	// 재생할 사운드를 지정한다.
	HarborAmbientAudio->SetSound(HarborAmbientSound);
	// 레벨 시작 직후 튀지 않도록 짧게 페이드 인한다.
	HarborAmbientAudio->FadeIn(2.f, 1.f);
// 항구 환경음 시작 처리 범위를 마친다.
}

// 항구 타이머·겹침 알림·방문 캐시를 정리하는 함수의 구현을 정의한다.
void APortArea::EndPlay(const EEndPlayReason::Type EndPlayReason)
// 항구 타이머·겹침 알림·방문 캐시를 정리하는 처리 범위를 시작한다.
{
	// GetWorldTimerManager(): 예약된 타이머를 취소한다.
	GetWorldTimerManager().ClearTimer(OverlapRefreshTimer);
	// 항구 입출항 감지 박스: 이벤트와 함수의 연결을 해제한다.
	ArrivalArea->OnComponentBeginOverlap.RemoveDynamic(this, &APortArea::HandleBeginOverlap);
	// 항구 입출항 감지 박스: 이벤트와 함수의 연결을 해제한다.
	ArrivalArea->OnComponentEndOverlap.RemoveDynamic(this, &APortArea::HandleEndOverlap);
	// 해상 전투 서브시스템이 남아 있으면 전투 상태 구독을 해제한다.
	if (UNavalCombatSubsystem* NavalCombat = GetWorld() ? GetWorld()->GetSubsystem<UNavalCombatSubsystem>() : nullptr)
	// 구독 해제를 시작한다.
	{
		// 전투 상태 이벤트와의 연결을 끊는다.
		NavalCombat->OnCombatStateChanged.RemoveDynamic(this, &APortArea::HandleCombatStateChanged);
	// 구독 해제를 마친다.
	}
	// 현재 방문 배의 약한 참조 집합: 기존 문자열 또는 목록 내용을 비운다.
	VisitingShips.Empty();
	// 항구 겹침 갱신 예약 여부를 거짓으로 설정한다.
	bRefreshQueued = false;
	// 부모 클래스의 EndPlay 수명 주기 처리를 수행한다.
	Super::EndPlay(EndPlayReason);
// 항구 타이머·겹침 알림·방문 캐시를 정리하는 처리 범위를 마친다.
}

// 전투 상태 변경 시 항구 겹침 재검사를 예약하는 함수의 구현을 정의한다.
void APortArea::HandleCombatStateChanged(bool bInCombat)
// 전투 종료 시 미뤄 둔 입항을 처리하는 범위를 시작한다.
{
	// 전투가 끝났을 때만 항구 영역 안의 배를 다시 확인한다.
	if (!bInCombat)
	// 재검사 예약을 시작한다.
	{
		// 다음 틱에 겹침을 대조해 영역 안의 배를 입항 처리한다.
		QueueOverlapRefresh();
	// 재검사 예약을 마친다.
	}
// 전투 종료 처리를 마친다.
}

// 복원된 배의 항구 겹침 확인을 예약하는 함수의 구현을 정의한다.
void APortArea::RefreshAfterPortRestore()
// 복원된 배의 항구 겹침 확인을 예약하는 처리 범위를 시작한다.
{
	// 중복 예약 없이 다음 틱에 항구 겹침을 대조하는 처리를 호출한다.
	QueueOverlapRefresh();
// 복원된 배의 항구 겹침 확인을 예약하는 처리 범위를 마친다.
}

// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 함수의 구현을 정의한다.
bool APortArea::TryRestoreActors(APlayerCharacter* Player, APlayerShipPawn* Ship, FString& FailReason)
// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 시작한다.
{
	// 실패 사유 출력 문자열: 기존 문자열 또는 목록 내용을 비운다.
	FailReason.Empty();
	// 복귀 위치 배치 완료 표시가 없거나 플레이어 복귀 컴포넌트가 빠졌는지 검사한다.
	if (!bReturnPointsConfigured || !PlayerReturnPoint || !PlayerReturnBox || !PlayerReturnDirection ||
		// 배 복귀 기준점·박스·방향·항구 감지 영역의 누락도 함께 검사한다.
		!ShipReturnPoint || !ShipReturnBox || !ShipReturnDirection || !ArrivalArea)
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 시작한다.
	{
		// 실패 사유 출력 문자열에 형식 문자열과 인자로 만든 내용을 설정한다.
		FailReason = FString::Printf(TEXT("%s 항구의 복귀 지점 설정이 필요합니다. Return Points Configured를 확인하세요."), *PortID.ToString());
		// 거짓을 호출자에게 반환한다.
		return false;
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 마친다.
	}
	// 플레이어·배·월드 중 하나라도 유효하지 않으면 복귀 배치를 거부한다.
	if (!IsValid(Player) || !IsValid(Ship) || !GetWorld())
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 시작한다.
	{
		// 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
		FailReason = TEXT("복귀할 캐릭터 또는 배를 찾을 수 없습니다.");
		// 거짓을 호출자에게 반환한다.
		return false;
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 마친다.
	}

	// 플레이어 충돌 캡슐을 GetCapsuleComponent 호출한 결과로 설정한다.
	UCapsuleComponent* Capsule = Player->GetCapsuleComponent();
	// 플레이어 이동 컴포넌트를 GetCharacterMovement 호출한 결과로 설정한다.
	UCharacterMovementComponent* Movement = Player->GetCharacterMovement();
	// 실제 배 선체 충돌 컴포넌트에 필요한 객체나 조회 결과를 확보한다.
	UPrimitiveComponent* Hull = Cast<UPrimitiveComponent>(Ship->GetRootComponent());
	// 플레이어 캡슐·이동 컴포넌트·선체 중 하나라도 없으면 충돌 검사를 수행하지 않는다.
	if (!Capsule || !Movement || !Hull)
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 시작한다.
	{
		// 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
		FailReason = TEXT("캐릭터 또는 배의 충돌 구성 요소를 확인하세요.");
		// 거짓을 호출자에게 반환한다.
		return false;
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 마친다.
	}

	// 배 복귀 위치 검사(설정·항구 범위·선체 겹침·이 항구 겹침)는 배 불러오기와 같은 공통 함수로 수행한다.
	// 검증한 배 복귀 위치를 받을 변수를 선언한다.
	FVector ShipLocation = FVector::ZeroVector;
	// 검증한 배 복귀 수평 회전을 받을 변수를 선언한다.
	FRotator ShipRotation = FRotator::ZeroRotator;
	// 플레이어도 함께 옮기므로 선체 겹침 검사에서 플레이어를 제외하고, 실패하면 그 사유를 그대로 반환한다.
	if (!CheckShipReturnPlacement(Ship, Player, ShipLocation, ShipRotation, FailReason))
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 시작한다.
	{
		// 거짓을 호출자에게 반환한다.
		return false;
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 마친다.
	}

	// 박스는 에디터 배치 안내이며 바닥 중심을 플레이어의 발 위치 기준으로 사용한다.
	// 부모와 박스의 크기 배율이 반영되도록 전체 변환으로 발 위치를 계산한다.
	// 플레이어 캡슐 반지름을 GetScaledCapsuleRadius 호출한 결과로 설정한다.
	const float Radius = Capsule->GetScaledCapsuleRadius();
	// 플레이어 캡슐 반높이를 GetScaledCapsuleHalfHeight 호출한 결과로 설정한다.
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	// 배치 박스의 월드 반쪽 크기를 GetScaledBoxExtent 호출한 결과로 설정한다.
	const FVector BoxExtent = PlayerReturnBox->GetScaledBoxExtent();
	// 플레이어 배치 박스가 월드의 위 방향에 수직으로 서 있지 않은지 검사한다.
	if (PlayerReturnBox->GetUpVector().Z < 0.999f ||
		// 배치 박스의 어느 축에도 0 이하의 크기 배율이 없는지 확인한다.
		PlayerReturnBox->GetComponentScale().GetMin() <= 0.f)
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 시작한다.
	{
		// 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
		FailReason = TEXT("Player Return Box를 수직으로 세우세요. Pitch/Roll은 0, Scale은 양수로 두고 Yaw로 방향을 정하세요.");
		// 거짓을 호출자에게 반환한다.
		return false;
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 마친다.
	}
	// 배치 박스가 플레이어 캡슐의 너비나 높이를 수용하지 못하면 복귀를 거부한다.
	if (BoxExtent.X < Radius || BoxExtent.Y < Radius || BoxExtent.Z < HalfHeight)
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 시작한다.
	{
		// 실패 사유 출력 문자열에 형식 문자열과 인자로 만든 내용을 설정한다.
		FailReason = FString::Printf(TEXT("Player Return Box가 캐릭터보다 작습니다. 실제 크기를 너비/깊이 %.0fcm, 높이 %.0fcm 이상으로 조정하세요."),
			// 필요한 플레이어 캡슐 지름과 전체 높이를 배치 오류 안내에 넣는다.
			Radius * 2.f, HalfHeight * 2.f);
		// 거짓을 호출자에게 반환한다.
		return false;
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 마친다.
	}
	// 복귀시킬 플레이어 발 위치를 PlayerReturnBox->GetComponentTransform().TransformPosition(으로 설정한다.
	const FVector FeetLocation = PlayerReturnBox->GetComponentTransform().TransformPosition(
		// 배치 박스의 로컬 바닥 중심 좌표를 전체 변환에 전달한다.
		FVector(0.f, 0.f, -PlayerReturnBox->GetUnscaledBoxExtent().Z));
	// 발 위치를 기준으로 올린 캡슐 중심을 FeetLocation + FVector::UpVector * HalfHeight으로 설정한다.
	const FVector CapsuleCenter = FeetLocation + FVector::UpVector * HalfHeight;
	// 플레이어 캡슐 검사 형상을 FCollisionShape::MakeCapsule(Radius, HalfHeight)으로 설정한다.
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(Radius, HalfHeight);
	// 복귀 바닥 쿼리의 제외 조건을 생성자 인자로 초기화한다.
	FCollisionQueryParams PlayerQuery(SCENE_QUERY_STAT(PortReturnPlayer), false, Player);
	// 복귀 바닥 쿼리의 제외 조건: 충돌 검사에서 기존 액터를 제외한다.
	PlayerQuery.AddIgnoredActor(Ship);
	// 복귀 바닥 쿼리의 제외 조건: 충돌 검사에서 기존 액터를 제외한다.
	PlayerQuery.AddIgnoredActor(this);
	// 플레이어의 채널별 충돌 응답을 생성자 인자로 초기화한다.
	const FCollisionResponseParams Responses(Capsule->GetCollisionResponseToChannels());
	// 플레이어 복귀 바닥 검사 결과를 보관할 변수를 선언한다.
	FHitResult FloorHit;
	// 복귀 가능한 바닥 검출 여부에 필요한 객체나 조회 결과를 확보한다.
	const bool bFoundFloor = GetWorld()->SweepSingleByChannel(FloorHit,
		// 캡슐 중심 위 50cm부터 아래 100cm까지 바닥을 찾는 스윕 구간을 지정한다.
		CapsuleCenter + FVector::UpVector * 50.f, CapsuleCenter - FVector::UpVector * 100.f,
		// 회전 없는 캡슐과 플레이어의 충돌 채널·응답·제외 조건으로 바닥 검사를 수행한다.
		FQuat::Identity, Capsule->GetCollisionObjectType(), Shape, PlayerQuery, Responses);
	// 복귀 위치 주변에서 바닥을 찾지 못하면 검사 위치를 안내하고 실패를 반환한다.
	if (!bFoundFloor)
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 시작한다.
	{
		// 실패 사유 출력 문자열에 형식 문자열과 인자로 만든 내용을 설정한다.
		FailReason = FString::Printf(TEXT("복귀 바닥 미검출: Box 아래면 중앙=(%s), 위 50cm~아래 100cm 검사. 박스 아래면을 부두 바닥에 맞추고 바닥의 캐릭터 충돌을 확인하세요."),
			// 검사한 발 위치 좌표를 바닥 미검출 오류에 포함한다.
			*FeetLocation.ToCompactString());
		// 거짓을 호출자에게 반환한다.
		return false;
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 마친다.
	}
	// 바닥 검사 시작부터 캡슐이 장애물 안에 겹쳐 있으면 복귀를 거부한다.
	if (FloorHit.bStartPenetrating)
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 시작한다.
	{
		// 실패 사유 출력 문자열에 형식 문자열과 인자로 만든 내용을 설정한다.
		FailReason = FString::Printf(TEXT("복귀 검사 시작부터 장애물과 겹칩니다: Actor=%s Component=%s. Player Return Box를 바닥 위로 올리거나 장애물에서 떨어뜨리세요."),
			// 복귀를 막는 액터와 컴포넌트 이름을 오류에 포함한다.
			*GetNameSafe(FloorHit.GetActor()), *GetNameSafe(FloorHit.GetComponent()));
		// 거짓을 호출자에게 반환한다.
		return false;
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 마친다.
	}
	// 검출된 면이 캐릭터가 걸을 수 있는 바닥이 아니면 복귀를 거부한다.
	if (!Movement->IsWalkable(FloorHit))
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 시작한다.
	{
		// 실패 사유 출력 문자열에 형식 문자열과 인자로 만든 내용을 설정한다.
		FailReason = FString::Printf(TEXT("복귀 검사에서 보행 불가 면에 닿았습니다: Actor=%s Component=%s NormalZ=%.3f. Player Return Box를 평평한 부두 가운데로 옮기세요."),
			// 보행 불가 면의 액터·컴포넌트·법선 높이 성분을 오류에 포함한다.
			*GetNameSafe(FloorHit.GetActor()), *GetNameSafe(FloorHit.GetComponent()), FloorHit.ImpactNormal.Z);
		// 거짓을 호출자에게 반환한다.
		return false;
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 마친다.
	}
	// 플레이어 복귀 위치를 FloorHit.Location + FVector::UpVector * 2.5f으로 설정한다.
	const FVector PlayerLocation = FloorHit.Location + FVector::UpVector * 2.5f;
	// 플레이어 복귀 수평 회전을 생성자 인자로 초기화한다.
	const FRotator PlayerRotation(0.f, PlayerReturnDirection->GetComponentRotation().Yaw, 0.f);
	// 복귀 실패 시 되돌릴 배의 이전 변환을 GetActorTransform 호출한 결과로 설정한다.
	const FTransform OldShipTransform = Ship->GetActorTransform();
	// 검증한 정박 위치와 방향으로 배를 이동하지 못하면 복귀 실패를 반환한다.
	if (!Ship->SetActorLocationAndRotation(ShipLocation, ShipRotation, false, nullptr, ETeleportType::TeleportPhysics))
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 시작한다.
	{
		// 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
		FailReason = TEXT("배를 정박 위치로 이동하지 못했습니다.");
		// 거짓을 호출자에게 반환한다.
		return false;
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 마친다.
	}

	// 배를 이동한 뒤 플레이어 캡슐이 이동된 선체와 겹치지 않는지도 확인한다.
	// 이동된 배를 포함하는 최종 캡슐 검사 조건을 생성자 인자로 초기화한다.
	FCollisionQueryParams FinalPlayerQuery(SCENE_QUERY_STAT(PortReturnPlayerFinal), false, Player);
	// 이동된 배를 포함하는 최종 캡슐 검사 조건: 충돌 검사에서 기존 액터를 제외한다.
	FinalPlayerQuery.AddIgnoredActor(this);
	// 배 이동 후 플레이어 최종 위치가 장애물에 막히는지 다시 검사한다.
	if (GetWorld()->OverlapBlockingTestByChannel(PlayerLocation, FQuat::Identity,
		// 플레이어 충돌 조건으로 최종 캡슐 위치가 막혀 있는지 검사한다.
		Capsule->GetCollisionObjectType(), Shape, FinalPlayerQuery, Responses) ||
		// 최종 위치가 비어 있으면 플레이어를 물리 순간 이동시키고 실패 여부를 확인한다.
		!Player->SetActorLocationAndRotation(PlayerLocation, PlayerRotation, false, nullptr, ETeleportType::TeleportPhysics))
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 시작한다.
	{
		// 플레이어 배: 실패 전 원래 배 변환으로 되돌린다.
		Ship->SetActorTransform(OldShipTransform, false, nullptr, ETeleportType::TeleportPhysics);
		// 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
		FailReason = TEXT("캐릭터 복귀 위치가 막혀 있습니다. 배와 캐릭터의 복귀 지점을 떨어뜨려 배치하세요.");
		// 거짓을 호출자에게 반환한다.
		return false;
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 마친다.
	}

	// 플레이어 이동 컴포넌트: 플레이어의 남은 이동 속도를 즉시 지운다.
	Movement->StopMovementImmediately();
	// 플레이어 이동 컴포넌트: 플레이어 이동 모드를 지정한다.
	Movement->SetMovementMode(MOVE_Walking);
	// 플레이어 이동 컴포넌트의 플레이어 순간 이동 직후 상태를 참으로 설정한다.
	Movement->bJustTeleported = true;
	// 플레이어 캐릭터: 플레이어가 서 있는 바닥 컴포넌트를 지정한다.
	Player->SetBase(FloorHit.GetComponent(), FloorHit.BoneName);
	// 플레이어 배: 복귀 후 배의 돛 추진 입력을 지정한다.
	Ship->SetSailPower(0.f);
	// 플레이어 배: 복귀 후 배의 조타 입력을 지정한다.
	Ship->Turn(0.f);
	// 선체가 물리 시뮬레이션 중이면 복귀 전의 이동·회전 속도를 지운다.
	if (Hull->IsSimulatingPhysics())
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 시작한다.
	{
		// 실제 배 선체 충돌 컴포넌트: 물리 선체의 직선 속도를 지정한다.
		Hull->SetPhysicsLinearVelocity(FVector::ZeroVector);
		// 실제 배 선체 충돌 컴포넌트: 물리 선체의 회전 속도를 도 단위로 지정한다.
		Hull->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
	// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 마친다.
	}
	// 참을 호출자에게 반환한다.
	return true;
// 실제 선체·플레이어 캡슐로 복귀 위치를 검사한 뒤 두 액터를 이동하는 처리 범위를 마친다.
}

// 이어하기 복귀와 배 불러오기가 함께 쓰는 배 복귀 위치 검사 함수의 구현을 정의한다.
bool APortArea::CheckShipReturnPlacement(const APlayerShipPawn* Ship, AActor* IgnoredActor, FVector& OutLocation, FRotator& OutRotation, FString& FailReason) const
// 배 복귀 위치 검사 처리 범위를 시작한다.
{
	// 배 복귀 배치 완료 표시나 배 복귀 컴포넌트·항구 감지 영역이 빠졌는지 검사한다.
	if (!bReturnPointsConfigured || !ShipReturnPoint || !ShipReturnBox || !ShipReturnDirection || !ArrivalArea)
	// 설정 누락 처리 범위를 시작한다.
	{
		// 이어하기와 같은 설정 안내 문구를 실패 사유로 설정한다.
		FailReason = FString::Printf(TEXT("%s 항구의 복귀 지점 설정이 필요합니다. Return Points Configured를 확인하세요."), *PortID.ToString());
		// 거짓을 호출자에게 반환한다.
		return false;
	// 설정 누락 처리 범위를 마친다.
	}
	// 실제 배 선체 충돌 컴포넌트에 필요한 객체나 조회 결과를 확보한다.
	const UPrimitiveComponent* Hull = IsValid(Ship) ? Cast<UPrimitiveComponent>(Ship->GetRootComponent()) : nullptr;
	// 배 또는 선체나 월드가 없으면 충돌 검사를 수행하지 않는다.
	if (!Hull || !GetWorld())
	// 선체 누락 처리 범위를 시작한다.
	{
		// 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
		FailReason = TEXT("캐릭터 또는 배의 충돌 구성 요소를 확인하세요.");
		// 거짓을 호출자에게 반환한다.
		return false;
	// 선체 누락 처리 범위를 마친다.
	}

	// 항구 영역에서 쿼리 충돌이나 겹침 알림이 꺼져 있으면 복귀 조건에 맞지 않는지 검사한다.
	if (!ArrivalArea->IsQueryCollisionEnabled() || !ArrivalArea->GetGenerateOverlapEvents() ||
		// 실제 선체도 쿼리 충돌과 겹침 알림이 켜져 있는지 확인한다.
		!Hull->IsQueryCollisionEnabled() || !Hull->GetGenerateOverlapEvents())
	// 충돌 설정 확인 처리 범위를 시작한다.
	{
		// 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
		FailReason = TEXT("Arrival Area와 배 Hull의 Query Collision 및 Generate Overlap Events를 확인하세요.");
		// 거짓을 호출자에게 반환한다.
		return false;
	// 충돌 설정 확인 처리 범위를 마친다.
	}

	// 배 복귀 위치를 GetComponentLocation 호출한 결과로 설정한다.
	const FVector ShipLocation = ShipReturnBox->GetComponentLocation();
	// 배 복귀 수평 회전을 생성자 인자로 초기화한다.
	const FRotator ShipRotation(0.f, ShipReturnDirection->GetComponentRotation().Yaw, 0.f);
	// 항구 로컬 좌표의 배 복귀 위치를 ArrivalArea->GetComponentTransform().InverseTransformPosition(ShipLocation)으로 설정한다.
	const FVector LocalShipLocation = ArrivalArea->GetComponentTransform().InverseTransformPosition(ShipLocation);
	// 항구 감지 박스 반쪽 크기를 GetUnscaledBoxExtent 호출한 결과로 설정한다.
	const FVector PortExtent = ArrivalArea->GetUnscaledBoxExtent();
	// 배 복귀 위치가 항구 감지 영역의 X축 경계를 벗어나는지 검사한다.
	if (FMath::Abs(LocalShipLocation.X) > PortExtent.X ||
		// 배 복귀 위치의 Y·Z 축도 항구 감지 박스 범위를 벗어나는지 검사한다.
		FMath::Abs(LocalShipLocation.Y) > PortExtent.Y || FMath::Abs(LocalShipLocation.Z) > PortExtent.Z)
	// 항구 범위 확인 처리 범위를 시작한다.
	{
		// 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
		FailReason = TEXT("Ship Return Box의 중심을 해당 항구의 Arrival Area 안에 배치하세요.");
		// 거짓을 호출자에게 반환한다.
		return false;
	// 항구 범위 확인 처리 범위를 마친다.
	}

	// 기존 배(와 호출자가 지정한 액터)를 제외하고 복귀 후보 위치에서 실제 선체 형상의 겹침을 검사한다.
	// 선체 겹침 검사에서 추가로 제외할 액터 목록을 준비한다.
	TArray<AActor*> ExtraIgnored;
	// 지정된 제외 액터가 있으면 목록에 넣는다.
	if (IgnoredActor) ExtraIgnored.Add(IgnoredActor);
	// 복귀 선체 형상의 겹침 검사 결과를 보관할 변수를 선언한다.
	TArray<FOverlapResult> HullOverlaps;
	// 공용 선체 겹침 검사의 막힘 여부를 받을 변수를 선언한다(아래 반복문에서 같은 판정을 다시 한다).
	bool bBlocked = false;
	// 공용 선체 겹침 검사의 막은 액터 이름을 받을 변수를 선언한다.
	FString BlockerName;
	// 배의 공용 선체 겹침 조회를 실행하지 못하면 충돌 구성 요소 확인을 안내한다.
	if (!Ship->QueryHullPlacement(ShipLocation, ShipRotation, ExtraIgnored, HullOverlaps, bBlocked, BlockerName))
	// 조회 실패 처리 범위를 시작한다.
	{
		// 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
		FailReason = TEXT("캐릭터 또는 배의 충돌 구성 요소를 확인하세요.");
		// 거짓을 호출자에게 반환한다.
		return false;
	// 조회 실패 처리 범위를 마친다.
	}
	// 실제 선체와 현재 항구 영역의 겹침 여부를 거짓으로 설정한다.
	bool bOverlapsThisPort = false;
	// 복귀 선체 형상의 겹침 검사 결과의 각 항목을 차례로 처리한다.
	for (const FOverlapResult& Overlap : HullOverlaps)
	// 겹침 항목 확인 처리 범위를 시작한다.
	{
		// 복귀 선체가 막는 장애물과 겹치면 배치 실패를 반환한다.
		if (Overlap.bBlockingHit)
		// 장애물 처리 범위를 시작한다.
		{
			// 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
			FailReason = TEXT("배 복귀 위치에 장애물이 있습니다. Ship Return Box의 위치와 높이를 조정하세요.");
			// 거짓을 호출자에게 반환한다.
			return false;
		// 장애물 처리 범위를 마친다.
		}
		// 선체와 겹친 액터가 항구 영역이면 복귀 대상 항구와 같은지 확인한다.
		if (const APortArea* OtherPort = Cast<APortArea>(Overlap.GetActor()))
		// 항구 영역 겹침 처리 범위를 시작한다.
		{
			// 선체가 다른 항구 영역에도 걸치면 모호한 입항 판정을 막기 위해 복귀를 거부한다.
			if (OtherPort != this)
			// 다른 항구 겹침 처리 범위를 시작한다.
			{
				// 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
				FailReason = TEXT("배 복귀 위치가 다른 항구 영역과 겹칩니다.");
				// 거짓을 호출자에게 반환한다.
				return false;
			// 다른 항구 겹침 처리 범위를 마친다.
			}
			// 실제 선체와 현재 항구 영역의 겹침 여부를 참으로 설정한다.
			bOverlapsThisPort = true;
		// 항구 영역 겹침 처리 범위를 마친다.
		}
	// 겹침 항목 확인 처리 범위를 마친다.
	}
	// 실제 선체가 이 항구 영역과 겹치지 않으면 복귀 위치로 허용하지 않는다.
	if (!bOverlapsThisPort)
	// 이 항구 미겹침 처리 범위를 시작한다.
	{
		// 실패 사유 출력 문자열을 코드에 지정된 문자열로 설정한다.
		FailReason = TEXT("복귀할 배의 선체가 항구 영역에 겹치지 않습니다. 위치와 Hull의 충돌 설정을 확인하세요.");
		// 거짓을 호출자에게 반환한다.
		return false;
	// 이 항구 미겹침 처리 범위를 마친다.
	}
	// 검증한 배 복귀 위치를 출력한다.
	OutLocation = ShipLocation;
	// 검증한 배 복귀 회전을 출력한다.
	OutRotation = ShipRotation;
	// 참을 호출자에게 반환한다.
	return true;
// 배 복귀 위치 검사 처리 범위를 마친다.
}

// 항구 식별자로 PortArea를 찾아 플레이어 배 불러오기를 요청하는 정적 함수의 구현을 정의한다.
bool APortArea::RecallPlayerShipToPort(const UObject* WorldContextObject, FName TargetPortID, FString& FailReason)
// 배 불러오기 요청 처리 범위를 시작한다.
{
	// 실패 사유 출력 문자열을 비운다.
	FailReason.Empty();
	// 호출 문맥에서 월드를 얻는다.
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	// 월드가 없으면 불러올 수 없다.
	if (!World)
	// 월드 누락 처리 범위를 시작한다.
	{
		// 실패 사유를 설정한다.
		FailReason = TEXT("월드를 찾지 못해 배를 불러올 수 없습니다.");
		// 거짓을 반환한다.
		return false;
	// 월드 누락 처리 범위를 마친다.
	}
	// 항구 식별자가 비어 있으면 대상 항구를 정할 수 없다.
	if (TargetPortID.IsNone())
	// 식별자 누락 처리 범위를 시작한다.
	{
		// 실패 사유를 설정한다.
		FailReason = TEXT("항구 식별자가 비어 있습니다. 상인의 Home Port ID를 확인하세요.");
		// 거짓을 반환한다.
		return false;
	// 식별자 누락 처리 범위를 마친다.
	}
	// 식별자가 일치하는 유일한 항구를 찾기 위한 참조를 초기화한다.
	APortArea* TargetPort = nullptr;
	// 월드의 항구 영역을 차례로 확인한다.
	for (TActorIterator<APortArea> It(World); It; ++It)
	// 항구 탐색 범위를 시작한다.
	{
		// 식별자가 다른 항구는 건너뛴다.
		if (It->PortID != TargetPortID) continue;
		// 같은 식별자의 항구가 둘 이상이면 대상을 확정할 수 없다.
		if (TargetPort)
		// 중복 항구 처리 범위를 시작한다.
		{
			// 실패 사유를 설정한다.
			FailReason = FString::Printf(TEXT("PortID %s인 항구가 여러 개입니다."), *TargetPortID.ToString());
			// 거짓을 반환한다.
			return false;
		// 중복 항구 처리 범위를 마친다.
		}
		// 일치하는 항구를 기억한다.
		TargetPort = *It;
	// 항구 탐색 범위를 마친다.
	}
	// 일치하는 항구가 없으면 불러올 수 없다.
	if (!TargetPort)
	// 항구 없음 처리 범위를 시작한다.
	{
		// 실패 사유를 설정한다.
		FailReason = FString::Printf(TEXT("PortID %s인 항구를 찾지 못했습니다."), *TargetPortID.ToString());
		// 거짓을 반환한다.
		return false;
	// 항구 없음 처리 범위를 마친다.
	}
	// 첫 번째 로컬 플레이어 컨트롤러를 얻는다.
	APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
	// 플레이어가 현재 조종 중인 폰을 얻는다.
	APawn* ControlledPawn = PC ? PC->GetPawn() : nullptr;
	// 배를 조종 중이면 하선 상태에서만 허용한다.
	if (Cast<APlayerShipPawn>(ControlledPawn))
	// 조종 중 처리 범위를 시작한다.
	{
		// 실패 사유를 설정한다.
		FailReason = TEXT("배를 조종하는 중에는 불러올 수 없습니다. 하선한 뒤 다시 시도하세요.");
		// 거짓을 반환한다.
		return false;
	// 조종 중 처리 범위를 마친다.
	}
	// 조종 중인 플레이어 캐릭터를 얻는다.
	APlayerCharacter* Player = Cast<APlayerCharacter>(ControlledPawn);
	// 플레이어 캐릭터가 없으면 불러올 수 없다.
	if (!Player)
	// 캐릭터 없음 처리 범위를 시작한다.
	{
		// 실패 사유를 설정한다.
		FailReason = TEXT("플레이어 캐릭터를 찾지 못했습니다.");
		// 거짓을 반환한다.
		return false;
	// 캐릭터 없음 처리 범위를 마친다.
	}
	// 불러올 플레이어 배를 찾기 위한 참조를 초기화한다.
	APlayerShipPawn* Ship = nullptr;
	// 월드의 플레이어 배를 차례로 확인한다.
	for (TActorIterator<APlayerShipPawn> It(World); It; ++It)
	// 배 탐색 범위를 시작한다.
	{
		// 이미 찾은 배가 있는데 또 발견되면 대상을 확정할 수 없다.
		if (Ship)
		// 중복 배 처리 범위를 시작한다.
		{
			// 실패 사유를 설정한다.
			FailReason = TEXT("플레이어 배가 여러 척이라 불러올 배를 정할 수 없습니다.");
			// 거짓을 반환한다.
			return false;
		// 중복 배 처리 범위를 마친다.
		}
		// 찾은 배를 기억한다.
		Ship = *It;
	// 배 탐색 범위를 마친다.
	}
	// 배가 없으면 불러올 수 없다.
	if (!Ship)
	// 배 없음 처리 범위를 시작한다.
	{
		// 실패 사유를 설정한다.
		FailReason = TEXT("불러올 플레이어 배를 찾지 못했습니다.");
		// 거짓을 반환한다.
		return false;
	// 배 없음 처리 범위를 마친다.
	}
	// 대상 항구에서 실제 검사와 이동을 수행한다.
	const bool bRecalled = TargetPort->TryRecallShip(Player, Ship, FailReason);
	// 결과를 로그에 남긴다.
	UE_LOG(LogPortArea, Log, TEXT("[Port] Recall PortID=%s Ship=%s result=%d reason=%s"),
		// 항구·배·결과·사유를 로그 인자로 전달한다.
		*TargetPortID.ToString(), *Ship->GetName(), bRecalled ? 1 : 0, *FailReason);
	// 플레이어 화면 메시지로 결과를 알린다(실패 사유는 BP에서도 FailReason으로 표시할 수 있다).
	if (PC) PC->ClientMessage(bRecalled ? FString(TEXT("배를 항구로 불러왔습니다.")) : FailReason);
	// 불러오기 결과를 반환한다.
	return bRecalled;
// 배 불러오기 요청 처리 범위를 마친다.
}

// 조건을 검사한 뒤 배를 이 항구의 복귀 위치로 옮기는 함수의 구현을 정의한다.
bool APortArea::TryRecallShip(APlayerCharacter* Player, APlayerShipPawn* Ship, FString& FailReason)
// 배 불러오기 처리 범위를 시작한다.
{
	// 실패 사유 출력 문자열을 비운다.
	FailReason.Empty();
	// 플레이어·배·월드 중 하나라도 유효하지 않으면 거부한다.
	if (!IsValid(Player) || !IsValid(Ship) || !GetWorld())
	// 대상 누락 처리 범위를 시작한다.
	{
		// 실패 사유를 설정한다.
		FailReason = TEXT("불러올 배 또는 캐릭터를 찾을 수 없습니다.");
		// 거짓을 반환한다.
		return false;
	// 대상 누락 처리 범위를 마친다.
	}
	// 이어하기 위치 복원이 끝나기 전에는 배를 옮기지 않는다.
	if (const UStarizonGameInstance* GI = Cast<UStarizonGameInstance>(GetGameInstance()); GI && GI->IsPortRestorePending())
	// 복원 대기 처리 범위를 시작한다.
	{
		// 실패 사유를 설정한다.
		FailReason = TEXT("이어하기 위치 복원 중에는 배를 불러올 수 없습니다.");
		// 거짓을 반환한다.
		return false;
	// 복원 대기 처리 범위를 마친다.
	}
	// 파괴된 배는 불러올 수 없다.
	if (Ship->IsShipDestroyed())
	// 파괴 처리 범위를 시작한다.
	{
		// 실패 사유를 설정한다.
		FailReason = TEXT("배가 파괴되어 불러올 수 없습니다.");
		// 거짓을 반환한다.
		return false;
	// 파괴 처리 범위를 마친다.
	}
	// 누군가 배를 조종 중이면 하선 상태가 아니므로 거부한다.
	if (Ship->GetController())
	// 조종 중 처리 범위를 시작한다.
	{
		// 실패 사유를 설정한다.
		FailReason = TEXT("배를 조종하는 중에는 불러올 수 없습니다. 하선한 뒤 다시 시도하세요.");
		// 거짓을 반환한다.
		return false;
	// 조종 중 처리 범위를 마친다.
	}
	// 적 함선과 교전·추격 중이면 거부한다.
	if (const UNavalCombatSubsystem* NavalCombat = GetWorld()->GetSubsystem<UNavalCombatSubsystem>(); NavalCombat && NavalCombat->IsPlayerInCombat())
	// 전투 중 처리 범위를 시작한다.
	{
		// 실패 사유를 설정한다.
		FailReason = TEXT("전투 중에는 배를 불러올 수 없습니다.");
		// 거짓을 반환한다.
		return false;
	// 전투 중 처리 범위를 마친다.
	}
	// 플레이어가 서 있는 바닥 컴포넌트를 얻는다.
	const UPrimitiveComponent* PlayerBase = Player->GetMovementBase();
	// 플레이어가 배 갑판 위에 서 있으면 함께 순간 이동되며 끼일 수 있으므로 거부한다.
	if (PlayerBase && PlayerBase->GetOwner() == Ship)
	// 갑판 위 처리 범위를 시작한다.
	{
		// 실패 사유를 설정한다.
		FailReason = TEXT("배 위에서는 불러올 수 없습니다. 부두로 내려선 뒤 다시 시도하세요.");
		// 거짓을 반환한다.
		return false;
	// 갑판 위 처리 범위를 마친다.
	}
	// 실제 선체·플레이어 캡슐로 막힘을 판정하도록 제외 액터 없이 공통 배치 검사를 수행한다.
	FVector ShipLocation = FVector::ZeroVector;
	// 검증한 배 복귀 회전을 받을 변수를 선언한다.
	FRotator ShipRotation = FRotator::ZeroRotator;
	// 배치 검사에 실패하면 그 사유를 앞에 안내를 붙여 반환한다.
	if (!CheckShipReturnPlacement(Ship, nullptr, ShipLocation, ShipRotation, FailReason))
	// 배치 실패 처리 범위를 시작한다.
	{
		// 플레이어가 이해할 수 있도록 앞부분 안내를 덧붙인다.
		FailReason = FString::Printf(TEXT("배를 불러올 수 없습니다: %s"), *FailReason);
		// 거짓을 반환한다.
		return false;
	// 배치 실패 처리 범위를 마친다.
	}
	// 실제 배 선체 충돌 컴포넌트를 얻는다.
	UPrimitiveComponent* Hull = Cast<UPrimitiveComponent>(Ship->GetRootComponent());
	// 검증한 정박 위치와 방향으로 배를 물리 순간 이동하지 못하면 실패를 반환한다.
	if (!Hull || !Ship->SetActorLocationAndRotation(ShipLocation, ShipRotation, false, nullptr, ETeleportType::TeleportPhysics))
	// 이동 실패 처리 범위를 시작한다.
	{
		// 실패 사유를 설정한다.
		FailReason = TEXT("배를 정박 위치로 이동하지 못했습니다.");
		// 거짓을 반환한다.
		return false;
	// 이동 실패 처리 범위를 마친다.
	}
	// 이어하기 복귀와 같이 돛 추진 입력을 0으로 맞춘다.
	Ship->SetSailPower(0.f);
	// 이어하기 복귀와 같이 조타 입력을 0으로 맞춘다.
	Ship->Turn(0.f);
	// 선체가 물리 시뮬레이션 중이면 이동 전의 이동·회전 속도를 지운다.
	if (Hull->IsSimulatingPhysics())
	// 속도 초기화 처리 범위를 시작한다.
	{
		// 물리 선체의 직선 속도를 0으로 지정한다.
		Hull->SetPhysicsLinearVelocity(FVector::ZeroVector);
		// 물리 선체의 회전 속도를 0으로 지정한다.
		Hull->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
	// 속도 초기화 처리 범위를 마친다.
	}
	// 이전 항구의 출항과 이 항구의 입항이 기존 규칙대로 처리되도록 모든 항구의 겹침 재검사를 예약한다.
	for (TActorIterator<APortArea> It(GetWorld()); It; ++It)
	// 재검사 예약 범위를 시작한다.
	{
		// 다음 틱에 항구 겹침을 대조하도록 예약한다.
		It->QueueOverlapRefresh();
	// 재검사 예약 범위를 마친다.
	}
	// 참을 반환한다.
	return true;
// 배 불러오기 처리 범위를 마친다.
}

// 항구 영역 진입 알림을 배 단위 갱신으로 예약하는 함수의 구현을 정의한다.
void APortArea::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	// 영역과 겹친 상대 컴포넌트를 이 함수의 입력 또는 출력 인자로 선언한다.
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
// 항구 영역 진입 알림을 배 단위 갱신으로 예약하는 처리 범위를 시작한다.
{
	// 겹침 상태가 변한 액터가 플레이어 배일 때만 입출항 판정을 예약한다.
	if (Cast<APlayerShipPawn>(OtherActor))
	// 항구 영역 진입 알림을 배 단위 갱신으로 예약하는 처리 범위를 시작한다.
	{
		// 중복 예약 없이 다음 틱에 항구 겹침을 대조하는 처리를 호출한다.
		QueueOverlapRefresh();
	// 항구 영역 진입 알림을 배 단위 갱신으로 예약하는 처리 범위를 마친다.
	}
// 항구 영역 진입 알림을 배 단위 갱신으로 예약하는 처리 범위를 마친다.
}

// 항구 영역 이탈 알림을 배 단위 갱신으로 예약하는 함수의 구현을 정의한다.
void APortArea::HandleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	// 영역과 겹친 상대 컴포넌트를 이 함수의 입력 또는 출력 인자로 선언한다.
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
// 항구 영역 이탈 알림을 배 단위 갱신으로 예약하는 처리 범위를 시작한다.
{
	// 겹침 상태가 변한 액터가 플레이어 배일 때만 입출항 판정을 예약한다.
	if (Cast<APlayerShipPawn>(OtherActor))
	// 항구 영역 이탈 알림을 배 단위 갱신으로 예약하는 처리 범위를 시작한다.
	{
		// 중복 예약 없이 다음 틱에 항구 겹침을 대조하는 처리를 호출한다.
		QueueOverlapRefresh();
	// 항구 영역 이탈 알림을 배 단위 갱신으로 예약하는 처리 범위를 마친다.
	}
// 항구 영역 이탈 알림을 배 단위 갱신으로 예약하는 처리 범위를 마친다.
}

// 중복 예약 없이 다음 틱에 항구 겹침을 대조하는 함수의 구현을 정의한다.
void APortArea::QueueOverlapRefresh()
// 중복 예약 없이 다음 틱에 항구 겹침을 대조하는 처리 범위를 시작한다.
{
	// 겹침 갱신이 아직 예약되지 않은 경우에만 다음 틱의 갱신을 예약한다.
	if (!bRefreshQueued)
	// 중복 예약 없이 다음 틱에 항구 겹침을 대조하는 처리 범위를 시작한다.
	{
		// 항구 겹침 갱신 예약 여부를 참으로 설정한다.
		bRefreshQueued = true;
		// 다음 틱의 항구 겹침 갱신 예약 핸들을 보관한다.
		OverlapRefreshTimer = GetWorldTimerManager().SetTimerForNextTick(this, &APortArea::RefreshOverlappingShips);
	// 중복 예약 없이 다음 틱에 항구 겹침을 대조하는 처리 범위를 마친다.
	}
// 중복 예약 없이 다음 틱에 항구 겹침을 대조하는 처리 범위를 마친다.
}

// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 함수의 구현을 정의한다.
void APortArea::RefreshOverlappingShips()
// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 처리 범위를 시작한다.
{
	// 항구 겹침 갱신 예약 여부를 거짓으로 설정한다.
	bRefreshQueued = false;
	// 프로젝트 게임 인스턴스에 필요한 객체나 조회 결과를 확보한다.
	UStarizonGameInstance* GameInstance = Cast<UStarizonGameInstance>(GetGameInstance());
	// 게임 인스턴스나 항구 식별자가 없으면 입출항 상태를 갱신하지 않는다.
	if (!GameInstance || PortID.IsNone())
	// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 처리 범위를 시작한다.
	{
		// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 작업을 이 지점에서 종료한다.
		return;
	// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 처리 범위를 마친다.
	}

	// 불러온 배를 저장 항구에 배치하기 전까지 방문 캐시와 입항 이벤트를 유지한다.
	// 복원 성공 후 게임 인스턴스가 항구 겹침 갱신을 다시 예약한다.
	// 저장 항구 복원이 끝나기 전에는 방문 캐시와 입출항 이벤트를 변경하지 않는다.
	if (GameInstance->IsPortRestorePending())
	// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 처리 범위를 시작한다.
	{
		// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 작업을 이 지점에서 종료한다.
		return;
	// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 처리 범위를 마친다.
	}

	// 컴포넌트 하나의 이탈을 출항으로 오인하지 않도록 겹침 알림이 끝난 뒤 배 단위로 대조한다.
	// 현재 항구와 겹치는 액터 목록을 보관할 변수를 선언한다.
	TArray<AActor*> OverlappingActors;
	// 항구 입출항 감지 박스: 현재 영역과 겹치는 액터 목록을 조회한다.
	ArrivalArea->GetOverlappingActors(OverlappingActors, APlayerShipPawn::StaticClass());
	// 이번 검사에서 감지된 배 집합을 보관할 변수를 선언한다.
	TSet<TWeakObjectPtr<APlayerShipPawn>> CurrentShips;
	// 현재 항구와 겹치는 액터 목록의 각 항목을 차례로 처리한다.
	for (AActor* Actor : OverlappingActors)
	// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 처리 범위를 시작한다.
	{
		// 감지된 액터를 플레이어 배로 확인하고 유효한 배만 이번 방문 집합에 넣는다.
		if (APlayerShipPawn* Ship = Cast<APlayerShipPawn>(Actor); IsValid(Ship))
		// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 처리 범위를 시작한다.
		{
			// 이번 검사에서 감지된 배 집합: 목록이나 집합에 항목을 추가한다.
			CurrentShips.Add(TWeakObjectPtr<APlayerShipPawn>(Ship));
		// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 처리 범위를 마친다.
		}
	// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 처리 범위를 마친다.
	}

	// 적 함선과 교전·추격 중인지 확인한다(출항은 그대로 처리하고 새 입항만 미룬다).
	const UNavalCombatSubsystem* NavalCombat = GetWorld() ? GetWorld()->GetSubsystem<UNavalCombatSubsystem>() : nullptr;
	// 전투 중 여부를 보관한다.
	const bool bInCombat = NavalCombat && NavalCombat->IsPlayerInCombat();

	// 이전 검사에서 방문 중이던 배 집합을 현재 방문 배의 약한 참조 집합으로 설정한다.
	const TSet<TWeakObjectPtr<APlayerShipPawn>> PreviousShips = VisitingShips;
	// 현재 방문 배의 약한 참조 집합을 이번 검사에서 감지된 배 집합으로 설정한다.
	VisitingShips = CurrentShips;
	// 전투 중이면 새로 들어온 배를 방문 집합에서 빼서 전투 종료 후 재검사 때 입항으로 처리되게 한다.
	if (bInCombat)
	// 입항 보류를 시작한다.
	{
		// 이번 검사에서 감지된 배를 하나씩 확인한다.
		for (const TWeakObjectPtr<APlayerShipPawn>& Ship : CurrentShips)
		// 새 입항 배 확인을 시작한다.
		{
			// 이전에 방문 중이 아니던 배만 입항을 미룬다.
			if (Ship.IsValid() && !PreviousShips.Contains(Ship))
			// 입항 보류 대상을 처리한다.
			{
				// 방문 집합에서 빼서 입항 처리·자동 저장·상인 방문·메인 퀘스트 입항 알림을 모두 미룬다.
				VisitingShips.Remove(Ship);
				// 보류 사실을 로그에 남긴다.
				UE_LOG(LogPortArea, Log, TEXT("[Port] Entry deferred (in combat) PortID=%s Ship=%s"), *PortID.ToString(), *Ship->GetName());
				// 조종 중인 플레이어에게 이유를 알린다.
				if (APlayerController* PC = Cast<APlayerController>(Ship->GetController()))
				// 안내를 시작한다.
				{
					// 화면 메시지로 입항 보류를 알린다.
					PC->ClientMessage(TEXT("전투 중에는 입항할 수 없습니다. 전투가 끝나면 입항합니다."));
				// 안내를 마친다.
				}
			// 입항 보류 대상 처리를 마친다.
			}
		// 새 입항 배 확인을 마친다.
		}
	// 입항 보류를 마친다.
	}
	// 이전 검사에서 방문 중이던 배 집합의 각 항목을 차례로 처리한다.
	for (const TWeakObjectPtr<APlayerShipPawn>& Ship : PreviousShips)
	// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 처리 범위를 시작한다.
	{
		// 이전에 방문 중이던 유효한 배가 이번 감지 집합에 없으면 출항을 알린다.
		if (Ship.IsValid() && !CurrentShips.Contains(Ship))
		// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 처리 범위를 시작한다.
		{
			// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
			UE_LOG(LogPortArea, Log, TEXT("[Port] Exit PortID=%s Ship=%s"), *PortID.ToString(), *Ship->GetName());
			// 저장 및 다음 항구 복귀에 쓰는 LastPortID는 출항해도 보존한다.
			// 배 출항 알림: 구독자에게 상태 변경이나 처리 결과를 통지한다.
			OnPortExited.Broadcast(PortID, Ship.Get());
			// 메인 퀘스트 관리자가 있으면 출항 목표 검사를 위해 출항을 알린다.
			if (UMainQuestManager* MainQuest = GameInstance->GetSubsystem<UMainQuestManager>())
			{
				// 이 항구를 벗어났음을 알린다.
				MainQuest->NotifyPortExited(PortID);
			}
		// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 처리 범위를 마친다.
		}
	// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 처리 범위를 마친다.
	}
	// 이번 검사에서 감지된 배 집합의 각 항목을 차례로 처리한다.
	for (const TWeakObjectPtr<APlayerShipPawn>& Ship : CurrentShips)
	// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 처리 범위를 시작한다.
	{
		// 이번에 감지된 유효한 배가 이전 방문 집합에 없고 전투 중이 아니면 새 입항을 처리한다.
		if (Ship.IsValid() && !PreviousShips.Contains(Ship) && !bInCombat)
		// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 처리 범위를 시작한다.
		{
			// 입항 저장에 메인 퀘스트 도착 결과도 포함되도록 저장 전에 입항을 알린다.
			if (UMainQuestManager* MainQuest = GameInstance->GetSubsystem<UMainQuestManager>())
			{
				// 이 항구에 들어왔음을 알린다.
				MainQuest->NotifyPortEntered(PortID);
			}
			// 최근 항구를 갱신하고 진행 저장을 요청하는 처리를 호출한다.
			GameInstance->SetLastPort(PortID);
			// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 과정의 결과나 진단 정보를 지정한 로그 수준으로 기록한다.
			UE_LOG(LogPortArea, Log, TEXT("[Port] Enter PortID=%s Ship=%s; auto-save requested."), *PortID.ToString(), *Ship->GetName());
			// 배 입항 알림: 구독자에게 상태 변경이나 처리 결과를 통지한다.
			OnPortEntered.Broadcast(PortID, Ship.Get());
		// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 처리 범위를 마친다.
		}
	// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 처리 범위를 마친다.
	}
// 현재와 이전 방문 배를 비교해 실제 입항·출항을 통지하는 처리 범위를 마친다.
}
