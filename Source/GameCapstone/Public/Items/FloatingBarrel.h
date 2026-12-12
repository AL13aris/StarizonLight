// 프로젝트 설정의 설명 페이지에서 저작권 고지를 작성한다.

// 이 헤더가 한 번만 포함되도록 중복 포함을 막는다.
#pragma once

// 언리얼의 기본 자료형과 공통 기능을 사용한다.
#include "CoreMinimal.h"
// 월드에 배치되는 액터 기본 클래스를 사용한다.
#include "GameFramework/Actor.h"
// 플레이어 상호작용 요청을 받을 인터페이스를 사용한다.
#include "Player/Interactable.h"
// 이 클래스의 자동 생성 코드를 포함하며 헤더 포함 목록의 마지막에 둔다.
#include "FloatingBarrel.generated.h"

// 기존 블루프린트 부착 지점을 유지할 씬 컴포넌트 자료형을 전방 선언한다.
class USceneComponent;
// 통의 표시와 물리 루트를 담당할 정적 메시 컴포넌트 자료형을 전방 선언한다.
class UStaticMeshComponent;
// 회수 범위 질의에 사용할 구체 컴포넌트 자료형을 전방 선언한다.
class USphereComponent;
// 수면의 부력을 계산할 컴포넌트 자료형을 전방 선언한다.
class UBuoyancyComponent;

