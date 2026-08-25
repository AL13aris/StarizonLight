// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/InventorySubsystem.h"

void UInventorySubsystem::AddItem(FName ItemID, int32 Qty, bool bIsTradeGood)
{
	// 1. Qty가 0 이하거나 ItemID가 None이면 그냥 리턴 (방어 코드)
	if (Qty <= 0 || ItemID == NAME_None) //ItemID.IsNone
	{
		return;
	}
	// 2. Items에서 ItemID가 같은 슬롯을 찾는다
	FItemSlot* Existing = Items.FindByPredicate([ItemID](const FItemSlot& Slot)
	{
		return Slot.ItemID == ItemID;
	});
	//여기서 Existing은 ItemID에 맞는 아이템의 주소를 가지고 있는 상태
	
	// 3. 찾았으면 Quantity += Qty
	//    못 찾았으면 새 FItemSlot 만들어서 Items.Add()
	if (Existing != nullptr)
	{
		//Exitsing의 수량 수정 하면 Slot의 수량도 수정
		Existing->Quantity += Qty;
	}
	else if(Existing == nullptr)
	{
		FItemSlot NewSlot;
		NewSlot.ItemID = ItemID;
		NewSlot.Quantity = Qty;
		NewSlot.bIsTradeGood = bIsTradeGood;
		Items.Add(NewSlot);
	}

	// 4. OnInventoryChanged.Broadcast()
	//인벤토리 수량 바뀜 알림
	OnInventoryChanged.Broadcast();
}

bool UInventorySubsystem::RemoveItem(FName ItemID, int32 Qty)
{
	if (Qty <= 0)
	{
		return false;
	}
	FItemSlot* Existing = Items.FindByPredicate([ItemID](const FItemSlot& Slot)
	{
		return Slot.ItemID == ItemID;
	});
	if (!Existing || Existing->Quantity < Qty)
	{
		return false;
	}
	else
	{
		Existing->Quantity -= Qty;
		if (Existing->Quantity <= 0)
		{
			Items.RemoveAll([ItemID](const FItemSlot& Slot)
			{
				return Slot.ItemID == ItemID;
			});
		}
	}
	//인벤토리 수량 바뀜 알림
	OnInventoryChanged.Broadcast();

	return true;

}

int32 UInventorySubsystem::GetItemCount(FName ItemID) const
{
	const FItemSlot* Existing = Items.FindByPredicate([ItemID](const FItemSlot& Slot)
	{
			return Slot.ItemID == ItemID;
	});

	return Existing ? Existing->Quantity : 0;
}

TArray<FItemSlot> UInventorySubsystem::GetTradeGoods() const
{
	return Items.FilterByPredicate([](const FItemSlot& Slot)
	{
		return Slot.bIsTradeGood;
	});
}

const TArray<FItemSlot>& UInventorySubsystem::GetAllItems() const
{
	// TODO: 여기에 return 문을 삽입합니다.
	return Items;
}

void UInventorySubsystem::SetAllItems(const TArray<FItemSlot>& InItems)
{
	Items = InItems;
	OnInventoryChanged.Broadcast();

}
