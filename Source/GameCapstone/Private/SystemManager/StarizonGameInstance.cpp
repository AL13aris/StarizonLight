// Fill out your copyright notice in the Description page of Project Settings.


#include "SystemManager/StarizonGameInstance.h"
#include "SystemManager/WorldTimeSubsystem.h"
#include "SystemManager/SaveGameStarizon.h" //세이브 시스템
#include "Player/InventorySubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/DataTable.h"

const FString UStarizonGameInstance::SaveSlotName = TEXT("StarizonAutoSave");

// 6.4 교역품 DataTable 경로. 에디터에서 임포트한 실제 경로와 다르면 여기를 수정.
const TCHAR* UStarizonGameInstance::TradeGoodTablePath = TEXT("/Game/_Main/06_Data/DT_TradeGoods.DT_TradeGoods");

void UStarizonGameInstance::Init()
{
	Super::Init();

	TradeGoodTable = LoadObject<UDataTable>(nullptr, TradeGoodTablePath);
	if (TradeGoodTable)
	{
		UE_LOG(LogTemp, Log, TEXT("StarizonGameInstance: 교역품 데이터 %d행 로드 (%s)"),
			TradeGoodTable->GetRowMap().Num(), TradeGoodTablePath);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("StarizonGameInstance: 교역품 DataTable을 찾을 수 없음 (%s). 기본값(MaxStock 50 / BasePrice 10)으로 동작."), TradeGoodTablePath);
	}
}

const FTradeGoodData* UStarizonGameInstance::FindTradeGood(FName ItemID) const
{
	if (!TradeGoodTable)
	{
		return nullptr;
	}
	return TradeGoodTable->FindRow<FTradeGoodData>(ItemID, TEXT("FindTradeGood"), /*bWarnIfMissing=*/false);
}

int32 UStarizonGameInstance::GetItemMaxStock(FName ItemID) const
{
	const FTradeGoodData* Row = FindTradeGood(ItemID);
	return (Row && Row->MaxStock > 0) ? Row->MaxStock : 50;
}

int32 UStarizonGameInstance::GetItemBasePrice(FName ItemID) const
{
	const FTradeGoodData* Row = FindTradeGood(ItemID);
	return (Row && Row->BasePrice > 0) ? Row->BasePrice : 10;
}

FString UStarizonGameInstance::GetItemDisplayName(FName ItemID) const
{
	const FTradeGoodData* Row = FindTradeGood(ItemID);
	return (Row && !Row->DisplayName.IsEmpty()) ? Row->DisplayName : ItemID.ToString();
}

void UStarizonGameInstance::GetTradeLookupMaps(TMap<FName, int32>& OutBaseProduction, TMap<FName, int32>& OutMaxStock) const
{
	OutBaseProduction.Reset();
	OutMaxStock.Reset();
	if (!TradeGoodTable)
	{
		return;
	}
	for (const TPair<FName, uint8*>& Pair : TradeGoodTable->GetRowMap())
	{
		const FTradeGoodData* Row = reinterpret_cast<const FTradeGoodData*>(Pair.Value);
		if (!Row) continue;
		OutBaseProduction.Add(Pair.Key, Row->BaseProduction);
		OutMaxStock.Add(Pair.Key, Row->MaxStock);
	}
}

void UStarizonGameInstance::AddMerchantExp(int32 Amount)
{
	if (Amount <= 0) return;
	const int32 OldLevel = MerchantLevel;
	ApplyExp(MerchantLevel, MerchantExp, Amount);
	if (MerchantLevel != OldLevel)
	{
		OnPlayerLevelChanged.Broadcast();
	}
}

void UStarizonGameInstance::AddCombatExp(int32 Amount)
{
	if (Amount <= 0) return;
	const int32 OldLevel = CombatLevel;
	ApplyExp(CombatLevel, CombatExp, Amount);
	if (CombatLevel != OldLevel)
	{
		OnPlayerLevelChanged.Broadcast();
	}
}

