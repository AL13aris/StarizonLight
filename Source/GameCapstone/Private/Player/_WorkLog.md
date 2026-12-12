# Player 폴더 작업 노트

> Claude가 이 폴더 작업을 이어서 하기 위한 메모. 사람이 읽어도 됨.
> 이 노트는 `Private/Player/` + `Public/Player/` 전체를 커버함.
> 작업을 시작하기 전에 이 파일부터 읽고, 끝나면 갱신할 것.

## 2026-11-05 — Player 폴더 코드 변경 없음, 관련 상태만 기록

- 오늘 Player 폴더 소스는 수정하지 않았다. `StarizonTypes.h`는 메인 퀘스트 자료형(`EMainQuestTrigger/Objective/Phase`, `FMainQuestStageDef`, `FMainQuestSaveData`) 추가로 바뀌었다 — 상세 [SystemManager 작업 노트](../SystemManager/_WorkLog.md) 2026-11-05 절.
- 이어하기 직후 캐릭터가 수영 상태로 막히던 문제: 원인은 Kingdom PortArea의 `PlayerReturnBox` 위치로 보고, 사용자가 레벨에서 위치를 수정했다. 재시험 결과는 미확인. 수면 이동 코드(`UPlayerSurfaceMovementComponent`)는 변경하지 않았다.
- 전투 중 하선 금지(적 AI 5단계)는 미구현. 구현 시 `PlayerShipPawn::ExitShip` 쪽 가드가 후보다(Ship 노트).

## 2026-10-27 — 인벤토리 출력 명령을 GameInstance 공통 경로로 이동

- ✅ 완료 했음 (코드): 보행·배 탑승 중 같은 콘솔 명령을 사용하도록 PlayerCharacter의 Debug_PrintInventory 선언·구현을 제거하고 UStarizonGameInstance로 옮겼다. 기존 Debug_AddItem / Debug_CompleteQuest / Debug_SkipDay는 유지했다.
- 원인: 배 탑승 시 PlayerController가 PlayerShipPawn을 Possess한다. UE 5.7의 UPlayer::Exec는 현재 Pawn을 조회하므로 캐릭터에만 있던 명령은 배 조종 중 해당 경로에서 실행되지 않는다. GameViewportClient의 GameInstance->ProcessConsoleExec 경로를 로컬 엔진 소스에서 확인했다.
- 데이터: 별도 인벤토리를 만들지 않는다. GameInstance의 UInventorySubsystem에서 ESC UI·저장과 같은 슬롯을 읽는다. 빈 목록에는 '(비어 있음)'을 추가해 미실행과 구분한다.
- 사용자 확인 (이번 변경 전): 통에서 Wheat 10개와 8개 회수, 인벤토리 18개 증가 및 Saved Wheat x18 로그, ESC 인벤토리 표시 확인. 제공된 빈 인벤토리 로그는 통 회수 전 출력이었다. 이번 명령 이동의 런타임 성공 증거로 사용하지 않는다.
- 검증: 선언·구현의 단일 소유자와 기존 서브시스템 참조, 제거·삽입 경계 및 UTF-8/CRLF를 확인했다. 별도 읽기 전용 검토에서도 차단급 문제는 발견되지 않았다. AI 빌드/UHT/에디터/PIE 실행 없음.
- 다음: UFUNCTION 소유 클래스가 변경됐으므로 사용자 에디터 종료 → Development Editor/Win64 전체 빌드 → 재실행. 보행 및 배 탑승 상태에서 Debug_PrintInventory를 입력하고 회수 전후 수량을 ESC UI와 비교한다. 통 밀도 4개·최소 간격 2500cm도 함께 PIE 확인 대기.
- 관련: [공통 명령 구현](../SystemManager/StarizonGameInstance.cpp), [SystemManager 작업 노트](../SystemManager/_WorkLog.md), [통 생성 작업 노트](../Items/_WorkLog.md).

## 2026-10-05 작업 계획 — 인벤토리 UI 마무리와 해상 회수 루프

