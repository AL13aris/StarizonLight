# Blueprint 작업 노트 — 상인 퀘스트 대화 UI

> 최초 작성: 2026-09-24. 최신 갱신: 2026-10-04, 퀘스트/인벤토리 ESC 충돌 해결의 사용자 완료 확인 및 골드 표시부터 재개하는 2026-10-05 계획 기록.
> 대상: `BP_MerchantTestNPC`, `WBP_QuestProposal1`, 연동되는 `Private/NPC` / `Public/NPC` C++.
> 근거: 사용자가 제공한 Blueprint 스크린샷·PIE 화면·로그·명시적 설명, 작성 시 재확인한 C++ 코드.
> 이 문서 작성 중 C++ / .uasset / .umap 변경, Unreal 빌드·UHT·PIE 실행은 하지 않았다.

## 2026-10-05 작업 계획 — 인벤토리 UI 마무리와 해상 회수 루프

- 2026-10-04 종료 기록. 이번에는 사용자 Blueprint 작업 결과와 내일 순서를 기존 문서에만 추가했다. C++/BP 에셋 변경이나 AI 빌드·PIE는 없음.

### 퀘스트/ESC 입력 충돌 — 사용자 완료 확인(2026-10-04)

- 사용자 재현: 퀘스트 창을 연 상태에서 ESC를 누르면 인벤토리가 겹쳐 뜨고, 인벤토리를 닫은 뒤 퀘스트 창을 닫을 수 없음.
- 기존 인벤토리 닫기의 SetInputModeGameOnly + ShowMouseCursor=false가 남아 있는 대화창의 입력을 막는 경로가 유력하다. 현재 대화창 최종 그래프를 재확인하지 않았으므로 모든 원인이 확정됐다고 쓰지 않는다.
- 현재 C++ BaseNPC::ZoomToNPC는 소유 컨트롤러로 위젯 생성, OnDialogueWidgetCreated 호출 후 AddToViewport를 수행하며 열린 위젯을 NPC별로 보관한다. 커서/입력 모드 관리는 BP 쪽이다.
- 안내한 수정 위치: BP_StarizonPlayerController의 Escape.Pressed와 기존 IsValid(EscMenuRef) 사이.
  1. Get All Widgets Of Class: WidgetClass=WBP_QuestProposal1, TopLevelOnly=true.
  2. FoundWidgets → Length → >0 → Branch.Condition.
  3. True → FoundWidgets의 GET(0)을 Target으로 기존 CloseDialogue 호출 후 종료.
  4. False → 기존 IsValid(EscMenuRef)의 인벤토리 열기/닫기.
- 마지막 사용자 화면에서 확인한 것: GetAllWidgets → Branch 실행선, TopLevelOnly 체크, FoundWidgets → GET(0) → CloseDialogue.Target, False에서 기존 흐름 방향으로 나가는 실행선.
- 수정 전 마지막 화면에서 빠진 것: **Length > 0 → Condition(당시 상수 true), True → CloseDialogue의 흰색 실행선.** 두 연결 추가를 안내한 뒤, 사용자가 이 수정·확인 항목 전체를 인용해 “이건 했어”라고 명시했다. **[x] 퀘스트/인벤토리 ESC 충돌 항목 완료(사용자 확인).** 최종 그래프/실행을 AI가 별도로 검증한 것은 아니다.
- 배열 GET(0)을 사용하는 닫기 호출은 Length>0의 True 경로에서만 실행한다. CloseDialogue 뒤에 인벤토리 토글을 이어 한 번의 ESC로 둘 다 실행하지 않는다. 조회는 ESC 때 수행하며 Tick에 연결하지 않는다.
- 기존 CloseDialogue는 커서 false → GameOnly → RemoveFromParent(Self)로 기록돼 있다. 화면 닫기는 수락/거절/제출과 구분하며 ESC에서 AcceptCurrentOffer/RejectCurrentOffer/SubmitAcceptedQuest를 호출하지 않는다.
- 사용자 완료 확인 범위: 퀘스트 창이 열려 있으면 ESC로 그 창부터 닫기, 퀘스트 창이 없으면 인벤토리 열기/닫기, 마우스·게임 조작 복귀를 포함한 안내 항목. 이 ESC 충돌을 내일 미완료 작업으로 다시 요구하지 않는다. X 버튼/기존 수락·제출 및 별도 설정 창 왕복은 관련 변경 시 회귀 확인하고, 내일 첫 작업은 WBP_EscMenu1의 골드 표시다.

### 골드 표시와 내일 일반 플레이 연결

- gold는 InventorySubsystem의 화폐 항목이며 Fetch 성공 시 AddItem(gold, GoldValue, false), Sell 결제 시 GetItemCount/RemoveItem으로 처리된다. DT_TradeGoods 행 누락을 곧바로 저장 오류로 판단하지 않는다.
- WBP_EscMenu1의 아이템 칸은 gold를 필터링한다. 별도 Txt_Gold에 GetItemCount(gold)를 표시하는 작업은 안내만 했고 구현 확인 없음.
- 내일은 UI 오류 확인/골드 표시 후 바다에 둔 통에서 물품을 구해 귀항·제출하는 흐름을 연결한다. 초기 Wheat/Cloth 배치로 실제 제안 물품을 구할 수 있게 하고 디버그 아이템 지급 없이 보상까지 확인한다.
- 상인 재고 저장/복원 및 재실행 후 후속 품목 변경은 앞선 로그 근거와 별개로 유지한다. 새 통 회수와 전체 반복 루프를 통과로 표시하지 않는다.
- 같이 볼 것: ../Player/_WorkLog.md, ../Ship/_WorkLog.md, ../../AI_HANDOFF.md.

