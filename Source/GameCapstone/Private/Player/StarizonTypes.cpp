// 프로젝트 설정의 설명 페이지에서 저작권 고지를 작성한다.


// Player/StarizonTypes.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Player/StarizonTypes.h"

// 경과 일수의 생산량을 재고에 더하고 품목별 최대 재고로 제한한다.
void FMerchantInventory::RefillOnArrival(int32 DaysElapsed, const TMap<FName, int32>& BaseProductionLookup, const TMap<FName, int32>& MaxStockLookup)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
	// 상인 재고 맵의 각 품목을 수정 가능한 참조로 순회한다.
	for (auto& Pair : ItemStock)
	// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
	{
		// 현재 재고 항목의 키에서 아이템 식별자를 가져온다.
		FName ItemID = Pair.Key;
		// 현재 재고 수량을 직접 갱신할 수 있도록 값의 참조를 가져온다.
		int32& Quantity = Pair.Value;

		// 현재 품목의 일일 기본 생산량을 조회한다.
		const int32* Found = BaseProductionLookup.Find(ItemID);
		// 생산량 정보가 있으면 사용하고 없으면 생산량을 0으로 처리한다.
		int32 BaseProduction = Found ? *Found : 0;

		// 일일 생산량에 경과 일수를 곱해 현재 재고에 더한다.
		Quantity += BaseProduction * DaysElapsed;

		// 현재 품목의 최대 재고 설정을 조회한다.
		const int32* FoundMaxStock = MaxStockLookup.Find(ItemID);
		// 최대 재고 설정이 있는 품목에만 재고 상한을 적용한다.
		if (FoundMaxStock)
		// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
		{
			// 생산 후 수량이 품목의 최대 재고를 넘지 않도록 제한한다.
			Quantity = FMath::Min(Quantity, *FoundMaxStock);
		// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
		}
	// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
	}
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}