- 기록/종료: 2026-10-04. 사용자 요청으로 내일 UI 잔여 문제 → 골드 표시 → 배에서 통 회수 → 퀘스트 일반 플레이 루프를 진행하도록 정리했다. 이번 작업은 문서 갱신만 완료. C++/에셋 변경, AI 빌드/UHT/PIE 없음.

### 이번 세션의 UI 상태

- 대상: BP_StarizonPlayerController, WBP_EscMenu1, WBP_InventorySlot. 원본 WBP_EscMenu와 복사본 WBP_EscMenu1을 혼동하지 않는다. 마지막 생성 노드에는 WBP_EscMenu1이 사용됨.
- 슬롯 구조는 Size Box → Border → Overlay → Img_ItemIcon / Txt_ItemName / Txt_Quantity. 그림 위 왼쪽 위 이름, 오른쪽 아래 수량을 겹쳐 표시한다. 180×180 정사각형으로 조정 안내 후 런타임 크기 변화 확인. SetItemData(Text ItemName, Integer Quantity, Texture2D ItemIcon)의 Brush/두 SetText 배선은 사용자 화면으로 확인했고 Match Size=false를 유지한다.
- 아이콘 조회: ItemIconMap(Name → Texture2D Object Reference)의 Find Key=ItemID. 표시명은 GI.GetItemDisplayName, 수량은 FItemSlot.Quantity. gold 및 Quantity<=0은 아이템 칸에서 제외한다. 42종 전체 매핑/누락 아이콘 대체 표시는 미확인.
- RefreshInventory: ClearChildren → 필요한 참조 준비 → SlotIndex=0 → GetAllItems ForEach → 필터 True → CreateWidget → SetItemData → AddChildToUniformGrid → SlotIndex+1. Row=정수 SlotIndex/3, Column=SlotIndex%3. 사용자 화면의 %1과 증가 누락을 지적한 뒤 사용자가 “나란히 표시”된다고 확인했다. 3열 전체/다음 줄/긴 목록 스크롤은 별도 확인.
- 메뉴 Construct → RefreshInventory 호출 화면은 확인했다. OnInventoryChanged의 UI 구독/해제는 아직 연결 확인이 없다. 메뉴를 열어둔 상태의 변경과 재열기 갱신을 구분한다.
- 프레임 겹침: InventoryBorder의 Slot(Horizontal Box Slot).Padding.Left=50 적용 후 사용자 실행 화면에서 목록이 프레임 안으로 들어옴. 안쪽 여백은 기존 80/70/40/50에서 Left60 비교를 안내했고 최종 저장값은 미확인. InventoryBorder.Content.Padding과 InventoryScroll의 Slot(Border Slot).Padding은 연동되며 이중 여백으로 계산하지 않는다. Desired Size Scale 1.35→1.0은 비교 안내였으며 이것이 원인이었다고 확정하지 않는다.
- ESC 기본 토글은 EscMenuRef 유효성 검사 → 없으면 생성/참조 저장/Viewport 추가, 있으면 제거/참조 None. 열 때 GameAndUI+커서 true, 닫을 때 GameOnly+커서 false로 안내했고 사용자 “잘되고” 보고. 보행/배 각각과 설정 창 복귀까지 전체 통과한 것으로 확대하지 않는다.

### 내일 먼저 할 일

