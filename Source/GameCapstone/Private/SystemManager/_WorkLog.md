# SystemManager 폴더 작업 노트

> Claude가 이 폴더 작업을 이어서 하기 위한 메모. 사람이 읽어도 됨.
> 이 노트는 `Private/SystemManager/` + `Public/SystemManager/` 전체를 커버함.
> 작업을 시작하기 전에 이 파일부터 읽고, 끝나면 갱신할 것.

## 2026-11-24 — 하루 길이 12분 (코드 완료, 사용자 빌드 대기)

- `WorldTimeSubsystem.h` `GameMinutesPerRealSecond` 10 → 2. 게임 하루가 실시간 144초에서 720초(12분)로 늘어난다. 헤더 변경이므로 에디터 종료 후 전체 빌드가 필요하다.

## 2026-11-22 — 항구로 배 불러오기 + 복귀 위치 검사 공통화 (코드, 전체 빌드·PIE 대기)

- 사용자 요청: 하선 상태에서 항구에 자기 배를 불러온다(멀리 있거나 끼었을 때). 상인 메뉴 `WBP_MerchantMenu`의 "배 불러오기" 버튼에서 호출한다.
- `PortArea.h/.cpp`(헤더 변경, Live Coding 불가):
  - `CheckShipReturnPlacement(Ship, IgnoredActor, OutLocation, OutRotation, FailReason) const`(private): 기존 `TryRestoreActors`의 배 검사 부분을 옮겼다. 내용은 설정 확인, ArrivalArea·Hull 쿼리/겹침 플래그, ShipReturnBox 중심이 ArrivalArea 안인지, 선체 겹침(Block이면 실패, 다른 항구 영역이면 실패, 이 항구와 겹쳐야 함)이다. 선체 겹침은 `APlayerShipPawn::QueryHullPlacement`를 쓴다.
  - `TryRestoreActors`는 이 함수를 `IgnoredActor=Player`로 부른다. 실패 문구, 검사 순서, 이후 플레이어 배치·이동 순서는 그대로다. 달라진 것은 쿼리 통계 이름(`PortReturnHull`→`ShipPlacementHull`)뿐이다.
  - `static RecallPlayerShipToPort(WorldContext, TargetPortID, FailReason)`(BlueprintCallable, Port|Recall): PortID가 유일한 PortArea, PC0의 폰, 유일한 APlayerShipPawn을 찾는다. 폰이 배면 "조종 중" 실패. 결과를 `LogPortArea` `[Port] Recall ...`과 `ClientMessage`로 남긴다.
  - `TryRecallShip(Player, Ship, FailReason)`: 다음이면 실패한다. 이어하기 복원 대기, `IsShipDestroyed`, `Ship->GetController()`, `IsPlayerInCombat`, 플레이어가 배 갑판 위(`GetMovementBase()` 소유자가 배), 배치 검사 실패(제외 액터 없음, 앞에 "배를 불러올 수 없습니다: "를 붙임). 성공하면 `TeleportPhysics` 이동, `SetSailPower(0)`·`Turn(0)`, 선속도·각속도 0, 모든 PortArea `QueueOverlapRefresh()`. 그래서 이전 항구 출항과 이 항구 입항(자동 저장, 상인 방문, SeaBarrelSpawner 항차)이 기존 이벤트대로 처리된다.
- BP 연결: `MerchantRef → Home Port ID` → `Recall Player Ship To Port(Target Port ID)` → Branch. False면 Fail Reason 표시. MerchantNPC는 수정하지 않았다.
- 검증: AI는 빌드·UHT·PIE를 하지 않았다. 원본과 diff를 비교해 `TryRestoreActors`에서 바뀐 곳이 배 검사 블록 하나뿐임을 확인했다. 선언과 정의, include(EngineUtils, GameplayStatics, Engine), BOM·CRLF를 정적으로 확인했다. 확인할 것: 이어하기 복귀 회귀, 다른 섬에 둔 배 불러오기 → 입항 로그·자동 저장, 조종 중·전투 중·갑판 위·복귀 위치 막힘 실패 문구.

## 2026-11-08 — PortArea 항구 환경음 3D 루프 (코드 완료, 사용자 빌드·PIE 대기)

- `HarborAmbientAudio`(ArrivalArea 중심에 부착, 자동 재생 끔), `HarborAmbientSound`(EditAnywhere, 기본 `/Game/_Main/10_SFX/Ambient/Amb_Harbor_Loop_Mono`, CDO에서 조용히 LoadObject), `HarborAudioInnerRadius` 3000cm, `HarborAudioFalloffDistance` 12000cm, `HarborAmbientVolume` 1.
- `BeginPlay` 첫 부분(PortID 검사 전)의 `StartHarborAmbientAudio()`가 감쇠 재정의(구, 3D 공간화)를 적용하고 2초 페이드 인으로 재생한다. 사운드가 없거나 웨이브에 Looping이 꺼져 있으면 `LogPortArea` 경고만 남긴다.
- 음원 위치는 레벨 인스턴스에서 `HarborAmbientAudio` 컴포넌트를 부두 쪽으로 옮겨서 정한다. 항구마다 사운드와 반경을 따로 정할 수 있다.
- 확인할 것: 항구에 다가가면 갈매기·부두 소리가 커지고 멀어지면 사라짐, 좌우 방향감, Output Log에 `[Port] ... Harbor` 경고 없음.

## 2026-11-07 (3차) — 구조 인물 지정을 NPC ID로 변경, 상환 재진입 방지 (코드 완료, 사용자 빌드 대기)

- `MainQuestManager.h/.cpp`: `RegisterRescueCreditor`/`UnregisterRescueCreditor`/`RescueCreditor`/`AMerchantNPC` 전방 선언 제거. 대신 Config `CreditorNPCID`(기본 `Rescuer`), `GetCreditorNPCID()`, `IsDebtCreditor(NPCID)`(BlueprintPure).
- `ApplyDebtPayment`: 상태 변경과 완납 시 `CompleteCurrentObjective`를 먼저 끝낸 뒤 `OnDebtChanged`/`OnMainObjectiveChanged`를 방송. 알림 중 재진입해도 완료가 두 번 실행되지 않고, 알림 뒤 상환 단계가 끝났으면 부분 상환 반응 대사를 건너뜀.
- `HandleNPCInteraction`: 채권자 NPC가 상환 단계에서 상호작용하면 "지금 할 일" 안내를 생략하고 true 반환(BP가 상환 UI를 띄움).
- 미처리 제안: `FinishStageDialogue`가 `Phase==Dialogue`인 채 `OnMainDialogueEnded`를 방송 → 구독자가 `AdvanceDialogue`를 부르면 재귀 가능(현재 BP 연결에서는 발생하지 않음).

## 2026-11-07 — 메인 퀘스트를 구조 상인 빚 상환 구조로 교체 (코드 완료, 사용자 빌드·BP 대기)

- 사용자 결정: 엔딩 제거, 오프닝 컷신 → 구조 상인 대화(빚 30000) → 나눠 갚기(사이드 = 상인 의뢰·통 회수·격침 통·직접 매매로 골드 마련) → 완납 시 청산 대사 + 트래커 "빚 청산 완료", 자유 플레이 계속. 기존 King/GuildMaster/적 격파/밀 30/골드 1000·Island1/Ending 단계 표는 삭제.
- 수정: `MainQuestManager.h/.cpp`(재작성), `StarizonTypes.h`(EMainQuestTrigger::OpeningCutscene, EMainQuestObjective::RepayDebt, FMainQuestSaveData에 Version/DebtRemaining/bOpeningCutscenePlayed). GI·SaveGame·PortArea 수정 없음(기존 Export/Import/ResetProgress 경로로 저장). AI 빌드/PIE 없음.
- 단계 표: 0 Rescue(Trigger=OpeningCutscene, Objective=RepayDebt) / 1 DebtCleared(Auto, 목표 없음) → Finished. Notify(입항/출항/의뢰/적) 함수는 남아 있지만 현재 단계에 해당 목표가 없어 무해.
- 조정값(Config, DefaultGame.ini `[/Script/GameCapstone.MainQuestManager]`): DebtTotal=30000, CreditorSpeakerName="구조 상인", PlayerSpeakerName="나", RescueDialogueFile="MainQuest_Rescue", DebtClearedDialogueFile="MainQuest_DebtCleared". 현재 ini 절 없음.
- 대사: JSON(`Content/_Main/02_Blueprints/NPC/Dialogue/<파일>.json`, 기존 형식)이 있으면 사용, 없으면 C++ 내장 초안 사용. `{DebtTotal}` `{DebtRemaining}` 표기를 실제 금액으로 치환. 부분 상환 반응은 짧은 임시 대사(OnMainDialogueLine/Ended 재사용, 단계 진행 없음).
- 컷신 API(재생은 BP, Build.cs 변경 없음): `ShouldPlayOpeningCutscene()`(미재생·0단계 대기일 때만 참), `NotifyOpeningCutsceneFinished()`(중복 호출 무해, 재생 기록 후 구조 대화 시작). 이어하기에서는 bOpeningCutscenePlayed=true라 재생 안 함.
- 빚 API: `GetDebtRemaining/GetDebtTotal/IsDebtRepaymentActive`(BlueprintPure), `OnDebtChanged(Remaining, Total)`, C++ `ApplyDebtPayment`(MerchantNPC::RepayDebt가 호출), `Register/UnregisterRescueCreditor`.
- 저장 호환: Version!=2(예전 저장)는 경고 후 새 구조 처음(빚 30000, 컷신 미재생)으로 리셋. 새 게임 PrepareNewGame→ResetProgress도 같은 상태.
- 다음 사용자 단계: 전체 빌드 → LV_MainMap에 Level Sequence Actor(오프닝, Auto Play 끔) + 레벨 BP에서 ShouldPlay→Play/OnFinished→Notify(시퀀스 없으면 바로 Notify) → BP_StarizonPlayerController의 대화창 바인딩·ResumeDialogue → 트래커에 GetObjectiveText/OnDebtChanged.

