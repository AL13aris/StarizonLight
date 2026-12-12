// 이 헤더가 한 번만 포함되도록 중복 포함을 막는다.
#pragma once

// 언리얼의 기본 자료형과 공통 기능을 사용한다.
#include "CoreMinimal.h"
// 월드에 배치되는 액터 기본 클래스를 사용한다.
#include "GameFramework/Actor.h"
// 이 클래스와 구조체의 자동 생성 코드를 포함하며 헤더 포함 목록의 마지막에 둔다.
#include "SeaBarrelSpawner.generated.h"

// 생성할 떠다니는 통 액터 자료형을 전방 선언한다.
class AFloatingBarrel;
// 생성 제외 영역으로 사용할 볼륨 액터 자료형을 전방 선언한다.
class AVolume;
// 배치 기준 수면을 제공하는 워터 바디 액터 자료형을 전방 선언한다.
class AWaterBody;
// 통 생성 범위를 표시하는 박스 컴포넌트 자료형을 전방 선언한다.
class UBoxComponent;
// 수면 위치와 수심을 조회하는 워터 바디 컴포넌트 자료형을 전방 선언한다.
class UWaterBodyComponent;
// 실제 입출항 상태를 조회할 항구 액터를 전방 선언한다.
class APortArea;
// 항구 상태를 추적할 플레이어 배를 전방 선언한다.
class APlayerShipPawn;
// 현재 조종 Pawn의 기본 형식을 전방 선언한다.
class APawn;
// 실제 플레이 화면의 투영 정보를 얻을 컨트롤러를 전방 선언한다.
class APlayerController;
// 화면 안과 가장자리 여유를 포함한 시야 검사 부피를 전방 선언한다.
struct FConvexVolume;
// 한 번의 갱신에서 재사용할 충돌 검사 설정을 전방 선언한다.
struct FCollisionQueryParams;

// 이 구조체를 블루프린트에서 사용할 수 있는 자료형으로 등록한다.
USTRUCT(BlueprintType)
// 통 내용물 후보 하나의 아이템, 추첨 가중치와 수량 범위를 묶는다.
struct FSeaBarrelLootEntry
// 구조체 또는 클래스의 멤버 선언 영역을 시작한다.
{
    // 언리얼 헤더 도구가 생성하는 리플렉션 코드를 삽입한다.
    GENERATED_BODY()

    // 에디터 편집과 블루프린트 읽기·쓰기를 허용하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
    // 선택하거나 기록할 아이템의 식별자를 저장한다.
    FName ItemID;

    // 가중치는 백분율이 아닌 상대값이며 0이면 이 후보를 추첨에서 제외한다.
    // 에디터 편집과 블루프린트 읽기·쓰기를 허용하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = "0"))
    // 백분율이 아닌 상대 추첨 가중치이며 기본값은 1이다.
    float Weight = 1.f;

    // 에디터 편집과 블루프린트 읽기·쓰기를 허용하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = "1", ClampMax = "1000000"))
    // 이 내용물이 선택됐을 때 지급할 최소 수량을 1로 설정한다.
    int32 MinQuantity = 1;

    // 에디터 편집과 블루프린트 읽기·쓰기를 허용하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = "1", ClampMax = "1000000"))
    // 이 내용물이 선택됐을 때 지급할 최대 수량을 10으로 설정한다.
    int32 MaxQuantity = 10;

    // 에디터 편집과 블루프린트 읽기·쓰기를 허용하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
    // 기본적으로 교역품으로 분류하며 gold는 실제 내용물 선택 시 교역품에서 제외한다.
    bool bIsTradeGood = true;
// 구조체 또는 클래스의 선언을 끝낸다.
};

