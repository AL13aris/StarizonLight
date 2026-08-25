// Fill out your copyright notice in the Description page of Project Settings.


#include "SystemManager/StarizonGameInstance.h"
#include "SystemManager/WorldTimeSubsystem.h"
#include "SystemManager/SaveGameStarizon.h" //세이브 시스템
#include "Player/InventorySubsystem.h"
#include "Kismet/GameplayStatics.h"

const FString UStarizonGameInstance::SaveSlotName = TEXT("StarizonAutoSave");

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
