// 프로젝트 설정의 설명 페이지에서 저작권 고지를 작성한다.


// NPC/MerchantNPC.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "NPC/MerchantNPC.h"
// SystemManager/StarizonGameInstance.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "SystemManager/StarizonGameInstance.h"
// SystemManager/WorldTimeSubsystem.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "SystemManager/WorldTimeSubsystem.h"
// LLM/LlamaClientSubsystem.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "LLM/LlamaClientSubsystem.h"
// Components/BoxComponent.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Components/BoxComponent.h"
// Engine/World.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Engine/World.h"
// EngineUtils.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "EngineUtils.h"
// Ship/PlayerShipPawn.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Ship/PlayerShipPawn.h"
// SystemManager/PortArea.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "SystemManager/PortArea.h"
// Misc/ScopeExit.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Misc/ScopeExit.h"
// 전투 중 입항 보류를 확인할 해상 전투 서브시스템을 이 파일에서 사용한다.
#include "Ship/NavalCombatSubsystem.h"
// 직접 매매의 골드·물품 조회와 지급·차감을 사용한다.
#include "Player/InventorySubsystem.h"

// 이 소스 파일의 상인 방문·제안 진단에 사용할 로그 분류를 정의한다.
DEFINE_LOG_CATEGORY_STATIC(LogMerchantOffer, Log, All);

// 상인 재고 맵을 LLM 요청에 전달할 아이템 슬롯 배열로 복사한다.
TArray<FItemSlot> AMerchantNPC::GetInventorySnapshot() const
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 재고 맵을 슬롯 형태로 옮길 결과 배열을 준비한다.
    TArray<FItemSlot> Result;
    

    // 상인 재고 맵의 품목과 수량을 하나씩 읽는다.
    for (const auto& Pair : Inventory.ItemStock)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 아이템 식별자·수량·분류를 담을 새 슬롯을 준비한다.
        FItemSlot NewSlot;
        // 재고 맵의 품목 키를 새 슬롯의 식별자로 복사한다.
        NewSlot.ItemID = Pair.Key;
        // 재고 맵의 현재 수량을 새 슬롯에 복사한다.
        NewSlot.Quantity = Pair.Value;
        // 상인 재고에서 만든 스냅샷 슬롯을 교역품으로 분류한다.
        NewSlot.bIsTradeGood = true;
        // 구성한 재고 슬롯을 결과 배열 끝에 추가한다.
        Result.Add(NewSlot);
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 상인 재고를 복사한 슬롯 배열을 반환한다.
    return Result;
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 상호작용을 요청한 액터를 받아 NPC 대화 흐름을 시작한다.
void AMerchantNPC::OnInteract_Implementation(AActor* InstigatorActor)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 부모 NPC의 대화창 준비를 요청한 액터 정보와 함께 먼저 수행한다.
    Super::OnInteract_Implementation(InstigatorActor);

    // 인터페이스를 통해 현재 방문의 퀘스트 조회·준비를 요청한다.
    IQuestGiver::Execute_RequestNewQuest(this);

// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 이미 수락한 퀘스트를 우선 반환하고 없으면 현재 방문의 준비된 제안을 반환한다.
FQuestData AMerchantNPC::GetCurrentQuest_Implementation()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 퀘스트와 저장 상태를 관리하는 게임 인스턴스를 가져온다.
    UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    // 필요한 게임 인스턴스가 없는 경우를 처리한다.
    if (!GI)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 표시할 퀘스트가 없으므로 기본값으로 초기화한 빈 정보를 반환한다.
        return FQuestData{};
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 게임 인스턴스에 보관된 활성 퀘스트를 순서대로 확인한다.
    for (const FQuestData& Quest : GI->GetActiveQuests())
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 이 상인이 제공했고 이미 수락된 퀘스트인지 검사한다.
        if (Quest.GiverMerchantID == MerchantID && Quest.QuestState == EQuestState::Accepted)
        // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
        {
            // 이 상인에게서 수락한 퀘스트를 반환한다.
            return Quest;
        // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
        }
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 방문이 진행 중이며 실제로 배가 소속 항구에 있는지 검사한다.
    if (bIsPortVisitActive && HasShipInHomePort() &&
        // 준비되었거나 같은 방문에서 거절한 제안일 때만 캐시를 표시한다.
        (OfferState == EMerchantOfferState::Ready || OfferState == EMerchantOfferState::Declined))
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 현재 방문에서 보관 중인 미수락 제안을 반환한다.
        return CachedOffer;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 표시할 퀘스트가 없으므로 기본값으로 초기화한 빈 정보를 반환한다.
    return FQuestData{};
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 재대화에서는 수락 상태를 보여 주거나 현재 방문의 제안 준비를 요청한다.
void AMerchantNPC::RequestNewQuest_Implementation()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 퀘스트와 저장 상태를 관리하는 게임 인스턴스를 가져온다.
    UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    // 게임 인스턴스 또는 유효한 항구 방문이 없으면 제안 조회를 중단한다.
    if (!GI || !bIsPortVisitActive || !HasShipInHomePort())
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
        return;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 재대화는 수락 상태만 표시한다. 거래는 제출 버튼의 명시적 호출에서만 시도한다.
    // 이 상인에게서 이미 수락한 퀘스트가 있는지 확인한다.
    if (GI->HasAcceptedQuestFrom(MerchantID))
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 제안을 수락됨 상태로 바꾸고 상태가 달라지면 구독자에게 알린다.
        SetOfferState(EMerchantOfferState::Accepted);
        // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
        return;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 대화창을 다시 열어도 준비·거절·완료·실패 상태의 제안을 새로 뽑지 않는다.
    // 방문·재고 상태를 확인한 뒤 방문당 한 번의 LLM 제안 생성과 대기 제한을 시작한다.
    PrepareVisitOffer();
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 방문·재고 상태를 확인한 뒤 방문당 한 번의 LLM 제안 생성과 대기 제한을 시작한다.
void AMerchantNPC::PrepareVisitOffer()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 퀘스트와 저장 상태를 관리하는 게임 인스턴스를 가져온다.
    UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    // 게임 상태·저장 재고·항구 방문이 모두 준비되었는지 검사한다.
    if (!GI || !bStockInitialized || !bIsPortVisitActive || !HasShipInHomePort())
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
        return;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 이 상인에게서 이미 수락한 퀘스트가 있는지 확인한다.
    if (GI->HasAcceptedQuestFrom(MerchantID))
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 현재 미수락 제안 캐시를 빈 값으로 초기화한다.
        CachedOffer = FQuestData{};
        // 제안을 수락됨 상태로 바꾸고 상태가 달라지면 구독자에게 알린다.
        SetOfferState(EMerchantOfferState::Accepted);
        // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
        return;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 이번 방문에서 제안 처리를 이미 시작했다면 다시 생성하지 않는다.
    if (OfferState != EMerchantOfferState::Inactive)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
        return;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 게임 인스턴스에서 LLM 퀘스트 요청 서브시스템을 가져온다.
    ULlamaClientSubsystem* LlamaSubsystem = GI->GetSubsystem<ULlamaClientSubsystem>();
    // LLM 요청 기능을 사용할 수 없는 경우를 처리한다.
    if (!LlamaSubsystem)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 제안을 실패 상태로 바꾸고 상태가 달라지면 구독자에게 알린다.
        SetOfferState(EMerchantOfferState::Failed);
        // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
        return;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 요청 번호를 증가시키고 이번 요청이 나중에 유효한지 비교할 값을 저장한다.
    const uint64 ThisRequest = ++RequestSerial;
    // 비동기 응답을 현재 방문과 비교할 방문 번호를 복사한다.
    const int32 ThisVisit = VisitSerial;
    // 요청 시작 시점의 상인 재고를 독립된 배열로 복사한다.
    const TArray<FItemSlot> Snapshot = GetInventorySnapshot();
    // 응답 전에 상인이 제거될 수 있으므로 자신을 약한 참조로 보관한다.
    const TWeakObjectPtr<AMerchantNPC> WeakThis(this);
    // 제안 요청이 너무 오래 걸릴 때 호출할 제한 시간 타이머를 설정한다.
    GetWorldTimerManager().SetTimer(OfferTimeoutTimer, this, &AMerchantNPC::HandleOfferTimeout,
        // 제한 시간을 최소 1초로 보정하고 반복하지 않는 타이머로 만든다.
        FMath::Max(1.f, OfferRequestTimeoutSeconds), false);
    // 제안을 생성 대기 상태로 바꾸고 상태가 달라지면 구독자에게 알린다.
    SetOfferState(EMerchantOfferState::Loading);
    // 블루프린트 이벤트 구독자가 방문을 끝내거나 이 상인을 제거할 수 있으므로 상태를 다시 확인한다.
    // 상태 통지 중 상인이 종료되거나 요청·방문이 바뀌었으면 새 요청을 취소한다.
    if (bMerchantEndingPlay || RequestSerial != ThisRequest || !bIsPortVisitActive)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
        return;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 상인 방문·제안·거래 처리의 현재 결과와 식별 정보를 지정한 로그 수준으로 출력한다.
    UE_LOG(LogMerchantOffer, Log, TEXT("[MerchantOffer] Request Merchant=%s Port=%s Visit=%d"),
        // 앞선 진단 로그에 상인 식별자·소속 항구·방문 번호·요청 방문를 인자로 전달한다.
        *MerchantID.ToString(), *HomePortID.ToString(), ThisVisit);

    // 상인 식별자·재고 스냅샷·성격을 LLM 퀘스트 요청에 전달한다.
    LlamaSubsystem->RequestQuest(MerchantID, Snapshot, PersonalityTag,
        // 상인 약한 참조와 요청·방문 번호를 캡처해 비동기 응답을 받는다.
        [WeakThis, ThisRequest, ThisVisit](bool bSuccess, const FQuestData& Quest)
        // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
        {
            // 응답 시점에 상인 액터가 아직 유효할 때만 결과를 전달한다.
            if (AMerchantNPC* Self = WeakThis.Get())
            // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
            {
                // 캡처한 요청·방문 번호와 생성 결과를 상인의 응답 검사로 전달한다.
                Self->HandleOfferResponse(ThisRequest, ThisVisit, bSuccess, Quest);
            // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
            }
        // 람다의 본문을 닫고 이 함수를 인자로 전달하는 호출을 마친다.
        });
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 요청·방문 번호와 응답 내용을 검사해 현재 방문에 유효한 제안만 반영한다.
void AMerchantNPC::HandleOfferResponse(uint64 ExpectedRequestSerial, int32 ExpectedVisitSerial,
    // 생성 성공 여부와 반환된 퀘스트를 입력으로 받아 응답 처리를 완료한다.
    bool bSuccess, const FQuestData& Quest)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 종료·방문 종료·요청 번호 불일치를 검사해 늦은 응답을 걸러낸다.
    if (bMerchantEndingPlay || !bIsPortVisitActive || RequestSerial != ExpectedRequestSerial ||
        // 방문 번호가 바뀌었거나 더 이상 생성 대기 상태가 아니면 응답을 버린다.
        VisitSerial != ExpectedVisitSerial || OfferState != EMerchantOfferState::Loading)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 상인 방문·제안·거래 처리의 현재 결과와 식별 정보를 지정한 로그 수준으로 출력한다.
        UE_LOG(LogMerchantOffer, Log, TEXT("[MerchantOffer] Discard stale response Merchant=%s Visit=%d"),
            // 앞선 진단 로그에 상인 식별자·방문 번호를 인자로 전달한다.
            *MerchantID.ToString(), ExpectedVisitSerial);
        // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
        return;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 현재 소속 항구에 유효한 배가 남아 있지 않은지 검사한다.
    if (!HasShipInHomePort())
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 수락 퀘스트는 보존하고 현재 방문의 제안·타이머·배 추적 정보를 정리한다.
        EndPortVisit();
        // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
        return;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 요청 번호를 바꿔 늦은 응답을 무효화하고 대기 제한 타이머를 해제한다.
    InvalidateOfferRequest();
    // 퀘스트와 저장 상태를 관리하는 게임 인스턴스를 가져온다.
    UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    // 필요한 게임 인스턴스가 없는 경우를 처리한다.
    if (!GI)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 제안을 실패 상태로 바꾸고 상태가 달라지면 구독자에게 알린다.
        SetOfferState(EMerchantOfferState::Failed);
        // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
        return;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 이 상인에게서 이미 수락한 퀘스트가 있는지 확인한다.
    if (GI->HasAcceptedQuestFrom(MerchantID))
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 제안을 수락됨 상태로 바꾸고 상태가 달라지면 구독자에게 알린다.
        SetOfferState(EMerchantOfferState::Accepted);
        // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
        return;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 현재 Llama API는 재고 조건상 퀘스트가 없을 때만 실패 값을 반환한다.
    // 통신·파싱 실패는 해당 서브시스템 안에서 재시도하거나 기본 대사로 처리한다.
    // LLM 서브시스템이 재고 조건상 제안 없음으로 반환한 결과를 처리한다.
    if (!bSuccess)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 상인 방문·제안·거래 처리의 현재 결과와 식별 정보를 지정한 로그 수준으로 출력한다.
        UE_LOG(LogMerchantOffer, Log, TEXT("[MerchantOffer] NoOffer Merchant=%s Visit=%d"),
            // 앞선 진단 로그에 상인 식별자·방문 번호를 인자로 전달한다.
            *MerchantID.ToString(), VisitSerial);
        // 제안을 제안 없음 상태로 바꾸고 상태가 달라지면 구독자에게 알린다.
        SetOfferState(EMerchantOfferState::NoOffer);
        // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
        return;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 응답의 퀘스트 식별자가 비었거나 제공 상인이 달라졌는지 확인한다.
    if (Quest.QuestID.IsNone() || Quest.GiverMerchantID != MerchantID ||
        // 아이템 식별자·양수 수량·대사가 모두 준비된 응답인지 추가 검사한다.
        Quest.TargetItemID.IsNone() || Quest.TargetAmount <= 0 || Quest.QuestText.IsEmpty())
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 상인 방문·제안·거래 처리의 현재 결과와 식별 정보를 지정한 로그 수준으로 출력한다.
        UE_LOG(LogMerchantOffer, Warning, TEXT("[MerchantOffer] Invalid response Merchant=%s"), *MerchantID.ToString());
        // 제안을 실패 상태로 바꾸고 상태가 달라지면 구독자에게 알린다.
        SetOfferState(EMerchantOfferState::Failed);
        // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
        return;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 검사에 통과한 퀘스트를 현재 방문의 제안 캐시에 복사한다.
    CachedOffer = Quest;
    // 캐시한 퀘스트를 아직 수락하지 않은 제안 상태로 표시한다.
    CachedOffer.QuestState = EQuestState::Proposed;
    // 로그에 표시할 보상 또는 비용의 골드 합계를 0부터 계산한다.
    int32 Gold = 0;
    // 제안의 보상 목록에서 골드 항목을 찾기 위해 순회한다.
    for (const FItemSlot& Reward : CachedOffer.RewardItems)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 현재 보상 슬롯이 골드인지 확인한다.
        if (Reward.ItemID == TEXT("gold"))
        // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
        {
            // 골드 슬롯 수량을 총 보상·비용 합계에 더한다.
            Gold += Reward.Quantity;
        // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
        }
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 조달형인지 확인해 진단 메시지의 요구·지급과 보상·비용 표현을 구분한다.
    const bool bFetch = CachedOffer.QuestType == EQuestType::Fetch;
    // 생성 대사와 기본 대사는 모두 게임 코드가 정한 동일한 거래 조건을 사용한다.
    // 상인 방문·제안·거래 처리의 현재 결과와 식별 정보를 지정한 로그 수준으로 출력한다.
    UE_LOG(LogMerchantOffer, Log,
        // 준비된 제안의 식별자·대사·거래 조건을 표시할 로그 형식 문자열이다.
        TEXT("[MerchantOffer] Ready Merchant=%s Visit=%d Quest=%s Text=%s | 종류=%s | %s=%s(%s) x%d | %s 골드=%d"),
        // 앞선 진단 로그에 상인 식별자·방문 번호·퀘스트 정보를 인자로 전달한다.
        *MerchantID.ToString(), VisitSerial, *CachedOffer.QuestID.ToString(), *CachedOffer.QuestText,
        // 거래 유형에 맞는 조달형 또는 처분형 설명을 로그 인자로 선택한다.
        bFetch ? TEXT("조달(Fetch)") : TEXT("처분(Sell)"),
        // 조달형이면 요구 수량, 처분형이면 지급 수량임을 로그에 표시한다.
        bFetch ? TEXT("요구") : TEXT("지급"),
        // 앞선 진단 로그에 대상 정보를 인자로 전달한다.
        *GI->GetItemDisplayName(CachedOffer.TargetItemID), *CachedOffer.TargetItemID.ToString(), CachedOffer.TargetAmount,
        // 거래 유형별 골드의 의미와 합계를 로그 출력에 전달한다.
        bFetch ? TEXT("보상") : TEXT("비용"), Gold);
    // 제안을 선택 준비 상태로 바꾸고 상태가 달라지면 구독자에게 알린다.
    SetOfferState(EMerchantOfferState::Ready);
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 화면의 퀘스트 식별자와 방문 번호가 현재 선택 가능한 제안과 일치하는지 검사한다.
bool AMerchantNPC::CanChooseOffer(FName ExpectedQuestID, int32 ExpectedVisitSerial) const
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 퀘스트·방문 복원 상태를 조회할 읽기 전용 게임 인스턴스 참조를 가져온다.
    const UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    // 상인이 종료 중이 아니고 유효한 항구 방문일 때만 선택을 허용한다.
    return !bMerchantEndingPlay && bIsPortVisitActive && HasShipInHomePort() &&
        // 화면이 기억한 방문 번호가 일치하며 퀘스트 식별자가 비어 있지 않아야 한다.
        VisitSerial == ExpectedVisitSerial && !ExpectedQuestID.IsNone() &&
        // 화면의 퀘스트와 캐시된 제안 및 제공 상인이 모두 일치해야 한다.
        CachedOffer.QuestID == ExpectedQuestID && CachedOffer.GiverMerchantID == MerchantID &&
        // 캐시된 퀘스트 자체도 미수락 제안 상태여야 한다.
        CachedOffer.QuestState == EQuestState::Proposed &&
        // 준비되었거나 이번 방문에서 거절했던 제안만 선택할 수 있다.
        (OfferState == EMerchantOfferState::Ready || OfferState == EMerchantOfferState::Declined) &&
        // 게임 인스턴스가 있고 이 상인에게서 수락한 다른 퀘스트가 없어야 한다.
        GI && !GI->HasAcceptedQuestFrom(MerchantID);
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 유효한 제안을 수락 목록에 등록하고 저장한 뒤 UI에 상태 변화를 알린다.
bool AMerchantNPC::AcceptCurrentOffer(FName ExpectedQuestID, int32 ExpectedVisitSerial)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 버튼에 표시했던 제안과 방문 정보가 현재 선택 가능 상태인지 확인한다.
    if (!CanChooseOffer(ExpectedQuestID, ExpectedVisitSerial))
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 상인 방문·제안·거래 처리의 현재 결과와 식별 정보를 지정한 로그 수준으로 출력한다.
        UE_LOG(LogMerchantOffer, Warning, TEXT("[MerchantOffer] Accept rejected: stale/unavailable offer Merchant=%s"), *MerchantID.ToString());
        // 조건 미충족 또는 처리 실패를 호출자에게 알린다.
        return false;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 퀘스트와 저장 상태를 관리하는 게임 인스턴스를 가져온다.
    UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    // 캐시된 제안을 게임 인스턴스의 수락 퀘스트 목록에 등록한다.
    GI->AcceptQuest(CachedOffer);
    // 현재 미수락 제안 캐시를 빈 값으로 초기화한다.
    CachedOffer = FQuestData{};
    // 두 번째 클릭으로 중복 수락되지 않도록 UI 통지 전에 수락 상태를 확정한다.
    // 재클릭을 막기 위해 알림 전에 수락 상태를 직접 설정한다.
    OfferState = EMerchantOfferState::Accepted;
    // 수락 상태를 현재 자동 저장 슬롯에 기록하도록 요청한다.
    GI->SaveToSlot();
    // 상인 방문·제안·거래 처리의 현재 결과와 식별 정보를 지정한 로그 수준으로 출력한다.
    UE_LOG(LogMerchantOffer, Log, TEXT("[MerchantOffer] Accepted Merchant=%s Visit=%d Quest=%s; save requested."),
        // 앞선 진단 로그에 상인 식별자·방문 번호·퀘스트 정보를 인자로 전달한다.
        *MerchantID.ToString(), VisitSerial, *ExpectedQuestID.ToString());
    // 이 상인의 제안 상태가 바뀌었음을 UI 등의 모든 구독자에게 알린다.
    OnOfferChanged.Broadcast(this);
    // 검증이나 상태 변경이 성공했음을 호출자에게 알린다.
    return true;
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 현재 제안을 거절 상태로 바꾸되 같은 방문 안에서는 다시 선택할 수 있게 보존한다.
bool AMerchantNPC::RejectCurrentOffer(FName ExpectedQuestID, int32 ExpectedVisitSerial)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 버튼에 표시했던 제안과 방문 정보가 현재 선택 가능 상태인지 확인한다.
    if (!CanChooseOffer(ExpectedQuestID, ExpectedVisitSerial))
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 조건 미충족 또는 처리 실패를 호출자에게 알린다.
        return false;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 상인 방문·제안·거래 처리의 현재 결과와 식별 정보를 지정한 로그 수준으로 출력한다.
    UE_LOG(LogMerchantOffer, Log, TEXT("[MerchantOffer] Declined Merchant=%s Visit=%d Quest=%s; cached until departure."),
        // 앞선 진단 로그에 상인 식별자·방문 번호·퀘스트 정보를 인자로 전달한다.
        *MerchantID.ToString(), VisitSerial, *ExpectedQuestID.ToString());
    // 제안을 거절 후 보관 상태로 바꾸고 상태가 달라지면 구독자에게 알린다.
    SetOfferState(EMerchantOfferState::Declined);
    // 검증이나 상태 변경이 성공했음을 호출자에게 알린다.
    return true;
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 화면에 표시한 수락 퀘스트를 검증해 거래·상인 재고·저장 상태를 함께 갱신한다.
bool AMerchantNPC::SubmitAcceptedQuest(FName ExpectedQuestID, int32 ExpectedVisitSerial,
    // 완료 퀘스트와 실패 이유를 호출자에게 돌려줄 출력 참조를 받는다.
    FQuestData& CompletedQuest, FString& FailReason)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 이전 호출의 완료 결과가 섞이지 않도록 출력 퀘스트를 초기화한다.
    CompletedQuest = FQuestData{};
    // 이번 제출의 실패 이유를 새로 기록하도록 기존 문자열을 비운다.
    FailReason.Reset();

    // 이미 제출 처리 중이면 중첩 호출이나 중복 클릭을 거절한다.
    if (bQuestSubmissionInProgress)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 이번 제출을 거절한 구체적 사유를 UI에 돌려줄 문자열로 설정한다.
        FailReason = TEXT("퀘스트 제출을 처리 중입니다.");
        // 조건 미충족 또는 처리 실패를 호출자에게 알린다.
        return false;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 퀘스트와 저장 상태를 관리하는 게임 인스턴스를 가져온다.
    UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    // 게임 인스턴스와 상인 생존 상태 및 실제 항구 방문을 거래 전에 검사한다.
    if (!GI || bMerchantEndingPlay || !bIsPortVisitActive || !HasShipInHomePort() ||
        // 화면이 기억한 방문이 오래되었거나 퀘스트 식별자가 없으면 제출을 거절한다.
        VisitSerial != ExpectedVisitSerial || ExpectedQuestID.IsNone())
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 이번 제출을 거절한 구체적 사유를 UI에 돌려줄 문자열로 설정한다.
        FailReason = TEXT("지금은 제출할 수 없습니다. 항구에서 대화를 다시 열어주세요.");
        // 상인 방문·제안·거래 처리의 현재 결과와 식별 정보를 지정한 로그 수준으로 출력한다.
        UE_LOG(LogMerchantOffer, Warning, TEXT("[MerchantOffer] Submit rejected: stale/unavailable visit Merchant=%s Visit=%d Quest=%s"),
            // 앞선 진단 로그에 상인 식별자·방문 번호·퀘스트 정보를 인자로 전달한다.
            *MerchantID.ToString(), ExpectedVisitSerial, *ExpectedQuestID.ToString());
        // 조건 미충족 또는 처리 실패를 호출자에게 알린다.
        return false;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 거래 전에 GI::TryCompleteQuest가 사용할 첫 수락 퀘스트와 화면의 퀘스트가 일치하는지 검사한다.
    // 실제 완료 처리에서 사용할 이 상인의 첫 수락 퀘스트를 검색한다.
    const FQuestData* AcceptedQuest = GI->GetActiveQuests().FindByPredicate([this](const FQuestData& Quest)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 이 상인이 제공했고 수락된 퀘스트만 검색 결과로 선택한다.
        return Quest.GiverMerchantID == MerchantID && Quest.QuestState == EQuestState::Accepted;
    // 람다의 본문을 닫고 이 함수를 인자로 전달하는 호출을 마친다.
    });
    // 현재 수락 퀘스트가 없거나 화면에 표시한 퀘스트와 다르면 거래를 막는다.
    if (!AcceptedQuest || AcceptedQuest->QuestID != ExpectedQuestID)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 이번 제출을 거절한 구체적 사유를 UI에 돌려줄 문자열로 설정한다.
        FailReason = TEXT("제출할 퀘스트가 변경되었거나 이미 완료되었습니다.");
        // 상인 방문·제안·거래 처리의 현재 결과와 식별 정보를 지정한 로그 수준으로 출력한다.
        UE_LOG(LogMerchantOffer, Warning, TEXT("[MerchantOffer] Submit rejected: stale/unavailable quest Merchant=%s Visit=%d Quest=%s"),
            // 앞선 진단 로그에 상인 식별자·방문 번호·퀘스트 정보를 인자로 전달한다.
            *MerchantID.ToString(), ExpectedVisitSerial, *ExpectedQuestID.ToString());
        // 조건 미충족 또는 처리 실패를 호출자에게 알린다.
        return false;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 상인의 저장 재고 복원이 끝나지 않았으면 거래를 막는다.
    if (!bStockInitialized)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 이번 제출을 거절한 구체적 사유를 UI에 돌려줄 문자열로 설정한다.
        FailReason = TEXT("상인 재고를 준비하지 못했습니다. 상인 ID와 저장 복원 로그를 확인해 주세요.");
        // 조건 미충족 또는 처리 실패를 호출자에게 알린다.
        return false;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 인벤토리·레벨 변경 알림은 동기식이므로 거래 도중 블루프린트가 다시 호출될 수 있다.
    // 동기 알림 중에도 다시 제출하지 못하도록 처리 중 상태를 먼저 설정한다.
    bQuestSubmissionInProgress = true;
    // 중첩된 GI 거래가 상인 상태와 UI 갱신 완료 전에 저장하지 않도록 진행 갱신 범위를 묶는다.
    // 플레이어 거래와 상인 재고 갱신이 끝날 때까지 중간 자동 저장을 보류한다.
    GI->BeginProgressUpdate();
    // 어느 반환 경로로 나가도 진행 갱신 범위를 닫아 보류된 저장을 정리한다.
    ON_SCOPE_EXIT { GI->EndProgressUpdate(); };
    // 실제로 완료된 퀘스트의 조건을 전달받을 임시 구조체를 준비한다.
    FQuestData Completed;
    // 플레이어 아이템·골드 거래와 퀘스트 완료 처리에 실패했으면 아래 실패 분기로 들어간다.
    if (!GI->TryCompleteQuest(MerchantID, Completed, FailReason))
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 제출 처리 잠금을 해제해 다음 정상 요청을 받을 수 있게 한다.
        bQuestSubmissionInProgress = false;
        // 상인 방문·제안·거래 처리의 현재 결과와 식별 정보를 지정한 로그 수준으로 출력한다.
        UE_LOG(LogMerchantOffer, Log, TEXT("[MerchantOffer] Submit failed Merchant=%s Visit=%d Quest=%s Reason=%s"),
            // 앞선 진단 로그에 상인 식별자·방문 번호·퀘스트 정보·실패 사유를 인자로 전달한다.
            *MerchantID.ToString(), ExpectedVisitSerial, *ExpectedQuestID.ToString(), *FailReason);
        // 조건 미충족 또는 처리 실패를 호출자에게 알린다.
        return false;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 기존 거래 증감 방향과 상인 재고 상한을 유지한다.
    // 완료한 품목의 상인 재고를 직접 수정할 참조를 가져오며 없으면 항목을 만든다.
    int32& Stock = Inventory.ItemStock.FindOrAdd(Completed.TargetItemID);
    // 플레이어가 상인에게 납품하는 조달형 거래인지 분기한다.
    if (Completed.QuestType == EQuestType::Fetch)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 납품받은 수량을 상인 재고에 더하되 품목의 최대 재고를 넘지 않게 한다.
        Stock = FMath::Min(Stock + Completed.TargetAmount, GI->GetItemMaxStock(Completed.TargetItemID));
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 앞선 조건에 해당하지 않는 경우의 대체 처리를 시작한다.
    else
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 플레이어에게 판매한 수량을 상인 재고에서 빼되 0 미만이 되지 않게 한다.
        Stock = FMath::Max(0, Stock - Completed.TargetAmount);
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 대화 진행 또는 재고 갱신의 현재 결과를 지정한 로그 수준으로 출력한다.
    UE_LOG(LogTemp, Log, TEXT("[%s] 재고 갱신(%s): %s → %d"), *MerchantID.ToString(),
        // 조달형 재고 증가와 처분형 재고 감소 중 로그에 표시할 거래 방향을 선택한다.
        Completed.QuestType == EQuestType::Fetch ? TEXT("Fetch+") : TEXT("Sell-"),
        // 앞선 진단 로그에 재고 결과·대상 정보를 인자로 전달한다.
        *Completed.TargetItemID.ToString(), Stock);

    // UI 알림과 바깥 진행 갱신 범위의 저장보다 먼저 최종 상인 재고를 기록한다.
    // 현재 상인 재고와 마지막 재입고 날짜를 게임 인스턴스의 저장용 캐시에 기록한다.
    RecordPersistentStock();
    // 실제로 완료된 퀘스트를 호출자의 결과 출력에 복사한다.
    CompletedQuest = Completed;
    // 상인 방문·제안·거래 처리의 현재 결과와 식별 정보를 지정한 로그 수준으로 출력한다.
    UE_LOG(LogMerchantOffer, Log, TEXT("[MerchantOffer] Submitted Merchant=%s Visit=%d Quest=%s; transaction completed."),
        // 앞선 진단 로그에 상인 식별자·방문 번호·퀘스트 정보를 인자로 전달한다.
        *MerchantID.ToString(), ExpectedVisitSerial, *Completed.QuestID.ToString());

    // 거래 알림 중 방문이 바뀌거나 끝났다면 새 방문의 상태를 이전 거래 결과로 덮어쓰지 않는다.
    // 거래 알림 뒤에도 같은 방문이 유지될 때만 그 방문의 제안 상태를 변경한다.
    if (!bMerchantEndingPlay && bIsPortVisitActive && VisitSerial == ExpectedVisitSerial)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 실제 배가 소속 항구에 남아 있으면 현재 방문을 완료 상태로 전환한다.
        if (HasShipInHomePort())
        // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
        {
            // 요청 번호를 바꿔 늦은 응답을 무효화하고 대기 제한 타이머를 해제한다.
            InvalidateOfferRequest();
            // 현재 미수락 제안 캐시를 빈 값으로 초기화한다.
            CachedOffer = FQuestData{};
            // 제안을 거래 완료 상태로 바꾸고 상태가 달라지면 구독자에게 알린다.
            SetOfferState(EMerchantOfferState::Completed);
        // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
        }
        // 앞선 조건에 해당하지 않는 경우의 대체 처리를 시작한다.
        else
        // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
        {
            // 수락 퀘스트는 보존하고 현재 방문의 제안·타이머·배 추적 정보를 정리한다.
            EndPortVisit();
        // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
        }
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 제출 처리 잠금을 해제해 다음 정상 요청을 받을 수 있게 한다.
    bQuestSubmissionInProgress = false;
    // 검증이나 상태 변경이 성공했음을 호출자에게 알린다.
    return true;
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 기존 블루프린트의 명시적 호출을 현재 퀘스트 제출로 연결하며 시간 만료를 검사하지 않는다.
void AMerchantNPC::CheckQuestExpiry()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 기존의 명시적 호출과 호환하되 대화창을 여는 것만으로 이 함수를 호출하지 않는다.
    // 호환 호출에서 현재 표시할 수락 퀘스트 또는 제안 정보를 가져온다.
    const FQuestData Quest = GetCurrentQuest_Implementation();
    // 실제로 완료된 퀘스트의 조건을 전달받을 임시 구조체를 준비한다.
    FQuestData Completed;
    // 제출 실패 시 호출자가 확인할 사유 문자열을 준비한다.
    FString FailReason;
    // 현재 퀘스트 식별자와 방문 번호를 명시적 제출 경로로 전달한다.
    SubmitAcceptedQuest(Quest.QuestID, VisitSerial, Completed, FailReason);
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 상인 식별자 중복을 검사하고 저장 재고·재입고 날짜를 복원하거나 처음 등록한다.
void AMerchantNPC::InitializePersistentStock()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 퀘스트와 저장 상태를 관리하는 게임 인스턴스를 가져온다.
    UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    // 게임 인스턴스가 있을 때 날짜 관리 서브시스템을 가져온다.
    UWorldTimeSubsystem* Time = GI ? GI->GetSubsystem<UWorldTimeSubsystem>() : nullptr;
    // 저장 관리자·날짜 관리자·상인 식별자가 준비되지 않으면 재고 초기화를 중단한다.
    if (!GI || !Time || MerchantID.IsNone()) return;
    // 식별자가 같으면 서로 다른 상인의 저장 재고가 합쳐지므로 중복을 허용하지 않는다.
    // 현재 월드의 모든 상인 액터를 순회해 식별자 중복을 찾는다.
    for (TActorIterator<AMerchantNPC> It(GetWorld()); It; ++It)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 자기 자신이 아닌 상인이 같은 저장 식별자를 사용하는지 확인한다.
        if (*It != this && It->MerchantID == MerchantID)
        // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
        {
            // 상인 재고의 복원·초기화 또는 식별자 문제를 지정한 로그 수준으로 출력한다.
            UE_LOG(LogMerchantOffer, Error, TEXT("[MerchantStock] Duplicate MerchantID=%s; stock initialization disabled."), *MerchantID.ToString());
            // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
            return;
        // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
        }
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 현재 게임 날짜를 재고 복원과 경과 일수 계산 기준으로 가져온다.
    const int32 CurrentDay = Time->GetCurrentDay();
    // 새 상인의 마지막 재입고 날짜를 현재 날짜로 초기화한다.
    LastRestockDay = CurrentDay;
    // 저장된 상인 재고와 재입고 날짜를 복원하고 복원 여부를 받는다.
    const bool bRestored = GI->RestoreMerchantStock(MerchantID, Inventory, LastRestockDay);
    // 복원 날짜를 0일부터 현재 날짜 사이로 제한한다.
    LastRestockDay = FMath::Clamp(LastRestockDay, 0, CurrentDay);
    // 저장 재고 초기화가 끝났음을 표시해 재입고·제안·거래를 허용한다.
    bStockInitialized = true;
    // 매번 로드할 때가 아니라 실제 지난 날짜만 재입고에 반영한다.
    // 지난 재입고 날짜 이후에만 경과 일수의 생산량을 반영하고 새 재고를 기록한다.
    HandleGameDayChanged(CurrentDay);
    // 현재 상인 재고와 마지막 재입고 날짜를 게임 인스턴스의 저장용 캐시에 기록한다.
    RecordPersistentStock();

    // 복원된 품목별 재고를 한 줄로 출력할 요약 문자열을 준비한다.
    FString StockSummary;
    // 현재 상인 재고 항목을 순회하며 진단 요약을 구성한다.
    for (const auto& Item : Inventory.ItemStock)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 두 번째 재고 항목부터 쉼표로 구분한다.
        if (!StockSummary.IsEmpty()) StockSummary += TEXT(", ");
        // 품목 식별자와 수량을 재고 요약 문자열에 덧붙인다.
        StockSummary += FString::Printf(TEXT("%s=%d"), *Item.Key.ToString(), Item.Value);
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 상인 재고의 복원·초기화 또는 식별자 문제를 지정한 로그 수준으로 출력한다.
    UE_LOG(LogMerchantOffer, Log, TEXT("[MerchantStock] %s Merchant=%s Day=%d Stock=[%s]."),
        // 저장 복원 여부·상인·마지막 재입고 날짜·재고 요약을 로그 인자로 전달한다.
        bRestored ? TEXT("Restored") : TEXT("Initialized"), *MerchantID.ToString(), LastRestockDay, *StockSummary);
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 현재 상인 재고와 마지막 재입고 날짜를 게임 인스턴스의 저장용 캐시에 기록한다.
void AMerchantNPC::RecordPersistentStock()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 거래 알림이 액터를 제거하더라도 최종 재고는 GI에 남긴다.
    // 초기화되지 않은 재고를 저장 캐시에 덮어쓰지 않는다.
    if (!bStockInitialized) return;
    // 게임 인스턴스가 유효할 때만 저장용 재고를 기록한다.
    if (UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>())
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 현재 재고와 마지막 재입고 날짜를 상인 식별자로 저장 캐시에 반영한다.
        GI->RecordMerchantStock(MerchantID, Inventory, LastRestockDay);
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 열려 있는 거래 창이 목록을 다시 그리도록 재고 변경을 알린다.
    OnStockChanged.Broadcast(this);
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 플레이 시작 시 부모 초기화와 이 클래스의 시작 준비를 수행한다.
void AMerchantNPC::BeginPlay()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 부모 클래스의 플레이 시작 초기화를 먼저 수행한다.
    Super::BeginPlay();
    // 블루프린트 기본값과 BeginPlay 뒤에 복원하되 항구 연결·제안 요청보다 먼저 처리한다.
    // 상인 식별자 중복을 검사하고 저장 재고·재입고 날짜를 복원하거나 처음 등록한다.
    InitializePersistentStock();
    // 날짜 이벤트를 연결하거나 해제할 시간 서브시스템이 있는지 확인한다.
    if (UWorldTimeSubsystem* Time = GetGameInstance() ? GetGameInstance()->GetSubsystem<UWorldTimeSubsystem>() : nullptr)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 날짜 변경 시 재입고를 실행하도록 동적 이벤트에 구독한다.
        Time->OnGameDayChanged.AddDynamic(this, &AMerchantNPC::HandleGameDayChanged);
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 배치 액터들의 BeginPlay가 끝난 뒤 연결하며 앞서 입항했다면 기존 겹침도 반영한다.
    // 다른 배치 액터의 초기화 뒤 다음 틱에 소속 항구를 연결하도록 예약한다.
    PortBindingTimer = GetWorldTimerManager().SetTimerForNextTick(this, &AMerchantNPC::BindHomePort);
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 플레이 종료 사유를 받아 위젯·타이머·이벤트 구독 등 수명 관련 상태를 정리한다.
void AMerchantNPC::EndPlay(const EEndPlayReason::Type EndPlayReason)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 종료를 시작했음을 표시해 새 요청과 상태 통지를 막는다.
    bMerchantEndingPlay = true;
    // 소속 항구 연결 예약을 해제한다.
    GetWorldTimerManager().ClearTimer(PortBindingTimer);
    // 소속 항구의 이벤트 구독을 해제하고 방문 중 임시 상태를 정리한다.
    UnbindHomePort();
    // 날짜 이벤트를 연결하거나 해제할 시간 서브시스템이 있는지 확인한다.
    if (UWorldTimeSubsystem* Time = GetGameInstance() ? GetGameInstance()->GetSubsystem<UWorldTimeSubsystem>() : nullptr)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 날짜 변경 시 재입고 이벤트의 동적 구독을 해제한다.
        Time->OnGameDayChanged.RemoveDynamic(this, &AMerchantNPC::HandleGameDayChanged);
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 정리 후 부모 클래스에도 플레이 종료 사유를 전달한다.
    Super::EndPlay(EndPlayReason);
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 고유한 소속 항구를 찾아 입출항 이벤트를 구독하고 기존 겹침도 방문으로 반영한다.
void AMerchantNPC::BindHomePort()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 재고 복원과 상인·항구 식별자가 준비되지 않았다면 항구 연결을 막는다.
    if (!bStockInitialized || MerchantID.IsNone() || HomePortID.IsNone())
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 상인 방문·제안·거래 처리의 현재 결과와 식별 정보를 지정한 로그 수준으로 출력한다.
        UE_LOG(LogMerchantOffer, Warning, TEXT("[MerchantOffer] %s requires initialized stock, unique MerchantID and HomePortID; offers disabled."), *GetName());
        // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
        return;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 현재 월드의 모든 상인 액터를 순회해 식별자 중복을 찾는다.
    for (TActorIterator<AMerchantNPC> It(GetWorld()); It; ++It)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 자기 자신이 아닌 상인이 같은 저장 식별자를 사용하는지 확인한다.
        if (*It != this && It->MerchantID == MerchantID)
        // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
        {
            // 상인 방문·제안·거래 처리의 현재 결과와 식별 정보를 지정한 로그 수준으로 출력한다.
            UE_LOG(LogMerchantOffer, Error, TEXT("[MerchantOffer] Duplicate MerchantID=%s (%s / %s); offers disabled."),
                // 앞선 진단 로그에 상인 식별자·액터 이름를 인자로 전달한다.
                *MerchantID.ToString(), *GetName(), *It->GetName());
            // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
            return;
        // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
        }
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 소속 식별자에 맞는 유일한 항구를 찾기 위한 참조를 초기화한다.
    APortArea* MatchingPort = nullptr;
    // 현재 월드의 항구 영역 액터들을 순회한다.
    for (TActorIterator<APortArea> It(GetWorld()); It; ++It)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 소속 항구 식별자가 다른 항구는 건너뛴다.
        if (It->PortID != HomePortID) continue;
        // 이미 찾은 항구 외에 같은 식별자의 항구가 더 있는지 검사한다.
        if (MatchingPort)
        // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
        {
            // 상인 방문·제안·거래 처리의 현재 결과와 식별 정보를 지정한 로그 수준으로 출력한다.
            UE_LOG(LogMerchantOffer, Error, TEXT("[MerchantOffer] Duplicate PortID=%s; offers disabled for %s."),
                // 앞선 진단 로그에 상인 식별자·소속 항구를 인자로 전달한다.
                *HomePortID.ToString(), *MerchantID.ToString());
            // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
            return;
        // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
        }
        // 소속 식별자와 일치하는 항구를 연결 후보로 기억한다.
        MatchingPort = *It;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 소속 항구 또는 입항 감지 영역이 없으면 연결을 중단한다.
    if (!MatchingPort || !MatchingPort->ArrivalArea)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 상인 방문·제안·거래 처리의 현재 결과와 식별 정보를 지정한 로그 수준으로 출력한다.
        UE_LOG(LogMerchantOffer, Warning, TEXT("[MerchantOffer] No placed PortArea for HomePortID=%s Merchant=%s."),
            // 앞선 진단 로그에 상인 식별자·소속 항구를 인자로 전달한다.
            *HomePortID.ToString(), *MerchantID.ToString());
        // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
        return;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 찾은 소속 항구를 약한 참조로 보관한다.
    BoundPort = MatchingPort;
    // 항구 입항 시 방문 시작를 실행하도록 동적 이벤트에 구독한다.
    MatchingPort->OnPortEntered.AddDynamic(this, &AMerchantNPC::HandlePortEntered);
    // 항구 출항 시 방문 정리를 실행하도록 동적 이벤트에 구독한다.
    MatchingPort->OnPortExited.AddDynamic(this, &AMerchantNPC::HandlePortExited);
    // 항구 제거 시 연결 해제를 실행하도록 동적 이벤트에 구독한다.
    MatchingPort->OnEndPlay.AddDynamic(this, &AMerchantNPC::HandlePortEndPlay);
    // 상인 방문·제안·거래 처리의 현재 결과와 식별 정보를 지정한 로그 수준으로 출력한다.
    UE_LOG(LogMerchantOffer, Log, TEXT("[MerchantOffer] Bound Merchant=%s Port=%s"), *MerchantID.ToString(), *HomePortID.ToString());

    // 항구 감지 영역에 겹친 플레이어 배 액터들을 받을 배열을 준비한다.
    TArray<AActor*> Ships;
    // 연결 직전에 항구에 들어와 있던 플레이어 배들을 직접 조회한다.
    MatchingPort->ArrivalArea->GetOverlappingActors(Ships, APlayerShipPawn::StaticClass());
    // 조회한 플레이어 배 액터들을 방문 초기화에 하나씩 반영한다.
    for (AActor* Actor : Ships)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 기존 겹침 배도 일반 입항 처리와 같은 경로에 전달한다.
        HandlePortEntered(HomePortID, Cast<APlayerShipPawn>(Actor));
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 소속 항구의 이벤트 구독을 해제하고 방문 중 임시 상태를 정리한다.
void AMerchantNPC::UnbindHomePort()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 연결한 항구가 아직 유효할 때만 이벤트 구독을 해제한다.
    if (APortArea* Port = BoundPort.Get())
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 항구 입항 시 방문 시작 이벤트의 동적 구독을 해제한다.
        Port->OnPortEntered.RemoveDynamic(this, &AMerchantNPC::HandlePortEntered);
        // 항구 출항 시 방문 정리 이벤트의 동적 구독을 해제한다.
        Port->OnPortExited.RemoveDynamic(this, &AMerchantNPC::HandlePortExited);
        // 항구 제거 시 연결 해제 이벤트의 동적 구독을 해제한다.
        Port->OnEndPlay.RemoveDynamic(this, &AMerchantNPC::HandlePortEndPlay);
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 더 이상 연결하지 않는 소속 항구의 약한 참조를 비운다.
    BoundPort.Reset();
    // 수락 퀘스트는 보존하고 현재 방문의 제안·타이머·배 추적 정보를 정리한다.
    EndPortVisit();
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 항구 복원 중이 아니며 소속 항구 감지 영역 안에 유효한 플레이어 배가 있는지 검사한다.
bool AMerchantNPC::HasShipInHomePort() const
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 퀘스트·방문 복원 상태를 조회할 읽기 전용 게임 인스턴스 참조를 가져온다.
    const UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    // 저장된 항구 배치를 복원 중이면 방문 배가 준비된 것으로 판단하지 않는다.
    if (GI && GI->IsPortRestorePending()) return false;
    // 적 함선과 교전·추격 중이면 입항이 보류되므로 방문 배가 없는 것으로 판단한다.
    if (const UNavalCombatSubsystem* NavalCombat = GetWorld() ? GetWorld()->GetSubsystem<UNavalCombatSubsystem>() : nullptr; NavalCombat && NavalCombat->IsPlayerInCombat()) return false;
    // 현재 연결된 항구의 유효한 객체를 조회한다.
    const APortArea* Port = BoundPort.Get();
    // 항구 참조·소속 식별자·입항 영역이 유효하지 않으면 방문을 인정하지 않는다.
    if (!Port || Port->PortID != HomePortID || !Port->ArrivalArea)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 조건 미충족 또는 처리 실패를 호출자에게 알린다.
        return false;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 항구 감지 영역에 겹친 플레이어 배 액터들을 받을 배열을 준비한다.
    TArray<AActor*> Ships;
    // 항구 영역 안의 현재 플레이어 배 겹침을 새로 조회한다.
    Port->ArrivalArea->GetOverlappingActors(Ships, APlayerShipPawn::StaticClass());
    // 실제로 유효한 플레이어 배가 하나라도 겹치면 방문 조건을 만족한다.
    return Ships.ContainsByPredicate([](const AActor* Ship) { return IsValid(Ship); });
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 소속 항구에 들어온 배를 추적하고 새 방문이면 번호를 갱신해 제안을 준비한다.
void AMerchantNPC::HandlePortEntered(FName PortID, APlayerShipPawn* Ship)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // BindHomePort는 PortArea 입항 이벤트보다 먼저 기존 겹침을 직접 조회할 수도 있다.
    // 퀘스트·방문 복원 상태를 조회할 읽기 전용 게임 인스턴스 참조를 가져온다.
    const UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    // 저장 복원 중의 임시 배치 겹침은 새 방문으로 처리하지 않는다.
    if (GI && GI->IsPortRestorePending()) return;
    // 종료 중·다른 항구·만료된 연결·유효하지 않은 배의 입항 알림을 무시한다.
    if (bMerchantEndingPlay || PortID != HomePortID || !BoundPort.IsValid() || !IsValid(Ship)) return;
    // 방문한 배를 수명에 안전한 약한 참조로 변환한다.
    const TWeakObjectPtr<APlayerShipPawn> WeakShip(Ship);
    // 같은 배의 중복 입항 알림이면 추적과 구독을 중복하지 않는다.
    if (!VisitingShips.Contains(WeakShip))
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 새로 방문한 배를 방문 집합에 추가한다.
        VisitingShips.Add(WeakShip);
        // 방문 배 제거 시 출항 처리를 실행하도록 동적 이벤트에 구독한다.
        Ship->OnEndPlay.AddDynamic(this, &AMerchantNPC::HandleVisitingShipEndPlay);
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 이미 진행 중인 방문이면 방문 번호와 제안을 다시 만들지 않는다.
    if (bIsPortVisitActive) return;

    // 새 항구 방문이 시작됐음을 표시한다.
    bIsPortVisitActive = true;
    // 새 방문마다 번호를 증가시켜 이전 UI 선택과 응답을 구분한다.
    ++VisitSerial;
    // 요청 번호를 바꿔 늦은 응답을 무효화하고 대기 제한 타이머를 해제한다.
    InvalidateOfferRequest();
    // 현재 미수락 제안 캐시를 빈 값으로 초기화한다.
    CachedOffer = FQuestData{};
    // 새 방문의 제안을 아직 시작하지 않은 상태로 초기화한다.
    OfferState = EMerchantOfferState::Inactive;
    // 상인 방문·제안·거래 처리의 현재 결과와 식별 정보를 지정한 로그 수준으로 출력한다.
    UE_LOG(LogMerchantOffer, Log, TEXT("[MerchantOffer] Visit started Merchant=%s Port=%s Visit=%d"),
        // 앞선 진단 로그에 상인 식별자·소속 항구·방문 번호를 인자로 전달한다.
        *MerchantID.ToString(), *HomePortID.ToString(), VisitSerial);
    // 입항은 제안만 준비하며 완료 거래는 별도의 명시적 상호작용에서 수행한다.
    // 방문·재고 상태를 확인한 뒤 방문당 한 번의 LLM 제안 생성과 대기 제한을 시작한다.
    PrepareVisitOffer();
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 떠난 배의 구독과 추적 정보를 제거하고 방문 배가 없으면 방문을 끝낸다.
void AMerchantNPC::HandlePortExited(FName PortID, APlayerShipPawn* Ship)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 소속 항구가 아니거나 배 참조가 없으면 출항 처리를 건너뛴다.
    if (PortID != HomePortID || !Ship) return;
    // 방문 배 제거 시 출항 처리 이벤트의 동적 구독을 해제한다.
    Ship->OnEndPlay.RemoveDynamic(this, &AMerchantNPC::HandleVisitingShipEndPlay);
    // 출항한 배를 현재 방문 집합에서 제거한다.
    VisitingShips.Remove(TWeakObjectPtr<APlayerShipPawn>(Ship));
    // 방문 배 집합을 순회하며 만료된 약한 참조를 정리한다.
    for (auto It = VisitingShips.CreateIterator(); It; ++It)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 이미 제거된 배의 만료 참조를 방문 집합에서 삭제한다.
        if (!It->IsValid()) It.RemoveCurrent();
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 방문 중인 배가 하나도 없으면 이번 항구 방문을 종료한다.
    if (VisitingShips.Num() == 0) EndPortVisit();
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 소속 항구가 제거되거나 플레이를 끝내면 항구 연결을 해제한다.
void AMerchantNPC::HandlePortEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 소속 항구의 이벤트 구독을 해제하고 방문 중 임시 상태를 정리한다.
    UnbindHomePort();
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 방문 중인 배의 제거를 출항 처리에 전달해 남은 방문 상태를 정리한다.
void AMerchantNPC::HandleVisitingShipEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 제거된 방문 배를 일반 출항 처리 경로로 전달한다.
    HandlePortExited(HomePortID, Cast<APlayerShipPawn>(Actor));
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 수락 퀘스트는 보존하고 현재 방문의 제안·타이머·배 추적 정보를 정리한다.
void AMerchantNPC::EndPortVisit()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 요청 번호를 바꿔 늦은 응답을 무효화하고 대기 제한 타이머를 해제한다.
    InvalidateOfferRequest();
    // 추적하던 모든 방문 배의 종료 이벤트를 정리하기 위해 순회한다.
    for (const TWeakObjectPtr<APlayerShipPawn>& Ship : VisitingShips)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 살아 있는 방문 배의 종료 이벤트에서 이 상인의 구독을 제거한다.
        if (Ship.IsValid()) Ship->OnEndPlay.RemoveDynamic(this, &AMerchantNPC::HandleVisitingShipEndPlay);
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 이번 방문에서 추적하던 배 목록을 비운다.
    VisitingShips.Empty();
    // 현재 미수락 제안 캐시를 빈 값으로 초기화한다.
    CachedOffer = FQuestData{};
    // 현재 방문이 종료됐음을 표시한다.
    bIsPortVisitActive = false;
    // 제안을 비활성 상태로 바꾸고 상태가 달라지면 구독자에게 알린다.
    SetOfferState(EMerchantOfferState::Inactive);
    // 출항하더라도 GI에 이미 수락한 퀘스트를 제거하지 않는다.
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 요청 번호를 바꿔 늦은 응답을 무효화하고 대기 제한 타이머를 해제한다.
void AMerchantNPC::InvalidateOfferRequest()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 요청 번호를 증가시켜 이전 비동기 응답을 무효화한다.
    ++RequestSerial;
    // 제안 생성 대기 제한 타이머를 해제한다.
    GetWorldTimerManager().ClearTimer(OfferTimeoutTimer);
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 제안 생성 대기가 끝나면 방문 유효성을 재검사하고 실패 상태로 전환한다.
void AMerchantNPC::HandleOfferTimeout()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 제안 대기 중인 유효한 방문에서만 시간 초과를 처리한다.
    if (OfferState != EMerchantOfferState::Loading || !bIsPortVisitActive) return;
    // 현재 소속 항구에 유효한 배가 남아 있지 않은지 검사한다.
    if (!HasShipInHomePort())
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 수락 퀘스트는 보존하고 현재 방문의 제안·타이머·배 추적 정보를 정리한다.
        EndPortVisit();
        // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
        return;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 요청 번호를 바꿔 늦은 응답을 무효화하고 대기 제한 타이머를 해제한다.
    InvalidateOfferRequest();
    // 상인 방문·제안·거래 처리의 현재 결과와 식별 정보를 지정한 로그 수준으로 출력한다.
    UE_LOG(LogMerchantOffer, Warning, TEXT("[MerchantOffer] Timeout Merchant=%s Visit=%d; leave and return to request again."),
        // 앞선 진단 로그에 상인 식별자·방문 번호를 인자로 전달한다.
        *MerchantID.ToString(), VisitSerial);
    // 제안을 실패 상태로 바꾸고 상태가 달라지면 구독자에게 알린다.
    SetOfferState(EMerchantOfferState::Failed);
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 제안 상태가 달라진 경우 값을 바꾸고 종료 중이 아니라면 UI에 통지한다.
void AMerchantNPC::SetOfferState(EMerchantOfferState NewState)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 상태가 같으면 중복 UI 알림을 발생시키지 않는다.
    if (OfferState == NewState) return;
    // 현재 제안 상태를 요청받은 새 값으로 갱신한다.
    OfferState = NewState;
    // 상인이 종료 중이 아닐 때만 상태 변경을 구독자에게 알린다.
    if (!bMerchantEndingPlay) OnOfferChanged.Broadcast(this);
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 지난 재입고 날짜 이후에만 경과 일수의 생산량을 반영하고 새 재고를 기록한다.
void AMerchantNPC::HandleGameDayChanged(int32 NewDay)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 퀘스트와 저장 상태를 관리하는 게임 인스턴스를 가져온다.
    UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    // 관리자·재고·생존 상태가 유효하고 지난 재입고 이후 날짜일 때만 생산을 반영한다.
    if (!GI || !bStockInitialized || bMerchantEndingPlay || NewDay <= LastRestockDay)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
        return;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // FTradeGoodData(DT_TradeGoods)에서 전체 교역품의 BaseProduction / MaxStock을 받아 리필.
    // 품목별 일일 기본 생산량을 받을 조회 맵을 준비한다.
    TMap<FName, int32> BaseProdLookup;
    // 품목별 최대 재고를 받을 조회 맵을 준비한다.
    TMap<FName, int32> MaxStockLookup;
    // 교역품 데이터 테이블에서 생산량과 최대 재고 맵을 받아온다.
    GI->GetTradeLookupMaps(BaseProdLookup, MaxStockLookup);

    // 마지막 재입고 뒤 실제 지난 날 수를 구한다.
    const int32 DaysElapsed = NewDay - LastRestockDay;
    // 오래 비운 경우 앞쪽 날들은 생산만 한 번에 처리하고 최근 60일만 하루 단위로 계산한다.
    const int32 PerDayCount = FMath::Min(DaysElapsed, 60);
    // 하루 단위로 계산하지 않는 앞쪽 날들의 생산을 한 번에 반영한다.
    if (DaysElapsed > PerDayCount)
    {
        Inventory.RefillOnArrival(DaysElapsed - PerDayCount, BaseProdLookup, MaxStockLookup);
    }

    // 재고를 예약분 아래로 내리지 않고 줄이는 처리를 정의한다.
    auto ConsumeStock = [this](FName ItemID, int64 Amount)
    {
        // 재고에 없는 품목이나 0 이하 양은 건너뛴다.
        int32* Stock = Inventory.ItemStock.Find(ItemID);
        if (!Stock || Amount <= 0) return;
        // 수락된 처분 의뢰가 예약한 수량 아래로는 줄이지 않는다.
        const int32 Floor = FMath::Min(*Stock, GetReservedForAcceptedSellQuest(ItemID));
        // 양만큼 빼되 하한을 지킨다.
        *Stock = static_cast<int32>(FMath::Max<int64>(Floor, static_cast<int64>(*Stock) - Amount));
    };

    // 랜덤 시드에 쓸 상인 식별 해시를 문자열 기준으로 구해 실행마다 같게 한다.
    const uint32 MerchantHash = GetTypeHash(MerchantID.ToString());
    // 수요 급증 결과를 로그로 남길 문자열을 준비한다.
    FString SurgeLog;
    // 남은 날들을 하루씩 처리한다.
    for (int32 Day = NewDay - PerDayCount + 1; Day <= NewDay; ++Day)
    {
        // 이 날에 랜덤 경제를 적용할지 정한다.
        const bool bRandomDay = bRandomDailyEconomy && Day >= RandomEconomyStartDay;
        // 상인과 날짜로 이 날의 시드를 만든다.
        const uint32 DaySeed = HashCombine(MerchantHash, GetTypeHash(Day));

        // 이 날의 생산량 표를 준비한다.
        TMap<FName, int32> DayProd = BaseProdLookup;
        // 랜덤 날이면 이 상인이 다루는 품목의 생산량을 흔든다.
        if (bRandomDay && ProductionRandomRange > 0.f)
        {
            for (const TPair<FName, int32>& Item : Inventory.ItemStock)
            {
                // 데이터에 생산량이 있는 품목만 흔든다.
                int32* Prod = DayProd.Find(Item.Key);
                if (!Prod) continue;
                // 품목마다 독립된 시드로 (1 ± 범위)배를 뽑는다.
                FRandomStream ProdRandom(static_cast<int32>(HashCombine(DaySeed, GetTypeHash(Item.Key.ToString()))));
                const float Scale = ProdRandom.FRandRange(1.f - ProductionRandomRange, 1.f + ProductionRandomRange);
                *Prod = FMath::Max(0, FMath::RoundToInt(static_cast<float>(*Prod) * Scale));
            }
        }
        // 하루치 생산을 더하고 최대 재고로 자른다.
        Inventory.RefillOnArrival(1, DayProd, MaxStockLookup);

        // 고정 하루 소비량을 적용한다.
        for (const TPair<FName, int32>& Use : DailyConsumption)
        {
            ConsumeStock(Use.Key, Use.Value);
        }

        // 랜덤 날이면 재고 품목 하나에 수요 급증을 일으킨다.
        if (bRandomDay && Inventory.ItemStock.Num() > 0)
        {
            // 저장 순서와 상관없이 같은 품목을 고르도록 이름순으로 정렬한다.
            TArray<FName> Keys;
            Inventory.ItemStock.GetKeys(Keys);
            Keys.Sort([](const FName& A, const FName& B) { return A.ToString() < B.ToString(); });
            // 이 날의 급증 품목과 양을 뽑는다.
            FRandomStream SurgeRandom(static_cast<int32>(HashCombine(DaySeed, 0x51A7E5u)));
            const FName Pick = Keys[SurgeRandom.RandRange(0, Keys.Num() - 1)];
            const int32 PickMax = FMath::Max(1, MaxStockLookup.Contains(Pick) ? MaxStockLookup[Pick] : 50);
            const float MinRatio = FMath::Min(DemandSurgeMinRatio, DemandSurgeMaxRatio);
            const float MaxRatio = FMath::Max(DemandSurgeMinRatio, DemandSurgeMaxRatio);
            const int32 Amount = FMath::RoundToInt(static_cast<float>(PickMax) * SurgeRandom.FRandRange(MinRatio, MaxRatio));
            // 급증 양만큼 소비한다.
            ConsumeStock(Pick, Amount);
            // 로그에 남긴다.
            SurgeLog += FString::Printf(TEXT("Day%d %s-%d "), Day, *Pick.ToString(), Amount);
        }
    }
    // 수요 급증이 있었으면 진단 로그로 남긴다.
    if (!SurgeLog.IsEmpty())
    {
        UE_LOG(LogTemp, Log, TEXT("[%s] 수요 급증: %s"), *MerchantID.ToString(), *SurgeLog);
    }
    // 재입고가 반영된 날짜를 기록해 같은 날 중복 생산을 막는다.
    LastRestockDay = NewDay;
    // 현재 상인 재고와 마지막 재입고 날짜를 게임 인스턴스의 저장용 캐시에 기록한다.
    RecordPersistentStock();

    // 재입고 결과를 진단 로그로 보여 줄 문자열을 준비한다.
    FString StockStr;
    // 상인 재고 맵의 품목과 수량을 하나씩 읽는다.
    for (const auto& Pair : Inventory.ItemStock)
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 현재 품목과 수량을 재입고 요약 문자열에 추가한다.
        StockStr += FString::Printf(TEXT("%s=%d "), *Pair.Key.ToString(), Pair.Value);
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
    // 대화 진행 또는 재고 갱신의 현재 결과를 지정한 로그 수준으로 출력한다.
    UE_LOG(LogTemp, Log, TEXT("[%s] Day %d 재고 리필 (교역품 데이터 %d행) → 재고: %s"),
        // 앞선 진단 로그에 상인 식별자·재고 결과·날짜를 인자로 전달한다.
        *MerchantID.ToString(), NewDay, BaseProdLookup.Num(), *StockStr);
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// ==== 직접 매매 ====