- [x] **퀘스트/인벤토리 ESC 충돌 해결 — 사용자 완료 확인(2026-10-04).** 사용자가 해당 수정·확인 항목을 인용해 “이건 했어”라고 명시했다. 컨트롤러 ESC 앞단에서 WBP_QuestProposal1을 검사해 있으면 CloseDialogue만 호출, 없으면 기존 인벤토리 토글로 연결하는 작업을 완료로 기록한다. 마지막 수정 전 화면의 배열 Length>0 → Condition 및 True → CloseDialogue 누락은 당시 진단 이력이다. AI의 별도 실행 검증은 없으며, 내일 첫 미완료 작업은 아래 Txt_Gold 표시다. 자세한 흐름은 ../NPC/Blueprint_WorkLog.md 최신 항목.
- [ ] Txt_Gold 추가/IsVariable 체크 → InventorySubsystem.GetItemCount(gold) → FormatText("보유 골드: {Gold}") → SetText. RefreshInventory의 반복문 밖에서 한 번 갱신한다. gold는 기존 인벤토리 화폐로 AddItem 시 bIsTradeGood=false이며 별도 TradeGoods 행이 필요하지 않다. GetItemCount에 없으면 0 반환. 지금은 안내 단계다.
- [ ] GetDurabilityText의 None 참조(배 Cast 결과와 GetComponentByClass)를 실제 그래프로 점검한다. 보행 중 Pawn을 바로 ShipBase로 간주하지 않고 플레이어 소유 배의 올바른 참조를 찾아 유효성 검사 후 CombatComponent를 조회한다. 참조가 없으면 -- 등 미확인 표시. 현재 0/0을 실제 체력으로 단정하지 않는다.
- [ ] ShipRank 표시 데이터 원점 확인, Cannonball 보유량 연결. 맨 아래 0은 속도라는 사용자 설명을 유지한다. 포탄 발사 시 소비는 UI 조회와 별도로 미구현 범위를 확인한다. 속도 표시는 당장 필수가 아니며 숨김 후보(적용 확인 없음).
- [ ] 3개 이상 다른 품목, 4번째 다음 줄, 화면 높이를 넘는 목록 스크롤, 빈 상태, 재열기 수량/골드, 설정 창 왕복 후 커서/입력을 확인한다.
- [ ] 인벤토리 변경 시 UI 갱신 필요 경로를 연결한다. 기존 OnInventoryChanged 자동 저장과 별개이며, UI 전용 진행 수량 사본을 만들지 않는다.
- [ ] 해상 통은 배로 접근 후 키로 획득하여 기존 AddItem 경로에 들어오게 한다. 기존 자동 저장·메뉴 조회로 이어지고 중복 지급을 방지한다. 상세 입력 우선순위/소진 정책은 ../Ship/_WorkLog.md 최신 계획을 따른다.

### 내일 완료 기준

디버그 지급 없이 퀘스트 수락 → 출항 → 배에서 통 회수 → UI 확인 → 귀항/제출 → 골드·재고 반영 → 다음 항해까지 한 번 완료. 획득 후/제출 후 종료와 이어하기로 수량·골드·퀘스트 상태를 비교한다. 통의 소진/재생성 저장은 별도 정책과 시험으로 판단한다.

같이 볼 것: ../../CLAUDE.md, ../../AI_HANDOFF.md, ../NPC/Blueprint_WorkLog.md, ../Ship/_WorkLog.md.

## 2026-10-04 — 필드 획득 방향 구체화: 배에서 부유 통·박스 회수 (계획, 구현 미시작)

- 사용자 후속 방향: 물품은 바다에 둥둥 떠 있는 통/박스 형태이며 배가 가까이 가면 상호작용으로 획득한다. 배 조종 상태에서 회수하고 플레이어의 기존 InventorySubsystem에 내용물을 추가하는 흐름으로 계획한다.
- 플레이 흐름: 퀘스트 수락 → 출항 → 해상 부유물 접근 → 회수 안내 → 상호작용 입력 → 내용물 지급/획득 안내/인벤토리 UI·저장 반영 → 귀항/제출 → 보상·다음 항해.
- 구현 전 확인: 기존 통/박스 에셋·획득 액터 유무, 수면 높이/흔들림 표현, 배 기준 회수 범위, 여러 부유물 중 대상 선택. 지급 품목/수량, 일회성·재생성 및 획득 상태 저장 정책은 아직 미정. 첫 시험 내용물로 Wheat/Cloth를 제안했으나 품목 구성을 확정한 것은 아님.
- 현재 코드 근거: PlayerShipPawn.cpp에서 IA_Interact의 Started를 HandleExitShip에 바인딩하며 HandleExitShip은 ExitShip을 호출한다. 따라서 배에서 회수 기능을 추가할 때 하선과 입력 충돌을 처리해야 한다.
- 제안(미구현): 회수 가능한 대상이 있으면 회수 우선, 없으면 기존 하선 경로. 한 입력에 회수/하선 동시 실행 금지, 부유물 중복 지급 방지, 획득 성공 후 대상 제거/비활성화. 실제 조작 방식은 구현 때 확인한다.
- UI는 육상/배 조종 양쪽에서 같은 인벤토리 데이터를 표시하고 닫을 때 현재 조종 대상의 입력을 복구한다. 항해 중 UI를 열 때 정지 여부 등 세부 정책은 미정.
- 다음 시작 순서: 기존 UI 확인·인벤토리 UI부터 → 배 상호작용 분기와 부유물 회수 → 디버그 지급 없는 획득/제출/재실행 반복 시험. 새 파일/에셋이 필요하면 사용자 생성 절차를 따른다.
- 이번 후속은 CLAUDE.md/AI_HANDOFF.md 및 Player/Ship 기존 작업 노트만 수정. 소스/에셋 구현·빌드·PIE 없음. 같이 볼 것: ../Ship/_WorkLog.md 및 ../../AI_HANDOFF.md.

