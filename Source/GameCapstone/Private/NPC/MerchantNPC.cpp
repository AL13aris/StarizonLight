// Fill out your copyright notice in the Description page of Project Settings.


#include "NPC/MerchantNPC.h"
#include "SystemManager/StarizonGameInstance.h"
#include "SystemManager/WorldTimeSubsystem.h"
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

    // 이미 이 상인에게 수락한 퀘스트가 있으면 → 새 퀘스트를 뽑지 않고 완료 여부를 점검
    if (GI->HasAcceptedQuestFrom(MerchantID))
    {
        CheckQuestExpiry();
        return;
    }

    // LLM 응답을 기다리는 중이면 중복 요청 무시 (비동기 응답 전에 재대화하면 퀘스트가 중복 수락됨)
    if (bQuestRequestInProgress)
    {
        UE_LOG(LogTemp, Verbose, TEXT("[%s] 퀘스트 요청 처리 중 — 재요청 무시"), *MerchantID.ToString());
        return;
    }

    ULlamaClientSubsystem* LlamaSubsystem = GI->GetSubsystem<ULlamaClientSubsystem>();
    if (!LlamaSubsystem)
    {
        return;
    }

    TArray<FItemSlot> Snapshot = GetInventorySnapshot();
    bQuestRequestInProgress = true;
    TWeakObjectPtr<AMerchantNPC> WeakThis(this);

    LlamaSubsystem->RequestQuest(MerchantID, Snapshot, PersonalityTag,
        [GI, WeakThis](bool bSuccess, const FQuestData& Quest)
        {
            if (AMerchantNPC* Self = WeakThis.Get())
            {
                Self->bQuestRequestInProgress = false;
            }

            if (bSuccess && GI)
            {
                GI->AcceptQuest(Quest);

                int32 Gold = 0;
                for (const FItemSlot& R : Quest.RewardItems)
                {
                    if (R.ItemID == TEXT("gold")) { Gold += R.Quantity; }
                }
                const bool bFetch = (Quest.QuestType == EQuestType::Fetch);
                UE_LOG(LogTemp, Log, TEXT("[퀘스트 수락] \"%s\" | 종류=%s | 대상=%s(%s) x%d | %s 골드=%d"),
                    *Quest.QuestText,
                    bFetch ? TEXT("조달(Fetch)") : TEXT("처분(Sell)"),
                    *Quest.TargetItemID.ToString(), *GI->GetItemDisplayName(Quest.TargetItemID), Quest.TargetAmount,
                    bFetch ? TEXT("보상") : TEXT("비용"), Gold);
            }
            else
            {
                UE_LOG(LogTemp, Warning, TEXT("[퀘스트 없음] 재고가 안정적이라 이 상인은 지금 줄 퀘스트가 없음"));
            }
        });
}

void AMerchantNPC::CheckQuestExpiry()
{
    UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    if (!GI)
    {
        return;
    }

    FQuestData Completed;
    FString FailReason;
    if (GI->TryCompleteQuest(MerchantID, Completed, FailReason))
    {
        // 완료된 퀘스트 종류에 따라 상인 재고 갱신 (완료 후에도 같은 상황이 유지되면 같은 퀘스트가 무한 반복되므로)
        {
            int32& Stock = Inventory.ItemStock.FindOrAdd(Completed.TargetItemID);
            if (Completed.QuestType == EQuestType::Fetch)
            {
                // 조달: 플레이어가 물건을 갖다 준 것 → 재고 증가 (MaxStock 상한 클램프)
                Stock = FMath::Min(Stock + Completed.TargetAmount, GI->GetItemMaxStock(Completed.TargetItemID));
            }
            else
            {
                // 처분: 플레이어가 상인에게서 사간 것 → 재고 감소 (0 하한)
                Stock = FMath::Max(0, Stock - Completed.TargetAmount);
            }
            UE_LOG(LogTemp, Log, TEXT("[%s] 재고 갱신(%s): %s → %d"), *MerchantID.ToString(),
                Completed.QuestType == EQuestType::Fetch ? TEXT("Fetch+") : TEXT("Sell-"),
                *Completed.TargetItemID.ToString(), Stock);
        }

        UE_LOG(LogTemp, Log, TEXT("[%s] 퀘스트 완료 — 아이템 차감 및 보상 지급됨"), *MerchantID.ToString());
        // [TODO] 완료 대사/보상 결과 UI 표시
    }
    else
    {
        UE_LOG(LogTemp, Log, TEXT("[%s] 퀘스트 미완료: %s"), *MerchantID.ToString(), *FailReason);
        // [TODO] "아직 조건이 안 됐네" 류의 대사/UI 표시
    }
}

void AMerchantNPC::BeginPlay()
{
    Super::BeginPlay();

    if (UWorldTimeSubsystem* Time = GetGameInstance() ? GetGameInstance()->GetSubsystem<UWorldTimeSubsystem>() : nullptr)
    {
        Time->OnGameDayChanged.AddDynamic(this, &AMerchantNPC::HandleGameDayChanged);
    }
}

void AMerchantNPC::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (UWorldTimeSubsystem* Time = GetGameInstance() ? GetGameInstance()->GetSubsystem<UWorldTimeSubsystem>() : nullptr)
    {
        Time->OnGameDayChanged.RemoveDynamic(this, &AMerchantNPC::HandleGameDayChanged);
    }

    Super::EndPlay(EndPlayReason);
}

void AMerchantNPC::HandleGameDayChanged(int32 NewDay)
{
    UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    if (!GI)
    {
        return;
    }

    // FTradeGoodData(DT_TradeGoods)에서 전체 교역품의 BaseProduction / MaxStock을 받아 리필.
    TMap<FName, int32> BaseProdLookup;
    TMap<FName, int32> MaxStockLookup;
    GI->GetTradeLookupMaps(BaseProdLookup, MaxStockLookup);

    Inventory.RefillOnArrival(/*DaysElapsed=*/1, BaseProdLookup, MaxStockLookup);

    FString StockStr;
    for (const auto& Pair : Inventory.ItemStock)
    {
        StockStr += FString::Printf(TEXT("%s=%d "), *Pair.Key.ToString(), Pair.Value);
    }
    UE_LOG(LogTemp, Log, TEXT("[%s] Day %d 재고 리필 (교역품 데이터 %d행) → 재고: %s"),
        *MerchantID.ToString(), NewDay, BaseProdLookup.Num(), *StockStr);
}
