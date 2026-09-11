# Starizon Light — 프로젝트 컨텍스트

새 세션에서 이 파일을 먼저 읽고 시작할 것.

---

## 프로젝트 개요

- **게임**: Starizon Light — PC 싱글플레이어 해상 무역 RPG (대항해시대 계열)
- **엔진**: UE 5.7 / **모듈명**: `GameCapstone` / API 매크로: `GAMECAPSTONE_API`
- **프로젝트 경로**: `D:\UnrealProject\GameCapstone`
- **소스 컨트롤**: Perforce (P4V). 코드 열람용 공개 저장소 `github.com/AL13aris/StarizonLight`도 있음 — Perforce 원본에서 `Source/`·`Config`·`.uproject`만 복사한 소스 전용 사본(`Content/`는 구매 에셋 문제로 제외, 빌드 불가). 미사용 템플릿/대체된 코드 정리해 약 3,000줄·20개 클래스만 유지
- **핵심 차별점**: 로컬 LLM(llama.cpp) 기반 동적 NPC 퀘스트 생성 — **논문 검증 목적**: "LLM으로 실시간 퀘스트 생성이 가능한가"가 핵심 연구 질문. → **2026-08-29 기준: 실시간 생성 → 수락 → 완료 → 보상 → 상인 재고 반영 → 자연 종료까지 전 경로 인게임 검증 완료** (6.3·6.4·6.5). 남은 건 함선/AI/UI. 최종 완성 조건에 "플랫폼(스팀) 승인"이 포함되어 있으나, 스팀은 첫 등록 시 앱 수수료 납부 후 최소 30일 규정이 있어 남은 기간 내 실제 라이브는 물리적으로 불가능 — 지도교수 확인 필요한 사안
- **기간**: 2개월(8주) 캡스톤, **현재 약 2주 남음**

## 팀 구성 및 역할

| 팀원 | 역할 |
|---|---|
| **김준희** (사용자) | 팀장/주 프로그래머 — 시스템 매니저, 플레이어, LLM 연동, NPC, 함선, 통합 |
| 서민규 | UE 입문, 함선 이동/물리(초기 버전), 섬 레벨 디자인 |
| 최민승 | UI/UX (WBP 위젯 전반) |
| 김하선 | 교역 데이터(FTradeGoodData), NPC 성격 태그, 메인 퀘스트 대사 JSON, QA |
| 손정제 | 보조 작업 (critical path 제외) |

---

## 사용자와의 작업 방식 (중요)

**기본은 힌트 기반 학습 방식.** 사용자가 직접 요청한 방식이며, 기본값으로 지킬 것.

- ❌ 완성된 함수 바디를 그대로 제공하지 않는다 (기본값)
- ✅ "이 함수가 뭘 해야 하는지"(의도/순서/주의점)와 필요한 API 이름 정도의 힌트만 제공
- ✅ 사용자가 작성한 코드를 보여주면 **틀린 부분만 짚어주고**, 정답을 다시 써주지 않는다
- ✅ 사용자가 "답을 알려줘"라고 명시적으로 요청하면 그때는 제공
- **실측 경향**: 시간 압박이 큰 작업(물리 튜닝, 버그 디버깅 등)에서는 사용자가 힌트 단계를 건너뛰고 "바로 코드 줘"라고 명시적으로 요청하는 경우가 잦음 — 이런 요청은 즉시 따를 것. 기본값을 부정하는 게 아니라 상황별 예외.

**기타 소통 방식**
- 새 시스템은 항상 "기획서 스펙 확인 → 헤더 작성 → cpp 구현 → 빌드 → 실전 검증" 순서로 진행
- 결정이 필요한 지점에서는 선택지를 제시하고 사용자가 고르게 한다
- 개발일지는 세션 종료 시 사용자가 요청하면 작성 (영문 파일명 하나만 생성 — 한글 파일명 중복 생성 금지)
- **기획서 표에 함수가 명시돼 있어도 실제 구현 여부는 반드시 코드로 재확인할 것** (아래 CalculateReward() 사례 참고 — 표에는 있었지만 실제로는 호출하는 곳이 어디에도 없었음)

---

## 완료된 작업

### 6.7 시스템 매니저 ✅ (완료·검증)
- `StarizonTypes.h` — `FItemSlot`(ItemID/Quantity/bIsTradeGood), `FQuestData`(RewardItems 포함), `EQuestType`(Sell/Fetch), `EQuestState`(None/Proposed/Accepted/Completed/Expired), `FMerchantInventory`, `FDialogueLine`
- `UInventorySubsystem` — AddItem/RemoveItem/GetItemCount/GetTradeGoods/GetAllItems/SetAllItems, `OnInventoryChanged` 델리게이트
- `UStarizonGameInstance` — 레벨/경험치(임계치 100×레벨), `SetLastPort()`(자동저장 트리거), 세이브/로드, `GetActiveQuests()`, `AcceptQuest()`, `HasAcceptedQuestFrom()`
- `UWorldTimeSubsystem` — 1초=N분 배속, `OnGameDayChanged` 델리게이트
- `USaveGameStarizon` — 인벤토리/퀘스트/레벨/항구/날짜 직렬화

**중요 설계 결정**: 골드는 별도 변수가 아니라 `FItemSlot{ItemID:"gold", bIsTradeGood:false}`로 관리. 인벤토리는 `UInventorySubsystem`이 단일 진실 공급원(컴포넌트 아님).

