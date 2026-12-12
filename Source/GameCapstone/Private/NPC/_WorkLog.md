# NPC 폴더 작업 노트

> Claude가 이 폴더 작업을 이어서 하기 위한 메모. 사람이 읽어도 됨.
> 이 노트는 `Private/NPC/` + `Public/NPC/` 전체를 커버함.
> 작업을 시작하기 전에 이 파일부터 읽고, 끝나면 갱신할 것.

## 2026-11-24 — 플레이어 판매 한도를 최대 재고의 2배로 (코드 완료, 사용자 빌드·PIE 대기)

- 증상: 적 잔해 품목(Lumber·Cheese·Cotton·Stone)이 판매 안 됨. 원인은 매일 재입고로 상인 재고가 최대치에 차서 판매 여유(최대치−재고)가 0이었다.
- `MerchantNPC.h`에 `SellCapacityMultiplier=2.0`(EditAnywhere) 추가, `GetMaxSellAmount`·`SellToMerchant`의 한도를 `MaxStock×배수−재고`로 변경. DT MaxStock·의뢰 판정·재입고 상한은 그대로다.
- 재고 비율은 1로 제한되므로 최대치 초과분은 가장 낮은 매입가로 거래된다. 다음 날 `RefillOnArrival`이 최대치로 잘라내므로 초과 재고는 하루 뒤 사라진다(상인이 소비한 것으로 간주).
- 같은 날 추가: `DailyConsumption`(TMap ItemID→하루 소비량, EditAnywhere). `HandleGameDayChanged`에서 재입고 뒤 `소비량×지난 날 수`만큼 빼고, 수락된 처분 의뢰 예약분 아래로는 줄이지 않는다. 로드 시 날짜 따라잡기(같은 함수)에도 적용된다. 생산량이 최대치 이상인 품목은 매일 `최대치−소비량`으로 고정되므로 소비량 > 최대치×0.75면 매일 조달 의뢰가 다시 생긴다. 권장값은 Obsidian `2026-11-24 상인 구성표.md`.
- 같은 날 추가(랜덤 경제, BP 수정 불필요): `HandleGameDayChanged`를 하루 단위 루프로 바꿨다(60일 초과분은 생산만 일괄). `RandomEconomyStartDay`(기본 2) 이후 날마다 ① 상인이 다루는 품목 생산량을 `1±ProductionRandomRange(0.5)`배로 흔들고 ② 고정 소비 적용 ③ 재고 품목 하나(이름순 정렬 후 추첨)에 최대 재고의 `DemandSurgeMin/MaxRatio(0.6~0.9)`만큼 수요 급증. 시드는 `MerchantID 문자열 해시 + 날짜`(품목은 품목명 해시 추가)라 저장·불러오기로 결과가 바뀌지 않는다. 처분 예약분 하한 유지. 로그 `[상인] 수요 급증: DayN Item-양`. 끄려면 `bRandomDailyEconomy=false`.

## 2026-11-07 (3차) — 빚 상환을 MainQuestNPC로 이동 (코드 완료, 사용자 빌드·BP 대기)

- 결정(사용자 "B"): 별도 RescueMerchantNPC 클래스는 만들지 않고 기존 `AMainQuestNPC`에 빚 상환을 둔다. 의뢰·거래는 일반 상인(`AMerchantNPC`)만 담당한다.
- `MerchantNPC.h/.cpp`: `bIsRescueCreditor`, `CanRepayDebtHere`, `RepayDebt`, BeginPlay 등록·EndPlay 해제, MainQuestManager include 제거. 직접 매매·의뢰 코드는 그대로.
- `MainQuestNPC.h/.cpp`: `IsDebtCreditor`/`CanRepayDebt`/`GetDebtRemaining`/`GetDebtTotal`(BlueprintPure), `RepayDebt(Amount, OutPaid, FailReason)`(BlueprintCallable, 항구 조건 없음, 상호작용이 관문, 재진입 차단), `OnDebtRepaymentRequested`(BlueprintImplementableEvent). `OnInteract`: 채권자·상환 단계·대사 비활성이면 이벤트만 호출하고 대화 위임은 생략.
- BP 설정: BP_MainQuestNPC 인스턴스의 `MainQuestNPCID`를 매니저 `CreditorNPCID`(기본 `Rescuer`)와 같게 지정. 상환 UI는 `OnDebtRepaymentRequested` 이벤트에서 열고 버튼에서 같은 NPC의 `RepayDebt`를 호출, 표시는 `GetDebtRemaining/GetDebtTotal/CanRepayDebt`. 헤더 변경 → 에디터 종료 후 전체 빌드 필요.
- 검수 근거: gpt-6-astra xhigh 구현, Claude가 diff를 직접 확인. AI 빌드/UHT/PIE 없음.

## 2026-11-07 — 상인 직접 매매·구조 상인 빚 상환 C++ (코드 완료, 사용자 빌드·BP 대기)

- 오케스트레이터 세션 전달 지시로 `MerchantNPC.h/.cpp`만 수정(둘 다 쓰기 가능 확인). AI 빌드/UHT/PIE 없음, 정적 검토만.
- 직접 매매(의뢰와 별개): `CanTradeNow(FailReason)`, `GetBuyPrice/GetSellPrice(ItemID)`, `GetMaxBuyAmount/GetMaxSellAmount(ItemID)` (BlueprintPure), `BuyFromMerchant/SellToMerchant(ItemID, Amount, OutTotalPrice, FailReason)` (BlueprintCallable), `OnStockChanged(Merchant)` (BlueprintAssignable, RecordPersistentStock마다 발생 = 거래·재입고·의뢰 제출·초기 등록).
- 가격: 구매가 = max(1, round(BasePrice × (BuyPriceMaxMultiplier 1.4 − BuyPriceStockDiscount 0.4 × 재고/MaxStock))), 판매가 = max(1, floor(구매가 × SellPriceRatio 0.6)). 세 계수는 EditAnywhere(BP 기본값·인스턴스에서 조정). 상인 골드 무제한.
- 규칙: 이 상인 항구 입항 중·재고 복원 완료·다른 거래/제출 처리 중 아님. 취급 품목(ItemStock에 키 있음)만, gold 판매 불가, 수락된 처분(Sell) 의뢰 수량은 직접 구매 불가, 판매는 MaxStock 여유까지. 거래 한 건 = BeginProgressUpdate~EndProgressUpdate 한 번 저장 + RecordPersistentStock. 로그 `[MerchantTrade] Buy/Sell`.
- 구조 상인: `bIsRescueCreditor`(EditAnywhere, 레벨 인스턴스에서 체크). BeginPlay에서 MainQuestManager에 등록, 둘 이상이면 `[MainQuest] Multiple rescue creditors` 경고 후 먼저 등록된 상인 유지. EndPlay 해제.
- 빚 상환: `CanRepayDebtHere()`(BlueprintPure, 메뉴 "빚 갚기" 버튼 표시용), `RepayDebt(Amount, OutPaid, FailReason)` — Amount<=0이면 가진 만큼, 남은 빚·보유 골드로 제한, 한 번 저장. 로그 `[MainQuest] Debt repaid`.
- 다음 사용자 단계: 전체 빌드 → WBP_MerchantMenu(의뢰/거래/빚 갚기/X) → WBP_Trade1 → 구조 상인 배치·체크 → PIE. 설계: 공유 노트 merchant-trade-design-2026-11-07.md.