// 이 클래스를 언리얼 리플렉션 시스템에 등록한다.
UCLASS()
// 부력으로 떠다니며 상호작용으로 내용물을 회수하는 통 액터를 정의한다.
class GAMECAPSTONE_API AFloatingBarrel : public AActor, public IInteractable
// 구조체 또는 클래스의 멤버 선언 영역을 시작한다.
{
	// 언리얼 헤더 도구가 생성하는 리플렉션 코드를 삽입한다.
	GENERATED_BODY()
	
// 외부 코드에서 접근할 수 있는 멤버를 선언한다.
public:
    // 메시, 회수 범위와 부력 컴포넌트를 초기화하는 생성자를 선언한다.
    AFloatingBarrel();
    // 액터 구성 시 크기와 부력 설정을 다시 적용하도록 기본 함수를 재정의한다.
    virtual void OnConstruction(const FTransform& Transform) override;
    // 상호작용을 요청한 액터를 회수 검사로 전달하는 인터페이스 구현을 선언한다.
    virtual void OnInteract_Implementation(AActor* InstigatorActor) override;

    // 회수 주체와 범위를 다시 검사하며 단순히 겹쳤다는 이유만으로 아이템을 지급하지 않는다.
    // 블루프린트에서 실행할 수 있는 함수로 노출한다.
    UFUNCTION(BlueprintCallable, Category = "Barrel")
    // 유효한 플레이어 배와 회수 범위 등을 확인한 뒤 한 번만 아이템을 지급한다.
    bool TryCollect(AActor* InstigatorActor);

    // 실행 핀 없이 값을 조회하는 블루프린트 순수 함수로 노출한다.
    UFUNCTION(BlueprintPure, Category = "Barrel")
    // 회수되지 않았고 파괴·숨김 상태가 아니며 유효한 내용물이 있는지 확인한다.
    bool IsAvailable() const;

    // 실행 핀 없이 값을 조회하는 블루프린트 순수 함수로 노출한다.
    UFUNCTION(BlueprintPure, Category = "Barrel")
    // 아이템 표시명과 수량을 포함한 회수 안내 문구를 반환한다.
    FText GetInteractionText() const;

    // 회수 가능 거리를 검사하는 외부 코드에 구체 컴포넌트를 반환한다.
    USphereComponent* GetPickupSphere() const { return PickupSphere; }

    // 생성기가 SpawnActorDeferred와 FinishSpawning 사이에서 한 번 호출한다.
    // 회수한 통의 영구 소진 저장이 구현되기 전까지 이 식별자는 진단 목적으로만 사용한다.
    // 지연 생성 중 통 식별자와 내용물을 한 번 설정하고 적용 성공 여부를 반환한다.
    bool InitializeGeneratedLoot(FName InBarrelID, FName InItemID, int32 InQuantity, bool bInIsTradeGood);

    // 저장 대상에서 제외한 실행 중 속성을 인스턴스 상세창과 블루프린트 읽기 전용으로 노출한다.
    UPROPERTY(Transient, VisibleInstanceOnly, BlueprintReadOnly, Category = "Barrel|Loot")
    // 자동 생성 통의 진단용 식별자이며 영구 소진 저장용으로 사용하지 않는다.
    FName GeneratedBarrelID;

// 이 클래스와 파생 클래스에서 접근할 멤버를 선언한다.
protected:
    // 플레이 시작 시 초기화 작업을 수행하도록 기본 함수를 재정의한다.
    virtual void BeginPlay() override;

    // 기존 자식 블루프린트의 부착 지점을 유지하기 위해 남겨 두며 실제 루트는 메시다.
    // 속성 참조는 편집하지 못하게 표시하고 블루프린트에서 읽을 수 있도록 노출한다.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Barrel|Components")
    // 기존 자식 블루프린트와의 호환을 위해 남겨 둔 부착 지점이며 실제 액터 루트는 아니다.
    TObjectPtr<USceneComponent> SceneRoot;

    // 속성 참조는 편집하지 못하게 표시하고 블루프린트에서 읽을 수 있도록 노출한다.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Barrel|Components")
    // 기존 시각 요소의 부착 관계를 유지할 호환용 씬 컴포넌트다.
    TObjectPtr<USceneComponent> VisualRoot;

    // 속성 참조는 편집하지 못하게 표시하고 블루프린트에서 읽을 수 있도록 노출한다.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Barrel|Components")
    // 통을 표시하고 중력과 부력을 적용받는 실제 루트 물리 메시다.
    TObjectPtr<UStaticMeshComponent> BarrelMesh;

    // 공간 질의에만 사용하며 배나 캐릭터와 강체 충돌하지 않는다.
    // 속성 참조는 편집하지 못하게 표시하고 블루프린트에서 읽을 수 있도록 노출한다.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Barrel|Components")
    // 배와 캐릭터를 밀지 않고 회수 범위 질의에 사용하는 구체 컴포넌트다.
    TObjectPtr<USphereComponent> PickupSphere;

    // 속성 참조는 편집하지 못하게 표시하고 블루프린트에서 읽을 수 있도록 노출한다.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Barrel|Components")
    // 물의 부력을 계산해 통이 수면과 파도를 따르게 하는 컴포넌트다.
    TObjectPtr<UBuoyancyComponent> Buoyancy;

    // 에디터에서 편집하고 블루프린트에서 읽을 수 있게 노출하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel|Loot")
    // 수동 배치한 통의 기본 아이템 식별자를 Wheat로 설정한다.
    FName ItemID = TEXT("Wheat");

    // 에디터에서 편집하고 블루프린트에서 읽을 수 있게 노출하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel|Loot", meta = (ClampMin = "1"))
    // 회수 시 지급할 기본 아이템 수량을 10개로 설정한다.
    int32 Quantity = 10;

    // 에디터에서 편집하고 블루프린트에서 읽을 수 있게 노출하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel|Loot")
    // 기본 교역품 분류값이며 gold는 초기화와 지급 시 교역품에서 제외한다.
    bool bIsTradeGood = true;

    // 실행 중 중복 회수만 막는다. 회수한 식별자의 영구 소진 저장은 추후 생성·저장 관리자에서 처리해야 한다.
    // 저장 대상에서 제외한 실행 중 속성을 인스턴스 상세창과 블루프린트 읽기 전용으로 노출한다.
    UPROPERTY(Transient, VisibleInstanceOnly, BlueprintReadOnly, Category = "Barrel|Loot")
    // 이번 실행 중 중복 지급을 막는 상태이며 회수 여부의 영구 저장은 하지 않는다.
    bool bIsCollected = false;

    // 현재 크기에 곱하지 않고 액터의 균일 배율을 직접 지정하므로 구성 스크립트를 반복해도 배율이 누적되지 않는다.
    // 에디터에서 편집하고 블루프린트에서 읽을 수 있게 노출하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel|Size", meta = (ClampMin = "0.1", ClampMax = "10"))
    // 액터 전체에 직접 지정할 균일 배율이며 기본값은 2배다.
    float BarrelScale = 2.f;

    // 에디터에서 편집하고 블루프린트에서 읽을 수 있게 노출하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel|Buoyancy", meta = (ClampMin = "0.1", Units = "kg"))
    // 통의 물리 질량을 킬로그램 단위로 지정한다.
    float BarrelMassKg = 20.f;

    // 메시 경계로 네 푼툰을 만들며 계수 1은 정지 시 푼툰 중심이 수면에 놓이는 부력을 목표로 한다.
    // 에디터에서 편집하고 블루프린트에서 읽을 수 있게 노출하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel|Buoyancy", meta = (ClampMin = "0.1", ClampMax = "4"))
    // 정지 상태의 부력 기준에 적용할 계수이며 기본값 1을 사용한다.
    float FloatStrength = 1.f;

    // 메시 로컬 공간의 센티미터 값이며 음수로 낮추면 통은 수면에서 더 높게 뜨게 된다.
    // 에디터에서 편집하고 블루프린트에서 읽을 수 있게 노출하며 명시된 메타데이터를 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrel|Buoyancy", meta = (Units = "cm"))
    // 메시 로컬 공간에서 푼툰 중심 높이를 센티미터 단위로 보정한다.
    float PontoonHeightOffset = 0.f;

    // C++에서 한 번 지급한 후 연출을 실행하는 이벤트이며 이어서 이 액터를 제거한다.
    // 자식 블루프린트에서 연출 동작을 구현할 이벤트로 등록한다.
    UFUNCTION(BlueprintImplementableEvent, Category = "Barrel")
    // 지급 완료 후 블루프린트 연출에 회수 주체와 지급 아이템·수량을 전달한다.
    void OnCollected(AActor* Collector, FName CollectedItemID, int32 CollectedQuantity);

// 이 클래스 내부에서만 사용할 멤버를 선언한다.
private:
    // 블루프린트 구성 스크립트가 자동 생성 내용물을 덮어쓰지 못하도록 BeginPlay에서 다시 적용할 값을 보관한다.
    // 블루프린트 구성 스크립트 이후 다시 적용할 자동 생성 아이템 식별자를 보관한다.
    FName GeneratedItemID;
    // 플레이 시작 전에 복원할 자동 생성 수량을 보관한다.
    int32 GeneratedQuantity = 0;
    // 플레이 시작 전에 복원할 자동 생성 교역품 분류를 보관한다.
    bool bGeneratedTradeGood = false;

    // 수면 감지와 회수 질의에 필요한 충돌 응답을 적용하고 물리적 밀침을 막는다.
    void ConfigureCollision();
    // 크기, 메시 경계 기반 네 푼툰, 회수 범위와 질량·부력 계수를 다시 설정한다.
    void ApplySizeAndBuoyancySettings();
// 구조체 또는 클래스의 선언을 끝낸다.
};
