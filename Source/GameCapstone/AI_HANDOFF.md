# AI_HANDOFF.md — Starizon Light 프로젝트 인수인계

> 작성: Claude (Sonnet 5, Claude Code). 초안 작성 → 김준희 검토.
> 작업 세션 날짜 표기: **2026-08-29** (직전 작업 세션 기준. 프로젝트 내 모든 `_WorkLog.md`·`CLAUDE.md`와 동일 표기).
> 대상 독자: 이 프로젝트를 이어받을 다른 AI (GPT / Codex / 로컬 LLM 등).

## 정보 태그 규칙

| 태그 | 의미 |
|---|---|
| `[CONFIRMED]` | 현재 실제 코드/파일/설정으로 확인된 사실 |
| `[DESIGN]` | 현재 프로젝트에서 의도적으로 채택한 설계 |
| `[MEMORY]` | Claude Memory에서 가져온 정보 (현재 코드와 대조 완료) |
| `[HISTORICAL]` | 과거에 쓰였으나 현재와 다를 수 있는 정보 |
| `[INFERRED]` | 코드/기록 분석으로 추론한 내용 |
| `[UNKNOWN]` | 확인 불가 |

충돌 시 우선순위: **현재 코드 > 프로젝트 설정/데이터 > 최신 설계문서(CLAUDE.md) > 최근 작업기록(_WorkLog.md) > Claude Memory > 오래된 대화**.

---

## 1. Project Overview

- **프로젝트명**: Starizon Light `[CONFIRMED: CLAUDE.md]`
- **장르**: PC 싱글플레이어 해상 무역 RPG (대항해시대 계열) `[DESIGN]`
- **엔진**: Unreal Engine 5.7 `[CONFIRMED: CLAUDE.md, .uproject 확인 필요]`
- **모듈명**: `GameCapstone` / API 매크로: `GAMECAPSTONE_API` `[CONFIRMED: 모든 헤더]`
- **언어**: C++ (게임플레이 로직) + Blueprint (에셋 조립·UI·튜닝값) `[CONFIRMED]`
- **소스 컨트롤**: Perforce (P4V). 코드 열람용 공개 미러 `github.com/AL13aris/StarizonLight` (Perforce에서 `Source/`·`Config`·`.uproject`만 복사, `Content/` 제외 → **미러는 빌드 불가**) `[CONFIRMED: CLAUDE.md]`
- **IDE / Compiler**: Visual Studio + MSVC `[INFERRED: CLAUDE.md의 "VS에서 빌드" 언급]` / 정확한 버전 `[UNKNOWN]`
- **Target Platform**: PC (Windows). Steam 출시 계획 있으나 앱 수수료 납부 후 30일 규정으로 캡스톤 기간 내 라이브 불가 — 지도교수 확인 필요 사안 `[CONFIRMED: CLAUDE.md]`
- **Build.cs 의존 모듈**: `Core, CoreUObject, Engine, InputCore, EnhancedInput, AIModule, StateTreeModule, GameplayStateTreeModule, UMG, Slate, SlateCore, HTTP, Json, JsonUtilities, RHI, Water` `[CONFIRMED: GameCapstone.Build.cs]`
  - `Water`는 함선 부력(`UBuoyancyComponent`)용. 누락 시 `WATER_API` 미정의 연쇄 에러. **제거 금지.**
- **LLM 스택**: llama.cpp(`llama-server.exe`), 모델 `gemma-4-12B-it-QAT-Q4_0.gguf`, 엔드포인트 `http://localhost:8080/v1/chat/completions` `[CONFIRMED: 코드 + 인게임 로그]`
  - GPU 자동 감지 (NVIDIA면 CUDA, 아니면 CPU). `ULlamaServerLauncherSubsystem`이 에디터 시작 시 프로세스 자동 실행/종료.
- **현재 개발 단계**: 8주 캡스톤 중 **약 2주 남음**. 시스템 매니저·플레이어·LLM·NPC/상인·교역 데이터 완료. 함선 전투 진행 중. 적 AI·UI 미착수. `[CONFIRMED: CLAUDE.md]`

### 팀 구성 `[CONFIRMED: CLAUDE.md]`

| 팀원 | 역할 |
|---|---|
| **김준희** (사용자) | 팀장 / 주 프로그래머 — 시스템 매니저, 플레이어, LLM 연동, NPC, 함선, 통합 |
| 서민규 | UE 입문. 함선 이동/물리 **초기 버전**(대체됨), 섬 레벨 디자인 |
| 최민승 | UI/UX (WBP 위젯 전반) — **위젯 필드/함수 정보 전달 대기 중** |
| 김하선 | 교역 데이터(`FTradeGoodData`), NPC 성격 태그, 메인 퀘스트 대사 JSON, QA — **데이터 값 밸런스 검수 대기 중** |
| 손정제 | 보조 작업 (critical path 제외) |

### 작업 방식 합의 `[MEMORY]` + `[DESIGN: CLAUDE.md]`

- **CLAUDE.md 기본값**: 힌트 기반 학습 (완성 함수 바디를 그대로 주지 않고 의도·순서·API 이름만). 사용자가 작성한 코드는 틀린 부분만 지적.
- **`[MEMORY: claude-code-full-code-mode]`**: Claude Code 세션 / 시간 압박 큰 작업 / AI 인수인계 상황에서는 **완성 코드 + 변경사항 요약**으로 진행. → **다른 AI가 이어받을 때는 이쪽 모드** (완성 코드 + 무엇을 왜 바꿨는지).
- 새 시스템은 "기획서 스펙 확인 → 헤더 → cpp → 빌드 → 실전 검증" 순서.
- 결정 지점에서는 선택지를 제시하고 사용자가 고르게 한다.
- 새 파일 생성은 사용자가 수동으로 (Perforce). 기존 파일 편집은 체크아웃 후.

---

## 2. Project Goals

### 최종 목표
대항해시대 계열 해상 무역 RPG. 플레이어는 함선으로 항구를 오가며 교역하고, NPC 퀘스트를 수행하며 성장한다.

### 핵심 기능 (반드시 구현)
1. **로컬 LLM 기반 동적 NPC 퀘스트 생성** — 프로젝트의 핵심 차별점이자 **논문 검증 대상**. 연구 질문: *"LLM으로 실시간 퀘스트 생성이 가능한가"*
2. 함선 이동·전투 (돛/바람/함포/닻)
3. 교역 시스템 (상인 재고, 시세)
4. 메인 퀘스트 (챕터1 대사 시퀀스)
5. 성장 (상인 레벨 / 전투 레벨), 세이브/로드

### 현재 개발 목표 (2026-08-29 기준)
- **논문 핵심 경로는 검증 완료**: 실시간 LLM 퀘스트 생성 → 수락 → 완료 → 보상 → 상인 재고 반영 → (재고 균형 시) 자연 종료. 인게임 반복 검증됨.
- 남은 우선순위: **함선 에디터 조립 마무리(P1)** → 적 AI 함선(P2) → UI 연동(P3).

### 장기 계획 `[DESIGN]`
- 항구 간 시세차 기반 교역 차익 (현재 미구현 — 단가가 양방향 동일해 왕복 차익 0)
- 화물 적재량 시스템 (`FTradeGoodData`의 `Weight` 컬럼 활용, 미반영)
- 상인 유형별 자동 스폰·성격 (`FTradeGoodData` Merchant 시트 활용, 미연동)
- 시간 만료 퀘스트 (`EQuestState::Expired`, `FQuestData::TimeLimit` — 현재 항상 0)

### 캡스톤 후 계획 `[DESIGN: 사용자 합의 2026-08-29]`
- **UE 5.7 → 5.8 업그레이드 + 공식 Unreal MCP 플러그인 도입.** 단, **캡스톤 제출 완료 후**에만.
- 절차: (1) 5.7에서 캡스톤 마무리·데모 제출 (2) Perforce에 전부 커밋 + 태그(예: `capstone-final-5.7`) (3) synced 워크스페이스를 새 폴더로 통째 복사 (Content 포함) (4) 복사본 Perforce 연결 끊고 별도 작업 (5) 복사본만 5.8로 변환(일방향) (6) C++ 빌드 에러 수정 후 Unreal MCP 활성화
- **팀 공유 depot은 5.7로 동결** (캡스톤 제출물). 5.8 실험은 개인 브랜치.
- Unreal MCP: Epic 공식, 5.8 문서에만 존재(5.7 미지원), **Experimental**. `ClaudeCode` 클라이언트 지원. HTTP/SSE, loopback 전용.
- 그때까지 AI-에디터 디버깅이 필요하면 Python 에디터 스크립트(`Tools > Execute Python Script`)로 대체.

---

## 3. Current Architecture

`[CONFIRMED: 전체 소스 읽음]` — 서브시스템 중심 구조. `AController`/`GameMode`에 로직을 두지 않고 `UGameInstance` + `UGameInstanceSubsystem`에 전역 상태·서비스를 둔다.