// 수락된 처분 의뢰가 예약한 품목 수량을 반환하는 함수의 구현을 정의한다.
int32 AMerchantNPC::GetReservedForAcceptedSellQuest(FName ItemID) const
{
    // 게임 인스턴스를 프로젝트 타입으로 조회한다.
    const UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    // 게임 인스턴스가 없으면 예약분이 없다.
    if (!GI) return 0;
    // 예약 수량 합계를 0으로 시작한다.
    int32 Reserved = 0;
    // 수락한 활성 의뢰를 차례로 검사한다.
    for (const FQuestData& Quest : GI->GetActiveQuests())
    {
        // 이 상인의 수락된 처분(플레이어 구매) 의뢰가 같은 품목인지 확인한다.
        if (Quest.GiverMerchantID == MerchantID && Quest.QuestState == EQuestState::Accepted &&
            // 처분 의뢰이고 같은 품목인지 확인한다.
            Quest.QuestType == EQuestType::Sell && Quest.TargetItemID == ItemID)
        {
            // 의뢰 수량을 예약분에 더한다.
            Reserved += FMath::Max(0, Quest.TargetAmount);
        }
    }
    // 예약 수량 합계를 반환한다.
    return Reserved;
}

// 현재 재고 비율을 계산하는 함수의 구현을 정의한다.
float AMerchantNPC::GetStockRatio(FName ItemID) const
{
    // 게임 인스턴스를 프로젝트 타입으로 조회한다.
    const UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    // 최대 재고를 조회하고 없으면 기본값 50을 쓴다.
    const int32 MaxStock = GI ? FMath::Max(1, GI->GetItemMaxStock(ItemID)) : 50;
    // 현재 재고를 조회한다.
    const int32 Stock = Inventory.ItemStock.FindRef(ItemID);
    // 재고 비율을 0~1로 제한해 반환한다.
    return FMath::Clamp(static_cast<float>(Stock) / static_cast<float>(MaxStock), 0.f, 1.f);
}

