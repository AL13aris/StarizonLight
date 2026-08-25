# GameCapstone - LLM-NPC 퀘스트 시스템 AGENTS.md

> 이 문서는 AI 에이전트가 GameCapstone 프로젝트의 LLM-NPC 시스템을 이해하고 작업을 계속하기 위해 필요한 모든 정보를 포함합니다.

---

## 1. 프로젝트 개요

| 항목 | 내용 |
|------|------|
| **엔진** | Unreal Engine 5.7 |
| **언어** | C++ (Blueprint Callable) |
| **LLM** | llama.cpp 서버 (localhost:8080), NVIDIA-Nemotron-3-Nano-4B-Q4_K_M.gguf |
| **아키텍처** | Data-Driven (DataTable + DataAsset + Component 기반) |
| **목적** | 하드코딩 없이 LLM이 NPC의 배경/성격/재고를 기반으로 퀘스트를 동적으로 생성 |

---

## 2. 파일 구조

```
D:\UnrealProject\GameCapstone\Source\GameCapstone\
├── Public\LLM\
│   ├── ItemCategory.h          # 아이템 분류 Enum (재료, 무기, 음식, 도구, 잡화)
│   ├── MasterItemRow.h         # DataTable 행 구조체 (DisplayName, BasePrice, Category, DefaultOptimalStock, Description)
│   ├── ShopProfile.h           # DataAsset - 상점별 아이템 목록 및 초기 재고 정의
│   ├── NPCInventoryComponent.h # ActorComponent - 런타임 재고 관리 (Getter, 차감, 검증)
│   ├── LLMNPCconfig.h          # ActorComponent - NPC 배경, 성격, 이름 설정
│   ├── LLMQuestComponent.h     # ActorComponent - LLM HTTP 통신, 퀘스트 생성/파싱/검증/완료
│   └── LLMManager.h            # GameInstanceSubsystem - llama.cpp 서버 자동 시작/종료
│
├── Private\LLM\
│   ├── LLMManager.cpp          # 서버 프로세스 관리 (FPlatformProcess::CreateProc)
│   ├── LLMNPCconfig.cpp        # NPC 기본값 설정
│   ├── NPCInventoryComponent.cpp # 재고 초기화, Getter, 차감 로직
│   └── LLMQuestComponent.cpp   # 프롬프트 구성, HTTP 요청, JSON 파싱, 보상 검증
│
└── Project_Summary_and_Integration_Plan.md  # 구현 계획서 (도메인별 작업 목록)
```

---

## 3. 데이터 흐름 아키텍처

```
┌─────────────────────────────────────────────────────────────────┐
│                        게임 시작                                 │
│  ULLMManager (GameInstanceSubsystem)                             │
│    → DA_LLMConfig 로드 → llama-server.exe 실행 (port 8080)       │
└────────────────────────────┬────────────────────────────────────┘
                             │
┌────────────────────────────▼────────────────────────────────────┐
│                     NPC Actor (예: 상인)                          │
│  ┌─────────────────────┐  ┌─────────────────────┐               │
│  │  ULLMNPCconfig      │  │  UNPCInventoryComp   │               │
│  │  - NPCName          │  │  - ShopProfile (DA)  │               │
│  │  - NPCBackground    │  │  - MasterItemTable   │               │
│  │  - NPCPersonality   │  │  - CurrentInventory  │               │
│  └─────────────────────┘  │    (TMap<FName,     │               │
│                           │     FCurrentStock>)  │               │
│                           └──────────┬──────────┘               │
│                                      │                          │
│  ┌───────────────────────────────────▼────────────────────────┐ │
│  │                  ULLMQuestComponent                         │ │
│  │                                                             │ │
│  │  RequestQuestFromNPC(ULLMNPCconfig*)                        │ │
│  │    ├─ 1. UNPCInventoryComponent에서 재고 데이터 읽기        │ │
│  │    ├─ 2. 프롬프트 구성 (재고 + NPC 배경/성격 + 지시사항)    │ │
│  │    └─ 3. RequestQuestFromLLM(FString) 호출                  │ │
│  │                                                             │ │
│  │  RequestQuestFromLLM(FString)                               │ │
│  │    ├─ System Prompt 구성 (영어, GBNF Grammar 포함)          │ │
│  │    ├─ HTTP POST → localhost:8080/completion                 │ │
│  │    └─ OnResponseReceived() → ParseAndLogQuest()             │ │
│  │                                                             │ │
│  │  ParseAndLogQuest(FString)                                  │ │
│  │    ├─ JSON 파싱 → FQuestData (content, requirements,       │ │
│  │    │                rewards)                                 │ │
│  │    └─ OnQuestResponseReceived.Broadcast(bSuccess, FQuestData)│ │
│  │                                                             │ │
│  │  ValidateRewards(FQuestData, UNPCInventoryComponent*)       │ │
│  │    └─ [TODO] 보상이 실제 재고에 있는지 검증                 │ │
│  │                                                             │ │
│  │  CompleteQuest(FQuestData, UNPCInventoryComponent*)         │ │
│  │    └─ ValidatedRewards 기반 재고 차감 + 델리게이트 브로드캐스트│ │
│  └─────────────────────────────────────────────────────────────┘ │
└─────────────────────────────────────────────────────────────────┘
```

