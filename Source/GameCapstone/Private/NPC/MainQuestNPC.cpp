// 프로젝트 설정의 설명 페이지에서 저작권 고지를 작성한다.


// NPC/MainQuestNPC.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "NPC/MainQuestNPC.h"
// Misc/FileHelper.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Misc/FileHelper.h"
// Dom/JsonObject.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Dom/JsonObject.h"
// Serialization/JsonSerializer.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Serialization/JsonSerializer.h"
// Misc/Paths.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "Misc/Paths.h"
// SystemManager/MainQuestManager.h에 선언된 자료형과 함수를 이 파일에서 사용한다.
#include "SystemManager/MainQuestManager.h"
// 빚 상환에 사용할 골드 보유량 조회와 차감을 사용한다.
#include "Player/InventorySubsystem.h"
// 골드 차감과 빚 변경을 하나의 진행 저장으로 묶는다.
#include "SystemManager/StarizonGameInstance.h"
// 모든 반환 경로에서 저장 묶음과 상환 처리 표시를 정리한다.
#include "Misc/ScopeExit.h"

// 지정한 JSON 파일에서 화자와 대사 배열을 읽어 대사 목록을 구성한다.
void AMainQuestNPC::LoadDialogueFromJson(FString FilePath)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{

    // 읽어 들인 JSON 파일의 원문 문자열을 준비한다.
    FString JsonString;
    // 지정 파일을 문자열로 읽고 실패하면 오류 처리로 들어간다.
    if (!FFileHelper::LoadFileToString(JsonString, *FilePath))
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 대사 JSON 읽기·파싱의 실패 사유를 지정한 로그 수준으로 출력한다.
        UE_LOG(LogTemp, Error, TEXT("LoadDialogueFromJson: 파일을 못 찾음 - %s"), *FilePath);
        // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
        return;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // 역직렬화한 최상위 JSON 객체의 공유 포인터를 준비한다.
    TSharedPtr<FJsonObject> JsonObject;
    // 파일 원문을 해석할 JSON 리더를 생성한다.
    TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonString);
    // JSON 역직렬화 실패 또는 유효하지 않은 객체를 검사한다.
    if (!FJsonSerializer::Deserialize(Reader, JsonObject) || !JsonObject.IsValid())
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 대사 JSON 읽기·파싱의 실패 사유를 지정한 로그 수준으로 출력한다.
        UE_LOG(LogTemp, Error, TEXT("LoadDialogueFromJson: JSON 파싱 실패"));
        // 현재 함수의 남은 처리를 중단하고 호출한 곳으로 돌아간다.
        return;
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }

    // JSON의 대사 배열을 참조할 포인터를 준비한다.
    const TArray<TSharedPtr<FJsonValue>>* LinesArray;
    // 최상위 JSON에서 lines 배열을 찾았을 때만 대사 목록을 구성한다.
    if (JsonObject->TryGetArrayField(TEXT("lines"), LinesArray))
    // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
    {
        // 읽어 온 대사 배열로 대체하기 전에 기존 대사 목록을 비운다.
        ScriptedLines.Empty();

        // 대사 배열의 각 JSON 항목을 순서대로 읽는다.
        for (const TSharedPtr<FJsonValue>& LineValue : *LinesArray)
        // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
        {
            // 현재 대사 항목을 JSON 객체로 해석한다.
            TSharedPtr<FJsonObject> LineObj = LineValue->AsObject();
            // 대사 항목이 유효한 객체일 때만 화자와 문장을 읽는다.
            if (LineObj.IsValid())
            // 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
            {
                // 현재 JSON 항목을 옮겨 담을 대사 한 줄 구조체를 만든다.
                FDialogueLine NewLine;
                // speaker 문자열을 대사의 화자 이름으로 읽는다.
                LineObj->TryGetStringField(TEXT("speaker"), NewLine.SpeakerName);
                // text 문자열을 대사의 실제 문장으로 읽는다.
                LineObj->TryGetStringField(TEXT("text"), NewLine.Text);
                // 읽은 대사를 재생 순서대로 목록 끝에 추가한다.
                ScriptedLines.Add(NewLine);
            // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
            }
        // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
        }
    // 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
    }
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 이 NPC의 식별자로 메인 퀘스트 관리자에 대화·보고를 위임한다.
void AMainQuestNPC::PlayDialogueSequence()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // 게임 인스턴스에서 메인 시나리오 진행 관리자를 조회한다.
    UMainQuestManager* QuestManager = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMainQuestManager>() : nullptr;
    // 관리자가 없으면 진행할 수 없다.
    if (!QuestManager) return;
    // 단계 조건 확인·대사 시작·납품 보고는 관리자가 처리하고, 대사 표시는 관리자 이벤트를 받는 위젯이 담당한다.
    QuestManager->HandleNPCInteraction(MainQuestNPCID);
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 이 NPC가 관리자에 설정된 채권자인지 확인한다.
bool AMainQuestNPC::IsDebtCreditor() const
{
    // 메인 퀘스트 관리자를 조회한다.
    const UMainQuestManager* MainQuest = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMainQuestManager>() : nullptr;
    // 관리자의 식별자 판정 결과를 반환한다.
    return MainQuest && MainQuest->IsDebtCreditor(MainQuestNPCID);
}

