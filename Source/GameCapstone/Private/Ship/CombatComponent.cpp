// 프로젝트 설정의 설명 페이지에 저작권 정보를 작성합니다.


// Ship/CombatComponent.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Ship/CombatComponent.h"
// Ship/Damageable.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "Ship/Damageable.h"
// 소유 액터의 유효성과 파괴 진행 상태를 확인할 선언을 포함합니다.
#include "GameFramework/Actor.h"

// 전투 컴포넌트의 기본 틱 설정을 초기화합니다.
UCombatComponent::UCombatComponent()
// 시작 블록: 함선 내구도와 거리별 명중률을 관리하는 전투 컴포넌트의 생성자를 정의합니다.
{
	// 컴포넌트가 시작 시 초기화되고 매 프레임 갱신되도록 설정합니다.
	// 필요 없는 경우 해당 기능을 꺼서 갱신 비용을 줄일 수 있습니다.
	PrimaryComponentTick.bCanEverTick = true;

// 추가 동작은 아직 구현하지 않은 자리입니다.
// 종료 블록: 함선 내구도와 거리별 명중률을 관리하는 전투 컴포넌트의 생성자를 정의합니다.
}


// 게임 시작 시 초기화하는 함수입니다.
void UCombatComponent::BeginPlay()
// 시작 블록: 게임 시작 시 구성 요소와 초기 상태를 준비하는 처리 함수를 정의합니다.
{
	// 부모 클래스의 게임 시작 시 구성 요소와 초기 상태를 준비하는 처리를 먼저 수행합니다.
	Super::BeginPlay();

// 추가 동작은 아직 구현하지 않은 자리입니다.

// 종료 블록: 게임 시작 시 구성 요소와 초기 상태를 준비하는 처리 함수를 정의합니다.
}


// 매 프레임 호출되는 갱신 함수입니다.
void UCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
// 시작 블록: 프레임마다 전투 컴포넌트의 부모 갱신을 수행하는 처리 함수를 정의합니다.
{
	// 부모 클래스의 프레임마다 전투 컴포넌트의 부모 갱신을 수행하는 처리를 먼저 수행합니다.
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

// 추가 동작은 아직 구현하지 않은 자리입니다.
// 종료 블록: 프레임마다 전투 컴포넌트의 부모 갱신을 수행하는 처리 함수를 정의합니다.
}

// 살아 있는 함선의 체력을 회복하는 처리 함수를 정의합니다.
float UCombatComponent::Heal(float Amount)
// 생존 중일 때만 최대 체력 범위 안에서 회복합니다.
{
    // 사망 후 회복, 비정상 숫자, 0 이하 회복 요청을 거부합니다.
    if (bIsDead || !FMath::IsFinite(Amount) || Amount <= 0.f)
    // 무효한 회복 요청을 처리합니다.
    {
        // 체력을 바꾸지 않았음을 0으로 알립니다.
        return 0.f;
    // 무효한 요청 처리를 마칩니다.
    }
    // 회복 전 체력을 기록합니다.
    const float Before = CurrentHealth;
    // 최대 체력을 넘지 않게 회복합니다.
    CurrentHealth = FMath::Min(CurrentHealth + Amount, MaxHealth);
    // 실제 회복량을 0 이상으로 반환합니다.
    return FMath::Max(CurrentHealth - Before, 0.f);
// 회복 처리를 마칩니다.
}

