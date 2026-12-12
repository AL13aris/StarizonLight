
// 저작권 표기는 프로젝트 설정의 설명 항목에서 작성한다.


// SystemManager/MainQuestManager.h의 타입과 API 선언을 포함한다.
#include "SystemManager/MainQuestManager.h"
// Misc/Paths.h의 타입과 API 선언을 포함한다.
#include "Misc/Paths.h"
// 대사 JSON 파일을 문자열로 읽는다.
#include "Misc/FileHelper.h"
// JSON 객체 타입을 사용한다.
#include "Dom/JsonObject.h"
// JSON 문자열을 객체로 해석한다.
#include "Serialization/JsonSerializer.h"
// 맵 이동 전역 알림을 사용한다.
#include "UObject/UObjectGlobals.h"
// 아이템 보유 수 조회·차감과 변경 알림을 사용한다.
#include "Player/InventorySubsystem.h"
// 진행 저장 요청과 아이템 표시명 조회를 사용한다.
#include "SystemManager/StarizonGameInstance.h"

// 메인 퀘스트 전용 로그 분류를 정의한다.
DEFINE_LOG_CATEGORY_STATIC(LogMainQuest, Log, All);

// 골드 아이템 식별자를 정의한다.
static const FName MainQuestGoldID(TEXT("gold"));
// 현재 단계 표 구조 버전(2=구조 상인 빚 상환)을 정의한다.
static constexpr int32 MainQuestSaveVersion = 2;

// 서브시스템 초기 상태를 준비하는 함수의 구현을 정의한다.
void UMainQuestManager::Initialize(FSubsystemCollectionBase& Collection)
{
    // 부모 클래스의 Initialize 수명 주기 처리를 수행한다.
    Super::Initialize(Collection);
    // 인벤토리 서브시스템이 먼저 초기화되도록 의존성을 등록한다.
    UInventorySubsystem* Inv = Collection.InitializeDependency<UInventorySubsystem>();

    // 조정값으로 단계 표와 대사 파일 순서를 구성한다.
    BuildStages();
    // 남은 빚을 총액으로 시작한다.
    DebtRemaining = GetDebtTotal();

    // 인벤토리 서브시스템이 있으면 변경 알림을 구독한다.
    if (Inv)
    {
        // 아이템 조건 검사와 추적기 갱신을 위해 인벤토리 변경 알림을 구독한다.
        Inv->OnInventoryChanged.AddDynamic(this, &UMainQuestManager::HandleInventoryChanged);
    }
    // 맵 이동 직전에 이전 월드의 정박 기록을 지우도록 구독한다.
    PostLoadMapHandle = FCoreUObjectDelegates::PreLoadMap.AddUObject(this, &UMainQuestManager::HandlePreLoadMap);
}

// 서브시스템 종료 시 구독을 해제하는 함수의 구현을 정의한다.
void UMainQuestManager::Deinitialize()
{
    // 맵 이동 알림 구독을 해제한다.
    FCoreUObjectDelegates::PreLoadMap.Remove(PostLoadMapHandle);
    // 인벤토리 서브시스템이 아직 있으면 변경 알림 구독을 해제한다.
    if (UGameInstance* GI = GetGameInstance())
    {
        // 인벤토리 서브시스템을 조회한다.
        if (UInventorySubsystem* Inv = GI->GetSubsystem<UInventorySubsystem>())
        {
            // 이 관리자의 인벤토리 변경 구독을 해제한다.
            Inv->OnInventoryChanged.RemoveDynamic(this, &UMainQuestManager::HandleInventoryChanged);
        }
    }
    // 부모 클래스의 종료 처리를 수행한다.
    Super::Deinitialize();
}

// 조정값으로 단계 표를 구성하는 함수의 구현을 정의한다.
void UMainQuestManager::BuildStages()
{
    // 기존 단계 표를 비운다.
    Stages.Reset();

    // 0단계: 오프닝 컷신 후 구조 상인 대화, 이후 빚 상환.
    FMainQuestStageDef& Rescue = Stages.AddDefaulted_GetRef();
    // 구조 대화 파일을 지정한다(없으면 내장 대사).
    Rescue.DialogueFile = RescueDialogueFile;
    // 오프닝 컷신 종료로 시작한다.
    Rescue.Trigger = EMainQuestTrigger::OpeningCutscene;
    // 대사 후 빚 상환 목표를 지정한다.
    Rescue.Objective = EMainQuestObjective::RepayDebt;
    // 상환 총액을 지정한다.
    Rescue.ObjectiveAmount = GetDebtTotal();

    // 1단계: 완납 직후 청산 대사, 목표 없이 메인 퀘스트 완료(엔딩 화면 없이 자유 플레이).
    FMainQuestStageDef& Cleared = Stages.AddDefaulted_GetRef();
    // 청산 대화 파일을 지정한다(없으면 내장 대사).
    Cleared.DialogueFile = DebtClearedDialogueFile;
    // 이전 목표 완료 즉시 시작한다.
    Cleared.Trigger = EMainQuestTrigger::Auto;
    // 대사 후 별도 목표 없이 마친다.
    Cleared.Objective = EMainQuestObjective::None;

    // 호환용 대사 파일 순서를 단계 표에서 다시 채운다.
    ChapterSequence.Reset();
    // 각 단계의 대사 파일 이름을 순서대로 추가한다.
    for (const FMainQuestStageDef& Stage : Stages)
    {
        // 단계 대사 파일 이름을 목록에 추가한다.
        ChapterSequence.Add(Stage.DialogueFile);
    }
}

// 현재 단계 정의를 조회하는 함수의 구현을 정의한다.
const FMainQuestStageDef* UMainQuestManager::GetCurrentStage() const
{
    // 범위 안의 단계이면 정의 주소를, 아니면 nullptr를 반환한다.
    return Stages.IsValidIndex(CurrentStageIndex) ? &Stages[CurrentStageIndex] : nullptr;
}

// 현재 메인 퀘스트 단계의 JSON 대사 경로를 구성하는 함수의 구현을 정의한다.
FString UMainQuestManager::GetCurrentStagePath() const
{
    // 현재 단계 정의를 조회한다.
    const FMainQuestStageDef* Stage = GetCurrentStage();
    // 더 진행할 단계가 없거나 파일 이름이 비어 있으면 빈 경로를 반환한다.
    if (!Stage || Stage->DialogueFile.IsEmpty()) return FString();
    // 프로젝트 Content 폴더 아래 대사 디렉터리와 현재 단계 파일명을 합쳐 JSON 경로를 반환한다.
    return FPaths::ProjectContentDir() + TEXT("_Main/02_Blueprints/NPC/Dialogue/") + Stage->DialogueFile + TEXT(".json");
}