```
GameCapstone (module)
│
├── Core / 전역 상태
│   ├── UStarizonGameInstance        전역 데이터 컨테이너
│   │     - 성장(MerchantLevel/Exp, CombatLevel/Exp), LastPortID
│   │     - ActiveQuests (TArray<FQuestData>)  ← 퀘스트 단일 저장소
│   │     - 세이브/로드 (USaveGameStarizon)
│   │     - 교역품 데이터(FTradeGoodData/DT_TradeGoods) 로드·조회
│   │     - AcceptQuest / HasAcceptedQuestFrom / TryCompleteQuest
│   │
│   ├── UInventorySubsystem          인벤토리 단일 진실 공급원 (컴포넌트 아님)
│   │     - TArray<FItemSlot> Items,  OnInventoryChanged 델리게이트
│   │     - gold도 FItemSlot{ItemID:"gold", bIsTradeGood:false}로 관리
│   │
│   ├── UWorldTimeSubsystem          게임 내 시간/날짜 (FTickableGameObject)
│   │     - GameMinutesPerRealSecond(임시 10), OnGameDayChanged(int32) 델리게이트
│   │     - AdvanceDays(int32)  ← 날짜 강제 진행 (여관 취침/디버그)
│   │
│   └── UMainQuestManager            챕터1 대사 JSON 순서 (Initialize에서 6개 하드코딩)
│
├── LLM / 퀘스트 생성
│   ├── ULlamaServerLauncherSubsystem  llama-server 프로세스 자동 실행/종료, GPU 감지
│   │     - ULLMConfigData(DA_LLMConfig)에서 ModelPath/GPULayers 읽음
│   └── ULlamaClientSubsystem          퀘스트 생성 HTTP 파이프라인
│         - DecideQuestParameters()  코드가 quest_type/target/amount 확정 (LLM 아님)
│         - SendQuestRequest → OnHttpResponseReceived → ParseQuestResponse
│         - BuildRequestPayload / BuildQuestGrammar(GBNF)
│         - 재시도(1회) → BuildFallbackQuest (하드코딩 한국어 템플릿)
│         - CalculateReward()  거래 대금 = amount × BasePrice × DifficultyMultiplier(1.0)
│
├── Gameplay / 액터
│   ├── APlayerCharacter (ACharacter)
│   │     - Enhanced Input(Move/Look/Interact/Jump), 오버랩 기반 상호작용
│   │     - Debug_AddItem/PrintInventory/CompleteQuest/SkipDay (UFUNCTION(Exec), 임시)
│   │
│   ├── ABaseNPC (ACharacter + IInteractable)
│   │     - OnInteract_Implementation() → ZoomToNPC() (대화 위젯 띄우기, 위젯 미연결)
│   │     ├── AMerchantNPC (+ IQuestGiver)
│   │     │     - MerchantID(FName), PersonalityTag(FString), Inventory(FMerchantInventory)
│   │     │     - RequestNewQuest_Implementation() : 잠금체크 → CheckQuestExpiry OR RequestQuest
│   │     │     - CheckQuestExpiry() : GI->TryCompleteQuest + 상인 ItemStock 갱신
│   │     │     - BeginPlay/EndPlay : OnGameDayChanged 구독/해제
│   │     │     - HandleGameDayChanged() : 매일 RefillOnArrival
│   │     │     - bQuestRequestInProgress : 비동기 재진입 가드
│   │     └── AMainQuestNPC
│   │           - ScriptedLines, LoadDialogueFromJson(), PlayDialogueSequence()
│   │
│   ├── AShipBase (APawn + IDamageable)   ← 공통 함선 (플레이어/AI 공용)
│   │     - HullMesh(StaticMesh, 루트) / SailMesh(SkeletalMesh, SK_Mast) / Buoyancy / Combat
│   │     - LeftCannonPoint / RightCannonPoint / AnchorChainRoot (SceneComponent)
│   │     - SetSailPower/Turn/ApplyWindModifier, FireCannonLeft/Right, DropAnchor/RaiseAnchor
│   │     - Tick: 보간 → 토크 → AddForceAtLocation → 복원토크 → 하드클램프(MaxTiltAngle)
│   │     └── APlayerShipPawn (+ IInteractable)
│   │           - CameraArm/FollowCamera, 입력(IMC_Ship), BoardShip/ExitShip(Possess)
│   │           - 조준(bIsAiming, AimYaw/PitchOffset), 카메라 줌
│   │
│   ├── ACannonballProjectile (AActor)  Sphere콜리전 + Mesh + ProjectileMovement
│   │
│   └── AShipPawn (APawn)  ★LEGACY — 서민규 초기버전, AShipBase로 대체됨. 삭제 대상.
│
├── Components / Interfaces / Data
│   ├── UCombatComponent (UActorComponent)  CurrentHealth/MaxHealth, CalculateHitChance, GetAccuracyBonus
│   ├── IInteractable   OnInteract(AActor* InstigatorActor)  [BlueprintNativeEvent]
│   ├── IQuestGiver     GetCurrentQuest(), RequestNewQuest()  [BlueprintNativeEvent]
│   ├── IDamageable     ApplyDamage(float), OnDestroyed()     [BlueprintNativeEvent]
│   ├── USaveGameStarizon (USaveGame)  인벤토리/퀘스트/레벨/항구/날짜 직렬화
│   ├── ULLMConfigData (UDataAsset)    ModelPath, GPULayers
│   └── StarizonTypes.h : FItemSlot, FQuestData, EQuestType(Sell/Fetch),
│         EQuestState(None/Proposed/Accepted/Completed/Expired),
│         FMerchantInventory(+RefillOnArrival), FDialogueLine, FTradeGoodData(FTableRowBase)
│
└── Variant_Combat / Variant_Platforming / Variant_SideScrolling  ★UE 템플릿 잔재 — 미사용, 정리 대상
```

### 핵심 데이터 흐름 — 퀘스트 (수락→완료) `[CONFIRMED]`

```mermaid
sequenceDiagram
    participant P as APlayerCharacter
    participant M as AMerchantNPC
    participant GI as UStarizonGameInstance
    participant L as ULlamaClientSubsystem
    participant S as llama-server
    participant Inv as UInventorySubsystem

    P->>M: Interact → Execute_OnInteract
    M->>M: OnInteract_Implementation (Super::ZoomToNPC)
    M->>M: Execute_RequestNewQuest → RequestNewQuest_Implementation
    alt 이미 수락한 퀘스트 있음
        M->>GI: TryCompleteQuest(MerchantID, OutQuest, OutFail)
        GI->>Inv: (Fetch) GetItemCount(TargetItemID)? / (Sell) GetItemCount("gold")?
        alt 조건 충족
            GI->>Inv: (Fetch) RemoveItem(item) + AddItem("gold", price)
            GI->>Inv: (Sell)  RemoveItem("gold") + AddItem(item)
            GI->>GI: State=Completed, ActiveQuests에서 제거, SaveToSlot
            M->>M: Inventory.ItemStock 갱신 (Fetch +amount / Sell -amount)
        else 부족
            GI-->>M: false + OutFailReason
        end
    else bQuestRequestInProgress
        M-->>M: return (중복 방지)
    else 신규 요청
        M->>L: RequestQuest(MerchantID, Snapshot, PersonalityTag, cb)
        L->>GI: DecideQuestParameters — GetItemMaxStock로 비율 판단
        L->>S: POST /v1/chat/completions (GBNF 강제)
        S-->>L: {quest_type, quest_text, target_item_id, target_amount}
        L->>GI: CalculateReward — GetItemBasePrice
        L-->>M: cb(true, Quest)  (실패 시 BuildFallbackQuest)
        M->>GI: AcceptQuest(Quest)  ← 제안 UI 없이 즉시 자동수락
    end
```

### 기타 흐름
- **시간/리필**: `UWorldTimeSubsystem::Tick` → 하루 경과 시 `OnGameDayChanged.Broadcast` → `AMerchantNPC::HandleGameDayChanged` → `FMerchantInventory::RefillOnArrival(1, GI->GetTradeLookupMaps())` `[CONFIRMED]`
- **세이브**: `GI::SetLastPort(PortID)` → `SaveToSlot()` (입항 시 자동저장) → `USaveGameStarizon` (슬롯명 `"StarizonAutoSave"`, UserIndex 0) `[CONFIRMED]`
- **함선 탑승**: 조타핸들 `IInteractable` → `APlayerShipPawn::OnInteract_Implementation` → `BoardShip` → `PC->Possess(this)` + 플레이어 `SetActorHiddenInGame(true)` `[CONFIRMED]`

---

## 4. Design Decisions

### D1. 인벤토리 = 단일 서브시스템 (컴포넌트 아님)
- **Decision**: `UInventorySubsystem` (GameInstanceSubsystem)가 인벤토리 단일 진실 공급원. `APlayerCharacter`에 인벤토리 컴포넌트 없음.
- **Status**: 유효 · **Source**: `[MEMORY]` + `[CONFIRMED: 코드]` · **Changeable**: NO
- **Reason**: 전역 접근(상인·세이브·UI가 모두 참조), 레벨 전환에도 유지.
- **Impact**: `AMerchantNPC`, `UStarizonGameInstance`(세이브), 향후 UI 전부 이 서브시스템 참조.
- **Change Risk**: 높음 — 참조처 전부 재작성.

### D2. gold = FItemSlot
- **Decision**: 골드는 별도 변수가 아니라 `FItemSlot{ItemID:"gold", Quantity:N, bIsTradeGood:false}`.
- **Status**: 유효 · **Source**: `[MEMORY]` + `[CONFIRMED: TryCompleteQuest, CalculateReward]` · **Changeable**: NO
- **Reason**: 인벤토리 API 하나로 골드·교역품 통합 처리. `DecideQuestParameters`는 `bIsTradeGood`로 골드 제외.
- **주의**: `"gold"`는 화폐, `"GoldBar"`는 교역품(FTradeGoodData의 ItemID). 절대 혼동 금지.

### D3. LLM은 quest_text만 생성, 판단은 코드
- **Decision**: `DecideQuestParameters()`가 재고 상태(MaxStock 대비 비율)로 quest_type/target_item_id/target_amount를 **먼저 확정**. LLM은 대사(`quest_text`)만. GBNF에 나머지 필드는 고정 리터럴.
- **Status**: 유효 (3주차 검증 후 확정) · **Source**: `[DESIGN: CLAUDE.md]` + `[CONFIRMED: 코드]` · **Changeable**: NO
- **Reason**: LLM이 quest_type과 대사 내용이 논리적으로 모순되는 값을 내는 문제가 반복됨. 판단과 표현을 분리해 원천 차단.
- **Alternatives**: LLM이 JSON 전체 생성 (버림 — 필드 간 모순), 프롬프트 엔지니어링만으로 제약 (버림 — 불안정).
- **비율 규칙**: `Quantity / MaxStock` < 0.25 → Fetch(조달), ≥ 0.75 → Sell(처분), 중간 → 퀘스트 없음. MaxStock은 `GI->GetItemMaxStock()` (FTradeGoodData, 데이터 없으면 50).
- **수량**: Fetch `max(1, MaxStock/2 - Quantity)`, Sell `max(1, Quantity/2)`.