## 2026-10-04 — 다음 작업 인수인계: 인벤토리 UI·필드 획득 (계획, 구현 미시작)

- 사용자 요청: 상인 재고 저장 검증까지 마무리하고, 다음에 플레이어 인벤토리 UI와 필드에서 물품을 구하는 기능으로 플레이 반복을 연결한다. 이 절은 다음 작업 계획이며 신규 UI/획득 기능 완료 기록이 아니다.
- 현재 코드 확인: InventorySubsystem에 AddItem/RemoveItem/GetItemCount/GetAllItems/OnInventoryChanged 존재. AddItem은 유효 ItemID/양수 수량일 때 기존 슬롯 누적 또는 새 슬롯 추가 후 변경 알림을 보낸다. GI가 변경 알림을 받아 기존 자동 저장을 예약한다. GetItemDisplayName는 교역품 한글명을 반환한다.
- UI 최소 범위: 기존 인벤토리 관련 에셋 확인 → 열기/닫기 → 이름/수량/보유 골드/빈 상태 표시 → 열 때 현재 데이터 조회 및 변경 이벤트 갱신 → 닫은 뒤 입력 복구. 이벤트 구독/해제와 중복 창 방지 포함. 아이콘 등 시각 리소스는 기존 에셋 확인 후 결정.
- 필드 획득 최소 범위: 기존 획득/상호작용 구현 확인 → Wheat/Cloth 획득 대상 후보 배치 → 일반 상호작용으로 InventorySubsystem.AddItem → 획득 안내/대상 상태 변경 → 기존 저장 연결. 지급량/일회성 또는 재생성/고갈 상태 저장은 구현 전 결정하고 획득 중복을 막는다. 필요한 새 클래스/에셋은 사용자가 만드는 절차 유지.
- 목표 시험: 디버그 명령 없이 수락 → 필드 획득 → UI 확인 → 제출/보상 → 다음 방문·날짜/재고 조건의 제안 → 반복. 중간 종료/이어하기 후 인벤토리와 획득 대상 상태가 정한 정책에 맞는지 확인.
- 선행 검증: 아이템 추가 자동 저장 및 Fetch 제출 후 플레이어 Wheat 149/gold 408, 상인 Wheat 20/Cloth 2의 재실행 보존, 후속 Cloth 4개 제안은 사용자 로그 근거가 있다. 상인 천 보상/제출·Sell·날짜 리필·실패·새 게임·패키징은 별도 대기.
- 같이 볼 것: ../../CLAUDE.md, ../../AI_HANDOFF.md, ../SystemManager/_WorkLog.md, ../NPC/_WorkLog.md. 이번 후속은 기존 문서 3개만 갱신, 소스/에셋 구현·빌드·PIE 없음.

## 2026-09-30 — 수면 이동과 해상 승선 연결 ✅ 완료 했음 (코드), 빌드·PIE 대기