### 6.1 플레이어 ✅ (완료·검증)
- `IInteractable` 인터페이스 — `OnInteract(AActor* InstigatorActor)` ※ 파라미터명이 `Instigator`면 `AActor` 멤버와 충돌(C4458)
- `APlayerCharacter` — 콜리전 오버랩 기반 상호작용(라인트레이스 아님), Enhanced Input
  - `InteractionDetector`: `SetSphereRadius(150.f)`, `SetCollisionProfileName("OverlapAllDynamic")` 필수
  - `Move`/`Look`은 `ETriggerEvent::Triggered`, `Interact`/`Jump`는 `Started`/`Completed`
  - `Move`→`DoMove`, `Look`→`DoLook` 분리 패턴 (UI 등 다른 입력 경로 대비)
  - `DoLook`에서 `AddControllerPitchInput(-Pitch)` — 상하 반전 적용됨
  - 기존 Input 에셋: `IA_Interact`, `IA_Jump`, `IA_Look`, `IA_Move`, `IMC_Player` — 함선 쪽에서 `IA_Look`/`IA_Interact` 재사용함(아래 6.2 참고)
  - `SetupPlayerInputComponent()`에서 `AddMappingContext(DefaultMappingContext)` 직접 호출 — **`Possess()`될 때마다 자동 재실행되므로, 배 하선 후 재탑승해도 `IMC_Player` 재적용을 별도 코드로 안 챙겨도 됨**

### 6.5 LLM 연동 ✅ (완료·검증, 재시도/폴백 로직 추가 완료)
- `ULlamaServerLauncherSubsystem` — llama-server 자동 실행/종료, GPU 자동 감지, `ULLMConfigData`(DA_LLMConfig) 에셋에서 ModelPath/GPULayers 읽음
- `ULlamaClientSubsystem` — 엔드포인트 `http://localhost:8080/v1/chat/completions`

**핵심 설계 (3주차 검증 후 개정)**
- `DecideQuestParameters()`가 **코드로** quest_type/target_item_id/target_amount를 먼저 확정 (MaxStock 대비 비율: 25% 미만→Fetch, 75% 이상→Sell, 중간 구간은 중앙값에서 가장 먼 아이템 선택)
- **LLM은 `quest_text`(대사)만 생성** — 판단과 표현을 분리해 필드 간 논리 모순을 원천 차단
- GBNF에 quest_type/target 등을 **고정 리터럴로 박아넣음**

**[신규] 재시도/폴백 로직** (기획서상 "설계는 있었으나 구현 안 됨" 상태였다가 이번에 구현)
- `RequestQuest()` → `SendQuestRequest(..., AttemptNumber=0, ...)` 호출로 변경
- `OnHttpResponseReceived()`의 모든 실패 지점(HTTP 실패, JSON 파싱 실패, `choices`/`message.content`/`quest_text` 필드 없음)이 공통 `HandleFailure` 람다로 처리됨
  - `AttemptNumber < MaxRetryAttempts`(=1)면 `SendQuestRequest()`로 재시도
  - 재시도까지 소진되면 `BuildFallbackQuest()`가 하드코딩된 한국어 템플릿 문장으로 `FQuestData`를 만들어 `OnComplete(true, ...)` 반환 — 즉 플레이어 입장에선 항상 정상적인 퀘스트로 보임
  - `AMerchantNPC` 쪽 콜백 코드는 전혀 안 건드려도 됨 (`bSuccess`가 이제 "재고 안정 상태"일 때만 false)
- ~~[TODO] 폴백 템플릿 아이템 표시명 내부 ID 노출~~ → **해결됨 (2026-08-29)**: `BuildFallbackQuest()`/`BuildRequestPayload()`가 `UStarizonGameInstance::GetItemDisplayName()`(FTradeGoodData의 한글 `DisplayName`) 사용. DataTable 로드 실패 시에만 ID 문자열 폴백.

**[신규] FTradeGoodData 연동 (2026-08-29)** — 아래 6.4 참고
- `CalculateReward()` — `static` 해제, `UStarizonGameInstance::GetItemBasePrice()`(FTradeGoodData) 조회. **이중 용도**: Fetch=플레이어가 받을 보상, Sell=플레이어가 낼 구매대금. 데이터 없으면 단가 10.
- `RequestQuest()`/`DecideQuestParameters()` — `MaxStockLookup` 파라미터 제거, 내부에서 `GI->GetItemMaxStock()` 조회 (데이터 없으면 50)
- `ULlamaClientSubsystem`(UGameInstanceSubsystem)에는 `GetGameInstance<T>()` 템플릿 없음 → `Cast<UStarizonGameInstance>(GetGameInstance())`

**시행착오 기록 (재발 방지)**
- `/completion`(raw) → `/v1/chat/completions`(chat) 전환이 대사 품질 문제의 근본 해결책이었음. instruction-tuned 모델은 chat 모드에서만 지시를 따름
- GBNF의 반복 규칙(`+`, `*`)은 반드시 상한 필요 — 없으면 숫자/문자 폭주
- 현재 GBNF: `string ::= "\"" [가-힣ㄱ-ㅎㅏ-ㅣ,.!?~· ]{10,120} "\""`, `ws ::= [ \t\n]{0,3}` — quest_type/target은 고정 리터럴
  - ⚠️ 초기엔 `[ㄱ-힣a-zA-Z...]`였는데 모델이 라틴 쓰레기(`"떨어졌awaedwaf..."`)를 뱉었음. `a-zA-Z` 제거. 또 `ㄱ-힣`(U+3131~U+D7A3)은 중간에 CJK 한자 블록 포함 → `가-힣`(U+AC00~)으로 좁혀 한자도 차단
- `repeat_penalty: 1.3` 적용
- 프롬프트를 너무 축약하면 모델이 맥락을 못 잡고 영어/헛소리 생성 → 충분한 맥락 유지 필요
- 모델: `gemma-4-12B-it-QAT-Q4_0.gguf` (E2B → 12B QAT로 교체, 응답 700~1300ms)