## 2026-11-05 — MainQuestNPC를 메인 퀘스트 관리자에 위임 (코드 완료, 빌드·BP 대기)

- `AMainQuestNPC::MainQuestNPCID`(EditAnywhere) 추가. 레벨 인스턴스에 King/GuildMaster를 지정해야 단계 표와 연결된다. 비어 있으면 BeginPlay 경고.
- `PlayDialogueSequence()`는 이제 `UMainQuestManager::HandleNPCInteraction(MainQuestNPCID)`만 호출한다. 조건 없는 단계 진행·UE_LOG 전용 대사 출력(이전 TODO)은 제거. 대사 표시는 매니저 OnMainDialogueLine을 구독하는 플레이어 쪽 위젯 담당. BeginPlay의 현재 단계 JSON 선로드도 제거했다. `ScriptedLines`/`LoadDialogueFromJson`은 BP 호환용으로 남김.
- 대사 중 NPC 재상호작용은 현재 줄 재표시만 하고 넘기기는 대화창 버튼(AdvanceDialogue). 납품 보고 대상 NPC는 보유량 부족 시 OnMainQuestNotice로 안내.
- BP_MainQuestNPC의 DialogueWidgetClass는 비워 두는 것을 권장(선원 대사도 같은 전역 대화창을 쓰므로 NPC별 위젯과 중복 방지). 비우면 BaseNPC가 경고 로그만 남긴다.
- 상세는 [SystemManager 작업 노트](../SystemManager/_WorkLog.md) 2026-11-05 절.
- 근거: 코드 작성만. 사용자 빌드·BP 배치·PIE 미확인. 오늘 `MerchantNPC`·`BaseNPC`는 수정하지 않았다(상인 의뢰 완료 알림은 GI `TryCompleteQuest` 성공 경로의 `NotifyTradeQuestCompleted`).
- 효과음 조사(코드 변경 없음): 퀘스트 수락/제출 성공음은 C++ 없이 `WBP_QuestProposal1`의 `AcceptCurrentOffer`/`SubmitAcceptedQuest` 성공 분기에서 Play Sound 2D로 붙이는 안. UI 음원은 사용자가 확보해야 한다.

## 2026-10-26 — 프로젝트 코드의 한국어 줄 위 주석 정리 ✅ 완료 했음 (주석)

- 사용자가 엔진 코드를 제외하고 프로젝트 Public/Private 코드 전체에 한국어 설명을 요청했다. 옆 주석보다 보기 편하다는 요청에 따라 각 코드 줄 바로 위에 같은 들여쓰기로 작성했다. 기존에 충분한 한국어 설명이 있는 부분은 살렸다.
- 이 폴더에서는 대화 위젯 소유·정리, 방문별 상인 제안 상태와 명시적 수락·거절·제출, 재고 복원과 기록의 현행 소스를 읽고 선언·설정값·함수 호출·조건문·반환·중괄호의 역할을 설명했다. 코드 동작에 대한 과거 계획을 현재 구현으로 가정하지 않았다.
- 전체 검사: Public/Private의 .h/.cpp 50개, 코드 5,616줄에서 한국어 위 주석 누락 0, 옆 주석 잔여 0. 설명 추가 직전 원본과 주석/공백을 제외한 C++ 토큰 및 모든 문자열·문자 리터럴이 동일하며 파일별 UTF-8 BOM 유무도 보존됐다. 주석 위치 이동으로 소스 줄 번호는 변경됐다.
- 통 절차 생성·랜덤 보상은 같은 날짜 Items 작업에 포함된 별도의 기능 변경이다. 이번 전체 주석 정리는 그 구현 이후의 원본을 기준으로 검사했으며 다른 폴더의 실행 로직·데이터·로그·프롬프트·에셋 경로를 바꾸지 않았다. 엔진 소스·맵·블루프린트 에셋·Build.cs는 수정하지 않았다.
- Unreal 빌드/UHT/에디터/PIE는 실행하지 않았다. 새 통 생성기까지 포함한 전체 빌드와 별도 Water 시험 맵의 생성·회수는 사용자 확인 대기다. 이전 기능의 미완료 시험도 그대로 남는다.
- 최신 통 구현과 시험 절차: [Items 작업 노트](../Items/_WorkLog.md). 중앙 CLAUDE.md/AI_HANDOFF.md는 읽기 전용이므로 이번 기록은 수정 가능한 폴더별 노트에 남겼다.

## 파일 구성
- `BaseNPC.cpp` / `.h` — `ACharacter` + `IInteractable`, 대화 위젯 생성/소유, 표시 전 `OnDialogueWidgetCreated` BP 이벤트, 중복 창 방지 및 EndPlay 정리
- `MerchantNPC.cpp` / `.h` — 상인. `HomePortID` 입항 구독, 방문별 제안 보관, 명시적 수락/거절/제출, 인벤토리 스냅샷, 재고 리필, MerchantID별 재고/재입고 날짜 복원·기록. 재대화는 조회이며 거래하지 않음
- `MainQuestNPC.cpp` / `.h` — 메인 퀘스트 NPC. JSON 대사 로드/순차 재생
- `QuestGiver.cpp` / `.h` — 인터페이스 (`GetCurrentQuest`는 BP 호출 가능, `RequestNewQuest`는 기존 이벤트 유지). cpp는 비어 있음, 정상

## 2026-10-04 — Fetch 제출 후 상인 재고·플레이어 상태 재실행 보존 ✅ 통과 (사용자 로그의 해당 경로)