// 현재 단계의 내장 대사를 만드는 함수의 구현을 정의한다.
TArray<FDialogueLine> UMainQuestManager::BuildBuiltInLines() const
{
    // 반환할 대사 목록을 준비한다.
    TArray<FDialogueLine> Lines;
    // 화자와 문장으로 한 줄을 추가하는 도우미를 정의한다.
    auto Add = [&Lines](const FString& Speaker, const TCHAR* Text)
    {
        // 새 줄을 목록 끝에 추가한다.
        FDialogueLine& Line = Lines.AddDefaulted_GetRef();
        // 화자를 설정한다.
        Line.SpeakerName = Speaker;
        // 문장을 설정한다.
        Line.Text = Text;
    };
    // 0단계 구조 대화를 채운다.
    if (CurrentStageIndex == 0)
    {
        // 구조 상황을 알린다.
        Add(CreditorSpeakerName, TEXT("정신이 드나? 난파선 잔해에 매달려 떠다니던 자네를 우리 배가 건져 올렸네."));
        // 배를 마련해 준 사정을 알린다.
        Add(CreditorSpeakerName, TEXT("배도 화물도 모두 바다에 가라앉았더군. 그래서 내 돈으로 작은 배 한 척과 출항 준비를 마련해 두었지."));
        // 빚 총액을 알린다.
        Add(CreditorSpeakerName, TEXT("물론 공짜는 아닐세. 구조비와 배값을 합쳐 {DebtTotal} 골드, 그게 자네가 내게 진 빚이야."));
        // 나눠 갚기를 안내한다.
        Add(CreditorSpeakerName, TEXT("한 번에 갚으라는 말은 아닐세. 이 항구에 들를 때마다 가진 만큼 나눠 갚게."));
        // 돈을 버는 방법을 안내한다.
        Add(CreditorSpeakerName, TEXT("다른 상인들의 의뢰를 받든, 바다에 떠다니는 화물을 건지든, 싸게 사서 비싸게 팔든 방법은 자네 몫이야. 해적선을 가라앉히면 그 잔해에도 쓸 만한 게 남지."));
        // 플레이어 독백으로 마무리한다.
        Add(PlayerSpeakerName, TEXT("빚 {DebtTotal} 골드라... 바다에서 다시 일어서는 수밖에 없겠군."));
    }
    // 1단계 청산 대화를 채운다.
    else if (CurrentStageIndex == 1)
    {
        // 완납을 확인한다.
        Add(CreditorSpeakerName, TEXT("이걸로 {DebtTotal} 골드, 한 푼도 빠짐없이 받았네."));
        // 상인의 소감을 전한다.
        Add(CreditorSpeakerName, TEXT("솔직히 처음엔 반쯤은 떼일 각오를 했지. 자네를 건진 건 좋은 거래였어."));
        // 자유를 알린다.
        Add(CreditorSpeakerName, TEXT("이제 자네는 누구에게도 빚지지 않은 선장일세. 바다는 넓으니 마음껏 누비게."));
        // 앞으로의 관계를 전한다.
        Add(CreditorSpeakerName, TEXT("필요하면 언제든 들르게. 이번엔 빚쟁이가 아니라 거래 상대로 말이야."));
    }
    // 대사 목록을 반환한다.
    return Lines;
}

// 대사 표기를 실제 금액으로 바꾸는 함수의 구현을 정의한다.
void UMainQuestManager::ApplyLineTokens(TArray<FDialogueLine>& Lines) const
{
    // 총액 문자열을 만든다.
    const FString Total = FString::FromInt(GetDebtTotal());
    // 남은 빚 문자열을 만든다.
    const FString Remaining = FString::FromInt(DebtRemaining);
    // 각 줄의 표기를 바꾼다.
    for (FDialogueLine& Line : Lines)
    {
        // 총액 표기를 바꾼다.
        Line.Text.ReplaceInline(TEXT("{DebtTotal}"), *Total);
        // 남은 빚 표기를 바꾼다.
        Line.Text.ReplaceInline(TEXT("{DebtRemaining}"), *Remaining);
    }
}

// 현재 단계 JSON을 읽는 함수의 구현을 정의한다.
bool UMainQuestManager::LoadStageDialogue()
{
    // 이전 단계의 대사와 동작을 비운다.
    CurrentLines.Reset();
    // 이전 단계의 on_complete 동작을 비운다.
    CurrentOnComplete = NAME_None;
    // 현재 단계 대사 경로를 구한다.
    const FString FilePath = GetCurrentStagePath();

    // 읽어 들인 JSON 원문을 보관한다.
    FString JsonString;
    // 역직렬화한 최상위 JSON 객체를 보관한다.
    TSharedPtr<FJsonObject> Root;
    // 파일을 읽고 해석에 성공했는지 기록한다.
    bool bParsed = false;
    // 경로가 있고 파일이 있으면 읽어 해석한다.
    if (!FilePath.IsEmpty() && FPaths::FileExists(FilePath) && FFileHelper::LoadFileToString(JsonString, *FilePath))
    {
        // 원문을 해석할 JSON 리더를 만든다.
        const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonString);
        // 해석 결과를 기록한다.
        bParsed = FJsonSerializer::Deserialize(Reader, Root) && Root.IsValid();
        // 해석에 실패하면 오류를 남긴다.
        if (!bParsed)
        {
            // 해석 실패 파일 경로를 로그에 남긴다.
            UE_LOG(LogMainQuest, Error, TEXT("[MainQuest] Dialogue JSON parse failed: %s (using built-in lines)"), *FilePath);
        }
    }

    // 해석에 성공했으면 lines와 on_complete를 읽는다.
    if (bParsed)
    {
        // lines 배열을 가리킬 포인터를 준비한다.
        const TArray<TSharedPtr<FJsonValue>>* LinesArray = nullptr;
        // lines 배열이 있으면 대사 줄을 채운다.
        if (Root->TryGetArrayField(TEXT("lines"), LinesArray))
        {
            // 각 대사 항목을 순서대로 읽는다.
            for (const TSharedPtr<FJsonValue>& Value : *LinesArray)
            {
                // 대사 항목을 객체로 해석한다.
                const TSharedPtr<FJsonObject> LineObj = Value.IsValid() ? Value->AsObject() : nullptr;
                // 유효한 객체가 아니면 건너뛴다.
                if (!LineObj.IsValid()) continue;
                // 새 대사 줄을 목록 끝에 추가한다.
                FDialogueLine& Line = CurrentLines.AddDefaulted_GetRef();
                // 화자 이름을 읽는다.
                LineObj->TryGetStringField(TEXT("speaker"), Line.SpeakerName);
                // 대사 문장을 읽는다.
                LineObj->TryGetStringField(TEXT("text"), Line.Text);
            }
        }
        // on_complete 문자열을 보관한다.
        FString OnComplete;
        // on_complete 값이 비어 있지 않으면 동작 이름으로 보관한다.
        if (Root->TryGetStringField(TEXT("on_complete"), OnComplete) && !OnComplete.TrimStartAndEnd().IsEmpty())
        {
            // 앞뒤 공백을 제거한 동작 이름을 보관한다.
            CurrentOnComplete = FName(*OnComplete.TrimStartAndEnd());
        }
    }

    // JSON에서 대사를 얻지 못했으면 내장 대사를 쓴다.
    if (CurrentLines.Num() == 0)
    {
        // 내장 대사를 채운다.
        CurrentLines = BuildBuiltInLines();
        // 내장 대사 사용을 로그에 남긴다.
        UE_LOG(LogMainQuest, Log, TEXT("[MainQuest] Stage=%d uses built-in lines (%d). Optional JSON: %s"), CurrentStageIndex, CurrentLines.Num(), *FilePath);
    }
    // 금액 표기를 실제 값으로 바꾼다.
    ApplyLineTokens(CurrentLines);
    // 읽은 줄 수와 동작을 로그에 남긴다.
    UE_LOG(LogMainQuest, Log, TEXT("[MainQuest] Loaded Stage=%d Lines=%d OnComplete=%s"), CurrentStageIndex, CurrentLines.Num(), *CurrentOnComplete.ToString());
    // 대사가 있으면 성공을 반환한다.
    return CurrentLines.Num() > 0;
}