// 에디터 플레이 실행 간 초기 배치와 내용물을 비교하도록 회수 후에도 이번 실행의 기록을 남긴다.
// 이 구조체를 블루프린트에서 사용할 수 있는 자료형으로 등록한다.
USTRUCT(BlueprintType)
// 통의 초기 배치와 내용물을 비교하기 위한 실행 중 진단 기록을 정의한다.
struct FSeaBarrelSpawnRecord
// 구조체 또는 클래스의 멤버 선언 영역을 시작한다.
{
    // 언리얼 헤더 도구가 생성하는 리플렉션 코드를 삽입한다.
    GENERATED_BODY()

    // 속성 참조는 편집하지 못하게 표시하고 블루프린트에서 읽을 수 있도록 노출한다.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Barrel")
    // 시드, 생성 버전, 영역 좌표와 후보 번호로 만든 진단용 통 식별자를 기록한다.
    FName BarrelID;

    // 속성 참조는 편집하지 못하게 표시하고 블루프린트에서 읽을 수 있도록 노출한다.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Barrel")
    // 성공한 통이 몇 번째 배치 후보에서 생성됐는지 기록한다.
    int32 CandidateIndex = 0;

    // 속성 참조는 편집하지 못하게 표시하고 블루프린트에서 읽을 수 있도록 노출한다.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Barrel")
    // 물리 이동 전 최초 생성 위치를 센티미터 단위로 기록한다.
    FVector InitialLocation = FVector::ZeroVector;

    // 속성 참조는 편집하지 못하게 표시하고 블루프린트에서 읽을 수 있도록 노출한다.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Barrel")
    // 선택하거나 기록할 아이템의 식별자를 저장한다.
    FName ItemID;

    // 속성 참조는 편집하지 못하게 표시하고 블루프린트에서 읽을 수 있도록 노출한다.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Barrel")
    // 해당 통에 최초 설정한 아이템 수량을 기록한다.
    int32 Quantity = 0;
    // 교역품 여부도 최초 계획에 보관해 구역 재방문 시 같은 내용을 복원한다.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Barrel")
    // 생성할 때 사용할 교역품 여부를 보관한다.
    bool bIsTradeGood = true;
    // 회수 여부는 같은 관리자 실행 동안 유지하며 세이브 파일에는 아직 저장하지 않는다.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Barrel")
    // 거리 정리와 구분되는 실제 회수 완료 상태다.
    bool bCollected = false;
// 구조체 또는 클래스의 선언을 끝낸다.
};

// 액터가 없는 구역도 최초 배치와 회수 결과를 유지할 수 있게 계획 진행 상태를 보관한다.
struct FSeaBarrelCellState
// 구역 상태의 선언 범위를 시작한다.
{
    // 이 구역에 속한 GeneratedRecords 인덱스만 보관해 내용물을 중복 저장하지 않는다.
    TArray<int32> RecordIndices;
    // 다음 갱신에서 이어 검사할 고정 후보 번호다.
    int32 NextCandidateIndex = 0;
    // 목표 수 또는 후보 상한에 도달하면 다시 채우지 않는다.
    bool bPlanComplete = false;
// 구역 상태의 선언 범위를 끝낸다.
};