// 이 NPC에게 지금 빚을 갚을 수 있는지 확인한다.
bool AMainQuestNPC::CanRepayDebt() const
{
    // 메인 퀘스트 관리자를 조회한다.
    const UMainQuestManager* MainQuest = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMainQuestManager>() : nullptr;
    // 채권자·상환 단계·재진입 방지 조건을 모두 만족해야 상환을 허용한다.
    return MainQuest && MainQuest->IsDebtCreditor(MainQuestNPCID) && MainQuest->IsDebtRepaymentActive() && !bRepayInProgress;
}

// 관리자의 남은 빚을 상환 창에 전달한다.
int32 AMainQuestNPC::GetDebtRemaining() const
{
    // 메인 퀘스트 관리자를 조회한다.
    const UMainQuestManager* MainQuest = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMainQuestManager>() : nullptr;
    // 관리자가 없으면 표시할 빚이 없는 것으로 반환한다.
    return MainQuest ? MainQuest->GetDebtRemaining() : 0;
}

// 관리자의 빚 총액을 상환 창에 전달한다.
int32 AMainQuestNPC::GetDebtTotal() const
{
    // 메인 퀘스트 관리자를 조회한다.
    const UMainQuestManager* MainQuest = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMainQuestManager>() : nullptr;
    // 관리자가 없으면 표시할 총액이 없는 것으로 반환한다.
    return MainQuest ? MainQuest->GetDebtTotal() : 0;
}