// 현재 단계 대사를 시작하는 함수의 구현을 정의한다.
void UMainQuestManager::BeginStageDialogue()
{
    // 현재 단계가 없으면 시작하지 않는다.
    if (!GetCurrentStage()) return;
    // 재생 중인 짧은 반응 대사가 있으면 끊는다.
    bTransientDialogue = false;
    // 대사 파일을 읽는다(실패해도 내장 대사로 진행).
    LoadStageDialogue();
    // 대사 국면으로 전환한다.
    Phase = EMainQuestPhase::Dialogue;
    // 첫 줄부터 시작한다.
    CurrentLineIndex = 0;
    // 대사 시작을 로그에 남긴다.
    UE_LOG(LogMainQuest, Log, TEXT("[MainQuest] Dialogue start Stage=%d"), CurrentStageIndex);
    // 진행 변경을 저장 대상으로 표시한다.
    MarkProgressDirty();
    // 추적기에 목표 문구 변경을 알린다.
    OnMainObjectiveChanged.Broadcast();
    // 읽은 대사가 없으면 바로 대사 종료 처리로 넘어간다.
    if (CurrentLines.Num() == 0)
    {
        // 빈 대사 단계를 마친다.
        FinishStageDialogue();
        // 처리를 마친다.
        return;
    }
    // 첫 줄을 위젯에 알린다.
    BroadcastCurrentLine();
}

// 짧은 반응 대사를 재생하는 함수의 구현을 정의한다.
void UMainQuestManager::PlayTransientLines(const TArray<FDialogueLine>& Lines)
{
    // 단계 대사 중이거나 줄이 없으면 재생하지 않는다.
    if (Phase == EMainQuestPhase::Dialogue || Lines.Num() == 0) return;
    // 반응 대사 재생 중으로 표시한다.
    bTransientDialogue = true;
    // 반응 대사를 현재 줄 목록으로 쓴다.
    CurrentLines = Lines;
    // 금액 표기를 실제 값으로 바꾼다.
    ApplyLineTokens(CurrentLines);
    // 첫 줄부터 시작한다.
    CurrentLineIndex = 0;
    // 첫 줄을 위젯에 알린다.
    BroadcastCurrentLine();
}

// 현재 대사 줄을 알리는 함수의 구현을 정의한다.
void UMainQuestManager::BroadcastCurrentLine()
{
    // 현재 줄 번호가 유효할 때만 알린다.
    if (!CurrentLines.IsValidIndex(CurrentLineIndex)) return;
    // 현재 줄을 로그에도 남긴다.
    UE_LOG(LogMainQuest, Log, TEXT("[MainQuest] [%s] %s"), *CurrentLines[CurrentLineIndex].SpeakerName, *CurrentLines[CurrentLineIndex].Text);
    // 줄 내용·번호·전체 줄 수를 위젯에 알린다.
    OnMainDialogueLine.Broadcast(CurrentLines[CurrentLineIndex], CurrentLineIndex, CurrentLines.Num());
}

// 다음 대사로 넘기는 함수의 구현을 정의한다.
void UMainQuestManager::AdvanceDialogue()
{
    // 반응 대사 재생 중이면 그 대사를 진행한다.
    if (bTransientDialogue)
    {
        // 다음 줄로 이동한다.
        ++CurrentLineIndex;
        // 남은 줄이 있으면 알리고 끝낸다.
        if (CurrentLines.IsValidIndex(CurrentLineIndex))
        {
            // 다음 줄을 위젯에 알린다.
            BroadcastCurrentLine();
            // 처리를 마친다.
            return;
        }
        // 반응 대사를 끝낸다.
        bTransientDialogue = false;
        // 줄 목록을 비운다.
        CurrentLines.Reset();
        // 대화창에 종료를 알린다.
        OnMainDialogueEnded.Broadcast(CurrentStageIndex);
        // 처리를 마친다.
        return;
    }
    // 대사 국면이 아니면 무시한다.
    if (Phase != EMainQuestPhase::Dialogue) return;
    // 다음 줄로 이동한다.
    ++CurrentLineIndex;
    // 남은 줄이 있으면 알리고 끝낸다.
    if (CurrentLines.IsValidIndex(CurrentLineIndex))
    {
        // 다음 줄을 위젯에 알린다.
        BroadcastCurrentLine();
        // 처리를 마친다.
        return;
    }
    // 마지막 줄을 넘겼으면 대사 종료 처리를 한다.
    FinishStageDialogue();
}

// 진행 중인 대사를 다시 알리는 함수의 구현을 정의한다.
void UMainQuestManager::ResumeDialogue()
{
    // 반응 대사 중이면 현재 줄을 다시 알린다.
    if (bTransientDialogue)
    {
        // 현재 줄을 다시 알린다.
        BroadcastCurrentLine();
        // 처리를 마친다.
        return;
    }
    // 시작 대기 중이면 이미 충족된 자동 조건을 다시 검사한다.
    if (Phase == EMainQuestPhase::AwaitTrigger)
    {
        // 자동·보유·컷신 조건을 검사한다.
        CheckAutoTriggers();
        // 처리를 마친다.
        return;
    }
    // 대사 국면이 아니면 다시 알릴 내용이 없다.
    if (Phase != EMainQuestPhase::Dialogue) return;
    // 로드 직후처럼 대사가 비어 있으면 다시 읽고 첫 줄부터 시작한다.
    if (CurrentLines.Num() == 0)
    {
        // 현재 단계 대사를 다시 읽는다.
        LoadStageDialogue();
        // 첫 줄부터 시작한다.
        CurrentLineIndex = 0;
        // 다시 읽어도 대사가 없으면 대사 종료 처리로 넘어간다.
        if (CurrentLines.Num() == 0)
        {
            // 빈 대사 단계를 마친다.
            FinishStageDialogue();
            // 처리를 마친다.
            return;
        }
    }
    // 현재 줄을 다시 알린다.
    BroadcastCurrentLine();
}