### 6.4 교역 데이터 (FTradeGoodData) 🟡 (코드·기본 데이터 연동·검증 완료, 데이터 검수·확장 남음)
원래 김하선 담당·미완 상태였으나 2026-08-29에 코드 연동. 상세: `Private/SystemManager/_WorkLog.md`, `Private/LLM/_WorkLog.md`.
- `FTradeGoodData : FTableRowBase` — `Public/Player/StarizonTypes.h`에 정의 (`#include "Engine/DataTable.h"`). 컬럼: `DisplayName`(한글), `Category`, `BaseProduction`, `MaxStock`, `BasePrice`. **행 Name = ItemID** (파스칼케이스 영문: `Wheat`, `Cloth`, `GoldBar`... — 화폐 `"gold"`와 구분)
- `DT_TradeGoods` DataTable — `Content/_Main/06_Data/DT_TradeGoods` (42행). `UStarizonGameInstance::Init()`에서 `LoadObject`로 로드 (경로 상수 `TradeGoodTablePath`, 다르면 여기 수정). **에셋 없어도 코드는 기본값(MaxStock 50 / BasePrice 10)으로 동작.**
- `UStarizonGameInstance` 조회 API: `FindTradeGood(FName)`, `GetItemMaxStock`, `GetItemBasePrice`, `GetItemDisplayName`, `GetTradeLookupMaps(OutBaseProd, OutMax)`
- 소비처: `AMerchantNPC`(재고 상한·리필·퀘스트 판단), `ULlamaClientSubsystem`(MaxStock 비율 판단·`CalculateReward` 단가·폴백/프롬프트 한글명)
- **남은 것**: 원본 엑셀(`FTradeGoodData v4.0.xlsx`)의 `Weight`(kg, 화물 적재량용) 컬럼 미반영, `Categories`·`Merchant`(상인 유형별 취급 카테고리·성격) 시트 미연동. 데이터 값 밸런스 검수는 김하선.

### 6.3 NPC/상인 ✅ (대화·제안·완료·보상·재고 파이프라인 전부 완료·인게임 검증)
- `ABaseNPC` — `ACharacter` + `IInteractable`, `OnInteract_Implementation()`(virtual), `ZoomToNPC()`
  - `ZoomToNPC()`는 카메라 이동이 아니라 **대화 UI 위젯을 띄우는 방식**으로 결정 (구현 비용 절감)
  - `DialogueWidgetClass`(TSubclassOf<UUserWidget>) 슬롯만 있고 아직 실제 위젯 미연결
- `IQuestGiver` 인터페이스 — `GetCurrentQuest()`, `RequestNewQuest()`
- `AMerchantNPC` — `ABaseNPC` + `IQuestGiver`, `MerchantID`(FName), `PersonalityTag`(**FString**), `Inventory`(FMerchantInventory)
  - `GetInventorySnapshot()` — TMap → TArray<FItemSlot> 변환
  - `RequestNewQuest_Implementation()` — 잠금 체크(`HasAcceptedQuestFrom`) → 이미 수락한 퀘스트 있으면 `CheckQuestExpiry()`(완료 감지) → 없으면 `bQuestRequestInProgress` 가드 후 `ULlamaClientSubsystem::RequestQuest()` → 콜백에서 `AcceptQuest()` (⚠️ 제안 UI 없이 즉시 자동수락 — WBP_QuestProposal 연동 시 "제안만 하고 대기"로 분리 필요)
  - `OnInteract_Implementation()` — `Super::` 호출 후 `IQuestGiver::Execute_RequestNewQuest(this)`
- `AMainQuestNPC` — `ABaseNPC` 상속(IQuestGiver 미구현), `ScriptedLines`, `CurrentLineIndex`, `LoadDialogueFromJson()`, `PlayDialogueSequence()`
- `UMainQuestManager` (GameInstanceSubsystem) — `ChapterSequence`(TArray<FString>), `CurrentStageIndex`, `AdvanceToNextStage()`, `GetCurrentStagePath()`
  - `Initialize()`에서 챕터 순서 하드코딩 (서브시스템은 블루프린트 자식을 못 만들어서)

**✅ 퀘스트 완료/보상 파이프라인 — 구현·인게임 검증 완료 (2026-08-29)**
기획서(6.5 표)에 설계만 있고 코드가 통째로 빠져있던 부분을 구현함. 상세는 `Private/NPC/_WorkLog.md`, `Private/SystemManager/_WorkLog.md`.

- `UStarizonGameInstance::TryCompleteQuest(FName MerchantID, FQuestData& OutCompletedQuest, FString& OutFailReason)` (신규) — 해당 상인의 `Accepted` 퀘스트를 인벤토리와 대조 → 조건 충족 시 처리 → `State=Completed` → `ActiveQuests`에서 제거 → `SaveToSlot()`
- `AMerchantNPC::CheckQuestExpiry()` (신규, 기획서 이름 유지) — `RequestNewQuest_Implementation()` 흐름에서 이미 수락한 퀘스트가 있으면 `TryCompleteQuest()` 호출. 완료 후 상인 `ItemStock` 갱신.
- **Fetch/Sell 대칭 모델** (사용자 결정):
  - **Fetch(조달)** = 플레이어가 상인에게 **판매**. 완료조건: `TargetItemID`를 `TargetAmount` 보유. → 물건 차감 + 골드 지급, 상인 재고 `+= TargetAmount`
  - **Sell(처분)** = 상인이 플레이어에게 **판매** (플레이어가 구매). 완료조건: **골드** `가격` 보유. → 골드 차감 + 물건 지급, 상인 재고 `-= TargetAmount`
  - 가격/보상 = `CalculateReward()` = `TargetAmount × BasePrice(FTradeGoodData) × DifficultyMultiplier(현재 1.0)`
- `AMerchantNPC` 재고 리필 — `BeginPlay()`에서 `UWorldTimeSubsystem::OnGameDayChanged` 구독 → `HandleGameDayChanged()`가 매일 `FMerchantInventory::RefillOnArrival()` (FTradeGoodData의 BaseProduction/MaxStock 사용). `EndPlay()`에서 구독 해제.
- **더블 인터랙션 가드** — `bQuestRequestInProgress` 플래그. LLM 비동기 응답 대기 중 재대화 시 퀘스트 중복 수락 방지. 콜백 람다는 `TWeakObjectPtr<AMerchantNPC>`로 안전 캡처.
- 완료 시 `AddMerchantExp(TargetAmount)` (임시 공식, 기획서 3.3 확정 후 교체)

**인게임 검증 완료**: 수락→완료→보상→상인 재고 반영→리필→(재고 균형되면)퀘스트 자연 종료까지 Wheat/Cloth로 반복 확인. Sell 골드 부족 실패 케이스, DataTable BasePrice/MaxStock/한글명 조회 전부 정상. llama-server(gemma-4-12B) 실사용.