void UStarizonGameInstance::SetLastPort(FName PortID)
{
	LastPortID = PortID;
	// 자동저장 트리거: 입항 이벤트에 저장 결합 (기획서 6.7 노트 — "한 줄만 추가")
	SaveToSlot();

}
// === 세이브 / 로드 === 
void UStarizonGameInstance::SaveToSlot()
{
	
	USaveGameStarizon* SaveObj = Cast<USaveGameStarizon>(
		UGameplayStatics::CreateSaveGameObject(USaveGameStarizon::StaticClass()));
	if (!SaveObj) return;

	if (UWorldTimeSubsystem* Time = GetSubsystem<UWorldTimeSubsystem>())
	{
		SaveObj->CurrentGameDay = Time->GetCurrentDay();
	}
	SaveObj->MerchantLevel = MerchantLevel;
	SaveObj->MerchantExp = MerchantExp;
	SaveObj->CombatLevel = CombatLevel;
	SaveObj->CombatExp = CombatExp;
	SaveObj->LastPortID = LastPortID;

	// [TODO] UInventorySubsystem 완성 후: SaveObj->Inventory = Inv->GetAllItems();
	// [TODO] FQuestData 완성 후: SaveObj->ActiveQuests = ActiveQuests;
	if (UInventorySubsystem* Inv = GetSubsystem<UInventorySubsystem>())
	{
		SaveObj->Inventory = Inv->GetAllItems();
	}
	SaveObj->ActiveQuests = ActiveQuests;

	UGameplayStatics::SaveGameToSlot(SaveObj, SaveSlotName, /*UserIndex=*/0);
}

bool UStarizonGameInstance::LoadFromSlot()
{
	USaveGameStarizon* SaveObj = Cast<USaveGameStarizon>(
		UGameplayStatics::LoadGameFromSlot(SaveSlotName, /*UserIndex=*/0));
	if (!SaveObj) return false;
	if (UWorldTimeSubsystem* Time = GetSubsystem<UWorldTimeSubsystem>())
	{
		Time->SetCurrentDay(SaveObj->CurrentGameDay);

	}
	MerchantLevel = SaveObj->MerchantLevel;
	MerchantExp = SaveObj->MerchantExp;
	CombatLevel = SaveObj->CombatLevel;
	CombatExp = SaveObj->CombatExp;
	LastPortID = SaveObj->LastPortID;
	// [TODO] 인벤토리/퀘스트 복원 추가 예정
	if (UInventorySubsystem* Inv = GetSubsystem<UInventorySubsystem>())
	{
		Inv->SetAllItems(SaveObj->Inventory);
	}
	ActiveQuests = SaveObj->ActiveQuests;

	OnPlayerLevelChanged.Broadcast();
	return true;
}

bool UStarizonGameInstance::DoesSaveExist() const
{
	return UGameplayStatics::DoesSaveGameExist(SaveSlotName, /*UserIndex=*/0);
}

void UStarizonGameInstance::ResetSaveData()
{
	UGameplayStatics::DeleteGameInSlot(SaveSlotName, /*UserIndex=*/0);
}

void UStarizonGameInstance::ApplyExp(int32& Level, int32 Exp, int32 Amount)
{
	Exp += Amount;
	//레벨업 임계치
	while (Exp >= 100 * Level)
	{
		Exp -= 100 * Level;
		++Level;
	}
}
void UStarizonGameInstance::AcceptQuest(const FQuestData& Quest)
{
	FQuestData AcceptedQuest = Quest;  // 복사
	AcceptedQuest.QuestState = EQuestState::Accepted;  // 상태 변경
	ActiveQuests.Add(AcceptedQuest);
}

