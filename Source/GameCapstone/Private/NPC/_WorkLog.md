# NPC 폴더 작업 노트

> Claude가 이 폴더 작업을 이어서 하기 위한 메모. 사람이 읽어도 됨.
> 이 노트는 `Private/NPC/` + `Public/NPC/` 전체를 커버함.
> 작업을 시작하기 전에 이 파일부터 읽고, 끝나면 갱신할 것.

## 파일 구성
- `BaseNPC.cpp` / `.h` — `ACharacter` + `IInteractable`, `OnInteract_Implementation`(virtual), `ZoomToNPC()`(대화 위젯 띄우기)
- `MerchantNPC.cpp` / `.h` — 상인. `ABaseNPC` + `IQuestGiver`. 퀘스트 요청/완료 트리거, 인벤토리 스냅샷, 재고 리필
- `MainQuestNPC.cpp` / `.h` — 메인 퀘스트 NPC. JSON 대사 로드/순차 재생
- `QuestGiver.cpp` / `.h` — 인터페이스 (`GetCurrentQuest`, `RequestNewQuest`). cpp는 비어 있음, 정상

## 현재 상태 요약 (2026-08-29 기준)
퀘스트 수락→완료→보상→상인 재고 반영→리필까지 전 파이프라인 코드 완료.
- **완성된 흐름**:
  ```
  상인 대화 → OnInteract_Implementation → IQuestGiver::Execute_RequestNewQuest
    ├─ 수락한 퀘스트 있음 → CheckQuestExpiry → GI->TryCompleteQuest
    │     ├─ 조건 충족 → (Fetch: 물건 차감+골드 지급 / Sell: 골드 차감+물건 지급)
    │     │             + AddMerchantExp + Completed + 저장, 이어서 상인 ItemStock 갱신
    │     │             (Fetch +TargetAmount / Sell -TargetAmount)
    │     └─ 부족 → FailReason 로그
    ├─ 요청 처리 중(bQuestRequestInProgress) → 무시
    └─ 그 외 → LlamaClientSubsystem::RequestQuest (보상/가격 포함 생성) → GI->AcceptQuest
  ```
- 매일(OnGameDayChanged) `HandleGameDayChanged` → `RefillOnArrival` (FTradeGoodData 조회)
- MaxStock/BasePrice/한글명은 전부 `UStarizonGameInstance`의 FTradeGoodData(DT_TradeGoods) 조회

---

## 작업 기록 (2026-08-29, 최신 아래)

### 1차 — CheckQuestExpiry() 신설 + 재대화 흐름 분기 ✅ 코드+인게임 검증 완료
- 기획서 6.5의 `CheckQuestExpiry()`가 선언·구현 전혀 없었음.
- `void CheckQuestExpiry()` (BlueprintCallable) — `GI->TryCompleteQuest()` 호출, 성공/실패 `UE_LOG`.
- `RequestNewQuest_Implementation()` — 수락한 퀘스트가 있으면 `return`하던 것을 `CheckQuestExpiry()` 호출로 변경.
- 콜백에 관찰 `UE_LOG` (`[퀘스트 수락]` / `[퀘스트 없음]`).
- **검증**: `BP_MerchantTestNPC`로 수락→미완료→AddItem→완료→잠금해제→새 퀘스트 4사이클 확인. llama-server(gemma-4-12B) 실사용.

### 2차 — 상인 재고 반영 + RefillOnArrival 연결 ✅ 코드+검증(Fetch 부분)
- `TryCompleteQuest` 시그니처에 `FQuestData& OutCompletedQuest` 추가 → 상인이 완료 퀘스트 받아 재고 갱신.
- `BeginPlay`/`EndPlay` — `UWorldTimeSubsystem::OnGameDayChanged` 구독/해제.
- `HandleGameDayChanged(int32)` — 매일 `RefillOnArrival`.
- (당시엔 `MaxStockPerItem`/`BaseProductionPerDay` 임시 TMap 사용 — 6차에서 제거됨)
- 관련: `SystemManager/_WorkLog.md`(AdvanceDays), `Player/_WorkLog.md`(Debug_SkipDay).
- **검증**: Fetch 완료 시 상인 재고 증가(`25→47`), 같은 퀘스트 반복 안 됨.