### 6.2 함선 전투 🟡 (C++ 완료, 에디터 조립/실전 튜닝 진행 중)

**배경 및 리팩토링**: 서민규가 만든 `AShipPawn`은 부력이 "가짜"(깊이 초과 시 `SetActorLocation`으로 강제 보정)라 물리 시뮬레이션과 충돌해 배가 통통 튐. 처음엔 `APlayerShipPawn` 단일 클래스로 재작성 시작했으나, **적 AI 함선도 만들 예정임을 고려해 base/subclass로 리팩토링**:
- `AShipBase` (공통) — 메시/부력/전투/함포/닻/이동/바람. 향후 적 함선도 이 클래스를 상속
- `APlayerShipPawn` (플레이어 전용) — 카메라, 입력, 탑승/하선(Possess)만 추가

**컴포넌트 구조 (⚠️ 처음 가정과 다름— 구매 에셋 실물 확인 후 수정)**
- `HullMesh` (`UStaticMeshComponent`, 루트) — 배 몸체. 물리(부력/Force/Torque) 전부 이 컴포넌트에 적용됨. ~~처음엔 배 전체가 Skeletal이라고 가정했으나, 실제로는 **선체는 Static, 돛/마스트만 Skeletal**~~
- `SailMesh` (`USkeletalMeshComponent`, HullMesh 자식) — `SK_Mast`. 돛 4장(`SK_Sail1~4`)과 깃발(`SK_Flag`)이 이 컴포넌트 자식으로 붙음(펴진 상태로 고정, 접힘 애니메이션은 구현 안 함)
  - 마스트 소켓 이름은 **`"32"`** (스켈레톤 트리에서 확인됨, 블루프린트 원본 참고 자료와 일치)
- `Buoyancy` (`UBuoyancyComponent`, 엔진 내장) — Water 모듈 필요(`Build.cs`에 `"Water"` 추가 완료)
- `Combat` (`UCombatComponent`, 기존 재사용)
- `LeftCannonPoint`/`RightCannonPoint` (`USceneComponent`) — 함포는 좌/우 2방향 확정. 실제 함포 메시(`SK_Cannon_*`, 9개 넘게 있음)는 전부 장식이고, 이 두 지점만 발사 기준점
- `AnchorChainRoot` (`USceneComponent`) — 닻 위치 기준점, 실제 `SK_Anchor`/`SK_Anchor-support` 메시는 이 아래 자식으로 배치

**이동/돛/바람**
- `SetSailPower()`/`Turn()` — Target/Current 분리, `Tick()`에서 `FInterpTo`로 보간 (`InputInterpSpeed=3.0f`)
- 돛 전개율(`CurrentSailPower`)이 0보다 크면 조향/전진 가능 (별도 `bIsSailOpen` bool 없이 이 값 자체로 판단 — 초기엔 별도 bool을 쓰다가 갱신 누락 버그가 있었음, 지금은 제거됨)
- 돛 입력은 **계단식(탭 방식)**으로 최종 확정 — `IA_Sail`을 `ETriggerEvent::Started`로 바인딩, 한 번 탭할 때마다 `SailStepSize`(0.25)만큼 `TargetSailPower` 증감, 놓아도 유지(스로틀)
- 바람은 **언리얼 엔진 내장 `AWindDirectionalSource` 액터**를 `BeginPlay()`에서 `GetAllActorsOfClass()`로 캐싱해서 사용 (커스텀 액터 클래스 아님)
  - include 경로는 `Engine/WindDirectionalSource.h` (⚠️ `GameFramework/`가 아님, 처음에 잘못 안내했던 적 있음), 컴포넌트는 `Components/WindDirectionalSourceComponent.h`
  - `ApplyWindModifier()` — `SailMesh->GetSocketRotation("32")`(마스트)과 바람 액터 회전 차이로 정렬도(0~1) 계산 → 바람 액터의 실제 `Strength`(`GetComponent()->Strength`)를 곱해서 최종 추진력 산출 (초기엔 각도 구간별 500/1000 고정값이었으나, 실제 Strength 반영으로 변경)

**추진력 적용 (여러 번의 시행착오 끝에 확정)**
- 추진력 방향은 `GetActorRotation()`의 **Yaw만 반영한 수평 벡터**(`FRotationMatrix(YawOnlyRotation).GetUnitAxis(EAxis::X)`)로 계산 — 배가 파도에 피칭/롤링해도 추진력 자체는 흔들리지 않게 하기 위함
- 힘은 `AddForce()`가 아니라 **`AddForceAtLocation()`**으로, 오프셋(`ForceApplyOffsetZ`, EditDefaultsOnly)만큼 위치를 이동시켜 적용
  - **이 오프셋은 반드시 `GetActorRotation().RotateVector(...)`로 로컬 좌표계 변환 후 적용해야 함** — 월드 좌표 그대로 쓰면 배가 기울 때마다 힘 적용 지점이 실제 무게중심 기준으로 어긋나며 자기강화(self-reinforcing) 회전이 발생함 (실제로 이 버그로 배가 무한 회전하는 문제를 오래 겪음)
  - 조향 토크는 `AddTorqueInDegrees(..., NAME_None, true)` — `bAccelChange=true`라 질량 무관하게 값 자체가 초당 각가속도(도/초²)로 작용함. 계수는 `TurnTorqueStrength`(EditDefaultsOnly)로 노출
- **`Force Max`/`ForceApplyOffsetZ`/`TurnTorqueStrength`는 전부 `EditDefaultsOnly`로 블루프린트에서 빌드 없이 즉시 조정 가능하게 만들어둠** — 물리 튜닝은 재빌드 없이 반복 테스트가 훨씬 빠르므로, 새 튜닝값 추가 시 이 패턴 유지할 것