### D4. Fetch / Sell 비대칭 완료 모델 (거래 방향)
- **Decision**: **Fetch(조달)** = 플레이어가 상인에게 **판매**. 완료조건 = `TargetItemID`를 `TargetAmount` 보유. → 물건 차감 + 골드 지급, 상인 재고 `+= TargetAmount`.
  **Sell(처분)** = 상인이 플레이어에게 **판매**(플레이어가 구매). 완료조건 = **골드** `가격` 보유. → 골드 차감 + 물건 지급, 상인 재고 `-= TargetAmount`.
- **Status**: 유효 (2026-08-29 확정·인게임 검증) · **Source**: `[DESIGN: 사용자 결정]` + `[CONFIRMED: TryCompleteQuest]` · **Changeable**: 신중히 (아래 Failed Approaches 참고)
- **Reason**: "상인이 재고를 처분한다"는 상인 입장 판매 = 플레이어 입장 구매. 완료 조건이 물건이 아니라 골드여야 논리 성립.
- **Alternatives**: (1) Sell도 Fetch처럼 물건 대조 → **버림, 방향 거꾸로** (2) Sell 비활성화 Fetch만 → 버림, 논문 "다양성" 주장 약화 (3) 물류 모델(다른 항구 배달) → 버림, 구현 과대.
- **가격 = 보상**: `CalculateReward()` = `TargetAmount × BasePrice(FTradeGoodData) × DifficultyMultiplier(현재 1.0)`. `FQuestData.RewardItems`의 gold 값이 Fetch에선 지급액, Sell에선 청구액. `TryCompleteQuest`가 `QuestType` 보고 방향 결정.

### D5. ZoomToNPC = 위젯 (카메라 이동 아님)
- **Decision**: NPC 대화 진입은 카메라 줌이 아니라 `DialogueWidgetClass` 위젯을 `AddToViewport`.
- **Status**: 유효 · **Source**: `[DESIGN: CLAUDE.md]` + `[CONFIRMED: ABaseNPC::ZoomToNPC]` · **Changeable**: YES
- **주의**: 위젯 생성 코드는 있으나 `DialogueWidgetClass` 에셋 **미할당** → 현재는 `UE_LOG`만.

### D6. 함선 base/subclass 분리
- **Decision**: `AShipBase`(메시/부력/전투/함포/닻/이동/바람) ← `APlayerShipPawn`(카메라/입력/탑승). 적 AI 함선도 `AShipBase` 상속 예정.
- **Status**: 유효 · **Source**: `[DESIGN: CLAUDE.md]` + `[CONFIRMED]` · **Changeable**: NO (적 함선 P2 작업의 전제)

### D7. 함선 안정화 = 코드 안전장치 (순수 물리 포기)
- **Decision**: 큰/무거운 배(질량 ~6800kg)의 다중 부력점(Pontoon 4개) 튜닝으로는 뒤집힘/진동 못 잡음. `Tick()` 끝에서 (1) 복원 토크(`SelfRightingStrength`), (2) 하드 클램프(`MaxTiltAngle`, 기본 20도, Roll/Pitch만 SetActorRotation + 각속도 제거, Yaw 유지).
- **Status**: 유효 · **Source**: `[DESIGN: CLAUDE.md]` + `[CONFIRMED: AShipBase::Tick]` · **Changeable**: NO (8+ 파라미터 시도 실패한 영역)

### D8. FTradeGoodData를 StarizonTypes.h + GI에 (별도 서브시스템 아님)
- **Decision**: `FTradeGoodData` 구조체를 기존 `Public/Player/StarizonTypes.h`에 추가. 로드·조회 API를 별도 서브시스템 대신 `UStarizonGameInstance`에.
- **Status**: 유효 (2026-08-29) · **Source**: `[DESIGN: 사용자 결정]` + `[CONFIRMED]` · **Changeable**: YES (나중에 `UTradeGoodSubsystem`로 추출 가능)
- **Reason**: Perforce 읽기 전용 환경에서 **새 파일 생성 마찰**을 피하려고. GI가 이미 "전역 데이터 컨테이너" 역할.
- **Alternatives**: 전용 서브시스템 (프로젝트 관행에는 더 맞음, 새 파일 2개 필요 → 보류).

### D9. HTTP 재시도/폴백 — bSuccess=false는 "재고 안정"일 때만
- **Decision**: `OnHttpResponseReceived`의 모든 실패(HTTP/파싱/필드 없음)는 공통 `HandleFailure` 람다 → 1회 재시도 → 소진 시 `BuildFallbackQuest()`(하드코딩 한국어 템플릿)로 `OnComplete(true, ...)`. 즉 플레이어 입장에선 항상 정상 퀘스트.
- **Status**: 유효 · **Source**: `[DESIGN: CLAUDE.md]` + `[CONFIRMED]` · **Changeable**: YES
- **Impact**: `AMerchantNPC` 콜백은 `bSuccess=false`를 "이 상인은 지금 줄 퀘스트 없음(재고 안정)"으로만 해석하면 됨.

### D10. 비동기 콜백 재진입 가드
- **Decision**: `AMerchantNPC::bQuestRequestInProgress` 플래그. LLM 응답(~700ms) 대기 중 재상호작용 시 중복 요청 무시. 콜백 람다는 `TWeakObjectPtr<AMerchantNPC>`로 `this` 캡처.
- **Status**: 유효 (코드 완료, 연타 스트레스 테스트 미실시) · **Source**: `[DESIGN]` + `[CONFIRMED]` · **Changeable**: NO

### D11. 엔드포인트 = /v1/chat/completions (raw /completion 아님)
- **Decision**: chat 엔드포인트 사용. instruction-tuned 모델은 chat 모드에서만 지시를 따름.
- **Status**: 유효 (근본 해결책) · **Source**: `[DESIGN: CLAUDE.md]` · **Changeable**: NO

### D12. 함선 닻 = FTimeline 수동 틱
- **Decision**: 애니메이션 에셋 대신 `AnchorChainRoot`의 `RelativeLocation.Z`를 `UCurveFloat`로 보간. `BeginPlay`에서 `BindUFunction` + `AddInterpFloat`, `Tick`에서 `TickTimeline(DeltaTime)` 직접 호출.
- **Status**: 유효 · **Source**: `[DESIGN: CLAUDE.md]` + `[CONFIRMED: AShipBase]` · **Changeable**: YES

---

## 5. Immutable Design Rules

```
[DO NOT CHANGE]
항목: UInventorySubsystem이 인벤토리 단일 진실 공급원
설명: 인벤토리는 서브시스템 하나. 액터 컴포넌트로 만들지 않는다.
이유: 전역 접근 + 레벨 전환 유지. 사용자 명시 결정.
변경 시 영향: 상인/세이브/UI 참조 전부 재작성

[DO NOT CHANGE]
항목: gold를 FItemSlot로 관리 (별도 변수 아님), "gold" vs "GoldBar" 구분
설명: 화폐 = FItemSlot{ItemID:"gold", bIsTradeGood:false}. 교역품 GoldBar와 별개.
이유: 인벤토리 API 통합
변경 시 영향: TryCompleteQuest, CalculateReward, DecideQuestParameters

[DO NOT CHANGE]
항목: LLM은 quest_text만 생성. quest_type/target/amount는 DecideQuestParameters가 코드로 확정
설명: GBNF에 quest_type/target을 고정 리터럴로 박음
이유: 3주차 검증에서 LLM이 필드 간 모순값 반복 생성 → 판단/표현 분리로 확정
변경 시 영향: 퀘스트 생성 신뢰성 붕괴 (원래 문제 재발)

[DO NOT CHANGE]
항목: IInteractable::OnInteract 파라미터명은 InstigatorActor (Instigator 금지)
설명: 파라미터명이 Instigator면 AActor::Instigator 멤버와 충돌 (C4458)
이유: 엔진 멤버 이름 충돌
변경 시 영향: 컴파일 경고 → 다른 코드 파싱 연쇄 깨짐

[DO NOT CHANGE]
항목: BlueprintImplementableEvent 함수는 .cpp에 정의부 작성 금지
설명: OnAimStateChanged / OnAimTrajectoryUpdated 등. 선언만. UHT가 정의 자동 생성.
이유: .cpp에 정의 쓰면 LNK2005 중복 정의
변경 시 영향: 링크 에러

[DO NOT CHANGE]
항목: 함선 힘 적용은 AddForceAtLocation + GetActorRotation().RotateVector(오프셋)
설명: 오프셋을 로컬 좌표계로 변환 후 적용. 월드 좌표 그대로 쓰면 배 회전 시 힘 적용점이 어긋나며 자기강화 회전
이유: 오래 겪은 버그. AddForce()도 절대 병용 금지 (힘 이중 적용)
변경 시 영향: 배 무한 회전 / 롤·피치 요동

[DO NOT CHANGE]
항목: Enhanced Input "누르는 동안 값 갱신" 패턴은 Completed 이벤트도 바인딩
설명: IA_Turn 등. Triggered만 바인딩하면 키 놓아도 마지막 값 유지 → 무한 회전
이유: 겪은 버그
변경 시 영향: 조향 무한 지속

[DO NOT CHANGE]
항목: Build.cs의 "Water" 모듈
이유: UBuoyancyComponent용. 제거 시 WATER_API 미정의 연쇄 에러

[DO NOT CHANGE]
항목: .cpp 첫 include는 자기 헤더
이유: UE 규칙. 어기면 "Expected X.h to be first header included"

[DO NOT CHANGE]
항목: 함선 에셋 ShipSloopVol2, 마스트 소켓명 "32"
설명: 소켓/뼈대 이름은 항상 스켈레톤 에디터에서 실물 확인 후 코드 반영
이유: 블루프린트 참고 자료와 실제 에셋이 다를 수 있음
```