// 지금 거래할 수 있는지 확인하는 함수의 구현을 정의한다.
bool AMerchantNPC::CanTradeNow(FString& FailReason) const
{
    // 실패 이유를 비운다.
    FailReason.Reset();
    // 게임 인스턴스가 없으면 거래할 수 없다.
    if (!GetGameInstance<UStarizonGameInstance>())
    {
        // 시스템 오류 이유를 기록한다.
        FailReason = TEXT("거래 시스템을 찾지 못했습니다.");
        // 거래 불가를 반환한다.
        return false;
    }
    // 종료 중이거나 입항 중이 아니면 거래할 수 없다.
    if (bMerchantEndingPlay || !bIsPortVisitActive || !HasShipInHomePort())
    {
        // 입항 필요 이유를 기록한다.
        FailReason = TEXT("배가 이 항구에 정박해 있을 때만 거래할 수 있습니다.");
        // 거래 불가를 반환한다.
        return false;
    }
    // 재고 복원이 끝나지 않았으면 거래할 수 없다.
    if (!bStockInitialized)
    {
        // 재고 준비 중 이유를 기록한다.
        FailReason = TEXT("상인 재고를 준비하는 중입니다.");
        // 거래 불가를 반환한다.
        return false;
    }
    // 다른 거래나 의뢰 제출을 처리 중이면 거래할 수 없다.
    if (bTradeInProgress || bQuestSubmissionInProgress)
    {
        // 처리 중 이유를 기록한다.
        FailReason = TEXT("이전 거래를 처리하는 중입니다.");
        // 거래 불가를 반환한다.
        return false;
    }
    // 거래 가능을 반환한다.
    return true;
}