**안정화(롤/피치) — 순수 물리로 해결 실패, 코드 안전장치로 우회**
- Pontoon 4개(뱃머리/배꼬리/좌현/우현 X자 배치, Radius 200 전후) 기반 부력으로는 큰/무거운 배(질량 6800kg대)가 파도나 가속에 쉽게 뒤집히거나 무한정 진동하는 문제를 물리 파라미터 조정만으로 해결하지 못함 (무게중심 오프셋, Pontoon 위치/개수, Buoyancy Damp/Damp2, Angular Damping, Max Angular Velocity, Inertia Tensor Scale 등 8가지 이상 시도)
  - 참고: 이는 업계에서도 알려진 어려운 문제(예: Crest 오션 시뮬레이션 엔진의 공식 이슈 트래커에도 "크고 무거운 배는 다중 부력점 방식으로 현실적 튜닝이 안 된다"는 리포트가 있음) — 완전한 리짓바디 물리 대신 회전을 제한/제어하는 하이브리드 방식이 실제 게임(특히 대형 선박 등장 게임)에서도 흔히 쓰임
- **최종 채택**: `Tick()` 맨 끝에서 매 프레임
  1. **복원 토크**(`SelfRightingStrength`, EditDefaultsOnly) — 현재 Roll/Pitch 각도에 비례해 반대 방향으로 지속적인 토크를 걸어 자동으로 수평 복원
  2. **하드 클램프**(`MaxTiltAngle`, EditDefaultsOnly, 기본 20도) — 그래도 순간적으로 각도를 넘으면 `SetActorRotation()`으로 강제로 각도를 눌러주고, Roll/Pitch 각속도만 0으로 제거(Yaw 각속도는 유지 — 조향 방해 안 하려고)
  - 이 두 겹 안전장치로 "물리는 최대한 자연스럽게 흔들리되, 특정 각도 이상은 절대 못 넘고, 넘으려 하면 서서히 되돌아온다"를 구현함

**함포 (블랙플래그 스타일로 재설계)**
- 평소: 카메라(마우스 시선) 방향이 배 기준 좌/우 어느 쪽인지 `FVector::CrossProduct(ShipForward, CameraForward).Z` 부호로 판별해 자동으로 그쪽 함포 발사 (좌클릭 = `IA_FireCannon`) — ⚠️ 부호가 실제로 맞는지 인게임 검증 아직 안 됨, 반대로 나오면 부호 반전
- 조준: `IA_Aim`(우클릭 등) 누르고 있는 동안 마우스 룩 입력이 카메라 회전 대신 포 궤적 Yaw/Pitch 오프셋(`AimYawOffset`/`AimPitchOffset`, ±`AimAdjustRange`도 이내)을 조절하도록 전환. `OnAimStateChanged(bool)`/`OnAimTrajectoryUpdated(float,float)`는 **`BlueprintImplementableEvent`**(C++에 정의부 작성 금지 — 작성하면 UHT 자동생성 정의와 충돌해 LNK2005 발생, 실제로 겪음)로 블루프린트 UI가 궤적선을 그리도록 이벤트만 던짐
- `FireCannonLeft()`/`FireCannonRight()`가 `FRotator AimOffset = FRotator::ZeroRotator` 선택 인자를 받도록 시그니처 변경 — 조준 오프셋 반영, 기본값 있어 AI 함선 등 기존 호출부는 안 건드려도 됨
- 재장전: `CanFireLeft()`/`CanFireRight()`가 `GetWorld()->GetRealTimeSeconds() - LastFireTime >= ReloadTime` 비교
- `ACannonballProjectile` — `USphereComponent`(콜리전, Radius 50 — 처음 15는 너무 작아 터널링 우려로 키움) + `UStaticMeshComponent` + `UProjectileMovementComponent`, `OnHit`에서 `IDamageable` 구현 여부 확인 후 데미지, `InitialLifeSpan`으로 자동 소멸. 실제 외형은 `BP_Cannonball`(블루프린트 자식)에서 채우고 `ProjectileClass`에 등록하는 방식

**닻**
- `FTimeline`(`AnchorTimeline`) 기반 — 애니메이션 에셋(`AM_Anchor-support` 등) 대신 `AnchorChainRoot`의 `RelativeLocation.Z`를 커브(`Curve_AnchorLower`, (0,0)→(1,1))로 보간
- `DropAnchor()`/`RaiseAnchor()`가 `PlayFromStart()`/`Reverse()` 호출, `bIsAnchorLowered`/`bIsAnchorUntied` 상태 전환
- `BeginPlay()`에서 `FOnTimelineFloat`을 `BindUFunction()`으로 만들어 `AddInterpFloat(AnchorCurve, ...)` 바인딩 필수 — FTimeline은 블루프린트와 달리 자동 재생 안 되고 `Tick()`에서 매 프레임 `TickTimeline(DeltaTime)` 직접 호출해야 함

**탑승/하선/카메라**
- 조타핸들 상호작용은 기존 `IInteractable` 재사용(새 시스템 안 만듦). `OnInteract_Implementation()` → `BoardShip(Cast<APlayerCharacter>(InstigatorActor))`
- 탑승 시 플레이어는 애니메이션 없이 `SetActorHiddenInGame(true)` + 콜리전/Tick 비활성화, `PC->Possess(this)`로 전환. 하선 시 반대로 복구 + 배 앞쪽 위치로 재배치
- 카메라 줌: `ZoomIn()`/`ZoomOut()`/`ResetZoom()`이 `TargetZoomDistance` 조정, `Tick()`에서 `CameraArm->TargetArmLength`를 `FInterpTo`

**Enhanced Input 자산 (신규 6개 + 기존 2개 재사용)**
- 신규: `IA_Sail`(Axis1D, W+/S-, Negate 모디파이어), `IA_Turn`(Axis1D, A-/D+), `IA_FireCannon`(Digital, 좌클릭), `IA_Aim`(Digital, 우클릭), `IA_Anchor`(Digital, R), `IA_Zoom`(Axis1D, 마우스 휠) — 전부 `IMC_Ship`에 매핑
- 재사용: `IA_Look`, `IA_Interact`(탑승 중엔 하선 액션으로 재바인딩)
- `IA_Turn`처럼 "누르는 동안 값 갱신" 패턴은 **`Completed` 이벤트도 반드시 같이 바인딩**해서 놓았을 때 0으로 리셋해야 함 — 안 하면 손 뗀 후에도 마지막 입력값이 영원히 유지되어 무한 회전 (`ETriggerEvent::Triggered`만 바인딩했다가 실제로 겪은 버그)