## 2026-11-05 후속 — 적 조우/격파 알림 연결 확인, Kingdom 복귀 박스 수정 (문서 정리 세션)

- 아래 절의 "미연결: 적 조우/격파 알림"은 해소됐다. enemy-ai 작업의 `Private/Ship/NavalCombatSubsystem.cpp`가 교전 등록 시 `NotifyEnemyEngaged`, `NotifyEnemyDestroyed` 처리 중 `NotifyEnemyShipDestroyed`를 호출한다(원문 확인, 코드 작성). 실제 Event02 진행(적 1척 격파로 단계 완료)은 PIE 미검증.
- 메인 퀘스트 수정 파일 9개(코드 작성): MainQuestManager.h/.cpp, MainQuestNPC.h/.cpp, StarizonTypes.h, SaveGameStarizon.h, StarizonGameInstance.h/.cpp, PortArea.cpp. `DefaultGame.ini`에는 아직 `[/Script/GameCapstone.MainQuestManager]` 절이 없어 코드 기본값을 쓴다.
- 미완료: WBP_MainDialogue 생성·바인딩, BP_MainQuestNPC 2개 배치(King/GuildMaster), WBP_QuestTracker 연결, PIE.
- 레벨 에셋: 사용자가 LV_MainMap의 Kingdom PortArea `PlayerReturnBox` 위치를 수정했다(이어하기 직후 수영 상태로 막히던 원인). 이어하기 재시험 결과는 미확인. 코드 변경 없음.

## 2026-11-05 — 메인 퀘스트 단계 상태기계·저장 연결 (코드 완료, 사용자 빌드·BP·PIE 대기)

- 사용자가 제안 값대로 구현을 승인했다. 기존 파일만 수정했고 새 파일·에셋·JSON 변경은 없다. AI 빌드/UHT/PIE 없음, 정적 검토와 로컬 UE5.7 헤더 대조(InitializeDependency 템플릿, PreLoadMap)만 수행했다.
- `UMainQuestManager`(Config=Game): 단계 표 `Stages`(FMainQuestStageDef)와 국면(AwaitTrigger/Dialogue/Objective/Finished)·목표 진행 수를 관리. JSON 읽기와 `on_complete` 파싱을 NPC에서 매니저로 이전. 상인 의뢰(FQuestData/ActiveQuests)와 상태를 공유하지 않는다.
- 챕터1 표: 0 Opening(왕 King 대화)→상인 의뢰 1회 / 1 Event01(자동)→출항 / 2 Event02(적 조우 알림)→적 1척 격파 / 3 Event03(상단주 GuildMaster 대화)→Wheat 30 보유 후 상단주에게 보고 시 차감 / 4 IntermediateStage(gold≥1000)→ShipyardPortID(Island1) 입항 / 5 Ending(자동)→챕터 완료. 수치는 시험값.
- 조정값은 `DefaultGame.ini [/Script/GameCapstone.MainQuestManager]`에서 덮어쓸 수 있다: KingNPCID, GuildMasterNPCID, RequiredTradeQuests, RequiredEnemyKills, DeliveryItemID, DeliveryAmount, IntermediateGoldThreshold, ShipyardPortID. 섬 2개 추가 예정이므로 조선소 항구는 ShipyardPortID만 바꾸면 된다(ini 미작성, 코드 기본값 사용 중).
- BP 이벤트: OnMainDialogueLine(Line, LineIndex, LineCount), OnMainDialogueEnded(StageIndex), OnMainObjectiveChanged, OnMainStageAction(Action, 예 spawn_hub_island), OnMainQuestNotice(Message). BP 함수: AdvanceDialogue, ResumeDialogue, HandleNPCInteraction, GetObjectiveText, GetObjectiveProgress, IsDialogueActive, GetPhase, Notify*(입항/출항/의뢰완료/적조우/적격파), 디버그 AdvanceToNextStage(조건 무시 완료).
- 연결: `PortArea` 입항(SetLastPort 저장 전)·출항 알림, `GI::TryCompleteQuest` 성공 시 의뢰 완료 알림(같은 저장에 포함), 인벤토리 변경 구독(gold 조건·납품 보유량 표시). 항구 복원 대기 중에는 PortArea가 조기 반환하므로 알림 없음. 정박 기록은 PreLoadMap에서 비우고 새 월드 입항으로 재구성.
- 저장: `USaveGameStarizon::MainQuest`(FMainQuestSaveData: StageIndex/Phase/ObjectiveProgress) 추가. GI 저장 시 Export, LoadFromSlot에서 인벤토리 교체 전에 Import, PrepareNewGame은 ResetProgress. 과거 저장은 기본값(Opening 시작 대기). 대사 중 저장이면 로드 후 ResumeDialogue에서 첫 줄부터 다시 재생. `GI::MarkProgressDirty()` 추가(인벤토리 외 진행 변경용 다음 틱 저장).
- 미연결: 적 조우/격파 알림은 `EnemyShipPawn`(읽기 전용, enemy-ai 작업 영역)에서 `NotifyEnemyEngaged/NotifyEnemyShipDestroyed`를 호출해야 한다. 그 전까지 BP에서 호출 가능. Event01은 의뢰 제출 직후 자동 재생되어 상인 대화창 위에 겹칠 수 있음(PIE에서 확인 필요). 화자 `플레이어명`, `(섬이름)` 자리표시자는 그대로.
- 다음 사용자 단계: 에디터 종료 → Development Editor/Win64 전체 빌드 → BP_StarizonPlayerController에서 WBP_MainDialogue 1회 생성·OnMainDialogueLine/Ended 바인딩·다음 버튼 AdvanceDialogue·생성 직후 ResumeDialogue → BP_MainQuestNPC 인스턴스 2개(MainQuestNPCID=King @Kingdom, GuildMaster @Island1) 배치, DialogueWidgetClass 비움 → WBP_QuestTracker에 GetObjectiveText 행 + OnMainObjectiveChanged → OnMainStageAction 처리(없어도 진행됨) → PIE.

## 2026-10-27 — 보행·배 탑승 공통 인벤토리 콘솔 명령

- ✅ 완료 했음 (코드): UStarizonGameInstance에 UFUNCTION(Exec) Debug_PrintInventory를 추가하고 PlayerCharacter의 동일 명령을 제거했다. 명령 이름은 유지하며 Pawn 종류에 의존하지 않는다.
- 구현: GetSubsystem<UInventorySubsystem>() → GetAllItems()로 공유 슬롯을 읽고 기존 아이템 식별자·수량·교역품 로그를 유지한다. 서브시스템 없음 오류는 유지하고 빈 목록에는 '(비어 있음)'을 출력한다. 인벤토리/저장 데이터를 변경하지 않는다.
- 경로 근거: 로컬 UE 5.7 GameViewportClient.cpp는 GameInstance->Exec 다음 GameInstance->ProcessConsoleExec를 호출한다. 별도 컨트롤러/함선 전달 함수나 엔진 변경 없이 공통 명령을 처리한다.
- 사용자 확인 (이번 변경 전): Wheat 10+8=18 지급·Saved Wheat x18·ESC UI 표시 확인. 출력 명령 이동 후 보행·탑승 실행 및 재실행 로드는 아직 검증하지 않았다.
- 검증: 헤더 선언과 cpp 정의, 기존 InventorySubsystem include, 단일 명령 소유자 및 UTF-8/CRLF를 확인했다. 별도 검토에서 const 반환 타입과 UE 콘솔 전달 경로가 일치함을 재확인했다. AI 빌드/UHT/에디터/PIE 실행 없음.
- 다음: 사용자 에디터 종료 → Development Editor/Win64 전체 빌드 → 재실행 후 보행·배 탑승 각각 Debug_PrintInventory 실행. 빈 인벤토리 안내와 통 회수 후 Wheat 수량이 ESC UI와 일치하는지 확인한다.
- 함께 변경: SeaBarrelSpawner의 같은 100m×100m 구역 기본 생성 수량 12→4, 초기 최소 간격 1200→2500cm. 기존 BP/배치 인스턴스 재정의값은 사용자가 확인한다.
- 관련: [공통 명령 헤더](../../Public/SystemManager/StarizonGameInstance.h), [Player 작업 노트](../Player/_WorkLog.md), [Items 작업 노트](../Items/_WorkLog.md).