// 대사 종료 후 목표를 활성화하는 함수의 구현을 정의한다.
void UMainQuestManager::FinishStageDialogue()
{
    // 현재 단계 정의를 조회한다.
    const FMainQuestStageDef* Stage = GetCurrentStage();
    // 단계가 없으면 처리하지 않는다.
    if (!Stage) return;
    // 위젯에 대사 종료를 알린다.
    OnMainDialogueEnded.Broadcast(CurrentStageIndex);
    // on_complete 동작이 있으면 블루프린트에 알린다.
    if (!CurrentOnComplete.IsNone())
    {
        // 동작 이름을 로그에 남긴다.
        UE_LOG(LogMainQuest, Log, TEXT("[MainQuest] Stage action: %s"), *CurrentOnComplete.ToString());
        // 동작 이름을 블루프린트에 알린다.
        OnMainStageAction.Broadcast(CurrentOnComplete);
    }
    // 대사 줄은 더 이상 필요 없으므로 비운다.
    CurrentLines.Reset();
    // 목표가 없는 단계는 바로 완료한다.
    if (Stage->Objective == EMainQuestObjective::None)
    {
        // 다음 단계로 넘어간다.
        CompleteCurrentObjective();
        // 처리를 마친다.
        return;
    }
    // 목표 국면으로 전환한다.
    Phase = EMainQuestPhase::Objective;
    // 빚 상환 목표는 이미 갚은 금액을, 그 밖은 0을 진행 수로 쓴다.
    ObjectiveProgress = Stage->Objective == EMainQuestObjective::RepayDebt ? GetDebtTotal() - DebtRemaining : 0;
    // 목표 시작을 로그에 남긴다.
    UE_LOG(LogMainQuest, Log, TEXT("[MainQuest] Objective start Stage=%d: %s"), CurrentStageIndex, *GetObjectiveText());
    // 진행 변경을 저장 대상으로 표시한다.
    MarkProgressDirty();
    // 추적기에 새 목표를 알린다.
    OnMainObjectiveChanged.Broadcast();
    // 빚 상환 목표가 시작되면 남은 빚을 알린다.
    if (Stage->Objective == EMainQuestObjective::RepayDebt)
    {
        // 남은 빚과 총액을 알린다.
        OnDebtChanged.Broadcast(DebtRemaining, GetDebtTotal());
        // 이미 다 갚은 상태면 바로 완료한다.
        if (DebtRemaining <= 0) CompleteCurrentObjective();
        // 처리를 마친다.
        return;
    }
    // 이미 목표 항구에 정박 중이면 도착 목표를 바로 완료한다.
    if (Stage->Objective == EMainQuestObjective::ReachPort && DockedPortIDs.Contains(Stage->ObjectiveTargetID))
    {
        // 도착 목표를 완료한다.
        CompleteCurrentObjective();
    }
}

// 현재 목표를 완료하고 다음 단계로 넘어가는 함수의 구현을 정의한다.
void UMainQuestManager::CompleteCurrentObjective()
{
    // 이미 메인 퀘스트를 마쳤으면 무시한다.
    if (Phase == EMainQuestPhase::Finished) return;
    // 완료한 단계를 로그에 남긴다.
    UE_LOG(LogMainQuest, Log, TEXT("[MainQuest] Stage %d complete."), CurrentStageIndex);
    // 다음 단계로 이동한다.
    ++CurrentStageIndex;
    // 목표 진행 수를 비운다.
    ObjectiveProgress = 0;
    // 이전 대사 줄을 비운다.
    CurrentLines.Reset();
    // 이전 동작 이름을 비운다.
    CurrentOnComplete = NAME_None;
    // 줄 번호를 처음으로 되돌린다.
    CurrentLineIndex = 0;
    // 마지막 단계를 넘었으면 완료로 표시한다.
    if (!GetCurrentStage())
    {
        // 단계 번호를 단계 수로 고정한다.
        CurrentStageIndex = Stages.Num();
        // 완료 국면으로 전환한다.
        Phase = EMainQuestPhase::Finished;
        // 완료를 로그에 남긴다.
        UE_LOG(LogMainQuest, Log, TEXT("[MainQuest] Main quest finished (debt cleared). Free play continues."));
    }
    // 남은 단계가 있으면 시작 조건을 기다린다.
    else
    {
        // 시작 대기 국면으로 전환한다.
        Phase = EMainQuestPhase::AwaitTrigger;
    }
    // 진행 변경을 저장 대상으로 표시한다.
    MarkProgressDirty();
    // 추적기에 목표 변경을 알린다.
    OnMainObjectiveChanged.Broadcast();
    // 새 단계의 자동·보유 시작 조건이 이미 충족됐는지 검사한다.
    CheckAutoTriggers();
}

// 자동·보유·컷신 시작 조건을 검사하는 함수의 구현을 정의한다.
void UMainQuestManager::CheckAutoTriggers()
{
    // 시작 대기 국면이 아니면 검사하지 않는다.
    if (Phase != EMainQuestPhase::AwaitTrigger) return;
    // 현재 단계 정의를 조회한다.
    const FMainQuestStageDef* Stage = GetCurrentStage();
    // 단계가 없으면 검사하지 않는다.
    if (!Stage) return;
    // 자동 시작 단계는 바로 대사를 시작한다.
    if (Stage->Trigger == EMainQuestTrigger::Auto)
    {
        // 대사를 시작한다.
        BeginStageDialogue();
        // 처리를 마친다.
        return;
    }
    // 컷신 조건 단계는 컷신을 마친 뒤에만 시작한다.
    if (Stage->Trigger == EMainQuestTrigger::OpeningCutscene)
    {
        // 컷신을 마쳤으면 대사를 시작한다.
        if (bOpeningCutscenePlayed) BeginStageDialogue();
        // 처리를 마친다.
        return;
    }
    // 아이템 보유 조건 단계는 보유량을 확인한다.
    if (Stage->Trigger == EMainQuestTrigger::HaveItem)
    {
        // 인벤토리 서브시스템을 조회한다.
        const UInventorySubsystem* Inv = GetGameInstance() ? GetGameInstance()->GetSubsystem<UInventorySubsystem>() : nullptr;
        // 필요 수량 이상 보유하면 대사를 시작한다.
        if (Inv && Inv->GetItemCount(Stage->TriggerTargetID) >= Stage->TriggerAmount)
        {
            // 대사를 시작한다.
            BeginStageDialogue();
        }
    }
}

// 오프닝 컷신 재생 여부를 판단하는 함수의 구현을 정의한다.
bool UMainQuestManager::ShouldPlayOpeningCutscene() const
{
    // 아직 재생하지 않았고 첫 단계 시작 대기일 때만 참을 반환한다.
    return !bOpeningCutscenePlayed && CurrentStageIndex == 0 && Phase == EMainQuestPhase::AwaitTrigger;
}

// 오프닝 컷신 종료를 처리하는 함수의 구현을 정의한다.
void UMainQuestManager::NotifyOpeningCutsceneFinished()
{
    // 처음 끝난 경우에만 기록하고 저장한다.
    if (!bOpeningCutscenePlayed)
    {
        // 재생 완료를 기록한다.
        bOpeningCutscenePlayed = true;
        // 컷신 종료를 로그에 남긴다.
        UE_LOG(LogMainQuest, Log, TEXT("[MainQuest] Opening cutscene finished."));
        // 진행 변경을 저장 대상으로 표시한다.
        MarkProgressDirty();
    }
    // 구조 상인 대화 시작 조건을 검사한다.
    CheckAutoTriggers();
}