**빌드 에러 시행착오 (재발 방지, 아래 "자주 겪은 함정"에도 통합)**
- `Water` 모듈 `Build.cs` 누락 → `WATER_API` 미정의 연쇄 에러
- `ACannonballProjectile`을 전방 선언만 하고 `TSubclassOf<>` `UPROPERTY`로 사용 → `UHT001`(실제 클래스 정의 필요, 전방 선언으론 부족 — 일반 포인터와 다름)
- `APlayerShipPawn` 클래스 선언에서 `public IInteractable` 상속 누락(include는 했으나 상속 안 함) → `E1455`(override 대상 없음) → 연쇄 에러
- `BlueprintImplementableEvent` 함수의 정의부를 `.cpp`에 실수로 작성 → `LNK2005`
- 힘 적용 코드 리팩토링 시 예전 `AddForce()` 줄을 안 지우고 `AddForceAtLocation()`을 추가만 함 → 힘이 매 프레임 두 번 걸려 롤/피치 요동

**구매 에셋**: `ShipSloopVol2` 사용 확정 (블루프린트 참고 자료와 소켓 구조가 일치해 재작업 최소화). 다른 후보(`Frigate`, `Galleonship`, `ShipBrigVol2`, `ShipFluyt`, `ShipOfTheLine`)는 함포/돛대가 훨씬 많아 시간상 보류

**에디터 조립 진행 상황**: `BP_PlayerShipPawn` 생성 완료(메시 연결, 함포/닻 위치 배치, 마스트 소켓명 설정, Buoyancy Pontoons 4개 배치, Input Action 6개 + `IMC_Ship` 매핑 완료). 물리 튜닝(ForceMax/ForceApplyOffsetZ/TurnTorqueStrength/SelfRightingStrength/MaxTiltAngle) 진행 중. `BP_Cannonball`/`Curve_AnchorLower` 생성 확인됨. **아직 남은 것**: 좌/우 함포 판별 부호 인게임 검증, 조준 궤적 UI(블루프린트 위젯), 최종 물리 밸런싱

---

## 진행 중 / 남은 작업 (우선순위 순 — 2주 남음 기준)

> ~~1순위 퀘스트 완료/보상 파이프라인~~ → **2026-08-29 완료·검증** (6.3 참고). ~~6.4 FTradeGoodData~~ → **코드 연동·검증 완료** (6.4 참고).

### 1순위 — 함선 에디터 조립 마무리 + 인게임 테스트
- 좌/우 함포 판별 부호 검증
- 조준 궤적 UI(블루프린트 위젯) — `OnAimTrajectoryUpdated` 바인딩
- 물리 밸런싱 최종 확정 (지금은 "안 뒤집히고 안 무한회전하는" 수준까지만 확보, 손맛은 미세조정 필요)

### 2순위 — 적 AI 함선 (기획서에 없는 영역, 최소 버전)
`AShipBase` 상속. 최소 상태 흐름(순찰→발견→추격→사격)부터 설계 필요. 명중률(`CalculateHitChance`) → 실제 탄퍼짐 반경 변환 로직도 이 시점에 같이 반영

### 3순위 — UI 연동
최민승이 만든 위젯들(`WBP_MainDialogue`, `WBP_QuestProposal`, `WBP_InteractPrompt`, `WBP_QuestSlot`, `WBP_QuestTracker`, `WBP_Trade` 등)의 필드/함수 확인 후 연결.
- `ABaseNPC::DialogueWidgetClass`에 `WBP_MainDialogue` 연결
- `AMerchantNPC` 퀘스트 콜백을 "제안만 표시 → 위젯 수락 버튼이 `AcceptQuest()` 호출"로 분리 (현재는 즉시 자동수락)
- 퀘스트 완료/실패 UI 갱신 델리게이트 신설 필요 (현재 `UE_LOG`만)
- **UI 연동 완료 후**: 디버그 코드 제거 — `APlayerCharacter::Debug_AddItem/PrintInventory/CompleteQuest/SkipDay` + 관찰용 `UE_LOG`들 (`UWorldTimeSubsystem::AdvanceDays`는 실기능이라 유지)

### 병행할 것
- 최민승에게 위젯 필드/함수 정보 재요청 (계속 대기 중)
- 김하선: FTradeGoodData 코드 연동 완료됨 → 데이터 값 밸런스 검수 + Weight/Categories/Merchant 시트 활용 방안 논의
- Steamworks 등록/앱 수수료 납부는 **오늘 중 처리 권장** — 개발 시간과 무관하게 늦출수록 30일 대기 시작만 늦어짐 (실제 라이브 여부와 별개로, 최소한 이 절차는 지금 시작해도 손해 없음)

### 작은 후속 (여유 될 때)
- `CalculateReward` `DifficultyMultiplier` 항상 1.0 — Fetch↔Sell 단가가 같아 한 상인 왕복 차익이 0. Sell을 싸게(<1.0) 하거나 항구 간 시세차 도입
- 시간 만료(`EQuestState::Expired`) 미구현 — `FQuestData::TimeLimit` 항상 0. 기획 확정 후
- `AMerchantNPC::HandleGameDayChanged` `DaysElapsed=1` 고정 — 세이브/로드로 여러 날 건너뛰면 catch-up 안 됨. `LastRefillDay` 추적
- `AddMerchantExp(TargetAmount)` 임시 공식 — 기획서 3.3 확정 후 교체

---

## 팀원에게 전달했거나 대기 중인 사항