- 사용자 제공 로그: 구형 저장 로드에서 No stock records 안내 후 플레이어 Wheat 166/gold 272/ActiveQuests 0, 상인 Day 0/Cloth 2/Wheat 3으로 저장. 수락 후 ActiveQuests 1.
- Wheat 17 납품/gold 136 수령, 상인 Wheat 20으로 갱신. 저장 결과는 플레이어 Wheat 149/gold 408/ActiveQuests 0, 상인 Day 0/Cloth 2/Wheat 20.
- 실행 종료 및 새 초기화 → Load Kingdom/PortRestore Restored → Saved에서 플레이어 Wheat 149/gold 408/ActiveQuests 0와 상인 Day 0/Cloth 2/Wheat 20이 그대로 유지된다. 기존 저장 안내 경고도 두 번째 실행에는 나오지 않는다.
- 후속 생성 응답의 target_item_id=Cloth, target_amount=4 확인. 초기 Wheat 17 반복에서 벗어나 복원된 재고에 따라 다음 품목·요구 수량이 바뀐 사례. 제출 후 플레이어/상인 상태 공동 저장·이어하기 보존 및 구형 파일 첫 이행 경로 통과.
- 마지막 ActiveQuests 1은 새 제안 이후 기록됐다. 퀘스트 ID/천 보상액/천 제출 결과는 제공되지 않았다. 천 수락 여부는 사용자의 조작 확인과 함께 판단하며 밀 퀘스트 중복 복원으로 단정하지 않는다.
- 검증 한계: 같은 Day 0 재실행에서 추가 리필/초기화가 없었음은 확인. 날짜 증가/미로드 기간 재입고, Sell, 새 게임, 쓰기 실패/재시도, 중복 제출, 패키지 시험은 별도 대기. 빌드 로그/빌드 ID·정확한 실행 환경은 제공되지 않았고 AI 빌드/UHT/PIE는 없다.
- 다음 시험: 천 4개 요구 UI의 보상액 확인 → 천 제출 → 아이템 차감/표시 보상 지급/상인 천 증가 확인 → 재실행 보존 확인. 이후 Sell·날짜 리필 경로로 확장.
- 기존 문서 4개에 실행 증거만 추가. 함께 볼 것: ../SystemManager/_WorkLog.md. 아래 코드 구현 당시의 대기 표기는 과거 이력이다.

## 2026-10-04 — 상인 재고 재실행 보존 ✅ 완료 했음 (코드), 사용자 빌드·PIE 대기

- 최신 실행 로그에서 플레이어 제출 결과 Wheat 183/gold 136 및 166/gold 272가 각각 재실행 후 보존되는 반면, 상인 재고는 제출마다 Wheat 20으로 끝나고 재시작 후 Wheat 17/136골드 제안이 반복됐다. 기존 저장 스키마에 상인 재고가 빠진 것이 원인.
- InitializePersistentStock: BeginPlay의 초기 설정 뒤 GI 캐시에서 MerchantID별 재고/LastRestockDay 복원. 고유 ID 검사 후 초기화하며 실패한 상인은 포트 바인딩/제안을 막는다. 저장 기록이 없는 상인은 배치 초기값/현재 날짜를 등록한다. 이미 저장된 상인은 제안 요청 전에 복원된다.
- RecordPersistentStock: 초기화, 일일 리필, SubmitAcceptedQuest의 재고 계산 뒤 GI에 기록. 제출은 기존 중첩 저장 보류 범위 내부에서 기록하고 이후 완료 UI를 알린다. 거래 중 동기 알림이 NPC를 파괴해도 최종 재고 기록을 시도하며 GI는 종료 월드 저장을 차단한다.
- HandleGameDayChanged는 NewDay > LastRestockDay일 때만 차이만큼 기존 RefillOnArrival을 적용하고 날짜/재고를 함께 기록. 같은 날 재로드로 리필이 중복되지 않으며 미로드 기간의 게임 날짜를 따라잡는다. GI 캐시가 미로드 상인도 보존한다.
- 진단 로그: [MerchantStock] Initialized/Restored Merchant=... Day=... Stock=[...], 저장 성공에는 GI의 [MerchantStock] Saved. 고유 MerchantID는 에디터 Actor 이름/VisitSerial 대신 지속 키로 사용한다.
- 반복값 설명: DecideQuestParameters의 Fetch 수량은 MaxStock/2 - 재고, CalculateReward는 수량 × BasePrice × 배수(현재 1). 현재 밀은 20-3=17, 17×8=136. 공식/LLM/난수 정책은 미변경. Wheat=20/MaxStock=40이 복원되면 같은 날 해당 밀은 Fetch 부족 품목이 아니므로 다른 품목 또는 NoOffer로 갈 수 있다.
- 구형 저장에는 과거 상인 재고가 없으므로 첫 이행 시 초기값부터 기록한다. 기존 Accepted 조건은 유지하고, 복원된 재고는 다음 새 제안에 반영한다. 방문·Declined/Completed·미수락 제안 캐시는 여전히 런타임 전용이며 재실행 시 그대로 복원하는 변경은 아니다.
- 상인 Inventory는 기존 BlueprintReadWrite 속성을 유지한다. 향후 BP에서 직접 대입하거나 다른 거래 경로를 추가할 때 GI.RecordMerchantStock 호출을 함께 구현해야 한다. 현재 C++의 초기화/리필/제출 변경 경로는 연결됨.
- 정적 확인 완료, AI 빌드/UHT/PIE 없음. 사용자 전체 빌드 후 Fetch 제출/저장/재실행 재고 일치, Sell, 날짜 리필/중복 없음, 새 게임, 구형 저장 이행, 부족/중복 제출 회귀 확인 필요. BP 제출 노드/위젯 에셋 수정 없음.
- 같이 볼 것: ../SystemManager/_WorkLog.md, Public/SystemManager/SaveGameStarizon.h. 아래 과거 절의 상인 저장 미구현 표기는 해당 시점 이력이다.

## 2026-10-04 — 퀘스트 제출 종료 후 인벤토리 자동 저장 묶음 처리 ✅ 완료 했음 (코드), 사용자 빌드·PIE 대기

- 사용자 승인 범위: 인벤토리 변경 자동 저장을 추가하면서 거래 중간 상태는 저장하지 않는다. GI가 기존 OnInventoryChanged를 구독하며 자세한 상태/실패/로드 보호는 ../SystemManager/_WorkLog.md 같은 날짜 절 참조.
- MerchantNPC.SubmitAcceptedQuest에서 검증을 통과한 뒤 GI.BeginProgressUpdate, ON_SCOPE_EXIT의 EndProgressUpdate를 사용한다. GI.TryCompleteQuest의 내부 범위와 중첩되어, 내부 SaveToSlot 요청은 아이템/골드/경험치/퀘스트 제거뿐 아니라 NPC 재고/OfferState/알림 처리가 끝난 뒤 한 번 실행된다.
- 조달/처분 방향·수량/보상/재고 계산 및 기존 SubmitAcceptedQuest 반환 계약은 유지한다. 반환 true는 게임 내 거래 성공이며 디스크 저장 성공을 의미하지 않는다. 쓰기 실패는 GI dirty/오류/OnProgressSaveFailed로 별도 남고 재시도할 수 있다.
- 상인 재고를 저장 파일에 추가한 것은 아니다. 저장 포맷 확장은 후속 작업이며 재고 계산 시점까지 기다리는 범위만 추가했다.
- 기존 bQuestSubmissionInProgress 방어 유지, GI 직접 완료 재진입도 별도로 차단. 실패/성공 return 모두 scope guard로 저장 보류가 해제된다.
- 사용자 시험: 성공 제출 후 Saved 1회와 최종 수량/골드/ActiveQuests 비교, 재실행 복원·중복 클릭·부족 실패 회귀. AI는 정적 검토만 했으며 전체 빌드/PIE는 사용자 담당.
- 기존 MerchantNPC.cpp만 수정(헤더/에셋 불변). 새 파일/체크아웃/속성 변경 없음.