// 1개 구매가를 계산하는 함수의 구현을 정의한다.
int32 AMerchantNPC::GetBuyPrice(FName ItemID) const
{
    // 게임 인스턴스를 프로젝트 타입으로 조회한다.
    const UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    // 시스템이 없거나 이 상인이 취급하지 않는 품목이면 0을 반환한다.
    if (!GI || ItemID.IsNone() || !Inventory.ItemStock.Contains(ItemID)) return 0;
    // 재고가 적을수록 비싸지는 배율을 계산한다.
    const float Multiplier = FMath::Max(0.1f, BuyPriceMaxMultiplier - BuyPriceStockDiscount * GetStockRatio(ItemID));
    // 기준가에 배율을 곱해 반올림하고 최소 1로 반환한다.
    return FMath::Max(1, FMath::RoundToInt(static_cast<float>(GI->GetItemBasePrice(ItemID)) * Multiplier));
}

// 1개 판매가를 계산하는 함수의 구현을 정의한다.
int32 AMerchantNPC::GetSellPrice(FName ItemID) const
{
    // 현재 구매가를 구한다.
    const int32 BuyPrice = GetBuyPrice(ItemID);
    // 취급하지 않는 품목이면 0을 반환한다.
    if (BuyPrice <= 0) return 0;
    // 구매가에 판매 비율을 곱해 내림하고 최소 1로 반환한다.
    return FMath::Max(1, FMath::FloorToInt(static_cast<float>(BuyPrice) * SellPriceRatio));
}