---

## 4. 핵심 구조체 및 클래스 설명

### 4.1 `EItemCategory` (Enum)
- **파일:** `Public/LLM/ItemCategory.h`
- **값:** Material(재료), Weapon(무기), Food(음식), Tool(도구), Misc(잡화)

### 4.2 `FMasterItemRow` (DataTable Row)
- **파일:** `Public/LLM/MasterItemRow.h`
- **DataTable 이름:** `DT_MasterItems` (Content Browser에서 확인 필요)
- **필드:**
  - `DisplayName` (FText) - 아이템 표시명
  - `BasePrice` (float) - 기본 가격
  - `Category` (EItemCategory) - 분류
  - `DefaultOptimalStock` (int32) - 적정 재고 수량 (LLM이 부족 판단에 사용)
  - `Description` (FText) - 설명

### 4.3 `UShopProfile` (DataAsset)
- **파일:** `Public/LLM/ShopProfile.h`
- **상점별 아이템 구성을 정의.**
- **필드:**
  - `ShopName` (FText)
  - `ItemsForSale` (TArray<FShopItemEntry>)
    - `ItemID` (FName) - DT_MasterItems의 RowName과 일치
    - `InitialStock` (int32) - 초기 재고 수량

### 4.4 `UNPCInventoryComponent` (ActorComponent)
- **파일:** `Public/LLM/NPCInventoryComponent.h`, `Private/LLM/NPCInventoryComponent.cpp`
- **역할:** 런타임 재고 관리
- **핵심 데이터:** `TMap<FName, FCurrentStock> CurrentInventory`
- **BeginPlay 시:** `InitializeInventory()` 호출 → ShopProfile + MasterItemTable에서 재고 초기화
- **Public API:**
  - `GetAvailableRewards()` → `TArray<FInventoryEntry>` 반환 (프롬프트 직렬화용)
  - `HasItem(FName, int32)` → 보유 여부
  - `GetItemStock(FName)` → 현재 수량
  - `TryDeductItem(FName, int32)` → 수량 차감 (부족 시 false)

### 4.5 `ULLMNPCconfig` (ActorComponent)
- **파일:** `Public/LLM/LLMNPCconfig.h`, `Private/LLM/LLMNPCconfig.cpp`
- **역할:** NPC의 페르소나 정보 저장
- **필드:**
  - `NPCName` (FString)
  - `NPCBackground` (FString) - 예: "선술집 주인"
  - `NPCPersonality` (FString) - 예: "성격이 거침"

### 4.6 `ULLMQuestComponent` (ActorComponent)
- **파일:** `Public/LLM/LLMQuestComponent.h`, `Private/LLM/LLMQuestComponent.cpp`
- **역할:** LLM과 HTTP 통신, 퀘스트 생성/파싱/검증/완료
- **핵심 구조체:**
  - `FRewardItem` - `{ItemID: FName, Count: int32}`
  - `FQuestData` - `{Content, Requirements, Rewards: FString, ValidatedRewards: TArray<FRewardItem>}`
- **델리게이트:**
  - `FOnQuestResponseReceived(bool, FQuestData)` - LLM 응답 도착 시
  - `FOnQuestCompleted(FQuestData)` - 퀘스트 완료 시
- **Public API:**
  - `RequestQuestFromLLM(FString)` - 직접 프롬프트 전송
  - `RequestQuestFromNPC(ULLMNPCconfig*)` - NPC 정보 기반 자동 퀘스트 생성
  - `ValidateRewards(FQuestData, UNPCInventoryComponent*)` - 보상 검증
  - `CompleteQuest(FQuestData, UNPCInventoryComponent*)` - 퀘스트 완료 처리

### 4.7 `ULLMManager` (GameInstanceSubsystem)
- **파일:** `Public/LLM/LLMManager.h`, `Private/LLM/LLMManager.cpp`
- **역할:** 게임 시작 시 llama.cpp 서버 자동 실행, 종료 시 프로세스 정리
- **모델 경로:** `DA_LLMConfig` DataAsset에서 `ModelPath` 읽음
- **현재 모델:** `_Main/04_LLM/Models/NVIDIA-Nemotron-3-Nano-4B-Q4_K_M.gguf`
- **서버 설정:** `-ngl 99 --port 8080 --threads 16`
- **주의:** `WITH_EDITOR` 시 전용 PC 이름(DESKTOP-M058RM6, LAPTOP-M0MA1KSE)이 아니면 서버 시작 안 함