## 2026-10-04 — Fetch 제출 후 상인 재고·플레이어 상태 재실행 보존 ✅ 통과 (사용자 로그의 해당 경로)

- 사용자 제공 로그: 구형 저장 로드에서 No stock records 안내 후 플레이어 Wheat 166/gold 272/ActiveQuests 0, 상인 Day 0/Cloth 2/Wheat 3으로 저장. 수락 후 ActiveQuests 1.
- Wheat 17 납품/gold 136 수령, 상인 Wheat 20으로 갱신. 저장 결과는 플레이어 Wheat 149/gold 408/ActiveQuests 0, 상인 Day 0/Cloth 2/Wheat 20.
- 실행 종료 및 새 초기화 → Load Kingdom/PortRestore Restored → Saved에서 플레이어 Wheat 149/gold 408/ActiveQuests 0와 상인 Day 0/Cloth 2/Wheat 20이 그대로 유지된다. 기존 저장 안내 경고도 두 번째 실행에는 나오지 않는다.
- 후속 생성 응답의 target_item_id=Cloth, target_amount=4 확인. 초기 Wheat 17 반복에서 벗어나 복원된 재고에 따라 다음 품목·요구 수량이 바뀐 사례. 제출 후 플레이어/상인 상태 공동 저장·이어하기 보존 및 구형 파일 첫 이행 경로 통과.
- 마지막 ActiveQuests 1은 새 제안 이후 기록됐다. 퀘스트 ID/천 보상액/천 제출 결과는 제공되지 않았다. 천 수락 여부는 사용자의 조작 확인과 함께 판단하며 밀 퀘스트 중복 복원으로 단정하지 않는다.
- 검증 한계: 같은 Day 0 재실행에서 추가 리필/초기화가 없었음은 확인. 날짜 증가/미로드 기간 재입고, Sell, 새 게임, 쓰기 실패/재시도, 중복 제출, 패키지 시험은 별도 대기. 빌드 로그/빌드 ID·정확한 실행 환경은 제공되지 않았고 AI 빌드/UHT/PIE는 없다.
- 다음 시험: 천 4개 요구 UI의 보상액 확인 → 천 제출 → 아이템 차감/표시 보상 지급/상인 천 증가 확인 → 재실행 보존 확인. 이후 Sell·날짜 리필 경로로 확장.
- 기존 문서 4개에 실행 증거만 추가. 함께 볼 것: ../NPC/_WorkLog.md. 아래 코드 구현 당시의 대기 표기는 과거 이력이다.

## 2026-10-04 — 상인 재고 저장·복원 ✅ 완료 했음 (코드), 사용자 빌드·PIE 대기

- 사용자 증상: 제출 뒤 실행 종료/이어하기에서 상인 재고 초기화, 같은 요구량/보상 반복. 최신 GameCapstone.log에서 Wheat 183/gold 136/Accepted 0 및 두 번째 Wheat 166/gold 272/Accepted 0의 저장·재실행 복원은 확인했다. 플레이어 거래 결과는 유지되며 상인만 초기화되는 문제로 범위를 좁혔다.
- SaveGameStarizon.h에 기존 파일 내 USTRUCT FMerchantStockSaveData(Inventory/LastRestockDay)와 UPROPERTY MerchantStocks(TMap<MerchantID, 구조체>)를 추가했다. 기존 슬롯/플레이어 필드와 BP SaveToSlot/LoadFromSlot 시그니처는 유지.
- GI.RestoreMerchantStock/RecordMerchantStock 네이티브 API, Transient MerchantStockCache 추가. LoadFromSlot은 사용자 알림보다 먼저 캐시를 교체, TrySavePendingProgress는 플레이어 상태와 같은 SaveObj에 맵 전체를 복사. 성공한 PrepareNewGame만 캐시 초기화. 미로드 상인 기록도 제거하지 않음.
- RecordMerchantStock은 메모리 갱신과 dirty/다음 틱 자동 저장을 예약한다. 거래 보류 구간이면 가장 바깥 EndProgressUpdate가 저장. 로드 적용/메뉴/종료 제외, 항구 복귀 보류 중 복원 캐시는 허용하되 디스크 저장은 기존 보호로 차단. 쓰기 실패는 기존 dirty/오류/재시도 경로 유지.
- MerchantNPC는 BeginPlay 초기 설정 뒤 복원 → 포트 바인딩 → 제안 순서, 초기화/제출/리필 후 기록. 수량·보상 공식은 미변경. 자세한 내용은 ../NPC/_WorkLog.md 동일 날짜 절.
- 저장 성공마다 [MerchantStock] Saved Merchant=... Day=... Stock=[Wheat=20, ...] 출력. NPC 초기화에서는 Initialized 또는 Restored 출력. 상인 기록이 없는 구형 저장에는 안내 로그를 남기고 배치 초기 재고로 시작한다. 기존 플레이어 진행을 삭제하거나 과거 상인 재고를 추정하지 않는다.
- 현재 저장 범위에 상인 재고/재입고 날짜 추가 완료(코드). 완료 문구용 방문/제안 상태와 메인 목표 단계는 저장하지 않는다. 수량/가격에 난수 추가 없음.
- 검증: native 선언/정의 및 호출 순서, UE 5.7 SaveGameToMemory의 Serialize 경로와 UPROPERTY 중첩 구조 확인, 원본 BOM/줄바꿈/무관 내용 보존과 허용 파일 범위 확인. AI 빌드/UHT/PIE 없음.

사용자 검증 순서:
1. 에디터 종료 후 Development Editor/Win64 전체 빌드, 재실행. 새 USTRUCT/UPROPERTY이므로 Live Coding만으로 적용하지 않는다.
2. 기존 저장으로 이어하기. 구형 파일이면 No stock records/Initialized가 첫 이행에 나올 수 있다. 플레이어 수량·골드·Accepted가 유지되는지 확인.
3. 제출 성공 → Saved의 플레이어 최종값/ActiveQuests 및 MerchantStock 재고를 확인 → 종료/이어하기 → 같은 게임 날짜에서 Restored 재고와 비교.
4. 일일 생산 1회 후 저장/재실행(같은 날짜 추가 리필 없음), 미로드 후 날짜 경과 복원, Sell 감소, 중복 제출/부족 실패, 새 게임 시 초기값 회귀를 별도 확인.
5. 쓰기 실패/재시도 및 전체 Q08는 미검증으로 유지.

## 2026-10-04 — 인벤토리 추가 자동 저장·이어하기 복원 사용자 검증 ✅ 통과 (해당 경로)

- 패치 후 사용자가 제공한 로그: Load Kingdom → PortRestore Restored → Saved Inventory=[] ActiveQuests=1 → 빈 인벤토리 출력 → Debug_AddItem Wheat 200 → Saved Inventory=[Wheat x200] ActiveQuests=1 → 서버 종료.
- 새 실행의 초기화/Load Kingdom/PortRestore 뒤 Saved Inventory=[Wheat x200] ActiveQuests=1, Debug_PrintInventory의 Wheat x200(거래품=O)을 확인했다.
- 결과: 재입항·퀘스트 제출 없이 아이템 추가 변경이 자동 저장되고, 실행 종료 후 이어하기에서도 수량이 유지되는 경로 통과. 복귀 직후 자동 저장이 빈 인벤토리로 덮어쓰지 않은 것도 이 사례에서 확인했다.
- 범위: ActiveQuests 개수 1의 보존까지 로그에 있다. 퀘스트 ID/필드 전체 복원, 제출 후 아이템·골드·경험치·완료 동시 저장, 실패 재시도, 새 게임, 종료 버튼 저장, 패키징은 이번 로그로 검증하지 않았다. 빌드 로그나 패키지 식별자는 제공되지 않았으며 AI는 빌드/PIE를 실행하지 않았다.
- 다음 시험: 현재 수락한 퀘스트 제출 → Saved의 남은 수량/골드/ActiveQuests 확인 → 실행 종료/이어하기 비교. 요구 밀 17/보상 136이고 시작 Wheat 200/gold 0이면 Wheat 183/gold 136, 해당 Accepted 제거가 기대값이다.
- 이번 후속은 본 노트와 CLAUDE.md/AI_HANDOFF.md만 갱신했다. 소스·저장 파일·에셋 변경 없음. 아래 구현 시점의 검증 대기 표기는 당시 이력이다.

