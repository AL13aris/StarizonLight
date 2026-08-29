# Player 폴더 작업 노트

> Claude가 이 폴더 작업을 이어서 하기 위한 메모. 사람이 읽어도 됨.
> 이 노트는 `Private/Player/` + `Public/Player/` 전체를 커버함.
> 작업을 시작하기 전에 이 파일부터 읽고, 끝나면 갱신할 것.

## 파일 구성
- `PlayerCharacter.cpp` / `.h` — 플레이어 캐릭터. Enhanced Input, 오버랩 기반 상호작용(`CurrentInteractable`), Move/Look/Interact/Jump
- `InventorySubsystem.cpp` / `.h` — 인벤토리 단일 진실 공급원(`UGameInstanceSubsystem`). Add/Remove/GetItemCount/GetTradeGoods/GetAllItems/SetAllItems, `OnInventoryChanged` 델리게이트
- `Interactable.cpp` / `.h` — `IInteractable` 인터페이스 (`OnInteract(AActor* InstigatorActor)`, BlueprintNativeEvent). cpp 비어 있음, 정상
- `StarizonTypes.cpp` / `.h` — 공용 USTRUCT/UENUM (`FItemSlot`, `FQuestData`, `EQuestType`, `EQuestState`, `FMerchantInventory`, `FDialogueLine`, **`FTradeGoodData : FTableRowBase`**). `#include "Engine/DataTable.h"`. cpp에는 `FMerchantInventory::RefillOnArrival()`만

---

## 작업 기록

### 2026-08-29 — 디버그 콘솔 명령 추가 🟡 테스트 전용 (검증 끝나면 제거) — 동작 확인됨
- **배경**: 퀘스트 완료/보상 파이프라인(NPC·SystemManager·LLM 폴더 작업)을 에디터에서 검증하려면 인벤토리 조작 수단이 필요한데 UI/치트가 없었음.
- **변경** (`PlayerCharacter.h` + `.cpp`):
  - `UFUNCTION(Exec) void Debug_AddItem(FName ItemID, int32 Qty)` — 인벤토리에 아이템 추가
  - `UFUNCTION(Exec) void Debug_PrintInventory()` — 인벤토리 전체를 로그 출력
  - `UFUNCTION(Exec) void Debug_CompleteQuest(FName MerchantID)` — 상인 퀘스트 완료 강제 시도 (`GI->TryCompleteQuest`). ⚠️ GI 직접 호출이라 상인 재고 Fetch 반영은 안 됨
  - `UFUNCTION(Exec) void Debug_SkipDay(int32 Days)` — `UWorldTimeSubsystem::AdvanceDays()` 호출, 상인 재고 리필 확인용
  - include 추가: `Player/InventorySubsystem.h`, `SystemManager/StarizonGameInstance.h`, `SystemManager/WorldTimeSubsystem.h`
- **사용법**: PIE 중 `` ` `` 콘솔에서 `Debug_AddItem Cloth 4`, `Debug_AddItem gold 500`, `Debug_SkipDay 3` 등
  ※ 아이템 ID는 FTradeGoodData 기준 파스칼케이스 영문(`Cloth`, `Bread`, `Wheat`...). `food`는 없는 ID.
- **관련**: `UWorldTimeSubsystem::AdvanceDays(int32)` 신설 (SystemManager, BlueprintCallable — 여관 취침 등에도 재사용 가능)
- **관련 폴더**: `NPC/_WorkLog.md`, `SystemManager/_WorkLog.md`, `LLM/_WorkLog.md`

---

## 앞으로 할 일
- [ ] **퀘스트 완료 파이프라인 인게임 검증이 끝나면 `Debug_*` 4개 함수(AddItem/PrintInventory/CompleteQuest/SkipDay)와 관련 include 제거** (CLAUDE.md: 코드 3,000줄/20클래스 유지 목표). `AdvanceDays`는 실제 기능이므로 유지
- [ ] `InventorySubsystem::GetAllItems()`의 `// TODO: 여기에 return 문을 삽입합니다.` 주석 정리 (실제로는 이미 `return Items;` 되어 있음)