// 이 NPC와 상호작용한 플레이어의 골드로 빚을 갚는다.
bool AMainQuestNPC::RepayDebt(int32 Amount, int32& OutPaid, FString& FailReason)
{
    // 출력 상환액을 0으로 초기화한다.
    OutPaid = 0;
    // 실패 이유를 비운다.
    FailReason.Reset();
    // 관리자에 설정된 채권자가 아니면 실패한다.
    if (!IsDebtCreditor())
    {
        // 대상 오류 이유를 기록한다.
        FailReason = TEXT("이 상인에게는 갚을 빚이 없습니다.");
        // 실패를 반환한다.
        return false;
    }
    // 골드 차감 알림에서 같은 상환이 중첩 호출되면 실패한다.
    if (bRepayInProgress)
    {
        // 중복 상환을 막은 이유를 기록한다.
        FailReason = TEXT("이미 빚을 상환하는 중입니다.");
        // 실패를 반환한다.
        return false;
    }
    // 게임 인스턴스를 프로젝트 타입으로 조회한다.
    UStarizonGameInstance* GI = GetGameInstance<UStarizonGameInstance>();
    // 인벤토리 서브시스템을 조회한다.
    UInventorySubsystem* Inv = GI ? GI->GetSubsystem<UInventorySubsystem>() : nullptr;
    // 메인 퀘스트 관리자를 조회한다.
    UMainQuestManager* MainQuest = GI ? GI->GetSubsystem<UMainQuestManager>() : nullptr;
    // 시스템이 없거나 상환 단계가 아니면 실패한다.
    if (!GI || !Inv || !MainQuest || !MainQuest->IsDebtRepaymentActive())
    {
        // 상환 불가 이유를 기록한다.
        FailReason = TEXT("지금은 빚을 갚을 수 없습니다.");
        // 실패를 반환한다.
        return false;
    }
    // 보유 골드를 조회한다.
    const int32 Gold = Inv->GetItemCount(TEXT("gold"));
    // 0 이하이면 가진 만큼, 아니면 요청액으로 정하고 남은 빚·보유 골드로 제한한다.
    const int32 Pay = FMath::Min3(Amount > 0 ? Amount : Gold, Gold, MainQuest->GetDebtRemaining());
    // 갚을 금액이 없으면 실패한다.
    if (Pay <= 0)
    {
        // 골드 부족 이유를 기록한다.
        FailReason = TEXT("갚을 골드가 없습니다.");
        // 실패를 반환한다.
        return false;
    }
    // 골드 차감 중 인벤토리 알림에 의한 중첩 상환을 막는다.
    bRepayInProgress = true;
    // 골드 차감과 빚 갱신을 한 번의 저장으로 묶는다.
    GI->BeginProgressUpdate();
    // 성공·실패 어느 반환 경로에서도 저장 묶음과 처리 표시를 정리한다.
    ON_SCOPE_EXIT
    {
        // 이 호출에서 시작한 진행 저장 묶음을 종료한다.
        GI->EndProgressUpdate();
        // 골드 차감 실패 경로에서도 상환 처리 표시를 해제한다.
        bRepayInProgress = false;
    };
    // 골드를 차감하지 못하면 실패한다.
    if (!Inv->RemoveItem(TEXT("gold"), Pay))
    {
        // 차감 실패 이유를 기록한다.
        FailReason = TEXT("골드를 차감하지 못했습니다.");
        // 실패를 반환한다.
        return false;
    }
    // 빚 변경 알림을 받은 화면이 상환 가능 여부를 바로 조회할 수 있게 처리 표시를 먼저 푼다.
    bRepayInProgress = false;
    // 메인 퀘스트의 남은 빚에 상환액을 반영한다.
    MainQuest->ApplyDebtPayment(Pay);
    // 출력 상환액을 설정한다.
    OutPaid = Pay;
    // 상환 결과를 로그에 남긴다.
    UE_LOG(LogTemp, Log, TEXT("[MainQuest] Debt repaid NPC=%s Paid=%d Remaining=%d"),
        // NPC 식별자·상환액·남은 빚을 로그 인자로 전달한다.
        *MainQuestNPCID.ToString(), Pay, MainQuest->GetDebtRemaining());
    // 성공을 반환한다.
    return true;
}

// 상호작용을 요청한 액터를 받아 NPC 대화 흐름을 시작한다.
void AMainQuestNPC::OnInteract_Implementation(AActor* InstigatorActor)
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{
    // ZoomToNPC() 먼저
    // 부모 NPC의 대화창 준비를 요청한 액터 정보와 함께 먼저 수행한다.
    Super::OnInteract_Implementation(InstigatorActor);

    // 부모의 대화창 준비 뒤 현재 메인 퀘스트 상태를 조회한다.
    UMainQuestManager* MainQuest = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMainQuestManager>() : nullptr;
    // 채권자 상환 단계이고 대사가 재생 중이 아니면 상환 창을 요청한다.
    if (MainQuest && IsDebtCreditor() && MainQuest->IsDebtRepaymentActive() && !MainQuest->IsDialogueActive())
    {
        // 블루프린트가 이 NPC의 상환 API를 사용하는 창을 열도록 알린다.
        OnDebtRepaymentRequested();
        // 상환 창 요청 뒤에는 대화 시퀀스를 중복 실행하지 않는다.
        return;
    }

    // 대화 시작 (첫 줄 출력)
    // 관리자에 이 NPC 상호작용을 전달한다.
    PlayDialogueSequence();

// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}

// 플레이 시작 시 부모 초기화와 이 클래스의 시작 준비를 수행한다.
void AMainQuestNPC::BeginPlay()
// 앞서 선언한 함수·형식 또는 조건 분기의 실행 범위를 연다.
{

    // 부모 클래스의 플레이 시작 초기화를 먼저 수행한다.
    Super::BeginPlay();

    // 식별자가 비어 있으면 단계 표와 연결되지 않으므로 경고한다.
    if (MainQuestNPCID.IsNone())
    {
        // 레벨 인스턴스에서 MainQuestNPCID를 지정하라고 안내한다.
        UE_LOG(LogTemp, Warning, TEXT("[MainQuest] %s has no MainQuestNPCID (expected e.g. King, GuildMaster)."), *GetName());
    }
// 현재 함수·형식 또는 조건 분기의 범위를 닫는다.
}
