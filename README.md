# Starizon Light

로컬 LLM이 NPC의 재고 상태를 기반으로 퀘스트 대사를 생성하는 오픈월드 항해 RPG.
대학 캡스톤 프로젝트(5인 팀)이며, 이 저장소는 **제가 작성한 C++ 소스만** 담고 있습니다.

| 항목 | 내용 |
|---|---|
| 엔진 | Unreal Engine 5.7 |
| 언어 | C++ (일부 Blueprint 연동) |
| LLM | llama.cpp 로컬 서버 · NVIDIA-Nemotron-3-Nano-4B (Q4_K_M) |
| 규모 | 약 3,000줄 / 20개 클래스 |
| 팀 | 5인 (팀장 · 주 프로그래머) |
| 원 저장소 | Perforce (팀 공용) |

---

## ⚠️ 이 저장소는 빌드되지 않습니다

`Content/` 폴더(에셋)를 제외했기 때문입니다. 구매한 유료 에셋이 포함되어 있어
공개 저장소에 올릴 수 없습니다. **코드 열람 목적의 저장소**로 봐 주세요.

---

## 먼저 볼 파일

시간이 없으시다면 이 세 개만 봐 주세요. 설계 판단이 가장 많이 들어간 곳입니다.

| 파일 | 왜 |
|---|---|
| [`Public/LLM/LlamaClientSubsystem.h`](Source/GameCapstone/Public/LLM/LlamaClientSubsystem.h) | LLM에게 무엇을 맡기고 무엇을 맡기지 않을지 결정한 근거가 헤더 주석에 정리되어 있습니다 |
| [`Public/Ship/ShipBase.h`](Source/GameCapstone/Public/Ship/ShipBase.h) | 함선을 기반 클래스와 플레이어 전용으로 나눈 상속 구조 |
| [`Public/Player/StarizonTypes.h`](Source/GameCapstone/Public/Player/StarizonTypes.h) | 인벤토리·퀘스트가 공유하는 데이터 타입 정의 |

---

## 설계 판단 세 가지

### 1. LLM에게 문장만 맡기고, 판단은 코드가 한다

초기 설계에서는 LLM이 퀘스트의 모든 필드(종류·대상 아이템·수량·대사)를 생성했습니다.
3주차 검증에서 **퀘스트 종류와 대사 내용이 서로 모순되는 문제가 반복**됐습니다.
"이 물건 좀 사가 달라"는 처분형 퀘스트인데 대사는 구해 달라는 식이었습니다.

프롬프트를 고치는 대신 역할 분담을 바꿨습니다.

```
DecideQuestParameters()  ← 재고를 보고 퀘스트 종류·대상·수량을 코드가 먼저 확정
        ↓
BuildQuestGrammar()      ← 확정된 값을 GBNF 문법에 리터럴로 박아넣음
        ↓
llama-server             ← LLM은 quest_text(대사) 한 필드만 채울 수 있음
        ↓
CalculateReward()        ← 보상은 게임 로직이 계산 (LLM 응답에 없음)
```

GBNF는 llama.cpp가 지원하는 문법 제약 기능으로, 모델이 문법에 맞지 않는 토큰을
아예 생성하지 못하게 만듭니다. 확정된 필드를 문법에 고정값으로 넣으면
**LLM이 모순된 값을 낼 가능성 자체가 사라집니다.** 출력을 검증하는 대신
잘못된 출력이 나올 수 없게 만드는 접근입니다.

### 2. 재고 판단은 절대 수량이 아니라 비율로

`DecideQuestParameters()`는 아이템의 최대 재고 대비 비율로 부족/과잉을 판단합니다
(25% 미만이면 조달형, 75% 이상이면 처분형).

절대 수량으로 판단하면 최대 재고가 1인 다이아몬드와 70인 식량을 같은 기준으로
다루게 됩니다. 다이아몬드 2개는 과잉이지만 식량 2개는 심각한 부족인데,
절대값 기준에서는 둘 다 "2개"입니다.

### 3. 함선은 기반 클래스와 플레이어 전용으로 분리

```
AShipBase (APawn, IDamageable)
├─ 부력 · 돛/조타 · 함포 · 닻 · 피격/침몰
│
└─ APlayerShipPawn (+ IInteractable)
   └─ 카메라 · 입력 바인딩 · 승선/하선
```

적 함선 AI가 이동·전투 로직을 그대로 재사용할 수 있도록,
플레이어에게만 필요한 것(카메라·입력)을 분리해 두었습니다.

---

## 구조

```
Source/GameCapstone/
├── LLM/            LlamaClientSubsystem      퀘스트 생성 요청 · GBNF · 응답 파싱
│                   LlamaServerLauncherSubsystem  llama-server 프로세스 수명 관리
├── NPC/            BaseNPC · MerchantNPC · MainQuestNPC · QuestGiver
├── Player/         PlayerCharacter · InventorySubsystem · StarizonTypes · Interactable
├── Ship/           ShipBase · PlayerShipPawn · CombatComponent
│                   CannonballProjectile · Damageable
└── SystemManager/  StarizonGameInstance · WorldTimeSubsystem
                    SaveGameStarizon · MainQuestManager
```

인벤토리는 `UGameInstanceSubsystem`으로 두었습니다. 액터 컴포넌트로 만들면
레벨 전환 시 소유 액터와 함께 사라질 수 있어서, 항구와 바다를 오가는 구조에
맞지 않았습니다.

---

## 담당 범위

이 저장소의 코드는 전부 제가 작성했습니다. 팀 내 역할은 다음과 같습니다.

| | 담당 |
|---|---|
| **본인** | 아키텍처 설계 · LLM 연동 · 함선 · 플레이어 · 시스템 매니저 · 문서화 |
| 팀원 | 함선 물리 초안 및 섬 레벨 디자인 / UI·UX 위젯 / 교역 데이터·NPC 성격 태그·메인 퀘스트 / 보조 작업 |

---

## 진행 상황

| 영역 | 상태 |
|---|---|
| 시스템 매니저 · 인벤토리 · 세이브 · 월드 타임 | 완료 |
| LLM 퀘스트 생성 파이프라인 | 완료 (엔드투엔드 검증) |
| 플레이어 캐릭터 · 상호작용 | 완료 |
| 상인 NPC · 메인 퀘스트 매니저 | 완료 |
| 함선 (이동 · 함포 · 닻 · 승선) | C++ 구현 완료, 인게임 검증 예정 |
| 적 함선 AI | 설계 예정 |
| UI 위젯 연동 | 예정 |

---

## 개발 기록

구현 과정과 막혔던 지점을 개발 일지로 남기고 있습니다.
`BlueprintImplementableEvent`에 `.cpp` 정의를 작성해 `LNK2005`가 난 경위처럼,
문제와 해결 과정을 그날 바로 기록했습니다.

→ [개발 일지 및 코드 위키](https://github.com/AL13aris/DevelopmentLog)
