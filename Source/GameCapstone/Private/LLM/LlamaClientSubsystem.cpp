// Fill out your copyright notice in the Description page of Project Settings.


#include "LLM/LlamaClientSubsystem.h"
#include "SystemManager/StarizonGameInstance.h"
#include "HttpModule.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonWriter.h"
#include "Serialization/JsonSerializer.h"

void ULlamaClientSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	UE_LOG(LogTemp, Log, TEXT("ULlamaClientSubsystem: 초기화 완료. Endpoint=%s"), *ApiUrl);

}
// ===================================================================
// 요청
// ===================================================================
void ULlamaClientSubsystem::RequestQuest(FName MerchantID, const TArray<FItemSlot>& MerchantInventory, const FString& PersonalityTag, TFunction<void(bool bSuccess, const FQuestData& Quest)> OnComplete)
{
	// [변경] LLM에게 맡기지 않고 코드가 먼저 확정 (5.6 원칙과 동일한 방향 — 판단은 코드, 문장만 LLM)
	FName DecidedItemID;
	EQuestType DecidedType;
	int32 DecidedAmount;
	if (!DecideQuestParameters(MerchantInventory, DecidedItemID, DecidedType, DecidedAmount))
	{
		UE_LOG(LogTemp, Log, TEXT("RequestQuest: %s는 재고가 안정적이라 지금은 퀘스트 없음"), *MerchantID.ToString());
		OnComplete(false, FQuestData{});
		return;
	}

	SendQuestRequest(MerchantID, PersonalityTag, DecidedItemID, DecidedType, DecidedAmount, 0, OnComplete);
}

void ULlamaClientSubsystem::RequestDummyQuestForTesting()
{
	// 더미 상인: Bread 재고가 적은 상황 → 조달형(Fetch) 퀘스트가 나오길 기대 (Bread MaxStock=12)
	TArray<FItemSlot> DummyInventory;
	DummyInventory.Add(FItemSlot{ TEXT("Bread"), 1, true });
	DummyInventory.Add(FItemSlot{ TEXT("Cloth"), 11, true });
	DummyInventory.Add(FItemSlot{ TEXT("gold"), 500, false });

	RequestQuest(TEXT("dummy_merchant_01"), DummyInventory, TEXT("근면한, 직설적인"),
		[](bool bSuccess, const FQuestData& Quest)
		{
			if (bSuccess)
			{
				UE_LOG(LogTemp, Log, TEXT("[더미 테스트 성공] QuestText=\"%s\" Type=%d Target=%s x%d"),
					*Quest.QuestText, (int32)Quest.QuestType, *Quest.TargetItemID.ToString(), Quest.TargetAmount);
			}
			else
			{
				UE_LOG(LogTemp, Error, TEXT("[더미 테스트 실패] 파이프라인 점검 필요"));
			}
		});
}
// ===================================================================
// 퀘스트 파라미터 결정 (신규 — LLM 대신 코드가 판단)
// ===================================================================
bool ULlamaClientSubsystem::DecideQuestParameters(const TArray<FItemSlot>& Inventory, FName& OutItemID, EQuestType& OutType, int32& OutAmount) const
{
	const UStarizonGameInstance* GI = Cast<UStarizonGameInstance>(GetGameInstance());
	// MaxStock은 GI의 FTradeGoodData 조회. 데이터 없으면 GetItemMaxStock()가 기본 50 반환.
	auto LookupMaxStock = [GI](FName ItemID) -> int32
	{
		return GI ? GI->GetItemMaxStock(ItemID) : 50;
	};

	constexpr float LowRatioThreshold = 0.25f;   // 비율 25% 미만 → 부족
	constexpr float HighRatioThreshold = 0.75f;  // 비율 75% 이상 → 과다

	const FItemSlot* LowestRatioSlot = nullptr;
	float LowestRatio = 1.f;
	const FItemSlot* HighestRatioSlot = nullptr;
	float HighestRatio = 0.f;

	for (const FItemSlot& Slot : Inventory)
	{
		if (!Slot.bIsTradeGood) continue;

		const int32 MaxStock = LookupMaxStock(Slot.ItemID);
		if (MaxStock <= 0) continue; // 잘못된 데이터 방어

		const float Ratio = static_cast<float>(Slot.Quantity) / static_cast<float>(MaxStock);

		if (Ratio < LowRatioThreshold && Ratio < LowestRatio)
		{
			LowestRatio = Ratio;
			LowestRatioSlot = &Slot;
		}
		if (Ratio >= HighRatioThreshold && Ratio > HighestRatio)
		{
			HighestRatio = Ratio;
			HighestRatioSlot = &Slot;
		}
	}

	if (LowestRatioSlot)
	{
		const int32 MaxStock = LookupMaxStock(LowestRatioSlot->ItemID);

		OutItemID = LowestRatioSlot->ItemID;
		OutType = EQuestType::Fetch;
		// 목표: MaxStock의 절반(50%)까지 채우는 데 필요한 양
		OutAmount = FMath::Max(1, (MaxStock / 2) - LowestRatioSlot->Quantity);
		return true;
	}

	if (HighestRatioSlot)
	{
		OutItemID = HighestRatioSlot->ItemID;
		OutType = EQuestType::Sell;
		// 목표: 현재 보유량의 절반을 처분 요청
		OutAmount = FMath::Max(1, HighestRatioSlot->Quantity / 2);
		return true;
	}

	return false; // 재고가 다 적당한 수준이면 지금은 퀘스트 발생 안 시킴
}