---

## 6. Current Implementation

`[CONFIRMED: 코드 + CLAUDE.md + _WorkLog.md]`

| Feature | Status | Related Files | Notes |
|---|---|---|---|
| 시스템 매니저 (6.7) | COMPLETED | `SystemManager/StarizonGameInstance`, `WorldTimeSubsystem`, `SaveGameStarizon`, `Player/InventorySubsystem`, `Player/StarizonTypes.h` | 레벨/경험치(임계치 100×레벨), 세이브/로드, 시간 배속 |
| 플레이어 (6.1) | COMPLETED | `Player/PlayerCharacter`, `Player/Interactable` | Enhanced Input, 오버랩 상호작용(라인트레이스 아님), `InteractionDetector` 반경 150 `OverlapAllDynamic` |
| LLM 연동 (6.5) | COMPLETED | `LLM/LlamaClientSubsystem`, `LLM/LlamaServerLauncherSubsystem`, `LLMConfigData` | 재시도/폴백, GBNF 강제, FTradeGoodData 연동 완료 |
| NPC/상인 퀘스트 파이프라인 (6.3) | COMPLETED | `NPC/BaseNPC`, `NPC/MerchantNPC`, `NPC/QuestGiver`, `SystemManager/StarizonGameInstance` | 수락→완료→보상→상인 재고 반영→리필→자연 종료 전부 인게임 검증 |
| 교역 데이터 (6.4) | PARTIAL | `Player/StarizonTypes.h`(FTradeGoodData), `SystemManager/StarizonGameInstance`, `Content/_Main/06_Data/DT_TradeGoods` | 코드·기본 데이터 연동·검증 완료. **Weight 컬럼 / Categories·Merchant 시트 미연동. 값 밸런스 검수는 김하선** |
| 메인 퀘스트 대사 (6.3) | PARTIAL | `NPC/MainQuestNPC`, `SystemManager/MainQuestManager`, `Content/_Main/02_Blueprints/NPC/Dialogue/*.json` | 챕터1 6개 순차 재생 검증됨. 실제 위젯 전달 미구현(UE_LOG만), JSON `on_complete` 필드 미처리 |
| 함선 전투 (6.2) | PARTIAL | `Ship/ShipBase`, `Ship/PlayerShipPawn`, `Ship/CannonballProjectile`, `Ship/CombatComponent`, `Ship/Damageable` | **C++ 완료**. 에디터 조립: BP_PlayerShipPawn 생성됨. 물리 튜닝 진행 중. 좌/우 함포 부호 미검증, 조준 궤적 UI 없음 |
| 함선 레거시 정리 | NOT STARTED | `ShipPawn.h`, `ShipPawn.cpp` | 서민규 초기버전. AShipBase로 대체됨. 삭제 대상 |
| 적 AI 함선 | NOT STARTED | (신규, `AShipBase` 상속) | 기획서에 없음. 최소 상태 흐름(순찰→발견→추격→사격) |
| UI 연동 | NOT STARTED | 최민승 WBP (`WBP_MainDialogue`, `WBP_QuestProposal`, `WBP_QuestTracker` 등) | 위젯 필드/함수 정보 대기 중 |
| 퀘스트 제안(수락/거절) UI 분리 | NOT STARTED | `NPC/MerchantNPC` | 현재 콜백이 `AcceptQuest()` 즉시 호출 (자동수락). 제안만 표시하도록 분리 필요 |
| 시간 만료 퀘스트 (Expired) | NOT STARTED | `SystemManager/StarizonGameInstance`, `Player/StarizonTypes.h` | `FQuestData::TimeLimit` 항상 0. 기획 확정 후 |
| Steamworks 등록 | NOT STARTED | — | 앱 수수료 + 30일 규정. 지도교수 확인 필요 |

### 이번 세션(2026-08-29) 검증된 인게임 결과 `[CONFIRMED: 로그]`
- Fetch: `Wheat x17 납품 → 골드 136 수령` (17 × BasePrice 8), 상인 재고 3 → 20
- Sell: `골드 480 지불 → Cloth x6 구매` (6 × 80), 상인 재고 12 → 6 / `골드 160 지불 → Wheat x20 구매`, 재고 40 → 20
- Sell 골드 부족 실패: `골드가 24 더 필요합니다. (현재 456)`
- 리필: `Cloth 6 → 12`, `Wheat 20 → 40` (MaxStock 상한)
- 재고 균형 시: `RequestQuest: ... 재고가 안정적이라 지금은 퀘스트 없음` (무한 반복 문제 해결)
- DataTable: `교역품 데이터 42행 로드`, 한글명 `Wheat(밀)` / `Cloth(천)`
- GBNF 라틴 차단: 리빌드 후 8회+ 생성 전부 정상 한국어

---

## 7. Current Work

```
현재 작업: (없음 — 2026-08-29 세션 종료 시점)
             1순위 "퀘스트 완료/보상 파이프라인" + 6.4 FTradeGoodData 연동 → 완료·검증됨.

작업 목표: 논문 핵심 경로(실시간 LLM 퀘스트 생성 → 수락 → 완료 → 보상) 인게임 검증 — 달성.

완료된 부분:
  - UStarizonGameInstance::TryCompleteQuest (Fetch/Sell 분기)
  - AMerchantNPC::CheckQuestExpiry + 상인 재고 갱신
  - RefillOnArrival 연결 (OnGameDayChanged 구독)
  - UWorldTimeSubsystem::AdvanceDays
  - bQuestRequestInProgress 재진입 가드
  - FTradeGoodData 구조체 + DT_TradeGoods DataTable + GI 조회 API
  - ULlamaClientSubsystem 리팩토링 (MaxStockLookup 파라미터 제거, CalculateReward static 해제)
  - GBNF 문자 범위 조임
  - APlayerCharacter 디버그 콘솔 명령 4개

현재 작성 중인 부분: (없음)

남은 작업 (다음 세션): 함선 에디터 조립 마무리 (P1) — 아래 Task Priority 참고

현재 막힌 부분: (없음)

다음 작업: P1 (함선 에디터 조립) 또는 남은 작은 후속 (Task Priority P3)

완료 조건: 위 6번 표의 각 Feature가 COMPLETED가 되고 인게임 검증됨
```

### 다음 AI가 인수받자마자 확인할 것
1. `Source/GameCapstone/CLAUDE.md` 읽기 (전체 설계 컨텍스트)
2. `Source/GameCapstone/Private/{NPC,SystemManager,LLM,Player,Ship}/_WorkLog.md` 읽기 (폴더별 상세)
3. 빌드 성공 확인 (2026-08-29 마지막 변경분까지 인게임 검증됨 = 빌드는 됨)
4. `Content/_Main/06_Data/DT_TradeGoods` 에셋 존재 확인 (없으면 코드는 기본값 50/10으로 동작)

---

## 8. Known Issues

### I1. Sell 대사 의미 미강제
- **Problem**: GBNF가 `quest_type` 리터럴만 강제하고 `quest_text`의 **의미**는 안 강제. Sell(처분)인데 "옷감을 더 채워달라"는 반대 의미 대사를 드물게 생성.
- **재현**: Sell 퀘스트 여러 번 생성하다 보면 간헐적.
- **Expected**: "이 물건을 사가라" 뉘앙스 · **Actual**: 간헐적으로 "더 가져와라" 뉘앙스
- **Confirmed Cause**: GBNF는 문자 집합만 제약, 의미 제약 불가. 프롬프트로만 상황 설명.
- **Current Solution**: `BuildRequestPayload`의 Sell 상황 문구를 "손님에게 싸게 팔아넘기고 싶은 상황"으로 명확화 (2026-08-29). 재발 빈도 낮아짐.
- **Remaining Work**: 우선순위 낮음. 프롬프트 few-shot 예시 추가 or 후처리 검증.
- **Related Files**: `Private/LLM/LlamaClientSubsystem.cpp` `BuildRequestPayload`, `BuildQuestGrammar`

### I2. Fetch↔Sell 왕복 차익 0
- **Problem**: `DifficultyMultiplier` 항상 1.0 → Fetch로 받는 단가와 Sell로 내는 단가가 동일. 한 상인만 왕복해선 돈을 못 벌거나 못 잃음.
- **Confirmed Cause**: 항구 간 시세차 미구현. `CalculateReward`가 `BasePrice × 1.0`.
- **Current Solution**: 없음 (설계상 차익은 항구 간 시세차에서 나와야 함).
- **Remaining Work**: (a) Sell `DifficultyMultiplier < 1.0` 임시 적용, 또는 (b) 항구별 시세 시스템.
- **Related Files**: `Private/LLM/LlamaClientSubsystem.cpp` `CalculateReward`

### I3. 더블 인터랙션 가드 스트레스 테스트 미실시
- **Problem**: `bQuestRequestInProgress` 가드 코드는 들어갔으나, 의도적 연타 테스트 안 함. 여러 세션 로그에서 `[퀘스트 수락]` 중복 재현은 안 됨.
- **Remaining Work**: 상인에게 상호작용 키 빠르게 연타 → `[퀘스트 수락]`이 1번만 찍히는지 확인.
- **Related Files**: `Private/NPC/MerchantNPC.cpp` `RequestNewQuest_Implementation`