// 설정된 채권자 NPC 식별자를 반환하는 함수의 구현을 정의한다.
FName UMainQuestManager::GetCreditorNPCID() const
{
    // 설정 파일에서 정한 채권자 식별자를 반환한다.
    return CreditorNPCID;
}

// NPC 식별자로 채권자 여부를 판단하는 함수의 구현을 정의한다.
bool UMainQuestManager::IsDebtCreditor(FName NPCID) const
{
    // 식별자가 비어 있지 않고 설정된 채권자와 일치할 때만 참을 반환한다.
    return NPCID == CreditorNPCID && !NPCID.IsNone();
}

// 빚 상환 단계 여부를 판단하는 함수의 구현을 정의한다.
bool UMainQuestManager::IsDebtRepaymentActive() const
{
    // 현재 단계 정의를 조회한다.
    const FMainQuestStageDef* Stage = GetCurrentStage();
    // 목표 국면의 빚 상환 단계이고 남은 빚이 있으면 참을 반환한다.
    return Stage && Phase == EMainQuestPhase::Objective && Stage->Objective == EMainQuestObjective::RepayDebt && DebtRemaining > 0;
}

// 상환액을 반영하는 함수의 구현을 정의한다.
void UMainQuestManager::ApplyDebtPayment(int32 Paid)
{
    // 상환 단계가 아니거나 금액이 없으면 무시한다.
    if (!IsDebtRepaymentActive() || Paid <= 0) return;
    // 남은 빚을 줄인다.
    DebtRemaining = FMath::Max(0, DebtRemaining - Paid);
    // 갚은 금액을 진행 수로 기록한다.
    ObjectiveProgress = GetDebtTotal() - DebtRemaining;
    // 상환 결과를 로그에 남긴다.
    UE_LOG(LogMainQuest, Log, TEXT("[MainQuest] Debt payment %d, remaining %d / %d"), Paid, DebtRemaining, GetDebtTotal());
    // 진행 변경을 저장 대상으로 표시한다.
    MarkProgressDirty();
    // 이번 상환의 완납 여부를 보관해 알림 중 재진입해도 목표를 다시 완료하지 않는다.
    const bool bDebtCleared = DebtRemaining <= 0;
    // 다 갚았으면 외부 알림 전에 청산 단계 전환까지 끝낸다.
    if (bDebtCleared)
    {
        // 상환 목표를 한 번만 완료한다(청산 대사가 자동 시작).
        CompleteCurrentObjective();
    }
    // 상태와 단계 전환을 마친 뒤 남은 빚 변경을 알린다.
    OnDebtChanged.Broadcast(DebtRemaining, GetDebtTotal());
    // 추적기에 진행 변경을 알린다.
    OnMainObjectiveChanged.Broadcast();
    // 완납했거나 알림 구독자의 추가 상환 등으로 상환 단계가 끝났으면 반응 대사를 생략한다.
    if (bDebtCleared || !IsDebtRepaymentActive()) return;
    // 부분 상환 반응 대사를 준비한다.
    TArray<FDialogueLine> Lines;
    // 반응 대사 한 줄을 만든다.
    FDialogueLine& Line = Lines.AddDefaulted_GetRef();
    // 화자를 구조 상인으로 설정한다.
    Line.SpeakerName = CreditorSpeakerName;
    // 두 문장 중 하나를 골라 설정한다.
    Line.Text = FMath::RandBool()
        // 첫 번째 반응 문장이다.
        ? TEXT("좋아, 약속은 지키는 사람이군. 남은 빚은 {DebtRemaining} 골드일세.")
        // 두 번째 반응 문장이다.
        : TEXT("착실하군. 이 속도면 머지않아 자유의 몸이겠어. 남은 금액은 {DebtRemaining} 골드네.");
    // 반응 대사를 재생한다.
    PlayTransientLines(Lines);
}

// NPC 상호작용을 처리하는 함수의 구현을 정의한다.
bool UMainQuestManager::HandleNPCInteraction(FName NPCID)
{
    // 대사 진행 중이면 현재 줄을 다시 보여 주기만 한다(넘기기는 대화창 버튼 담당).
    if (IsDialogueActive())
    {
        // 현재 줄을 다시 알린다.
        ResumeDialogue();
        // 처리했음을 반환한다.
        return true;
    }
    // 현재 단계 정의를 조회한다.
    const FMainQuestStageDef* Stage = GetCurrentStage();
    // 메인 퀘스트를 마쳤으면 처리하지 않는다.
    if (!Stage || Phase == EMainQuestPhase::Finished) return false;
    // 이 NPC와의 대화가 시작 조건이면 대사를 시작한다.
    if (Phase == EMainQuestPhase::AwaitTrigger && Stage->Trigger == EMainQuestTrigger::TalkToNPC && Stage->TriggerTargetID == NPCID)
    {
        // 대사를 시작한다.
        BeginStageDialogue();
        // 처리했음을 반환한다.
        return true;
    }
    // 이 NPC가 납품 보고 대상이면 납품을 처리한다.
    if (Phase == EMainQuestPhase::Objective && Stage->Objective == EMainQuestObjective::DeliverItem && Stage->ReportNPCID == NPCID)
    {
        // 납품 보고 결과를 반환한다.
        return TryReportDelivery(NPCID);
    }
    // 채권자와의 상환 상호작용은 블루프린트의 상환 창이 처리하므로 목표 안내를 생략한다.
    if (IsDebtCreditor(NPCID) && Phase == EMainQuestPhase::Objective && Stage->Objective == EMainQuestObjective::RepayDebt)
    {
        // 상환 창이 열리는 상호작용을 처리한 것으로 반환한다.
        return true;
    }
    // 현재 목표 문구를 구한다.
    const FString ObjectiveText = GetObjectiveText();
    // 목표 문구가 있으면 지금 할 일을 안내한다.
    if (!ObjectiveText.IsEmpty())
    {
        // 현재 목표를 안내 문구로 알린다.
        OnMainQuestNotice.Broadcast(FString::Printf(TEXT("지금 할 일: %s"), *ObjectiveText));
    }
    // 처리하지 않았음을 반환한다.
    return false;
}