## 2026-09-30 — 이어하기 복귀 전 상인 방문 차단 ✅ 완료 했음 (코드), 사용자 빌드·PIE 대기

- 마지막 항구로 캐릭터/배를 복귀시키는 작업에 맞춰 MerchantNPC.cpp 두 경로만 변경했다. GetGameInstance의 IsPortRestorePending이 true일 때 HasShipInHomePort는 false, HandlePortEntered는 방문 집합 변경 전에 반환한다.
- 이유: BindHomePort는 PortArea 입항 이벤트 구독 외에도 현재 ArrivalArea의 배 겹침을 직접 조회한다. PortArea의 입항 이벤트만 막으면 이 초기 조회가 기본 배치 항구의 방문/LLM 요청을 먼저 시작할 수 있었다.
- GI의 복귀 성공 후 PortArea가 겹침을 다시 검사하여 실제 복귀 항구의 방문이 시작된다. 로드한 Accepted 퀘스트 조회·명시적 수락/거절/제출 정책은 유지했다. 복귀 실패 중에는 방문/선택/제출 검사와 자동 저장 보류를 유지한다.
- 복귀 코드와 지점 배치/오류 처리/시험 순서는 [SystemManager/_WorkLog.md](../SystemManager/_WorkLog.md)의 2026-09-30 마지막 항구 복귀 절 참조. 초기 배 위치에서 잘못된 제안 요청이 생기지 않는지와 실제 항구 방문이 한 번 등록되는지는 사용자 PIE 검증 대기다.
- 기존 소스/문서만 수정했다. 새 BP/에셋, 직접 Perforce 체크아웃/읽기 전용 해제, AI 빌드·UHT·PIE는 수행하지 않았다. 과거 Fetch 부족 안내는 사용자 확인됐으며 아래 당시 미검증 기록과 구분한다.

## 2026-09-25 — 제출 버튼용 완료 API 및 BP 연결, 완료 후 재대화 문구 사용자 확인

### 후속 사용자 확인
- SubmitButton의 새 API 호출, 성공 RefreshDialogue 및 실패 RefreshDialogue → FailReason 표시를 사용자 그래프에서 확인했다.
- 완료 문구가 아닌 퀘스트 없음 문구가 뜨던 원인은 Completed 검사 Branch의 실행선이 가운데 Proposed 경로에 붙어 있던 배선이었다. 맨 아래 빈 퀘스트 경로의 SubmitButton 숨김 뒤로 옮긴 화면을 확인했다.
- 사용자가 “완료하고 말을 걸면 완료 문구가 유지되”라고 확인했다. 같은 입항 중 완료 후 재대화 UI 상태 유지까지 확인한다.
- 후속 사용자 PIE 로그: Kingdom/Visit=1, Quest=테스트 상인01_926480, Fetch Wheat 17개/gold 136개. 빈 인벤토리에 디버그로 Wheat 17개 추가 후 제출했고, 최종 인벤토리는 gold 136개만 남았다. Q04의 충분한 물품 제출 시 플레이어 Wheat 17→0/gold 0→136을 확인했다. 상인 재고는 Fetch+로 최종 Wheat 20이지만 거래 전 값은 미출력이다.
- 마지막 Wheat 17개는 두 번째 Debug_AddItem 결과이며 그 뒤 추가 제출 로그 없이 종료했다. 부족 조건 실패, 중복 제출, Sell, 상인 재고의 정확한 전후 차이, 출항·재입항 및 저장 복원은 남는다. 디버그 지급은 Q01 일반 플레이 물품 확보 근거가 아니다.
- 같은 로그에서 모델 로딩 503 → 재시도 1회 → 템플릿 제안 생성 및 커서/입력 캡처 모드 복귀를 확인했다. 모든 비동기 실패, GPU/속도 정책, 실제 이동·카메라 조작, 디스크 저장 성공까지 뜻하지 않는다. 상세 재현/검증 경계는 Blueprint_WorkLog 최신 PIE 항목에 기록했다.
- 새 함수 노드 노출과 BP 배선은 확인됐지만 전체 빌드 절차/성공 로그는 제공되지 않았다. 이번 후속 기록 갱신은 기존 문서 네 개만 수정하며 C++/에셋 및 AI 빌드·PIE는 변경/실행하지 않는다.

### 변경 이유와 범위
- 사용자 요청: 조건을 갖추고 재대화하면 자동 완료되어 상태 안내가 섞이는 흐름을 제출 버튼 방식으로 전환. 처음 확인한 대상 파일은 읽기 전용이었고 사용자가 Perforce 쓰기를 허용한 뒤 다시 확인하고 수정했다. 직접 체크아웃/속성 해제는 하지 않았다.
- 코드 변경은 `MerchantNPC.h/.cpp` 기존 두 파일이다. 기존 NPC/Blueprint 작업 노트와 CLAUDE/AI_HANDOFF에 최신 상태를 기록했다. 새 게임 파일·에셋은 만들지 않았다.
- `RequestNewQuest_Implementation`은 GI에 Accepted가 있으면 OfferState를 Accepted로 맞추고 반환한다. 상호작용·재대화에서 `CheckQuestExpiry`를 호출하지 않는다.
- `SubmitAcceptedQuest(ExpectedQuestID, ExpectedVisitSerial, CompletedQuest, FailReason)`를 BlueprintCallable로 추가했다. bool Return Value, 성공 시 완료 구조체, 실패 시 이유 문자열을 반환한다. 출력은 매번 초기화한다.
- 실제 입항·상인 종료 여부·화면 방문 번호·표시 QuestID를 검사한다. GI가 완료 대상으로 선택하는 첫 번째 Accepted 퀘스트의 상인/ID와 동일한지 확인한 뒤에만 거래한다. 오래된 화면/출항 후 제출/완료 뒤 재제출은 실패로 반환한다.
- `bQuestSubmissionInProgress`로 인벤토리/레벨 알림 중 같은 상인 제출 함수에 재진입하는 것을 막는다. 일반 연속 클릭도 첫 성공 후 GI의 Accepted가 제거되므로 두 번째 제출이 실패한다. 전체 GI 함수의 모든 외부 호출을 잠근 것은 아니다.
- 실제 거래·경험치·ActiveQuests 제거·저장 요청은 기존 `GI->TryCompleteQuest`를 재사용한다. Fetch는 플레이어 물품 감소/골드 증가 및 상인 재고 증가(MaxStock 상한), Sell은 플레이어 골드 감소/물품 증가 및 상인 재고 감소(0 하한)를 유지한다.
- 완료 구조체를 반환하고 기존 `OnOfferChanged`로 Completed 상태를 알린다. 거래 중 동기 알림으로 방문이 종료/변경됐다면 그 새 방문 상태를 Completed로 덮어쓰지 않는다. 실패는 기존 퀘스트를 유지하며 상태 변경 방송 대신 반환된 FailReason을 UI가 표시한다.
- `CheckQuestExpiry`의 기존 BlueprintCallable 시그니처는 명시적 구 호출 호환용으로 남기고 새 제출 함수를 호출하게 했다. 신규 BP는 이 함수를 사용하지 않는다. 재대화 코드에 자동 호출은 없다. 시간 만료 기능은 추가하지 않았다.
- 성공 로그는 `[MerchantOffer] Submitted ...; transaction completed.`, 부족 조건은 `Submit failed ... Reason=...`, 오래된 화면은 `Submit rejected ...`이다. GI 거래 로그와 상인 재고 갱신 로그도 유지된다.