## 이전 시작점 — 2026-09-25 제출 버튼 연결

**현재 C++는 재대화 자동 완료를 제거하고 제출용 API를 추가했다. SubmitButton과 새 함수 노드의 실제 배선을 사용자 화면에서 확인했으며, 사용자는 제출 완료 후 다시 말을 걸어도 완료 문구가 유지된다고 확인했다.** 전체 빌드 절차/로그는 별도로 제공되지 않았고 AI 빌드·PIE는 없다. 아래 9월 24일 기록의 재대화 자동 완료 설명은 과거 동작이다.

### 최신 PIE 로그 — Q04 Fetch 성공 조건 (2026-09-25)

- 환경: 사용자 Unreal Editor PIE, LV_MainMap, Kingdom, 테스트 상인01, Visit=1. 빌드 식별자·전체 빌드 로그는 미제공. 퀘스트 ID는 `테스트 상인01_926480`, 요구는 Wheat 17개, 보상은 gold 136개다.
- 재현: 제안 수락 → Debug_PrintInventory 빈 목록 → Debug_AddItem Wheat 17 → Wheat x17 확인 → 상인 재대화 및 제출 → 거래/Submitted 로그 → Debug_PrintInventory에 gold x136만 남음.
- **통과한 세부 조건:** 새 제출 흐름에서 플레이어 Wheat 17→0, gold 0→136. 제공된 발췌에는 해당 퀘스트의 Submitted 성공 로그가 1회 있다. Q04 전체 통과나 반복 제출 차단까지 뜻하지 않는다.
- 상인 `재고 갱신(Fetch+): Wheat → 20` 로그 확인. 거래 전 재고는 이번 발췌에 없으므로 정확한 재고 차이는 미검증이다. 과거 8월 기록의 초기 재고를 이번 시험의 초기값으로 사용하지 않는다.
- 이후 Wheat가 다시 17개가 된 것은 두 번째 Debug_AddItem 호출 결과다. 그 뒤 추가 제출 없이 PIE를 종료했으므로 중복 제출 시험은 아니다.
- `Loading model` 503 응답 → 1회 재시도 → 재시도 소진 → 템플릿 제안 생성 확인. Q05 실패 처리의 한 사례이며 성공한 LLM 생성이나 Q11/Q12 속도 정책 검증은 아니다.
- 커서 true/false와 입력 캡처 모드 전환 로그는 확인했다. 실제 이동·카메라 복귀와 디스크 저장/재실행 복원은 별도 확인한다. 디버그 아이템 지급은 Q01의 일반 플레이 물품 확보 시험을 대신하지 않는다.
- 다음 시험: 새 Fetch 퀘스트에서 요구량보다 1개 부족하게 준비 → 제출 실패 이유/Accepted 유지/물품·골드·재고 불변 → 1개 보충 후 성공. 새 제안의 물품과 요구량을 확인하고 진행한다.

### 이전 확인 — 제출 후 완료 안내 및 재대화 유지
- SubmitButton은 기존 버튼을 복사해 같은 Horizontal Box의 세 번째 자식으로 생성했다. CloseButton은 그 박스 밖에 있다. 예/아니오를 Collapsed로 바꾸면 슬롯 공간도 사라지며, 복사된 Render Transform 값은 별도로 유지된다. 최종 제출 버튼 위치의 실행 화면은 별도 확인 대상이다.
- 사용자 그래프에서 `OnClicked(SubmitButton) → IsValid(MerchantRef) → SubmitAcceptedQuest → Branch(Return Value)`를 확인했다. 입력은 MerchantRef / DisplayedQuestID / DisplayedVisitSerial. 유효하지 않은 참조는 CloseDialogue로 연결했다.
- 후속 그래프에서 True → RefreshDialogue, False → RefreshDialogue → QuestDescription.SetText를 확인했다. FailReason → ToText(String) → InText 연결로 고정된 수량 부족 문구를 실제 실패 사유로 교체했다. 실패 조건의 실행 결과는 아직 별도 확인되지 않았다.
- 사용자가 제출 직후 `현재 표시할 퀘스트가 없습니다.`가 표시된다고 보고했다. 전체 그래프에서 Completed 검사 Branch의 실행 입력이 가운데 Proposed 경로에 잘못 연결되어 있었고, 맨 아래 빈 퀘스트 경로는 SubmitButton 숨김에서 끝나는 것을 확인했다.
- 실행선을 **맨 아래 빈 퀘스트 경로의 SubmitButton.SetVisibility(Collapsed) → Completed 검사 Branch**로 옮긴 후속 화면을 확인했다. MerchantRef.OfferState == Completed 비교 및 True 완료 문구 / False 퀘스트 없음 문구의 Target은 모두 QuestDescription이다.
- 사용자 최종 확인: **“완료하고 말을 걸면 완료 문구가 유지되”**. 같은 입항 중 완료 후 재대화 문구 유지에 대한 확인이다. 출항/재입항, 저장 후 재실행, 물품·골드·상인 재고의 정확한 증감 및 중복 보상까지 확인된 것으로 확대하지 않는다.
- 이 후속 기록은 기존 Markdown 4개만 갱신했다. C++/BP 에셋 직접 수정 및 AI 빌드·PIE 실행은 하지 않았다.