// 납품 보고를 처리하는 함수의 구현을 정의한다.
bool UMainQuestManager::TryReportDelivery(FName NPCID)
{
    // 현재 단계 정의를 조회한다.
    const FMainQuestStageDef* Stage = GetCurrentStage();
    // 게임 인스턴스를 프로젝트 타입으로 조회한다.
    UStarizonGameInstance* GI = Cast<UStarizonGameInstance>(GetGameInstance());
    // 인벤토리 서브시스템을 조회한다.
    UInventorySubsystem* Inv = GI ? GI->GetSubsystem<UInventorySubsystem>() : nullptr;
    // 필요한 객체가 없으면 처리하지 않는다.
    if (!Stage || !GI || !Inv) return false;
    // 현재 보유 수량을 조회한다.
    const int32 Have = Inv->GetItemCount(Stage->ObjectiveTargetID);
    // 수량이 부족하면 안내하고 끝낸다.
    if (Have < Stage->ObjectiveAmount)
    {
        // 부족 수량을 안내한다.
        OnMainQuestNotice.Broadcast(FString::Printf(TEXT("%s이(가) 부족합니다. (보유 %d / 필요 %d)"),
            // 아이템 표시명·보유량·필요량을 문구 인자로 전달한다.
            *GI->GetItemDisplayName(Stage->ObjectiveTargetID), Have, Stage->ObjectiveAmount));
        // 대화 자체는 처리했음을 반환한다.
        return true;
    }
    // 차감과 단계 전환을 한 번의 저장으로 묶는다.
    GI->BeginProgressUpdate();
    // 납품 아이템을 차감한다.
    const bool bRemoved = Inv->RemoveItem(Stage->ObjectiveTargetID, Stage->ObjectiveAmount);
    // 차감에 성공했으면 목표를 완료한다.
    if (bRemoved)
    {
        // 납품 완료를 로그에 남긴다.
        UE_LOG(LogMainQuest, Log, TEXT("[MainQuest] Delivered %s x%d to %s."), *Stage->ObjectiveTargetID.ToString(), Stage->ObjectiveAmount, *NPCID.ToString());
        // 목표를 완료한다.
        CompleteCurrentObjective();
    }
    // 저장 묶음을 마친다.
    GI->EndProgressUpdate();
    // 처리 결과를 반환한다.
    return bRemoved;
}

// 목표 문구를 구성하는 함수의 구현을 정의한다.
FString UMainQuestManager::GetObjectiveText() const
{
    // 완료 문구를 반환한다.
    if (Phase == EMainQuestPhase::Finished) return TEXT("빚 청산 완료");
    // 현재 단계 정의를 조회한다.
    const FMainQuestStageDef* Stage = GetCurrentStage();
    // 단계가 없거나 대사 중이면 문구가 없다.
    if (!Stage || Phase == EMainQuestPhase::Dialogue) return FString();
    // 게임 인스턴스를 프로젝트 타입으로 조회한다.
    const UStarizonGameInstance* GI = Cast<UStarizonGameInstance>(GetGameInstance());
    // 인벤토리 서브시스템을 조회한다.
    const UInventorySubsystem* Inv = GI ? GI->GetSubsystem<UInventorySubsystem>() : nullptr;
    // 시작 대기 중이면 시작 조건 안내를 반환한다.
    if (Phase == EMainQuestPhase::AwaitTrigger)
    {
        // 시작 조건 종류에 따라 안내 문구를 고른다.
        switch (Stage->Trigger)
        {
        // 컷신 조건이면 구조 상인 안내를 반환한다.
        case EMainQuestTrigger::OpeningCutscene:
            // 구조 상인 안내를 반환한다.
            return TEXT("구조해 준 상인의 이야기를 들으세요");
        // NPC 대화 조건이면 대상 NPC를 안내한다.
        case EMainQuestTrigger::TalkToNPC:
            // 대상 NPC 식별자로 안내한다.
            return FString::Printf(TEXT("%s와(과) 대화하세요"), *Stage->TriggerTargetID.ToString());
        // 적 조우 조건이면 항해 안내를 반환한다.
        case EMainQuestTrigger::EnemyEngaged:
            // 항해 안내를 반환한다.
            return TEXT("바다를 항해하며 미확인 선박을 찾으세요");
        // 보유 조건이면 보유량과 기준을 안내한다.
        case EMainQuestTrigger::HaveItem:
            // 보유량과 기준을 반환한다.
            return FString::Printf(TEXT("%s을(를) %d 이상 모으세요 (보유 %d)"),
                // 표시명·기준·보유량을 문구 인자로 전달한다.
                GI ? *GI->GetItemDisplayName(Stage->TriggerTargetID) : *Stage->TriggerTargetID.ToString(),
                // 기준과 보유량을 전달한다.
                Stage->TriggerAmount, Inv ? Inv->GetItemCount(Stage->TriggerTargetID) : 0);
        // 자동 조건은 별도 안내가 없다.
        default:
            // 빈 문구를 반환한다.
            return FString();
        }
    }
    // 목표 종류에 따라 안내 문구를 고른다.
    switch (Stage->Objective)
    {
    // 빚 상환 목표 안내를 반환한다.
    case EMainQuestObjective::RepayDebt:
        // 남은 빚과 총액을 포함한다.
        return FString::Printf(TEXT("빚 상환: 남은 금액 %d 골드 (총 %d 골드, 제임스에게 갚기)"), DebtRemaining, GetDebtTotal());
    // 상인 의뢰 완료 목표 안내를 반환한다.
    case EMainQuestObjective::CompleteTradeQuests:
        // 진행 수와 필요 수를 포함한다.
        return FString::Printf(TEXT("상인 의뢰를 완료하세요 (%d/%d)"), ObjectiveProgress, Stage->ObjectiveAmount);
    // 출항 목표 안내를 반환한다.
    case EMainQuestObjective::LeavePort:
        // 출항 안내를 반환한다.
        return TEXT("배를 타고 출항하세요");
    // 적 격파 목표 안내를 반환한다.
    case EMainQuestObjective::DefeatEnemies:
        // 진행 수와 필요 수를 포함한다.
        return FString::Printf(TEXT("적 함선을 격파하세요 (%d/%d)"), ObjectiveProgress, Stage->ObjectiveAmount);
    // 납품 목표 안내를 반환한다.
    case EMainQuestObjective::DeliverItem:
        // 품목·필요 수량·보유량을 포함한다.
        return FString::Printf(TEXT("%s %d개를 전달하세요 (보유 %d/%d)"),
            // 아이템 표시명을 전달한다.
            GI ? *GI->GetItemDisplayName(Stage->ObjectiveTargetID) : *Stage->ObjectiveTargetID.ToString(),
            // 필요량과 현재 보유량을 전달한다.
            Stage->ObjectiveAmount, Inv ? Inv->GetItemCount(Stage->ObjectiveTargetID) : 0, Stage->ObjectiveAmount);
    // 항구 도착 목표 안내를 반환한다.
    case EMainQuestObjective::ReachPort:
        // 대상 항구 식별자를 포함한다.
        return FString::Printf(TEXT("%s 항구로 가세요"), *Stage->ObjectiveTargetID.ToString());
    // 목표 없음은 빈 문구다.
    default:
        // 빈 문구를 반환한다.
        return FString();
    }
}