### I4. Perforce 읽기 전용 에셋 편집 마찰
- **Problem**: `.uasset`/`.umap`이 체크아웃 안 됐으면 디테일 패널에서 값을 편집해도 Save가 조용히 실패. 다음 실행 때 사라짐.
- **재현**: `BP_MerchantTestNPC`에 임시 TMap 값 넣음 → 런타임 로그에서 `0 Map elements`.
- **Confirmed Cause**: 미체크아웃 상태.
- **Current Solution**: 테스트값을 BP 대신 DataTable/코드 기본값으로. 편집 필요 시 P4V에서 Check Out 먼저.
- **Related Files**: (해당 없음 — 워크플로 이슈)

### I5. 함선 6.2 미검증 항목
- **Problem**: (a) 좌/우 함포 판별 부호(`FVector::CrossProduct(ShipForward, CameraForward).Z`)가 실제로 맞는지 미검증 — 반대면 부호 반전. (b) 조준 궤적 UI 위젯 없음. (c) 물리 밸런싱 최종값 미확정 ("안 뒤집히고 안 무한회전" 수준까지만).
- **Related Files**: `Private/Ship/PlayerShipPawn.cpp` `FireAimedCannon`, `Private/Ship/ShipBase.cpp` `Tick`(물리)

### I6. 대사 위젯 미연결
- **Problem**: `ABaseNPC::ZoomToNPC()`의 위젯 생성 코드는 있으나 `DialogueWidgetClass` 에셋 미할당. `AMainQuestNPC::PlayDialogueSequence()`가 실제 위젯에 SpeakerName/Text 전달 안 함 (`UE_LOG`만).
- **Related Files**: `Private/NPC/BaseNPC.cpp`, `Private/NPC/MainQuestNPC.cpp`

---

## 9. Failed Approaches

### F1. Sell 완료 = "플레이어가 물건 보유" (Fetch와 동일)
- **Approach**: Sell/Fetch 완료 조건을 통일해서 단순화. 둘 다 `TargetItemID`를 `TargetAmount` 보유하면 완료.
- **Result**: 인게임에서 보니 방향이 거꾸로. 상인이 과잉 재고를 처분하려는데 플레이어가 그 물건을 **더** 가져오고 골드를 **받음**. 상인 재고도 받았는데 줄어듦.
- **Reason**: 처분(Sell)은 상인 입장 판매 = 플레이어 입장 구매. 완료 조건이 물건이 아니라 골드여야 함.
- **Status**: ABANDONED → D4 대칭 모델로 교체
- **Do Not Repeat**: Sell을 Fetch와 같은 방식으로 처리하지 말 것.

### F2. 상인 임시 데이터를 EditAnywhere TMap으로
- **Approach**: `AMerchantNPC`에 `BaseProductionPerDay` / `MaxStockPerItem` (`TMap<FName,int32>`, EditAnywhere)를 두고 BP에서 값 입력.
- **Result**: 런타임에 항상 비어 있음(`0 Map elements`). BeginPlay 진단 로그로 확인.
- **Reason**: Perforce 읽기 전용으로 `BP_MerchantTestNPC.uasset` 저장 실패.
- **Status**: ABANDONED → D8 FTradeGoodData DataTable로 교체 (해당 TMap·생성자·진단 로그 전부 제거됨)
- **Do Not Repeat**: 교역품 파라미터를 상인 액터/BP에 직접 두지 말 것. `FTradeGoodData`(DT_TradeGoods) → `UStarizonGameInstance` 조회.

### F3. 큰/무거운 배의 순수 다중 부력점 튜닝
- **Approach**: Pontoon 4개 부력만으로 파도/가속에 안정적인 큰 배(~6800kg). 무게중심 오프셋, Pontoon 위치/개수, Buoyancy Damp/Damp2, Angular Damping, Max Angular Velocity, Inertia Tensor Scale 등 8+ 파라미터 조정.
- **Result**: 쉽게 뒤집히거나 무한정 진동. 물리 파라미터만으로 해결 못 함.
- **Reason**: 업계 알려진 난제 (Crest 오션 엔진 이슈 트래커에도 유사 리포트).
- **Status**: ABANDONED → D7 (복원 토크 + 하드 클램프) 하이브리드
- **Do Not Repeat**: 부력 파라미터 튜닝에 무한정 시간 쓰지 말 것. 시간 제한 걸고, 안 되면 코드 안전장치.

### F4. AShipPawn (서민규 초기버전) 가짜 부력
- **Approach**: 깊이 초과 시 `SetActorLocation`으로 강제 보정.
- **Result**: 물리 시뮬레이션과 충돌해 배가 통통 튐.
- **Status**: ABANDONED → `AShipBase`/`APlayerShipPawn`으로 전면 재작성. `ShipPawn.h/.cpp`는 아직 파일만 남음(삭제 대상).

### F5. llama.cpp raw /completion 엔드포인트
- **Approach**: `/completion` (raw text completion).
- **Result**: 대사 품질 나쁨. instruction-tuned 모델이 지시를 안 따름.
- **Status**: ABANDONED → `/v1/chat/completions` (D11)

### F6. GBNF `[ㄱ-힣a-zA-Z,.!?~ ]` 문자 범위
- **Approach**: 한글 + 영문 + 문장부호 허용.
- **Result**: (a) 모델이 라틴 쓰레기 생성 (`"떨어졌awaedwafedawafadfa..."`). (b) `ㄱ-힣`(U+3131~U+D7A3)이 CJK 한자 블록을 포함해 한자도 허용됨.
- **Status**: ABANDONED → `[가-힣ㄱ-ㅎㅏ-ㅣ,.!?~· ]` (영문/한자 차단, 2026-08-29 검증)
- **Do Not Repeat**: GBNF 대사 규칙에 `a-zA-Z` 넣지 말 것. 한글 음절은 `가-힣`.

### F7. GBNF 반복 규칙 상한 없음
- **Approach**: `+`, `*` 반복 규칙.
- **Result**: 숫자/문자 폭주.
- **Status**: ABANDONED → 항상 `{min,max}` 상한 명시.

### F8. 브로드사이드를 "한 점 부채꼴"로 (2026-08-29 2차)
- **Approach**: 함포 기준점 1곳에서 `ShotsPerVolley`발을 `VolleySpreadDegrees` 부채꼴로 스폰.
- **Result**: "너무 1자로 나간다" / 실제 브로드사이드처럼 안 보임.
- **Status**: ABANDONED → `CannonMuzzleOffsets`(`TArray<FVector>`, 배 앞뒤축 로컬)로 여러 위치에서 발사. `ShotsPerVolley`/`VolleySpreadDegrees` 삭제됨.

### F9. 조준 카메라를 파라미터/컴포넌트로 (2026-08-29 2차)
- **Approach 1**: `AimCameraDistance` + `AimCameraPitch` 파라미터 → 추상적, 원하는 pose 못 잡음.
- **Approach 2**: 오버헤드(배 위 내려다봄) → 사용자가 원한 건 "발사 방향 보기".
- **Approach 3**: `AimCameraLeft`/`Right` SceneComponent 2개 뷰포트 배치 → 배치 번거로움.
- **Status**: 최종 = `AimCameraArrow` `UArrowComponent` 1개(우현 기준, 좌현 자동 미러). 화살표 위치=카메라 위치, 방향=시선.

### F10. 포탄 스폰 즉시 소멸 (2026-08-29 2차)
- 자기 배(`OnHit`이 owner도 `Destroy()`) / 옆 포탄(일제사격 근접) / `LifeSpanSeconds`가 생성자에서 `InitialLifeSpan`에 캡처돼 BP 편집 무시 — 3개 원인 각각 수정. **`OnHit`에서 무조건 `Destroy()` 금지** (owner/self/동종 걸러낼 것).

---

## 10. Code Structure

> 경로는 `Source/GameCapstone/` 기준. `Public/` = 헤더, `Private/` = 구현.

### StarizonTypes.h `[CONFIRMED]`
- **Path**: `Public/Player/StarizonTypes.h` (+ `Private/Player/StarizonTypes.cpp`)
- **Purpose**: 프로젝트 공용 USTRUCT / UENUM. `#include "Engine/DataTable.h"`.
- **Main Types**: `FItemSlot`(ItemID/Quantity/bIsTradeGood=true), `EQuestType`(Sell/Fetch), `EQuestState`(None/Proposed/Accepted/Completed/Expired), `FQuestData`(QuestID/QuestText/QuestType/QuestState/TargetItemID/TargetAmount/TimeLimit/RewardItems/GiverMerchantID), `FMerchantInventory`(TMap<FName,int32> ItemStock + `RefillOnArrival(Days, BaseProdLookup, MaxStockLookup)`), `FDialogueLine`(SpeakerName/Text), `FTradeGoodData : FTableRowBase`(DisplayName FString 한글 / Category / BaseProduction / MaxStock=50 / BasePrice=10)
- **cpp 내용**: `FMerchantInventory::RefillOnArrival`만 (아이템별 `Quantity += BaseProduction × Days`, MaxStock 상한)
- **Used By**: 거의 모든 게임플레이 파일
- **Important Notes**: `FTradeGoodData`의 행 Name = ItemID (파스칼케이스 영문). `FItemSlot::bIsTradeGood` 기본 true — 골드는 명시적으로 false.

