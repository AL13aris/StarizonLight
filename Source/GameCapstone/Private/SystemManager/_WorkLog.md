# SystemManager 폴더 작업 노트

> Claude가 이 폴더 작업을 이어서 하기 위한 메모. 사람이 읽어도 됨.
> 이 노트는 `Private/SystemManager/` + `Public/SystemManager/` 전체를 커버함.
> 작업을 시작하기 전에 이 파일부터 읽고, 끝나면 갱신할 것.

## 파일 구성
- `StarizonGameInstance.cpp` / `.h` — 전역 데이터(레벨·경험치, LastPortID, ActiveQuests), 세이브·로드, **교역품 DataTable(FTradeGoodData) 로드·조회**
- `WorldTimeSubsystem.cpp` / `.h` — 게임 내 시간/날짜, `OnGameDayChanged` 델리게이트
- `SaveGameStarizon.cpp` / `.h` — 세이브 데이터 구조체 (cpp는 비어 있음, 정상)
- `MainQuestManager.cpp` / `.h` — 챕터1 대사 JSON 순서 관리 (`Initialize()`에서 6개 하드코딩)

## 현재 상태 요약 (2026-08-29)
- `UStarizonGameInstance`가 퀘스트 완료 처리(`TryCompleteQuest`, Fetch/Sell 분기)와 교역품 데이터 조회(FTradeGoodData)의 중심.
- **DataTable**: `DT_TradeGoods` 에셋 `/Game/_Main/06_Data/`에 임포트됨(2026-08-29, 42행). 없으면 MaxStock 50 / BasePrice 10 기본값으로 폴백.
- `WorldTimeSubsystem::AdvanceDays()`가 날짜 강제 진행(리필 트리거) 담당.

---

## 작업 기록

> 모든 항목 2026-08-29 작업. 최신이 아래.

### 1차 — TryCompleteQuest() 추가 (퀘스트 완료/보상 파이프라인) ✅ 완료 했음 (코드 + 인게임 검증 완료)
- **인게임 검증 (2026-08-29)**: food x22 차감 → 골드 220 지급 → Completed → ActiveQuests 제거 → SaveToSlot 정상. `AddMerchantExp(22)`는 임계치 100 미만이라 상인레벨 1 유지(정상).
- **배경**: 퀘스트가 "수락(Accepted)"까지만 되고 "완료 → 보상 지급 → Completed" 흐름이 통째로 없었음. 기획서 6.5에 `CheckQuestExpiry()` / `CalculateReward()` 연결이 명시돼 있었으나 미구현.
- **변경** (`StarizonGameInstance.h` + `.cpp`):
  - 신규 함수 `bool TryCompleteQuest(FName MerchantID, FString& OutFailReason)` (BlueprintCallable)
  - 로직:
    1. 해당 상인의 `EQuestState::Accepted` 퀘스트를 `ActiveQuests`에서 탐색
    2. `UInventorySubsystem::GetItemCount()`로 `TargetItemID` / `TargetAmount` 대조 (**Sell/Fetch 공통 규칙** — 사용자 결정)
    3. 부족 → `OutFailReason` 채우고 `false`
    4. 충족 → `RemoveItem()` 차감 → `RewardItems` 순회하며 `AddItem()` 지급 → `AddMerchantExp()` (임시 공식) → `QuestState=Completed` → `ActiveQuests`에서 제거 → `SaveToSlot()` → `true`
  - 성공 분기에 관찰용 `UE_LOG` 추가 — `[퀘스트 완료] <item> xN 차감 / 보상 골드 N 지급 / 상인레벨 N`. 테스트 관찰 목적
- **호출부**: `AMerchantNPC::CheckQuestExpiry()` (NPC 폴더). `RequestNewQuest_Implementation` 흐름에서 재대화 시 호출됨.
- **관련 폴더 변경**: `NPC/_WorkLog.md`, `LLM/_WorkLog.md` 같이 볼 것.

### 2차 — TryCompleteQuest 시그니처 변경 ✅ 코드 + 인게임 검증 완료
- `TryCompleteQuest(FName, FString&)` → `TryCompleteQuest(FName MerchantID, FQuestData& OutCompletedQuest, FString& OutFailReason)`
- 성공 시 `ActiveQuests`에서 제거하기 **전에** `OutCompletedQuest = Quest` 로 사본 확보. 상인(`AMerchantNPC::CheckQuestExpiry`)이 이 값으로 재고를 갱신함.
- 호출부: `AMerchantNPC::CheckQuestExpiry`, `APlayerCharacter::Debug_CompleteQuest`