### Blueprint 후속 연결
- 자세한 핀·가시성·완료 화면은 [Blueprint_WorkLog.md](Blueprint_WorkLog.md)의 2026-09-25 항목을 따른다.
- `SubmitButton`은 Accepted에서만 Visible. Proposed와 빈 Quest에서는 Collapsed. 입력은 기존 DisplayedQuestID / DisplayedVisitSerial이며 클릭할 때 새 ID로 덮어쓰지 않는다.
- `OnClicked → IsValid(MerchantRef) → SubmitAcceptedQuest → Branch(Return Value)`. True는 RefreshDialogue, False는 RefreshDialogue 다음 QuestDescription.SetText(FailReason → ToText(String)). 조회 후에 오류를 표시해야 대사로 덮이지 않는다.
- 완료 뒤 GetCurrentQuest는 빈 구조체가 된다. Quest ID 없음 경로에서 QuestDetails를 비우고 모든 거래 버튼을 숨긴 다음 MerchantRef.OfferState=Completed이면 QuestDescription에 완료 문구를 쓴다. X는 유지한다.

### 검증 경계 / 사용자 확인 순서
- 정적 검토 완료: 재대화의 완료 호출 제거, 제출 검증 순서·반환값·재고 증감·기존 GI 호출 경로를 확인했다. 수정 전 SHA-256 기준 모듈의 h/cpp/cs/md 139개 중 위 코드 2개·문서 4개만 변경됐으며 나머지 133개는 동일하다. 해당 범위의 추가/삭제 및 읽기 전용 속성 변경은 없다.
- 파일 검사 완료: 수정 파일 6개에서 새 공백 오류가 없으며 CRLF와 기존 UTF-8 BOM 유무(소스 2개만 BOM)를 보존했다. 이는 정적·파일 검사이며 UHT/컴파일/런타임 검증을 대신하지 않는다.
- **Unreal 빌드·UHT·PIE는 AI가 실행하지 않는다.** UFUNCTION 추가이므로 사용자가 에디터 저장·종료 → Development Editor/Win64 전체 빌드 → 재실행 후 새 노드를 생성해야 한다.
- [ ] 요구량을 가진 상태에서 말만 걸기: 물품/골드/상인 재고가 그대로이고 제출 버튼만 표시되는지 확인.
- [x] 충분한 물품으로 Fetch 제출: 사용자 PIE 로그에서 Wheat 17→0, gold 0→136 확인. 상인 재고 거래 후 20, 거래 전 값 미출력.
- [ ] Fetch 부족 → 실패 이유 + Accepted 유지 → 물품 보충 → 제출 성공 → 골드/재고 정확히 한 번 반영.
- [ ] Sell 부족 골드/충분한 골드: 비용 차감·물품 지급·상인 재고 감소 확인.
- [ ] 완료 후 재클릭·오래된 ID·출항/재입항 이전 화면은 거래하지 않는지 확인.
- [x] 완료 후 재대화에서도 완료 문구 유지 — 2026-09-25 사용자 확인.
- [ ] 완료 시 예/아니오/제출 숨김·X 유지·닫기 후 조작 복귀 전체 확인. 디스크 저장/재실행 복원은 별도 확인.
- 사용자 9월 25일 그래프에서 완료 분기의 실행선 수정과 QuestDescription Target을 확인했고, 완료 후 재대화 문구 유지 보고를 받았다. 후속 로그로 Fetch 플레이어 물품/골드 변화까지 추가 확인했으며 부족 조건·Sell·반복 제출 검증으로 확대하지 않는다.

---

## 2026-09-24 — Blueprint 연결 결과와 다음 세션 인수인계 🟡 일부 로그 확인, UI 후속 남음

- 사용자 요청으로 [Blueprint_WorkLog.md](Blueprint_WorkLog.md)를 생성했다. `BP_MerchantTestNPC`와 `WBP_QuestProposal1`의 실제 스크린샷 배선, 지역/멤버 변수, 실행 순서, 로그와 미확인 범위를 별도 기록한다. [AI_HANDOFF.md](../../AI_HANDOFF.md), [CLAUDE.md](../../CLAUDE.md)도 최신 상태로 갱신했다.
- 사용자 PIE에서 대화창과 예/아니오 표시 확인. Construct의 OnOfferChanged 바인딩과 RefreshDialogue, 커서/닫기, 표시 ID·방문 번호를 넘기는 AcceptCurrentOffer/RejectCurrentOffer 배선 확인.
- 사용자 로그로 `Ready → Declined → Declined → Accepted` 확인. 이후 stale/unavailable 경고는 사용자가 이미 수락한 퀘스트를 의도적으로 다시 수락한 결과다. 자동 이벤트 중복 버그로 단정하지 않는다. save requested까지만 확인했으며 디스크 저장/재시작 복원은 별도 검증이다.
- 정상 LLM 및 503 이후 템플릿 경로의 Ready 로그에 품목/수량/골드 표시 확인. 아래 상세 로그 복구 항목의 PIE 대기는 이 범위에서 후속 확인됐다. 모델 준비 완료 대기 기능은 구현하지 않았다.
- 마지막 스크린샷: RefreshDialogue의 `Set DisplayedVisitSerial → UpdateQuestDetails → QuestDescription.SetText` 연결. UpdateQuestDetails의 조달형 문구 배선은 확인했으나 전체 입력 원점·처분형·빈 데이터 초기화·최종 화면 값 일치는 미확인.
- **사용자가 내일로 미룬 것**: 이미 수락 안내(`QuestState=Accepted`, BP 표시 `수락됨,잠금`), 예/아니오 숨김, X(CloseButton) 추가 및 포커스 변경. 안내만 했으며 완료 처리하지 않는다.
- 구독 해제, 닫기 후 입력 복귀, 최신 UI를 통한 완료/재고·저장 복원도 검증 대기. 이번 정리는 Markdown만 변경했으며 C++/에셋 변경이나 AI Unreal 빌드·PIE는 없다.
- 아래 같은 날짜의 C++ 항목은 해당 변경 직후 상태를 보존한 이력이다. 후속 BP/런타임 진척은 이 항목과 Blueprint_WorkLog를 우선한다.