### UStarizonGameInstance `[CONFIRMED]`
- **Path**: `Public/SystemManager/StarizonGameInstance.h` / `Private/SystemManager/StarizonGameInstance.cpp`
- **Purpose**: 전역 데이터 컨테이너 (기획서 6.7). 성장·항구·퀘스트·세이브·교역품 데이터.
- **Important Functions**:
  - `Init()` override — `LoadObject<UDataTable>(TradeGoodTablePath)`. 경로 상수 `TradeGoodTablePath = "/Game/_Main/06_Data/DT_TradeGoods.DT_TradeGoods"` (임포트 경로 다르면 수정)
  - 성장: `AddMerchantExp` / `AddCombatExp` (임계치 100×레벨, `ApplyExp`), `GetMerchantLevel` / `GetCombatLevel`
  - 항구: `SetLastPort(FName)` → `SaveToSlot()` 트리거, `GetLastPortID`
  - 퀘스트: `GetActiveQuests()`, `AcceptQuest(FQuestData)`(복사 후 State=Accepted로 추가), `HasAcceptedQuestFrom(FName)`(State==Accepted 검사), **`TryCompleteQuest(FName MerchantID, FQuestData& OutCompletedQuest, FString& OutFailReason)`**
  - 세이브: `SaveToSlot` / `LoadFromSlot` / `DoesSaveExist` / `ResetSaveData` (슬롯 `"StarizonAutoSave"`, UserIndex 0)
  - 교역품: `FindTradeGood(FName)`, `GetItemMaxStock`(기본 50), `GetItemBasePrice`(기본 10), `GetItemDisplayName`(없으면 ID 문자열), `GetTradeLookupMaps(OutBaseProd&, OutMax&)`
- **Important Notes**: `TryCompleteQuest`의 Fetch/Sell 분기가 D4의 구현체. `OutCompletedQuest`는 `ActiveQuests.RemoveAt` **전에** 채워짐 (상인이 재고 갱신에 사용).

### UInventorySubsystem `[CONFIRMED]`
- **Path**: `Public/Player/InventorySubsystem.h` / `Private/Player/InventorySubsystem.cpp`
- **Important Functions**: `AddItem(FName, int32 Qty, bool bIsTradeGood=true)` (기존 슬롯 있으면 수량만 증가 — bIsTradeGood는 갱신 안 함), `RemoveItem(FName, int32)` (부족하면 false, 0 이하 되면 슬롯 제거), `GetItemCount`, `GetTradeGoods`, `GetAllItems() const&`, `SetAllItems`(로드용), `OnInventoryChanged` 델리게이트
- **Important Notes**: `GetAllItems()`에 `// TODO: 여기에 return 문을 삽입합니다` 주석 남아 있으나 실제로는 `return Items;` 되어 있음 (정리 가능).

### UWorldTimeSubsystem `[CONFIRMED]`
- **Path**: `Public/SystemManager/WorldTimeSubsystem.h` / `.cpp`
- **Purpose**: `UGameInstanceSubsystem` + `FTickableGameObject`. 게임 시간.
- **Important Functions**: `GetCurrentDay`, `GetDayProgress`(0~1), `SetCurrentDay`(로드용, Broadcast 안 함), **`AdvanceDays(int32)`**(하루씩 `++CurrentDay` + `OnGameDayChanged.Broadcast`), `OnGameDayChanged` 델리게이트
- **Important Notes**: 배속 `GameMinutesPerRealSecond` 임시값 10 (게임 1일 = 실시간 144초). `AdvanceDays`는 리필 트리거 겸 여관 취침용 — `SetCurrentDay`로는 리필 안 됨(Broadcast 없음).

### ULlamaClientSubsystem `[CONFIRMED]`
- **Path**: `Public/LLM/LlamaClientSubsystem.h` / `Private/LLM/LlamaClientSubsystem.cpp`
- **Purpose**: 퀘스트 생성 HTTP 파이프라인.
- **Important Functions**:
  - `RequestQuest(FName MerchantID, const TArray<FItemSlot>& MerchantInventory, const FString& PersonalityTag, TFunction<void(bool,const FQuestData&)> OnComplete)` — 공개 진입점
  - `RequestDummyQuestForTesting()` (BlueprintCallable) — 더미 상인(Bread 1, Cloth 11, gold 500)
  - `DecideQuestParameters(Inventory, OutItemID&, OutType&, OutAmount&) const` — 내부에서 `Cast<UStarizonGameInstance>(GetGameInstance())->GetItemMaxStock()` 조회
  - `CalculateReward(FName, int32, float DifficultyMultiplier=1.0f) const` (BlueprintCallable, **static 아님**) — `GetItemBasePrice()` 조회, gold 1개짜리 `TArray<FItemSlot>` 반환
  - `OnHttpResponseReceived(...)` — 공통 `HandleFailure` 람다 (재시도 → `BuildFallbackQuest`)
  - `BuildRequestPayload` / `BuildQuestGrammar` / `ParseQuestResponse`
- **Important Notes**:
  - `ApiUrl = "http://localhost:8080/v1/chat/completions"` (EditDefaultsOnly)
  - `MaxRetryAttempts = 1` (constexpr)
  - GBNF 현재: `string ::= "\"" [가-힣ㄱ-ㅎㅏ-ㅣ,.!?~· ]{10,120} "\""`, `ws ::= [ \t\n]{0,3}`, quest_type/target/amount는 `FString::Printf`로 고정 리터럴
  - `temperature 0.7`, `n_predict 200`, `repeat_penalty 1.3`
  - **`GetGameInstance<T>()` 템플릿 없음** — `Cast<UStarizonGameInstance>(GetGameInstance())` 사용

### ULlamaServerLauncherSubsystem `[CONFIRMED]`
- **Path**: `Public/LLM/LlamaServerLauncherSubsystem.h` / `.cpp`
- **Purpose**: 에디터 시작 시 `llama-server.exe` 자동 실행, 종료 시 `TerminateProc`.
- **Important Notes**: `bAutoLaunchServer` (EditDefaultsOnly) — llama.cpp 못 돌리는 팀원은 끄고 직접 실행. `ULLMConfigData`를 `/Game/_Main/04_LLM/Models/DA_LLMConfig`에서 로드. 바이너리 경로 `Binaries/Win64/LlamaCPP/{CUDA|CPU}/llama-server.exe`. **`ULLMConfigData::ModelPath` 기본값이 `NVIDIA-Nemotron-3-Nano-4B...`인데 실사용 모델은 `gemma-4-12B-it-QAT-Q4_0.gguf` — DA_LLMConfig 에셋 값 확인 필요.**

### ABaseNPC / AMerchantNPC / AMainQuestNPC `[CONFIRMED]`
- **Path**: `Public/NPC/*.h` / `Private/NPC/*.cpp`
- **ABaseNPC**: `ACharacter` + `IInteractable`. `OnInteract_Implementation(AActor*)` → `ZoomToNPC()` (`DialogueWidgetClass` 위젯 `AddToViewport`, 에셋 미할당). `PrimaryActorTick.bCanEverTick = true`.
- **AMerchantNPC**: `ABaseNPC` + `IQuestGiver`.
  - 프로퍼티: `Inventory`(FMerchantInventory), `PersonalityTag`(FString), `MerchantID`(FName)
  - `GetInventorySnapshot()` — ItemStock TMap → `TArray<FItemSlot>` (bIsTradeGood=true)
  - `OnInteract_Implementation` → `Super::` + `IQuestGiver::Execute_RequestNewQuest(this)`
  - `RequestNewQuest_Implementation` — `HasAcceptedQuestFrom` true면 `CheckQuestExpiry` 후 return / `bQuestRequestInProgress` true면 return / else `RequestQuest` (콜백에서 `AcceptQuest` + `[퀘스트 수락]` UE_LOG)
  - `CheckQuestExpiry` — `GI->TryCompleteQuest` → 성공 시 종류별 `Inventory.ItemStock` 갱신 (Fetch `Min(Stock+amount, GetItemMaxStock)` / Sell `Max(0, Stock-amount)`)
  - `BeginPlay` — `OnGameDayChanged.AddDynamic(this, &AMerchantNPC::HandleGameDayChanged)`
  - `EndPlay` — `RemoveDynamic`
  - `HandleGameDayChanged(int32)` — `GI->GetTradeLookupMaps` → `Inventory.RefillOnArrival(1, ...)`
- **AMainQuestNPC**: `ABaseNPC` (IQuestGiver 미구현). `LoadDialogueFromJson(FilePath)` (JSON `lines[]` 파싱), `PlayDialogueSequence()` (`CurrentLineIndex` 진행, 끝나면 `UMainQuestManager::AdvanceToNextStage`), `BeginPlay`에서 현재 스테이지 로드. `on_complete` 필드 미처리.

### AShipBase / APlayerShipPawn `[CONFIRMED]`
- **Path**: `Public/Ship/ShipBase.h`, `Public/Ship/PlayerShipPawn.h` / `Private/Ship/*.cpp`
- **AShipBase**: `APawn` + `IDamageable`. 컴포넌트: `HullMesh`(StaticMesh 루트), `SailMesh`(SkeletalMesh, `MastSocketName` — 실물 `"32"`), `Buoyancy`(UBuoyancyComponent), `Combat`(UCombatComponent), `LeftCannonPoint`/`RightCannonPoint`/`AnchorChainRoot`(SceneComponent).
  - 이동: `SetSailPower`/`Turn` (Target/Current 분리, `Tick`에서 `FInterpTo` `InputInterpSpeed=3`), `CurrentSailPower > 0`이면 조향/추진
  - 추진: `ApplyWindModifier()` (바람 액터 회전 vs 마스트 소켓 회전 정렬도 × Strength) × `CurrentSailPower` × `ForceMax` → `HullMesh->AddForceAtLocation(Force, HullLocation + GetActorRotation().RotateVector(FVector(0,0,ForceApplyOffsetZ)))`
  - 조향: `AddTorqueInDegrees(FVector(0,0,CurrentTurnInput*TurnTorqueStrength), NAME_None, true)`
  - 안정화: 복원 토크(`SelfRightingStrength`) + 하드 클램프(`MaxTiltAngle`)
  - 함포: `FireCannonLeft/Right(FRotator AimOffset = ZeroRotator)`, 재장전 `GetRealTimeSeconds() - LastFireTime >= ReloadTime`
  - 닻: `FTimeline AnchorTimeline`, `DropAnchor`/`RaiseAnchor` → `PlayFromStart`/`Reverse`, `bIsAnchorUntied`가 전진 게이팅
  - EditDefaultsOnly 튜닝값: `ForceMax`, `ForceApplyOffsetZ`(-200), `TurnTorqueStrength`(10), `MaxTiltAngle`(20), `SelfRightingStrength`(5), `ReloadTime`(3) — 재빌드 없이 BP에서 조정 가능하게 유지