### 이번 사용자 자료에서 확인한 것
- X 버튼 배경 투명화 완료 보고와 런타임 X 표시 확인. CloseDialogue 클릭 배선/커서 복귀까지 이 화면만으로 확정하지 않는다.
- RefreshDialogue의 UpdateQuestDetails 뒤에 Quest State == 수락됨,잠금(Accepted) 분기, True 수락 안내/예·아니오 Collapsed, False 기존 대사/Visible 배선을 확인했다.
- 초기에는 요구 물품을 가지고 재대화한 화면에서 수락 안내 또는 Designer 기본 `Quest Description`과 퀘스트 없음 안내가 혼재했다. 이후 위 최신 확인의 Completed 분기 배선 수정 및 완료 후 재대화 문구 유지 보고를 받았다.
- 기존 코드는 재대화 시 거래를 시도했지만 해당 실행의 최종 물품/골드/재고 변화는 이번 이미지로 확인되지 않는다. 제출 버튼 방식에 대한 사용자 요청 후 C++를 변경했다.

### 1. 사용자 전체 빌드 후 버튼 생성
1. UFUNCTION 추가: 사용자 에디터 저장·종료 → Development Editor / Win64 전체 빌드 → 에디터 재실행. Live Coding만으로 새 노드가 노출됐다고 가정하지 않는다.
2. `WBP_QuestProposal1` Designer에 기존 버튼 구성과 맞춰 `SubmitButton` 추가, 자식 Text=`제출`, Is Variable 체크, 기본 Visibility=Collapsed.
3. CloseButton은 거래 버튼 컨테이너 바깥에 두고 계속 Visible. GameAndUI 포커스는 CloseButton을 사용한다.

### 2. RefreshDialogue의 가시성

| 조회 상태 | QuestDescription | QuestDetails | 예 / 아니오 | SubmitButton | X |
|---|---|---|---|---|---|
| 유효 Quest, Accepted | 수락 안내 | 기존 UpdateQuestDetails | Collapsed | Visible | Visible |
| 유효 Quest, Proposed | 기존 QuestText | 기존 UpdateQuestDetails | Visible | Collapsed | Visible |
| 빈 Quest, OfferState=Completed | 퀘스트를 완료했습니다. | 빈칸 | Collapsed | Collapsed | Visible |
| 빈 Quest, 그 외 | 상태 안내(우선 현재 표시할 퀘스트가 없습니다.) | 빈칸 | Collapsed | Collapsed | Visible |

- 이미 연결한 Accepted True 경로 뒤 `SubmitButton.SetVisibility(Visible)` 추가. 기존 False(Proposed) 뒤 `SubmitButton.SetVisibility(Collapsed)` 추가.
- **첫 번째 Branch(Quest ID != None)의 False**는 `DisplayedQuestID=None → DisplayedVisitSerial=-1 → QuestDetails.SetText(빈칸) → 예/아니오/제출 Collapsed`로 연결한다.
- 그 뒤 MerchantRef에서 Offer State를 읽어 **EMerchantOfferState.Completed**와 비교한다. True는 QuestDescription에 `퀘스트를 완료했습니다.`, False는 `현재 표시할 퀘스트가 없습니다.`. 완료 뒤 Quest Data는 비어 있으므로 EQuestState.Completed 비교로 대체하지 않는다.
- Loading/NoOffer/Failed/Inactive의 세부 안내는 OfferState로 추가 구분할 수 있다. 기본 문구와 이전 대사가 남지 않도록 QuestDescription은 각 빈 경로에서도 반드시 갱신한다.
- `현재 표시할 퀘스트가 없습니다.`를 QuestDetails에 쓰지 않는다. QuestDetails는 요구/보상, QuestDescription은 상태 안내다.

### 3. SubmitButton의 클릭 노드

```text
On Clicked (SubmitButton)
 → Is Valid (Input Object=MerchantRef)
    Is Valid → Submit Accepted Quest
                 Target = MerchantRef
                 Expected Quest ID = DisplayedQuestID
                 Expected Visit Serial = DisplayedVisitSerial
              → Branch (Condition=Return Value)
                 True → RefreshDialogue
                 False → RefreshDialogue
                       → QuestDescription.SetText(Fail Reason → To Text(String))
    Is Not Valid → CloseDialogue
```

