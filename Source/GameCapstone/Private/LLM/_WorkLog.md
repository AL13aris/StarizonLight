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

### 2026-11-24 — llama-server 고아 프로세스 정리 + Job Object (코드 수정, 빌드·PIE 미확인)

- 배경 [사용자 관찰]: 에디터 비정상 종료 뒤 `Binaries/Win64/LlamaCPP/CUDA/llama-server.exe`가 2개(약 12GB + 7.8GB) 남아 RTX 5090 VRAM 30.5/32.6GB 점유, 8080 포트 경합. 오래된 것을 끄자 VRAM 21.3GB, GPU 프레임 Queue Total 111ms→16.7ms로 회복.
- 원인 [코드]: 서버는 `CreateProc`으로 띄우고 `Deinitialize`에서만 `TerminateProc`한다. 크래시·강제 종료 때는 `Deinitialize`가 불리지 않아 서버가 남고, 다음 실행이 확인 없이 하나를 더 띄웠다. 기존 종료도 `TerminateProc` 후 기다리지 않아 PIE를 바로 다시 켜면 이전 서버가 VRAM·포트를 쥔 채 겹칠 수 있었다.
- 검토한 안: (a) 8080에 응답하는 서버 재사용 — 이전 서버의 모델·인자(`--reasoning off` 등)가 다를 수 있고, 재사용한 서버는 종료 책임자가 없어 계속 남는다. (b) 같은 경로의 고아 종료 후 새로 실행 — 항상 현재 설정으로 1개. (c) PID 파일 — PID 재사용 위험, 파일 관리 추가. **(b) 채택 + Job Object 추가**.
- 변경 [코드] (`LlamaServerLauncherSubsystem.h/.cpp`, 기존 파일만):
  - `TerminateOrphanServers()`: 실행 직전 `FPlatformProcess::FProcEnumerator`로 `llama-server.exe`를 찾고, 실행 파일 전체 경로가 이 프로젝트의 `Binaries/Win64/LlamaCPP/CPU|CUDA/llama-server.exe`와 같을 때만 종료하고 최대 5초 대기. 다른 경로·경로 조회 실패는 로그만 남기고 건드리지 않는다.
  - `AttachServerToKillOnCloseJob()`: 실행 직후 서버를 `JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE` Job Object에 넣는다. 에디터·게임이 크래시로 죽으면 OS가 Job 핸들을 닫으면서 서버도 종료한다(엔진 `ExecProcess`의 같은 방식). 실패하면 경고만 남기고 (b)가 다음 실행에서 정리한다.
  - `StopLLMServer()`: `Deinitialize`에서 호출. 종료 후 최대 5초 대기, 이미 내려간 경우에도 핸들 해제, Job 핸들 닫기.
- 종료 경로 [코드]: 런처는 `UGameInstanceSubsystem`이라 PIE마다 GI와 함께 Initialize/Deinitialize된다. PIE 종료·에디터 정상 종료(PIE 먼저 종료)·패키징 정상 종료는 `StopLLMServer`, 크래시·작업 관리자 강제 종료는 Job Object, 그래도 남은 것은 다음 실행의 (b)가 처리한다.
- 주의: 같은 프로젝트 폴더로 게임을 두 개 동시에 띄우거나 PIE 다중 클라이언트를 쓰면 뒤에 시작한 쪽이 앞쪽 서버를 정리한다(현재 싱글플레이 전제). 헤더에 멤버·함수를 추가했으므로 Live Coding 불가 — 에디터 종료 후 전체 빌드.
- 검증 [미검증]: UE 5.7 `FProcEnumerator`/`GetFullPath`/`OpenProcess` 선언과 엔진의 Job Object 사용 코드를 원문으로 확인했다. AI 빌드·UHT·PIE 없음. 확인 절차: 에디터 종료 → 작업 관리자에서 남은 `llama-server.exe` 확인 → Development Editor 전체 빌드 → PIE 시작(서버 1개, 로그 `Job Object에 연결`) → PIE 종료(서버 0개, `종료확인=예`) → PIE 중 작업 관리자로 `UnrealEditor.exe` 강제 종료 → 서버도 사라지는지 → 다시 에디터·PIE에서 서버 1개인지. 기존 고아가 있으면 로그 `이전 실행이 남긴 llama-server를 정리했습니다`.

### 2026-11-24 — llama-server 콘솔 창 숨김 (코드 수정, 빌드·실행 미확인)