- **APlayerShipPawn**: `AShipBase` + `IInteractable`. `CameraArm`/`FollowCamera`, `IMC_Ship` + IA 6개(`IA_Sail/Turn/FireCannon/Aim/Anchor/Zoom`) + 재사용 2개(`IA_Look`, `IA_Interact`(하선)).
  - `FireAimedCannon()` — `FVector::CrossProduct(ShipForward, CameraForward).Z` 부호로 좌/우 판별 (**미검증**)
  - `OnAimStateChanged(bool)` / `OnAimTrajectoryUpdated(float,float)` — `BlueprintImplementableEvent` (C++ 정의 금지)
  - `BoardShip`/`ExitShip` — Possess 전환

### ACannonballProjectile / UCombatComponent / 인터페이스 `[CONFIRMED]`
- `ACannonballProjectile`: `USphereComponent`(`InitSphereRadius(75)`, `BlockAllDynamic`) + Mesh + `UProjectileMovementComponent`(`InitialSpeed 3000`, `ProjectileGravityScale 0.5`). `OnHit`에서 `OtherActor != GetOwner()` && `ImplementsInterface(UDamageable)` → `Execute_ApplyDamage(Damage=25)` → `Destroy`. `InitialLifeSpan = LifeSpanSeconds(5)`.
- `UCombatComponent`: `CurrentHealth`/`MaxHealth` (600). `ApplyDamage`(0 이하 시 `Execute_OnDestroyed(Owner)`), `CalculateHitChance(Distance)` = `Max(90 - 0.25×Distance, 40)`, `GetAccuracyBonus(CombatLevel)` = `Min(CombatLevel, 20)`.
- 인터페이스 3개 전부 `BlueprintNativeEvent` — 구현은 `_Implementation`, 호출은 `Execute_`.

### 레거시 / 템플릿 잔재 `[CONFIRMED]`
- `Public/ShipPawn.h` + `Private/ShipPawn.cpp` — 서민규 초기 `AShipPawn`. `AShipBase`로 대체됨. **삭제 대상.**
- `GameCapstoneCharacter/GameMode/PlayerController.{h,cpp}` — UE 프로젝트 기본 생성물.
- `Variant_Combat/`, `Variant_Platforming/`, `Variant_SideScrolling/` — UE 템플릿 변형 전체. 미사용. `Build.cs`의 `PublicIncludePaths`에 경로 등록돼 있음. **정리 시 Build.cs도 같이.**

---

## 11. Memory Conflicts

### Conflict 1 — 작업 방식 (힌트 기반 vs 완성 코드)
- **Memory** (`claude-code-full-code-mode`, feedback): "Claude Code 세션에서는 힌트 대신 완성 코드 + 변경사항 제시"
- **Current Doc** (CLAUDE.md): "기본은 힌트 기반 학습 방식. 완성된 함수 바디를 그대로 제공하지 않는다"
- **Current Truth**: 충돌 아님 — **맥락별로 다름**. CLAUDE.md 기본값 = 교육 목적 힌트 기반. 단 CLAUDE.md 자체가 "시간 압박 큰 작업에서는 사용자가 '바로 코드 줘'라고 하는 경우 잦음, 즉시 따를 것"이라고 예외 명시. Memory는 그 예외를 "Claude Code 세션"으로 일반화한 것.
- **다른 AI에게**: 인수인계받아 작업할 때는 **완성 코드 + 변경사항 요약** 모드. 사용자가 "힌트만"이라고 하면 그때 전환.
- **Historical Context**: 초기엔 순수 힌트 기반이었고, 실측으로 물리 튜닝·디버깅에서 힌트 단계를 자주 건너뜀 → Memory에 기록됨.

### Conflict 2 — 6.4 FTradeGoodData 상태 (해소됨)
- **Memory** (`tradegooddata-wired`, project): "6.4 FTradeGoodData 코드+DataTable 연동 완료·검증됨 (2026-08-29)"
- **Old CLAUDE.md** (이번 세션 전): "6.4 교역 데이터 — 김하선 담당·미완. `FTradeGoodData_v3_0.xlsx` 컬럼명 오류..."
- **Current Truth**: **Memory가 맞음.** 2026-08-29 세션에서 코드 연동 + `DT_TradeGoods` 임포트 + 인게임 검증 완료. CLAUDE.md도 이번 세션에서 6.4 섹션 신설해 동기화함.
- **Historical Context**: 2026-08-29 전까지 6.4는 김하선의 미완 과제였음. 엑셀 파일이 `v3_0` → `v4.0`으로 갱신되며 `GoldBar` ItemID·한글명·`BaseProduction` 정수화 반영됨. 김준희가 코드 쪽을 대신 연결.
- **남은 것**: 데이터 값 밸런스 검수(김하선), `Weight`·`Categories`·`Merchant` 시트 미연동.

### Conflict 3 — 없음 (folder-worklog)
- `[MEMORY: folder-worklog-convention]`는 이번 세션에 도입된 새 규칙. 충돌 대상 없음. CLAUDE.md "파일 경로 규칙"에 반영됨. 사용자 전역 스킬 `folder-worklog` (`~/.claude/skills/folder-worklog/`)로 구현.

---

## 12. Task Priority

### P0 — 즉시 (현재 없음)
파이프라인·6.4 완료로 blocking 이슈 없음.

### P1 — 함선 에디터 조립 마무리 (6.2)
```
Task: BP_PlayerShipPawn 물리 밸런싱 + 좌/우 함포 검증 + 조준 궤적 UI
Priority: P1
Reason: 함선이 게임 루프의 한 축. C++는 완료, 에디터 조립·튜닝만 남음
Prerequisites: 빌드 성공, ShipSloopVol2 에셋, BP_Cannonball / Curve_AnchorLower
Related Files: Private/Ship/PlayerShipPawn.cpp(FireAimedCannon), Private/Ship/ShipBase.cpp(Tick 물리)
Expected Result: 배가 자연스럽게 조종되고, 마우스 시선 방향 함포가 정확히 발사되고, 조준 시 궤적선이 보임
Definition of Done:
  - 좌/우 함포 부호 인게임 검증 (반대면 FireAimedCannon의 Side 비교 반전)
  - OnAimTrajectoryUpdated에 바인딩된 블루프린트 위젯이 궤적 표시
  - ForceMax/TurnTorqueStrength/ForceApplyOffsetZ/SelfRightingStrength/MaxTiltAngle 최종값 확정
```

### P2 — 적 AI 함선 (최소 버전)
```
Task: AShipBase 상속 AI 함선 + 최소 상태 흐름
Priority: P2
Reason: 함선 전투에 상대가 필요. 기획서엔 없는 영역 — 최소 버전
Prerequisites: P1 (함선 조립 완료)
Related Files: 신규(AEnemyShipPawn : AShipBase), Ship/CombatComponent(CalculateHitChance)
Expected Result: 순찰 → 플레이어 발견 → 추격 → 사격 하는 적 배 1종
Definition of Done: 상태 전환 동작, CalculateHitChance → 실제 탄퍼짐 반경 변환 로직 반영
```

### P3 — UI 연동 + 후속 정리
```
Task: 최민승 WBP 위젯 연결
Priority: P3
Prerequisites: 최민승에게서 위젯 필드/함수 정보 수령
Related Files: NPC/BaseNPC(DialogueWidgetClass), NPC/MerchantNPC(퀘스트 콜백), NPC/MainQuestNPC
Definition of Done:
  - ABaseNPC::DialogueWidgetClass에 WBP_MainDialogue 연결
  - AMerchantNPC 퀘스트 콜백을 "제안 표시 → 위젯 수락 버튼이 AcceptQuest()" 로 분리 (자동수락 제거)
  - 퀘스트 완료/실패 UI 갱신 델리게이트 신설 (현재 UE_LOG만)
  - UI 연동 완료 후: APlayerCharacter::Debug_* 4개 + 관찰 UE_LOG 제거 (AdvanceDays는 유지)
```
그 외 작은 후속 (여유 될 때):
- `CalculateReward` `DifficultyMultiplier` — Sell을 싸게(<1.0) 또는 항구 간 시세차
- 시간 만료 (`EQuestState::Expired`) — 기획 확정 후 `TryCompleteQuest` 옆에 `ExpireQuest` + `OnGameDayChanged` 구독
- `AMerchantNPC::HandleGameDayChanged` `DaysElapsed=1` 고정 — `LastRefillDay` 추적해 catch-up
- `AddMerchantExp(TargetAmount)` 임시 공식 — 기획서 3.3 확정 후
- `ShipPawn.h/.cpp` + `Variant_*` 템플릿 삭제 (+ Build.cs PublicIncludePaths 정리)
- `DA_LLMConfig`의 `ModelPath`를 실사용 모델(`gemma-4-12B-it-QAT-Q4_0.gguf`)로 확인
- FTradeGoodData `Weight` / `Categories` / `Merchant` 시트 연동
- 더블 인터랙션 가드 스트레스 테스트

---

## 13. Rules for Next AI