- `Submit Accepted Quest`는 이번 C++ 변경에서 추가한 함수이며 전체 빌드 후 MerchantRef 핀에서 검색한다. 입력 값은 화면을 채울 때 보관한 ID/방문 번호다.
- `Return Value`는 제출 성공 bool, `Completed Quest`는 성공한 FQuestData, `Fail Reason`은 실패 이유 문자열이다. Completed Quest는 거래 결과 상세 표시가 필요할 때 사용하며 기본 완료 안내에는 연결하지 않아도 된다.
- 성공 시 C++ OnOfferChanged가 RefreshDialogue를 호출할 수 있다. 버튼 성공 경로에서도 한 번 조회하면 현재 상태를 표시할 수 있으며 조회 자체는 거래하지 않는다.
- 실패는 물품/골드 부족 또는 오래된 화면일 수 있다. RefreshDialogue로 최신 버튼 상태를 먼저 맞춘 뒤 FailReason을 표시한다. 순서를 반대로 하면 오류 문구가 일반 대사로 덮인다.
- 기존 `CheckQuestExpiry`는 구 명시적 호출 호환용이다. 새 버튼에는 SubmitAcceptedQuest를 사용한다. `GameInstance.TryCompleteQuest` 직접 호출은 상인 재고 갱신을 우회하므로 사용하지 않는다.

### 4. 검증 상태 — 사용자 확인과 남은 항목
- [ ] 충분한 요구 물품/골드를 가진 상태로 재대화해도 거래하지 않음.
- [ ] 부족한 상태에서 제출 → FailReason 표시, Accepted 유지, 물품/골드/재고 불변.
- [x] Fetch 충분한 물품으로 제출 → Wheat 17→0, gold 0→136 — 2026-09-25 사용자 PIE 로그, Quest=테스트 상인01_926480.
- [ ] Fetch 상인 재고의 거래 전후 정확한 차이, 완료 문구와 X만 표시 확인. 최신 로그의 거래 후 재고는 Wheat 20이다.
- [ ] Sell 제출 → 골드 감소·물품 증가·상인 재고 감소. gold는 보상이 아니라 비용.
- [ ] 연속 클릭·이전 QuestID·이전 VisitSerial·출항 후 클릭에서 추가 거래 없음.
- [x] 완료 후 재대화에서도 완료 문구 유지 — 2026-09-25 사용자 확인. 같은 입항 중 확인 범위.
- [ ] X 닫기, 커서/이동/카메라 복귀, 저장 후 재실행 복원 확인.

코드 상세는 [_WorkLog.md](_WorkLog.md)의 2026-09-25 기록을 따른다. 배선은 사용자 스크린샷으로 검토했으며, 실행 결과는 위에 명시한 사용자 확인 범위만 인정한다. AI가 BP 에셋을 직접 수정하거나 PIE를 실행한 것은 아니다.

---

## 2026-09-24 종료 시점 — 당시 다음 세션 시작점

**사용자는 수락된 퀘스트 안내와 X 버튼 구현을 내일로 미뤘다. 두 기능은 연결 방법만 안내했고 구현 완료로 기록하지 않는다.**

마지막 스크린샷은 `WBP_QuestProposal1 → RefreshDialogue`이다.

```text
Quest ID != None → True
 → Set DisplayedQuestID
 → Set DisplayedVisitSerial
 → Update Quest Details (Target=Self, Quest 입력에 파란 선 연결)
 → 기존 SetText (QuestDescription)

False
 → Set DisplayedQuestID=None
 → Set DisplayedVisitSerial=-1
 → 현재 스크린샷에서는 여기서 끝남
```

- `UpdateQuestDetails` 호출의 실행선은 확인했다. `Quest` 선 시작점은 마지막 화면 밖이므로 `Get Current Quest.Return Value` 전체 구조체에서 오는지 다음에 확인한다.
- False 뒤 `QuestDetails.SetText(빈칸)`은 추가 방법만 안내했고, 후속 스크린샷/실행 결과는 없다.
- 요구 수량·골드 상세는 조달형 표시 노드와 함수 호출 배선까지 확인했다. **실제 화면 표시, 숫자 일치, 처분형 표시 완료는 미확인**이다.
- 다음 주요 작업: `CloseButton` 생성 → 기존 `CloseDialogue` 호출 → `QuestState == Accepted`에 따라 안내 문구와 예/아니오 가시성 변경 → PIE 확인.

## 파일·에셋 구성

| 대상 | 위치 / 역할 |
|---|---|
| 작업 중인 위젯 | `/Game/_Main/05_Widget/UI/UIFinal/WBP_QuestProposal1` |
| 원본 위젯 | `/Game/_Main/05_Widget/UI/WBP_QuestProposal` — 사용자가 원본 보호를 위해 복사했다고 설명 |
| 테스트 상인 | `/Game/_Main/02_Blueprints/NPC/MerchantNPC/BP_MerchantTestNPC` |
| BaseNPC | `Private/NPC/BaseNPC.cpp`, `Public/NPC/BaseNPC.h` — 소유 플레이어를 지정해 위젯 생성, 표시 전 초기화 이벤트, 중복 표시 방지 |
| MerchantNPC | `Private/NPC/MerchantNPC.cpp`, `Public/NPC/MerchantNPC.h` — 입항별 제안, 현재 퀘스트 조회, 수락·거절·완료 |
| QuestGiver | `Public/NPC/QuestGiver.h` — BP에서 호출 가능한 `GetCurrentQuest` |
| 퀘스트/아이템 구조체 | `Public/Player/StarizonTypes.h` — `FQuestData`, `FItemSlot`, `EQuestState`, `EQuestType` |
| 표시명·거래 | `Private/SystemManager/StarizonGameInstance.cpp` — `GetItemDisplayName`, `TryCompleteQuest` |
| 기존 C++ 작업 기록 | [_WorkLog.md](_WorkLog.md) |
| 전체 인수인계 / 컨텍스트 | [AI_HANDOFF.md](../../AI_HANDOFF.md), [CLAUDE.md](../../CLAUDE.md) |
| 관련 기록 | [SystemManager/_WorkLog.md](../SystemManager/_WorkLog.md), [LLM/_WorkLog.md](../LLM/_WorkLog.md) |