### 3차 — WorldTimeSubsystem::AdvanceDays() 신설 ✅ 완료 했음 (코드)
- `void AdvanceDays(int32 Days)` (BlueprintCallable) — 하루씩 `++CurrentDay` + `OnGameDayChanged.Broadcast`. 여관 취침/패스트트래블/디버그 공용.
- `SetCurrentDay()`는 Broadcast를 안 하므로 리필 트리거로 못 씀 — 그래서 별도 추가.
- 호출부: `APlayerCharacter::Debug_SkipDay`

### 4차 — TryCompleteQuest Fetch/Sell 분기 (대칭 모델) ✅ 코드 + 인게임 검증 완료
- **검증 (2026-08-29)**: Fetch `Wheat x17 납품 → 골드 136 수령`, Sell `골드 480 지불 → Cloth x6 구매` / `골드 160 지불 → Wheat x20 구매`. 골드 부족 실패(`골드가 24 더 필요합니다`)도 확인. 상인 재고 Sell 시 -6/-20 정확.
- **배경**: Sell(처분)이 "상인 입장 판매 = 플레이어 입장 구매"인데, 기존 구현이 Fetch와 똑같이 "플레이어가 물건 갖다줌 + 골드 받음"이라 방향이 거꾸로였음 (사용자 지적).
- **변경** (`StarizonGameInstance.cpp` `TryCompleteQuest`):
  - `RewardItems`의 gold 합계 = 거래 대금. **Fetch**: 완료조건 물건 보유 → 물건 차감 + 골드 지급. **Sell**: 완료조건 골드 보유 → 골드 차감 + 물건 지급.
  - 실패 메시지도 분기 (`골드가 N 더 필요합니다` vs `X가 N개 더 필요합니다`)
  - 완료 로그: `[퀘스트 완료/조달]` / `[퀘스트 완료/처분]`
- 상인 재고 방향(`CheckQuestExpiry`의 Fetch+ / Sell-)은 원래 맞아서 그대로.

### 5차 — 교역품 DataTable(FTradeGoodData) 로드·조회 ✅ 코드 + 인게임 검증 완료
- `Init()` override 신설 — `LoadObject<UDataTable>(TradeGoodTablePath)`. 경로: `/Game/_Main/06_Data/DT_TradeGoods` (상수, 실제 임포트 경로 다르면 수정)
- API: `FindTradeGood(FName)`, `GetItemMaxStock`(기본 50), `GetItemBasePrice`(기본 10), `GetItemDisplayName`(없으면 ID 문자열), `GetTradeLookupMaps(OutBaseProd, OutMax)`
- `FTradeGoodData` 구조체는 `Player/StarizonTypes.h`에 정의 (`FTableRowBase` 상속, `Engine/DataTable.h` include 추가됨)
- 소비처: `AMerchantNPC`(재고 상한·리필), `ULlamaClientSubsystem`(MaxStock 판단·BasePrice·한글명)
- **검증 (2026-08-29)**: DT_TradeGoods 임포트(`/Game/_Main/06_Data/`) 후 `교역품 데이터 42행 로드`. BasePrice(Wheat 8→17×8=136, Cloth 80→4×80=320), MaxStock 상한(Wheat 40, Cloth 12), 한글명(`밀`,`천`) 전부 정확.

---

## 앞으로 할 일 (우선순위 순)
- [ ] `AddMerchantExp(Quest.TargetAmount)` — 임시 공식(요구 수량 = 경험치). 기획서 3.3 실제 거래 경험치 공식 확정 후 교체
- [ ] 퀘스트 완료/실패 시 UI 갱신용 델리게이트 없음 (`OnQuestCompleted` 등). 현재 `AMerchantNPC::CheckQuestExpiry`에서 `UE_LOG`만. 최민승 WBP 연동 시 필요
- [ ] 시간 만료(`EQuestState::Expired`) 미구현 — `FQuestData::TimeLimit`이 항상 0. 기획 확정 후 `TryCompleteQuest` 옆에 `ExpireQuest` 류 추가하고, `WorldTimeSubsystem::OnGameDayChanged` 구독해서 체크
- [ ] `AcceptQuest()` — 지금은 무조건 `State=Accepted`로 바꿔 추가. 플레이어 수락/거절 UI(WBP_QuestProposal) 붙이면 "Proposed로 보관 → 수락 시 Accepted 전환"으로 분리 필요
- [ ] `LoadFromSlot()` — 인벤토리/퀘스트 복원은 연결됨. `[TODO]` 주석은 오래된 것이니 정리 가능