// 고정 해역 또는 현재 조종 Pawn 주변의 구역을 관리하며 영구 소진 저장은 별도 기능이다.
// 이 클래스를 언리얼 리플렉션 시스템에 등록한다.
UCLASS()
// 제한된 한 영역에서 통을 생성하는 액터를 정의하고 게임 모듈 외부에 공개한다.
class GAMECAPSTONE_API ASeaBarrelSpawner : public AActor
// 구조체 또는 클래스의 멤버 선언 영역을 시작한다.
{
    // 언리얼 헤더 도구가 생성하는 리플렉션 코드를 삽입한다.
    GENERATED_BODY()

// 외부 코드에서 접근할 수 있는 멤버를 선언한다.
public:
    // 생성 영역 컴포넌트와 기본 내용물 표를 초기화하는 생성자를 선언한다.
    ASeaBarrelSpawner();

    // 게임 실행 중 고정 구역을 한 번 생성하거나 주변 구역의 반복 관리를 시작한다.
    // 블루프린트에서 실행할 수 있는 함수로 노출한다.
    UFUNCTION(BlueprintCallable, Category = "Barrel Spawner")
    // 현재 모드의 최초 생성·계획 기록 수를 반환하며 회수한 통을 다시 채우지 않는다.
    int32 GenerateBarrels();
    // 실제 지급 직전 소유 통의 ID와 활성 참조를 검사하고 이번 실행의 소진 상태를 잠근다.
    bool NotifyBarrelCollected(AFloatingBarrel* Barrel);
    // 입항 중 주변 생성을 멈추고 실제 출항 전이에서 새 항차의 배치와 보상을 시작한다.
    void SetHarborState(bool bInHarbor);
    // 항차 번호는 실행 중 진단용이며 저장 파일에 지속하지 않는다.
    UPROPERTY(Transient, VisibleInstanceOnly, BlueprintReadOnly, Category = "Barrel Spawner|Results")
    // 바다에서 시작한 첫 항차는 0이며 입항 뒤 출항할 때만 증가한다.
    int32 VoyageIndex = 0;

    // 저장 대상에서 제외한 실행 중 속성을 인스턴스 상세창과 블루프린트 읽기 전용으로 노출한다.
    UPROPERTY(Transient, VisibleInstanceOnly, BlueprintReadOnly, Category = "Barrel Spawner|Results")
    // 고정 모드는 생성 완료, 주변 모드는 관리자 등록 완료를 뜻한다.
    bool bHasGenerated = false;

    // 저장 대상에서 제외한 실행 중 속성을 인스턴스 상세창과 블루프린트 읽기 전용으로 노출한다.
    UPROPERTY(Transient, VisibleInstanceOnly, BlueprintReadOnly, Category = "Barrel Spawner|Results")
    // 고정 모드의 생성 결과 또는 주변 모드의 최초 계획을 ID당 한 번만 보관한다.
    TArray<FSeaBarrelSpawnRecord> GeneratedRecords;

// 이 클래스와 파생 클래스에서 접근할 멤버를 선언한다.
protected:
    // 플레이 시작 시 초기화 작업을 수행하도록 기본 함수를 재정의한다.
    virtual void BeginPlay() override;
    // 플레이 종료나 영역 제거 시 예약 타이머와 생성한 통을 정리한다.
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    // 주변 모드는 현재 조종 Pawn을 따라가며 false이면 기존 SpawnArea 고정 모드를 쓴다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Nearby")
    // 새 생성기는 주변 구역 방식을 기본으로 사용한다.
    bool bGenerateAroundPlayer = true;
    // 고정 월드 XY 격자 한 변의 길이를 센티미터 단위로 편집한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Nearby", meta = (ClampMin = "1000", Units = "cm"))
    // 200m 구역 하나마다 기존 TargetBarrelCount를 적용한다.
    float CellSize = 20000.f;
    // 새 통이 눈앞에 생기는 것을 피할 최소 거리를 편집한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Nearby", meta = (ClampMin = "0", Units = "cm"))
    // 이미 활성화된 통에는 이 300m 제한을 적용하지 않는다.
    float MinSpawnDistance = 30000.f;
    // 새 통과 재활성화 통을 만들 최대 거리를 편집한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Nearby", meta = (ClampMin = "1000", Units = "cm"))
    // 현재 조종 Pawn으로부터 700m 이내의 계획을 활성화한다.
    float MaxSpawnDistance = 70000.f;
    // 통 액터를 정리할 거리를 생성 거리보다 크게 설정한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Nearby", meta = (ClampMin = "1000", Units = "cm"))
    // 1000m 밖의 미회수 통은 액터만 정리하고 최초 기록은 남긴다.
    float DespawnDistance = 100000.f;
    // 가까운 화면 안에서는 생성을 미루고 먼 해역에서만 허용할지 편집한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Nearby|Appearance")
    // 현재 화면과 가장자리 주변에서 갑자기 나타나는 현상을 줄인다.
    bool bUseCameraSpawnGate = true;
    // 생성 거리 띠 중 화면 안 생성을 허용할 시작 비율을 편집한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Nearby|Appearance", meta = (ClampMin = "0", ClampMax = "1"))
    // 0.75이면 기본 300~700m 중 600m부터 허용하며 0은 전체, 1은 최외곽만 허용한다.
    float VisibleSpawnDistanceRatio = 0.75f;
    // 실제 화면의 각 가장자리 바깥으로 더 확보할 여유 비율을 편집한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Nearby|Appearance", meta = (ClampMin = "0", ClampMax = "1"))
    // 가로·세로 각각 화면 크기의 20퍼센트만큼 여유를 두어 가장자리 생성도 미룬다.
    float SpawnScreenMargin = 0.2f;
    // 통의 중심만 화면 밖인 경우에도 시각적인 몸체를 보호할 검사 반경을 편집한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Nearby|Appearance", meta = (ClampMin = "0", ClampMax = "10000", Units = "cm"))
    // 기본 반경 10m의 구가 화면과 겹치면 화면 안 후보로 취급한다.
    float SpawnVisibilityRadius = 1000.f;
    // 물리 부력이 동시에 작동할 통 수의 상한을 편집한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Nearby", meta = (ClampMin = "1", ClampMax = "200"))
    // 이 관리자가 소유하는 활성 통은 최대 24개다.
    int32 MaxActiveBarrels = 24;
    // 주변 갱신 간격을 초 단위로 편집한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Nearby", meta = (ClampMin = "0.1", Units = "s"))
    // 매 프레임 대신 기본 1초 간격으로 주변을 검사한다.
    float NearbyUpdateInterval = 1.f;
    // 한 번의 갱신에서 시도할 실제 액터 생성 횟수를 제한한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Nearby|Budget", meta = (ClampMin = "1", ClampMax = "8"))
    // 실패한 SpawnActor 시도도 포함해 갱신당 최대 2개를 생성 시도한다.
    int32 MaxSpawnsPerUpdate = 2;
    // 한 번에 계획을 진행할 구역 수를 제한한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Nearby|Budget", meta = (ClampMin = "1", ClampMax = "4"))
    // 여러 구역 진입 시에도 기본 2개 구역의 계획만 진행한다.
    int32 MaxCellPlansPerUpdate = 2;
    // 수심과 정적 장애물을 확인할 후보 수의 갱신당 상한을 편집한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Nearby|Budget", meta = (ClampMin = "1", ClampMax = "256"))
    // 구역 계획은 총 64개 후보 검사 후 다음 갱신에서 이어간다.
    int32 MaxPlanCandidatesPerUpdate = 64;
    // 막힌 후보가 매 갱신을 독점하지 않도록 순환 검사 예산을 편집한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Nearby|Budget", meta = (ClampMin = "1", ClampMax = "128"))
    // 거리와 동적 장애물은 기본 16개 기록까지만 순환 검사한다.
    int32 MaxActivationChecksPerUpdate = 16;
    // 방문 구역 상태를 보관할 상한을 편집하며 초과 시 새 구역만 중단한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Nearby|Budget", meta = (ClampMin = "1", ClampMax = "4096"))
    // 소진 기록을 버리지 않고 최대 4096개 구역을 유지한다.
    int32 MaxCachedCells = 4096;

    // 센티미터 단위 박스의 X·Y로 영역을 정하고 Z는 수면에서 구한다. 박스는 수평을 유지하되 수평 회전은 허용한다.
    // 속성 참조는 편집하지 못하게 표시하고 블루프린트에서 읽을 수 있도록 노출한다.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Components")
    // 센티미터 단위 박스의 가로·세로 범위에서 후보를 고르며 실제 높이는 수면에서 구한다.
    TObjectPtr<UBoxComponent> SpawnArea;

    // 에디터에서 편집하고 블루프린트에서 읽을 수 있게 노출하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Generation")
    // 메시와 단순 충돌이 설정된 실제 생성 대상 통 클래스를 지정한다.
    TSubclassOf<AFloatingBarrel> BarrelClass;

    // 에디터에서 편집하고 블루프린트에서 읽을 수 있게 노출하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Generation")
    // 배치와 내용물의 재현 가능한 난수 계산에 사용할 기준 시드를 설정한다.
    int32 WorldSeed = 12345;

    // 에디터에서 편집하고 블루프린트에서 읽을 수 있게 노출하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Generation", meta = (ClampMin = "1"))
    // 생성 규칙의 버전을 시드와 통 식별자 계산에 반영한다.
    int32 GenerationVersion = 1;

    // 맵의 각 영역에 고유 좌표를 지정한다. 후보 식별자는 액터 이름 대신 이 좌표를 사용한다.
    // 에디터에서 편집하고 블루프린트에서 읽을 수 있게 노출하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Generation")
    // 같은 시드와 버전을 쓰는 생성기끼리 구별할 고유한 정수 영역 좌표를 지정한다.
    FIntPoint RegionCoordinate = FIntPoint::ZeroValue;

    // 에디터에서 편집하고 블루프린트에서 읽을 수 있게 노출하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Generation", meta = (ClampMin = "1", ClampMax = "200"))
    // 이 영역에서 생성하려는 통의 목표 수를 4개로 설정한다.
    int32 TargetBarrelCount = 4;

    // 에디터에서 편집하고 블루프린트에서 읽을 수 있게 노출하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Generation", meta = (ClampMin = "1", ClampMax = "5000"))
    // 목표 수를 채우기 위해 검사할 배치 후보의 최대 수를 240개로 제한한다.
    int32 MaxCandidateAttempts = 240;

    // 에디터에서 편집하고 블루프린트에서 읽을 수 있게 노출하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Generation", meta = (ClampMin = "1", Units = "cm"))
    // 통 사이에 확보할 최소 수평 간격을 2500cm(25m)로 설정한다.
    float MinBarrelSpacing = 2500.f;

    // 에디터에서 편집하고 블루프린트에서 읽을 수 있게 노출하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Generation")
    // 플레이가 시작되면 자동으로 통 생성 작업을 예약할지 지정한다.
    bool bGenerateOnBeginPlay = true;

    // 에디터에서 편집하고 블루프린트에서 읽을 수 있게 노출하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Generation", meta = (ClampMin = "0.01", Units = "s"))
    // 워터 바디 초기화를 기다린 뒤 자동 생성을 시작할 지연 시간을 초 단위로 설정한다.
    float StartupDelay = 0.25f;

    // 에디터에서 편집하고 블루프린트에서 읽을 수 있게 노출하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Loot")
    // 통 내용물을 상대 가중치로 추첨할 후보 목록을 보관한다.
    TArray<FSeaBarrelLootEntry> LootTable;

    // 워터 바디를 직접 지정할 수 있으며 미지정 시 현재 로드된 워터 바디들을 검사한다.
    // 배치된 인스턴스에서만 편집하며 블루프린트에서는 읽기만 가능하도록 노출한다.
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Barrel Spawner|Placement")
    // 사용할 워터 바디를 선택적으로 지정하며 미지정 시 로드된 워터 바디들을 검사한다.
    TObjectPtr<AWaterBody> WaterBody;

    // 배치된 인스턴스에서만 편집하며 블루프린트에서는 읽기만 가능하도록 노출한다.
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Barrel Spawner|Placement")
    // 통 생성을 금지할 사용자 지정 볼륨 목록을 보관한다.
    TArray<TObjectPtr<AVolume>> ExclusionVolumes;

    // 에디터에서 편집하고 블루프린트에서 읽을 수 있게 노출하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Placement", meta = (ClampMin = "1", Units = "cm"))
    // 생성을 허용할 최소 수심과 수면 아래 장애물 검사 깊이를 센티미터 단위로 설정한다.
    float MinWaterDepth = 200.f;

    // 평균 수면 위아래로 구체를 이동 검사해 지형, 부두와 이미 점유된 위치를 제외한다.
    // 에디터에서 편집하고 블루프린트에서 읽을 수 있게 노출하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Placement", meta = (ClampMin = "1", Units = "cm"))
    // 장애물과 제외 영역을 피하기 위한 검사 구체의 반지름을 센티미터 단위로 설정한다.
    float SpawnClearanceRadius = 150.f;

    // 에디터에서 편집하고 블루프린트에서 읽을 수 있게 노출하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Placement", meta = (ClampMin = "1", Units = "cm"))
    // 수면 위 장애물 검사를 시작할 기준 높이를 센티미터 단위로 설정한다.
    float ObstacleCheckHeight = 500.f;

    // 평균 수면 기준의 생성 높이이며 생성 이후에는 부력으로 파도의 움직임을 따른다.
    // 에디터에서 편집하고 블루프린트에서 읽을 수 있게 노출하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Placement", meta = (ClampMin = "-1000", ClampMax = "1000", Units = "cm"))
    // 평균 수면 기준 최초 생성 높이의 보정값을 센티미터 단위로 설정한다.
    float SpawnHeightOffset = 0.f;

    // 에디터에서 편집하고 블루프린트에서 읽을 수 있게 노출하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel Spawner|Debug")
    // 통마다 식별자, 최초 위치와 내용물을 진단 로그에 남길지 지정한다.
    bool bLogEachBarrel = true;

// 이 클래스 내부에서만 사용할 멤버를 선언한다.
private:
    // 기존 고정 SpawnArea 한 곳의 생성 동작을 보존한다.
    int32 GenerateFixedBarrels();
    // 주변 관리자 설정과 중복 소유를 검증하고 반복 타이머를 시작한다.
    bool StartNearbyGeneration();
    // 현재 조종 Pawn 주위의 계획·활성화·거리 정리를 제한된 작업량으로 수행한다.
    void UpdateNearbyGeneration();
    // 로드된 항구 이벤트 구독을 갱신하고 실제 배의 모든 항구 겹침을 동기화한다.
    bool RefreshHarborState(APawn* CurrentPawn);
    // 같은 틱의 중복 입출항 알림도 전체 항구를 다시 확인하도록 이벤트에 연결한다.
    UFUNCTION()
    // 특정 항구의 Exit만으로 출항을 판단하지 않고 전체 겹침을 집계한다.
    void HandlePortStateChanged(FName PortID, APlayerShipPawn* Ship);
    // 주변 생성 설정의 거리·예산·구역 범위를 검사한다.
    bool ValidateNearbySettings(FString& OutError) const;
    // 현재 로컬 플레이 화면의 투영으로 가장자리 여유를 포함한 시야 부피를 만든다.
    bool BuildSpawnViewFrustum(APlayerController* PlayerController, FConvexVolume& OutFrustum) const;
    // 한 번의 갱신에서 쓸 물 목록·충돌 제외 목록·정적 지형 최고 높이를 준비한다.
    bool BuildNearbyPlacementContext(TArray<UWaterBodyComponent*>& Bodies, FCollisionQueryParams& Params, double& TerrainTraceTop) const;
    // 정적 배치 검사와 실제 생성 직전 동적 장애물 검사를 분리한다.
    bool IsPlacementClear(const FVector& Surface, double TerrainTraceTop, const FCollisionQueryParams& Params, bool bIncludeDynamic) const;
    // 구역의 미완료 후보 계획을 제한된 검사 횟수만큼 이어간다.
    void PlanNearbyCell(const FIntPoint& Cell, const TArray<UWaterBodyComponent*>& Bodies, const FCollisionQueryParams& Params, double TerrainTraceTop, int32& RemainingChecks);
    // 최초 계획의 ID·내용물로 액터를 만들고 물리 루트가 준비됐는지 검사한다.
    bool SpawnRecordedBarrel(int32 RecordIndex);
    // 액터 정리는 회수 처리 없이 수행하고 활성 참조만 비운다.
    void ClearActiveBarrels();
    // 주어진 구역 좌표를 사용해 기존 후보별 시드 규칙을 계산한다.
    uint32 MakeRegionCandidateSeed(const FIntPoint& Region, int32 CandidateIndex, uint32 StreamSalt) const;
    // 주어진 구역의 후보별 내용물을 최초 계획 시 한 번 선택한다.
    void ChooseRegionLoot(const FIntPoint& Region, int32 CandidateIndex, FName& OutItemID, int32& OutQuantity, bool& bOutTradeGood) const;
    // 시작 지연 타이머가 끝났을 때 통 생성을 호출한다.
    void HandleStartupGeneration();
    // 생성 클래스와 배치·내용물 설정을 검사하고 실패 사유를 출력 인자에 전달한다.
    bool ValidateSettings(FString& OutError) const;
    // 후보 위치와 워터 바디 목록으로 수심과 영역 조건에 맞는 평균 수면을 찾는다.
    bool FindWaterSurface(const FVector& Candidate, const TArray<UWaterBodyComponent*>& Bodies,
        // 선택한 수면의 월드 위치를 출력하며 생성기 상태는 변경하지 않는다.
        FVector& OutSurface) const;
    // 후보 번호와 난수 용도 구분값을 영역·버전·기준 시드와 섞어 후보별 시드를 만든다.
    uint32 MakeCandidateSeed(int32 CandidateIndex, uint32 StreamSalt) const;
    // 후보별 난수로 내용물을 추첨해 아이템, 수량과 교역품 여부를 출력한다.
    void ChooseLoot(int32 CandidateIndex, FName& OutItemID, int32& OutQuantity, bool& bOutTradeGood) const;

    // 자동 생성 지연 타이머를 취소하거나 관리할 핸들을 보관한다.
    FTimerHandle StartupTimer;
    // 현재 Pawn이 없을 때도 다음 갱신에서 다시 찾도록 반복 타이머를 유지한다.
    FTimerHandle NearbyTimer;
    // 생성 작업 중 같은 함수로 다시 진입하는 것을 막는 실행 중 상태값이다.
    bool bIsGenerating = false;
    // 활성 액터만 추적하며 거리 정리와 회수 시 항목을 제거한다.
    TMap<FName, TWeakObjectPtr<AFloatingBarrel>> ActiveBarrels;
    // ID가 가리키는 최초 계획을 빠르게 검증한다.
    TMap<FName, int32> RecordIndexByID;
    // 한 항차 동안 방문 구역과 소진 기록의 연결을 유지한다.
    TMap<FIntPoint, FSeaBarrelCellState> CachedCells;
    // 활성 후보 순환 위치를 유지해 막힌 후보 이후도 차례로 검사한다.
    int32 ActivationCursor = 0;
    // 미완료 구역 계획도 순환 진행한다.
    int32 PlanningCursor = 0;
    // 설정 오류나 중복 관리자 발견 시 반복 경고와 생성 작업을 중단한다.
    bool bNearbyStopped = false;
    // 구역 상한 경고를 한 번만 출력한다.
    bool bCacheLimitWarned = false;
    // 입항 상태에서는 계획과 활성화를 멈추며 중복 알림으로 항차를 바꾸지 않는다.
    bool bIsInHarbor = false;
    // 하선 중에도 직전 조종 배를 기준으로 입출항을 판단한다.
    TWeakObjectPtr<APlayerShipPawn> TrackedShip;
    // 동적으로 로드된 항구까지 구독하고 종료 시 연결을 해제한다.
    TArray<TWeakObjectPtr<APortArea>> BoundPorts;
    // 실행 중 ID 해석이 바뀌지 않게 시작 시드와 버전을 기억한다.
    int32 NearbyWorldSeed = 0;
    // 시작 시 생성 규칙 버전을 기억한다.
    int32 NearbyGenerationVersion = 0;
    // 시작 시 월드 격자 크기를 기억한다.
    float NearbyCellSize = 0.f;
// 구조체 또는 클래스의 선언을 끝낸다.
};