- **서민규**: `AShipPawn`의 `AutoPossessPlayer = EAutoReceiveInput::Player0` 제거 요청 등 — 새 클래스(`AShipBase`/`APlayerShipPawn`)로 완전히 대체되면서 대부분 무의미해짐
- **김하선**: `FTradeGoodData v4.0.xlsx` 수령 → `DT_TradeGoods`로 임포트해 코드 연동 완료 (위 6.4). `GoldBar` ItemID·한글 `DisplayName`·`BaseProduction` 정수화 전부 반영됨. **남은 요청**: (1) 데이터 값 밸런스 검수 (2) `Weight`(kg) 활용처 미정 (3) `Categories`/`Merchant` 시트를 상인 스폰/성격 자동화에 쓸지 논의
- **최민승**: 위젯 필드/함수 정보 요청 필요 (UI 연동 시작 전) — 계속 대기 중

---

## 남은 TODO (코드 내 `[TODO]` 주석과 연동)

**2026-08-29 해결됨** (기록만 남김): ~~`CheckQuestExpiry()` 없음~~ / ~~`CalculateReward()` 호출부 없음·고정단가~~ / ~~`BuildFallbackQuest()` 표시명 ID 노출~~ / ~~`MaxStockLookup` 빈 맵~~ / ~~`RefillOnArrival()` 재고 상한 미적용~~ — 전부 6.3·6.4에서 처리.

**남은 것:**
- `FQuestData::TimeLimit` — 항상 0, 기획 확정 후 `EQuestState::Expired` 처리 추가
- `CalculateReward` `DifficultyMultiplier` — 항상 1.0 (Fetch↔Sell 단가 동일)
- `AMerchantNPC::HandleGameDayChanged` — `DaysElapsed=1` 고정, 여러 날 catch-up 안 됨 (`LastRefillDay` 필요)
- `AddMerchantExp(TargetAmount)` — 임시 공식
- 퀘스트 완료/실패 UI 델리게이트 없음 (`UE_LOG`만)
- `APlayerCharacter::Debug_*` 4개 + 관찰 `UE_LOG` — UI 연동 후 제거
- `AMainQuestNPC` — JSON의 `on_complete` 필드(예: `"spawn_hub_island"`)를 아직 파싱/처리 안 함
- `ABaseNPC::ZoomToNPC()` — 위젯 생성 코드는 있으나 `DialogueWidgetClass` 에셋 미할당
- 함선 물리 튜닝값들(`ForceMax`, `TurnTorqueStrength`, `ForceApplyOffsetZ`, `SelfRightingStrength`, `MaxTiltAngle`, `SailStepSize`, `AimAdjustRange/Speed`) — 전부 EditDefaultsOnly라 블루프린트에서 조정 가능하나, 최종값 아직 확정 안 됨
- FTradeGoodData: `Weight` 컬럼 미반영, `Categories`/`Merchant` 시트 미연동 (6.4 참고)

---

## 자주 겪은 함정 (재발 방지)

1. **빌드 안 하고 PIE 실행** — 코드 수정 후 반드시 빌드. 안 하면 이전 컴파일 결과로 실행되어 "코드가 반영 안 된 것처럼" 보임
2. **`.cpp` 첫 include는 반드시 자기 헤더** — UE 규칙, 어기면 "Expected X.h to be first header included"
3. **헤더는 전방 선언, `.cpp`는 실제 include** — 포인터 선언만 하면 전방 선언으로 충분, 실제 함수 호출/객체 생성 시엔 include 필요. **단, `UPROPERTY`가 붙은 `UCLASS`/`TSubclassOf<T>` 타입은 예외** — UHT의 별도 리플렉션 시스템이 실제 클래스 정의를 요구해서, 아직 없는 클래스를 참조하려면 최소 스텁이라도 `UCLASS()`로 먼저 만들어야 함(`UHT001` 에러로 나타남)
4. **`BlueprintNativeEvent`** — 정의는 `_Implementation` 접미사, 호출은 `Execute_` 접두사. `.cpp`에 `_Implementation`을 아예 안 써도 됨(블루프린트 전용 구현일 때). **`BlueprintImplementableEvent`는 이것과 다른 매크로 — C++에 정의부를 작성하면 안 됨**(선언만 하면 UHT가 자동 생성, 정의를 또 쓰면 `LNK2005` 중복 정의)
5. **헤더/cpp 시그니처 불일치** — 에러가 엔진 템플릿 코드까지 광범위하게 번짐. 에러가 많을 땐 "가장 먼저 발생한 에러"부터 볼 것
6. **`if (조건);`** — 세미콜론 하나로 조건문 무력화, 컴파일 에러 없이 조용히 깨짐
7. **엔진 기본 멤버와 이름 충돌** — `AActor::Instigator`, `AActor::TakeDamage` 등. 새 함수/파라미터 명명 시 먼저 확인
8. **UE 클래스 마법사** — 이름에 `U`/`A` 접두사를 직접 입력하면 `UU~`가 됨. USTRUCT만 있는 파일은 콘텐츠 브라우저 C++ 트리에 안 보임(정상)
9. **`FTradeGoodData` 등 콘텐츠 파일** — 팀원이 만든 데이터는 항상 스키마/컬럼명 검증 후 사용
10. **Perforce `DefaultEngine.ini` 충돌** — `GameInstanceClass` 설정이 팀원 간 자주 충돌. 병합 도구가 두 값을 다 남기는 경우가 있으니 결과를 눈으로 검증할 것
11. **다중 상속 목록에서 인터페이스 하나 누락** — `#include`는 했는데 `public IXxx` 상속을 빠뜨리면, 그 인터페이스 함수에 붙인 `override`가 "재정의 대상 없음"으로 처리되며(`E1455`) 뒤쪽 코드 파싱까지 연쇄로 깨짐. override 에러가 뜨면 상속 목록부터 확인
12. **물리: 위치 오프셋을 힘 적용에 쓸 때 월드/로컬 좌표 구분** — `FVector(0,0,offset)`을 그대로 쓰면 월드 좌표계 기준이라 액터가 회전하면 어긋남. `GetActorRotation().RotateVector(...)`로 감싸야 로컬 기준이 됨. 이거 놓치면 회전할수록 힘 방향도 같이 어긋나며 자기강화 진동/회전이 생김
13. **물리 리팩토링 시 예전 코드 삭제 누락** — `AddForce()`를 `AddForceAtLocation()`으로 바꾸면서 예전 줄을 안 지우면 힘이 중복 적용됨. 겉보기엔 "설정값이 이상해서 그런가" 싶은 증상으로 나타나 원인 찾기 오래 걸림 — 물리 이상 증상 디버깅 시 실제로 적용되는 코드 줄 자체를 먼저 눈으로 재확인
14. **Enhanced Input: "누르는 동안 값 갱신" 패턴은 `Completed`도 반드시 바인딩** — `Triggered`만 바인딩하면 키를 놓았을 때 값을 0으로 되돌리는 이벤트가 안 불려서, 마지막 입력값이 영원히 유지됨 (조향이 무한정 계속되는 형태로 나타남)
15. **엔진 클래스의 정확한 include 경로/API는 실제 소스 확인이 확실함** — 기억으로 안내하면 틀릴 수 있음(`AWindDirectionalSource` 경로를 처음에 잘못 안내했던 사례). Go to Definition이나 실제 헤더 원문 확인 권장
16. **기획서 표에 명시된 함수라도 실제 호출 여부는 별도 검증** — `CalculateReward()`처럼 구현은 있어도 아무도 안 부르는 "죽은 함수"가 있을 수 있음. 특히 "완료됨"으로 표시된 챕터라도 전체 흐름(수락→완료→보상)이 다 이어지는지 끝까지 추적할 것
17. **큰/무거운 배의 다중 부력점(Pontoon) 튜닝은 시간 제한 걸고 접근** — 업계에서도 어려운 문제로 알려져 있어 파라미터 조정만으로 끝없이 파고들 위험이 큼. 일정 시도 후 안 잡히면 각도 제한+복원 토크 같은 코드 안전장치로 우회하는 게 실용적
18. **`UGameInstanceSubsystem`에는 `GetGameInstance<T>()` 템플릿이 없음** — `AActor`엔 있어서 헷갈림. 서브시스템에서는 `Cast<UMyGI>(GetGameInstance())` 써야 함
19. **GBNF 문자 범위는 유니코드 코드포인트 기준** — `[ㄱ-힣]`(U+3131~U+D7A3)은 중간에 CJK 한자 블록(U+4E00~U+9FFF)을 통째로 포함함. 한글 음절만 원하면 `[가-힣]`(U+AC00~). 프롬프트로 "영어 금지" 해도 문법이 `a-zA-Z`를 허용하면 모델이 라틴 쓰레기를 뱉음 — 문법 쪽을 조여야 함
20. **비동기 콜백 전 재진입 가드** — LLM/HTTP처럼 응답이 늦는 비동기 요청은, 응답 오기 전 같은 트리거가 또 들어오면 중복 처리됨(퀘스트 2개 수락 등). `bXxxInProgress` 플래그로 막고, 콜백 람다는 `TWeakObjectPtr`로 대상을 안전 캡처
21. **읽기 전용(Perforce) 에셋에 넣은 값은 저장 안 됨** — `.uasset`/`.umap`이 체크아웃 안 됐으면 디테일 패널에서 편집해도 Save가 조용히 실패해 다음 실행 때 사라짐. 런타임 로그에서 값이 비어 보이면 이걸 먼저 의심. 테스트값은 코드 기본값으로 두거나 DataTable로 옮기는 게 안전