// 최대 구매 수량을 계산하는 함수의 구현을 정의한다.
int32 AMerchantNPC::GetMaxBuyAmount(FName ItemID) const
{
    // 거래 불가 이유를 받을 문자열을 준비한다.
    FString Unused;
    // 지금 거래할 수 없으면 0을 반환한다.
    if (!CanTradeNow(Unused)) return 0;
    // 1개 구매가를 구한다.
    const int32 Price = GetBuyPrice(ItemID);
    // 취급하지 않는 품목이면 0을 반환한다.
    if (Price <= 0) return 0;
    // 처분 의뢰 예약분을 뺀 구매 가능 재고를 구한다.
    const int32 Available = FMath::Max(0, Inventory.ItemStock.FindRef(ItemID) - GetReservedForAcceptedSellQuest(ItemID));
    // 인벤토리 서브시스템을 조회한다.
    const UInventorySubsystem* Inv = GetGameInstance() ? GetGameInstance()->GetSubsystem<UInventorySubsystem>() : nullptr;
    // 보유 골드로 살 수 있는 수량을 구한다.
    const int32 Affordable = Inv ? Inv->GetItemCount(TEXT("gold")) / Price : 0;
    // 둘 중 작은 값을 반환한다.
    return FMath::Min(Available, Affordable);
}