---

## 2026-09-24 — 대화 위젯에 상인 참조를 전달하는 연결 ✅ 완료 했음 (C++), 사용자 빌드·BP 연결·PIE 대기

### 현재 확인과 변경
- 사용자 스크린샷: `BP_MerchantTestNPC` Event Graph에는 연결된 실행 로직이 없고 `DialogueWidgetClass=WBP_QuestProposal1`. 사용자가 원본 보호용 복사본임을 확인했으므로 앞으로 복사본을 연결 대상으로 사용한다. 사용자는 복사본의 기존 Event Graph 노드와 옛 변수 제거를 완료했다고 보고했다. 신규 참조 변수 생성 완료 여부는 아직 확인하지 않았다.
- 기존 위젯 그래프는 GI `ActiveQuests` 개수 증가와 마지막 항목에 의존했다. 현재의 수락 전 제안 캐시와 맞지 않으며, 화면에는 Bad cast 오류/타이머 Event 핀 미연결/수락 버튼의 닫기만 연결된 경로가 보였다. Designer 배경·텍스트·버튼은 유지한다.
- 기존 파일 네 개의 쓰기 가능 상태를 확인하고 `BaseNPC.h`, `BaseNPC.cpp`, `QuestGiver.h`, 이 노트만 수정. 새 파일/에셋은 생성하지 않았다.
- `ABaseNPC::OnDialogueWidgetCreated(UUserWidget*)`를 BlueprintImplementableEvent로 추가. 로컬 PlayerController를 Owning Player로 위젯 생성 → BP 이벤트 → AddToViewport 순서다. 상인 BP에서 생성된 위젯에 Self를 전달할 수 있게 했으며 C++가 BP 에셋 이름/변수 이름에 의존하지 않는다. BP 이벤트 미구현이면 기존 위젯 표시 동작을 유지한다.
- `ActiveDialogueWidget`을 Transient UObject 참조로 보관. 같은 NPC의 위젯이 이미 viewport에 있으면 다시 생성하지 않고, 닫힌 뒤 다시 상호작용하면 새 인스턴스를 만든다. NPC EndPlay에서 창을 제거하고 참조를 비운다. 다른 NPC 간 전역 창 관리나 입력 모드 자동 변경은 이번 범위에 포함하지 않았다.
- `IQuestGiver::GetCurrentQuest`에 BlueprintCallable을 추가했다. UI는 현재 상인의 캐시/수락된 퀘스트를 조회할 수 있다. `RequestNewQuest`는 기존 완료 시도 의미가 있으므로 화면 새로고침용 호출을 추가하지 않는다. 상인 거래/LLM/수락·거절 구현은 이번에 수정하지 않았다.

### 사용자가 이어서 연결할 순서
1. UFUNCTION/UPROPERTY 변경이므로 에디터 저장·종료 후 Development Editor / Win64 전체 빌드, 에디터 재실행. AI는 빌드/에디터 종료를 실행하지 않는다.
2. `WBP_QuestProposal1`에 `MerchantRef`(MerchantNPC Object Reference, Private 해제), `DisplayedQuestID`(Name), `DisplayedVisitSerial`(Integer)를 준비. 기존 Designer 변수는 유지한다. 위젯 Compile 후 상인 BP에서 변수 Set 노드를 만든다.
3. `BP_MerchantTestNPC`: `Event On Dialogue Widget Created` → `Cast To WBP_QuestProposal1`(Object=이벤트 Dialogue Widget 핀) → `Set MerchantRef`(Target=Cast 결과, 값=Self). 별도 Create Widget/AddToViewport/OnInteract 재정의는 필요 없다.
4. 첫 연결 확인: 위젯 Event Construct → Is Valid(MerchantRef) → Print String(MerchantID). 유효 경로에서 현재 상인의 ID가 나오는지 확인. C++ 생성 이벤트에서 참조를 전달하고 widget Construct에서 읽도록 한다.
5. 이어서 Construct에서 해당 상인의 OnOfferChanged에 바인딩하고 즉시 RefreshOffer. RefreshOffer는 현재 OfferState를 분기하고 GetCurrentQuest로 읽어 대사/품목/수량/골드를 표시한다. Loading/Inactive/NoOffer/Failed/Completed 상태에는 빈 퀘스트를 제안처럼 표시하지 않는다. Ready/Declined 상태를 표시할 때 QuestID와 VisitSerial을 함께 저장한다. Accepted는 현재 수락 상태를 표시한다.
6. 수락/거절 버튼은 저장한 QuestID와 VisitSerial로 MerchantRef.AcceptCurrentOffer/RejectCurrentOffer 호출. true이면 닫고 false이면 최신 상태를 다시 표시한다. 준비 중에도 닫을 수 있는 경로는 별도로 마련한다. GameInstance.AcceptQuest 직접 호출이나 UI 조회 시 RequestNewQuest 호출은 사용하지 않는다.
7. widget Destruct에서 자신이 등록한 OnOfferChanged 이벤트만 해제한다. 버튼 입력을 위한 입력 모드/커서 및 닫을 때 복원도 위젯에서 연결해야 한다. UI 에셋은 AI가 수정하지 않았다.

### 검증과 구분
- 현재 코드에서 위젯 생성 지점과 MerchantNPC/MainQuestNPC의 부모 호출을 확인하고 생성 이벤트가 AddToViewport보다 앞에 있는지 검토했다. Getter의 기존 가드/수락/거래 동작은 유지한다. 수정 파일 네 개는 기존 UTF-8 BOM 유무(헤더/소스 있음, 작업 노트 없음)를 유지했으며 CRLF로 통일하고 단독 LF/CR이 없음을 확인했다.
- **Unreal 빌드·UHT·PIE 미실시.** 신규 이벤트 노출, BP Compile, 실제 상인 참조 전달, 중복 창 방지/닫기·재열기/EndPlay 정리는 사용자 빌드 후 확인해야 한다.
- 이전 사용자 제공 PIE 로그로 Visit=1의 모델 Loading model / 503 폴백과 재입항 Visit=2의 실제 LLM 응답, 두 경로 모두 밀 x17 / 보상 골드 136의 Ready 로그를 확인했다. 이는 기존 제안 생성·상세 로그의 사용자 런타임 근거이며 이번 위젯 연결이나 수락/거절 UI 완료를 의미하지 않는다.

---

## 2026-09-24 — 제안 요구·보상 상세 로그 복구 ✅ 완료 했음 (코드), 빌드·PIE 검증 대기

