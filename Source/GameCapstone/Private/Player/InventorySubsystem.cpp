// 프로젝트 설정의 설명 페이지에서 저작권 고지를 작성한다.


// Player/InventorySubsystem.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Player/InventorySubsystem.h"

// 아이템 식별자에 맞는 슬롯의 수량을 늘리거나 새 슬롯을 추가하고 변경을 알린다.
void UInventorySubsystem::AddItem(FName ItemID, int32 Qty, bool bIsTradeGood)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 1. Qty가 0 이하거나 ItemID가 None이면 그냥 리턴 (방어 코드)
	// 비어 있는 아이템 식별자도 유효하지 않은 입력으로 처리한다.
	// 추가 수량이 양수가 아니거나 아이템 식별자가 없으면 지급을 거절한다.
	if (Qty <= 0 || ItemID == NAME_None)
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
		return;
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}
	// 2. Items에서 ItemID가 같은 슬롯을 찾는다
	// 아이템 식별자가 같은 기존 인벤토리 슬롯을 검색한다.
	FItemSlot* Existing = Items.FindByPredicate([ItemID](const FItemSlot& Slot)
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 현재 슬롯이 요청한 아이템인지 비교해 검색·제거 조건으로 반환한다.
		return Slot.ItemID == ItemID;
	// 람다의 본문을 닫고 이 함수를 인자로 전달하는 호출을 마친다.
	});
	// 여기서 Existing은 ItemID에 맞는 아이템의 주소를 가지고 있는 상태
	
	// 3. 찾았으면 Quantity += Qty
	// 못 찾았으면 새 FItemSlot 만들어서 Items.Add()
	// 같은 아이템 슬롯을 찾았으면 새 슬롯 대신 보유량을 늘린다.
	if (Existing != nullptr)
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// Exitsing의 수량 수정 하면 Slot의 수량도 수정
		// 찾은 인벤토리 슬롯에 요청한 수량을 더한다.
		Existing->Quantity += Qty;
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}
	// 같은 아이템 슬롯이 없으면 새 슬롯을 생성하는 경로로 들어간다.
	else if(Existing == nullptr)
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 아이템 식별자·수량·분류를 담을 새 슬롯을 준비한다.
		FItemSlot NewSlot;
		// 새 슬롯에 요청한 아이템 식별자를 설정한다.
		NewSlot.ItemID = ItemID;
		// 새 슬롯에 요청한 추가 수량을 설정한다.
		NewSlot.Quantity = Qty;
		// 새 슬롯에 호출자가 지정한 교역품 분류를 설정한다.
		NewSlot.bIsTradeGood = bIsTradeGood;
		// 구성한 새 아이템 슬롯을 전체 인벤토리에 추가한다.
		Items.Add(NewSlot);
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}

	// 4. 인벤토리 변경 이벤트를 모든 구독자에게 알린다.
	// 인벤토리 수량 바뀜 알림
	// 인벤토리 변경을 모든 구독자에게 동기적으로 알린다.
	OnInventoryChanged.Broadcast();
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 보유량을 검사한 뒤 요청 수량을 차감하고 빈 슬롯을 제거하며 변경을 알린다.
bool UInventorySubsystem::RemoveItem(FName ItemID, int32 Qty)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 차감 수량이 양수가 아니면 유효하지 않은 제거 요청으로 처리한다.
	if (Qty <= 0)
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 조건 미충족 또는 처리 실패를 호출자에게 알린다.
		return false;
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}
	// 아이템 식별자가 같은 기존 인벤토리 슬롯을 검색한다.
	FItemSlot* Existing = Items.FindByPredicate([ItemID](const FItemSlot& Slot)
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 현재 슬롯이 요청한 아이템인지 비교해 검색·제거 조건으로 반환한다.
		return Slot.ItemID == ItemID;
	// 람다의 본문을 닫고 이 함수를 인자로 전달하는 호출을 마친다.
	});
	// 대상 슬롯이 없거나 보유량이 부족하면 차감을 거절한다.
	if (!Existing || Existing->Quantity < Qty)
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 조건 미충족 또는 처리 실패를 호출자에게 알린다.
		return false;
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}
	// 앞선 조건에 해당하지 않는 경우의 대체 처리를 시작한다.
	else
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 보유량이 충분한 슬롯에서 요청한 수량을 뺀다.
		Existing->Quantity -= Qty;
		// 차감 후 수량이 남지 않은 슬롯은 목록에서 제거한다.
		if (Existing->Quantity <= 0)
		// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
		{
			// 수량이 소진된 아이템 식별자와 같은 슬롯들을 제거한다.
			Items.RemoveAll([ItemID](const FItemSlot& Slot)
			// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
			{
				// 현재 슬롯이 요청한 아이템인지 비교해 검색·제거 조건으로 반환한다.
				return Slot.ItemID == ItemID;
			// 람다의 본문을 닫고 이 함수를 인자로 전달하는 호출을 마친다.
			});
		// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
		}
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}
	// 인벤토리 수량 바뀜 알림
	// 인벤토리 변경을 모든 구독자에게 동기적으로 알린다.
	OnInventoryChanged.Broadcast();

	// 검증이나 상태 변경이 성공했음을 호출자에게 알린다.
	return true;

// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 지정 아이템의 보유 수량을 조회하고 없으면 0을 반환한다.
int32 UInventorySubsystem::GetItemCount(FName ItemID) const
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 아이템 식별자가 같은 기존 인벤토리 슬롯을 검색한다.
	const FItemSlot* Existing = Items.FindByPredicate([ItemID](const FItemSlot& Slot)
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
			// 현재 슬롯이 요청한 아이템인지 비교해 검색·제거 조건으로 반환한다.
			return Slot.ItemID == ItemID;
	// 람다의 본문을 닫고 이 함수를 인자로 전달하는 호출을 마친다.
	});

	// 슬롯이 있으면 보유 수량을, 없으면 0을 반환한다.
	return Existing ? Existing->Quantity : 0;
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 교역품으로 분류된 인벤토리 슬롯만 복사해 반환한다.
TArray<FItemSlot> UInventorySubsystem::GetTradeGoods() const
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 교역품 조건에 맞는 슬롯만 모아 새 배열로 반환한다.
	return Items.FilterByPredicate([](const FItemSlot& Slot)
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 슬롯의 교역품 여부를 필터 선택 조건으로 반환한다.
		return Slot.bIsTradeGood;
	// 람다의 본문을 닫고 이 함수를 인자로 전달하는 호출을 마친다.
	});
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 인벤토리 전체 슬롯을 수정 불가능한 참조로 반환한다.
const TArray<FItemSlot>& UInventorySubsystem::GetAllItems() const
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 전체 슬롯을 복사하지 않고 읽기 전용 참조로 반환한다.
	// 전체 슬롯 배열을 기존 객체에 대한 읽기 전용 참조로 반환한다.
	return Items;
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 저장 데이터 등에서 받은 슬롯 배열로 인벤토리를 교체하고 변경을 알린다.
void UInventorySubsystem::SetAllItems(const TArray<FItemSlot>& InItems)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 입력으로 받은 배열을 전체 인벤토리 상태에 복사한다.
	Items = InItems;
	// 인벤토리 변경을 모든 구독자에게 동기적으로 알린다.
	OnInventoryChanged.Broadcast();

// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}