// 최대 판매 수량을 계산하는 함수의 구현을 정의한다.
int32 AMerchantNPC::GetMaxSellAmount(FName ItemID) const
{
    // 거래 불가 이유를 받을 문자열을 준비한다.
    FString Unused;
    // 지금 거래할 수 없거나 골드이거나 취급하지 않는 품목이면 0을 반환한다.
    if (!CanTradeNow(Unused) || ItemID == FName(TEXT("gold")) || GetSellPrice(ItemID) <= 0) return 0;
    // 게임 인스턴스를 프로젝트 타입으로 조회한다.
    const UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    // 인벤토리 서브시스템을 조회한다.
    const UInventorySubsystem* Inv = GI ? GI->GetSubsystem<UInventorySubsystem>() : nullptr;
    // 시스템이 없으면 0을 반환한다.
    if (!GI || !Inv) return 0;
    // 판매 한도(최대 재고 × 판매 한도 배수)까지 남은 여유를 구한다.
    const int32 Capacity = FMath::Max(0, FMath::FloorToInt(static_cast<float>(GI->GetItemMaxStock(ItemID)) * SellCapacityMultiplier) - Inventory.ItemStock.FindRef(ItemID));
    // 플레이어 보유량과 여유 중 작은 값을 반환한다.
    return FMath::Min(Inv->GetItemCount(ItemID), Capacity);
}