## 2026-10-04 — 인벤토리 변경 자동 저장과 거래/복원 보호 ✅ 완료 했음 (코드), 사용자 전체 빌드·PIE 대기

- 원인 근거: Kingdom 저장 12:27:19 → Debug_AddItem Wheat 200 12:28:25 → 저장 없이 PIE 종료 12:28:35 → 이어하기 0개. 저장 배열 누락이 아니라 변경 뒤 저장 호출 부재였다. 사용자 자동 저장 구현 승인.
- StarizonGameInstance.Init에서 기존 OnInventoryChanged를 AddUniqueDynamic으로 구독하고 Shutdown에서 해제/예약 취소한다. InventorySubsystem.cpp/.h 변경 없음. UI의 기존 변경 알림 계약을 유지한다.
- HandleInventoryChanged는 정상 LV_MainMap 변경을 dirty로 표시한다. QueueInventorySave/FlushPendingInventorySave가 같은 프레임 변경을 다음 틱 하나로 합친다. 타이머 월드 확인, 명시 저장 전 예약 취소로 오래된/중복 저장을 막는다. LV_World 등 다른 맵/종료 중 저장은 제외한다.
- BeginProgressUpdate/EndProgressUpdate는 동기 C++ 전용 중첩 카운터다. GI.TryCompleteQuest와 MerchantNPC.SubmitAcceptedQuest가 ON_SCOPE_EXIT로 범위를 닫는다. 아이템·골드·경험치·퀘스트·상인 처리 중에는 실제 쓰기를 미루고 가장 바깥 범위 종료 시 dirty 스냅샷을 한 번 쓴다. 관련 NPC 기록 참조.
- 기존 SaveToSlot(void) BP 계약 유지. TrySavePendingProgress는 필수 Inventory/WorldTime 존재 및 실제 SaveGameToSlot bool을 검사한다. 저장 객체 생성/쓰기 실패 시 메모리와 dirty 유지, 성공 시만 dirty/오류 정리. 미완성 빈 인벤토리로 조용히 저장하지 않는다.
- 신규 BP API: HasUnsavedProgress(bool), GetProgressSaveError(String), RetryPendingSave(bool), OnProgressSaveFailed(FailReason). 실패는 로그와 ClientMessage도 사용한다. ClientMessage 화면 노출은 HUD에 의존하므로 배포용 오류 위젯은 별도 연결 대상. 같은 실패를 매 프레임 자동 반복하지 않으며 다음 변경 또는 RetryPendingSave로 재시도.
- 로드/새 게임에는 TGuardValue로 적용 중 상태를 유지하여 SetAllItems 및 UI 알림에서 저장 요청이 발생해도 무시한다. 성공이 확정된 뒤 이전 타이머/dirty/오류를 정리하며, 실패한 로드/삭제는 기존 pending 상태를 보존한다. ResetSaveData 성공도 대기 저장을 취소해 삭제 직후 옛 예약이 파일을 재생성하지 않게 한다.
- 진행 처리/쓰기/로드 중 LoadFromSlot/PrepareNewGame/ResetSaveData 재진입 차단. TryCompleteQuest도 완료 처리 중 동기 재진입을 거부한다. 기존 bPendingPortRestore 가드는 쓰기와 자동 저장 예약 모두에 유지한다.
- Saved 로그에 Inventory=[ItemID xQuantity, ...], ActiveQuests 수 추가. SaveGameStarizon 포맷/인벤토리 수량 직렬화/슬롯명은 그대로다. 상인 재고·메인 단계 저장, 종료 전 flush, 저장 실패 위젯·백업 슬롯은 이번 범위에 포함하지 않는다.
- 수정 전 10월 4일 로그에서 Island1/Kingdom 항구 복귀 성공이 확인됐다. 아래 9월 30일 복귀 미검증 기록의 후속 근거다. 최신 자동 저장 구현의 빌드/실행 결과는 아니다.
- 정적 검증: 로컬 UE 5.7 GI Init 이후 서브시스템 초기화 순서, 타이머/월드 API, SaveGameToSlot 동기 bool, scope guard 선언 확인. 쓰기 직전 읽기 전용/해시 검사 및 원본 BOM/줄바꿈/무관 변경 보존. AI 빌드/UHT/PIE 없음.
- 같은 폴더의 Public 헤더를 포함한다. 기존 3개 C++와 문서 4개만 수정하며 새 파일/에셋 생성 또는 직접 Perforce 체크아웃을 하지 않았다.

### 사용자 적용 / 회귀 시험

1. 에디터 종료 → Development Editor/Win64 전체 빌드 → 재실행. UFUNCTION/델리게이트가 추가되어 Live Coding만으로 판단하지 않는다. 기존 WBP_Lobby/상인 SaveToSlot 배선을 다시 만들 필요 없다.
2. LV_MainMap에서 기존 수량 확인 → Debug_AddItem Wheat 200 → 다음 틱 Saved에 추가된 실제 수량 확인 → 재입항/퀘스트 수락 없이 종료 → 이어하기 → Debug_PrintInventory 비교. 기존 0개면 Wheat x200이어야 한다.
3. 요구 밀 17/보상 136인 퀘스트를 초기 Wheat 200/gold 0에서 제출: 최종 Wheat 183/gold 136/Accepted 제거 스냅샷이 한 번 저장되는지 확인. 재실행 후 값 비교, 재제출 보상 없음. 실제 요구/보상이 다르면 해당 값 기준 계산.
4. 아이템 부족 실패에서 수량 변화·새 거래 저장 없음 확인(이전부터 dirty가 있으면 그 상태 저장은 가능). 입항 자동 저장/수락 저장/일반 수량 변경도 회귀 확인.
5. 이어하기 적용 알림이 빈 값으로 저장을 덮지 않는지, 새 게임 초기화 이후 옛 예약 저장이 되살아나지 않는지, 시작 화면만 열었다 닫을 때 기존 저장이 유지되는지 확인.
6. 별도 시험 환경에서 쓰기 실패 시 HasUnsavedProgress=true/오류 통지, 원인 해결 후 RetryPendingSave=true 및 수량 보존 확인. 실제 사용자 저장 파일 권한은 AI가 변경하지 않았다.
7. 다음 틱 전에 강제 종료하면 해당 변경은 아직 미저장일 수 있다. 정상 종료/메뉴 이동 전 저장 완료 대기는 후속 구현한다.

## 2026-09-30 — 플레이어·배 복귀 박스/방향 화살표와 바닥 실패 원인 분리 ✅ 완료 했음 (코드), 사용자 전체 빌드·PIE 대기