// 받은 피해량을 내구도에 반영하는 처리 함수를 정의합니다.
void UCombatComponent::ApplyDamage(float Amount)
// 유효한 피해만 적용하고 최초 체력 소진을 한 번 알립니다.
{
    // 사망 후 피해, 음수 회복, 무한대와 비정상 숫자를 거부합니다.
    if (bIsDead || !FMath::IsFinite(Amount) || Amount <= 0.f)
    // 무효한 피해 요청을 처리합니다.
    {
        // 체력과 파괴 알림을 변경하지 않습니다.
        return;
    // 무효한 요청 처리를 마칩니다.
    }

    // 과도한 피해도 체력을 0 아래로 내리지 못하게 합니다.
    CurrentHealth = FMath::Max(CurrentHealth - Amount, 0.f);
    // 아직 내구도가 남아 있으면 사망 경로를 실행하지 않습니다.
    if (CurrentHealth > 0.f)
    // 생존한 경우를 처리합니다.
    {
        // 다음 피해를 기다립니다.
        return;
    // 생존 처리를 마칩니다.
    }

    // 콜백에서 다시 피해가 들어와도 파괴 알림이 반복되지 않도록 먼저 잠급니다.
    bIsDead = true;
    // 블루프린트가 부모를 호출하지 않아도 함선의 필수 정지가 먼저 실행됩니다.
    OnDeath.Broadcast();
    // 정지 콜백에서 소유자가 제거되었을 수 있으므로 다시 조회합니다.
    AActor* OwnerActor = GetOwner();
    // 아직 살아 있는 소유 액터의 파괴 연출 이벤트만 호출합니다.
    if (IsValid(OwnerActor) && !OwnerActor->IsActorBeingDestroyed() && OwnerActor->Implements<UDamageable>())
    // 인터페이스를 지원하는 유효한 소유자를 처리합니다.
    {
        // 기존 블루프린트 또는 네이티브 파괴 이벤트를 정확히 한 번 전달합니다.
        IDamageable::Execute_OnDestroyed(OwnerActor);
    // 소유 액터의 파괴 알림을 마칩니다.
    }
// 함수 처리를 마칩니다.
}

// 목표까지의 미터 단위 거리로 기본 명중률을 계산하는 처리 함수를 정의합니다.
float UCombatComponent::CalculateHitChance(float Distance) const
// 시작 블록: 목표까지의 미터 단위 거리로 기본 명중률을 계산하는 처리 함수를 정의합니다.
{
	// Distance는 미터 단위(호출부에서 cm → m 변환해서 넘김).
	// 함선 교전 사거리(MaxCannonRange 기준 최대 400m)에 맞춘 선형 감쇠:
	// 근거리(~50m) 87% 근방 → 중거리(200m) 65% → 원거리(400m) 35%, 그 밑은 15% 바닥.
	// [2026-09-13] 기존 "90 - 0.25×Distance"는 200m에서 이미 바닥(40%)까지 떨어지던 문제 수정.
	// 김하선/기획 3.x 수치 확정되면 계수(95 / 0.15) · 바닥(15) 교체.
	float HitChance = 95.f - (0.15f * Distance);
	// 먼 거리에서도 기본 명중률이 15 아래로 내려가지 않게 합니다.
	HitChance = FMath::Max(HitChance, 15.f);

	// 거리 감쇠와 최소값 제한을 적용한 명중률을 반환합니다.
	return HitChance;
// 종료 블록: 목표까지의 미터 단위 거리로 기본 명중률을 계산하는 처리 함수를 정의합니다.
}

// 전투 레벨로 최대 20의 명중률 보너스를 구하는 처리 함수를 정의합니다.
float UCombatComponent::GetAccuracyBonus(int32 CombatLevel) const
// 시작 블록: 전투 레벨로 최대 20의 명중률 보너스를 구하는 처리 함수를 정의합니다.
{
	// 전투 레벨에서 계산한 명중률 보너스를 계산해 보관합니다.
	float BonusLevel = CombatLevel * 1;

	// 전투 레벨에 따른 명중률 보너스를 최대 20으로 제한합니다.
	BonusLevel = FMath::Min(BonusLevel, 20.f);


	// 상한을 적용한 전투 레벨 명중률 보너스를 반환합니다.
	return BonusLevel;
// 종료 블록: 전투 레벨로 최대 20의 명중률 보너스를 구하는 처리 함수를 정의합니다.
}