- 사용자 선택: 수면에 떠서 기존 이동 키로 움직이고, 배 옆에서 기존 상호작용 키로 탑승. 잠수/익사/수영 애니메이션은 이번 구현 범위가 아니다.
- 기존 PlayerCharacter.h/.cpp 안에 UPlayerSurfaceMovementComponent를 추가하고 APlayerCharacter의 기본 CharacterMovement 클래스로 지정했다. 새 파일·에셋 없음. 부모 이동 기능을 유지하며 WaterBody가 감지된 수면 이동만 PhysSwimming으로 처리한다.
- WaterBodyComponent 목록을 1초 간격으로 갱신한다. 실제 WaterBody 충돌 영역 안인지 확인하고 TryQueryWaterInfoClosestToWorldLocation(ComputeLocation|IncludeWaves)의 유효 결과/ExclusionVolume을 검사한다. 표면 조회만으로 육지·물 경계 밖을 바다로 취급하지 않는다. 물 충돌이 Query 가능한 상태여야 한다.
- 충분히 잠기면 MOVE_Swimming으로 전환, 기존 카메라 Yaw 기반 WASD는 수평 입력으로 재사용한다. 수면 높이에서 캡슐 반높이 × SurfaceImmersionRatio만큼 아래에 중심을 유지하도록 제한된 속도로 접근한다. 실제 캡슐 Sweep/Slide/StepUp으로 벽을 검사하고, 얕은 보행 바닥에서는 Walking/물 영역 밖에서는 Falling으로 복귀한다. 캐릭터 Simulate Physics나 별도 PhysicsVolume을 요구하지 않는다.
- 기본값: MaxSwimSpeed=250 cm/s, BrakingDecelerationSwimming=400, SurfaceImmersionRatio=0.4, SurfaceFollowRate=4, MaxSurfaceVerticalSpeed=300 cm/s. 실제 BP에서 기존 값이 덮어쓸 수 있으므로 CharacterMovement 디테일의 Swimming/Surface 설정을 확인한다.
- 로컬 조종 캐릭터만 자동 수면 전환. 숨김/충돌 해제/Movement None인 탑승 캐릭터, 항구 복귀 보류 상태는 전환 제외. 배 갑판에서 정상 보행 중일 때도 파도만으로 수영에 진입하지 않는다.
- 수영 중 Interact는 APlayerShipPawn.CanBoardFromWater로 유효한 후보를 고른 뒤 기존 OnInteract 인터페이스 호출. 그 외 상호작용은 기존 150cm 감지 구체/대상 선택 유지. 해상 탑승 박스는 일반 상호작용 감지 범위를 늘리지 않는다.
- 수정 전 쓰기 가능/해시 확인. 기존 줄바꿈/BOM 및 무관한 소스 보존. 로컬 UE 5.7 Water 조회/이동 API와 선언·호출 관계 정적 대조. 컴파일/UHT/PIE와 수영 AnimBP 연결은 미검증; 수영 동작이 확인됐다고 기록하지 않는다.
- 사용자 적용: 에디터 종료 → Development Editor/Win64 전체 빌드 → 재실행. BP_PlayerCharacter의 CharacterMovement가 PlayerSurfaceMovementComponent로 반영되었는지 확인. 배의 WaterBoardingArea/DisembarkPoint 설정은 ../Ship/_WorkLog.md 같은 날짜 기록 참조.
- 사용자 시험: 육지 이동/시점 → 바다 진입 → 입력 없이 수면 유지 → WASD/시점 → 얕은 해안 보행 복귀 → 배 접근/상호작용 → 조종/갑판 하차 → 반복. 로그 [PlayerWater] Surface swimming/Walking/Left water 및 [ShipBoard] fromWater=true 확인. 높은 부두로 자동 기어오르는 기능은 없다.
- 이전 항구 복귀 박스/화살표 작업의 전체 빌드·PIE도 아직 대기 중이며 이 변경으로 검증 완료가 되지 않는다.

## 2026-09-18 — 마무리 문서 저장 재확인 ✅ 완료 했음 (문서)

- 사용자 재요청에 따라 기존 마무리 기록이 저장되어 있음을 확인하고 CLAUDE.md·AI_HANDOFF.md의 최신 확인 날짜를 갱신했다.
- 2026-09-16 기능 결과와 2026-09-17 문서 정리 이력은 보존했다. 완료 기능, 사용자 확인 범위, 남은 조준·파도·패키징 검증 상태는 그대로다.
- 네 문서의 UTF-8 읽기와 코드 블록 짝을 확인했다. 소스·에셋 수정, 파일 생성, 빌드·PIE 실행은 하지 않았다.