에셋 경로는 파일 존재를 확인했다. 저장된 .uasset 내부 배선은 바이너리 문자열로 추정하지 않는다. 아래 배선 근거는 사용자 스크린샷이며, Compile/Save 성공과 에디터 재시작 후 보존 여부를 별도로 확인해야 한다.

## 확인 수준

| 항목 | 2026-09-24 종료 시 상태 |
|---|---|
| NPC가 눕는 현상 | 사용자가 `Simulate Physics` 체크 해제로 해결했다고 보고. 정확히 수정한 컴포넌트 전체 설정은 미확인 |
| 위젯 복사·옛 로직 정리 | 사용자가 기존 노드/옛 변수 제거 보고. Designer 유지 후 새 함수/변수를 구성 |
| 대화창과 예/아니오 표시 | 사용자 PIE 화면 확인. 아니오의 `Visibility=Collapsed` 발견 후 두 버튼 표시 확인 |
| NPC 생성 이벤트 → 위젯 Cast | 스크린샷 확인. 이후 `Set MerchantRef(Self)` 전체 배선은 별도 전체 화면 확인 필요 |
| 이름·대사 조회 및 OnOfferChanged | 연결 스크린샷 확인. 화면 갱신의 모든 비동기/재열기 상황은 미검증 |
| 커서 표시·CloseDialogue | Blueprint 연결 확인. 닫은 뒤 카메라/이동 복귀의 별도 사용자 확인은 없음 |
| 실제 거절 및 수락 | 사용자 `[MerchantOffer] Declined` / `Accepted` 로그 확인 |
| 두 번째 수락 차단 | 사용자가 수락 후 의도적으로 다시 시도했다고 설명. `stale/unavailable offer` 경고 확인 |
| 저장 | `save requested`까지 확인. 디스크 기록·재실행 복원 검증과 구분 |
| 요구량·골드 표시 | `UpdateQuestDetails` 조달형 표시 배선 및 RefreshDialogue 호출 확인. 최종 PIE 미확인 |
| 수락 완료 안내 / X | **안내만 했음. 사용자가 내일로 미룸. 미구현으로 인수인계** |
| 최신 흐름의 완료·보상·재고 변화 | 이번 UI 작업 이후 종단간 검증 없음. 과거 8월 거래 검증을 이번 UI 검증으로 옮기지 않음 |

## 2026-09-24 작업 기록 — Blueprint 연결 진행, 일부 런타임 확인

### 1. 기존 위젯 정리와 상인 참조

- 원래 위젯은 `GameInstance.ActiveQuests` 개수 증가를 타이머로 감시하고 마지막 퀘스트를 표시했다. 스크린샷에는 Bad cast 오류와 미연결 타이머 Event 핀이 있었다.
- 현재는 수락 전 제안이 상인의 방문 캐시에 있으므로 해당 상인 `MerchantRef`를 통해 조회하도록 재구성했다.
- `BP_MerchantTestNPC.Dialogue Widget Class = WBP_QuestProposal1` 확인.
- NPC의 목표 연결은 아래와 같다. 이벤트·Cast는 화면 확인, 마지막 변수 할당 전체 배선은 재확인 대상이다.

```text
Event OnDialogueWidgetCreated(DialogueWidget)
 → Cast To WBP_QuestProposal1 (Object=DialogueWidget)
 → Set MerchantRef (Target=Cast 결과, 값=Self 상인)
```

- C++는 `CreateWidget(PC, DialogueWidgetClass) → OnDialogueWidgetCreated → AddToViewport` 순서다. BP에서 별도 `CreateWidget`을 중복 추가하지 않는다.

### 2. 위젯 변수·함수

| 이름 | 종류 / 용도 |
|---|---|
| MerchantRef | Merchant NPC Object Reference — 대화 중인 상인 |
| DisplayedQuestID | Name — 화면에 표시한 퀘스트 ID |
| DisplayedVisitSerial | Integer — 화면에 표시한 방문 번호 |
| NPCName | Designer Text 위젯 참조 — 현재는 MerchantID를 표시 |
| QuestDescription | Designer Text 위젯 참조 — 대사 / 이후 상태 안내 |
| QuestDetails | Designer Text 위젯 참조 — 요구량과 골드 상세 |
| AcceptButton | 예 버튼 |
| DeAcceptButton | 아니오 버튼. 실제 이름의 철자를 유지 |
| RefreshDialogue | 현재 상인의 퀘스트를 읽어 화면 갱신 |
| CloseDialogue | 커서 숨김, 게임 입력 모드, 위젯 제거 |
| UpdateQuestDetails | `Quest: Quest Data` 구조체 입력으로 상세 문구 작성 |
| TotalGold | UpdateQuestDetails 함수의 지역 Integer 변수 |
| CloseButton | 다음 작업에서 추가할 X 버튼. 생성 완료 미확인 |