- 사용자 제공 로그에서 `Bound → Visit started → Request → Ready` 및 `BP_MerchantTestNPC` 대상 상호작용/`ZoomToNPC` 호출 확인. 모델은 `Loading model / 503`으로 두 번 실패했고 템플릿 폴백을 사용했다. 실제 대화창 표시와 수락/거절 동작은 이 로그로 확인되지 않는다.
- 회귀 원인: 자동 수락을 제안 캐시로 분리하면서 기존 로그의 품목·수량·보상/비용이 `Ready` 로그에서 빠졌다. 폴백의 `FQuestData.TargetItemID`, `TargetAmount`, `RewardItems = CalculateReward(...)` 생성 자체는 유지되고 있었다.
- `HandleOfferResponse`의 공통 `Ready` 로그에 퀘스트 종류, 품목 표시명/ID, 수량, gold 합계를 복구했다. Fetch는 `요구=품목 x수량 / 보상 골드`, Sell은 `지급=품목 x수량 / 비용 골드`로 플레이어 관점을 명시한다. 정상 LLM 문장과 템플릿 문장이 같은 출력 경로를 사용한다.
- 수정 범위: `Private/NPC/MerchantNPC.cpp`와 이 작업 노트. 두 파일의 쓰기 가능 상태를 확인했다. 제안/거래 데이터와 수락 로직, LLM 요청/재시도, UI 에셋은 수정하지 않았다.
- 검증: 원본 폴백의 수량·가격 생성 코드와 공통 응답 경로를 읽어 확인. 로그 서식/인수 및 Fetch/Sell 표시 방향을 정적으로 검토. AI 빌드·PIE는 미실시. 사용자가 빌드 후 `[MerchantOffer] Ready`에서 요구 또는 지급 품목/수량, 보상 또는 비용 골드를 확인해야 한다.
- 이 수정은 Output Log 상세 출력 복구다. UI에서 내용을 표시하려면 `GetCurrentQuest`의 필드를 위젯에 연결하는 기존 후속 작업이 필요하다.

---

## 2026-09-24 — 입항별 상인 제안과 수락/거절 분리 ✅ 완료 했음 (코드), 빌드·PIE 검증 대기

### 범위와 현재 동작
- 사용자 승인: 3주 베타의 다음 단계로 상인 소속 섬 연결, 입항 시 제안 준비, 자동 수락 제거, 방문별 제안 유지. 사용자가 `MerchantNPC.h`, `MerchantNPC.cpp`, 이 작업 노트를 Perforce 체크아웃한 것을 확인하고 세 파일만 수정했다. 새 게임 파일·에셋은 생성하지 않았다.
- `HomePortID`와 일치하는 `APortArea`의 `OnPortEntered` / `OnPortExited`를 구독한다. 레벨 시작 다음 틱에 연결하고 현재 오버랩을 읽어 처음부터 항구에 있던 배도 처리한다. `MerchantID` / `HomePortID` 미설정, 중복 상인 ID, 누락/중복 항구 ID는 로그 후 해당 연결을 중단한다.
- `APlayerShipPawn`의 입항으로 방문을 시작한다. 하선 시 Possess가 바뀌어도 배가 영역에 남으면 같은 방문이다. 배의 마지막 컴포넌트까지 나간 뒤 PortArea가 보낸 출항 이벤트로 제안을 해제한다. 여러 배가 등록되어 있으면 마지막 배가 떠날 때 종료한다. 배/항구/상인 EndPlay에서도 구독과 요청 상태를 정리한다.
- 입항 → `PrepareVisitOffer` → `Loading` → `Ready` 또는 `NoOffer`. 도착/응답만으로 퀘스트를 수락하거나 거래 완료하지 않는다. 이미 수락한 퀘스트가 있으면 생성하지 않고 `Accepted` 상태로 기존 퀘스트를 사용한다.
- `GetCurrentQuest`는 GI의 `Accepted` 퀘스트를 우선 반환한다. 없으면 현재 방문의 `Ready`/`Declined` 제안을 반환한다. 준비 중·제안 없음·출항 후에는 빈 구조체를 반환한다.
- `AcceptCurrentOffer(ExpectedQuestID, ExpectedVisitSerial)`만 GI에 퀘스트를 등록하고 저장을 요청한다. 화면에 표시한 ID와 방문 번호, 현재 입항 여부, 수락 이력까지 확인해 연타/과거 UI의 수락을 막는다. 반환값 `false`이면 수락되지 않았다.
- `RejectCurrentOffer`는 `Declined`로 바꾸고 같은 제안을 보관한다. 재대화/날짜 변경/거절로 제안을 다시 뽑지 않는다. 같은 방문에서는 다시 열어 같은 제안을 수락할 수 있다. 출항 후 재입항하면 미수락 제안만 새로 준비한다.
- 기존 `RequestNewQuest` 인터페이스는 호환을 유지한다. 수락한 퀘스트가 있으면 기존 `CheckQuestExpiry` 완료 시도. 없으면 방문 캐시를 사용한다. 거래 성공 후 `Completed`가 되어 같은 방문에서 새 제안을 반복 생성하지 않는다.
- Fetch 물건 차감/골드 보상, Sell 골드 차감/물건 지급은 기존 GI 경로다. 상인 재고의 Fetch 증가/Sell 감소와 일일 리필 코드는 유지했다. 수락한 퀘스트는 출항 때문에 삭제하지 않는다.
- 비동기 응답은 약한 상인 참조 + 요청 번호 + 방문 번호로 검증한다. 출항/타임아웃/EndPlay 뒤의 응답은 무시한다. `OfferRequestTimeoutSeconds` 기본 60초 후 `Failed`; 재입항하면 새로 요청한다. 이는 UI 대기를 끝내는 장치이며 HTTP 자체 취소는 하지 않는다. 기존 Llama API의 `false`는 재고상 제안 없음이고 HTTP/파싱 실패는 해당 서브시스템의 기존 재시도/문장 폴백 경로를 따른다.