bool UStarizonGameInstance::TryCompleteQuest(FName MerchantID, FQuestData& OutCompletedQuest, FString& OutFailReason)
{
	OutCompletedQuest = FQuestData{};

	UInventorySubsystem* Inv = GetSubsystem<UInventorySubsystem>();
	if (!Inv)
	{
		OutFailReason = TEXT("인벤토리 시스템을 찾을 수 없습니다.");
		return false;
	}

	for (int32 i = 0; i < ActiveQuests.Num(); ++i)
	{
		FQuestData& Quest = ActiveQuests[i];
		if (Quest.GiverMerchantID != MerchantID || Quest.QuestState != EQuestState::Accepted)
		{
			continue;
		}

		// 거래 대금 — RewardItems의 gold 합계. Fetch는 플레이어가 받을 판매대금, Sell은 플레이어가 낼 구매대금.
		int32 GoldValue = 0;
		for (const FItemSlot& R : Quest.RewardItems)
		{
			if (R.ItemID == TEXT("gold")) { GoldValue += R.Quantity; }
		}

		if (Quest.QuestType == EQuestType::Fetch)
		{
			// 조달: 플레이어 → 상인 판매. 플레이어가 TargetItemID를 TargetAmount 이상 보유해야 함.
			const int32 Held = Inv->GetItemCount(Quest.TargetItemID);
			if (Held < Quest.TargetAmount)
			{
				OutFailReason = FString::Printf(TEXT("%s 이(가) %d개 더 필요합니다. (현재 %d개)"),
					*Quest.TargetItemID.ToString(), Quest.TargetAmount - Held, Held);
				return false;
			}
			Inv->RemoveItem(Quest.TargetItemID, Quest.TargetAmount); // 위에서 보유량 확인했으므로 항상 성공
			Inv->AddItem(TEXT("gold"), GoldValue, /*bIsTradeGood=*/false);
			UE_LOG(LogTemp, Log, TEXT("[퀘스트 완료/조달] %s x%d 납품 → 골드 %d 수령 / 상인레벨 %d"),
				*Quest.TargetItemID.ToString(), Quest.TargetAmount, GoldValue, GetMerchantLevel());
		}
		else
		{
			// 처분: 상인 → 플레이어 판매. 플레이어가 구매대금(골드)을 보유해야 함.
			const int32 HeldGold = Inv->GetItemCount(TEXT("gold"));
			if (HeldGold < GoldValue)
			{
				OutFailReason = FString::Printf(TEXT("골드가 %d 더 필요합니다. (현재 %d)"),
					GoldValue - HeldGold, HeldGold);
				return false;
			}
			Inv->RemoveItem(TEXT("gold"), GoldValue);
			Inv->AddItem(Quest.TargetItemID, Quest.TargetAmount, /*bIsTradeGood=*/true);
			UE_LOG(LogTemp, Log, TEXT("[퀘스트 완료/처분] 골드 %d 지불 → %s x%d 구매 / 상인레벨 %d"),
				GoldValue, *Quest.TargetItemID.ToString(), Quest.TargetAmount, GetMerchantLevel());
		}

		// 거래 경험치 (기획서 3.3) — [TODO] 실제 공식 확정 전 임시로 요구 수량 기반
		AddMerchantExp(Quest.TargetAmount);

		// 상태 전환 후 활성 목록에서 제거 (완료 퀘스트가 계속 쌓이지 않게)
		Quest.QuestState = EQuestState::Completed;
		OutCompletedQuest = Quest; // 제거 전에 사본 확보 (상인 재고 갱신용)
		ActiveQuests.RemoveAt(i);

		SaveToSlot();
		return true;
	}

	OutFailReason = TEXT("이 상인에게 수락한 퀘스트가 없습니다.");
	return false;
}

bool UStarizonGameInstance::HasAcceptedQuestFrom(FName MerchantID) const
{
	
	// 여기서 조건 확인:
	// Quest.GiverMerchantID가 파라미터 MerchantID와 같고
	for (const FQuestData & Quest : ActiveQuests)
	{
		if (Quest.GiverMerchantID == MerchantID && Quest.QuestState == EQuestState::Accepted)
		{
			return true;
		}
	}

	return false;
	// Quest.QuestState가 EQuestState::Accepted인가?
	// 둘 다 맞으면 true 반환
	

	// 다 돌아도 못 찾았으면 false
}