옛 `InitialQuestCount`, `PollTimerHandle` 기반 폴링을 다시 만들지 않는다.

### 3. Event Construct와 갱신 이벤트 — 배선 확인

```text
Event Construct
 → Is Valid(MerchantRef)
    Valid → NPCName.SetText(MerchantRef.MerchantID → ToText(Name))
          → Bind Event to On Offer Changed (Target=MerchantRef)
          → RefreshDialogue
    Not Valid → NPCName.SetText("상인 연결 안됨")

HandleOfferChanged(Merchant) [Custom Event]
 → RefreshDialogue
```

- `HandleOfferChanged`의 빨간 델리게이트 핀을 Bind Event 입력에 연결했다. 이벤트의 Merchant 인자는 현재 사용하지 않는다.
- 바인딩 직후 한 번 직접 갱신해야 이미 생성 완료된 제안도 표시된다.
- **구독 해제는 미확인**: `Event Destruct → IsValid(MerchantRef) → Unbind Event from On Offer Changed`, Target=MerchantRef, Event=같은 HandleOfferChanged를 연결할 것. `Unbind All`로 다른 구독을 지우지 않는다.

### 4. RefreshDialogue — 마지막 화면 기준

```text
RefreshDialogue
 → Is Valid(MerchantRef)
 → Get Current Quest (Target=MerchantRef, 흰 실행 핀도 연결)
 → Branch (Break Quest Data.Quest ID != None)
    True → Set DisplayedQuestID = Quest ID
         → Set DisplayedVisitSerial = MerchantRef.VisitSerial
         → UpdateQuestDetails(Quest = GetCurrentQuest.ReturnValue)
         → QuestDescription.SetText(Quest Text → ToText(String))
    False → Set DisplayedQuestID = None
          → Set DisplayedVisitSerial = -1
```

- 마지막 그림에서 UpdateQuestDetails의 실행 입출력 및 Quest 핀 연결을 확인했다. Quest 선 원점은 화면 밖이므로 위 전체 구조체 연결을 확인해야 한다.
- False 뒤 `QuestDetails.SetText(빈칸)`은 **미확인 TODO**. 예전 상세가 남지 않게 한다.
- Loading / NoOffer / Failed / Inactive / Completed 안내 문구와 버튼 상태 분리는 아직 완료하지 않았다. Quest ID가 없다는 사실만으로 수락된 퀘스트라고 판단하지 않는다.
- 수락 상태는 GetCurrentQuest가 반환하는 `Quest State`로 판단한다. `EMerchantOfferState`와 `EQuestState`를 혼동하지 않는다.

### 5. 커서 표시와 CloseDialogue — 배선 확인

```text
Construct의 초기 갱신 이후
 → Set Show Mouse Cursor=true (Target=Get Owning Player)
 → Set Input Mode Game And UI
    Player Controller=Get Owning Player
    In Widget to Focus=AcceptButton
    In Mouse Lock Mode=Do Not Lock
    Hide Cursor During Capture=false

CloseDialogue
 → Set Show Mouse Cursor=false (Target=Get Owning Player)
 → Set Input Mode Game Only (Player Controller=Get Owning Player)
 → Remove From Parent (Target=Self)
```

- 현재 스크린샷의 포커스 대상은 AcceptButton이다. X 추가 후 항상 보이는 CloseButton으로 변경할 예정.
- 닫기는 별도 함수이며 Construct 끝에 자동 호출하지 않는다.
- C++ BaseNPC에는 위젯 제거/소유 로직이 있지만 커서·입력 모드 복원은 위젯 BP가 담당한다. NPC 소멸/강제 종료 경로의 복원까지 검증된 것은 아니다.

### 6. 예 / 아니오 — 배선과 실제 로그 확인

```text
OnClicked(AcceptButton)
 → Is Valid(MerchantRef)
    Valid → Accept Current Offer
              Target=MerchantRef
              Expected Quest ID=DisplayedQuestID
              Expected Visit Serial=DisplayedVisitSerial
           → Branch(Return Value)
              True → CloseDialogue
              False → RefreshDialogue
    Not Valid → CloseDialogue

OnClicked(DeAcceptButton)
 → Is Valid(MerchantRef)
    Valid → Reject Current Offer (동일 Target / 화면에 보관한 ID와 방문 번호)
          → CloseDialogue
    Not Valid → CloseDialogue
```

- 아니오 경로는 현재 반환값을 분기하지 않고 닫는다. 창이 닫혔다는 사실만으로 거절 성공이라고 판단하지 말고 `Declined` 로그를 본다.
- 거절은 미수락 제안의 상태 변경이다. 같은 방문 동안 캐시를 유지하므로 나중에 같은 제안을 수락할 수 있다. 수락된 퀘스트를 취소하는 기능이 아니다.
- 버튼 클릭 시 현재 퀘스트 ID를 새로 읽지 않는다. 화면을 채울 때 저장한 ID·방문 번호를 전달해야 오래된 화면의 선택을 보호한다.

사용자 로그의 핵심 순서:

```text
Ready Merchant=테스트 상인01 Visit=1 Quest=테스트 상인01_717032
  종류=조달(Fetch) | 요구=밀(Wheat) x17 | 보상 골드=136
Declined ... Quest=테스트 상인01_717032; cached until departure.
Declined ... Quest=테스트 상인01_717032; cached until departure.
Accepted ... Quest=테스트 상인01_717032; save requested.
Warning: Accept rejected: stale/unavailable offer Merchant=테스트 상인01
```

**사용자는 마지막 경고가 이미 수락한 뒤 직접 다시 수락을 시도한 결과라고 명시했다. 자동 중복 클릭/이벤트 중복 바인딩 버그로 단정하지 않는다.**

### 7. UpdateQuestDetails — 조달형 표시 배선 확인, PIE 대기

- 함수 Input `Quest`는 **Quest Data 구조체 단일 값**이다. Quest ID(Name)나 배열이 아니다.
- `Quest → Break Quest Data`로 Target Item ID / Target Amount / Reward Items / Quest Type을 읽는다.
- 함수 지역 Integer `TotalGold`를 만들었다. 매번 진입 시 `Set TotalGold=0`은 안내했지만 전체 진입 배선은 화면 밖이므로 재확인한다.

```text
UpdateQuestDetails(Quest)
 → Set TotalGold=0
 → For Each Loop (Array=Quest.RewardItems)
    Loop Body → Break Item Slot(Array Element)
              → Branch(Item ID == gold)
                 True → Set TotalGold = TotalGold + Quantity
    Completed → Cast To StarizonGameInstance (Object=Get Game Instance)
              → Switch on EQuestType (Selection=Quest.QuestType)

As StarizonGameInstance → Get Item Display Name.Target
Quest.TargetItemID → Get Item Display Name.Item ID
Get Item Display Name.ReturnValue → To Text(String) → Format Text.ItemName
Quest.TargetAmount → Format Text.Amount
TotalGold [Get] → Format Text.GoldAmount
Format Text.Result → QuestDetails.SetText.In Text
QuestDetails [Get] → SetText.Target
```

- 루프의 gold 비교, Quantity 합산, TotalGold Set은 스크린샷 확인. 화면 출력은 Loop Body가 아닌 Completed 이후에 한다.
- 조달형 출력은 아래 형식으로 `SetText (Text), Target is Text`에 연결된 것을 확인했다.

```text
요구: {ItemName} {Amount}개
보상: {GoldAmount} 골드
```

- **처분형(Sell) 실행 핀은 마지막 함수 화면에서 미연결**이었다. 다음에 아래 형식의 별도 Format Text / SetText 연결 여부를 확인·완성한다.

```text
받을 물품: {ItemName} {Amount}개
지불 금액: {GoldAmount} 골드
```

- GoldAmount / Amount의 입력 선은 보였으나 원점 전체가 한 화면에 보이지 않았다. TotalGold 합계와 TargetAmount인지 확인한다. 17·136 같은 예시 수치를 고정 입력하지 않는다.
- 시행착오: `Set Text (Target is Text Render Component)`와 `QuestDetails → ToText(Object)`를 잘못 사용했다가 UMG `SetText (Text)`로 수정했다. 위젯 참조는 Target, Format Text 결과는 In Text로 넣는다.
- `QuestText`는 대사다. 요구 수량/대금은 구조체에서 따로 표시하며 LLM 문장에서 파싱하거나 다시 계산하지 않는다.
- Fetch는 플레이어 물품 납품/골드 수령, Sell은 플레이어 골드 지불/물품 수령이다. `RewardItems`의 gold가 Sell에서는 비용이라는 점을 유지한다.

### 8. LLM 초기 로딩과 템플릿

- 사용자 첫 방문 로그: `Loading model`, HTTP 응답 본문 code 503 → choices 없음 → 1회 재시도 → 소진 → 템플릿 폴백.
- 출항 후 재입항 Visit=2에서는 실제 LLM 응답이 왔고 Ready 로그에 같은 예시 조건 `밀 x17 / 136 골드`가 표시됐다. 서버가 시작됐다는 것과 모델이 요청을 받을 준비가 됐다는 것을 구분한다.
- 정상 LLM과 템플릿 모두 `TargetItemID`, `TargetAmount`, `RewardItems`가 생성되는 코드/로그를 확인했다. 상세가 UI에 안 보였던 것은 대사 필드만 연결한 상태와 구분해야 한다.
- 모델 준비 완료 대기/요청 큐/로딩 화면 연동은 구현한 것으로 기록하지 않는다. 로비에서 먼저 서버를 시작하면 시간을 확보할 수 있어도 준비 완료 확인을 보장하지는 않는다.
- Water quadtree / VSM 경고는 별도 렌더링 항목이며 이번 문서 작업에서 수정하지 않았다.

## 내일 이어 할 작업 — 아직 구현하지 않은 설계

### 1. X 버튼