- 사용자 요청: 화살표만으로 복귀 위치/공간을 판단하기 어려워 Box Collision 형태로 확인하고, 선택한 박스만 수동으로 End 키를 눌러 랜드스케이프에 붙이기로 했다. 박스 중심이 공중에 있는 것은 정상이며 아래면 중앙을 발 기준으로 사용한다.
- PortArea.h/.cpp에 PlayerReturnBox(UBoxComponent)를 추가했다. PlayerReturnPoint의 자식이고 기본 Box Extent=(50,50,100), 상대 위치 Z=100이다. 단위 스케일에서 너비 100cm·깊이 100cm·높이 200cm이며 아래면 중앙이 기존 화살표 원점과 일치한다. 기존 화살표 컴포넌트 이름/부모 관계는 유지한다.
- 박스는 에디터에 초록 외곽선으로 보이며 게임에서는 숨긴다. Collision Enabled=NoCollision, 모든 응답 Ignore, 겹침 이벤트/내비게이션 영향 없음. 복귀 공간을 표시하는 가이드이지 새로운 발판이나 입항 트리거가 아니다.
- 실제 캐릭터 복귀 기준은 PlayerReturnBox의 Transform으로 계산한 아래면 중앙, 방향은 그 자식 PlayerReturnDirection 화살표의 월드 Yaw다. 박스 컴포넌트만 직접 이동/End 스냅하면 화살표가 따라가고 실제 복귀 좌표에도 반영된다. 박스를 회전하면 화살표도 따라 돌며 화살표만 Yaw를 돌려도 복귀 방향에 반영된다. 부모/박스 스케일도 위치 계산에 반영한다.
- 사용자 후속 요청으로 배에도 ShipReturnBox와 그 자식 ShipReturnDirection을 추가했다. 청록 박스 중심이 기존 선체 루트의 복귀 위치이며 화살표 월드 Yaw가 배 방향이다. 기본 Extent=(500,200,200)은 조절 가능한 대략적인 공간 가이드로 실제 배 메시 크기를 자동 측정한 값은 아니다. 실제 충돌 검사는 기존 Hull 형상으로 수행한다. 배 박스도 NoCollision/게임 중 숨김이다.
- 기존 PlayerReturnPoint/ShipReturnPoint는 저장된 컴포넌트 위치 호환을 위해 부모 앵커로 유지하되 자체 화살표 렌더링을 숨긴다. 보이는 방향 표시는 각 Box에 새로 붙인 ReturnDirection을 사용한다. 이름이 비슷하므로 사용자에게 신규 Box/Direction 컴포넌트를 안내한다.
- 박스가 수직이 아니거나 스케일이 0/음수인 경우 오류를 표시한다. 박스 너비/깊이/높이가 실제 플레이어 캡슐보다 작으면 필요한 전체 크기(cm)를 안내한다. Box Extent는 전체 크기가 아니라 반쪽 크기다. 박스는 기준 공간이며 바닥 검사 후 실제 캐릭터 높이는 보행 가능한 바닥에 맞춰 보정된다.
- 기존의 안전한 캡슐 검사와 위 50cm~아래 100cm 바닥 탐색, 선체 이동 후 최종 공간 검사/실패 시 배 원위치 복구는 유지한다. 캐릭터 바닥/최종 공간 질의에서는 PortArea 자신을 제외한다.
- 하나로 합쳐져 있던 바닥 오류를 분리했다: (1) 바닥 미검출: 박스 아래면 좌표/검사 범위 (2) 검사 시작부터 장애물 겹침: Actor/Component 이름 (3) 보행 불가 면: Actor/Component 이름 및 NormalZ. 공간 배치와 지형 충돌 문제를 다음 사용자 로그에서 구분할 수 있다.
- 새 파일/에셋을 만들지 않고 기존 소스 2개, SystemManager 작업 노트/CLAUDE/AI_HANDOFF 3개만 갱신했다. 기존 쓰기 가능 상태에서 작업했으며 Perforce 체크아웃/읽기 전용 해제·AI 빌드·UHT·PIE는 하지 않았다.

### 사용자 적용 / 시험

1. 에디터 종료 → Development Editor/Win64 전체 빌드 → 재실행. 새 네이티브 컴포넌트 추가이므로 Live Coding만으로 적용을 판정하지 않는다.
2. LV_MainMap에서 대상 PortArea(최근 오류는 Kingdom)를 선택하고 그 안의 PlayerReturnBox 컴포넌트만 선택한다. 원하는 랜드스케이프/부두 위로 옮기고 End 키로 아래면을 지면에 붙인다. 항구 액터 전체를 이동하지 않는다.
3. 실제 선택이 PlayerReturnBox인지, 박스 아래면이 의도한 지면에 닿았는지 확인한다. 박스 중심/이동 기즈모는 공중에 있는 것이 정상이다. 박스 Pitch/Roll은 0으로 두고, PlayerReturnDirection 화살표 또는 박스의 Yaw로 바라볼 방향을 정한다. Collision Enabled는 NoCollision을 유지한다.
4. ShipReturnBox는 중심을 배 액터의 정상 부유 시 루트 높이/정박 위치에 맞춘다. ShipReturnDirection 또는 박스의 Yaw로 선수를 정한다. 플레이어 박스의 아래면 기준과 다르므로 배 박스에 지면 End 스냅을 그대로 적용해 정박 높이를 정하지 않는다. 필요하면 Box Extent로 대략적인 선체 공간을 맞춘다.
5. Return Points Configured 체크 유지 → 레벨 저장 → LV_World에서 이어하기. BP 노드 추가 없이 기존 LoadFromSlot 성공 → LV_MainMap 경로를 유지한다.
6. 실패하면 새로 분리된 오류 원인과 대상 이름을 확인한다. 박스를 붙였더라도 실제 랜드스케이프/부두에는 캐릭터가 걸을 수 있는 충돌이 있어야 한다. 코드에서 바닥 검사를 무시하고 공중 스폰하도록 바꾸지 않았다.

### 앞선 복귀 시도의 사용자 로그

- Island1: 배에 Controller가 있어 중단 → 배 Auto Possess Player와 Auto Possess AI를 모두 Disabled로 안내. 검사 GetController는 AI도 포함하므로 '조종 중'이라는 문구만으로 플레이어 탑승을 단정하지 않는다.
- 다음 Island1 로그: Return Points Configured 설정 단계에서 중단. 이후 Kingdom 로그: 바닥 검사 단계까지 도달했으나 같은 통합 오류가 반복됨. 따라서 해당 실행에서 앞선 검사들을 지났다는 근거이며, 실제 위치 복귀 성공/충돌 원인은 아직 확인되지 않았다.
- 이번 박스/오류 세분화는 위 로그 이후의 변경이다. 정적 검토와 파일 검사만 수행하고 전체 빌드·에디터 박스 표시·End 스냅·이어하기 조작은 사용자 검증 대기다.

## 2026-09-30 — 이어하기의 마지막 항구 복귀 ✅ 완료 했음 (코드), 사용자 전체 빌드·지점 배치·PIE 대기

- 사용자 결정: 이어하기는 마지막 입항 항구의 부두에서 시작한다. 항구별 캐릭터/배 위치를 분리하고 기존 배 한 척을 이동한다. 정상 항해 중 입항에는 순간이동이나 배 생성을 추가하지 않는다.
- 원인: 이전 LoadFromSlot은 LastPortID 등의 데이터만 복원하고 월드의 캐릭터/배를 옮기지 않았다. 기본 배치의 Kingdom 배가 입항 처리되면 로드한 LastPortID를 다시 Kingdom으로 바꾸고 자동 저장을 요청할 수 있었다. 이전 자동 저장 bool은 검사하지 않았으므로 실제 Island1 저장 성공/덮어쓰기 여부는 그 로그만으로 확정하지 않는다.
- 변경 소스: Public/SystemManager/{PortArea,StarizonGameInstance}.h, Private/SystemManager/{PortArea,StarizonGameInstance}.cpp, Private/NPC/MerchantNPC.cpp. NPC 초기 겹침 조회 우회 경로도 보호했다. [NPC 작업 노트](../NPC/_WorkLog.md)와 함께 읽는다.
- PortArea에 네이티브 화살표 컴포넌트 PlayerReturnPoint / ShipReturnPoint와 인스턴스별 bReturnPointsConfigured(초기 false)를 추가했다. 새 액터/에셋 파일 없이 기존 PortArea에 표시된다. PortID는 현재 사용 중인 Kingdom/Island1을 그대로 사용한다.
- LoadFromSlot 성공 시 별도 PendingPortID를 잡고 복귀 보류 상태를 인벤토리 알림보다 먼저 설정한다. 다음 OpenLevel의 PostLoadMapWithWorld에서 해당 GameInstance의 새 월드만 처리한다. 엔진 UE 5.7 소스에서 이 콜백이 World.BeginPlay 이후임을 확인했다. 맵 생성 직후 준비가 덜 된 경우 0.1초 간격으로 재시도하며, 첫 복귀 시도부터 10초 경과 후의 타이머 검사에서 실패를 확정하고 재시도를 끝낸다.
- 복귀 대상을 엄격하게 확인한다: 저장 PortID와 일치하는 PortArea 한 개, PlayerController 0이 소유한 APlayerCharacter, 월드 내 APlayerShipPawn 한 척 및 배의 미소유 상태. 배를 새로 Spawn하거나 임의의 중복 배를 고르지 않는다.
- TryRestoreActors는 지점 설정 여부, 배 지점의 ArrivalArea 내부 위치, 항구/선체 Query Collision 및 Generate Overlap Events, 목표 위치에서 실제 선체의 장애물/항구 겹침을 검사한다. 다른 PortArea와 겹치거나 해당 항구와 겹치지 않으면 실패한다.
- PlayerReturnPoint는 발 위치다. 현재 캡슐 크기로 위 50cm부터 아래 100cm 범위를 검사해 걸을 수 있는 바닥을 찾고 캡슐 중심을 맞춘다. 배는 ShipReturnPoint의 위치와 Yaw(수평 방향)로 이동하고 캐릭터는 배 이동 후 최종 충돌을 다시 검사한다. 캐릭터를 배치하지 못하면 배를 원위치로 되돌린다. 성공 시 캐릭터 이동 속도, 배 추진/조향 입력 및 물리 속도를 정리하고 캐릭터 시점/Game Only 입력으로 복귀한다.
- 복귀 중에는 PortArea의 입항 캐시/이벤트, MerchantNPC의 초기 방문 등록 및 HasShipInHomePort, GI.SetLastPort와 SaveToSlot을 보류한다. 성공 후에만 보류를 해제하고 모든 PortArea의 겹침을 재검사하여 실제 복귀 항구 입항/자동 저장/상인 방문을 재개한다. 복귀 완료 전 기본 Kingdom 위치가 저장되는 것을 막는 순서다.
- 실패 시 재시도 타이머는 종료하지만 보류 상태를 유지하여 기존 저장을 보호한다. Output Log와 PlayerController.ClientMessage에 이유를 전달하고 OnPortRestoreFinished(false, FailReason)를 방송한다. IsPortRestorePending / GetPortRestoreError도 BP에서 조회 가능하다. ClientMessage의 실제 화면 표시는 HUD 구성에 의존하며 배포용 오류 위젯은 아직 연결하지 않았다. 대기/실패 중 게임 전체를 일시정지하거나 사용자 조작을 차단한 것은 아니다.
- 실패 후에는 PIE 종료 및 지점/충돌 설정 수정 후 이어하기를 다시 시험한다. 다음 정상 LoadFromSlot + OpenLevel은 재시도 상태를 다시 준비하고, PrepareNewGame 성공은 복귀 예약/오류를 초기화한다. 저장에 LastPortID=None이면 기존 기본 시작 위치를 사용한다. 저장 포맷 자체는 변경하지 않았다.
- SaveToSlot은 이제 SaveGameToSlot bool을 검사해 [Save] Saved Slot=... Port=... 또는 쓰기 실패 로그를 남긴다. LoadFromSlot도 로드 실패/불러온 항구/보류 여부를 기록한다. 성공 로그 추가는 이번 코드 반영이며 아직 이 새 로그의 실제 실행을 확인하지 않았다.