### Blueprint 연결 인수인계 (에셋 작업 미실시)
1. UENUM/UPROPERTY/UFUNCTION을 추가했으므로 사용자가 에디터를 닫고 `Development Editor / Win64` 전체 빌드 후 다시 연다. 이번 변경은 Live Coding만으로 검증하지 않는다.
2. 왕국 상인 예: `MerchantID=Kingdom_Merchant_01`, `HomePortID=Kingdom`. 다른 섬 예: `MerchantID=Island1_Merchant_01`, `HomePortID=Island1`. MerchantID는 상인마다 고유하고 HomePortID는 배치한 PortArea와 동일해야 한다. 기존에 저장한 퀘스트가 있으면 그 상인의 기존 MerchantID를 유지한다.
3. 상호작용한 **상인 인스턴스 참조**를 위젯에 전달한다. 현재 `ABaseNPC::ZoomToNPC`는 위젯만 만들며 참조 전달/버튼 바인딩을 하지 않는다. 기존 Blueprint 그래프는 확인/수정하지 않았다. UI에서 GI의 `AcceptQuest`를 직접 호출하는 경로가 있다면 제거하고 새 상인 함수를 사용해야 한다.
4. 위젯을 열 때 `OnOfferChanged` 바인딩 후 `OfferState`와 `GetCurrentQuest`를 즉시 읽는다. 입항 때 이미 생성이 끝났을 수 있으므로 이벤트만 기다리지 않는다. UI 재표시용으로 `RequestNewQuest`를 호출하지 않는다. 수락된 퀘스트의 거래 완료를 시도하는 함수이기도 하다.
5. `Loading`: 준비 중 / `Ready`·`Declined`: 제안과 수락·거절 버튼 / `NoOffer`: 제안 없음 / `Accepted`: 수락한 퀘스트 / `Completed`: 완료 / `Failed`: 생성 대기 종료 / `Inactive`: 입항 중 아님. 버튼에는 화면을 채울 때 보관한 QuestID와 VisitSerial을 넘긴다. 클릭 때 새 ID를 읽어 예전 화면의 선택을 다른 제안에 적용하지 않는다. UI 종료 시 델리게이트 구독을 해제한다.

### 검증 및 남은 범위
- 코드 점검: 제안 응답과 입항 경로에 자동 수락/완료가 없는지, 요청/방문 번호 확인보다 먼저 새 요청 상태를 해제하지 않는지, 수락 전에 중복 수락을 막는지 확인했다. 수정 전 사본과 비교해 인벤토리 스냅샷/일일 리필 함수 및 Fetch/Sell 재고 계산 블록의 동일성을 확인했다. 선언/정의 24개, 수락 호출 위치, 응답 가드 순서의 정적 검사 통과. 세 파일의 UTF-8 BOM 유무를 유지하고 CRLF로 통일했다. `git diff --no-index --check`에서 공백 오류 진단 없음(변경 존재로 종료 코드 1; 원본 작업 노트에는 LF→CRLF 안내만 있음).
- **AI는 Unreal 빌드·UHT·PIE를 실행하지 않았다.** 기존 2026-08-29 거래 검증은 아래에 과거 이력으로 보존하며 이번 변경의 인게임 검증 근거로 사용하지 않는다.
- 사용자 PIE 순서: Kingdom 입항 시 해당 상인만 Request/Ready → 상호작용 연타에도 같은 QuestID → 거절 후 재대화도 같은 ID → 수락 연타 시 Accepted 1회 → 수락 후 재대화로 기존 Fetch/Sell 완료와 재고 변화 → 출항/재입항해 다음 방문 확인.
- 추가 PIE: 요청 중 출항/재입항 후 이전 응답은 무시하고 최신 방문만 Ready가 되는지, 하선 중 같은 방문 유지, 시작부터 영역 안에 있던 배, 두 항구의 상인 독립성, 요청 시간 초과 후 늦은 응답 무시, 수락 상태 저장/로드 확인.
- 현재는 **시작 시 배치/로드된 PortArea**에 연결한다. 항구 액터 자체의 동적 생성/스트리밍 재로드 시 자동 재연결은 범위 밖이다. 항구와 상인을 테스트 맵에 함께 로드한 상태에서 검증한다.
- 제안/방문 캐시는 런타임 전용이다. 상인 재고 저장/로드, 전역 요청 큐/실제 HTTP 취소, 완료/미완료 메시지 UI는 별도 작업이다. 기존 GI 저장 데이터에 상인 재고가 없다는 제한은 이번 변경으로 해결되지 않았다.
- 같이 볼 파일: `Private/SystemManager/_WorkLog.md`(PortArea·저장·거래), `Private/LLM/_WorkLog.md`(제안 생성·폴백).

---

## 과거 상태 요약 (2026-08-29 기준 — 자동 수락 부분은 위 2026-09-24 변경으로 대체)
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
- [x] 2026-09-25: SubmitButton → SubmitAcceptedQuest 배선 및 완료 후 재대화 안내 유지 사용자 확인. 재대화만으로 물품/골드가 변하지 않는지 수치 검증은 별도. `Blueprint_WorkLog.md` 참고.
- [ ] 수락 분기와 X 표시는 9월 25일 사용자 화면 확인. X 닫기/조작 복귀, 상세 수치/처분형/초기화와 OnOfferChanged 구독 해제는 검증 대기.
- [ ] 부족 사유 UI 실행 검증 — FailReason 표시 배선 확인, 실제 부족 조건 테스트는 대기. OfferState.Completed 완료 안내 및 재대화 유지는 사용자 확인됨.
- [x] ~~임시 TMap(`BaseProductionPerDay`/`MaxStockPerItem`)~~ → 6차에서 FTradeGoodData 실연동으로 대체
- [ ] `HandleGameDayChanged`가 `DaysElapsed=1` 고정 — 세이브/로드로 여러 날 건너뛴 경우 catch-up 안 됨. `LastRefillDay` 추적 고려
- [ ] `FTradeGoodData`의 `Weight`(단위 kg) 미반영 — 화물 적재량 시스템 붙일 때
- [ ] `Categories`/`Merchant` 시트(상인 유형별 취급 카테고리·성격) 미연동 — 상인 스폰/성격 자동화 시
- [ ] `Debug_CompleteQuest` 콘솔 명령이 상인 재고 갱신을 우회 (GI 직접 호출) — 재고 검증은 제출 버튼의 SubmitAcceptedQuest로. 재대화 자동 완료는 2026-09-25 제거.
- [x] `RequestNewQuest` 콜백의 즉시 `GI->AcceptQuest()` 제거 → 2026-09-24 방문 캐시와 명시적 수락/거절 함수 구현. 후속 사용자 BP 연결 및 Declined/Accepted 로그 확인. 상태별 UI·상세 표시와 전체 거래 재검증은 남음.
- [ ] `WBP_MainDialogue` 미연결 — 2026-11-05부터 NPC별 DialogueWidgetClass가 아니라 PlayerController에서 생성해 매니저 이벤트를 구독하는 방식 권장
- [x] JSON `on_complete` 파싱 — 2026-11-05 매니저가 OnMainStageAction으로 전달 (spawn_hub_island의 실제 동작은 BP 미구현)
- [x] 대사 위젯 전달 경로 — 2026-11-05 매니저 OnMainDialogueLine으로 제공 (위젯 BP 바인딩은 사용자 작업 대기)

## 디버그 코드 (검증 끝나면 정리)
- `APlayerCharacter::Debug_AddItem / Debug_PrintInventory / Debug_CompleteQuest / Debug_SkipDay` (Player 폴더). `UWorldTimeSubsystem::AdvanceDays`는 실기능이라 유지.
- 각종 `[퀘스트 수락]` / `재고 갱신` / `Day N 재고 리필` `UE_LOG` — 검증 완료 후 레벨 낮추거나 제거.