1. Designer 최상위 Canvas Panel에 `CloseButton`을 추가하고 대화창 오른쪽 위에 배치한다. 예/아니오를 함께 숨길 컨테이너 바깥에 둔다.
2. Is Variable 체크, Visibility=Visible, 자식 Text=`X`.
3. `OnClicked(CloseButton) → CloseDialogue`. RejectCurrentOffer / AcceptCurrentOffer는 호출하지 않는다.
4. 기존 `Set Input Mode Game And UI.In Widget to Focus`를 AcceptButton에서 CloseButton으로 바꾼다.

### 2. 수락된 퀘스트 안내

`RefreshDialogue`의 유효 퀘스트 경로에서 UpdateQuestDetails 뒤, 기존 대사 SetText 앞에 Branch를 추가한다.

```text
UpdateQuestDetails
 → Branch (Break Quest Data.Quest State == 수락됨,잠금 [Accepted])
    True → QuestDescription.SetText("퀘스트가 이미 수락되었습니다.")
         → AcceptButton.SetVisibility(Collapsed)
         → DeAcceptButton.SetVisibility(Collapsed)
    False → 기존 QuestText를 QuestDescription에 표시
          → AcceptButton.SetVisibility(Visible)
          → DeAcceptButton.SetVisibility(Visible)
```

- UpdateQuestDetails는 분기 전에 유지해 수락된 퀘스트에도 요구량·골드를 표시한다.
- 현재 코드에서 `GetCurrentQuest`는 해당 상인의 GI Accepted 퀘스트를 먼저 반환한다. UI용으로 퀘스트를 따로 복제/자동 수락하지 않는다.
- 별도의 Quest ID=None 경로에서는 상세를 비우고 예/아니오를 숨기되 X는 유지한다. Loading/Completed/NoOffer 등의 안내는 OfferState에 맞게 후속 정리한다.
- 재상호작용은 기존 코드의 완료 조건 검사도 수행한다. 조건이 이미 충족되면 Completed로 바뀔 수 있으므로 수락 메시지 테스트는 **아직 완료 조건을 채우지 않은 퀘스트**로 한다.

## 앞으로 할 일 / 검증 체크리스트

- [x] NPC 눕기: Simulate Physics 해제로 해결 — 사용자 보고.
- [x] 예/아니오 Designer 표시 — 사용자 PIE 화면.
- [x] AcceptCurrentOffer / RejectCurrentOffer 실제 호출 — 사용자 로그.
- [x] 의도적인 두 번째 수락 차단 — 사용자 설명 및 경고 로그.
- [x] 조달형 상세 Format Text와 올바른 UMG SetText 배선 — 스크린샷.
- [x] RefreshDialogue 안 UpdateQuestDetails 실행선 연결 — 마지막 스크린샷.
- [ ] **우선: CloseButton과 수락 상태 안내 구현. 사용자가 다음 세션으로 미룬 범위.**
- [ ] UpdateQuestDetails.Quest 원점, TotalGold=0 초기화, 합계/수량 원점, ForEach.Completed 경로 전체 확인.
- [ ] 처분형 상세 표시 연결 및 지불 방향 확인.
- [ ] Quest ID=None에서 QuestDetails 비우기, 상태별 버튼 가시성 정리.
- [ ] Event Destruct에서 같은 HandleOfferChanged 구독만 해제했는지 확인.
- [ ] 사용자 Compile/Save 후 PIE에서 Ready 로그와 표시명·수량·골드 일치 확인(템플릿/LLM, Fetch/Sell).
- [ ] 수락 후 재대화: 진행 중 안내 + 상세 + X만 표시. X 후 커서 숨김·이동·카메라 조작 복귀.
- [ ] 거절 후 같은 방문 재대화는 같은 제안, X만 닫은 경우 수락/거절 로그가 추가되지 않음.
- [ ] 준비 중 열기/생성 후 갱신/닫기·재열기, 출항 중 UI, 완료 상태의 오래된 상세 제거.
- [ ] 수락 상태 저장·재실행 복원 및 최신 UI를 통한 완료/보상/상인 재고 재검증.
- [ ] 모델 로딩 준비 확인은 별도 후속 범위로 결정.

## 스크린샷 근거 위치

원본은 사용자 Temp 폴더에 있어 장기 보관을 보장하지 않는다. 아래 파일명은 추적용이며, 위 본문에 재개에 필요한 배선과 미확인 범위를 기록했다.

| 파일명 | 확인한 내용 |
|---|---|
| `codex-clipboard-fa0d83e8-8882-40d0-a3bc-1178421104cf.png` | Construct, OnOfferChanged 바인딩, HandleOfferChanged |
| `codex-clipboard-9a1afe17-1cd4-447e-bffd-b50ef8b589d6.png` | CloseDialogue의 커서/입력/제거 |
| `codex-clipboard-d7f31d31-cc2f-4ca2-9184-eda13cbfcd21.png` | 예/아니오의 실제 상인 함수 호출 배선 |
| `codex-clipboard-8a9bd07a-9d90-40ba-a21e-c10aa8bda929.png` | RewardItems 중 gold 합산 |
| `codex-clipboard-84346d3c-f935-4fe6-a0ef-6c81b33853b9.png` | 조달형 Format Text → UMG SetText, 처분형 미연결 |
| `codex-clipboard-dfde92d2-25f8-43b5-8cea-8e188e4e3c45.png` | 마지막 RefreshDialogue: UpdateQuestDetails 호출 연결, False 초기화에서 종료 |