### 에디터 적용 순서 (사용자)

1. 리플렉션/기본 컴포넌트가 변경됐으므로 에디터 종료 → Development Editor/Win64 전체 빌드 → 재실행. HOTRELOAD 타입이나 Live Coding 결과만으로 이 변경을 적용 완료로 보지 않는다.
2. LV_MainMap의 각 기존 PortArea 인스턴스를 선택한다. Kingdom/Island1 등 고유 PortID를 유지하고 항구 영역끼리는 겹치지 않게 한다. BP 클래스 전체의 공통 위치가 아닌 각 레벨 인스턴스의 컴포넌트 위치를 지정한다.
3. PlayerReturnPoint(초록 화살표): 캐릭터가 설 부두 바닥의 발 위치, 화살표는 바라볼 방향. 캡슐 중심 높이를 넣지 않는다. 주변에 캐릭터 캡슐이 설 공간을 확보한다.
4. ShipReturnPoint(청록 화살표): 기존 배 액터의 루트 위치 기준으로 정박 위치/높이/Yaw를 지정한다. 수면에 화살표를 무조건 맞추지 말고 정상 부유 중 배 루트 높이를 기준으로 한다. 선체 전체가 부두/섬에 박히지 않게 하고 해당 ArrivalArea 안에 둔다.
5. 해당 PortArea의 Port > Return > Return Points Configured를 체크하고 레벨을 저장한다. 모든 복귀 대상 항구에 적용해야 한다. 메인 맵의 기존 플레이어 배는 한 척, 배 Auto Possess는 비활성이고 캐릭터로 시작하는 설정이어야 한다.
6. WBP_Lobby 이어하기는 Load From Slot → Branch(Return Value) → True에서 /Game/_Main/01_Level/LV_MainMap 열기를 유지한다. 별도 복귀 함수 노드를 BeginPlay에 추가하지 않는다. LoadFromSlot을 플레이 중 월드에서 단독 호출하는 용도로 사용하지 않는다.
7. 시작 맵 LV_World는 BP_LobbyGameMode, 플레이 맵 LV_MainMap은 기존 BP_StarizonGameMode 설정을 유지한다. 사용자 런타임 로그에서 각각의 게임모드 선택이 확인됐으며 전역 GameMode는 수정하지 않았다.

### 후속으로 확인된 이전 작업 근거

- 2026-09-30 사용자 세션의 Saved/Logs/GameCapstone.log에서 [NewGame] Prepared 후 LV_MainMap 진입 및 BP_StarizonGameMode 선택, Kingdom 입항, 이후 Island1 입항(한국 시간 약 17:47:45)을 확인했다. 새 게임 함수가 실행된 증거이며 모든 값의 초기화/기존 저장 삭제/실패 분기 시험까지 입증하지 않는다.
- 사용자 “커서는 없고 캐릭터·시점이 안 움직임” 보고 후 메인 맵 BeginPlay에서 Set Input Mode Game Only 안내. 이후 로그에서 입력 캡처 전환이 보였지만 모든 UI/입력 복귀 상황의 검증으로 확대하지 않는다.
- 이어하기 시작 위치 문제 보고와 맞물린 약 17:50 로그에는 기본 Kingdom 입항이 보였다. 이번 복귀 코드는 이 로그 이후 수정했으며 이 로그를 새 복귀 코드의 실행 근거로 사용하지 않는다.

### 검증 및 다음 작업

- [x] 코드/로컬 UE 5.7 소스로 맵 콜백 순서, 충돌 질의 API, 복귀 보류와 입항/상인/저장 연결 순서를 정적 검토.
- [ ] 사용자 전체 빌드/UHT 성공 및 PortArea 새 컴포넌트 표시 확인.
- [ ] Island1 입항 후 새 [Save] Saved ... Port=Island1 확인 → PIE 종료 → LV_World 이어하기 → [Save] Loaded ... Port=Island1 → [PortRestore] Restored Port=Island1 → Island1 입항/저장. 복귀 전 Kingdom 입항/저장이 없어야 한다.
- [ ] 캐릭터가 지정 부두에 서고 배가 지정 위치/방향에 한 척만 존재하는지, 이동/시점/탑승/출항/재입항 및 상인 방문 한 번 처리를 확인.
- [ ] Kingdom 복귀도 시험하고 저장 LastPortID=None의 기본 시작, 동일 세션의 새 게임도 재확인.
- [ ] 지점 미설정/부두 또는 선체 위치 막힘/중복 PortID/배 없음·중복에서 오류를 남기고 기존 저장이 바뀌지 않는지 확인. 대상 항구/부두 충돌은 복귀 시 로드되어 있어야 하며 World Partition 원격 스트리밍을 새로 구현한 것은 아니다.
- [ ] 배포용 로드/복귀 실패 안내 위젯, 저장 실패 UX, 상인 재고 및 메인 목표 단계 저장은 후속. Q08 전체 통과로 표시하지 않는다.
- 이전 저장이 이미 Kingdom으로 갱신됐다면 이 코드만으로 과거 Island1을 알 수 없다. 패치 반영 후 Island1에 다시 입항하여 저장 항구 로그를 확인한 뒤 시험한다.
- AI는 빌드·UHT·에디터/PIE·실제 저장 파일 변경을 실행하지 않았다. 소스 5개와 기존 문서 4개만 수정하며 새 파일/폴더/에셋·Perforce 체크아웃·속성 해제는 없다.

## 2026-09-30 — 새 게임 준비 API ✅ 완료 했음 (코드), 사용자 전체 빌드·BP 연결·PIE 대기