// ===================================================================
// JSON / GBNF 빌드
// ===================================================================
TArray<FItemSlot> ULlamaClientSubsystem::CalculateReward(FName TargetItemID, int32 TargetAmount, float DifficultyMultiplier) const
{
	const UStarizonGameInstance* GI = Cast<UStarizonGameInstance>(GetGameInstance());
	const int32 UnitPrice = GI ? GI->GetItemBasePrice(TargetItemID) : 10; // 데이터 없으면 기본 10

	const int32 GoldAmount = FMath::RoundToInt(TargetAmount * UnitPrice * DifficultyMultiplier);

	TArray<FItemSlot> Reward;
	Reward.Add(FItemSlot{ TEXT("gold"), GoldAmount, false });
	return Reward;
}

void ULlamaClientSubsystem::OnHttpResponseReceived(FHttpRequestPtr Request,
	FHttpResponsePtr Response,
	bool bWasSuccessful,
	FName MerchantID,
	FString PersonalityTag,
	FName DecidedItemID,
	EQuestType DecidedType,
	int32 DecidedAmount,
	int32 AttemptNumber,
	TFunction<void(bool, const FQuestData&)> OnComplete)
{
	auto HandleFailure = [this, MerchantID, PersonalityTag, DecidedItemID, DecidedType, DecidedAmount, AttemptNumber, OnComplete](const TCHAR* Reason)
		{
			if (AttemptNumber < MaxRetryAttempts)
			{
				UE_LOG(LogTemp, Warning, TEXT("OnHttpResponseReceived: %s - 재시도 (%d/%d)"), Reason, AttemptNumber + 1, MaxRetryAttempts);
				SendQuestRequest(MerchantID, PersonalityTag, DecidedItemID, DecidedType, DecidedAmount, AttemptNumber + 1, OnComplete);
			}
			else
			{
				UE_LOG(LogTemp, Error, TEXT("OnHttpResponseReceived: %s - 재시도 소진, 템플릿 폴백 사용"), Reason);
				OnComplete(true, BuildFallbackQuest(MerchantID, DecidedItemID, DecidedType, DecidedAmount));
			}
		};

	if (!bWasSuccessful || !Response.IsValid())
	{
		HandleFailure(TEXT("HTTP 요청 실패(서버 미구동 여부 확인)"));
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("[디버그] 서버 원본 응답: %s"), *Response->GetContentAsString());

	TSharedPtr<FJsonObject> OuterJson;
	TSharedRef<TJsonReader<>> OuterReader = TJsonReaderFactory<>::Create(Response->GetContentAsString());
	if (!FJsonSerializer::Deserialize(OuterReader, OuterJson) || !OuterJson.IsValid())
	{
		HandleFailure(TEXT("응답 파싱 실패"));
		return;
	}

	const TArray<TSharedPtr<FJsonValue>>* ChoicesArray = nullptr;
	if (!OuterJson->TryGetArrayField(TEXT("choices"), ChoicesArray) || !ChoicesArray || ChoicesArray->Num() == 0)
	{
		HandleFailure(TEXT("choices 필드 없음"));
		return;
	}

	const TSharedPtr<FJsonObject> ChoiceObj = (*ChoicesArray)[0]->AsObject();
	if (!ChoiceObj.IsValid())
	{
		HandleFailure(TEXT("choices[0]이 객체가 아님"));
		return;
	}

	const TSharedPtr<FJsonObject>* MessageObj = nullptr;
	FString ModelOutput;
	if (!ChoiceObj->TryGetObjectField(TEXT("message"), MessageObj) ||
		!MessageObj ||
		!(*MessageObj)->TryGetStringField(TEXT("content"), ModelOutput))
	{
		HandleFailure(TEXT("message.content 필드 없음"));
		return;
	}

	FString QuestText;
	if (!ParseQuestResponse(ModelOutput, QuestText))
	{
		HandleFailure(TEXT("quest_text 파싱 실패"));
		return;
	}

	FQuestData Quest;
	Quest.QuestID = FName(*FString::Printf(TEXT("%s_%d"), *MerchantID.ToString(), FMath::RandRange(0, 999999)));
	Quest.QuestText = QuestText;
	Quest.QuestType = DecidedType;
	Quest.TargetItemID = DecidedItemID;
	Quest.TargetAmount = DecidedAmount;
	Quest.QuestState = EQuestState::Proposed;
	Quest.GiverMerchantID = MerchantID;
	Quest.TimeLimit = 0.f;
	// 보상은 LLM이 아니라 게임 로직이 계산 (기획서 5.6). 수락 전에 확정해서 제안 UI가 보상을 표시할 수 있게 함.
	// [TODO] DecidedType(Sell/Fetch)이나 난이도에 따라 DifficultyMultiplier를 다르게 줄 수 있음 — 지금은 1.0 고정.
	Quest.RewardItems = CalculateReward(DecidedItemID, DecidedAmount);

	OnComplete(true, Quest);
}