## 2026-09-17 — 중단된 문서 마무리 재개 ✅ 완료 했음 (문서)

- 2026-09-16 탑승·하차 결과를 Ship 작업 기록 및 CLAUDE.md·AI_HANDOFF.md와 대조해 마무리했다. 이전 기록은 보존했다.
- 정적 확인: PlayerCharacter.cpp의 상호작용 시 겹친 액터 재조회와 OnOverlapEnd의 IsOverlappingActor 조건, 임시 ShipInteract 로그가 현재 코드에 남아 있다.
- 정상 탑승·하차는 이전 사용자 테스트 결과다. 반복 Possess Success는 사용자의 수동 반복 테스트이며, 자동 하차의 증거로 해석하지 않는다. 근본 원인 재현·확정과는 구분한다.
- 남은 작업: 필요 시 ShipInteract/ShipBoard 임시 로그 정리. 오늘 소스 변경이나 새 빌드·PIE 검증은 하지 않았다. 빌드는 계속 사용자 담당이다.
- 연관 기록: ../Ship/_WorkLog.md의 최신 요약 및 ../../AI_HANDOFF.md 15절. 사용자 체크아웃 후 기존 문서만 수정했고 새 파일은 만들지 않았다.

## 2026-09-16 — 세션 마무리 / 탑승·하차 사용자 정상 확인 ✅ 완료 했음

- 사용자 로그: [ShipInteract] Input에서 target=BP_PlayerShipPawn, [ShipBoard] OnInteract, Possess result=Success 확인.
- 반복된 성공 로그는 사용자의 수동 탑승·하차 반복 테스트였음. 이후 탑승과 갑판 하차 모두 정상이라는 사용자 확인을 받음. 자동 하차로 추정해 추가 매핑/입력 차단 코드를 넣지 않았음.
- 현행 Interact: InteractionDetector의 overlapping actors 재조회, 유효한 기존 대상 우선, 없으면 인터페이스 구현 액터 중 가까운 피벗 선택. OnOverlapEnd: 다른 컴포넌트와 여전히 겹치면 대상 유지.
- 근본 원인을 재현해 확정한 것은 아님. 코드 보완 후 사용자 기능 확인이라는 범위로 기록.
- 관련 Ship 작업: 상대 발 위치 저장/갑판 캡슐 검사와 DisembarkPoint, CharacterMovement 복구. Private/Ship/_WorkLog.md 참고.
- [ ] 임시 ShipInteract/ShipBoard 로그는 아직 남아 있음. 정리 후속이며 이번 문서 마무리에서 코드 변경 없음.
- 빌드는 사용자 담당. PlayerCharacter.cpp 및 이 기록은 쓰기 가능 상태에서 수정했음. 새 파일 없음.

> 아래 항목은 중간 기록이며 검증 대기 상태는 위 사용자 확인으로 갱신되었다.

## 2026-09-16 — 탑승 무반응 조사·상호작용 대상 재확인 (코드 완료, 사용자 빌드·재검증 대기)

- 사용자: 탑승 키를 눌러도 캐릭터·카메라 모두 무반응. 원인 아직 확정 아님.
- PlayerCharacter.cpp 읽기 전용 해제를 사용자에게 요청하고 쓰기 가능 상태 확인 후 수정.
- Interact에서 InteractionDetector의 현재 OverlappingActors를 조회. 유효한 기존 대상이 여전히 겹치면 유지하고, 없으면 인터페이스를 구현하는 겹친 액터 중 가장 가까운 액터 피벗을 선택. 감지 범위 밖 대상을 강제로 호출하지 않음.
- OnOverlapEnd는 같은 액터의 다른 컴포넌트와 아직 겹쳐 있으면 CurrentInteractable을 유지. 다중 컴포넌트 배에서 한 컴포넌트 EndOverlap으로 대상이 사라지는 경로 보완.
- 임시 진단: [ShipInteract] 입력/겹친 수/대상/대상 없음 시 액터 목록. [ShipBoard] 배 OnInteract 도달/거부 사유/컨트롤러 없음/Possess 결과. BoardedPlayer 가드는 IsValid로 변경.
- 다음: 빌드 후 1회 탑승 시도, Output Log의 ShipInteract 및 ShipBoard 로그 확인. 입력 로그 없으면 Input Mapping, target=None이면 거리·GenerateOverlapEvents·충돌 응답, 배 이벤트 없으면 BP override 경로 확인. 해결 후 임시 진단 로그 정리.
- 실제 반응/빌드 미검증. 빌드는 사용자 담당. 새 파일 없음. Player와 Ship 작업 기록을 함께 참고.