// 플레이어가 상인에게서 사는 함수의 구현을 정의한다.
bool AMerchantNPC::BuyFromMerchant(FName ItemID, int32 Amount, int32& OutTotalPrice, FString& FailReason)
{
    // 출력 총액을 0으로 초기화한다.
    OutTotalPrice = 0;
    // 지금 거래할 수 없으면 실패한다.
    if (!CanTradeNow(FailReason)) return false;
    // 수량이 1 미만이면 실패한다.
    if (Amount < 1)
    {
        // 수량 오류 이유를 기록한다.
        FailReason = TEXT("수량을 1개 이상 선택하세요.");
        // 실패를 반환한다.
        return false;
    }
    // 1개 구매가를 구한다.
    const int32 Price = GetBuyPrice(ItemID);
    // 취급하지 않는 품목이면 실패한다.
    if (Price <= 0)
    {
        // 비취급 이유를 기록한다.
        FailReason = TEXT("이 상인이 팔지 않는 물품입니다.");
        // 실패를 반환한다.
        return false;
    }
    // 현재 재고를 조회한다.
    const int32 Stock = Inventory.ItemStock.FindRef(ItemID);
    // 처분 의뢰 예약분을 뺀 구매 가능 재고를 구한다.
    const int32 Available = FMath::Max(0, Stock - GetReservedForAcceptedSellQuest(ItemID));
    // 구매 가능 재고보다 많이 사려 하면 실패한다.
    if (Amount > Available)
    {
        // 재고 부족 이유를 기록한다.
        FailReason = FString::Printf(TEXT("재고가 부족합니다. (구매 가능 %d개)"), Available);
        // 실패를 반환한다.
        return false;
    }
    // 게임 인스턴스를 프로젝트 타입으로 조회한다.
    UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    // 인벤토리 서브시스템을 조회한다.
    UInventorySubsystem* Inv = GI ? GI->GetSubsystem<UInventorySubsystem>() : nullptr;
    // 시스템이 없으면 실패한다.
    if (!GI || !Inv)
    {
        // 시스템 오류 이유를 기록한다.
        FailReason = TEXT("인벤토리를 찾지 못했습니다.");
        // 실패를 반환한다.
        return false;
    }
    // 총액을 넘침 없이 계산한다.
    const int64 Total64 = static_cast<int64>(Price) * Amount;
    // 보유 골드를 조회한다.
    const int32 Gold = Inv->GetItemCount(TEXT("gold"));
    // 골드가 부족하면 실패한다.
    if (Total64 > Gold)
    {
        // 골드 부족 이유를 기록한다.
        FailReason = FString::Printf(TEXT("골드가 부족합니다. (필요 %lld / 보유 %d)"), Total64, Gold);
        // 실패를 반환한다.
        return false;
    }
    // 확정된 총액을 정수로 보관한다.
    const int32 Total = static_cast<int32>(Total64);
    // 중첩 거래를 막는다.
    bTradeInProgress = true;
    // 골드·물품·재고 변경을 한 번의 저장으로 묶는다.
    GI->BeginProgressUpdate();
    // 함수가 끝날 때 저장 묶음과 거래 표시를 해제한다.
    ON_SCOPE_EXIT { GI->EndProgressUpdate(); bTradeInProgress = false; };
    // 골드를 차감하지 못하면 실패한다.
    if (!Inv->RemoveItem(TEXT("gold"), Total))
    {
        // 차감 실패 이유를 기록한다.
        FailReason = TEXT("골드를 차감하지 못했습니다.");
        // 실패를 반환한다.
        return false;
    }
    // 물품을 교역품으로 지급한다.
    Inv->AddItem(ItemID, Amount, true);
    // 상인 재고를 줄인다.
    Inventory.ItemStock.FindOrAdd(ItemID) = FMath::Max(0, Stock - Amount);
    // 재고 변경 알림을 받은 화면이 다음 거래 가능 수량을 바로 조회할 수 있게 처리 표시를 먼저 푼다.
    bTradeInProgress = false;
    // 저장용 재고를 기록하고 재고 변경을 알린다.
    RecordPersistentStock();
    // 출력 총액을 설정한다.
    OutTotalPrice = Total;
    // 거래 결과를 로그에 남긴다.
    UE_LOG(LogMerchantOffer, Log, TEXT("[MerchantTrade] Buy Merchant=%s Item=%s x%d Unit=%d Total=%d Stock=%d"),
        // 상인·품목·수량·단가·총액·남은 재고를 로그 인자로 전달한다.
        *MerchantID.ToString(), *ItemID.ToString(), Amount, Price, Total, Inventory.ItemStock.FindRef(ItemID));
    // 성공을 반환한다.
    return true;
}

// 플레이어가 상인에게 파는 함수의 구현을 정의한다.
bool AMerchantNPC::SellToMerchant(FName ItemID, int32 Amount, int32& OutTotalPrice, FString& FailReason)
{
    // 출력 총액을 0으로 초기화한다.
    OutTotalPrice = 0;
    // 지금 거래할 수 없으면 실패한다.
    if (!CanTradeNow(FailReason)) return false;
    // 수량이 1 미만이면 실패한다.
    if (Amount < 1)
    {
        // 수량 오류 이유를 기록한다.
        FailReason = TEXT("수량을 1개 이상 선택하세요.");
        // 실패를 반환한다.
        return false;
    }
    // 1개 판매가를 구한다.
    const int32 Price = GetSellPrice(ItemID);
    // 골드이거나 취급하지 않는 품목이면 실패한다.
    if (ItemID == FName(TEXT("gold")) || Price <= 0)
    {
        // 비취급 이유를 기록한다.
        FailReason = TEXT("이 상인이 사지 않는 물품입니다.");
        // 실패를 반환한다.
        return false;
    }
    // 게임 인스턴스를 프로젝트 타입으로 조회한다.
    UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    // 인벤토리 서브시스템을 조회한다.
    UInventorySubsystem* Inv = GI ? GI->GetSubsystem<UInventorySubsystem>() : nullptr;
    // 시스템이 없으면 실패한다.
    if (!GI || !Inv)
    {
        // 시스템 오류 이유를 기록한다.
        FailReason = TEXT("인벤토리를 찾지 못했습니다.");
        // 실패를 반환한다.
        return false;
    }
    // 플레이어 보유량을 조회한다.
    const int32 Have = Inv->GetItemCount(ItemID);
    // 보유량보다 많이 팔려 하면 실패한다.
    if (Amount > Have)
    {
        // 보유 부족 이유를 기록한다.
        FailReason = FString::Printf(TEXT("보유 수량이 부족합니다. (보유 %d개)"), Have);
        // 실패를 반환한다.
        return false;
    }
    // 현재 재고를 조회한다.
    const int32 Stock = Inventory.ItemStock.FindRef(ItemID);
    // 판매 한도(최대 재고 × 판매 한도 배수)까지 남은 여유를 구한다.
    const int32 Capacity = FMath::Max(0, FMath::FloorToInt(static_cast<float>(GI->GetItemMaxStock(ItemID)) * SellCapacityMultiplier) - Stock);
    // 여유보다 많이 팔려 하면 실패한다.
    if (Amount > Capacity)
    {
        // 상인 재고 한도 이유를 기록한다.
        FailReason = FString::Printf(TEXT("상인이 더 받을 수 없습니다. (최대 %d개)"), Capacity);
        // 실패를 반환한다.
        return false;
    }
    // 총액을 넘침 없이 계산해 정수 범위로 제한한다.
    const int32 Total = static_cast<int32>(FMath::Min<int64>(static_cast<int64>(Price) * Amount, MAX_int32));
    // 중첩 거래를 막는다.
    bTradeInProgress = true;
    // 물품·골드·재고 변경을 한 번의 저장으로 묶는다.
    GI->BeginProgressUpdate();
    // 함수가 끝날 때 저장 묶음과 거래 표시를 해제한다.
    ON_SCOPE_EXIT { GI->EndProgressUpdate(); bTradeInProgress = false; };
    // 물품을 차감하지 못하면 실패한다.
    if (!Inv->RemoveItem(ItemID, Amount))
    {
        // 차감 실패 이유를 기록한다.
        FailReason = TEXT("물품을 차감하지 못했습니다.");
        // 실패를 반환한다.
        return false;
    }
    // 골드를 화폐로 지급한다.
    Inv->AddItem(TEXT("gold"), Total, false);
    // 상인 재고를 늘린다.
    Inventory.ItemStock.FindOrAdd(ItemID) = Stock + Amount;
    // 재고 변경 알림을 받은 화면이 다음 거래 가능 수량을 바로 조회할 수 있게 처리 표시를 먼저 푼다.
    bTradeInProgress = false;
    // 저장용 재고를 기록하고 재고 변경을 알린다.
    RecordPersistentStock();
    // 출력 총액을 설정한다.
    OutTotalPrice = Total;
    // 거래 결과를 로그에 남긴다.
    UE_LOG(LogMerchantOffer, Log, TEXT("[MerchantTrade] Sell Merchant=%s Item=%s x%d Unit=%d Total=%d Stock=%d"),
        // 상인·품목·수량·단가·총액·새 재고를 로그 인자로 전달한다.
        *MerchantID.ToString(), *ItemID.ToString(), Amount, Price, Total, Inventory.ItemStock.FindRef(ItemID));
    // 성공을 반환한다.
    return true;
}
