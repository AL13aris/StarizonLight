// 프로젝트 설정의 설명 페이지에서 저작권 고지를 작성한다.

// 이 헤더의 중복 포함을 막는다.
#pragma once

// CoreMinimal.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "CoreMinimal.h"
// Subsystems/GameInstanceSubsystem.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Subsystems/GameInstanceSubsystem.h"
// Player/StarizonTypes.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Player/StarizonTypes.h"
// 언리얼 헤더 도구의 자동 생성 코드를 포함하며 헤더 포함 목록의 마지막에 둔다.
#include "InventorySubsystem.generated.h"

// 인벤토리 변경을 여러 구독자에게 알릴 동적 이벤트 형식을 선언한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryChanged);

// 이 클래스를 언리얼 리플렉션 시스템에 등록한다.
UCLASS()
// 게임 인스턴스 수명 동안 인벤토리를 관리하는 서브시스템을 정의한다.
class GAMECAPSTONE_API UInventorySubsystem : public UGameInstanceSubsystem
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 언리얼 리플렉션과 객체 등록에 필요한 자동 생성 코드를 삽입한다.
	GENERATED_BODY()

// 외부에서도 접근할 수 있는 멤버의 선언 영역이다.
public:

	// 블루프린트 실행 핀으로 호출할 수 있는 함수로 등록한다.
	UFUNCTION(BlueprintCallable)
	// 아이템 식별자에 맞는 슬롯의 수량을 늘리거나 새 슬롯을 추가하고 변경을 알린다.
	void AddItem(FName ItemID, int32 Qty, bool bIsTradeGood =true);

	// 블루프린트 실행 핀으로 호출할 수 있는 함수로 등록한다.
	UFUNCTION(BlueprintCallable)
	// 보유량을 검사한 뒤 요청 수량을 차감하고 빈 슬롯을 제거하며 변경을 알린다.
	bool RemoveItem(FName ItemID, int32 Qty);

	// 실행 핀 없이 값을 조회할 수 있는 블루프린트 순수 함수로 등록한다.
	UFUNCTION(BlueprintPure)
	// 지정 아이템의 보유 수량을 조회하고 없으면 0을 반환한다.
	int32 GetItemCount(FName ItemID) const;

	// 실행 핀 없이 값을 조회할 수 있는 블루프린트 순수 함수로 등록한다.
	UFUNCTION(BlueprintPure)
	// 교역품으로 분류된 인벤토리 슬롯만 복사해 반환한다.
	TArray<FItemSlot> GetTradeGoods() const;

	// 앞쪽 const 반환값 수정 불가, 뒤쪽 const 이 함수는 수정 안한다
	// 실행 핀 없이 값을 조회할 수 있는 블루프린트 순수 함수로 등록한다.
	UFUNCTION(BlueprintPure)
	// 인벤토리 전체 슬롯을 수정 불가능한 참조로 반환한다.
	const TArray<FItemSlot>& GetAllItems() const;

	// 블루프린트 실행 핀으로 호출할 수 있는 함수로 등록한다.
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	// 저장 데이터 등에서 받은 슬롯 배열로 인벤토리를 교체하고 변경을 알린다.
	void SetAllItems(const TArray<FItemSlot>& InItems);


	// 블루프린트에서 이벤트 수신 함수를 연결할 수 있도록 노출한다.
	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	// 인벤토리 변경을 UI와 자동 저장 등의 구독자에게 알리는 이벤트를 보관한다.
	FOnInventoryChanged OnInventoryChanged;

// 이 클래스 내부에서만 접근할 멤버의 선언 영역이다.
private:

	// 언리얼이 이 멤버의 참조와 직렬화를 관리하도록 속성으로 등록한다.
	UPROPERTY()
	// 아이템 식별자·수량·교역품 분류를 가진 전체 슬롯을 보관한다.
	TArray<FItemSlot> Items;

	
// 구조체·클래스 또는 초기화 목록의 정의를 마친다.
};