### 3차 — Sell 재고 감소 + 무한반복 해소 ✅ 코드+검증
- Sell 완료해도 상인 재고 안 줄어 같은 Sell 퀘스트 무한 반복 → `CheckQuestExpiry`에서 Sell 완료 시 `Stock = Max(0, Stock - TargetAmount)`.
- **검증**: `cloth 45→23`, 이후 안정 구간이라 Sell 퀘스트 안 나옴.

### 4차 — 더블 인터랙션 레이스 가드 🟢 코드 완료, 스트레스 테스트 미실시
- (여러 세션 로그에서 `[퀘스트 수락]` 중복 재현 안 됨. 의도적 연타 테스트는 아직.)
- 빠르게 2번 상호작용하면 LLM 응답 전이라 `HasAcceptedQuestFrom` 계속 false → 퀘스트 중복 수락.
- `bool bQuestRequestInProgress` 가드. 콜백 람다는 `TWeakObjectPtr<AMerchantNPC>`로 `this` 안전 캡처.

### 5차 — Sell 대칭 모델 (방향 수정) ✅ 코드 + 인게임 검증 완료
- 사용자 지적: 처분(Sell) = 상인 판매 = 플레이어 구매인데 구현이 거꾸로였음(플레이어가 물건 갖다주고 골드 받음).
- `TryCompleteQuest` Fetch/Sell 분기 (SystemManager 워크로그 참고). **Sell 완료조건 = 골드 보유** → 골드 차감 + 물건 지급.
- `[퀘스트 수락]` 로그 — Sell은 `비용 골드=N`, Fetch는 `보상 골드=N`.

### 6차 — FTradeGoodData(DataTable) 실연동 ✅ 코드 + 인게임 검증 완료
- 임시 TMap이 BP 저장 안 돼서 계속 비어 있었음(`0 Map elements`). 사용자가 `FTradeGoodData v4.0.xlsx` 제공 → 6.4 지금 연결.
- `StarizonTypes.h` — `FTradeGoodData : FTableRowBase` (DisplayName/Category/BaseProduction/MaxStock/BasePrice). 행 Name=ItemID(파스칼케이스 영문 `Cloth`,`Bread`,`GoldBar`).
- `StarizonGameInstance` — `Init()`에서 `DT_TradeGoods` 로드. `GetItemMaxStock`(기본50)/`GetItemBasePrice`(기본10)/`GetItemDisplayName`/`GetTradeLookupMaps`.
- `MerchantNPC` — **임시 TMap 2개 + 생성자 + BeginPlay 진단 로그 전부 제거.** 재고 상한/리필/판단 전부 GI 조회.
- `LlamaClientSubsystem` — `RequestQuest`/`DecideQuestParameters`에서 `MaxStockLookup` 파라미터 제거. `CalculateReward` static 해제 → `GetItemBasePrice`. 폴백/프롬프트에 한글명. 더미 테스트 `food/cloth`→`Bread/Cloth`.
- **에디터 작업 필요**: `DT_TradeGoods.csv`(스크래치패드, 42행)를 Row Structure=`FTradeGoodData`로 임포트 → `/Game/_Main/06_Data/DT_TradeGoods`. 경로 다르면 `TradeGoodTablePath` 상수 수정. 없어도 코드는 기본값 동작.

---

