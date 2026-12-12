// 프로젝트 설정의 설명 페이지에 저작권 정보를 작성합니다.

// 같은 헤더가 여러 번 포함되어도 선언을 한 번만 읽게 합니다.
#pragma once

// CoreMinimal.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "CoreMinimal.h"
// Components/ActorComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Components/ActorComponent.h"
// 언리얼 헤더 도구가 생성한 CombatComponent 리플렉션 선언을 포함합니다.
#include "CombatComponent.generated.h"


// 아래 class GAMECAPSTONE_API UCombatComponent : public UActorComponent 형식을 언리얼 클래스 정보에 등록합니다.
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
// 함선 내구도와 거리별 명중률을 관리하는 전투 컴포넌트 클래스를 선언합니다.
class GAMECAPSTONE_API UCombatComponent : public UActorComponent
// 시작 블록: 함선 내구도와 거리별 명중률을 관리하는 전투 컴포넌트 클래스를 선언합니다.
{
	// 현재 클래스의 리플렉션과 생성에 필요한 언리얼 생성 코드를 삽입합니다.
	GENERATED_BODY()

// 외부 호출부가 사용할 함수와 상태의 공개 범위를 시작합니다.
public:
	// 전투 컴포넌트의 기본 틱 설정을 초기화합니다.
	UCombatComponent();

// 파생 클래스에서 사용할 구성 요소와 내부 처리의 보호 범위를 시작합니다.
protected:
	// 게임 시작 시 초기화하는 함수입니다.
	virtual void BeginPlay() override;

// 외부 호출부가 사용할 함수와 상태의 공개 범위를 시작합니다.
public:
	// 매 프레임 호출되는 갱신 함수입니다.
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// 함선의 현재 내구도를 편집기와 블루프린트에 읽기용으로 노출합니다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	// 함선의 현재 내구도를 계산해 보관합니다.
	float CurrentHealth = 600.f;

	// 함선의 최대 내구도를 편집기와 블루프린트에 읽기용으로 노출합니다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	// 함선의 최대 내구도를 계산해 보관합니다.
	float MaxHealth = 600.f;


	// 받은 피해량을 내구도에 반영하는 처리를 블루프린트 호출 노드로 노출합니다.
	UFUNCTION(BlueprintCallable, Category = "Combat")
	// 받은 피해량을 내구도에 반영하는 처리 함수를 선언합니다.
	void ApplyDamage(float Amount);

    // 살아 있는 함선의 체력을 최대 체력까지 회복하는 처리를 블루프린트에도 공개합니다.
    UFUNCTION(BlueprintCallable, Category = "Combat")
    // 사망·비정상·0 이하 요청은 무시하고 실제 회복한 양을 반환하며 사망한 함선을 되살리지 않습니다.
    float Heal(float Amount);

    // 체력 소진 여부를 블루프린트에서도 읽을 수 있게 합니다.
    UFUNCTION(BlueprintPure, Category = "Combat")
    // 최초 체력 소진 이후에는 계속 참을 반환합니다.
    bool IsDead() const { return bIsDead; }

    // 블루프린트 파괴 이벤트보다 먼저 필수 정지 처리를 알리는 네이티브 델리게이트입니다.
    FSimpleMulticastDelegate OnDeath;

	// 목표까지의 미터 단위 거리로 기본 명중률을 계산하는 처리를 블루프린트의 순수 조회 노드로 노출합니다.
	UFUNCTION(BlueprintPure, Category = "Combat")
	// 목표까지의 미터 단위 거리로 기본 명중률을 계산하는 처리 함수를 선언합니다.
	float CalculateHitChance(float Distance) const;

	// 전투 레벨로 최대 20의 명중률 보너스를 구하는 처리를 블루프린트의 순수 조회 노드로 노출합니다.
	UFUNCTION(BlueprintPure, Category = "Combat")
	// 전투 레벨로 최대 20의 명중률 보너스를 구하는 처리 함수를 선언합니다.
	float GetAccuracyBonus(int32 CombatLevel) const;



// 외부에서 사망 잠금을 되돌리지 못하도록 비공개 상태를 둡니다.
private:
    // 실행 중 사망 상태이며 에셋이나 저장 데이터로 직렬화하지 않습니다.
    UPROPERTY(Transient)
    // 사망 알림 전에 잠가 반복 피해와 재진입으로 인한 중복 알림을 막습니다.
    bool bIsDead = false;

// 종료 블록: 함선 내구도와 거리별 명중률을 관리하는 전투 컴포넌트 클래스를 선언합니다.
};