작업 시작 전 반드시:
```
1. Source/GameCapstone/CLAUDE.md 를 읽는다. (전체 설계 + "자주 겪은 함정" 21개)
2. Source/GameCapstone/AI_HANDOFF.md (이 파일)를 읽는다.
3. 작업할 폴더의 Private/<영역>/_WorkLog.md 를 읽는다. (LLM, NPC, SystemManager, Player, Ship)
4. Claude Memory(있으면)와 현재 코드가 충돌하는지 확인한다. (위 11번)
5. 현재 빌드가 되는지 확인한다. (2026-08-29 마지막 변경분까지 인게임 검증됨)
6. 기존 설계(4번 Design Decisions, 5번 Immutable Rules)를 임의로 변경하지 않는다.
7. 필요한 최소 범위만 수정한다.
8. 완성 코드 + 변경사항 요약으로 응답한다. (Conflict 1 참고)
9. 새 .cpp/.h 파일은 사용자가 Perforce에서 수동 생성 — 경로/내용 먼저 승인받는다.
10. 코드 수정 후 반드시 빌드. 헤더(UFUNCTION/UPROPERTY) 변경은 Live Coding 불가 — VS 풀 빌드.
11. 작업 끝나면 해당 폴더 _WorkLog.md 갱신 (folder-worklog 규칙: 무엇을/다음에 뭘/완료 여부).
```

기획서 관련 특수 규칙:
- **기획서 표에 함수가 있어도 실제 구현·호출 여부는 코드로 재확인.** `CalculateReward`, `RefillOnArrival`, `CheckQuestExpiry` 전부 "표엔 있는데 코드엔 없거나 죽은 함수"였다.
- 팀원 작업물(`FTradeGoodData` 등 데이터)은 스키마/컬럼명 검증 후 사용.

---

## 14. Design Change Rules

기존 설계를 변경해야 한다고 판단하면, 코드 수정 전에 다음을 작성해 사용자 승인을 받는다:
```
현재 설계:
문제:
변경 필요성:
제안:
대안:
영향 범위: (어느 파일/시스템)
호환성: (세이브 데이터, 기존 BP 참조)
위험:
```
사용자가 명시적으로 승인하지 않으면 아키텍처를 임의로 재설계하지 않는다.
특히 5번 Immutable Design Rules, 4번 D1/D2/D3/D4/D6/D7/D10/D11 은 변경 시 반드시 사전 협의.

---

## 15. Current Work State

```
========================================
CURRENT WORK STATE  (2026-08-29 세션 종료)
========================================

Project Phase:
  8주 캡스톤 중 ~2주 남음. 논문 핵심 경로(실시간 LLM 퀘스트 파이프라인) 검증 완료.
  시스템/플레이어/LLM/NPC·상인/교역데이터 완료. 함선 진행 중. 적 AI·UI 미착수.

Current Task:
  함선 전투(6.2) 인게임 튜닝 진행 중. 함포 발사·조준 카메라 코드는 손봤고 BP 세팅이 남음.

Current Objective:
  P0: BP_PlayerShipPawn / BP_Cannonball 세팅 + 함선 진단 로그 제거.  (상세: Private/Ship/_WorkLog.md)
  이어서 P1: 물리 밸런싱, 좌현 함포 검증, CalculateHitChance 공식 재조정.

Last Completed Work:
  [함선 6.2 — 2026-08-29 2차 세션] 전부 인게임 반복 테스트하며 수정:
  - 함포: SpawnVolley() 신규 — CannonMuzzleOffsets(다위치 브로드사이드) + 명중률(CalculateHitChance+AccuracyBonus)→VRandCone 탄퍼짐 + 일제사격 포탄 상호 IgnoreActorWhenMoving
  - 포탄: OnHit이 owner/self/다른포탄 무시(파괴X), BeginPlay에서 SetLifeSpan(생성자 캡처 버그 수정), 기본 12s
  - 조준 카메라: AimCameraArrow(UArrowComponent) pose로 FollowCamera 블렌드. 좌현 자동 미러. bAimingRightSide로 발사 쪽 고정. HideOnAim 태그 컴포넌트 숨김
  - ⚠️ CalculateHitChance 공식이 UE 거리 단위에 안 맞음 → 재조정 필요 (P0)

  [퀘스트/교역 — 2026-08-29 1차 세션]
  - 퀘스트 완료/보상 파이프라인 (TryCompleteQuest Fetch/Sell 분기, CheckQuestExpiry)
  - 상인 재고 반영 + RefillOnArrival 연결 + WorldTimeSubsystem::AdvanceDays
  - bQuestRequestInProgress 비동기 재진입 가드
  - 6.4 FTradeGoodData 전면 연동 (구조체 + DT_TradeGoods DataTable + GI 조회 API)
    → AMerchantNPC 임시 TMap 제거, ULlamaClientSubsystem MaxStockLookup 파라미터 제거,
       CalculateReward static 해제 → BasePrice 조회, 폴백/프롬프트 한글명
  - GBNF 문자 범위 [가-힣ㄱ-ㅎㅏ-ㅣ,.!?~· ] (영문/한자 차단)
  - APlayerCharacter Debug_AddItem/PrintInventory/CompleteQuest/SkipDay (Exec, 임시)
  - CLAUDE.md + 5개 _WorkLog.md + Claude Memory 갱신
  전부 llama-server(gemma-4-12B) 실사용 인게임 검증됨.

Current Implementation:
  함선 코드는 빌드됨 (2026-08-29 2차 마지막 변경까지). 함포/조준 진단 로그가 아직 붙어 있음 — P0에서 제거.
  퀘스트/교역/LLM은 안정.

Current Problem:
  blocking 없음. CalculateHitChance 공식 재조정(P0), 좌현 함포 미검증(P1). 8번 이슈 참고.

Next Action:
  Private/Ship/_WorkLog.md 읽기 (2026-08-29 2차까지 반영, P0 목록 있음).
  BP_PlayerShipPawn: AimCameraArrow 배치 / CannonMuzzleOffsets 조정 / HideOnAim 태그.
  BP_Cannonball: ProjectileMesh, ProjectileMovement 속도·중력, LifeSpan.
  그다음 진단 로그 제거 + 물리 밸런싱.

Files To Inspect:
  Source/GameCapstone/CLAUDE.md (6.2 함선 섹션 — 단, 함포/조준은 _WorkLog.md가 최신)
  Source/GameCapstone/Private/Ship/_WorkLog.md (2026-08-29 2차 상세)
  Source/GameCapstone/Public/Ship/ShipBase.h, PlayerShipPawn.h
  Source/GameCapstone/Private/Ship/ShipBase.cpp, PlayerShipPawn.cpp, CannonballProjectile.cpp

Files Likely To Change:
  Private/Ship/*.cpp (진단 로그 제거, 물리 튜닝), Private/Ship/CombatComponent.cpp (명중률 공식)
  BP_PlayerShipPawn / BP_Cannonball (에디터 값), 조준 궤적 WBP (선택)

Do Not Change:
  5번 Immutable Design Rules 전체
  D4 (Fetch/Sell 대칭 모델), D3 (LLM은 quest_text만), D1/D2 (인벤토리/골드)
  D7 (함선 안정화 = 복원토크+클램프), 함선 힘 적용 로컬 좌표 변환

Definition of Done (프로젝트 전체):
  6번 표의 모든 Feature가 COMPLETED + 인게임 검증.
  현재 진행: 6.7/6.1/6.5/6.3 COMPLETED, 6.4 PARTIAL, 6.2 PARTIAL, 적AI/UI NOT STARTED.
========================================
```

---

## 16. Verification

이 문서 작성 시 확인한 항목:
- [x] Claude Memory에서 프로젝트 관련 정보만 선별 (3개 파일: full-code-mode, folder-worklog, tradegooddata-wired). userEmail은 식별용이라 제외.
- [x] Memory ↔ 현재 코드 충돌 검사 → 11번에 3건 (2건 "맥락별/해소됨", 1건 신규 규칙)
- [x] 오래된 Memory를 현재 사실로 기록하지 않음 (Conflict 1의 힌트 기반 관련, Conflict 2의 6.4 이전 상태는 Historical Context로만)
- [x] 설계 의도 보존 (Design Decisions에 Reason/Alternatives/Why Chosen)
- [x] 현재 코드 상태 반영 (전체 Public/Private 소스 읽음 + 이번 세션 모든 변경 반영)
- [x] 중요한 설계 결정 12건 기록 (4번)
- [x] 변경 금지 사항 기록 (5번, 11개 항목)
- [x] 현재 작업 상태 기록 (7번, 15번)
- [x] 알려진 버그 6건 (8번)
- [x] 실패한 접근 7건 (9번)
- [x] 앞으로 할 작업 P1/P2/P3 (12번)
- [x] 추측([INFERRED])과 확인된 사실([CONFIRMED]) 구분
- [x] 정보 충돌 숨기지 않음 (11번 별도 섹션)
- [~] 다른 AI가 바로 작업 가능 — 단, **에디터(BP/DataTable) 상태는 코드에서 확인 불가**한 부분 있음 (예: `DT_TradeGoods` 실제 임포트 여부, `BP_PlayerShipPawn` 튜닝값). 이 부분은 인게임 로그/에디터 확인 필요.

### 남은 불확실성 `[UNKNOWN]`
- Visual Studio / MSVC 정확한 버전
- `.uproject`의 플러그인 활성화 목록 (Water 플러그인은 모듈로 확인됨, 그 외 미확인)
- `Content/` 내 에셋 실제 상태 (미러 저장소엔 없음, Perforce 원본만) — BP 조립 진척은 CLAUDE.md 기록에 의존
- `DA_LLMConfig` 에셋의 실제 `ModelPath` 값 (기본값과 실사용 모델이 다름 — 에셋에서 오버라이드됐을 것으로 추정)
- 서민규의 섬 레벨 디자인 현황, 손정제 작업 내역
```