---

## 파일 경로 규칙

```
Source/GameCapstone/Public|Private/
    Player/      — StarizonTypes.h(FTradeGoodData 포함), Interactable.h, PlayerCharacter, InventorySubsystem
    SystemManager/ — StarizonGameInstance, WorldTimeSubsystem, SaveGameStarizon, MainQuestManager
    LLM/         — LlamaClientSubsystem, LlamaServerLauncherSubsystem, LLMConfigData(Public 직속)
    NPC/         — BaseNPC, MerchantNPC, MainQuestNPC, QuestGiver
    Ship/        — Damageable, CombatComponent, ShipBase, PlayerShipPawn, CannonballProjectile
```

**대사 JSON 위치**: `Content/_Main/02_Blueprints/NPC/Dialogue/*.json`
- 코드에서는 `FPaths::ProjectContentDir() + TEXT("_Main/02_Blueprints/NPC/Dialogue/") + FileName + TEXT(".json")`
- 챕터1 파일: `Chapter1_Opening`, `Chapter1_Event01~03`, `Chapter1_IntermediateStage`, `Chapter1_Ending`
- `Chapter1_Ending0`은 같은 장면의 화자 다른 버전(선원 시점) — 미사용이나 보관 중

**함선 관련 콘텐츠 위치**: `Content/_Main/02_Blueprints/Ship/Player/` — `BP_PlayerShipPawn`, `BP_Cannonball`, `Curve_AnchorLower`. Input 자산은 `Content/_Main/02_Blueprints/Ship/Player/ShipInput/`(추정, 실제 경로는 콘텐츠 브라우저에서 재확인)

**교역 데이터**: `Content/_Main/06_Data/DT_TradeGoods` (Row Struct `FTradeGoodData`, 42행). `UStarizonGameInstance::TradeGoodTablePath` 상수와 일치해야 함. 원본 CSV/엑셀은 김하선 관리.

**폴더별 작업 노트**: `Source/GameCapstone/Private/<영역>/_WorkLog.md` — 그 영역에서 뭘 했고 뭘 해야 하는지 인수인계 메모. 해당 영역 작업 시작 전에 읽고, 끝나면 갱신 (`folder-worklog` 스킬).

**Build.cs 필수 모듈**: `HTTP`, `Json`, `JsonUtilities`, `Water`(함선 부력용, 누락 시 `WATER_API` 미정의 에러)

**구매 에셋**: 함선은 `ShipSloopVol2` 사용 확정. 마스트 소켓명 `"32"`, 소켓/뼈대 이름은 항상 스켈레톤 에디터에서 실물 확인 후 코드에 반영할 것 (블루프린트 참고 자료 캡처와 실제 프로젝트 에셋이 다를 수 있음)