void ULlamaClientSubsystem::SendQuestRequest(FName MerchantID, const FString& PersonalityTag, FName DecidedItemID, EQuestType DecidedType, int32 DecidedAmount, int32 AttemptNumber, TFunction<void(bool, const FQuestData&)> OnComplete)
{
	const FString Payload = BuildRequestPayload(MerchantID, PersonalityTag, DecidedItemID, DecidedType, DecidedAmount);

	TSharedRef<IHttpRequest> HttpRequest = FHttpModule::Get().CreateRequest();
	HttpRequest->SetURL(ApiUrl);
	HttpRequest->SetVerb(TEXT("POST"));
	HttpRequest->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	HttpRequest->SetContentAsString(Payload);

	HttpRequest->OnProcessRequestComplete().BindUObject(
		this, &ULlamaClientSubsystem::OnHttpResponseReceived, MerchantID, PersonalityTag, DecidedItemID, DecidedType, DecidedAmount, AttemptNumber, OnComplete);

	HttpRequest->ProcessRequest();
}

FQuestData ULlamaClientSubsystem::BuildFallbackQuest(FName MerchantID, FName DecidedItemID, EQuestType DecidedType, int32 DecidedAmount) const
{
	const bool bIsFetch = (DecidedType == EQuestType::Fetch);

	const UStarizonGameInstance* GI = Cast<UStarizonGameInstance>(GetGameInstance());
	const FString ItemName = GI ? GI->GetItemDisplayName(DecidedItemID) : DecidedItemID.ToString();

	const FString QuestText = bIsFetch
		? FString::Printf(TEXT("요즘 %s이(가) 부족해서 말이야, 좀 구해다 줄 수 있겠나?"), *ItemName)
		: FString::Printf(TEXT("%s이(가) 너무 많이 쌓였는데, 좀 사가지 않겠나?"), *ItemName);

	FQuestData Quest;
	Quest.QuestID = FName(*FString::Printf(TEXT("%s_%d"), *MerchantID.ToString(), FMath::RandRange(0, 999999)));
	Quest.QuestText = QuestText;
	Quest.QuestType = DecidedType;
	Quest.TargetItemID = DecidedItemID;
	Quest.TargetAmount = DecidedAmount;
	Quest.QuestState = EQuestState::Proposed;
	Quest.GiverMerchantID = MerchantID;
	Quest.TimeLimit = 0.f;
	Quest.RewardItems = CalculateReward(DecidedItemID, DecidedAmount);

	return Quest;
}