- 배경: 시작 화면에서 OpenLevel만 호출하면 GameInstance와 그 서브시스템의 이전 진행이 남는다. 기존 ResetSaveData는 저장 슬롯만 삭제하므로 새 게임 초기화용으로 충분하지 않았다.
- 변경 파일: Public/SystemManager/StarizonGameInstance.h + Private/SystemManager/StarizonGameInstance.cpp. BlueprintCallable bool PrepareNewGame(FString& FailReason)을 추가했다. 노드 이름은 Prepare New Game, 출력은 Return Value / Fail Reason이다.
- 처리 순서: Inventory/WorldTime/MainQuest 서브시스템 존재 확인 → 저장 슬롯 StarizonAutoSave(UserIndex=0)이 있으면 삭제 성공 확인 → 진행 초기화. 저장 없음은 정상 성공, 시스템 누락/삭제 실패는 false와 실패 이유를 반환하며 메모리 초기화를 실행하지 않는다.
- 초기값: Merchant/Combat 각각 레벨 1·경험치 0, ActiveQuests 비움, LastPortID=None, CurrentGameDay=0·하루 경과 시간=0, MainQuestManager.CurrentStageIndex=0, 인벤토리 비움(골드 포함). 시작 자금·아이템 지급은 아직 정하지 않았으므로 추가하지 않았다.
- 모든 상태를 먼저 초기화한 뒤 SetAllItems의 OnInventoryChanged와 OnPlayerLevelChanged 알림을 보낸다. 날짜는 SetCurrentDay를 사용하여 상인 리필용 날짜 진행 이벤트를 발생시키지 않는다.
- 호출 계약: LV_World 시작 화면에서 호출하고 성공 직후 LV_MainMap을 새로 연다. 이 함수 자체는 맵 이동·새 저장 파일 작성·월드 액터 초기화를 하지 않는다. 상인 재고/방문과 플레이어/함선은 새 월드에서 설정된 기본 배치로 생성되므로 레벨 배치와 런타임은 사용자 확인 대상이다. 메인 맵 첫 입항은 이후 LastPortID 설정과 기존 자동 저장을 다시 요청할 수 있다.
- 호환: ResetSaveData의 슬롯 삭제 전용 동작, SaveToSlot/LoadFromSlot 및 저장 형식은 유지했다. TradeGoodTable·ChapterSequence·시간 배속 등 설정 데이터는 초기화하지 않는다.
- BP 연결(사용자 작업): WBP_Lobby.Btn_NewGame.OnClicked → Prepare New Game(Target=캐시한 Game Instance) → Branch(Return Value). True만 Open Level(/Game/_Main/01_Level/LV_MainMap), False는 Fail Reason을 안내한다. 개발 중에는 Print String으로 확인 가능하며 배포용 오류 안내는 위젯 Text로 표시해야 한다.
- 시작 화면 검토: 사용자 지정 LV_World=메뉴 / LV_MainMap=플레이. 최신 설정 버튼 그래프에서 Create WBP Settings.ReturnValue → Set CallRef.Target 및 AddToViewport.Target, Self → CallRef, 이후 Self Collapsed 배선을 확인했다. 새 게임/이어하기 목적지 변경 전체와 Continue의 LoadFromSlot 성공 Branch, 설정 닫기, 메뉴 전용 GameMode·카메라의 최종 저장/실행은 확인되지 않았다.
- 검증 범위: 선언/정의, 기존 서브시스템 API와 기본값, 실패 반환이 상태 변경보다 앞서는 순서, 알림 순서, 승인한 파일 변경 범위를 정적으로 검토한다. AI UHT/빌드/PIE·실제 저장 삭제/복원 시험은 수행하지 않았다. 사용자 체크아웃 이후 기존 소스 2개와 문서 3개만 수정; 새 파일/에셋·직접 Perforce 체크아웃 없음.
- 다음 단계: 사용자가 에디터 종료 → Development Editor 전체 빌드 → 에디터 재시작 → 위 BP 배선 → Compile/Save → 아래 시험. 리플렉션 API 추가이므로 Live Coding만으로 노드 노출을 검증하지 않는다.

### 사용자 검증 대기

- [ ] 저장이 없는 시작 화면에서 새 게임 → true, LV_MainMap 진입·이동/카메라 조작 가능.
- [ ] 이전 저장과 실행 중 진행(아이템/골드, 경험치, 수락 퀘스트, 날짜, 메인 단계)이 있는 같은 세션에서 메뉴로 복귀 → 새 게임. [NewGame] Prepared 로그의 초기값 및 새 월드에서 이전 진행이 이어지지 않는지 확인. PIE를 껐다 켜는 것만으로는 같은 세션 초기화 시험을 대체하지 않는다.
- [ ] 저장 삭제 실패 시 false·Fail Reason, 메모리 값 유지, 맵 이동 안 함. 실패 경로를 강제로 실행하는 환경은 별도 준비 후 사용자 시험.
- [ ] 새 게임 이후 기존 자동 저장 → 종료/재실행 → 이어하기 성공 분기로 진입하고 지원 필드 복원 확인. 저장 없음/로드 실패 안내도 확인.
- [ ] Q01 시작 자금·목표 물품의 일반 플레이 확보, Q08 상인 재고·메인 목표 진행도·복귀 위치 저장은 별도 후속 작업. 이번 초기화 API만으로 해당 베타 항목을 통과 처리하지 않는다.

## 2026-09-21 — Kingdom/Island1 입항·출항 왕복 ✅ 사용자 로그 확인

- 사용자가 제공한 LogPortArea 로그에서 BP_PlayerShipPawn_C_1의 Kingdom → Island1 → Kingdom 왕복과 추가 반복 진입/이탈을 확인했다.
- 제공 로그 순서: Kingdom Enter/Exit → Island1 Enter/Exit → Kingdom Enter/Exit → Kingdom Enter/Exit → Island1 Enter/Exit → Kingdom Enter. 마지막 로그는 Kingdom 입항이다. 각 재입항 앞에 Exit가 있으며 이 로그 구간에서 연속 중복 Enter는 보이지 않는다.
- Enter 로그의 auto-save requested는 기존 SetLastPort → SaveToSlot 호출 경로에 도달했다는 증거다. 디스크 저장 성공·재실행 후 LastPortID 복원·실제 복귀 위치 적용까지 검증한 것은 아니다.
- 사용자 배치에서 실제 사용한 PortID는 Kingdom/Island1이다. 이전 문서의 MainIsland/TradeIsland는 제안 예시였으며 테스트 결과의 실제 ID로 사용하지 않는다.
- 남은 검증: 영역 안에서 하선/재승선, 여러 컴포넌트의 부분 이탈, 초기 스폰 등 개별 경계 시험과 저장/로드. 다음 구현은 상인 소속 및 방문별 제안 캐시 연결이다.
- 선체 기울기 복원과 카메라 수평 유지도 사용자 해결 확인. ../Ship/_WorkLog.md 함께 참조. 이번에는 작업 기록 두 개만 갱신했으며 소스·에셋·설정 변경 및 AI 빌드/PIE는 없다.

## 2026-09-21 — PortArea 입항 영역 ✅ 완료 했음 (코드), 빌드·PIE 검증 대기

- 사용자가 Actor 기반 `PortArea.h/.cpp`를 생성했다. 기존 파일의 쓰기 가능 상태를 확인하고 구현했으며 작업 노트는 사용자 Perforce 체크아웃 확인 후 갱신했다. AI의 새 파일 생성·체크아웃·빌드·에디터 종료는 없음.
- `Public/SystemManager/PortArea.h`, `Private/SystemManager/PortArea.cpp`: 레벨 배치용 `APortArea`, 루트 `ArrivalArea` Box Collision, 인스턴스별 `PortID`, BP 바인딩 가능한 `OnPortEntered/OnPortExited` 추가. Tick은 사용하지 않는다.
- QueryOnly/Overlap 영역에 `APlayerShipPawn`이 들어오면 기존 `SetLastPort(PortID)`를 통해 마지막 입항 섬 갱신 및 자동 저장을 요청한다. 저장 성공을 보장하는 로그가 아니라 저장 요청 로그를 남긴다. NPC 배/도보 캐릭터는 처리하지 않는다. 배를 Possess했는지 검사하지 않으므로 하선/재승선 자체로 입항이 반복되지 않는다.
- BeginPlay에서 다음 틱에 초기 겹침을 확인한다. Begin/EndOverlap 알림도 다음 틱으로 모아 실제로 겹치는 배 집합을 비교한다. 여러 컴포넌트/바디의 알림으로 중복 입항하거나 한 컴포넌트 이탈만으로 출항하는 것을 방지한다. 다음 확인 전에 완전히 나갔다가 들어오는 순간 이동은 새 방문으로 분리되지 않는다.
- 완전 이탈 시 출항 이벤트를 발생시키되 LastPortID는 유지한다. 이후 재진입하면 새 입항으로 처리한다. 파괴되어 무효인 배 참조는 출항 이벤트 인자로 전달하지 않는다. 영역 종료 시 예약 타이머와 이벤트 바인딩을 해제한다.
- PortID=None 또는 GameInstance 타입이 다른 경우 진단 로그를 남기고 해당 영역 처리를 시작하지 않는다. 기본 Box Extent는 X=10000 Y=10000 Z=5000이며 실제 섬 크기에 맞춰 배치/조절해야 한다. 서로 다른 항구 영역은 겹치지 않게 하고 PortID는 고유하게 설정한다.
- 정적 검토: 선언/정의·동적 델리게이트 시그니처, 기존 SetLastPort 자동 저장 연결, 엔진 GetOverlappingActors/SetTimerForNextTick API를 확인. 빌드/UHT/PIE/저장 파일 재로드는 미검증이다.
- 다음 단계: 에디터 종료 후 Development Editor 전체 빌드 → 재실행 → PortArea 두 개 배치(예: MainIsland/TradeIsland) → 배 HullMesh의 Query 가능 충돌/Generate Overlap Events/WorldDynamic Overlap 확인 → 입항·대기·부분 이탈·완전 이탈·재입항·초기 영역 내 스폰·하선/재승선 시험. Output Log의 `[Port] Enter/Exit` 횟수와 GetLastPortID 및 저장/로드를 확인한다.
- 남은 베타 작업: 섬 ID와 실제 복귀 위치 연결, 상인 소속/방문별 제안 캐시, 저장 실패 처리. 이번 작업은 영역 판정과 기존 저장 호출까지만 구현했으며 시작 맵·선박 물리·기존 거래 코드는 변경하지 않았다.