// 목표 진행 수를 조회하는 함수의 구현을 정의한다.
bool UMainQuestManager::GetObjectiveProgress(int32& OutCurrent, int32& OutTarget) const
{
    // 출력값을 0으로 초기화한다.
    OutCurrent = 0;
    // 출력값을 0으로 초기화한다.
    OutTarget = 0;
    // 현재 단계 정의를 조회한다.
    const FMainQuestStageDef* Stage = GetCurrentStage();
    // 단계가 없으면 횟수형 목표가 아니다.
    if (!Stage) return false;
    // 인벤토리 서브시스템을 조회한다.
    const UInventorySubsystem* Inv = GetGameInstance() ? GetGameInstance()->GetSubsystem<UInventorySubsystem>() : nullptr;
    // 시작 대기 중 보유 조건이면 보유량을 출력한다.
    if (Phase == EMainQuestPhase::AwaitTrigger && Stage->Trigger == EMainQuestTrigger::HaveItem)
    {
        // 현재 보유량을 출력한다.
        OutCurrent = Inv ? Inv->GetItemCount(Stage->TriggerTargetID) : 0;
        // 기준 수량을 출력한다.
        OutTarget = Stage->TriggerAmount;
        // 횟수형임을 반환한다.
        return true;
    }
    // 목표 국면이 아니면 횟수형 목표가 아니다.
    if (Phase != EMainQuestPhase::Objective) return false;
    // 빚 상환 목표이면 갚은 금액과 총액을 출력한다.
    if (Stage->Objective == EMainQuestObjective::RepayDebt)
    {
        // 갚은 금액을 출력한다.
        OutCurrent = GetDebtTotal() - DebtRemaining;
        // 총액을 출력한다.
        OutTarget = GetDebtTotal();
        // 횟수형임을 반환한다.
        return true;
    }
    // 횟수형 목표이면 진행 수를 출력한다.
    if (Stage->Objective == EMainQuestObjective::CompleteTradeQuests || Stage->Objective == EMainQuestObjective::DefeatEnemies)
    {
        // 현재 진행 수를 출력한다.
        OutCurrent = ObjectiveProgress;
        // 필요 수를 출력한다.
        OutTarget = Stage->ObjectiveAmount;
        // 횟수형임을 반환한다.
        return true;
    }
    // 납품 목표이면 보유량을 출력한다.
    if (Stage->Objective == EMainQuestObjective::DeliverItem)
    {
        // 현재 보유량을 출력한다.
        OutCurrent = Inv ? Inv->GetItemCount(Stage->ObjectiveTargetID) : 0;
        // 필요 수를 출력한다.
        OutTarget = Stage->ObjectiveAmount;
        // 횟수형임을 반환한다.
        return true;
    }
    // 그 밖의 목표는 횟수형이 아니다.
    return false;
}

// 입항 알림을 처리하는 함수의 구현을 정의한다.
void UMainQuestManager::NotifyPortEntered(FName PortID)
{
    // 정박 항구 목록에 추가한다.
    DockedPortIDs.Add(PortID);
    // 현재 단계 정의를 조회한다.
    const FMainQuestStageDef* Stage = GetCurrentStage();
    // 목표 항구에 도착했으면 목표를 완료한다.
    if (Stage && Phase == EMainQuestPhase::Objective && Stage->Objective == EMainQuestObjective::ReachPort && Stage->ObjectiveTargetID == PortID)
    {
        // 도착 목표를 완료한다.
        CompleteCurrentObjective();
    }
}

// 출항 알림을 처리하는 함수의 구현을 정의한다.
void UMainQuestManager::NotifyPortExited(FName PortID)
{
    // 정박 항구 목록에서 제거한다.
    DockedPortIDs.Remove(PortID);
    // 현재 단계 정의를 조회한다.
    const FMainQuestStageDef* Stage = GetCurrentStage();
    // 출항 목표 중 모든 항구를 벗어났으면 목표를 완료한다.
    if (Stage && Phase == EMainQuestPhase::Objective && Stage->Objective == EMainQuestObjective::LeavePort && DockedPortIDs.Num() == 0)
    {
        // 출항 목표를 완료한다.
        CompleteCurrentObjective();
    }
}

// 상인 의뢰 완료 알림을 처리하는 함수의 구현을 정의한다.
void UMainQuestManager::NotifyTradeQuestCompleted()
{
    // 현재 단계 정의를 조회한다.
    const FMainQuestStageDef* Stage = GetCurrentStage();
    // 의뢰 완료 목표가 아니면 무시한다.
    if (!Stage || Phase != EMainQuestPhase::Objective || Stage->Objective != EMainQuestObjective::CompleteTradeQuests) return;
    // 진행 수를 1 늘린다.
    ++ObjectiveProgress;
    // 진행 변경을 저장 대상으로 표시한다.
    MarkProgressDirty();
    // 추적기에 진행 변경을 알린다.
    OnMainObjectiveChanged.Broadcast();
    // 필요 횟수에 도달하면 목표를 완료한다.
    if (ObjectiveProgress >= Stage->ObjectiveAmount) CompleteCurrentObjective();
}

// 적 조우 알림을 처리하는 함수의 구현을 정의한다.
void UMainQuestManager::NotifyEnemyEngaged(AActor* EnemyShip)
{
    // 현재 단계 정의를 조회한다.
    const FMainQuestStageDef* Stage = GetCurrentStage();
    // 적 조우 시작 조건을 기다리는 중이면 대사를 시작한다.
    if (Stage && Phase == EMainQuestPhase::AwaitTrigger && Stage->Trigger == EMainQuestTrigger::EnemyEngaged)
    {
        // 조우한 적을 로그에 남긴다.
        UE_LOG(LogMainQuest, Log, TEXT("[MainQuest] Enemy engaged: %s"), *GetNameSafe(EnemyShip));
        // 대사를 시작한다.
        BeginStageDialogue();
    }
}

// 적 격파 알림을 처리하는 함수의 구현을 정의한다.
void UMainQuestManager::NotifyEnemyShipDestroyed(AActor* EnemyShip)
{
    // 현재 단계 정의를 조회한다.
    const FMainQuestStageDef* Stage = GetCurrentStage();
    // 격파 목표가 아니면 무시한다.
    if (!Stage || Phase != EMainQuestPhase::Objective || Stage->Objective != EMainQuestObjective::DefeatEnemies) return;
    // 격파한 적을 로그에 남긴다.
    UE_LOG(LogMainQuest, Log, TEXT("[MainQuest] Enemy destroyed: %s"), *GetNameSafe(EnemyShip));
    // 진행 수를 1 늘린다.
    ++ObjectiveProgress;
    // 진행 변경을 저장 대상으로 표시한다.
    MarkProgressDirty();
    // 추적기에 진행 변경을 알린다.
    OnMainObjectiveChanged.Broadcast();
    // 필요 수에 도달하면 목표를 완료한다.
    if (ObjectiveProgress >= Stage->ObjectiveAmount) CompleteCurrentObjective();
}