## 파일 구성
- `PlayerCharacter.cpp` / `.h` — 플레이어 캐릭터. Enhanced Input, 오버랩 기반 상호작용(`CurrentInteractable`), Move/Look/Interact/Jump
- `InventorySubsystem.cpp` / `.h` — 인벤토리 단일 진실 공급원(`UGameInstanceSubsystem`). Add/Remove/GetItemCount/GetTradeGoods/GetAllItems/SetAllItems, `OnInventoryChanged` 델리게이트
- `Interactable.cpp` / `.h` — `IInteractable` 인터페이스 (`OnInteract(AActor* InstigatorActor)`, BlueprintNativeEvent). cpp 비어 있음, 정상
- `StarizonTypes.cpp` / `.h` — 공용 USTRUCT/UENUM (`FItemSlot`, `FQuestData`, `EQuestType`, `EQuestState`, `FMerchantInventory`, `FDialogueLine`, **`FTradeGoodData : FTableRowBase`**). `#include "Engine/DataTable.h"`. cpp에는 `FMerchantInventory::RefillOnArrival()`만

---

## 작업 기록

### 2026-10-26 — 프로젝트 코드의 한국어 줄 위 주석 정리 ✅ 완료 했음 (주석)

- 사용자가 엔진 코드를 제외하고 프로젝트 Public/Private 코드 전체에 한국어 설명을 요청했다. 옆 주석보다 보기 편하다는 요청에 따라 각 코드 줄 바로 위에 같은 들여쓰기로 작성했다. 기존에 충분한 한국어 설명이 있는 부분은 살렸다.
- 이 폴더에서는 인벤토리 변경 알림, 플레이어 이동·수면 판정·상호작용과 공용 자료형의 현행 소스를 읽고 선언·설정값·함수 호출·조건문·반환·중괄호의 역할을 설명했다. 코드 동작에 대한 과거 계획을 현재 구현으로 가정하지 않았다.
- 전체 검사: Public/Private의 .h/.cpp 50개, 코드 5,616줄에서 한국어 위 주석 누락 0, 옆 주석 잔여 0. 설명 추가 직전 원본과 주석/공백을 제외한 C++ 토큰 및 모든 문자열·문자 리터럴이 동일하며 파일별 UTF-8 BOM 유무도 보존됐다. 주석 위치 이동으로 소스 줄 번호는 변경됐다.
- 통 절차 생성·랜덤 보상은 같은 날짜 Items 작업에 포함된 별도의 기능 변경이다. 이번 전체 주석 정리는 그 구현 이후의 원본을 기준으로 검사했으며 다른 폴더의 실행 로직·데이터·로그·프롬프트·에셋 경로를 바꾸지 않았다. 엔진 소스·맵·블루프린트 에셋·Build.cs는 수정하지 않았다.
- Unreal 빌드/UHT/에디터/PIE는 실행하지 않았다. 새 통 생성기까지 포함한 전체 빌드와 별도 Water 시험 맵의 생성·회수는 사용자 확인 대기다. 이전 기능의 미완료 시험도 그대로 남는다.
- 최신 통 구현과 시험 절차: [Items 작업 노트](../Items/_WorkLog.md). 중앙 CLAUDE.md/AI_HANDOFF.md는 읽기 전용이므로 이번 기록은 수정 가능한 폴더별 노트에 남겼다.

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
