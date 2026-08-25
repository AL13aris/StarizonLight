// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/StarizonTypes.h"

void FMerchantInventory::RefillOnArrival(int32 DaysElapsed, const TMap<FName, int32>& BaseProductionLookup, const TMap<FName, int32>& MaxStockLookup)
{
	for (auto& Pair : ItemStock)
	{
		FName ItemID = Pair.Key;
		int32& Quantity = Pair.Value;

		const int32* Found = BaseProductionLookup.Find(ItemID);
		int32 BaseProduction = Found ? *Found : 0;

		Quantity += BaseProduction * DaysElapsed;

		const int32* FoundMaxStock = MaxStockLookup.Find(ItemID);
		if (FoundMaxStock)
		{
			Quantity = FMath::Min(Quantity, *FoundMaxStock);
		}
	}
}