// 인벤토리 변경을 처리하는 함수의 구현을 정의한다.
void UMainQuestManager::HandleInventoryChanged()
{
    // 현재 단계 정의를 조회한다.
    const FMainQuestStageDef* Stage = GetCurrentStage();
    // 단계가 없으면 무시한다.
    if (!Stage) return;
    // 보유 수량이 표시에 쓰이는 국면이면 추적기를 갱신한다.
    if ((Phase == EMainQuestPhase::AwaitTrigger && Stage->Trigger == EMainQuestTrigger::HaveItem) ||
        // 납품 목표도 보유량을 표시한다.
        (Phase == EMainQuestPhase::Objective && Stage->Objective == EMainQuestObjective::DeliverItem))
    {
        // 추적기에 진행 변경을 알린다.
        OnMainObjectiveChanged.Broadcast();
    }
    // 보유 조건 단계만 다시 검사한다(컷신·자동 단계는 각자의 시점에서 시작).
    if (Phase == EMainQuestPhase::AwaitTrigger && Stage->Trigger == EMainQuestTrigger::HaveItem) CheckAutoTriggers();
}

// 맵 이동 직전 처리를 하는 함수의 구현을 정의한다.
void UMainQuestManager::HandlePreLoadMap(const FString& MapName)
{
    // 새 월드에서는 항구 겹침이 다시 알려지므로 이전 정박 기록을 지운다.
    DockedPortIDs.Reset();
    // 이전 월드의 반응 대사는 버린다.
    bTransientDialogue = false;
}

// 진행 변경을 저장 대상으로 표시하는 함수의 구현을 정의한다.
void UMainQuestManager::MarkProgressDirty()
{
    // 프로젝트 게임 인스턴스가 있으면 저장을 요청한다.
    if (UStarizonGameInstance* GI = Cast<UStarizonGameInstance>(GetGameInstance()))
    {
        // 다음 틱 통합 저장을 요청한다.
        GI->MarkProgressDirty();
    }
}

// 저장 구조체로 내보내는 함수의 구현을 정의한다.
FMainQuestSaveData UMainQuestManager::ExportSaveData() const
{
    // 저장 구조체를 준비한다.
    FMainQuestSaveData Data;
    // 단계 번호를 기록한다.
    Data.StageIndex = CurrentStageIndex;
    // 진행 국면을 기록한다.
    Data.Phase = Phase;
    // 목표 진행 수를 기록한다.
    Data.ObjectiveProgress = ObjectiveProgress;
    // 단계 표 구조 버전을 기록한다.
    Data.Version = MainQuestSaveVersion;
    // 남은 빚을 기록한다.
    Data.DebtRemaining = DebtRemaining;
    // 컷신 재생 여부를 기록한다.
    Data.bOpeningCutscenePlayed = bOpeningCutscenePlayed;
    // 저장 구조체를 반환한다.
    return Data;
}

// 저장 구조체로 복원하는 함수의 구현을 정의한다.
void UMainQuestManager::ImportSaveData(const FMainQuestSaveData& Data)
{
    // 예전 단계 표(왕/상단주) 저장이면 새 구조의 처음으로 시작한다.
    if (Data.Version != MainQuestSaveVersion)
    {
        // 구조 변경으로 메인 퀘스트를 초기화함을 알린다.
        UE_LOG(LogMainQuest, Warning, TEXT("[MainQuest] Save version %d differs from %d; main quest restarts from the rescue (debt %d)."),
            // 저장 버전·현재 버전·빚 총액을 로그 인자로 전달한다.
            Data.Version, MainQuestSaveVersion, GetDebtTotal());
        // 처음 상태로 되돌린다.
        ResetProgress();
        // 처리를 마친다.
        return;
    }
    // 단계 번호를 유효 범위로 제한해 복원한다.
    CurrentStageIndex = FMath::Clamp(Data.StageIndex, 0, Stages.Num());
    // 진행 국면을 복원한다.
    Phase = Data.Phase;
    // 목표 진행 수를 음수 없이 복원한다.
    ObjectiveProgress = FMath::Max(0, Data.ObjectiveProgress);
    // 남은 빚을 복원하되 정해지지 않았으면 총액으로 시작한다.
    DebtRemaining = Data.DebtRemaining < 0 ? GetDebtTotal() : FMath::Clamp(Data.DebtRemaining, 0, GetDebtTotal());
    // 컷신 재생 여부를 복원한다.
    bOpeningCutscenePlayed = Data.bOpeningCutscenePlayed;
    // 단계 범위를 넘었으면 완료로 맞춘다.
    if (!GetCurrentStage()) Phase = EMainQuestPhase::Finished;
    // 완료가 아닌데 완료로 저장됐으면 시작 대기로 되돌린다.
    else if (Phase == EMainQuestPhase::Finished) Phase = EMainQuestPhase::AwaitTrigger;
    // 대사는 위젯이 ResumeDialogue를 호출할 때 첫 줄부터 다시 읽는다.
    CurrentLines.Reset();
    // 반응 대사 상태를 비운다.
    bTransientDialogue = false;
    // 동작 이름을 비운다.
    CurrentOnComplete = NAME_None;
    // 줄 번호를 처음으로 되돌린다.
    CurrentLineIndex = 0;
    // 정박 기록은 새 월드의 입항 알림으로 다시 채운다.
    DockedPortIDs.Reset();
    // 복원 결과를 로그에 남긴다.
    UE_LOG(LogMainQuest, Log, TEXT("[MainQuest] Loaded Stage=%d Phase=%d Debt=%d/%d CutscenePlayed=%d"),
        // 단계·국면·남은 빚·총액·컷신 여부를 로그 인자로 전달한다.
        CurrentStageIndex, static_cast<int32>(Phase), DebtRemaining, GetDebtTotal(), bOpeningCutscenePlayed);
    // 남은 빚 변경을 알린다.
    OnDebtChanged.Broadcast(DebtRemaining, GetDebtTotal());
    // 추적기에 목표 변경을 알린다.
    OnMainObjectiveChanged.Broadcast();
}

// 진행을 처음으로 되돌리는 함수의 구현을 정의한다.
void UMainQuestManager::ResetProgress()
{
    // 새 게임 상태의 저장 구조체를 만든다.
    FMainQuestSaveData Fresh;
    // 현재 구조 버전을 지정한다.
    Fresh.Version = MainQuestSaveVersion;
    // 빚을 총액으로 시작한다.
    Fresh.DebtRemaining = GetDebtTotal();
    // 컷신을 아직 재생하지 않은 상태로 시작한다.
    Fresh.bOpeningCutscenePlayed = false;
    // 새 상태를 적용한다.
    ImportSaveData(Fresh);
}

// 디버그용 강제 단계 진행 함수의 구현을 정의한다.
FString UMainQuestManager::AdvanceToNextStage()
{
    // 메인 퀘스트를 마쳤으면 빈 경로를 반환한다.
    if (Phase == EMainQuestPhase::Finished) return FString();
    // 강제 진행을 로그에 남긴다.
    UE_LOG(LogMainQuest, Warning, TEXT("[MainQuest] Debug skip from Stage=%d"), CurrentStageIndex);
    // 현재 단계를 조건 없이 완료한다.
    CompleteCurrentObjective();
    // 새 단계의 대사 경로를 반환한다.
    return GetCurrentStagePath();
}