---

## 5. 프롬프트 구조 (현재 버전)

### System Prompt (영어)
```
<|system|>
You are a specialized RPG Quest Dialogue Generator.
### STRICT RULES ###
1. PERSONALITY: Fully immerse into the NPC's Persona. If 'rude', be aggressive and informal.
2. LANGUAGE: The 'content' field MUST be written in KOREAN.
3. NO FILLERS: Never use Korean fillers like '아이고', '음', '어'. Start the sentence directly.
4. DATA INTEGRITY: Copy 'requirements' and 'rewards' from the user data EXACTLY without modification.
5. REWARDS CONSTRAINT: You MUST select rewards ONLY from the 'Available Rewards' list provided.
   Never invent items that do not exist in the Available Rewards inventory.
6. FORMAT: Output ONLY a valid JSON object. No conversational fillers or explanations.
```

### User Prompt (동적 생성)
```
[Available Rewards (Inventory)]
[목재 (ID: Wood) - 현재 수량: 240, 적정 수량: 300]
[밧줄 (ID: Rope) - 현재 수량: 30, 적정 수량: 100]

[NPC Setting]
- Background: 선술집 주인
- Personality: 성격이 거침

[Instructions]
1. Write 'content' in KOREAN based on the NPC's background and personality.
2. NEVER use polite words (요, 죠, 네) or fillers (아이고, 음).
3. Keep it short (one sentence).
4. CRITICAL: Select rewards ONLY from 'Available Rewards (Inventory)' list above.

[JSON Output Requirements]
- Step 1: Calculate (Current Stock / Optimal Stock). If ratio < 0.5, that item is 'needed'.
- Step 2: For 'requirements', list ONLY needed items. Format MUST be 'ItemName Quantity' (e.g., '밧줄 20개').
- Step 3: For 'rewards', choose an item from inventory to give back. Format MUST be 'ItemName Quantity' (e.g., '목재 5개').
- CRITICAL: 'requirements' and 'rewards' MUST include quantities. NEVER output just the item name.
```

### GBNF Grammar (JSON 구조 강제)
```
root ::= object
object ::= "{\"content\": \"" string "\", \"requirements\": \"" string "\", \"rewards\": \"" string "\"}"
string ::= [^\"\r\n]*
```

### HTTP 요청 파라미터
```json
{
  "prompt": "<system_prompt>\n<user|>\n<user_prompt>\n<assistant|>",
  "grammar": "<GBNF grammar>",
  "n_predict": 1024,
  "temperature": 0.2,
  "repeat_penalty": 1.2
}
```

---

## 6. 완료된 작업

| # | 작업 | 상태 |
|---|------|------|
| 1 | `EItemCategory` Enum 정의 | ✅ 완료 |
| 2 | `FMasterItemRow` DataTable 구조체 | ✅ 완료 |
| 3 | `UShopProfile` DataAsset | ✅ 완료 |
| 4 | `UNPCInventoryComponent` - 재고 초기화 | ✅ 완료 |
| 5 | `UNPCInventoryComponent` - Getter (GetAvailableRewards, HasItem, GetItemStock, TryDeductItem) | ✅ 완료 |
| 6 | `ULLMNPCconfig` - NPC 배경/성격 설정 | ✅ 완료 |
| 7 | `ULLMQuestComponent` - HTTP 통신 + JSON 파싱 | ✅ 완료 |
| 8 | `ULLMQuestComponent` - RequestQuestFromNPC() 인벤토리 연동 | ✅ 완료 |
| 9 | `ULLMQuestComponent` - 프롬프트 구조 최적화 (재고+NPC+지시사항) | ✅ 완료 |
| 10 | `ULLMManager` - llama.cpp 서버 자동 시작/종료 | ✅ 완료 |
| 11 | `FString::Printf` 컴파일 에러 수정 (문자열 연결로 변경) | ✅ 완료 |
| 12 | 프롬프트 단계별 지시 추가 (수량 포함 강제) | ✅ 완료 |

---

## 7. 미완료 작업 (TODO)

### 7.1 `ValidateRewards()` 실제 검증 로직 구현 (우선순위: 높음)
- **파일:** `Private/LLM/LLMQuestComponent.cpp` (279-333줄)
- **현재 상태:** 코드 존재하지만 주석 처리됨, 항상 `true` 반환
- **해야 할 일:**
  1. LLM 응답의 `Rewards` FString에서 아이템 ID와 수량을 파싱
  2. `Inventory->HasItem(Reward.ItemID, Reward.Count)`로 검증
  3. 검증 실패 시 수량 하향 조정 또는 대체 보상 탐색
  4. 검증 결과 `FQuestData.ValidatedRewards`에 저장