- `LlamaServerLauncherSubsystem.cpp` CreateProc 인자 `bLaunchHidden`/`bLaunchReallyHidden`을 true로 바꿔 콘솔 창 없이 실행한다. 정상 종료 시 `Deinitialize`의 TerminateProc 정리는 그대로다.
- 게임이 크래시로 종료되면 서버가 보이지 않는 채로 남는다. 작업 관리자에서 `llama-server.exe`를 종료해야 한다. 남아 있어도 다음 실행은 같은 8080 서버에 연결된다.

### 2026-10-26 — 프로젝트 코드의 한국어 줄 위 주석 정리 ✅ 완료 했음 (주석)

- 사용자가 엔진 코드를 제외하고 프로젝트 Public/Private 코드 전체에 한국어 설명을 요청했다. 옆 주석보다 보기 편하다는 요청에 따라 각 코드 줄 바로 위에 같은 들여쓰기로 작성했다. 기존에 충분한 한국어 설명이 있는 부분은 살렸다. 이 기록은 Public/Private 직속 LLMConfigData.h/.cpp도 함께 포함한다.
- 이 폴더에서는 LLM 요청과 응답 파싱·재시도·폴백, 서버 실행과 설정 데이터의 현행 소스를 읽고 선언·설정값·함수 호출·조건문·반환·중괄호의 역할을 설명했다. 코드 동작에 대한 과거 계획을 현재 구현으로 가정하지 않았다.
- 전체 검사: Public/Private의 .h/.cpp 50개, 코드 5,616줄에서 한국어 위 주석 누락 0, 옆 주석 잔여 0. 설명 추가 직전 원본과 주석/공백을 제외한 C++ 토큰 및 모든 문자열·문자 리터럴이 동일하며 파일별 UTF-8 BOM 유무도 보존됐다. 주석 위치 이동으로 소스 줄 번호는 변경됐다.
- 통 절차 생성·랜덤 보상은 같은 날짜 Items 작업에 포함된 별도의 기능 변경이다. 이번 전체 주석 정리는 그 구현 이후의 원본을 기준으로 검사했으며 다른 폴더의 실행 로직·데이터·로그·프롬프트·에셋 경로를 바꾸지 않았다. 엔진 소스·맵·블루프린트 에셋·Build.cs는 수정하지 않았다.
- Unreal 빌드/UHT/에디터/PIE는 실행하지 않았다. 새 통 생성기까지 포함한 전체 빌드와 별도 Water 시험 맵의 생성·회수는 사용자 확인 대기다. 이전 기능의 미완료 시험도 그대로 남는다.
- 최신 통 구현과 시험 절차: [Items 작업 노트](../Items/_WorkLog.md). 중앙 CLAUDE.md/AI_HANDOFF.md는 읽기 전용이므로 이번 기록은 수정 가능한 폴더별 노트에 남겼다.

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
- [x] (2026-11-24) `BuildRequestPayload` 예시 문장("이보게, ...") 제거 — 상인 5명 PIE에서 10개 대사가 전부 "이보게,"로 시작(여성 상인도 하오체 첫마디). 대신 성격의 성별·나이·말투 준수, 손님=선장 호칭 지시 2줄 추가. 논문 벤치마크 프롬프트에도 예시가 없으므로 게임 쪽을 맞춘 것. → 1차 수정 PIE 결과 품질 급락("밧줄을 구해오세요.", 문장 붕괴, 엘리 무의미 단어 나열). 예시가 문장 품질을 받치고 있었음. 2차: 상인별 Personality Tag의 '말투 예시'를 따르라는 지시 + 한두 문장 제한으로 교체. 3차(E안, 사용자 결정): 독립 서버 비교(GBNF 유무×추론 on/off, 상인 5명×2회)에서 GBNF 없음+추론 off가 가장 자연스럽고 빠름(약 0.4초) → 요청의 grammar 제거, ParseQuestResponse를 평문 후처리 검사(첫 줄·이름표·따옴표 정리, 영문·숫자·한자·가나·JSON 기호 거부, 8~160자, 한글 5자 이상, 실패 시 기존 재시도→템플릿)로 교체, '대사만 출력' 지시 추가, 런처에 --reasoning off. 모델 DA_LLMConfig → gemma-4-12b-it-UD-Q4_K_XL(논문 파일). 근거: Obsidian `캡스톤 체크리스트/2026-11-24 LLM 대사 비교 실험 (발표용).md`. 빌드·PIE 재확인 대기
