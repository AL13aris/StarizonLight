# LLM 폴더 작업 노트

> Claude가 이 폴더 작업을 이어서 하기 위한 메모. 사람이 읽어도 됨.
> 이 노트는 `Private/LLM/` + `Public/LLM/` (+ Public 직속 `LLMConfigData.h`) 전체를 커버함.
> 작업을 시작하기 전에 이 파일부터 읽고, 끝나면 갱신할 것.

## 파일 구성
- `LlamaClientSubsystem.cpp` / `Public/LLM/LlamaClientSubsystem.h` — 퀘스트 생성 요청·응답 파싱, 재시도/폴백, 보상 계산(`CalculateReward`)
- `LlamaServerLauncherSubsystem.cpp` / `.h` — llama-server 자동 실행/종료, GPU 자동 감지
- `LLMConfigData.cpp` / `Public/LLMConfigData.h` — DA_LLMConfig 데이터 에셋 (ModelPath, GPULayers)

---

## 작업 기록

### 2026-08-29 — CalculateReward() 파이프라인 연결 ✅ 완료 했음 (코드 + 인게임 검증 완료)
- **인게임 검증 (2026-08-29)**: llama-server(gemma-4-12B) 실사용. LLM이 `target_amount`를 응답에 넣어도 코드가 무시하고 `DecideQuestParameters` 값 사용하는 것 확인. `RewardItems`(골드 220) 정상 생성·지급. GBNF 강제 정상 동작.
- **배경**: `CalculateReward()`는 구현돼 있었으나 프로젝트 전체에서 아무도 호출하지 않는 죽은 함수였음 (CLAUDE.md 기획서 검증에서 발견).
- **변경**:
  - `OnHttpResponseReceived()` — LLM 성공으로 만든 `FQuestData`에 `Quest.RewardItems = CalculateReward(DecidedItemID, DecidedAmount)` 추가
  - `BuildFallbackQuest()` — 폴백 퀘스트에도 동일 추가
- **효과**: 퀘스트가 수락되기 전에 보상(골드)이 확정됨. 완료 처리부(`UStarizonGameInstance::TryCompleteQuest`, SystemManager 폴더)가 이 `RewardItems`를 플레이어에게 지급함.
- **관련 폴더 변경**: `SystemManager/_WorkLog.md`, `NPC/_WorkLog.md` 같이 볼 것.

### 2026-08-29 (2차) — FTradeGoodData 연동 + Sell 대칭 반영 ✅ 코드 + 인게임 검증 완료
- **변경**:
  - `CalculateReward()` — `static` 해제 → `Cast<UStarizonGameInstance>(GetGameInstance())->GetItemBasePrice()` 조회. 데이터 없으면 10. 이제 **이중 용도**(Fetch=보상, Sell=구매대금). `const` 멤버.
  - `RequestQuest()` / `DecideQuestParameters()` — `MaxStockLookup` 파라미터 삭제. `DecideQuestParameters` 내부에서 `GI->GetItemMaxStock()` 조회 (람다 `LookupMaxStock`).
  - `BuildFallbackQuest()` / `BuildRequestPayload()` — 아이템명을 `GI->GetItemDisplayName()`(한글)로. 프롬프트의 Sell 상황 문구를 "손님에게 싸게 팔아넘기고 싶은 상황"으로 수정(대칭 모델 반영).
  - `RequestDummyQuestForTesting()` — 더미 아이템 `food/cloth` → `Bread/Cloth`(실제 ID), `DummyMaxStockLookup` 삭제.
  - include: `SystemManager/StarizonGameInstance.h` 추가.
- **주의**: `ULlamaClientSubsystem`(UGameInstanceSubsystem)에는 `GetGameInstance<T>()` 템플릿이 없음 → `Cast<UStarizonGameInstance>(GetGameInstance())` 사용.
- **검증 (2026-08-29, DT_TradeGoods 임포트 후)**: BasePrice 조회 정확 (Wheat 17×8=136, Cloth 4×80=320), 한글명 `Wheat(밀)`/`Cloth(천)` 정상. Sell 대사도 대칭 프레이밍 정상 ("천들을 좀 비워내고 싶구먼... 가져갈 수 있네").

### 2026-08-29 (3차) — GBNF 라틴 문자 차단 ✅ 코드 + 인게임 검증 완료
- **배경**: 2차 검증 로그에서 `"...옷감이 다 떨어졌awaedwafedawafadfa..."` — GBNF `string` 규칙에 `a-zA-Z`가 들어 있어 모델이 영문 쓰레기를 뱉어도 안 막힘. 프롬프트로만 "영어 금지"는 불충분.
- **변경** (`BuildQuestGrammar`): `[ㄱ-힣a-zA-Z,.!?~ ]` → `[가-힣ㄱ-ㅎㅏ-ㅣ,.!?~· ]`. 영문/숫자 제외, 한글 음절+자모+문장부호만.
- **주의**: `ㄱ-힣`(U+3131~U+D7A3)은 중간에 CJK 한자 블록(U+4E00~U+9FFF)을 포함 — `가-힣`(U+AC00~U+D7A3)으로 좁혀 한자도 차단.
- **검증 (2026-08-29)**: 리빌드 후 8회 이상 생성 전부 깨끗한 한국어, 라틴 쓰레기 재발 없음.

---

## 앞으로 할 일 (우선순위 순)
- [ ] `CalculateReward()`의 `DifficultyMultiplier` — 현재 항상 1.0. Sell/Fetch 구분이나 목표 수량에 따라 차등 줄지 결정
- [ ] `CalculateReward()` 이중 용도가 헷갈리면 `FQuestData`에 `Price` 필드 분리 고려 (세이브 호환 주의). 지금은 `RewardItems`의 gold 값을 `TryCompleteQuest`가 QuestType 보고 방향 결정.
- [x] ~~GBNF가 라틴 문자 허용해서 영문 쓰레기 통과~~ → 3차에서 `[가-힣ㄱ-ㅎㅏ-ㅣ,.!?~· ]`로 차단
- [ ] GBNF가 `quest_type` 리터럴만 강제하고 대사 **의미**는 안 강제 — Sell인데 "더 채워달라"는 반대 대사를 드물게 생성. 우선순위 낮음.
- [ ] `ULLMConfigData::ModelPath` 기본값 `NVIDIA-Nemotron-3-Nano-4B` vs 실제 사용 `gemma-4-12B-it-QAT-Q4_0` — DA_LLMConfig 에셋 값 확인
- [ ] `BuildRequestPayload`의 프롬프트 예시 문장("이보게, 지금 옷감이 다 떨어졌는데...")이 Fetch 기준 — Sell일 때도 같은 예시라 살짝 안 맞음