- **장애물:** 현재 GBNF Grammar가 `rewards`를 단순 문자열로 반환 → 파싱이 어려움

### 7.2 GBNF Grammar 구조 변경 (우선순위: 높음)
- **현재:** `"rewards": "목재 5개"` (문자열)
- **목표:** `"rewards": [{"item": "목재", "count": 5}]` (JSON 배열)
- **이유:** 파싱 안정성, 검증 로직 활성화
- **변경 위치:** `LLMQuestComponent.cpp` 73-75줄

### 7.3 `requirements` 필드도 동일하게 구조화
- **목표:** `"requirements": [{"item": "밧줄", "count": 20}]`
- **이유:** 플레이어에게 명확한 퀘스트 목표 표시 + 자동 완료 판정

### 7.4 블루프린트 연동
- `OnQuestResponseReceived` 델리게이트를 Blueprint에서 수신
- UI에 대사 표시, 퀘스트 로그 업데이트
- `OnQuestCompleted` 델리게이트로 퀘스트 완료 효과

---

## 8. 알려진 문제 및 제약

| 문제 | 설명 | 상태 |
|------|------|------|
| 4B 모델 정확도 | Nemotron-3-Nano-4B는 복잡한 지시 따르기가 약함. 수량 포함, 50% 미만 판단 등 아직 불안정 | ⚠️ 모니터링 중 |
| 프롬프트 길이 제한 | `FString::Printf`는 포맷 문자열이 너무 길면 UE 5.7 FormatStringSan 컴파일 에러 발생 | ✅ 문자열 연결으로 우회 |
| `ValidateRewards()` 비활성 | GBNF Grammar 변경 전까지 실제 검증 불가 | ⏳ Grammar 변경 대기 |
| 전용 PC 제한 | LLMManager는 `WITH_EDITOR` 시 특정 PC 이름에서만 서버 시작 | ⚠️ 배포 시 제거 필요 |
| 타임아웃 | 현재 60초 설정. 추론이 길어지면 부족할 수 있음 | ⚠️ 모니터링 필요 |

---

## 9. 개발 규칙

1. **하드코딩 금지:** 아이템 ID, 수량, NPC 정보는 항상 DataTable/DataAsset/Component에서 읽어야 함
2. **FName 통일:** 모든 아이템 식별자는 DataTable의 RowName과 일치하는 FName으로 관리
3. **재고 음수 방지:** `TryDeductItem` 호출 시 수량 부족 예외 반드시 처리
4. **프롬프트 문자열:** `FString::Printf` 대신 `+=` 연결 사용 (UE 5.7 FormatStringSan 제한)
5. **Blueprint Callable:** 외부에서 호출 가능한 함수는 `UFUNCTION(BlueprintCallable)` 속성 필수
6. **델리게이트:** LLM 응답, 퀘스트 완료 등 비동기 이벤트는 델리게이트로 브로드캐스트

---

## 10. 테스트 방법

1. **에디터에서 NPC Actor 생성**
   - `ULLMNPCconfig` 컴포넌트 추가 → Background, Personality 설정
   - `UNPCInventoryComponent` 컴포넌트 추가 → ShopProfile, MasterItemTable 할당
   - `ULLMQuestComponent` 컴포넌트 추가
2. **Blueprint에서 `RequestQuestFromNPC(NPC config)` 호출**
3. **Output Log에서 확인:**
   - `[LLMQuestComponent]` 생성 로그
   - `[LLM Manager]` 서버 실행 로그
   - `[Raw AI 생성 내용]` 원본 JSON
   - `[최종 파싱 결과 확인]` 파싱된 대사/요구/보상

---

## 11. 에이전트 작업 가이드

### 새로운 에이전트가 작업을 시작할 때
1. **이 파일 먼저 읽기** → 아키텍처, 파일 구조, 현재 상태 파악
2. **미완료 작업 선택** → 7절에서 우선순위가 높은 작업부터
3. **파일 위치 확인** → 2절 파일 구조 참조
4. **기존 패턴 따르기** → 9절 개발 규칙 준수
5. **변경 후 검증** → `lsp_diagnostics`로 컴파일 에러 확인, 빌드 테스트

### 작업 시 주의사항
- `LLMQuestComponent.cpp` 수정 시 반드시 `FString::Printf` 대신 `+=` 연결 사용
- `UNPCInventoryComponent`의 `CurrentInventory`는 `BeginPlay` 이후에만 유효
- HTTP 응답 파싱은 `OnResponseReceived` → `ParseAndLogQuest` 흐름을 깨지 말 것
- GBNF Grammar 변경 시 파싱 로직(`ParseAndLogQuest`)도 함께 수정해야 함
