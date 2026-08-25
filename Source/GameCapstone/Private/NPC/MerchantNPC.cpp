// Fill out your copyright notice in the Description page of Project Settings.


#include "NPC/MerchantNPC.h"
#include "SystemManager/StarizonGameInstance.h"
#include "LLM/LlamaClientSubsystem.h"

TArray<FItemSlot> AMerchantNPC::GetInventorySnapshot() const
{
    TArray<FItemSlot> Result;
    

    for (const auto& Pair : Inventory.ItemStock)
    {
        FItemSlot NewSlot;
        NewSlot.ItemID = Pair.Key;
        NewSlot.Quantity = Pair.Value;
        NewSlot.bIsTradeGood = true;
        Result.Add(NewSlot);
    }

    return Result;
}

void AMerchantNPC::OnInteract_Implementation(AActor* InstigatorActor)
{
    Super::OnInteract_Implementation(InstigatorActor);

    IQuestGiver::Execute_RequestNewQuest(this);

}

FQuestData AMerchantNPC::GetCurrentQuest_Implementation()
{
    UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    if (!GI)
    {
        return FQuestData{};
    }

    for (const FQuestData& Quest : GI->GetActiveQuests())
    {
        if (Quest.GiverMerchantID == MerchantID)
        {
            return Quest;
        }
    }

    return FQuestData();
}

void AMerchantNPC::RequestNewQuest_Implementation()
{
    UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    if (!GI)
    {
        return;
    }

    if (GI->HasAcceptedQuestFrom(MerchantID))
    {
        return;
    }

    ULlamaClientSubsystem* LlamaSubsystem = GI->GetSubsystem<ULlamaClientSubsystem>();
    if (!LlamaSubsystem)
    {
        return;
    }

    TArray<FItemSlot> Snapshot = GetInventorySnapshot();
    TMap<FName, int32> EmptyMaxStockLookup;

    LlamaSubsystem->RequestQuest(MerchantID, Snapshot, EmptyMaxStockLookup, PersonalityTag,
        [GI](bool bSuccess, const FQuestData& Quest)
        {
            if (bSuccess && GI)
            {
                GI->AcceptQuest(Quest);
            }
        });
}