## 인게임 검증 상태 (2026-08-29, DT_TradeGoods 임포트 후 재테스트 완료)
| 항목 | 상태 |
|---|---|
| 수락→완료→보상→잠금해제 | ✅ |
| Fetch 완료 → 물건 차감 + 골드 수령 + 상인 재고↑ | ✅ (Wheat x17 납품→136골드, 상인 재고 3→20) |
| **Sell 대칭 모델** → 골드 차감 + 물건 수령 + 상인 재고↓ | ✅ (골드 480 지불→Cloth x6 구매, 상인 재고 12→6) |
| 퀘스트 자연 종료 (재고 안정 시 `퀘스트 없음`) | ✅ — 무한반복 문제 완전 해결 |
| RefillOnArrival 실동작 | ✅ (Cloth 6→12, Wheat 20→40, MaxStock 상한) |
| FTradeGoodData 로드/조회 (MaxStock·BasePrice·한글명) | ✅ (`42행 로드`, `Wheat(밀)`, 17×8=136 / 4×80=320) |
| 인벤토리 정합성 | ✅ (gold 476 = 136+500+320−480, Wheat 13, Cloth 6) |
| GBNF 라틴 차단 (LLM 3차) | ✅ 리빌드 후 8회+ 생성 전부 정상 한국어 |
| Sell 골드 부족 실패 케이스 | ✅ (`골드가 24 더 필요합니다`) |
| 더블 인터랙션 가드 (4차) | 🟢 로그상 중복 징후 없음 (연타 스트레스 테스트는 안 함) |

### 재테스트 절차 (참고 — 위 검증에 사용)
1. `DT_TradeGoods` 임포트됨 (`/Game/_Main/06_Data/DT_TradeGoods`)
2. `BP_MerchantTestNPC` `Item Stock`: `Cloth: 2`, `Wheat: 3` 정도 (둘 다 저재고 → Fetch). **`food`는 없는 ID.**
3. Fetch: 대화 → `Debug_AddItem Wheat 30` → 재대화 → 완료. 이후 재고 균형되면 `퀘스트 없음`
4. Sell: `Debug_AddItem gold 500` → `Debug_SkipDay 1`(리필로 과잉) → 대화 시 `처분(Sell)` → 재대화 → `[퀘스트 완료/처분]`
5. 더블 인터랙션(미검증): 상호작용 연타 → `[퀘스트 수락]` 1번만 나오는지

---

## 앞으로 할 일 (우선순위 순)
- [ ] 완료/미완료 시 플레이어에게 보여줄 대사·UI — `CheckQuestExpiry()` 내부 `[TODO]` 2곳
- [x] ~~임시 TMap(`BaseProductionPerDay`/`MaxStockPerItem`)~~ → 6차에서 FTradeGoodData 실연동으로 대체
- [ ] `HandleGameDayChanged`가 `DaysElapsed=1` 고정 — 세이브/로드로 여러 날 건너뛴 경우 catch-up 안 됨. `LastRefillDay` 추적 고려
- [ ] `FTradeGoodData`의 `Weight`(단위 kg) 미반영 — 화물 적재량 시스템 붙일 때
- [ ] `Categories`/`Merchant` 시트(상인 유형별 취급 카테고리·성격) 미연동 — 상인 스폰/성격 자동화 시
- [ ] `Debug_CompleteQuest` 콘솔 명령이 상인 재고 갱신을 우회 (GI 직접 호출) — 재고 검증은 상인 재대화로
- [ ] `RequestNewQuest` 콜백이 `GI->AcceptQuest()` 즉시 호출 → 수락/거절 단계 없음. `WBP_QuestProposal` 연동 시 "제안만 하고 대기"로
- [ ] `ABaseNPC::DialogueWidgetClass`에 `WBP_MainDialogue` 미연결
- [ ] `AMainQuestNPC` — JSON `on_complete` 필드 파싱/처리 미구현
- [ ] `AMainQuestNPC::PlayDialogueSequence()` — 실제 대사 위젯에 SpeakerName/Text 전달 미구현 (`UE_LOG`만)

## 디버그 코드 (검증 끝나면 정리)
- `APlayerCharacter::Debug_AddItem / Debug_PrintInventory / Debug_CompleteQuest / Debug_SkipDay` (Player 폴더). `UWorldTimeSubsystem::AdvanceDays`는 실기능이라 유지.
- 각종 `[퀘스트 수락]` / `재고 갱신` / `Day N 재고 리필` `UE_LOG` — 검증 완료 후 레벨 낮추거나 제거.