FString ULlamaClientSubsystem::BuildRequestPayload(FName MerchantID, const FString& PersonalityTag, FName DecidedItemID, EQuestType DecidedType, int32 DecidedAmount) const
{
	const bool bIsFetch = (DecidedType == EQuestType::Fetch);

	const UStarizonGameInstance* GI = Cast<UStarizonGameInstance>(GetGameInstance());
	const FString ItemName = GI ? GI->GetItemDisplayName(DecidedItemID) : DecidedItemID.ToString();

	const FString SystemMessage = FString::Printf(
		TEXT("당신은 항구 상인 '%s'입니다. 성격: %s.\n")
		TEXT("당신은 지금 손님에게 실제로 말을 거는 상인입니다. 설명문이 아니라 진짜 대사만 말합니다."),
		*MerchantID.ToString(), *PersonalityTag);

	// [변경] 규칙 판단은 이미 끝남 — 프롬프트는 "이미 정해진 상황"만 알려주고 대사만 요청
	// (3주차 검증에서 프롬프트가 너무 짧으면 모델이 맥락을 못 잡고 엉뚱한 텍스트를 냄 — 확인됨)
	const FString UserMessage = FString::Printf(
		TEXT("당신의 가게에서 '%s' 아이템이 %s.\n")
		TEXT("\n")
		TEXT("[지시]\n")
		TEXT("손님에게 이 상황을 자연스럽게 전하는 대사를 한 마디만 지으십시오.\n")
		TEXT("- 아이템 이름은 대사에 넣어도 되지만, 수량 숫자나 목록 같은 설명은 넣지 마십시오.\n")
		TEXT("- 반드시 한국어 구어체로, 실제 상인이 입으로 말하듯 자연스럽게 쓰십시오.\n")
		TEXT("- 예: \"이보게, 지금 옷감이 다 떨어졌는데 좀 구해다 줄 수 있겠나?\" — 이 예와 똑같이 쓰지 말고 새로 지으십시오.\n")
		TEXT("- 영어나 다른 언어는 절대 섞지 마십시오.\n"),
		*ItemName,
		bIsFetch ? TEXT("부족해서 손님이 구해다 주기를 바라는 상황")
		         : TEXT("너무 많이 쌓여서 손님에게 싸게 팔아넘기고 싶은 상황"));

	TArray<TSharedPtr<FJsonValue>> Messages;
	TSharedRef<FJsonObject> SystemObj = MakeShared<FJsonObject>();
	SystemObj->SetStringField(TEXT("role"), TEXT("system"));
	SystemObj->SetStringField(TEXT("content"), SystemMessage);
	Messages.Add(MakeShared<FJsonValueObject>(SystemObj));

	TSharedRef<FJsonObject> UserObj = MakeShared<FJsonObject>();
	UserObj->SetStringField(TEXT("role"), TEXT("user"));
	UserObj->SetStringField(TEXT("content"), UserMessage);
	Messages.Add(MakeShared<FJsonValueObject>(UserObj));

	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetArrayField(TEXT("messages"), Messages);
	Root->SetStringField(TEXT("grammar"), BuildQuestGrammar(DecidedItemID, DecidedType, DecidedAmount));
	Root->SetNumberField(TEXT("temperature"), 0.7);
	Root->SetNumberField(TEXT("n_predict"), 200);
	Root->SetNumberField(TEXT("repeat_penalty"), 1.3);

	FString Output;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Output);
	FJsonSerializer::Serialize(Root, Writer);
	return Output;
}

FString ULlamaClientSubsystem::BuildQuestGrammar(FName DecidedItemID, EQuestType DecidedType, int32 DecidedAmount) const
{
	const FString TypeStr = (DecidedType == EQuestType::Sell) ? TEXT("sell") : TEXT("fetch");

	// [변경] quest_type/target_item_id/target_amount는 이미 코드가 결정했으므로
	// GBNF에 "고정 리터럴"로 박아넣음 — LLM은 quest_text 외엔 아무것도 생성하지 않음
	return FString::Printf(
		TEXT("root ::= \"{\" ws \"\\\"quest_type\\\":\\\"%s\\\",\" ws ")
		TEXT("\"\\\"quest_text\\\":\" ws string \",\" ws ")
		TEXT("\"\\\"target_item_id\\\":\\\"%s\\\",\" ws ")
		TEXT("\"\\\"target_amount\\\":%d\" ws \"}\" ws\n")
		// 한글 음절(가-힣) + 자모(ㄱ-ㅎ, ㅏ-ㅣ) + 문장부호/공백만 허용. 영문/숫자 제외 — 모델이 라틴 쓰레기를 뱉는 걸 문법으로 차단.
		TEXT("string ::= \"\\\"\" [가-힣ㄱ-ㅎㅏ-ㅣ,.!?~· ]{10,120} \"\\\"\"\n")
		TEXT("ws ::= [ \\t\\n]{0,3}\n"),
		*TypeStr, *DecidedItemID.ToString(), DecidedAmount);
}

bool ULlamaClientSubsystem::ParseQuestResponse(const FString& RawJson, FString& OutQuestText) const
{
	TSharedPtr<FJsonObject> JsonObject;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(RawJson);

	if (!FJsonSerializer::Deserialize(Reader, JsonObject) || !JsonObject.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("ParseQuestResponse: JSON 파싱 실패. Raw=%s"), *RawJson);
		return false;
	}

	if (!JsonObject->TryGetStringField(TEXT("quest_text"), OutQuestText))
	{
		UE_LOG(LogTemp, Error, TEXT("ParseQuestResponse: quest_text 필드 없음. Raw=%s"), *RawJson);
		return false;
	}

	return true;
}