## 2026-09-19 — 경험치 수정 Editor 빌드 ✅ 성공, 인게임 검증 대기

- 사용자가 이번 빌드를 Codex에 명시적으로 요청했다. 사용자 에디터 종료 보고 후 프로세스 종료를 확인하고 빌드했다. 이전의 사용자 직접 빌드 원칙에 대한 이번 요청의 예외이며, 에디터를 강제 종료하지 않았다.
- 실행: UE 5.7 `Build.bat GameCapstoneEditor Win64 Development -Project=D:/UnrealProject/GameCapstone/GameCapstone.uproject -WaitMutex -NoHotReloadFromIDE`.
- 결과: 종료 코드 0, `Result: Succeeded`, UBT 총 10.52초. UHT 검사와 9개 빌드 작업 완료; `StarizonGameInstance.cpp` 컴파일 및 `UnrealEditor-GameCapstone.dll` 링크 성공. 엔진 전체 클린 리빌드나 Shipping 패키징 결과는 아니다.
- 경고: LandscapeCombinator/프로젝트의 `StructUtils` 의존성에 대해 UE 5.5부터 deprecated라는 경고. 이번 경험치 수정의 컴파일 오류는 없었으며 플러그인은 수정하지 않았다.
- 검증 근거: `C:/Users/user/AppData/Local/UnrealBuildTool/Log.txt`(후속 빌드 시 덮어쓸 수 있음), 프로젝트 `Binaries/Win64/UnrealEditor-GameCapstone.dll` 갱신 확인.
- 남은 검증: 아래 경험치 지급 순서의 PIE 결과, 레벨업 알림, 저장 후 로드 시 누적 경험치 유지. 이번 빌드 작업에서 추가 소스 수정이나 PIE 실행은 하지 않았다.

> 아래 수정 직후 기록의 빌드 대기는 위 성공 결과로 갱신되었다. 인게임 검증은 계속 대기 상태다.

## 2026-09-19 — 경험치 누적 버그 수정 ✅ 완료 했음 (코드), 사용자 빌드·인게임 검증 대기

- 원인: `ApplyExp(int32& Level, int32 Exp, int32 Amount)`에서 경험치를 값으로 받아 함수 내부의 누적과 레벨업 후 잔여 경험치가 실제 `MerchantExp` / `CombatExp` 멤버에 반영되지 않았다.
- 변경: `Public/SystemManager/StarizonGameInstance.h` 선언과 `Private/SystemManager/StarizonGameInstance.cpp` 정의의 두 번째 인자를 `int32& Exp`로 수정했다. 기존 호출부가 전달하는 경험치 멤버를 직접 갱신한다.
- 기존 규칙 유지: 필요 경험치는 `100 × 현재 레벨`, 초과 경험치 이월 및 한 번에 여러 레벨 상승, 0 이하 지급 무시, 레벨 변경 시 `OnPlayerLevelChanged` 알림. 이번 수정은 경험치 지급량이나 자동 저장 시점을 바꾸지 않는다.
- 정적 확인: 선언·정의 일치와 상인/전투 두 호출부가 각각 `MerchantExp` / `CombatExp`를 전달하는지 확인. 세이브·로드는 이미 두 멤버를 저장·복원한다. 빌드·PIE·실제 저장/복원 검증은 수행하지 않았다.
- 사용자 검증: 각 성장 항목을 1레벨·경험치 0에서 시작해 `30 → 40 → 40` 지급 시 `(1,30) → (1,70) → (2,10)` 확인. 별도로 650 지급 시 `(4,50)`, 0/음수 지급 시 변화 없음 확인. 직접 경험치만 지급하는 테스트는 저장을 별도로 호출한 뒤 로드 결과를 확인한다.
- 파일 세 개의 쓰기 가능 상태를 확인한 뒤 수정했으며 새 파일 생성·Perforce 체크아웃·빌드 실행은 하지 않았다. 이전 작업 기록은 아래 보존한다.

## 파일 구성
- `PortArea.cpp` / `.h` — 섬 주변 플레이어 배 입항·출항 감지, PortID 갱신/자동 저장 호출, BP 입항·출항 이벤트.
- `StarizonGameInstance.cpp` / `.h` — 전역 데이터(레벨·경험치, LastPortID, ActiveQuests), 세이브·로드, **교역품 DataTable(FTradeGoodData) 로드·조회**
- `WorldTimeSubsystem.cpp` / `.h` — 게임 내 시간/날짜, `OnGameDayChanged` 델리게이트
- `SaveGameStarizon.cpp` / `.h` — 플레이어 진행 및 MerchantID별 재고/재입고 날짜 저장 스키마 (cpp는 비어 있음, 정상)
- `MainQuestManager.cpp` / `.h` — 챕터1 대사 JSON 순서 관리 (`Initialize()`에서 6개 하드코딩)

## 현재 상태 요약 (2026-08-29)
- `UStarizonGameInstance`가 퀘스트 완료 처리(`TryCompleteQuest`, Fetch/Sell 분기)와 교역품 데이터 조회(FTradeGoodData)의 중심.
- **DataTable**: `DT_TradeGoods` 에셋 `/Game/_Main/06_Data/`에 임포트됨(2026-08-29, 42행). 없으면 MaxStock 50 / BasePrice 10 기본값으로 폴백.
- `WorldTimeSubsystem::AdvanceDays()`가 날짜 강제 진행(리필 트리거) 담당.

---

## 작업 기록

### 2026-10-26 — 프로젝트 코드의 한국어 줄 위 주석 정리 ✅ 완료 했음 (주석)

- 사용자가 엔진 코드를 제외하고 프로젝트 Public/Private 코드 전체에 한국어 설명을 요청했다. 옆 주석보다 보기 편하다는 요청에 따라 각 코드 줄 바로 위에 같은 들여쓰기로 작성했다. 기존에 충분한 한국어 설명이 있는 부분은 살렸다.
- 이 폴더에서는 날짜 진행, 항구 진입·퇴장, 퀘스트 진행과 인벤토리·상인 재고 공동 저장 및 복원의 현행 소스를 읽고 선언·설정값·함수 호출·조건문·반환·중괄호의 역할을 설명했다. 코드 동작에 대한 과거 계획을 현재 구현으로 가정하지 않았다.
- 전체 검사: Public/Private의 .h/.cpp 50개, 코드 5,616줄에서 한국어 위 주석 누락 0, 옆 주석 잔여 0. 설명 추가 직전 원본과 주석/공백을 제외한 C++ 토큰 및 모든 문자열·문자 리터럴이 동일하며 파일별 UTF-8 BOM 유무도 보존됐다. 주석 위치 이동으로 소스 줄 번호는 변경됐다.
- 통 절차 생성·랜덤 보상은 같은 날짜 Items 작업에 포함된 별도의 기능 변경이다. 이번 전체 주석 정리는 그 구현 이후의 원본을 기준으로 검사했으며 다른 폴더의 실행 로직·데이터·로그·프롬프트·에셋 경로를 바꾸지 않았다. 엔진 소스·맵·블루프린트 에셋·Build.cs는 수정하지 않았다.
- Unreal 빌드/UHT/에디터/PIE는 실행하지 않았다. 새 통 생성기까지 포함한 전체 빌드와 별도 Water 시험 맵의 생성·회수는 사용자 확인 대기다. 이전 기능의 미완료 시험도 그대로 남는다.
- 최신 통 구현과 시험 절차: [Items 작업 노트](../Items/_WorkLog.md). 중앙 CLAUDE.md/AI_HANDOFF.md는 읽기 전용이므로 이번 기록은 수정 가능한 폴더별 노트에 남겼다.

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
