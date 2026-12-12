# AI_HANDOFF.md — Starizon Light 프로젝트 인수인계

> 작성: Claude (Sonnet 5, Claude Code). 초안 작성 → 김준희 검토.
> 최종 갱신: **2026-11-05**, Claude Code(문서 정리 세션). 적 함선 AI 1~4단계·메인 퀘스트 상태기계 코드 작성, 적 AI 일부 사용자 PIE 확인. 마감 2026-11-09.
> 대상 독자: 이 프로젝트를 이어받을 다른 AI (GPT / Codex / 로컬 LLM 등).

## 2026-11-05 — 적 함선 AI 1~4단계·메인 퀘스트 상태기계 (코드 작성, 일부 사용자 PIE 확인)

마감 **2026-11-09**(남은 작업일 약 4일). 근거 표기: **[코드]** AI 작성·원문 확인 / **[PIE]** 사용자 실행 확인 / **[미검증]** 빌드·PIE 결과 없음. AI는 빌드·PIE를 하지 않았다.

### 적 함선 AI
- [코드] 새 클래스 `AEnemyShipAIController`(C++ 상태기계 Idle/Engage/Chase/Return/Recover/Dead, 0.2초 판단, BT 미사용), `UNavalCombatSubsystem`(UWorldSubsystem, 교전 집합·`IsPlayerInCombat`·`OnCombatStateChanged`). 파일은 사용자 생성, AI 작성.
- [코드] 수정: `EnemyShipPawn`(AIController 자동 빙의, `ApplyWindModifier` override로 최소 추진 35%, `TryFireAtTarget` 현측 사격·탄도 예측, 회복, 피격 시 AI 통보, `ForceMax<=0` 경고), `CombatComponent::Heal`, `ShipBase.h`(`ApplyWindModifier`에 virtual만), `PlayerShipPawn`(`ApplyDamage_Implementation` 피격 로그). 로그 카테고리는 `LogEnemyCombat` 하나(접두사 `[EnemyAI]`/`[NavalCombat]`/`[EnemyShip]`/`[PlayerShip]`).
- [코드] `NavalCombatSubsystem`이 교전 등록·격파 때 `UMainQuestManager::NotifyEnemyEngaged/NotifyEnemyShipDestroyed`를 호출한다(메인 퀘스트 Event02 연결).
- [PIE] 빙의, 해역 체류 감지, Engage→Chase→30초 후 Return→Idle, 재교전, `Combat STARTED/ENDED`, 우현 사격 로그.
- [미검증] 적 이동: 회전만 하고 접근하지 않음. 원인 추정은 `BP_EnemyShipPawn`의 ForceMax=0(C++ 기본값, 플레이어 BP만 재정의). 사용자가 BP 값을 맞추는 중. 플레이어 체력 감소, Recover 회복도 미확인.
- 사용자 결정: 복귀 중 피격 시 재교전 허용, 전투 중 통 회수 허용(하선·입항만 금지), 동시 파괴=패배, 패배 시 결과 화면 후 기존 이어하기.
- 미구현: 5단계 전투 중 하선·입항 금지, 6단계 승패·패배 결과 화면→이어하기. 폭발/침몰 연출 후속.
- 주의: 새 UCLASS 추가 후 Live Coding 상태로 맵을 열면 크래시. 에디터 종료 후 전체 빌드로 해결.

### 메인 퀘스트
- [코드] 기존 파일 9개 수정: MainQuestManager.h/.cpp, MainQuestNPC.h/.cpp, StarizonTypes.h, SaveGameStarizon.h, StarizonGameInstance.h/.cpp, PortArea.cpp. 새 파일·에셋 없음.
- [코드] 단계 표: 0 Opening(King 대화)→상인 의뢰 1회 / 1 Event01(자동)→출항 / 2 Event02(적 조우)→적 1척 격파 / 3 Event03(GuildMaster 대화)→Wheat 30 납품 / 4 Intermediate→골드 1000 후 Island1 입항 / 5 Ending. 수치는 시험값이며 `DefaultGame.ini [/Script/GameCapstone.MainQuestManager]`로 덮어쓸 수 있다(현재 ini 절 없음, 코드 기본값 사용).
- [코드] 진행 상태는 `FMainQuestSaveData`로 기존 자동 저장에 포함. `MainQuestNPC`는 `MainQuestNPCID`로 매니저에 위임.
- [미검증] WBP_MainDialogue 생성·바인딩, BP_MainQuestNPC 배치(King@Kingdom, GuildMaster@Island1), WBP_QuestTracker 연결, PIE 전부 남음.

### 효과음·BGM
- 조사만. 소스의 사운드 사용처 0건. 구매 팩 Cue 3개(함포 `Cannon_SFX_Start_Cue`, 폭발 `Boom_SFX_END_Cue`, 종 `Bell_cue`) 재사용 가능. BGM·UI 음원은 사용자가 확보해야 한다. BP_MusicManager(항구/항해/전투 크로스페이드) 설계만 있다. C++ 사운드 지점(발사·명중·파괴)은 미작성.

### 기타
- 사용자가 Kingdom `PlayerReturnBox` 위치를 수정했다(이어하기 직후 수영으로 막히던 원인). 재시험 결과 미확인.

### 남은 우선순위 (11-09 마감 기준)
1. 적 BP ForceMax 등 이동값 → 적 이동·사격·플레이어 피격·회복 PIE.
2. 5단계(전투 중 하선·입항 금지) → 6단계(승패·패배 결과 화면→이어하기).
3. 메인 퀘스트 BP 연결(대화창·NPC 배치·트래커) → 챕터1 한 바퀴 PIE.
4. 효과음·BGM(BP만으로 되는 것 먼저).
5. 이어하기 Kingdom 복귀 재시험, 전체 플레이 루프·패키징.

상세: [Ship](Private/Ship/_WorkLog.md), [SystemManager](Private/SystemManager/_WorkLog.md), [NPC](Private/NPC/_WorkLog.md), [Player](Private/Player/_WorkLog.md) 작업 노트의 2026-11-05 절.

## 2026-10-28 — EnemyShipPawn 기본 클래스 (코드 완료, 사용자 빌드·BP 배치 대기)

- 사용자가 `Public/Ship/EnemyShipPawn.h`, `Private/Ship/EnemyShipPawn.cpp`를 생성한 뒤 기존 두 파일에 첫 단계 구현을 추가했다. 부모는 `AShipBase`이며 공통 선체·부력·함포·피해·1회 파괴 처리를 재사용한다. 작업 기록 세 파일은 사용자 체크아웃 확인 후 갱신했다.
- 실제 구현: `EnemyMaxHealth=600`, 독립 `EnemyCombatLevel=0`, 게임 월드에서 1회 초기 체력 적용/생성 위치 HomeTransform 기록, BP 체력·최대 체력·비율·복귀 기준 조회, 준비/파괴 로그. 초기값은 부모 자동 AI 빙의보다 먼저 준비하며 이미 파괴된 배나 반복 초기화로 HP를 되채우지 않는다. 적 명중률은 플레이어 GI를 읽지 않고 적 레벨만 사용한다.
- AI 준비값만 추가: `ChaseTimeLimit=30초`, `ReturnAcceptanceRadius=1000cm`, `RecoveryHealthPerSecond=15`. 모두 조정용 시험값이며 확정 밸런스가 아니다. 현재 자동 추격·복귀·점진 회복·공격 판단은 구현하지 않았다. `AutoPossessPlayer/AutoPossessAI`는 기본 Disabled다.
- 검증: 실제 함수10개를 추출한 독립 C++13시나리오(초기화 순서/반복/사망/미리보기, 잘못된 수치, 비율/명중률) 통과. 소스 리뷰와 UTF8/BOM/CRLF/한국어 각 줄 위 주석 점검 완료. 항구 판정/플레이어 배 복원/통 생성의 추적 대상은 실제 코드에서 APlayerShipPawn으로 한정됨을 확인했다. 검사 스텁 사용이므로 Unreal 빌드/UHT/PIE·부유·피격 성공으로 간주하지 않는다. 지난 공통 전투 수정의 사용자 전체 빌드/PIE 성공도 아직 보고받지 않았다.
- 다음 사용자 단계: 에디터 종료 후 Development Editor/Win64 전체 빌드 → EnemyShipPawn 기반 `BP_EnemyShipPawn` 생성 → 기존 플레이어 배에서 사용하는 선체·돛 에셋/물리·충돌/부력 폰툰/포문·ProjectileClass 설정을 새 적 BP에 지정 → 바다에 한 척 배치 → 부유/플레이어 포탄 피격/파괴1회 확인. C++ 부모 상속은 플레이어 BP 에셋 설정의 복사를 뜻하지 않는다.
- 이후 `EnemyShipAIController`와 해역 스폰 관리자, 추격/복귀/생존 중 회복, 전투 중 하선/입항 잠금, 승패와 플레이어 파괴 후 복귀를 연결한다. 이번 단계에서는 새 AI/BT/맵/BP 에셋을 만들거나 기존 공통 전투 소스를 수정하지 않았다. 상세: [Ship 작업 노트](Private/Ship/_WorkLog.md).

## 2026-10-27 — 적 함선 구현 전 기존 전투 결함 수정 (코드 완료, 사용자 빌드·PIE 대기)

- 사용자 요청에 따라 새 적 함선을 만들기 전에 기존 `CombatComponent`, `ShipBase`, `PlayerShipPawn`의 헤더/구현 6개를 수정했다. 현재 쓰기 가능 상태를 확인했으며 Perforce 체크아웃·속성 변경·submit은 수행하지 않았다.
- 사망 단일화: `CombatComponent::ApplyDamage`가 유한한 양수 피해만 적용하고 최초 체력 소진 시 `bIsDead`를 먼저 잠근다. native `OnDeath` → 유효 소유자의 `Execute_OnDestroyed` 순서로 한 번 알린다. `ShipBase::ApplyDamage_Implementation`의 두 번째 파괴 호출과 null 접근을 제거했다.
- 필수 정지는 `PostInitializeComponents`에서 부모의 자동 AI 빙의 콜백보다 먼저 구독한다. BP 파괴 이벤트가 Parent를 호출하지 않아도 돛·조향·닻·부력·선체 물리·Tick·충돌을 정지하고 기존 5초 선체 제거를 유지한다. 중복 Parent 호출은 정지 잠금으로 무시한다. 플레이어 조준선·숨긴 선체·통 안내는 Tick 없이 즉시 정리한다.
- `IsShipDestroyed()`/`Combat.IsDead()`를 BP 조회로 공개했다. 파괴 후 좌우 발사, 개별 포문 추가 생성, 돛·조향·닻·승하선·통 회수·새 조준을 차단한다. 좌우 발사 시각은 포탄 생성 전에 기록한다. 이미 생성되어 날아가는 포탄의 피해/수명 규칙은 유지한다.
- 명중률 분리: 공통 `GetShipAccuracyBonus()`는 0, `PlayerShipPawn` override만 GI의 플레이어 전투 레벨을 사용한다. 기존 거리 감쇠/레벨 상한20/탄퍼짐/조준 예측 계산은 유지하며 미래 적 함선이 플레이어 레벨을 자동으로 받지 않는다.
- 검증: 실제 함수 본문을 추출한 독립 C++ 17개 회귀 시나리오 및 실제 `SpawnVolley` 본문의 발사 중 사망 검사 1개 통과. native/BP 재진입·Parent 누락·소유자 제거·무효 피해·파괴 후 조작·기존 포탄의 후속 피해·플레이어 전용 보너스를 확인했다. UObject/World/물리/델리게이트는 검사 스텁이므로 Unreal 통합 성공을 뜻하지 않는다. 로컬 UE5.7 API·독립 코드 리뷰·UTF8/BOM/CRLF/한국어 줄 위 주석도 확인했다. AI Unreal 빌드/UHT/에디터/PIE 없음.
- 다음 확인: 에디터 종료 후 Development Editor/Win64 전체 빌드 → 플레이어 배의 기존 좌우 발사/조준 확인 → 치명타와 반복 피해에서 파괴 이벤트 한 번 → 사망 즉시 조준/통 안내 제거 및 새 발사·조작 차단 → 발사한 배가 파괴돼도 기존 포탄의 상대 피해 확인. BP 저장값과 실제 에셋 이벤트는 사용자 확인 대기다.
- 후속 적 함선 작업: `EnemyShipPawn : ShipBase` → AI Controller/해역 관리자 → 추격 제한·원 해역 복귀·점진 회복·전투 중 하선/입항 차단·승패 처리. 이번 선행 수정에는 게임오버/탑승 캐릭터 복구·리스폰/입항 잠금은 포함하지 않았다. 동시 파괴 시 플레이어 패배, 전투 종료 후 비행 포탄 피해 유지 규칙을 이어간다. 추격 30초는 시험 제안이며 사용자 확정 수치는 아니다.
- 상세와 검증 재실행 위치: [Ship 작업 노트](Private/Ship/_WorkLog.md). 기존 통 생성/항차 코드와 맵·BP 에셋은 이번 수정 대상이 아니다.

## 2026-10-27 — 주변 생성 사용자 확인·생성 거리 확대와 화면 기준 보류

- 사용자 확인: 직전 주변 생성 적용 후 "잘 생성 되는거 확인했고"라고 보고했다. 주변 통이 실제 생성되는 점은 사용자 확인이며, 항구 왕복 초기화·소진 복원 방지·장시간 성능 전체를 확인한 것은 아니다.
- 이번 변경: SeaBarrelSpawner 기본 생성 거리 150~400m → 300~700m, 거리 정리 600m → 1000m. 200m 격자/구역당4개/간격25m/활성24개/1초당 최대2회 생성 시도는 유지한다.
- 화면 기준: bUseCameraSpawnGate=true. 실제 로컬 카메라 투영을 각 가장자리20퍼센트 확장하고 통 중심 반경10m 구로 검사한다. 화면 안/가장자리 후보는 거리 띠의75퍼센트부터 허용하므로 기본600~700m, 화면 밖은300~700m에서 생성한다. 전방을 계속 볼 때도 먼 통은 생성되도록 한 규칙이며 완전한 페이드 효과는 아니다.
- 같은 항차 ID·최초 위치·보상·소진 상태는 유지한다. 화면 때문에 대기한 후보는 뒤에 재검사하며 신규 생성과 미회수 재활성화에 모두 적용한다. 기존 활성 통의 부력·회수·접근 시 유지, 입항 정리/재출항 갱신은 변경하지 않았다. 고정 SpawnArea 모드에는 화면 기준이 적용되지 않는다.
- 검증: 로컬 UE5.7 화면 투영/시야 API 및 독립 리뷰, 화면 확장 계산10000사례/거리 경계·옵션·비율 독립 수학 검사, 변경 범위·UTF8/CRLF/한국어 줄 위 주석 확인 완료. Unreal 빌드/UHT/PIE는 AI가 수행하지 않았다. 새 거리·시각 효과는 사용자 검증 대기다.
- 다음 적용: 에디터 종료 후 전체 Editor 빌드→BP Compile/Save→맵에 배치된 스포너의 Min Spawn Distance=30000, Max Spawn Distance=70000, Despawn Distance=100000(cm), Use Camera Spawn Gate=true 확인. 저장된 BP/인스턴스 재정의 값은 C++ 기본값 변경만으로 갱신되지 않을 수 있다. 화면 안600m 미만 새 생성 보류, 전방 먼 생성, 카메라 회전, 회수, 항구 왕복을 확인한다.

## 2026-10-27 — 현재 구현: 공통 인벤토리 명령·주변 통 생성·항차 갱신

- 최신 상태는 이 절과 [Items 작업 노트](Private/Items/_WorkLog.md)를 우선한다. 아래 10월10일 "스포너/랜덤 미구현"은 과거 단계다. 현재 절차 생성/랜덤 보상 코드가 있으며 사용자 로그로 기존 고정 구역12/12 생성, Wheat10+8=18 지급, Saved Wheat x18 및 ESC 인벤토리 표시를 확인했다. 이후 4개/25m 조정은 사용자가 밀도 개선을 확인했다.
- Debug_PrintInventory는 PlayerCharacter에서 StarizonGameInstance 공통 Exec 명령으로 이동했다. 같은 UInventorySubsystem 조회와 빈 목록 안내를 제공한다. 코드 경로 확인 완료, 보행/배 조종 양 상태에서의 명령 PIE 성공은 별도 확인 대기다.
- 새 요청 구현: bGenerateAroundPlayer=true 기본. 200m 격자/구역당4개, 플레이어로부터150~400m 생성, 600m밖 액터 정리, 이 스포너의 활성 통24개 상한, 1초 갱신/최대2개 생성 시도. false는 기존 고정 SpawnArea 모드다. 최초 배치·내용물 기록과 활성 물리 통을 분리했다.
- 사용자 확정 항차 규칙: 같은 항차에서 회수한 통은 재생성하지 않는다. 입항 중 생성 중지/활성 통 제거, 배가 모든 항구 ArrivalArea를 벗어날 때만 VoyageIndex+1/이전 구역·소진 기록 초기화/새 시드로 위치·보상 갱신. 탑승·하선·캐릭터 이동·자동 저장은 출항 판정이 아니다.
- 기존 PortArea 이벤트와 실제 배 겹침을 스포너가 구독·조회한다. 초기 동기화, 중첩 항구 OR, 중복 무시, 복원 대기/오류 보류, 생성/제거 콜백의 항차 변경 방어를 포함한다. PortArea/GI/Ship/인벤토리/저장 본체는 이번 주변 생성 작업에서 수정하지 않았다.
- 검증: 실제 소스에서 추출한 시드·항차 함수의 독립 C++ 검사와 정적 검토 완료. AI Unreal 빌드/UHT/에디터/PIE 없음. 새 주변 생성·항구 왕복·부력 성능은 사용자 확인 대기다. 소진/항차 캐시는 실행 중 상태이며 저장 파일에는 넣지 않았다.
- 다음: 에디터 종료 후 Development Editor/Win64 전체 빌드→주변 관리자 하나/기존 통 BP/새 Nearby 설정 확인→출항 생성·회수·왕복 미복원→입항 정리·재출항 새 항차 확인. Blueprint 재정의값과 수동 배치된 기존 테스트 통은 별도 확인한다.


## 2026-10-10 종료·다음 재개 — 해역 절차 생성과 랜덤 보상

- 사용자가 “일단 마무리하고 이건 다음에 할거로 정리하자”라고 요청했다. 이번에는 문서만 정리하며 새로운 생성/보상 코드나 에셋을 만들지 않는다.
- **사용자 확인:** 전체 빌드 성공 보고 후 “잘뜨고”로 Water 부력의 기본 수면 동작을 확인했다. 배 회수 박스 확대 안내 후 “되는거 같아”는 범위 조정에 대한 잠정 확인이다. 정확한 아이템 증가량·중복 지급·재실행 복원·의뢰 제출을 통과 처리하지 않는다.
- **튜닝 인계:** `BP_PlayerShipPawn`의 `BarrelPickupArea → Box Extent=(1000,800,400)`은 안내한 시작값이다. 실제 BP 저장값/위치는 다음 실행에서 확인하며 C++ 기본값 변경으로 기록하지 않는다. `PickupSphere`는 크기 자동 계산 대상이고 회수 거리는 배 박스로 맞춘다. 두 감지 컴포넌트의 `Hidden in Game`을 해제해 표시하는 방법을 안내했으며 최종 숨김 복구 여부는 미확인이다.
- **현재 코드:** 통은 고정 `ItemID/Quantity`를 지급한다. Water 부력·메쉬 기반 폰툰·2배 크기 기본값과 회수 가드는 구현되어 있다. 통의 영구 소진 ID, 해역 생성 관리자, 랜덤 보상은 아직 없다. PhysicsCore 추가 없이 사용자 빌드가 통과했으므로 취소된 Build.cs 체크아웃 요청을 되풀이하지 않는다.

### 다음 작업 순서

1. 수동 통 하나의 회수 전후 인벤토리 수량과 연타 중복 여부를 짧게 확인한다. 통이 없을 때 기존 하선, 회수 시 하선하지 않는 경로도 확인한다.
2. `SeaBarrelSpawner`(제안, 아직 파일/클래스 미생성)로 작은 시험 해역의 통 배치를 만든다. 월드 시드·생성 버전·구역 좌표·고정 후보 번호를 사용하고 유효 수면/육지·부두 제외/최소 간격을 검사한다.
3. 처음에는 Wheat/Cloth 한 품목과 수량을 통마다 결정한다. 가중치와 수량 범위를 조절할 수 있게 하며 같은 통은 재활성화/이어하기 때 같은 내용물을 재현한다. 확률과 수량은 아직 미정이다.
4. 배 주변 구역만 실제 액터를 활성화하고 먼 구역은 정리한다. 생성/제거 경계 반복을 막고, 하선 시에도 실제 플레이어 배 기준을 유지한다. 비활성화는 회수 기록으로 처리하지 않는다.
5. 회수 ID 기록과 아이템 지급을 기존 진행 상황 갱신 묶음으로 처리해 같은 저장 스냅샷에 반영한다. 왕복/종료·이어하기 중복 생성·지급을 시험한다. 재생성 주기는 별도 미정이다.
6. 디버그 지급 없이 통 물품으로 의뢰 제출 → 보상 → 저장/이어하기까지 확인한다.

- 구현 전 필요한 신규 파일/에셋과 체크아웃 상태는 기존 프로젝트 규칙에 따라 준비한다. 이번 마무리에서 생성 파일을 미리 만들거나 읽기 전용 속성을 바꾸지 않는다. 빌드/에디터/PIE는 사용자 담당이다.
- 상세: [Items 작업 노트](Private/Items/_WorkLog.md), [Ship 작업 노트](Private/Ship/_WorkLog.md), [통 절차 생성 설계](StarizonLight_해상_통_회수_절차생성_설계_v1.md). 아래는 이전 시점의 기록이다.

## 이전 단계 — 2026-10-10 통 Water 부력 전환 및 크기 확대, 빌드 성공 사용자 확인·BP/PIE 대기

- **최신 빌드 상태:** PhysicsCore 직접 호출 제거 후 사용자가 “빌드 되었고 이제 buoyancy 설정부터 해보자”라고 보고했다. 빌드 성공은 사용자 확인이며 새 성공 로그는 별도로 제공되지 않았다. Build.cs 변경/PhysicsCore 추가 없음. 다음은 통 BP 초기값 설정과 Compile/Save, 수면 배치 PIE이며 현재 새 부력/회수 동작 성공까지 확인한 것은 아니다.
- **사용자 근거:** 이전 통을 수면에 배치했고 움직임이 부자연스럽고 너무 작다고 보고, C++ 수정과 확대를 승인했다. 이번 새 부력 코드의 실행 성공이나 기존 회수 성공으로 확대 해석하지 않는다.
- **현행:** `AFloatingBarrel`의 물리 루트는 BarrelMesh. Water `UBuoyancyComponent`와 메쉬 bounds 기반 폰툰 4개를 사용하고 기존 Actor Tick/사인파/수면 높이 강제 설정은 제거했다. 루트 하위 PickupSphere가 이동/확대를 따라간다. SceneRoot/VisualRoot는 기존 BP 참조를 위한 비물리 자식으로만 유지한다.
- **기본값/편집:** `BarrelScale=2`(원본 메쉬 기준 절대 균일 배율), `BarrelMassKg=20`, `FloatStrength=1`, `PontoonHeightOffset=0`(메쉬 로컬 cm). Construction/BeginPlay에서 메쉬 크기에 맞춰 반경/부력 계수를 계산한다. 루트 Transform Scale 대신 Barrel Scale을 조절하며 게임 중 동적 크기 변경은 지원 범위 밖이다. 부력은 UE 5.7의 스케일 차이를 피하려 동기 경로로 고정했다.
- **보존:** 메쉬에는 어떤 Block 응답도 없고 물 감지에 필요한 WorldStatic Overlap만 유지한다. 센서는 WorldDynamic/QueryOnly여서 기존 배 검색과 연결된다. 기존 지급 전 중복 잠금을 유지하며 부력/물리도 지급 전에 끈다. 배/조종/인벤토리/저장 소스는 이번에 변경하지 않았다.
- **다음 단계:** 기존 BP Compile/Save → BarrelMesh 루트, PickupSphere 자식, Buoyancy 1개, 실제 메쉬 Simple Collision 확인 → Class Defaults에서 BarrelScale=2/Mass=20/FloatStrength=1/PontoonHeightOffset=0 → 수면 배치/배로 통과/접근 회수/연타/통 없는 상태 하선 시험. 폰툰 배열과 부력 계수는 코드가 자동 설정하므로 수동 입력을 안내하지 않는다. 물리 구성이 유효하지 않으면 `[Barrel] ... cannot float` 경고가 나오고 물리가 꺼진다. 기존 계층이 남으면 사용자가 새 상속 BP로 비교한다.
- **검증 경계:** 정적 API/소스 검토와 독립 리뷰만 수행했다. AI 빌드/UHT/에디터/PIE 없음. 자연스러운 흔들림은 PIE 튜닝 대기. 절차 생성/랜덤 내용물/통 ID 소진 저장/바다의 수평 표류는 미구현이다. 상세와 튜닝 설명은 [Items 작업 노트](Private/Items/_WorkLog.md).

## 이전 구현 — 2026-10-10 통 회수 네이티브 코드 완료, 빌드·PIE 대기

- 최신 사용자 요청에 따라 생성된 `AFloatingBarrel` 및 기존 `APlayerShipPawn` 네 소스를 수정했다. 통은 메쉬 비충돌/감지 구체 QueryOnly, 수면 추종+간단한 흔들림, 배에서만 명시적 회수, 지급 전 소진 잠금, 기존 InventorySubsystem.AddItem을 사용한다.
- 배는 BarrelPickupArea를 기준으로 가까운 통을 0.15초마다 찾고 입력/지급 시 재검증한다. 통 회수와 하선은 같은 입력에서 동시 실행되지 않는다. GetCurrentFloatingBarrel/GetBarrelInteractionText/OnBarrelTargetChanged가 UI 연결점이며 기존 WBP 에셋은 수정하지 않았다.
- 다음 한 단계: 사용자 에디터 종료 후 Development Editor/Win64 전체 빌드와 재실행. 이후 FloatingBarrel 상속 BP의 메쉬와 내용물을 설정하고 배 박스 범위를 조정한다. 상세 기본값과 사용자 시험은 [Items 작업 노트](Private/Items/_WorkLog.md), [Ship 작업 노트](Private/Ship/_WorkLog.md).
- 정적 소스/API 검토만 완료했으며 AI 빌드/UHT/PIE는 없음. 절차 생성, 소진 ID 저장/복원, 재생성 정책 구현은 남아 있다. 수동 배치 통은 레벨 재시작 시 다시 생기므로 아이템 저장 성공을 통 소진 저장 성공으로 기록하면 안 된다. 통당 런타임 중복 지급 방지와 영구 소진 기록은 다르다.
- 파일 쓰기 가능 상태를 확인했고, 새 Items/_WorkLog.md는 사용자 명시 허용으로 생성했다. 직접 Perforce 체크아웃/submit이나 에셋 생성은 하지 않았다.

## 2026-10-05 작업 계획 — 인벤토리 UI 마무리와 해상 회수 루프

- 기록일: 2026-10-04. 사용자는 오늘 작업을 마무리하고, 내일 남은 UI 문제·골드 표시·바다의 통 회수를 연결해 일반 플레이 루프까지 진행하기로 했다. 이번 갱신은 기존 문서 정리만 완료한 것이며, 아래 미완료 기능을 구현한 것으로 처리하지 않는다.
- 이번 세션은 사용자가 Blueprint를 직접 편집하고 실행 화면/로그를 제공한 작업이다. AI는 C++/에셋을 변경하거나 빌드·UHT·PIE를 실행하지 않았다.

### 오늘 확인한 지점

- 사용자 확인: ESC 메뉴가 표시되고 마우스로 설정 버튼을 누를 수 있게 됨. 공통 ESC 입력은 BP_StarizonPlayerController에 배치했다. 보행·배 조종 각각의 전체 회귀 시험은 내일 다시 확인한다.
- WBP_InventorySlot의 SetItemData에 아이콘·이름·수량 표시를 연결했고, WBP_EscMenu1의 ItemIconMap(Name → Texture2D)과 InventorySubsystem 조회로 밀/천을 표시했다. 슬롯은 180×180 정사각형으로 조정하도록 안내했다.
- 사용자 확인: 여러 품목이 같은 칸에 겹치던 현상 수정 후 “나란히 표시”됨. 직전 그래프에는 Column의 SlotIndex % 1과 슬롯 추가 후 SlotIndex 증가 누락이 있었다. 올바른 배치는 Row=SlotIndex/3(정수), Column=SlotIndex%3, 추가 직후 SlotIndex+1이며 초기화는 반복문 밖에서 0으로 한다.
- 사용자 실행 화면: InventoryBorder의 Horizontal Box Slot 왼쪽 Padding=50으로 금색 프레임과 목록의 위치를 보정하자 아이콘이 안쪽으로 들어왔다. 이후 안쪽 Padding을 조정했으므로 최종 값은 실제 에셋에서 재확인한다. 바깥 Padding과 Content Padding은 구별한다. Border의 Content Padding과 자식 ScrollBox의 Border Slot Padding은 연동되는 같은 안쪽 여백이다.
- **후속 사용자 확인(2026-10-04): 퀘스트/인벤토리 ESC 충돌 항목은 완료.** 사용자가 해당 항목을 인용해 “이건 했어”라고 명시했다. 퀘스트 창이 있으면 ESC로 먼저 닫고 없으면 인벤토리를 토글하는 작업은 사용자 완료 확인으로 갱신한다. AI가 실행/최종 그래프를 별도로 검증한 것은 아니다.

### 내일 순서와 완료 기준

1. [x] **퀘스트/인벤토리 ESC 충돌 — 사용자 완료 확인(2026-10-04).** ESC → Get All Widgets Of Class(WBP_QuestProposal1, Top Level Only=true) → Found Widgets.Length > 0 분기. True는 GET(0)의 CloseDialogue를 호출하고 끝내며 False만 기존 IsValid(EscMenuRef)로 연결하는 수정 항목을 사용자가 완료했다고 확인했다. 퀘스트 닫기 → 인벤토리 열기/닫기 → 커서·게임 조작 복귀를 포함한 해당 항목을 완료로 기록한다. 새 최종 배선/실행 결과를 AI가 독립 검증한 것으로 쓰지 않는다. 이 완료 항목을 내일 미완료 작업으로 다시 요구하지 않는다. 설정 창 왕복과 별도 경로는 남은 UI 확인 범위다.
2. [ ] **골드 표시.** gold는 InventorySubsystem에 저장하는 화폐이며 보상 지급 시 bIsTradeGood=false다. DT_TradeGoods에 gold 행이 없다고 저장/보유량이 없는 것은 아니다. 현재 슬롯 필터 ItemID != gold는 유지하고, WBP_EscMenu1에 Txt_Gold를 만들어 GetItemCount(gold) → Format Text("보유 골드: {Gold}") → SetText로 표시한다. RefreshInventory의 아이템 반복문 밖에서 한 번 갱신하며, 없는 경우 0 표시/보상 후 메뉴 재열기/이어하기 값을 확인한다. 안내만 했고 구현 확인은 없다.
3. [ ] **남은 인벤토리·선박 정보 오류 확인.** GetDurabilityText의 Accessed None(GetComponentByClass 결과/AsShip_Base)을 다시 연다. 보행 중에는 Possessed Pawn이 배가 아닐 수 있으므로 실제 플레이어 배 참조와 CombatComponent 유효성을 확인한다. 실패 상태를 진짜 내구도 0/0으로 표시하지 않는다. ShipRank의 실제 데이터 연결, Cannonball 보유량 표시를 점검한다. 현재 발사 코드에는 인벤토리 포탄 소비 연결이 확인되지 않았으므로 표시와 소비를 별도 작업으로 구분한다. 맨 아래 0은 사용자 설명상 속도이며 포탄 수량으로 오인하지 않는다. 속도 표시는 후순위/숨김 후보다. 여러 품목의 3열·줄바꿈·스크롤·오른쪽 프레임·빈 인벤토리를 확인하고, 획득/제출 후 UI 갱신 경로를 연결한다.
4. [ ] **바다의 통/박스 최소 획득 구현.** 기존 메쉬/관련 BP를 먼저 확인한 뒤 필요한 에셋/파일은 사용자가 생성한다. 우선 수면에 배치한 통에 품목 ID·수량(Wheat/Cloth)을 설정해 테스트한다. 배가 가까이 가면 대상과 상호작용 안내가 표시되고, 키를 눌렀을 때 기존 InventorySubsystem.AddItem으로 지급한 뒤 중복 지급을 막고 통을 제거/소진 처리한다. 접근만으로 자동 획득하지 않는다. 현재 배 IA_Interact는 HandleExitShip → ExitShip에 연결돼 있으므로 회수할 대상이 있으면 회수, 없으면 기존 하선으로 분기해 한 번의 입력으로 회수와 하선이 동시에 실행되지 않게 한다. 수면 위치·간단한 부유 표현을 확인하고, 재생성/소진 상태의 저장 정책은 구현 전에 정한다. 분포·랜덤 보상·정교한 물리 부유는 최소 루프 이후로 둔다.
5. [ ] **일반 플레이 한 바퀴 검증.** 상인 퀘스트 수락 → 출항 → 배에서 통 회수 → 인벤토리 수량 확인 → 귀항/하선 → 상인 제출 → 골드·상인 재고 반영 → 다음 제안/재방문으로 다시 출항. 필요한 물품을 통에서 구할 수 있도록 초기 테스트 배치를 준비하고 디버그 아이템 지급 없이 한 번 완료한다. 아이템 회수 직후와 퀘스트 제출 직후 종료/이어하기를 각각 확인한다. 통 자체의 소진/재생성 상태 저장과 플레이어 인벤토리 저장은 별개로 판정한다.

- 내일 목표: **통에서 구한 물품으로 퀘스트 하나를 완료하고, 보상과 저장까지 확인하여 다음 항해를 시작할 수 있는 상태.**
- 첫 재개 위치: **WBP_EscMenu1의 Txt_Gold 추가와 GetItemCount(gold) 표시 연결부터 진행한다.** ESC 충돌은 사용자 완료 확인 항목이다.
- 상세: [Player 작업 노트](Private/Player/_WorkLog.md), [퀘스트 BP 작업 노트](Private/NPC/Blueprint_WorkLog.md), [Ship 작업 노트](Private/Ship/_WorkLog.md).

## 이전 계획 — 2026-10-04 상인 작업 종료 시점의 플레이 반복 흐름

- **사용자 결정:** 오늘 상인 재고 저장·복원 작업은 여기서 마무리한다. 남은 수정/추가 시험은 다음에 진행하고, 다음 기능 우선순위는 플레이어 인벤토리 UI와 필드 물품 획득이다. 이번 후속은 문서 정리만 하며 새 기능 구현을 시작하지 않는다.
- **확인된 종료 지점:** 아이템 추가 자동 저장·재실행 복원, Fetch 제출 후 플레이어 Wheat 149/gold 408/ActiveQuests 0와 상인 Wheat 20/Cloth 2 보존, 이후 Cloth 4개 제안. 상세 근거/미검증 범위는 아래 최신 검증 절.
- **1단계 계획: 인벤토리 UI.** 먼저 기존 위젯/에셋 구성을 확인한다. 최소 범위는 열기/닫기, 아이템 이름·수량·보유 골드·빈 상태 표시, 획득/제출/로드 후 갱신, 닫은 뒤 게임 입력 복구. 기존 InventorySubsystem.GetAllItems/GetItemCount와 OnInventoryChanged, GI.GetItemDisplayName를 재사용한다. UI 전용 수량 사본을 진행 데이터로 저장하지 않는다.
- **2단계 계획: 해상 부유 물품 회수.** 사용자 후속 방향: 바다에 떠 있는 통/박스에 배로 접근하고 상호작용으로 획득한다. 배 조종 중 회수 가능 범위의 대상 안내 → 상호작용 → 기존 플레이어 인벤토리 증가 → 획득 안내/UI 갱신·자동 저장을 연결한다. 첫 시험 내용물은 Wheat/Cloth 후보이며 부유물 외형과 지급 품목을 구분한다. 기존 에셋/획득 액터를 확인한 뒤 수면 표현, 배 기준 감지 범위, 복수 대상 선택, 지급량, 재생성 주기·획득 상태 저장 정책을 정한다. 가까이 가는 것만으로 자동 획득하지 않으며 한 대상의 중복 지급을 막는다.
- **입력 확인/제안(미구현):** 현재 PlayerShipPawn.SetupPlayerInputComponent의 IA_Interact(Started)는 HandleExitShip → ExitShip에 연결돼 있다. 회수 가능한 대상이 있으면 회수 우선, 없으면 기존 하선으로 분기하는 방식을 제안한다. 한 번의 입력으로 회수와 하선이 함께 실행되지 않아야 한다. 배 조종 중 인벤토리 UI를 닫을 때도 해당 배 입력을 복구한다.
- **3단계 계획: 일반 플레이 반복 시험.** 퀘스트 수락 → 출항 → 바다의 통/박스를 배에서 회수 → UI 수량 확인 → 귀항·상인 제출 → 보상·재고 반영 → 출항/재방문 또는 날짜 진행에 따른 다음 제안 → 다시 플레이. 디버그 아이템 지급 없이 수행하고 중간 종료/이어하기도 포함한다. 매 대화 강제 재생성으로 기존 방문/재고 정책을 우회하지 않는다.
- **다음 세션 시작점:** 기존 인벤토리 UI와 획득 액터 존재 여부를 확인하고 최소 UI부터 연결. 새 파일/위젯 에셋이 필요하면 경로/용도를 안내해 사용자가 생성하는 기존 절차를 따른다. 사용자 빌드/에디터/PIE 원칙 유지.
- **별도 남은 검증:** 천 제출·보상, Sell, 날짜 리필, 새 게임 초기화, 저장 실패/재시도, 중복 제출, 패키징. 이번 우선순위 변경으로 통과 처리하지 않음. 일반 플레이 획득은 Q01의 물품·자금 확보와 Q04 거래 시험을 연결하는 다음 단계이며 아직 구현/검증 완료가 아니다.

## 최신 검증 — 2026-10-04 상인 재고 보존·후속 제안 변경 사용자 확인

- **판정:** 사용자 제공 후속 실행 로그에서 구형 저장 첫 이행 → 밀 퀘스트 제출 → 저장 → 실행 종료/새 실행 → 이어하기의 플레이어·상인 재고 보존을 확인. 이 Fetch 경로는 통과로 기록한다.
- **전후:** 제출 전 플레이어 Wheat 166/gold 272, 상인 Day 0/Cloth 2/Wheat 3, 수락 후 ActiveQuests 1. Wheat 17 제출/gold 136 지급 뒤 플레이어 Wheat 149/gold 408/ActiveQuests 0, 상인 Day 0/Cloth 2/Wheat 20으로 저장. 새 실행의 Load/Kingdom 복귀 직후 Saved에서도 동일한 값이 유지됨.
- **다음 제안:** 재실행 후 서버 생성 응답이 Wheat 17에서 Cloth 4로 바뀌었다. 복원된 재고를 바탕으로 품목·수량이 달라지는 경로 확인. 이후 ActiveQuests 1은 로그에 있지만 퀘스트 ID는 생략돼 있음. 천 퀘스트의 보상 금액·제출 완료는 이 로그에 없으므로 미검증.
- **이행 경고:** 첫 실행의 No stock records in save는 기존 저장에 상인 필드가 없던 정상 이행 안내. 다음 실행에는 해당 경고가 없으며 저장된 Wheat 20/Cloth 2가 유지된다. 같은 Day 0 재실행에서 재고가 초기화되거나 추가 리필되지 않은 사례도 확인.
- **남은 범위:** 날짜 증가/미로드 기간 리필, Sell 후 복원, 새 게임 초기화, 저장 실패/재시도, 중복 제출, 천 제출·보상, 패키징 연속 시험은 별도. Q08 전체 통과로 확대하지 않는다. 사용자 실행 로그가 근거이며 빌드 로그/빌드 ID·정확한 실행 환경은 제공되지 않음. AI 빌드/UHT/PIE 없음.
- 이번 후속은 기존 작업 노트 2개와 CLAUDE.md/AI_HANDOFF.md에 검증 결과만 반영했다. 아래 구현 시점의 사용자 시험 대기 표기는 당시 이력이다.

## 구현 기록 — 2026-10-04 상인 재고 저장·복원

- **새 실행 근거:** Saved/Logs/GameCapstone.log의 10월 4일 Fetch 제출 후 Wheat 183/gold 136/ActiveQuests 0 저장·재실행 복원, 다음 제출 후 Wheat 166/gold 272/ActiveQuests 0 저장·복원을 확인했다. 플레이어 거래 결과는 유지되지만 두 제출 모두 상인 Wheat가 20으로 끝나고 매번 재시작 후 Wheat 17/136골드 제안이 재생성됐다.
- **원인/계산:** 기존 SaveGameStarizon에 상인 재고가 없었다. 현 수량은 MaxStock/2 - 재고, 보상은 수량 × BasePrice × 1.0. 밀 초기 재고 3/목표 20이 반복되어 17/136이 반복된다. LLM은 대사를 생성하고 수량/보상은 코드가 확정한다. 이번 작업은 난수·경제 밸런스 변경이 아니다.
- **코드 완료:** 기존 SaveGameStarizon.h에 FMerchantStockSaveData(Inventory, LastRestockDay) 및 MerchantID별 MerchantStocks를 추가했다. GI가 로드/보관/저장하고 PrepareNewGame 성공 시 캐시를 비운다. 월드에 아직 없는 상인의 저장 레코드도 유지한다.
- **복원/거래:** MerchantNPC.BeginPlay에서 초기 설정 뒤 저장 재고를 복원하고 포트 바인딩/제안보다 먼저 적용한다. 초기 등록·일일 리필·제출 뒤 재고를 GI에 기록한다. SubmitAcceptedQuest의 기존 저장 보류 구간 안에서 재고 기록을 끝내 플레이어 물품/골드/퀘스트와 같은 저장 파일에 반영한다.
- **재입고:** 마지막 반영 날짜를 보관해 같은 날짜 재실행 시 추가 리필하지 않는다. 상인이 다시 로드될 때 게임 날짜 차이만큼 기존 생산 공식을 적용한다. 기록은 변경 자동 저장의 dirty/다음 틱 큐, 거래 보류, 항구 복귀 보호, 실패 재시도 정책을 사용한다.
- **기존 저장:** 재고 항목 없는 저장은 플레이어 진행을 보존하고 상인만 배치 초기값부터 기록한다. 과거 제출 재고는 복구 불가. 저장 파일 삭제 불필요. 기존 Accepted 퀘스트 조건은 재계산하지 않는다. MerchantID는 유일하고 안정적이어야 하며 변경하면 별도 상인으로 취급된다.
- **적용/확인:** 사용자 에디터 종료 → Development Editor/Win64 전체 빌드 → 재실행. Blueprint 제출 배선 변경 없음. 새 코드에서 제출/저장 후 [MerchantStock] Saved와 재실행의 Restored에서 같은 Day/재고를 비교한다. 같은 날 Wheat=20 복원 시 그 밀은 Fetch 부족 조건(<25%)에 해당하지 않는다. 다른 품목 또는 날짜 진행으로 새 제안이 생길 수 있다.
- **검증 경계:** 선언/정의·저장/복원/초기화 순서, 로컬 UE 직렬화 코드, 변경 범위/BOM/줄바꿈 정적 확인. AI 빌드/UHT/PIE 없음. 새 상인 저장 포맷 실행 검증, Sell/일일 리필/새 게임/구형 저장 이행/실패 재시도는 사용자 시험 대기.
- **범위/남음:** 기존 소스 5개와 문서 4개만 변경. 재고 변경은 현재 C++ 초기화·리필·제출 경로에서 기록하며 향후 BP 직접 재고 수정/다른 거래 경로에는 기록 호출이 필요하다. 방문/제안/Completed 상태 자체는 여전히 런타임 전용. 메인 목표 단계 저장, 종료 저장, Q08 전체 검증은 남음.
- 상세: [SystemManager/_WorkLog.md](Private/SystemManager/_WorkLog.md), [NPC/_WorkLog.md](Private/NPC/_WorkLog.md).

## 이전 상태 — 2026-10-04 인벤토리 변경 자동 저장

- **사용자 요청/원인:** 입항 뒤 Debug_AddItem Wheat 200 → 저장 없이 종료 → 이어하기에서 0개로 복원. 10월 4일 사용자 로그와 Saved/Logs/GameCapstone.log에서 추가 뒤 저장 호출이 없음을 확인했다. 사용자 승인으로 변경 감지 자동 저장 + 거래 묶음 저장 + 로드/초기화 보호를 구현했다.
- **코드:** GI.Init에서 InventorySubsystem.OnInventoryChanged를 구독한다. LV_MainMap(PIE 접두사 제거)의 정상 플레이 변경만 dirty로 표시하고 같은 프레임 알림을 다음 틱에 한 번 저장한다. 기존 SaveToSlot BP 시그니처/StarizonAutoSave 포맷은 유지한다. 인벤토리 소스와 BP 에셋은 수정하지 않았다.
- **거래:** GI.TryCompleteQuest와 MerchantNPC.SubmitAcceptedQuest에 중첩 가능한 동기 저장 보류 구간을 적용했다. 차감/골드/경험치/퀘스트 제거/상인 상태 처리 뒤 가장 바깥 구간 종료 시 한 번 저장한다. GI 직접 완료 재진입은 차단한다. 상인 재고 자체는 여전히 저장 형식에 없으며, 이번 변경을 재고 저장 구현으로 해석하지 않는다.
- **보호:** LoadFromSlot/PrepareNewGame 적용 중 변경 알림·직접 저장 제외, 성공한 로드/새 게임은 이전 예약/dirty를 정리한다. 거래/쓰기 도중 로드·리셋을 차단한다. 기존 항구 복귀 보류도 유지한다. LV_World/종료 중 저장 차단, Shutdown은 예약 취소·구독 해제만 수행한다.
- **실패:** 쓰기/필수 시스템 실패는 메모리와 dirty를 유지. 오류 로그/ClientMessage/OnProgressSaveFailed로 통지하고 HasUnsavedProgress/GetProgressSaveError/RetryPendingSave를 BP에 노출한다. 다음 변경 또는 명시적 재시도로 다시 저장하며 성공할 때만 dirty/오류를 지운다. 실패 UI 위젯/자동 주기 재시도/종료 버튼 저장은 미연결.
- **로그:** 실제 저장 성공에 Inventory=[Wheat x200, ...]와 ActiveQuests 수를 출력한다. 기존 인벤토리 직렬화 형식은 변경하지 않았다.
- **후속 실행 근거(수정 전):** 10월 4일 사용자 로그에 Island1/Kingdom PortRestore Restored, Surface swimming→Walking, 해상 탑승 Possess Success fromWater=true가 있다. 기존 복귀/해상 탑승 경로의 실행 근거로 추가하며 이번 자동 저장 패치의 실행 증거로 확대하지 않는다.
- **사용자 실행 확인(패치 후):** 밀 0개 → Debug_AddItem Wheat 200 → Saved Inventory=[Wheat x200] → 실행 종료/새 실행 → Load/Kingdom 복귀 → Saved Inventory=[Wheat x200] → Debug_PrintInventory Wheat x200. 재입항 없이 아이템 추가 자동 저장과 이어하기 수량 복원 경로 통과. ActiveQuests=1도 양쪽 로그에서 유지되지만 퀘스트 상세/제출 후 상태 전체 검증은 별도다.
- **검증 범위:** 선언/정의, 동기 거래·실패·취소 순서와 로컬 UE 5.7 API 정적 확인, 원본 BOM/줄바꿈·무관 변경 보존 확인. 패치 후 일반 아이템 추가 자동 저장/실행 재시작 복원은 위 사용자 로그로 확인. 거래 후 최종 상태 복원·저장 실패/재시도·새 게임 회귀·패키징은 별도 대기. AI 빌드/UHT/에디터/PIE 없음.
- **범위/남음:** 기존 GI h/cpp, MerchantNPC.cpp 및 기존 문서 4개. 새 파일/에셋·체크아웃/속성 변경 없음. 일반 획득은 다음 틱 저장이므로 그 전에 강제 종료한 변화까지 보장하지 않는다. 현재 자동 저장 허용 맵은 LV_MainMap이며 다른 플레이 맵 추가 시 정책도 갱신한다. 상인 재고/목표 단계 저장·정상 종료 저장은 후속 범위.
- 상세: [SystemManager/_WorkLog.md](Private/SystemManager/_WorkLog.md), [NPC/_WorkLog.md](Private/NPC/_WorkLog.md).

## 이전 상태 — 2026-09-30 수면 이동 / 해상 재탑승

- **사용자 선택:** 수면에 떠서 기존 이동 키로 배에 접근 → 배 옆에서 기존 상호작용 키로 탑승. 코드 반영. 지정 갑판 하선은 사용자 동작 확인, 나머지 개별 경로는 별도 검증 대기.
- **후속 사용자 확인:** Use Custom Disembark Point 켜기/갑판 마커 배치 안내 직후 "확인했어 잘되네" 보고. 직전 설정에 대한 고정 갑판 하선 확인으로 기록한다. 수면 이동·해상 재탑승 전체 시험이나 빌드 로그 확인으로 확대하지 않는다.
- **플레이어:** 기존 PlayerCharacter.h/.cpp에 UPlayerSurfaceMovementComponent를 추가하고 기본 이동 컴포넌트로 지정. 실제 WaterBody 영역/파도 표면을 조회하여 MOVE_Swimming으로 수면 높이 유지, 캡슐 Sweep/Slide/StepUp 사용. 얕은 해안은 Walking, 물 밖은 Falling. 잠수/익사/수영 애니메이션은 미구현.
- **배:** WaterBoardingArea 박스와 수영 전용 CanBoardFromWater 검사 추가. 기존 150cm 보행 상호작용은 유지. 해상 승선 전에 안전한 갑판을 확인하고 이후 하선에는 기존 DisembarkPoint를 사용한다. 조종 전환 실패 복구/이미 조종 중인 배 차단 포함.
- **사용자 적용:** 에디터 종료 → Development Editor/Win64 전체 빌드 → 재실행. BP_PlayerCharacter의 CharacterMovement에 Surface 설정 확인. BP_PlayerShipPawn의 WaterBoardingArea를 수면/선체 양옆에 맞추고 DisembarkPoint를 빈 갑판 바닥에 배치. 별도 PhysicsVolume/새 입력 그래프는 필요 없으며 WaterBody 충돌 Query가 필요하다.
- **시험:** 물 진입/수면 유지/이동·시점/해안 복귀 → 박스 밖 탑승 차단 → 물에서 승선·조종·갑판 하차 → 기존 갑판 탑승 회귀. [PlayerWater], [ShipBoard] fromWater=true 로그와 실제 조작으로 확인. 코드 확인을 플레이 성공으로 확대하지 않는다.
- **범위:** 기존 PlayerCharacter.h/.cpp, PlayerShipPawn.h/.cpp와 기존 문서 4개만 갱신. 새 파일·에셋/자동 체크아웃/AI 빌드·UHT·PIE 없음. 직전 PortArea 복귀 박스/화살표는 유지하며 그 실행 검증도 아직 별도 대기.
- 상세: [Player/_WorkLog.md](Private/Player/_WorkLog.md), [Ship/_WorkLog.md](Private/Ship/_WorkLog.md).

## 이전 상태 — 2026-09-30 마지막 항구 복귀 / 캐릭터 배치 박스

- [LATEST: 코드] PlayerReturnBox(UBoxComponent)를 기존 PlayerReturnPoint 아래에, PlayerReturnDirection(UArrowComponent)을 박스 아래에 추가했다. Extent=(50,50,100)/상대 Z=100으로 기존 발 기준을 보존한다. 캐릭터는 박스 아래면 중앙/화살표 월드 Yaw로 복귀한다. ShipReturnPoint 아래의 ShipReturnBox(Extent 500,200,200)와 그 자식 ShipReturnDirection도 추가했다. 배는 박스 중심/화살표 월드 Yaw로 복귀한다. 배 박스 크기는 대략적인 조절용 가이드이고 실제 Hull 충돌 검사는 유지한다.
- [LATEST: 표시] 플레이어 박스/화살표는 초록, 배 박스/화살표는 청록. 박스를 이동/회전하면 자식 화살표가 따라가며 별도 화살표 Yaw 회전도 실제 복귀 방향에 반영한다. 두 박스는 NoCollision, 모두 게임 중 숨김. 기존 ReturnPoint는 저장 위치 호환 부모로 유지하되 자체 화살표를 숨긴다.
- [LATEST: 사용자 방식] PlayerReturnBox 컴포넌트만 선택하여 수동으로 End 키로 랜드스케이프에 붙인다. 박스 중심/기즈모가 공중에 있는 것은 정상이고, PortArea 액터 전체는 옮기지 않는다. 레벨 저장 후 이어하기 시험. 새 컴포넌트 반영을 위해 사용자 전체 Editor 빌드/재시작 필요.
- [LATEST: 진단] 바닥 미검출(좌표/검사 범위), 시작부터 장애물 겹침(Actor/Component), 보행 불가 면(Actor/Component/NormalZ)으로 오류를 분리했다. 박스 크기/기울기 안내도 추가. 사용자 기존 Kingdom 오류의 실제 원인은 아직 미확인이다.
- [LATEST: 실행/범위] 기존 복귀 코드의 Island1 컨트롤러/설정 실패 및 Kingdom 바닥 실패 로그는 사용자 실행 확인. Auto Possess Player/AI 둘 다 Disabled를 안내했다. 이번 박스 후속은 소스 2개/기존 문서 3개만 수정, AI 빌드/PIE 없음. 아래는 기본 복귀 구조의 이력이며 최신 배치 방법은 이 항목과 SystemManager 작업 노트 최신 절을 우선한다.

- [DESIGN: 사용자 동의] 항구별 캐릭터 발 위치와 배 루트 위치/방향을 지정하고, 이어하기에서 기존 캐릭터와 배 한 척을 마지막 항구로 이동한다. 정상 항해 중 입항에는 배 스폰/순간이동을 하지 않는다.
- [CONFIRMED: 코드] PortArea에 PlayerReturnPoint / ShipReturnPoint(UArrowComponent), bReturnPointsConfigured를 추가했다. 복귀에는 고유 PortID, 단일 미소유 플레이어 배, 캐릭터 소유, 항구 겹침/선체 장애물/보행 바닥/최종 캡슐 공간 확인이 필요하다.
- [CONFIRMED: 코드] LoadFromSlot 성공 시 보호 상태를 먼저 설정하고 다음 PostLoadMapWithWorld에서 이동한다. PortArea 입항 처리, GI.SetLastPort/SaveToSlot 및 MerchantNPC의 초기 겹침 등록을 보호 상태 동안 보류한다. 이동 성공 후에만 해제하고 항구 겹침을 다시 검사한다.
- [CONFIRMED: 코드] 월드 준비 지연은 0.1초 간격 재시도 후 10초 경과 검사에서 실패 확정. 실패는 로그/ClientMessage/OnPortRestoreFinished(false, 이유), BP 조회 GetPortRestoreError로 전달하고 저장 보호는 유지한다. 배포용 오류 위젯/전체 조작 잠금은 미구현이다.
- [CONFIRMED: 코드] SaveToSlot은 SaveGameToSlot 반환 bool에 따라 실제 Saved 또는 오류 로그를 남긴다. 저장 구조체 변경 없음. LastPortID=None이면 기본 시작, PrepareNewGame 성공은 복귀 보류도 초기화한다.
- [CONFIRMED: 이전 실행 로그] 9월 30일 사용자 세션에 [NewGame] Prepared, LV_World/BP_LobbyGameMode, LV_MainMap/BP_StarizonGameMode, Kingdom→Island1 입항이 있다. 이 로그는 새 게임 준비의 실행 근거이며 이번 복귀 구현의 빌드/실행 증거는 아니다.
- [NEXT] 사용자 에디터 종료/전체 빌드/재시작 후 LV_MainMap의 Kingdom/Island1 PortArea별 화살표를 배치하고 Return Points Configured를 켠다. 이어하기 BP는 Load From Slot 성공 Branch → LV_MainMap 유지. 상세 배치와 재현 절차는 [SystemManager/_WorkLog.md](Private/SystemManager/_WorkLog.md) 최신 절.
- [UNKNOWN] 새 코드 UHT/컴파일/PIE, 실제 마지막 항구 복귀와 안전한 탑승, 오류 UI. 기존 저장의 LastPortID가 이미 Kingdom이면 패치만으로 Island1을 되찾지 못하므로 새 Island1 입항/저장 로그부터 시험한다.
- [SCOPE] 기존 C++ 5개 및 문서 4개 수정, 새 파일/에셋·직접 Perforce 체크아웃/속성 해제·AI 빌드/PIE 없음. 상인 재고/메인 목표 단계 저장과 Q08 전체 검증은 계속 남는다. 기존 상인 UI 작업을 재작성하지 않는다.

## 이전 상태 — 2026-09-30 새 게임 초기화 API / 시작 화면 연결 대기

- [CONFIRMED: 코드] StarizonGameInstance.h/.cpp에 bool PrepareNewGame(FString& FailReason) 추가. BlueprintCallable Save 카테고리, Return Value=bool / Fail Reason=String 출력. ResetSaveData의 슬롯 삭제 전용 기능은 유지.
- [CONFIRMED: 코드] Inventory/WorldTime/MainQuest 서브시스템을 먼저 확인하고 StarizonAutoSave(UserIndex=0)가 있으면 삭제 결과를 검사한다. 저장 없음은 정상 성공. 필요한 시스템 없음/삭제 실패면 초기화 이전에 false로 반환한다.
- [CONFIRMED: 코드] 성공 시 Inventory(골드 포함)/ActiveQuests 비움, Merchant/Combat 레벨 1·경험치 0, LastPortID=None, WorldTime 날짜와 하루 경과 시간 0, MainQuest.CurrentStageIndex=0. 나머지 초기화를 마친 뒤 SetAllItems의 인벤토리 알림과 레벨 알림을 보낸다. 시작 지급품/자금은 미정이며 빈 인벤토리를 사용한다.
- [DESIGN] 시작 화면에서만 호출하고 true 직후 플레이 맵을 새로 연다. 함수 자체는 맵 이동/새 저장/월드 액터 리셋을 수행하지 않는다. 새 월드에서 생성되는 상인/플레이어/함선의 초기값과 재입항 상태는 BP 기본 설정 및 사용자 PIE 검증 대상이다. 날짜 초기화는 상인 리필용 이벤트를 발생시키지 않는다.
- [CONFIRMED: 사용자 지정/설정] LV_World=시작 화면, LV_MainMap=실제 플레이. 현재 GameDefaultMap=LV_World, GameInstanceClass=StarizonGameInstance. 맵 목적지는 /Game/_Main/01_Level/LV_MainMap. 메뉴에만 별도 BP_LobbyGameMode를 적용하는 안내까지 했으며 최종 World Settings/카메라 설정은 미확인이다.
- [CONFIRMED: 사용자 최신 그래프] 설정 버튼의 Create WBP Settings.ReturnValue → Set CallRef.Target 및 AddToViewport.Target, Self → CallRef, AddToViewport 이후 메뉴 Self Collapsed 배선. 이 부분을 다시 오류로 지적하지 않는다. 설정 위젯 닫기/메뉴 복귀 실행은 미검증이다.
- [PARTIAL] 전체 메뉴 화면에서 NewGame/Continue가 LV_World로 연결되고 Continue가 LoadFromSlot 결과를 검사하지 않는 문제를 안내했다. 후속 설정 화면만으로 목적지/Continue Branch 수정 완료를 단정하지 않는다. NewGame Prepare API는 이번에 추가했으므로 사용자 전체 빌드와 연결이 필요하다.
- [NEXT] 에디터 종료 → Development Editor 전체 빌드 → 재시작 → Btn_NewGame.OnClicked → Prepare New Game(Target=캐시 Game Instance) → Branch(Return Value), True만 Open Level(LV_MainMap), False는 Fail Reason 안내. 개발용 Print String과 배포용 Text 오류 안내를 구분. 연결/검증 상세는 [SystemManager/_WorkLog.md](Private/SystemManager/_WorkLog.md)의 2026-09-30 절.
- [UNKNOWN] 실제 새 게임/이어하기/디스크 삭제·저장·재실행·조작 복귀. 기존 SaveToSlot은 저장 bool을 검사하지 않으며 MainQuest 단계/상인 재고는 저장 형식에 없다. 초기화 구현을 Q01·Q08 전체 통과로 확대하지 않는다.
- [SCOPE] 사용자 체크아웃 확인 후 기존 C++ 2개와 문서 3개 수정. 새 파일/에셋 생성, 직접 체크아웃, AI UHT/빌드/PIE 없음. 기존 상인 부족 안내는 사용자 확인됐고 시작 화면 작업으로 전환했다. Sell/차감 없음/중복 제출 등 미검증 항목은 별도 유지.

## 이전 상태 — 2026-09-25 제출 버튼 완료 처리

사용자가 제출 버튼 방식으로 전환을 요청하고 Perforce 쓰기 허용을 알렸다. 대상 파일의 쓰기 가능 상태를 재확인한 뒤 기존 MerchantNPC.h/.cpp와 문서 네 개를 수정했다. 새 파일·에셋, 직접 체크아웃, AI Unreal 빌드/PIE는 없다.

- **코드 반영:** 재대화의 CheckQuestExpiry 자동 호출 제거. `SubmitAcceptedQuest`가 표시 QuestID/VisitSerial, 실제 입항, 현재 GI Accepted를 확인한 뒤 거래한다. 반환 bool/CompletedQuest/FailReason을 BP에 노출했다.
- **보존한 거래:** GI.TryCompleteQuest의 물품/골드/경험치/활성 목록 제거/저장 요청과 상인 재고 Fetch 증가/Sell 감소를 그대로 사용한다. 동일 상인 제출 함수의 동기 재진입을 막고, 완료 후 반복 클릭은 기존 Accepted가 없어 거절된다.
- **호환:** CheckQuestExpiry 시그니처는 기존 BP 명시적 호출을 위해 유지하되 새 제출 함수를 사용한다. 신규 버튼에서 GI.TryCompleteQuest 직접 호출이나 RequestNewQuest를 완료 버튼으로 사용하는 배선은 만들지 않는다.
- **사용자 화면 근거:** SubmitButton 생성, MerchantRef/DisplayedQuestID/DisplayedVisitSerial로 새 API 호출, True 새로고침 / False 새로고침 후 FailReason 표시 배선 확인. Completed 검사 Branch가 잘못 붙은 Proposed 경로에서 빈 Quest 경로의 제출 버튼 숨김 뒤로 실행선을 옮긴 후속 화면 확인.
- **사용자 실행 확인:** 같은 입항 중 완료 후 재대화 안내 유지. 후속 PIE 로그(Kingdom/Visit=1, 테스트 상인01_926480)의 Fetch 제출에서 Wheat 17→0/gold 0→136 확인. 상인 재고는 Fetch+ 최종 Wheat 20이며 초기 재고는 미출력이다. 이후 Wheat 17개는 두 번째 Debug_AddItem 결과로, 추가 제출 시험은 없다. 세부 재현은 Blueprint_WorkLog 최신 PIE 항목 참조.
- **추가 로그 범위:** 모델 로딩 503 → 재시도 1회 → 템플릿 제안 생성. 커서/입력 캡처 모드 복귀 기록. 디버그 물품 지급은 Q01 일반 플레이 확보를, save requested는 디스크 저장·재실행 복원을 증명하지 않는다.
- **남은 작업:** 새 Fetch 부족 조건에서 실패 이유/Accepted 유지/차감 없음 후 보충 성공, Sell 성공/부족, 상인 재고 전후 차이·중복 제출·출항 후 제출·실제 이동/카메라 복귀·저장 복원 검증. 새 노드와 BP 배선은 확인됐으므로 생성부터 반복하지 않는다. 전체 빌드 절차/성공 로그는 별도 제공되지 않았고 AI 빌드/PIE는 없다.
- **문서 기준:** [Blueprint_WorkLog.md](Private/NPC/Blueprint_WorkLog.md)의 2026-09-25 절에 입력/출력 핀과 가시성·실패 처리 순서가 있다. 아래 9월 24일의 “재대화 시 자동 완료”는 교체된 과거 동작이다. Graft 저장 설명은 별도 검토 갱신 전까지 오래된 자동 완료 문장이 있을 수 있으므로 현재 코드와 이 최신 기록을 우선한다.

## 이전 상태 — 2026-09-24 상인 퀘스트 UI 인수인계

**사용자 마지막 결정: 수락된 퀘스트 안내와 X 버튼은 내일 작업하고, 오늘은 문서로 정리한다.** 기능 구현을 계속하지 말고 다음 세션에서 이 지점부터 이어간다.

읽는 순서: [CLAUDE.md](CLAUDE.md) 최신 상태 → [Private/NPC/Blueprint_WorkLog.md](Private/NPC/Blueprint_WorkLog.md) 마지막 배선/다음 작업 → [Private/NPC/_WorkLog.md](Private/NPC/_WorkLog.md) 관련 C++ 이력.

| 구분 | 현재 상태와 근거 |
|---|---|
| `[CONFIRMED: 코드]` | `HomePortID` 입항별 CachedOffer, RequestSerial/VisitSerial 검증, 명시적 AcceptCurrentOffer/RejectCurrentOffer, OnOfferChanged 존재. GetCurrentQuest는 해당 상인의 Accepted를 먼저 반환 |
| `[CONFIRMED: 화면]` | BP_MerchantTestNPC의 DialogueWidgetClass=WBP_QuestProposal1. 대화창과 예/아니오 표시. 작업 위젯은 원본 보호용 복사본 |
| `[CONFIRMED: 그래프]` | MerchantRef 기반 Construct/RefreshDialogue/HandleOfferChanged, 커서 입력 모드, CloseDialogue, 화면의 QuestID/VisitSerial로 수락·거절 호출 |
| `[CONFIRMED: 사용자 로그]` | 같은 방문/QuestID의 Declined 2회 → Accepted → 의도적 재수락 경고. 모델 초기 503 폴백 및 이후 Visit=2 정상 LLM 응답 |
| `[PARTIAL: 그래프]` | 조달형 요구 수량·보상 Format Text, UpdateQuestDetails 호출. 최종 PIE 수치 일치, 처분형, False 상세 초기화, 일부 화면 밖 선 원점은 미확인 |
| `[DESIGN: 다음 세션]` | 이미 수락 문구 + 예/아니오 숨김 + CloseButton(X). **안내만 했으며 구현 미확인/미완료로 인수인계** |
| `[UNKNOWN]` | Event Destruct 구독 해제, 입력 복귀 전체 상황, UI를 통한 최신 거래 완료/재고, 저장 후 재실행 복원, 에디터 재시작 후 전체 BP 저장 보존 |

### 다음 AI의 첫 작업

1. `WBP_QuestProposal1` Designer에 `CloseButton`을 만들고 OnClicked → 기존 CloseDialogue. 포커스를 AcceptButton에서 CloseButton으로 변경.
2. RefreshDialogue의 UpdateQuestDetails 뒤에 `Break Quest Data.Quest State == 수락됨,잠금(Accepted)` 분기. True: 이미 수락 문구·예/아니오 Collapsed. False: 기존 대사·예/아니오 Visible. 요구량·골드는 계속 표시.
3. 마지막 그래프는 `Set DisplayedQuestID → Set DisplayedVisitSerial → UpdateQuestDetails → 기존 대사 SetText`. Quest 구조체 선 원점, TotalGold 초기화/합계, 처분형 출력, Quest ID=None에서 상세 비우기를 확인한다.
4. 아직 완료 조건을 채우지 않은 퀘스트로 수락 UI를 검증한다. 재대화는 거래 완료 검사를 수행하므로 이미 조건이 충족되면 Completed가 될 수 있다.
5. 사용자 Compile/Save/PIE 결과를 받아 실제 동작을 기록한다. 그래프 확인을 실행 확인으로 확대하지 않는다.

### 오해 방지

- `Accept rejected: stale/unavailable offer`는 사용자가 수락 후 직접 다시 시도한 결과라고 설명했다. 중복 바인딩/자동 재호출을 원인으로 단정하지 않는다.
- `save requested`는 저장 요청 로그다. 저장 파일 생성·로드 성공 증거가 아니다.
- `GetCurrentQuest`로 UI를 읽고, `RequestNewQuest`를 UI 새로고침용으로 추가 호출하지 않는다. 수락은 GI AcceptQuest 직접 호출 대신 상인 AcceptCurrentOffer를 사용한다.
- `RewardItems`의 gold 합계는 Fetch에서는 보상, Sell에서는 지불 금액이다. 모델 대사에서 수량을 추출하거나 예시 17/136을 고정하지 않는다.
- 모델 Loading model/503에 대한 폴백은 관찰됐지만 모델 준비 대기는 아직 구현하지 않았다.
- 이번 문서 작업은 `Blueprint_WorkLog.md` 신규와 `CLAUDE.md`, `AI_HANDOFF.md`, NPC `_WorkLog.md` 갱신이다. 사용자의 명시적 문서 생성 요청 범위이며 새 게임 파일/에셋 생성 관행을 변경하지 않는다. 기존 문서는 쓰기 가능 확인 후 수정; 직접 P4 체크아웃/읽기 전용 해제는 하지 않는다.
- AI는 이번 정리에서 C++/.uasset/.umap 변경, Unreal 빌드·UHT·PIE를 수행하지 않았다. 예전 8월 거래/9월 함선 결과는 그 날짜의 검증 이력이다.

## 과거 상태 — 2026-09-18 문서 마무리 (2026-09-16 작업 결과)

2026-09-16 작업 결과를 2026-09-17에 정리하고 2026-09-18에 저장 상태와 형식을 재확인해 문서 마무리를 완료했다. 이번 갱신은 문서만 대상으로 하며, 소스·에셋 변경이나 새 빌드·PIE 검증은 수행하지 않았다. 아래 사용자 확인은 이전 작업 당시의 결과다. 아래 과거 기록의 미검증/디버그 구체 최종 확정/돛 미연결 표기는 해당 시점의 이력이며, 현재 상태는 이 절과 실제 코드를 우선한다.

| 항목 | 최종 상태와 근거 |
|---|---|
| 추진 시 뱃머리 들림 | GetCenterOfMass 기준으로 추진력 적용, Force Apply Offset Z=0. 사용자 "이 정도면 된 것 같다" 확인. 현재 튜닝 유지. 원인의 완전한 물리 검증은 아님 |
| 배 탑승·갑판 하차 | 사용자 정상 확인. 입력→OnInteract→Possess Success 로그도 확인. 반복 성공 로그는 사용자가 탑승·하차를 반복한 결과이며 자동 하차 버그의 증거가 아님 |
| 돛 1~4 접기·펼치기 | 1번 그래프/연결 스크린샷 및 사용자 동작 확인 후 나머지 적용 완료 보고. 에셋 내부를 직접 실행 검증한 것은 아님 |
| 흰색 조준 면 | ProceduralMeshComponent로 구현, 표시 자체는 사용자 확인. 20Hz 예측+매 프레임 선체 로컬 정점 보간. 최종 떨림 해소는 별도 확인 없음 |
| 파도가 갑판을 덮음 | 푼툰 전체 Z를 소폭 낮추는 비교 방법만 안내. 사용자가 실제로 조정했는지/개선됐는지 미확인 |
| 빌드·패키징 | 빌드는 사용자가 수행. Codex의 MSBuild 실행 요청은 거절되어 실행되지 않음. 후속 사용자 인게임 테스트는 있음. Shipping 패키징/성능 검증은 미실시 |

### 이번 세션 이후 작업 규칙
- 수정 직전 읽기 전용 상태 확인. 읽기 전용이면 사용자에게 Perforce 체크아웃 요청; 직접 속성 변경/체크아웃 금지.
- 새 파일·폴더·에셋은 사용자가 생성. 필요한 경로와 용도를 먼저 안내. 이번 코드 작업은 기존 파일만 수정했고 머티리얼은 사용자가 생성.
- 빌드는 사용자 담당. AI가 빌드나 에디터 종료를 실행하지 않는다. 필요한 빌드 방식/테스트를 안내하고 결과를 구분해서 기록.
- 기능 추가/버그 수정은 사용자가 승인한 범위에서 진행. 루틴 변경에 불필요한 재승인을 요구하지 않는다.

### 다음 시작점
1. 새 작업 요청을 먼저 따른다. 현재 탑승·하차·돛은 완료 상태이며 재작성하지 않는다.
2. 필요 시 남은 조준 떨림/표시 지연·수면 끝점·움직이는 표적·성능 확인. 모든 포탄을 감싸는 정확한 부피가 아니라 수평 퍼짐 단면임.
3. 임시 [ShipInteract]/[ShipBoard] 로그가 코드에 남아 있다. 정리 대상으로 기록만 했고 이번 문서 마무리에서는 제거하지 않았다.
4. 명중률 밸런스, 적 AI 함선, UI 연동, 레거시 정리는 별도 후속 작업. 함선 Yaw 기준 조준/카메라 안정화는 제안만 했으며 미구현.

## 정보 태그 규칙

| 태그 | 의미 |
|---|---|
| `[CONFIRMED]` | 현재 실제 코드/파일/설정으로 확인된 사실 |
| `[DESIGN]` | 현재 프로젝트에서 의도적으로 채택한 설계 |
| `[MEMORY]` | Claude Memory에서 가져온 정보 (현재 코드와 대조 완료) |
| `[HISTORICAL]` | 과거에 쓰였으나 현재와 다를 수 있는 정보 |
| `[INFERRED]` | 코드/기록 분석으로 추론한 내용 |
| `[UNKNOWN]` | 확인 불가 |
| `[PARTIAL]` | 일부 그래프/코드는 확인했으나 구현·실행 확인이 남음 |

충돌 시 우선순위: **현재 코드 > 프로젝트 설정/데이터 > 최신 설계문서(CLAUDE.md) > 최근 작업기록(_WorkLog.md) > Claude Memory > 오래된 대화**.

---

## 1. Project Overview

- **프로젝트명**: Starizon Light `[CONFIRMED: CLAUDE.md]`
- **장르**: PC 싱글플레이어 해상 무역 RPG (대항해시대 계열) `[DESIGN]`
- **엔진**: Unreal Engine 5.7 `[CONFIRMED: CLAUDE.md, .uproject 확인 필요]`
- **모듈명**: `GameCapstone` / API 매크로: `GAMECAPSTONE_API` `[CONFIRMED: 모든 헤더]`
- **언어**: C++ (게임플레이 로직) + Blueprint (에셋 조립·UI·튜닝값) `[CONFIRMED]`
- **소스 컨트롤**: Perforce (P4V). 코드 열람용 공개 미러 `github.com/AL13aris/StarizonLight` (Perforce에서 `Source/`·`Config`·`.uproject`만 복사, `Content/` 제외 → **미러는 빌드 불가**) `[CONFIRMED: CLAUDE.md]`
- **IDE / Compiler**: Visual Studio + MSVC `[INFERRED: CLAUDE.md의 "VS에서 빌드" 언급]` / 정확한 버전 `[UNKNOWN]`
- **Target Platform**: PC (Windows). Steam 출시 계획 있으나 앱 수수료 납부 후 30일 규정으로 캡스톤 기간 내 라이브 불가 — 지도교수 확인 필요 사안 `[CONFIRMED: CLAUDE.md]`
- **Build.cs 의존 모듈**: `Core, CoreUObject, Engine, InputCore, EnhancedInput, AIModule, StateTreeModule, GameplayStateTreeModule, UMG, Slate, SlateCore, HTTP, Json, JsonUtilities, RHI, Water` `[CONFIRMED: GameCapstone.Build.cs]`
  - `Water`는 함선 부력(`UBuoyancyComponent`)용. 누락 시 `WATER_API` 미정의 연쇄 에러. **제거 금지.**
- **LLM 스택**: llama.cpp(`llama-server.exe`), 모델 `gemma-4-12B-it-QAT-Q4_0.gguf`, 엔드포인트 `http://localhost:8080/v1/chat/completions` `[CONFIRMED: 코드 + 인게임 로그]`
  - GPU 자동 감지 (NVIDIA면 CUDA, 아니면 CPU). `ULlamaServerLauncherSubsystem`이 에디터 시작 시 프로세스 자동 실행/종료.
- **현재 개발 단계**: 과거 시스템/함선 검증 이력은 아래 보존. 2026-09-24에는 상인 퀘스트 UI 연결을 진행했고 수락·거절 로그까지 확인했다. 상세 표시 검증, 수락 상태 안내·X 버튼은 남아 있다. 적 AI 및 다른 UI의 진척은 이번 정리에서 새로 검증하지 않았다.

### 팀 구성 `[CONFIRMED: CLAUDE.md]`

| 팀원 | 역할 |
|---|---|
| **김준희** (사용자) | 팀장 / 주 프로그래머 — 시스템 매니저, 플레이어, LLM 연동, NPC, 함선, 통합 |
| 서민규 | UE 입문. 함선 이동/물리 **초기 버전**(대체됨), 섬 레벨 디자인 |
| 최민승 | UI/UX (WBP 위젯 전반) — 상인 위젯은 실제 그래프를 보고 연결 진행 중. 다른 위젯 정보는 별도 확인 |
| 김하선 | 교역 데이터(`FTradeGoodData`), NPC 성격 태그, 메인 퀘스트 대사 JSON, QA — **데이터 값 밸런스 검수 대기 중** |
| 손정제 | 보조 작업 (critical path 제외) |

### 작업 방식 합의 `[MEMORY]` + `[DESIGN: CLAUDE.md]`

- **CLAUDE.md 기본값**: 힌트 기반 학습 (완성 함수 바디를 그대로 주지 않고 의도·순서·API 이름만). 사용자가 작성한 코드는 틀린 부분만 지적.
- **`[MEMORY: claude-code-full-code-mode]`**: Claude Code 세션 / 시간 압박 큰 작업 / AI 인수인계 상황에서는 **완성 코드 + 변경사항 요약**으로 진행. → **다른 AI가 이어받을 때는 이쪽 모드** (완성 코드 + 무엇을 왜 바꿨는지).
- 새 시스템은 "기획서 스펙 확인 → 헤더 → cpp → 빌드 → 실전 검증" 순서.
- 결정 지점에서는 선택지를 제시하고 사용자가 고르게 한다.
- 새 파일 생성은 사용자가 수동으로 (Perforce). 기존 파일 편집은 체크아웃 후.

---

## 2. Project Goals

### 최종 목표
대항해시대 계열 해상 무역 RPG. 플레이어는 함선으로 항구를 오가며 교역하고, NPC 퀘스트를 수행하며 성장한다.

### 핵심 기능 (반드시 구현)
1. **로컬 LLM 기반 동적 NPC 퀘스트 생성** — 프로젝트의 핵심 차별점이자 **논문 검증 대상**. 연구 질문: *"LLM으로 실시간 퀘스트 생성이 가능한가"*
2. 함선 이동·전투 (돛/바람/함포/닻)
3. 교역 시스템 (상인 재고, 시세)
4. 메인 퀘스트 (챕터1 대사 시퀀스)
5. 성장 (상인 레벨 / 전투 레벨), 세이브/로드

### 현재 개발 목표 (2026-08-29 기준)
- **논문 핵심 경로는 검증 완료**: 실시간 LLM 퀘스트 생성 → 수락 → 완료 → 보상 → 상인 재고 반영 → (재고 균형 시) 자연 종료. 인게임 반복 검증됨.
- 남은 우선순위: ~~함선 에디터 조립 마무리~~ **2026-09-13 완료** → **적 AI 함선(P2)** → UI 연동(P3). (과거 기준. 최신은 최상단 2026-11-05 절의 11-09 마감 우선순위)

### 장기 계획 `[DESIGN]`
- 항구 간 시세차 기반 교역 차익 (현재 미구현 — 단가가 양방향 동일해 왕복 차익 0)
- 화물 적재량 시스템 (`FTradeGoodData`의 `Weight` 컬럼 활용, 미반영)
- 상인 유형별 자동 스폰·성격 (`FTradeGoodData` Merchant 시트 활용, 미연동)
- 시간 만료 퀘스트 (`EQuestState::Expired`, `FQuestData::TimeLimit` — 현재 항상 0)

### 캡스톤 후 계획 `[DESIGN: 사용자 합의 2026-08-29]`
- **UE 5.7 → 5.8 업그레이드 + 공식 Unreal MCP 플러그인 도입.** 단, **캡스톤 제출 완료 후**에만.
- 절차: (1) 5.7에서 캡스톤 마무리·데모 제출 (2) Perforce에 전부 커밋 + 태그(예: `capstone-final-5.7`) (3) synced 워크스페이스를 새 폴더로 통째 복사 (Content 포함) (4) 복사본 Perforce 연결 끊고 별도 작업 (5) 복사본만 5.8로 변환(일방향) (6) C++ 빌드 에러 수정 후 Unreal MCP 활성화
- **팀 공유 depot은 5.7로 동결** (캡스톤 제출물). 5.8 실험은 개인 브랜치.
- Unreal MCP: Epic 공식, 5.8 문서에만 존재(5.7 미지원), **Experimental**. `ClaudeCode` 클라이언트 지원. HTTP/SSE, loopback 전용.
- 그때까지 AI-에디터 디버깅이 필요하면 Python 에디터 스크립트(`Tools > Execute Python Script`)로 대체.

---

## 3. Current Architecture

`[CONFIRMED: 전체 소스 읽음]` — 서브시스템 중심 구조. `AController`/`GameMode`에 로직을 두지 않고 `UGameInstance` + `UGameInstanceSubsystem`에 전역 상태·서비스를 둔다.

```
GameCapstone (module)
│
├── Core / 전역 상태
│   ├── UStarizonGameInstance        전역 데이터 컨테이너
│   │     - 성장(MerchantLevel/Exp, CombatLevel/Exp), LastPortID
│   │     - ActiveQuests (TArray<FQuestData>)  ← 퀘스트 단일 저장소
│   │     - 세이브/로드 (USaveGameStarizon)
│   │     - 교역품 데이터(FTradeGoodData/DT_TradeGoods) 로드·조회
│   │     - AcceptQuest / HasAcceptedQuestFrom / TryCompleteQuest
│   │
│   ├── UInventorySubsystem          인벤토리 단일 진실 공급원 (컴포넌트 아님)
│   │     - TArray<FItemSlot> Items,  OnInventoryChanged 델리게이트
│   │     - gold도 FItemSlot{ItemID:"gold", bIsTradeGood:false}로 관리
│   │
│   ├── UWorldTimeSubsystem          게임 내 시간/날짜 (FTickableGameObject)
│   │     - GameMinutesPerRealSecond(임시 10), OnGameDayChanged(int32) 델리게이트
│   │     - AdvanceDays(int32)  ← 날짜 강제 진행 (여관 취침/디버그)
│   │
│   └── UMainQuestManager            챕터1 대사 JSON 순서 (Initialize에서 6개 하드코딩)
│
├── LLM / 퀘스트 생성
│   ├── ULlamaServerLauncherSubsystem  llama-server 프로세스 자동 실행/종료, GPU 감지
│   │     - ULLMConfigData(DA_LLMConfig)에서 ModelPath/GPULayers 읽음
│   └── ULlamaClientSubsystem          퀘스트 생성 HTTP 파이프라인
│         - DecideQuestParameters()  코드가 quest_type/target/amount 확정 (LLM 아님)
│         - SendQuestRequest → OnHttpResponseReceived → ParseQuestResponse
│         - BuildRequestPayload / BuildQuestGrammar(GBNF)
│         - 재시도(1회) → BuildFallbackQuest (하드코딩 한국어 템플릿)
│         - CalculateReward()  거래 대금 = amount × BasePrice × DifficultyMultiplier(1.0)
│
├── Gameplay / 액터
│   ├── APlayerCharacter (ACharacter)
│   │     - Enhanced Input(Move/Look/Interact/Jump), 오버랩 기반 상호작용
│   │     - Debug_AddItem/PrintInventory/CompleteQuest/SkipDay (UFUNCTION(Exec), 임시)
│   │
│   ├── ABaseNPC (ACharacter + IInteractable)
│   │     - OnInteract_Implementation() → ZoomToNPC() (생성 → 초기화 BP 이벤트 → 표시)
│   │     ├── AMerchantNPC (+ IQuestGiver)
│   │     │     - MerchantID(FName), PersonalityTag(FString), Inventory(FMerchantInventory)
│   │     │     - RequestNewQuest_Implementation() : 수락 여부 → CheckQuestExpiry OR PrepareVisitOffer
│   │     │     - CheckQuestExpiry() : GI->TryCompleteQuest + 상인 ItemStock 갱신
│   │     │     - BeginPlay/EndPlay : 일일 리필·HomePortID 항구 바인딩/정리
│   │     │     - HandleGameDayChanged() : 매일 RefillOnArrival
│   │     │     - CachedOffer / OfferState / RequestSerial / VisitSerial : 방문별 제안·응답 검증
│   │     │     - AcceptCurrentOffer / RejectCurrentOffer / OnOfferChanged : UI 선택·갱신
│   │     └── AMainQuestNPC
│   │           - ScriptedLines, LoadDialogueFromJson(), PlayDialogueSequence()
│   │
│   ├── AShipBase (APawn + IDamageable)   ← 공통 함선 (플레이어/AI 공용)
│   │     - HullMesh(StaticMesh, 루트) / SailMesh(SkeletalMesh, SK_Mast) / Buoyancy / Combat
│   │     - LeftCannonPoint / RightCannonPoint / AnchorChainRoot (SceneComponent)
│   │     - SetSailPower/Turn/ApplyWindModifier, FireCannonLeft/Right, DropAnchor/RaiseAnchor
│   │     - Tick: 보간 → 토크 → AddForceAtLocation → 복원토크 → 하드클램프(MaxTiltAngle)
│   │     └── APlayerShipPawn (+ IInteractable)
│   │           - CameraArm/FollowCamera, 입력(IMC_Ship), BoardShip/ExitShip(Possess)
│   │           - 조준(bIsAiming, AimYaw/PitchOffset), 카메라 줌
│   │
│   ├── ACannonballProjectile (AActor)  Sphere콜리전 + Mesh + ProjectileMovement
│   │
│   └── AShipPawn (APawn)  ★LEGACY — 서민규 초기버전, AShipBase로 대체됨. 삭제 대상.
│
├── Components / Interfaces / Data
│   ├── UCombatComponent (UActorComponent)  CurrentHealth/MaxHealth, CalculateHitChance, GetAccuracyBonus
│   ├── IInteractable   OnInteract(AActor* InstigatorActor)  [BlueprintNativeEvent]
│   ├── IQuestGiver     GetCurrentQuest(), RequestNewQuest()  [BlueprintNativeEvent]
│   ├── IDamageable     ApplyDamage(float), OnDestroyed()     [BlueprintNativeEvent]
│   ├── USaveGameStarizon (USaveGame)  인벤토리/퀘스트/레벨/항구/날짜 직렬화
│   ├── ULLMConfigData (UDataAsset)    ModelPath, GPULayers
│   └── StarizonTypes.h : FItemSlot, FQuestData, EQuestType(Sell/Fetch),
│         EQuestState(None/Proposed/Accepted/Completed/Expired),
│         FMerchantInventory(+RefillOnArrival), FDialogueLine, FTradeGoodData(FTableRowBase)
│
└── Variant_Combat / Variant_Platforming / Variant_SideScrolling  ★UE 템플릿 잔재 — 미사용, 정리 대상
```

### 핵심 데이터 흐름 — 2026-09-24 방문별 제안과 명시적 수락

```text
배가 HomePortID 항구에 입항
 → BeginPortVisit / PrepareVisitOffer
 → LLM 요청(실패 시 템플릿) → CachedOffer / Ready → OnOfferChanged

상인 상호작용
 → BaseNPC: CreateWidget(PC) → OnDialogueWidgetCreated → AddToViewport
 → 위젯: MerchantRef → OnOfferChanged 구독 + 즉시 RefreshDialogue
 → GetCurrentQuest: GI Accepted 우선, 없으면 현재 방문 Ready/Declined 캐시

예 → AcceptCurrentOffer(화면의 QuestID, VisitSerial)
   → 현재 방문·제안·중복 수락 검증 → GI.AcceptQuest → 저장 요청 → OnOfferChanged
아니오 → RejectCurrentOffer(동일 표시 ID/방문 번호) → Declined, 같은 방문 캐시 유지

수락 후 재상호작용
 → RequestNewQuest → CheckQuestExpiry → GI.TryCompleteQuest
 → 조건 충족 시 Fetch 물품 차감/골드 수령, Sell 골드 지불/물품 수령
 → 상인 재고 반영 → Completed → OnOfferChanged
```

코드 경로를 확인했다. 사용자 런타임 근거는 제안·거절·수락·두 번째 수락 차단까지이며, 이 UI를 통한 최신 완료/재고·저장 복원은 추가 검증 대상이다.

### 과거 데이터 흐름 — 2026-08-29 자동 수락 시점 `[HISTORICAL]`

아래 다이어그램의 콜백 자동 수락과 bQuestRequestInProgress 단독 가드는 2026-09-24 방문 캐시 방식으로 대체됐다. 현재 구현 지침으로 사용하지 않는다.

```mermaid
sequenceDiagram
    participant P as APlayerCharacter
    participant M as AMerchantNPC
    participant GI as UStarizonGameInstance
    participant L as ULlamaClientSubsystem
    participant S as llama-server
    participant Inv as UInventorySubsystem

    P->>M: Interact → Execute_OnInteract
    M->>M: OnInteract_Implementation (Super::ZoomToNPC)
    M->>M: Execute_RequestNewQuest → RequestNewQuest_Implementation
    alt 이미 수락한 퀘스트 있음
        M->>GI: TryCompleteQuest(MerchantID, OutQuest, OutFail)
        GI->>Inv: (Fetch) GetItemCount(TargetItemID)? / (Sell) GetItemCount("gold")?
        alt 조건 충족
            GI->>Inv: (Fetch) RemoveItem(item) + AddItem("gold", price)
            GI->>Inv: (Sell)  RemoveItem("gold") + AddItem(item)
            GI->>GI: State=Completed, ActiveQuests에서 제거, SaveToSlot
            M->>M: Inventory.ItemStock 갱신 (Fetch +amount / Sell -amount)
        else 부족
            GI-->>M: false + OutFailReason
        end
    else bQuestRequestInProgress
        M-->>M: return (중복 방지)
    else 신규 요청
        M->>L: RequestQuest(MerchantID, Snapshot, PersonalityTag, cb)
        L->>GI: DecideQuestParameters — GetItemMaxStock로 비율 판단
        L->>S: POST /v1/chat/completions (GBNF 강제)
        S-->>L: {quest_type, quest_text, target_item_id, target_amount}
        L->>GI: CalculateReward — GetItemBasePrice
        L-->>M: cb(true, Quest)  (실패 시 BuildFallbackQuest)
        M->>GI: AcceptQuest(Quest)  ← 제안 UI 없이 즉시 자동수락
    end
```

### 기타 흐름
- **시간/리필**: `UWorldTimeSubsystem::Tick` → 하루 경과 시 `OnGameDayChanged.Broadcast` → `AMerchantNPC::HandleGameDayChanged` → `FMerchantInventory::RefillOnArrival(1, GI->GetTradeLookupMaps())` `[CONFIRMED]`
- **세이브**: `GI::SetLastPort(PortID)` → `SaveToSlot()` (입항 시 자동저장) → `USaveGameStarizon` (슬롯명 `"StarizonAutoSave"`, UserIndex 0) `[CONFIRMED]`
- **함선 탑승**: 조타핸들 `IInteractable` → `APlayerShipPawn::OnInteract_Implementation` → `BoardShip` → `PC->Possess(this)` + 플레이어 `SetActorHiddenInGame(true)` `[CONFIRMED]`

---

## 4. Design Decisions

### D1. 인벤토리 = 단일 서브시스템 (컴포넌트 아님)
- **Decision**: `UInventorySubsystem` (GameInstanceSubsystem)가 인벤토리 단일 진실 공급원. `APlayerCharacter`에 인벤토리 컴포넌트 없음.
- **Status**: 유효 · **Source**: `[MEMORY]` + `[CONFIRMED: 코드]` · **Changeable**: NO
- **Reason**: 전역 접근(상인·세이브·UI가 모두 참조), 레벨 전환에도 유지.
- **Impact**: `AMerchantNPC`, `UStarizonGameInstance`(세이브), 향후 UI 전부 이 서브시스템 참조.
- **Change Risk**: 높음 — 참조처 전부 재작성.

### D2. gold = FItemSlot
- **Decision**: 골드는 별도 변수가 아니라 `FItemSlot{ItemID:"gold", Quantity:N, bIsTradeGood:false}`.
- **Status**: 유효 · **Source**: `[MEMORY]` + `[CONFIRMED: TryCompleteQuest, CalculateReward]` · **Changeable**: NO
- **Reason**: 인벤토리 API 하나로 골드·교역품 통합 처리. `DecideQuestParameters`는 `bIsTradeGood`로 골드 제외.
- **주의**: `"gold"`는 화폐, `"GoldBar"`는 교역품(FTradeGoodData의 ItemID). 절대 혼동 금지.

### D3. LLM은 quest_text만 생성, 판단은 코드
- **Decision**: `DecideQuestParameters()`가 재고 상태(MaxStock 대비 비율)로 quest_type/target_item_id/target_amount를 **먼저 확정**. LLM은 대사(`quest_text`)만. GBNF에 나머지 필드는 고정 리터럴.
- **Status**: 유효 (3주차 검증 후 확정) · **Source**: `[DESIGN: CLAUDE.md]` + `[CONFIRMED: 코드]` · **Changeable**: NO
- **Reason**: LLM이 quest_type과 대사 내용이 논리적으로 모순되는 값을 내는 문제가 반복됨. 판단과 표현을 분리해 원천 차단.
- **Alternatives**: LLM이 JSON 전체 생성 (버림 — 필드 간 모순), 프롬프트 엔지니어링만으로 제약 (버림 — 불안정).
- **비율 규칙**: `Quantity / MaxStock` < 0.25 → Fetch(조달), ≥ 0.75 → Sell(처분), 중간 → 퀘스트 없음. MaxStock은 `GI->GetItemMaxStock()` (FTradeGoodData, 데이터 없으면 50).
- **수량**: Fetch `max(1, MaxStock/2 - Quantity)`, Sell `max(1, Quantity/2)`.

### D4. Fetch / Sell 비대칭 완료 모델 (거래 방향)
- **Decision**: **Fetch(조달)** = 플레이어가 상인에게 **판매**. 완료조건 = `TargetItemID`를 `TargetAmount` 보유. → 물건 차감 + 골드 지급, 상인 재고 `+= TargetAmount`.
  **Sell(처분)** = 상인이 플레이어에게 **판매**(플레이어가 구매). 완료조건 = **골드** `가격` 보유. → 골드 차감 + 물건 지급, 상인 재고 `-= TargetAmount`.
- **Status**: 유효 (2026-08-29 확정·인게임 검증) · **Source**: `[DESIGN: 사용자 결정]` + `[CONFIRMED: TryCompleteQuest]` · **Changeable**: 신중히 (아래 Failed Approaches 참고)
- **Reason**: "상인이 재고를 처분한다"는 상인 입장 판매 = 플레이어 입장 구매. 완료 조건이 물건이 아니라 골드여야 논리 성립.
- **Alternatives**: (1) Sell도 Fetch처럼 물건 대조 → **버림, 방향 거꾸로** (2) Sell 비활성화 Fetch만 → 버림, 논문 "다양성" 주장 약화 (3) 물류 모델(다른 항구 배달) → 버림, 구현 과대.
- **가격 = 보상**: `CalculateReward()` = `TargetAmount × BasePrice(FTradeGoodData) × DifficultyMultiplier(현재 1.0)`. `FQuestData.RewardItems`의 gold 값이 Fetch에선 지급액, Sell에선 청구액. `TryCompleteQuest`가 `QuestType` 보고 방향 결정.

### D5. ZoomToNPC = 위젯 (카메라 이동 아님)
- **Decision**: NPC 대화 진입은 카메라 줌이 아니라 `DialogueWidgetClass` 위젯을 `AddToViewport`.
- **Status**: 유효 · **Source**: `[DESIGN: CLAUDE.md]` + `[CONFIRMED: ABaseNPC::ZoomToNPC]` · **Changeable**: YES
- **현재(2026-09-24)**: BP_MerchantTestNPC에 WBP_QuestProposal1 할당 및 사용자 PIE 표시 확인. 초기화 훅은 OnDialogueWidgetCreated, 커서/입력 복원은 위젯 BP가 담당. 메인 퀘스트 대사 UI는 별도 후속이다.

### D6. 함선 base/subclass 분리
- **Decision**: `AShipBase`(메시/부력/전투/함포/닻/이동/바람) ← `APlayerShipPawn`(카메라/입력/탑승). 적 AI 함선도 `AShipBase` 상속 예정.
- **Status**: 유효 · **Source**: `[DESIGN: CLAUDE.md]` + `[CONFIRMED]` · **Changeable**: NO (적 함선 P2 작업의 전제)

### D7. 함선 안정화 = 코드 안전장치 (순수 물리 포기)
- **Decision**: 큰/무거운 배(질량 ~6800kg)의 다중 부력점(Pontoon 4개) 튜닝으로는 뒤집힘/진동 못 잡음. `Tick()` 끝에서 (1) 복원 토크(`SelfRightingStrength`), (2) 하드 클램프(`MaxTiltAngle`, 기본 20도, Roll/Pitch만 SetActorRotation + 각속도 제거, Yaw 유지).
- **Status**: 유효 · **Source**: `[DESIGN: CLAUDE.md]` + `[CONFIRMED: AShipBase::Tick]` · **Changeable**: NO (8+ 파라미터 시도 실패한 영역)

### D8. FTradeGoodData를 StarizonTypes.h + GI에 (별도 서브시스템 아님)
- **Decision**: `FTradeGoodData` 구조체를 기존 `Public/Player/StarizonTypes.h`에 추가. 로드·조회 API를 별도 서브시스템 대신 `UStarizonGameInstance`에.
- **Status**: 유효 (2026-08-29) · **Source**: `[DESIGN: 사용자 결정]` + `[CONFIRMED]` · **Changeable**: YES (나중에 `UTradeGoodSubsystem`로 추출 가능)
- **Reason**: Perforce 읽기 전용 환경에서 **새 파일 생성 마찰**을 피하려고. GI가 이미 "전역 데이터 컨테이너" 역할.
- **Alternatives**: 전용 서브시스템 (프로젝트 관행에는 더 맞음, 새 파일 2개 필요 → 보류).

### D9. HTTP 재시도/폴백 — bSuccess=false는 "재고 안정"일 때만
- **Decision**: `OnHttpResponseReceived`의 모든 실패(HTTP/파싱/필드 없음)는 공통 `HandleFailure` 람다 → 1회 재시도 → 소진 시 `BuildFallbackQuest()`(하드코딩 한국어 템플릿)로 `OnComplete(true, ...)`. 즉 플레이어 입장에선 항상 정상 퀘스트.
- **Status**: 유효 · **Source**: `[DESIGN: CLAUDE.md]` + `[CONFIRMED]` · **Changeable**: YES
- **Impact**: `AMerchantNPC` 콜백은 `bSuccess=false`를 "이 상인은 지금 줄 퀘스트 없음(재고 안정)"으로만 해석하면 됨.

### D10. 비동기 콜백 재진입 가드
- **Decision (2026-09-24)**: OfferState/방문 캐시, RequestSerial·VisitSerial, 약한 상인 참조로 요청 및 응답을 검증. 수락은 화면의 QuestID·VisitSerial 및 GI 수락 이력으로 보호. 이전 bQuestRequestInProgress 플래그 단독 방식은 과거 구현.
- **Status**: 현재 코드 확인, 의도적 두 번째 수락 차단 로그 확인. 요청 중 출항/재입항·시간 초과 등 전체 경쟁 상황은 추가 검증. · **Source**: `[CONFIRMED: 코드/사용자 로그]`

### D11. 엔드포인트 = /v1/chat/completions (raw /completion 아님)
- **Decision**: chat 엔드포인트 사용. instruction-tuned 모델은 chat 모드에서만 지시를 따름.
- **Status**: 유효 (근본 해결책) · **Source**: `[DESIGN: CLAUDE.md]` · **Changeable**: NO

### D12. 함선 닻 = FTimeline 수동 틱
- **Decision**: 애니메이션 에셋 대신 `AnchorChainRoot`의 `RelativeLocation.Z`를 `UCurveFloat`로 보간. `BeginPlay`에서 `BindUFunction` + `AddInterpFloat`, `Tick`에서 `TickTimeline(DeltaTime)` 직접 호출.
- **Status**: 유효 · **Source**: `[DESIGN: CLAUDE.md]` + `[CONFIRMED: AShipBase]` · **Changeable**: YES

---

## 5. Immutable Design Rules

```
[DO NOT CHANGE]
항목: UInventorySubsystem이 인벤토리 단일 진실 공급원
설명: 인벤토리는 서브시스템 하나. 액터 컴포넌트로 만들지 않는다.
이유: 전역 접근 + 레벨 전환 유지. 사용자 명시 결정.
변경 시 영향: 상인/세이브/UI 참조 전부 재작성

[DO NOT CHANGE]
항목: gold를 FItemSlot로 관리 (별도 변수 아님), "gold" vs "GoldBar" 구분
설명: 화폐 = FItemSlot{ItemID:"gold", bIsTradeGood:false}. 교역품 GoldBar와 별개.
이유: 인벤토리 API 통합
변경 시 영향: TryCompleteQuest, CalculateReward, DecideQuestParameters

[DO NOT CHANGE]
항목: LLM은 quest_text만 생성. quest_type/target/amount는 DecideQuestParameters가 코드로 확정
설명: GBNF에 quest_type/target을 고정 리터럴로 박음
이유: 3주차 검증에서 LLM이 필드 간 모순값 반복 생성 → 판단/표현 분리로 확정
변경 시 영향: 퀘스트 생성 신뢰성 붕괴 (원래 문제 재발)

[DO NOT CHANGE]
항목: IInteractable::OnInteract 파라미터명은 InstigatorActor (Instigator 금지)
설명: 파라미터명이 Instigator면 AActor::Instigator 멤버와 충돌 (C4458)
이유: 엔진 멤버 이름 충돌
변경 시 영향: 컴파일 경고 → 다른 코드 파싱 연쇄 깨짐

[DO NOT CHANGE]
항목: BlueprintImplementableEvent 함수는 .cpp에 정의부 작성 금지
설명: OnAimStateChanged / OnAimTrajectoryUpdated 등. 선언만. UHT가 정의 자동 생성.
이유: .cpp에 정의 쓰면 LNK2005 중복 정의
변경 시 영향: 링크 에러

[DO NOT CHANGE]
항목: 함선 힘 적용은 AddForceAtLocation + GetActorRotation().RotateVector(오프셋)
설명: 오프셋을 로컬 좌표계로 변환 후 적용. 월드 좌표 그대로 쓰면 배 회전 시 힘 적용점이 어긋나며 자기강화 회전
이유: 오래 겪은 버그. AddForce()도 절대 병용 금지 (힘 이중 적용)
변경 시 영향: 배 무한 회전 / 롤·피치 요동

[DO NOT CHANGE]
항목: Enhanced Input "누르는 동안 값 갱신" 패턴은 Completed 이벤트도 바인딩
설명: IA_Turn 등. Triggered만 바인딩하면 키 놓아도 마지막 값 유지 → 무한 회전
이유: 겪은 버그
변경 시 영향: 조향 무한 지속

[DO NOT CHANGE]
항목: Build.cs의 "Water" 모듈
이유: UBuoyancyComponent용. 제거 시 WATER_API 미정의 연쇄 에러

[DO NOT CHANGE]
항목: .cpp 첫 include는 자기 헤더
이유: UE 규칙. 어기면 "Expected X.h to be first header included"

[DO NOT CHANGE]
항목: 함선 에셋 ShipSloopVol2, 마스트 소켓명 "32"
설명: 소켓/뼈대 이름은 항상 스켈레톤 에디터에서 실물 확인 후 코드 반영
이유: 블루프린트 참고 자료와 실제 에셋이 다를 수 있음
```

---

## 6. Current Implementation

`[CONFIRMED: 코드 + CLAUDE.md + _WorkLog.md]`

| Feature | Status | Related Files | Notes |
|---|---|---|---|
| 시스템 매니저 (6.7) | COMPLETED | `SystemManager/StarizonGameInstance`, `WorldTimeSubsystem`, `SaveGameStarizon`, `Player/InventorySubsystem`, `Player/StarizonTypes.h` | 레벨/경험치(임계치 100×레벨), 세이브/로드, 시간 배속 |
| 플레이어 (6.1) | COMPLETED | `Player/PlayerCharacter`, `Player/Interactable` | Enhanced Input, 오버랩 상호작용(라인트레이스 아님), `InteractionDetector` 반경 150 `OverlapAllDynamic` |
| LLM 연동 (6.5) | COMPLETED | `LLM/LlamaClientSubsystem`, `LLM/LlamaServerLauncherSubsystem`, `LLMConfigData` | 재시도/폴백, GBNF 강제, FTradeGoodData 연동 완료 |
| NPC/상인 퀘스트 파이프라인 (6.3) | COMPLETED | `NPC/BaseNPC`, `NPC/MerchantNPC`, `NPC/QuestGiver`, `SystemManager/StarizonGameInstance` | 수락→완료→보상→상인 재고 반영→리필→자연 종료 전부 인게임 검증 |
| 교역 데이터 (6.4) | PARTIAL | `Player/StarizonTypes.h`(FTradeGoodData), `SystemManager/StarizonGameInstance`, `Content/_Main/06_Data/DT_TradeGoods` | 코드·기본 데이터 연동·검증 완료. **Weight 컬럼 / Categories·Merchant 시트 미연동. 값 밸런스 검수는 김하선** |
| 메인 퀘스트 대사 (6.3) | PARTIAL | `NPC/MainQuestNPC`, `SystemManager/MainQuestManager`, `Content/_Main/02_Blueprints/NPC/Dialogue/*.json` | 챕터1 6개 순차 재생 검증됨. 실제 위젯 전달 미구현(UE_LOG만), JSON `on_complete` 필드 미처리 |
| 함선 전투 (6.2) | COMPLETED (조준 면 잔여 검증) | `Ship/ShipBase`, `Ship/PlayerShipPawn`, `Ship/CannonballProjectile`, `Ship/CombatComponent`, `Ship/Damageable` | **C++·물리·좌우 함포 전부 인게임 검증 완료(2026-09-13)**. 현재 조준 면은 ProceduralMeshComponent로 교체됨(최신 상태 참고), 최종 떨림/Shipping 검증 대기. `CalculateHitChance` 계수는 임시값 |
| 함선 레거시 정리 | NOT STARTED | `ShipPawn.h`, `ShipPawn.cpp` | 서민규 초기버전. AShipBase로 대체됨. 삭제 대상 |
| 적 AI 함선 | NOT STARTED | (신규, `AShipBase` 상속) | 기획서에 없음. 최소 상태 흐름(순찰→발견→추격→사격) |
| UI 연동 | PARTIAL (2026-09-24) | `WBP_QuestProposal1`, `BP_MerchantTestNPC` | 대화창/버튼과 수락·거절 로그 확인. 상세 최종 PIE, 수락 안내·X 버튼은 남음. 다른 위젯 완료를 뜻하지 않음 |
| 퀘스트 제안(수락/거절) UI 분리 | 코드 및 사용자 수락·거절 확인 (2026-09-24) | `NPC/MerchantNPC`, `WBP_QuestProposal1` | 방문 캐시 + AcceptCurrentOffer/RejectCurrentOffer. 응답에서 자동 수락하지 않음. 전체 상태/거래 재검증은 남음 |
| 시간 만료 퀘스트 (Expired) | NOT STARTED | `SystemManager/StarizonGameInstance`, `Player/StarizonTypes.h` | `FQuestData::TimeLimit` 항상 0. 기획 확정 후 |
| Steamworks 등록 | NOT STARTED | — | 앱 수수료 + 30일 규정. 지도교수 확인 필요 |

### 이번 세션(2026-08-29) 검증된 인게임 결과 `[CONFIRMED: 로그]`
- Fetch: `Wheat x17 납품 → 골드 136 수령` (17 × BasePrice 8), 상인 재고 3 → 20
- Sell: `골드 480 지불 → Cloth x6 구매` (6 × 80), 상인 재고 12 → 6 / `골드 160 지불 → Wheat x20 구매`, 재고 40 → 20
- Sell 골드 부족 실패: `골드가 24 더 필요합니다. (현재 456)`
- 리필: `Cloth 6 → 12`, `Wheat 20 → 40` (MaxStock 상한)
- 재고 균형 시: `RequestQuest: ... 재고가 안정적이라 지금은 퀘스트 없음` (무한 반복 문제 해결)
- DataTable: `교역품 데이터 42행 로드`, 한글명 `Wheat(밀)` / `Cloth(천)`
- GBNF 라틴 차단: 리빌드 후 8회+ 생성 전부 정상 한국어

### 이번 세션(2026-09-13) 검증된 인게임 결과 `[CONFIRMED: 사용자 확인]`
- 함선 물리(추진/조향/안정화) — "잘 동작함" 확인, 추가 튜닝 불필요
- 좌/우 함포 판별 — 양쪽 다 정상 발사 확인
- 조준 궤적 — 여러 커스텀 시각화(3D 리본 → 화면 UI 투영 → 3D 리본 재시도)가 전부 실측과 어긋나서 실패, 최종적으로 엔진 자동 디버그 구체(`PredictProjectilePath` 내장 시각화)로 확정 — 실제 발사 포탄과 정확히 일치함을 로그로 교차검증(속도/중력스케일/좌표 비교)
- `CalculateHitChance` 공식 재조정: `90-0.25×Distance`(200m서 바닥 40%) → `95-0.15×Distance`(바닥 15%)
- **새로 확인된 사실**: 빌드는 에디터 없이 `MSBuild.exe`로 커맨드라인에서 직접 가능 — 단 에디터가 켜져 있으면 hot-reload dll이 잠겨서 조용히 실패(자주 겪은 함정 #24 참고)

---

## 7. Current Work

2026-09-24 사용자 요청으로 상인 Blueprint 작업을 정리했다. 다음은 수락된 퀘스트 안내와 X 버튼이며 사용자가 다음 세션으로 미뤘다. 마지막 UpdateQuestDetails 호출 연결 이후 최종 PIE는 미확인. 최상단·15절·Blueprint_WorkLog를 우선하고 8월 자동 수락 흐름으로 되돌리지 않는다.

---

## 8. Known Issues

### I1. Sell 대사 의미 미강제
- **Problem**: GBNF가 `quest_type` 리터럴만 강제하고 `quest_text`의 **의미**는 안 강제. Sell(처분)인데 "옷감을 더 채워달라"는 반대 의미 대사를 드물게 생성.
- **재현**: Sell 퀘스트 여러 번 생성하다 보면 간헐적.
- **Expected**: "이 물건을 사가라" 뉘앙스 · **Actual**: 간헐적으로 "더 가져와라" 뉘앙스
- **Confirmed Cause**: GBNF는 문자 집합만 제약, 의미 제약 불가. 프롬프트로만 상황 설명.
- **Current Solution**: `BuildRequestPayload`의 Sell 상황 문구를 "손님에게 싸게 팔아넘기고 싶은 상황"으로 명확화 (2026-08-29). 재발 빈도 낮아짐.
- **Remaining Work**: 우선순위 낮음. 프롬프트 few-shot 예시 추가 or 후처리 검증.
- **Related Files**: `Private/LLM/LlamaClientSubsystem.cpp` `BuildRequestPayload`, `BuildQuestGrammar`

### I2. Fetch↔Sell 왕복 차익 0
- **Problem**: `DifficultyMultiplier` 항상 1.0 → Fetch로 받는 단가와 Sell로 내는 단가가 동일. 한 상인만 왕복해선 돈을 못 벌거나 못 잃음.
- **Confirmed Cause**: 항구 간 시세차 미구현. `CalculateReward`가 `BasePrice × 1.0`.
- **Current Solution**: 없음 (설계상 차익은 항구 간 시세차에서 나와야 함).
- **Remaining Work**: (a) Sell `DifficultyMultiplier < 1.0` 임시 적용, 또는 (b) 항구별 시세 시스템.
- **Related Files**: `Private/LLM/LlamaClientSubsystem.cpp` `CalculateReward`

### I3. 방문·요청 경쟁 상황의 전체 검증 남음
- **현재 근거(2026-09-24)**: 수락 후 사용자가 의도적으로 다시 수락했을 때 stale/unavailable 경고로 차단된 로그가 있다. 과거 bQuestRequestInProgress 단독 가드는 방문/요청 번호 및 OfferState 검증으로 대체됐다.
- **Remaining Work**: 빠른 상호작용/버튼 연타, 요청 중 출항·재입항, 타임아웃 뒤 늦은 응답 등은 별도 검증. 이미 수락한 퀘스트에 예 버튼이 보이는 UI는 다음 수락 상태 표시 작업에서 정리한다.
- **Related Files**: `Private/NPC/MerchantNPC.cpp`, `WBP_QuestProposal1`

### I4. Perforce 읽기 전용 에셋 편집 마찰
- **Problem**: `.uasset`/`.umap`이 체크아웃 안 됐으면 디테일 패널에서 값을 편집해도 Save가 조용히 실패. 다음 실행 때 사라짐.
- **재현**: `BP_MerchantTestNPC`에 임시 TMap 값 넣음 → 런타임 로그에서 `0 Map elements`.
- **Confirmed Cause**: 미체크아웃 상태.
- **Current Solution**: 테스트값을 BP 대신 DataTable/코드 기본값으로. 편집 필요 시 P4V에서 Check Out 먼저.
- **Related Files**: (해당 없음 — 워크플로 이슈)

### I5. 함선 6.2 미검증 항목 — ✅ 2026-09-13 전부 해결
- ~~좌/우 함포 판별 부호 미검증~~ → 인게임 검증 완료, 정상.
- ~~조준 궤적 UI 없음~~ → 엔진 자동 디버그 구체로 확정(아래 I7 참고 — 완전한 해결은 아니고 Shipping 미지원이라는 새 제약이 생김).
- ~~물리 밸런싱 최종값 미확정~~ → 사용자 확인 "잘 동작함", 확정.

### I7. 조준 면 잔여 검증 — 2026-09-16 갱신
- 과거 DrawDebug 기반 표시의 Shipping 미지원 문제는 구현 방식이 바뀌어 더 이상 현재 원인 설명이 아님.
- 현재 ProceduralMeshComponent+머티리얼 사용. 실제 Shipping 패키징은 미검증.
- 사용자 표시 확인, 떨림 일부 감소. 선체 로컬 보간의 최종 결과는 별도 확인 없음. 파도·수면 끝점·움직이는 표적·성능 확인 필요.
- 무작위 상하 퍼짐을 전부 감싼 부피가 아니라 수평 퍼짐 단면. 실제 포탄과 모든 점이 일치한다고 주장하지 않는다.


### I6. 상인 위젯 연결 진행 / 메인 대사 위젯 후속
- **상인(2026-09-24)**: 테스트 NPC의 DialogueWidgetClass=WBP_QuestProposal1 및 표시/수락·거절 확인. 상세 최종 검증, 수락 상태 안내, X 버튼, 구독 해제·상태별 UI는 남음.
- **메인 대사**: `AMainQuestNPC::PlayDialogueSequence()`의 실제 위젯 SpeakerName/Text 전달은 별도 후속이며 이번 상인 UI 완료 범위에 포함하지 않는다.
- **Related Files**: `Private/NPC/BaseNPC.cpp`, `Private/NPC/MainQuestNPC.cpp`

---

## 9. Failed Approaches

### F1. Sell 완료 = "플레이어가 물건 보유" (Fetch와 동일)
- **Approach**: Sell/Fetch 완료 조건을 통일해서 단순화. 둘 다 `TargetItemID`를 `TargetAmount` 보유하면 완료.
- **Result**: 인게임에서 보니 방향이 거꾸로. 상인이 과잉 재고를 처분하려는데 플레이어가 그 물건을 **더** 가져오고 골드를 **받음**. 상인 재고도 받았는데 줄어듦.
- **Reason**: 처분(Sell)은 상인 입장 판매 = 플레이어 입장 구매. 완료 조건이 물건이 아니라 골드여야 함.
- **Status**: ABANDONED → D4 대칭 모델로 교체
- **Do Not Repeat**: Sell을 Fetch와 같은 방식으로 처리하지 말 것.

### F2. 상인 임시 데이터를 EditAnywhere TMap으로
- **Approach**: `AMerchantNPC`에 `BaseProductionPerDay` / `MaxStockPerItem` (`TMap<FName,int32>`, EditAnywhere)를 두고 BP에서 값 입력.
- **Result**: 런타임에 항상 비어 있음(`0 Map elements`). BeginPlay 진단 로그로 확인.
- **Reason**: Perforce 읽기 전용으로 `BP_MerchantTestNPC.uasset` 저장 실패.
- **Status**: ABANDONED → D8 FTradeGoodData DataTable로 교체 (해당 TMap·생성자·진단 로그 전부 제거됨)
- **Do Not Repeat**: 교역품 파라미터를 상인 액터/BP에 직접 두지 말 것. `FTradeGoodData`(DT_TradeGoods) → `UStarizonGameInstance` 조회.

### F3. 큰/무거운 배의 순수 다중 부력점 튜닝
- **Approach**: Pontoon 4개 부력만으로 파도/가속에 안정적인 큰 배(~6800kg). 무게중심 오프셋, Pontoon 위치/개수, Buoyancy Damp/Damp2, Angular Damping, Max Angular Velocity, Inertia Tensor Scale 등 8+ 파라미터 조정.
- **Result**: 쉽게 뒤집히거나 무한정 진동. 물리 파라미터만으로 해결 못 함.
- **Reason**: 업계 알려진 난제 (Crest 오션 엔진 이슈 트래커에도 유사 리포트).
- **Status**: ABANDONED → D7 (복원 토크 + 하드 클램프) 하이브리드
- **Do Not Repeat**: 부력 파라미터 튜닝에 무한정 시간 쓰지 말 것. 시간 제한 걸고, 안 되면 코드 안전장치.

### F4. AShipPawn (서민규 초기버전) 가짜 부력
- **Approach**: 깊이 초과 시 `SetActorLocation`으로 강제 보정.
- **Result**: 물리 시뮬레이션과 충돌해 배가 통통 튐.
- **Status**: ABANDONED → `AShipBase`/`APlayerShipPawn`으로 전면 재작성. `ShipPawn.h/.cpp`는 아직 파일만 남음(삭제 대상).

### F5. llama.cpp raw /completion 엔드포인트
- **Approach**: `/completion` (raw text completion).
- **Result**: 대사 품질 나쁨. instruction-tuned 모델이 지시를 안 따름.
- **Status**: ABANDONED → `/v1/chat/completions` (D11)

### F6. GBNF `[ㄱ-힣a-zA-Z,.!?~ ]` 문자 범위
- **Approach**: 한글 + 영문 + 문장부호 허용.
- **Result**: (a) 모델이 라틴 쓰레기 생성 (`"떨어졌awaedwafedawafadfa..."`). (b) `ㄱ-힣`(U+3131~U+D7A3)이 CJK 한자 블록을 포함해 한자도 허용됨.
- **Status**: ABANDONED → `[가-힣ㄱ-ㅎㅏ-ㅣ,.!?~· ]` (영문/한자 차단, 2026-08-29 검증)
- **Do Not Repeat**: GBNF 대사 규칙에 `a-zA-Z` 넣지 말 것. 한글 음절은 `가-힣`.

### F7. GBNF 반복 규칙 상한 없음
- **Approach**: `+`, `*` 반복 규칙.
- **Result**: 숫자/문자 폭주.
- **Status**: ABANDONED → 항상 `{min,max}` 상한 명시.

### F8. 브로드사이드를 "한 점 부채꼴"로 (2026-08-29 2차)
- **Approach**: 함포 기준점 1곳에서 `ShotsPerVolley`발을 `VolleySpreadDegrees` 부채꼴로 스폰.
- **Result**: "너무 1자로 나간다" / 실제 브로드사이드처럼 안 보임.
- **Status**: ABANDONED → `CannonMuzzleOffsets`(`TArray<FVector>`, 배 앞뒤축 로컬)로 여러 위치에서 발사. `ShotsPerVolley`/`VolleySpreadDegrees` 삭제됨.

### F9. 조준 카메라를 파라미터/컴포넌트로 (2026-08-29 2차)
- **Approach 1**: `AimCameraDistance` + `AimCameraPitch` 파라미터 → 추상적, 원하는 pose 못 잡음.
- **Approach 2**: 오버헤드(배 위 내려다봄) → 사용자가 원한 건 "발사 방향 보기".
- **Approach 3**: `AimCameraLeft`/`Right` SceneComponent 2개 뷰포트 배치 → 배치 번거로움.
- **Status**: 최종 = `AimCameraArrow` `UArrowComponent` 1개(우현 기준, 좌현 자동 미러). 화살표 위치=카메라 위치, 방향=시선.

### F10. 포탄 스폰 즉시 소멸 (2026-08-29 2차)
- 자기 배(`OnHit`이 owner도 `Destroy()`) / 옆 포탄(일제사격 근접) / `LifeSpanSeconds`가 생성자에서 `InitialLifeSpan`에 캡처돼 BP 편집 무시 — 3개 원인 각각 수정. **`OnHit`에서 무조건 `Destroy()` 금지** (owner/self/동종 걸러낼 것).

### F11. 조준 궤적을 3D `DrawDebugMesh` 리본으로 (2026-09-13)
- **Approach**: `PredictProjectilePath`로 예측한 포물선 점들을 카메라 오른쪽 벡터로 폭을 준 리본(사인 곡선으로 양 끝 얇고 가운데 볼록)으로 만들어 `DrawDebugMesh`로 3D 공간에 그림.
- **Result 1차**: `DrawDebugMesh`가 항상 `GEngine->DebugMeshMaterial`(콜리전 디버그와 같은 고정 초록 재질)을 써서 원하는 파스텔 색이 안 나옴. `LifeTime=-1.f` 폴백 버그(함정 #22)로 매 틱 겹겹이 쌓여 구겨진 그물처럼 보임.
- **Result 2차(사용자 제안 → UMG 화면 UI로 전환)**: 3D 리본을 포기하고 각 점을 화면 좌표로 투영해 `UImage` 세그먼트로 잇는 방식 시도(F12) — 그런데 사용자가 다시 3D를 요구해서(F13) 리본으로 재복귀했으나, 재복귀 후에도 사용자가 "문제 있음"이라 판단해 최종적으로 포기.
- **Status**: ABANDONED → 엔진 자동 디버그 구체(`DrawDebugType`)로 최종 확정.
- **Do Not Repeat**: 커스텀 3D 리본 지오메트리로 조준 궤적을 다시 만들려면, 먼저 `UProceduralMeshComponent`+실제 머티리얼 에셋(색 커스터마이징용) 준비부터 할 것 — `DrawDebugMesh`로는 색을 못 바꿈.

### F12. 조준 궤적을 UMG 화면 UI 투영으로 (2026-09-13)
- **Approach**: 3D 경로점을 `APlayerController::ProjectWorldLocationToScreen()`으로 화면 좌표로 투영, `UCanvasPanel`+`UImage` 세그먼트로 이어 화면에 곡선처럼 그림. WBP 에셋도 머티리얼도 필요 없어서 빠르게 갈 수 있는 방법이라 시도.
- **Result**: (a) 조준 카메라가 발사 방향을 거의 그대로 보고 있어서 화면 투영 시 원근 때문에 거의 세로 일자 선처럼 보임(입체감 상실). (b) 시간 간격대로 점을 뽑으면 탄착 지점 쪽 점들이 화면상 서로 겹쳐 세그먼트가 지저분해짐 → 화면 누적거리 기준 리샘플로 완화. (c) **근본적으로 "그 순간 카메라 기준 2D 투영"이라 카메라가 바뀌면(F8 자유비행 등) 의미가 없어지고, 실제 3D 오브젝트가 아니라서 검증/디버깅이 어려움** — 사용자가 이 한계를 정확히 지적함("카메라에 표시만 되고 실제 3D 공간에 표시가 되는 게 아니잖아").
- **Status**: ABANDONED → 3D 공간 표시 요구로 되돌아감(F13).
- **Do Not Repeat**: 조준 카메라가 탄도 방향을 거의 정면으로 보는 구조에서는, 화면 투영 방식이 원근 때문에 태생적으로 얇고 뒤틀려 보임. 3D 월드 오브젝트로 만드는 게 이 프로젝트의 조준 카메라 설계와 더 잘 맞음.

### F13. 조준 궤적 3D 리본 재시도 (2026-09-13)
- **Approach**: F12 실패 후 F11의 3D `DrawDebugMesh` 리본 코드를 그대로 복원(물리 파라미터는 F12 과정에서 고친 것 유지: `MaxSimTime = 포탄 LifeSpanSeconds`).
- **Result**: 사용자가 "이것도 문제 있음"이라 판단(구체적 재현 조건은 기록 안 됨) — 더 이상 커스텀 시각화를 시도하지 않고, 이 세션 초반부터 정확도가 검증돼 있던 엔진 자동 디버그 구체로 확정하기로 결정.
- **Status**: ABANDONED → `PredictProjectilePathParams::DrawDebugType = EDrawDebugTrace::ForOneFrame`(엔진 자동 디버그 구체)로 최종 확정.
- **Do Not Repeat**: 이 프로젝트에서 조준 궤적 커스텀 시각화(리본이든 UI든)는 이미 3번(F11/F12/F13) 시도해서 전부 실패함. 남은 시간(캡스톤 5주) 안에 다시 시도하려면 반드시 사용자와 먼저 "정확히 어떤 모양을 원하는지"(레퍼런스 이미지 등)를 완전히 합의하고, 매 변경 후 실제 발사 포탄과 3D 좌표 비교(로그)로 검증하며 진행할 것. 예쁜 모양보다 정확도가 우선.

---

## 10. Code Structure

> 경로는 `Source/GameCapstone/` 기준. `Public/` = 헤더, `Private/` = 구현.

### StarizonTypes.h `[CONFIRMED]`
- **Path**: `Public/Player/StarizonTypes.h` (+ `Private/Player/StarizonTypes.cpp`)
- **Purpose**: 프로젝트 공용 USTRUCT / UENUM. `#include "Engine/DataTable.h"`.
- **Main Types**: `FItemSlot`(ItemID/Quantity/bIsTradeGood=true), `EQuestType`(Sell/Fetch), `EQuestState`(None/Proposed/Accepted/Completed/Expired), `FQuestData`(QuestID/QuestText/QuestType/QuestState/TargetItemID/TargetAmount/TimeLimit/RewardItems/GiverMerchantID), `FMerchantInventory`(TMap<FName,int32> ItemStock + `RefillOnArrival(Days, BaseProdLookup, MaxStockLookup)`), `FDialogueLine`(SpeakerName/Text), `FTradeGoodData : FTableRowBase`(DisplayName FString 한글 / Category / BaseProduction / MaxStock=50 / BasePrice=10)
- **cpp 내용**: `FMerchantInventory::RefillOnArrival`만 (아이템별 `Quantity += BaseProduction × Days`, MaxStock 상한)
- **Used By**: 거의 모든 게임플레이 파일
- **Important Notes**: `FTradeGoodData`의 행 Name = ItemID (파스칼케이스 영문). `FItemSlot::bIsTradeGood` 기본 true — 골드는 명시적으로 false.

### UStarizonGameInstance `[CONFIRMED]`
- **Path**: `Public/SystemManager/StarizonGameInstance.h` / `Private/SystemManager/StarizonGameInstance.cpp`
- **Purpose**: 전역 데이터 컨테이너 (기획서 6.7). 성장·항구·퀘스트·세이브·교역품 데이터.
- **Important Functions**:
  - `Init()` override — `LoadObject<UDataTable>(TradeGoodTablePath)`. 경로 상수 `TradeGoodTablePath = "/Game/_Main/06_Data/DT_TradeGoods.DT_TradeGoods"` (임포트 경로 다르면 수정)
  - 성장: `AddMerchantExp` / `AddCombatExp` (임계치 100×레벨, `ApplyExp`), `GetMerchantLevel` / `GetCombatLevel`
  - 항구: `SetLastPort(FName)` → `SaveToSlot()` 트리거, `GetLastPortID`
  - 퀘스트: `GetActiveQuests()`, `AcceptQuest(FQuestData)`(복사 후 State=Accepted로 추가), `HasAcceptedQuestFrom(FName)`(State==Accepted 검사), **`TryCompleteQuest(FName MerchantID, FQuestData& OutCompletedQuest, FString& OutFailReason)`**
  - 세이브: `SaveToSlot` / `LoadFromSlot` / `DoesSaveExist` / `ResetSaveData` (슬롯 `"StarizonAutoSave"`, UserIndex 0)
  - 교역품: `FindTradeGood(FName)`, `GetItemMaxStock`(기본 50), `GetItemBasePrice`(기본 10), `GetItemDisplayName`(없으면 ID 문자열), `GetTradeLookupMaps(OutBaseProd&, OutMax&)`
- **Important Notes**: `TryCompleteQuest`의 Fetch/Sell 분기가 D4의 구현체. `OutCompletedQuest`는 `ActiveQuests.RemoveAt` **전에** 채워짐 (상인이 재고 갱신에 사용).

### UInventorySubsystem `[CONFIRMED]`
- **Path**: `Public/Player/InventorySubsystem.h` / `Private/Player/InventorySubsystem.cpp`
- **Important Functions**: `AddItem(FName, int32 Qty, bool bIsTradeGood=true)` (기존 슬롯 있으면 수량만 증가 — bIsTradeGood는 갱신 안 함), `RemoveItem(FName, int32)` (부족하면 false, 0 이하 되면 슬롯 제거), `GetItemCount`, `GetTradeGoods`, `GetAllItems() const&`, `SetAllItems`(로드용), `OnInventoryChanged` 델리게이트
- **Important Notes**: `GetAllItems()`에 `// TODO: 여기에 return 문을 삽입합니다` 주석 남아 있으나 실제로는 `return Items;` 되어 있음 (정리 가능).

### UWorldTimeSubsystem `[CONFIRMED]`
- **Path**: `Public/SystemManager/WorldTimeSubsystem.h` / `.cpp`
- **Purpose**: `UGameInstanceSubsystem` + `FTickableGameObject`. 게임 시간.
- **Important Functions**: `GetCurrentDay`, `GetDayProgress`(0~1), `SetCurrentDay`(로드용, Broadcast 안 함), **`AdvanceDays(int32)`**(하루씩 `++CurrentDay` + `OnGameDayChanged.Broadcast`), `OnGameDayChanged` 델리게이트
- **Important Notes**: 배속 `GameMinutesPerRealSecond` 임시값 10 (게임 1일 = 실시간 144초). `AdvanceDays`는 리필 트리거 겸 여관 취침용 — `SetCurrentDay`로는 리필 안 됨(Broadcast 없음).

### ULlamaClientSubsystem `[CONFIRMED]`
- **Path**: `Public/LLM/LlamaClientSubsystem.h` / `Private/LLM/LlamaClientSubsystem.cpp`
- **Purpose**: 퀘스트 생성 HTTP 파이프라인.
- **Important Functions**:
  - `RequestQuest(FName MerchantID, const TArray<FItemSlot>& MerchantInventory, const FString& PersonalityTag, TFunction<void(bool,const FQuestData&)> OnComplete)` — 공개 진입점
  - `RequestDummyQuestForTesting()` (BlueprintCallable) — 더미 상인(Bread 1, Cloth 11, gold 500)
  - `DecideQuestParameters(Inventory, OutItemID&, OutType&, OutAmount&) const` — 내부에서 `Cast<UStarizonGameInstance>(GetGameInstance())->GetItemMaxStock()` 조회
  - `CalculateReward(FName, int32, float DifficultyMultiplier=1.0f) const` (BlueprintCallable, **static 아님**) — `GetItemBasePrice()` 조회, gold 1개짜리 `TArray<FItemSlot>` 반환
  - `OnHttpResponseReceived(...)` — 공통 `HandleFailure` 람다 (재시도 → `BuildFallbackQuest`)
  - `BuildRequestPayload` / `BuildQuestGrammar` / `ParseQuestResponse`
- **Important Notes**:
  - `ApiUrl = "http://localhost:8080/v1/chat/completions"` (EditDefaultsOnly)
  - `MaxRetryAttempts = 1` (constexpr)
  - GBNF 현재: `string ::= "\"" [가-힣ㄱ-ㅎㅏ-ㅣ,.!?~· ]{10,120} "\""`, `ws ::= [ \t\n]{0,3}`, quest_type/target/amount는 `FString::Printf`로 고정 리터럴
  - `temperature 0.7`, `n_predict 200`, `repeat_penalty 1.3`
  - **`GetGameInstance<T>()` 템플릿 없음** — `Cast<UStarizonGameInstance>(GetGameInstance())` 사용

### ULlamaServerLauncherSubsystem `[CONFIRMED]`
- **Path**: `Public/LLM/LlamaServerLauncherSubsystem.h` / `.cpp`
- **Purpose**: 에디터 시작 시 `llama-server.exe` 자동 실행, 종료 시 `TerminateProc`.
- **Important Notes**: `bAutoLaunchServer` (EditDefaultsOnly) — llama.cpp 못 돌리는 팀원은 끄고 직접 실행. `ULLMConfigData`를 `/Game/_Main/04_LLM/Models/DA_LLMConfig`에서 로드. 바이너리 경로 `Binaries/Win64/LlamaCPP/{CUDA|CPU}/llama-server.exe`. **`ULLMConfigData::ModelPath` 기본값이 `NVIDIA-Nemotron-3-Nano-4B...`인데 실사용 모델은 `gemma-4-12B-it-QAT-Q4_0.gguf` — DA_LLMConfig 에셋 값 확인 필요.**

### ABaseNPC / AMerchantNPC / AMainQuestNPC — 상인 경로 2026-09-24 갱신
- **Path**: `Public/NPC/*.h` / `Private/NPC/*.cpp`
- **ABaseNPC**: `ACharacter` + `IInteractable`. `OnInteract_Implementation(AActor*)` → `ZoomToNPC()`: owning PC로 생성 → OnDialogueWidgetCreated BP 이벤트 → AddToViewport. ActiveDialogueWidget으로 같은 NPC의 중복 표시를 막고 EndPlay에서 제거. 테스트 상인의 위젯 할당/표시 확인.
- **AMerchantNPC**: `ABaseNPC` + `IQuestGiver`.
  - 프로퍼티: `Inventory`(FMerchantInventory), `PersonalityTag`(FString), `MerchantID` / `HomePortID`(FName), VisitSerial, OfferState, CachedOffer, OnOfferChanged
  - `GetInventorySnapshot()` — ItemStock TMap → `TArray<FItemSlot>` (bIsTradeGood=true)
  - `OnInteract_Implementation` → `Super::` + `IQuestGiver::Execute_RequestNewQuest(this)`
  - `RequestNewQuest_Implementation` — 현재 방문/배 확인 후 Accepted가 있으면 CheckQuestExpiry, 없으면 PrepareVisitOffer. 응답은 방문 캐시에 보관하며 자동 수락하지 않는다.
  - `GetCurrentQuest_Implementation` — GI의 해당 상인 Accepted 우선, 없으면 현재 입항의 Ready/Declined 캐시, 나머지는 빈 구조체. QuestGiver의 GetCurrentQuest는 BlueprintCallable.
  - `AcceptCurrentOffer` / `RejectCurrentOffer` — 화면에 보관한 ExpectedQuestID/ExpectedVisitSerial 검증. 수락은 GI 등록+저장 요청, 거절은 Declined+캐시 보존.
  - `CheckQuestExpiry` — `GI->TryCompleteQuest` → 성공 시 종류별 `Inventory.ItemStock` 갱신 (Fetch `Min(Stock+amount, GetItemMaxStock)` / Sell `Max(0, Stock-amount)`)
  - `BeginPlay` — 일일 리필 구독 및 HomePortID 항구 바인딩 예약. `EndPlay` — 리필/항구 구독·방문·요청 정리.
  - `HandleGameDayChanged(int32)` — `GI->GetTradeLookupMaps` → `Inventory.RefillOnArrival(1, ...)`
- **AMainQuestNPC**: `ABaseNPC` (IQuestGiver 미구현). `LoadDialogueFromJson(FilePath)` (JSON `lines[]` 파싱), `PlayDialogueSequence()` (`CurrentLineIndex` 진행, 끝나면 `UMainQuestManager::AdvanceToNextStage`), `BeginPlay`에서 현재 스테이지 로드. `on_complete` 필드 미처리.

### AShipBase / APlayerShipPawn — 현행 코드 요약 (2026-09-16)
- AShipBase: 기존 공통 구조 유지. 추진력 GetCenterOfMass()+회전된 LocalOffset 기준, BP offset=0 사용자 확인. GetCurrentSailPower BlueprintPure 추가. GetVolleySpreadHalfAngle은 실제 발사/미리보기 공용이며 포탄 trace 제외.
- APlayerShipPawn: 기존 입력·카메라 외 ProceduralMesh 조준 면, 선체 로컬 형상 보간, 갑판 복귀 캡슐 검사/DisembarkPoint 추가. 상세는 CLAUDE.md 6.2와 최신 작업 기록.
- 포탄 클래스의 속도/중력/수명 getter 사용, 조준 표시에서 MaxSpeed도 고려. 함포 좌우는 과거 검증 완료.
- 사용자 BP: 돛별 ABP 할당과 전개율 연동 완료 보고. 부모 SailMesh는 마스트, 돛 컴포넌트는 SK_Sail1~4.


### ACannonballProjectile / UCombatComponent / 인터페이스 `[CONFIRMED]`
- `ACannonballProjectile`: `USphereComponent`(`InitSphereRadius(75)`, `BlockAllDynamic`) + Mesh + `UProjectileMovementComponent`(`InitialSpeed 9000`, `ProjectileGravityScale 0.15`). `OnHit`에서 `OtherActor != GetOwner()` && `ImplementsInterface(UDamageable)` → `Execute_ApplyDamage(Damage=25)` → `Destroy`. `BeginPlay: SetLifeSpan(LifeSpanSeconds)`, 기본12초.
- `UCombatComponent`: `CurrentHealth`/`MaxHealth` (600). `ApplyDamage`(0 이하 시 `Execute_OnDestroyed(Owner)`), `CalculateHitChance(Distance)` = `Max(95 - 0.15×Distance, 15)` (거리m, 임시), `GetAccuracyBonus(CombatLevel)` = `Min(CombatLevel, 20)`.
- 인터페이스 3개 전부 `BlueprintNativeEvent` — 구현은 `_Implementation`, 호출은 `Execute_`.

### 레거시 / 템플릿 잔재 `[CONFIRMED]`
- `Public/ShipPawn.h` + `Private/ShipPawn.cpp` — 서민규 초기 `AShipPawn`. `AShipBase`로 대체됨. **삭제 대상.**
- `GameCapstoneCharacter/GameMode/PlayerController.{h,cpp}` — UE 프로젝트 기본 생성물.
- `Variant_Combat/`, `Variant_Platforming/`, `Variant_SideScrolling/` — UE 템플릿 변형 전체. 미사용. `Build.cs`의 `PublicIncludePaths`에 경로 등록돼 있음. **정리 시 Build.cs도 같이.**

---

## 11. Memory Conflicts

### Conflict 1 — 작업 방식 (힌트 기반 vs 완성 코드)
- **Memory** (`claude-code-full-code-mode`, feedback): "Claude Code 세션에서는 힌트 대신 완성 코드 + 변경사항 제시"
- **Current Doc** (CLAUDE.md): "기본은 힌트 기반 학습 방식. 완성된 함수 바디를 그대로 제공하지 않는다"
- **Current Truth**: 충돌 아님 — **맥락별로 다름**. CLAUDE.md 기본값 = 교육 목적 힌트 기반. 단 CLAUDE.md 자체가 "시간 압박 큰 작업에서는 사용자가 '바로 코드 줘'라고 하는 경우 잦음, 즉시 따를 것"이라고 예외 명시. Memory는 그 예외를 "Claude Code 세션"으로 일반화한 것.
- **다른 AI에게**: 인수인계받아 작업할 때는 **완성 코드 + 변경사항 요약** 모드. 사용자가 "힌트만"이라고 하면 그때 전환.
- **Historical Context**: 초기엔 순수 힌트 기반이었고, 실측으로 물리 튜닝·디버깅에서 힌트 단계를 자주 건너뜀 → Memory에 기록됨.

### Conflict 2 — 6.4 FTradeGoodData 상태 (해소됨)
- **Memory** (`tradegooddata-wired`, project): "6.4 FTradeGoodData 코드+DataTable 연동 완료·검증됨 (2026-08-29)"
- **Old CLAUDE.md** (이번 세션 전): "6.4 교역 데이터 — 김하선 담당·미완. `FTradeGoodData_v3_0.xlsx` 컬럼명 오류..."
- **Current Truth**: **Memory가 맞음.** 2026-08-29 세션에서 코드 연동 + `DT_TradeGoods` 임포트 + 인게임 검증 완료. CLAUDE.md도 이번 세션에서 6.4 섹션 신설해 동기화함.
- **Historical Context**: 2026-08-29 전까지 6.4는 김하선의 미완 과제였음. 엑셀 파일이 `v3_0` → `v4.0`으로 갱신되며 `GoldBar` ItemID·한글명·`BaseProduction` 정수화 반영됨. 김준희가 코드 쪽을 대신 연결.
- **남은 것**: 데이터 값 밸런스 검수(김하선), `Weight`·`Categories`·`Merchant` 시트 미연동.

### Conflict 3 — 없음 (folder-worklog)
- `[MEMORY: folder-worklog-convention]`는 이번 세션에 도입된 새 규칙. 충돌 대상 없음. CLAUDE.md "파일 경로 규칙"에 반영됨. 사용자 전역 스킬 `folder-worklog` (`~/.claude/skills/folder-worklog/`)로 구현.

---

## 12. Task Priority

### P0 — 즉시 (현재 없음)
파이프라인·6.4 완료로 blocking 이슈 없음.

### P1 — 함선 마무리 잔여 항목 (6.2) — ✅ 2026-09-13 대부분 완료
```
Task: CalculateHitChance 계수 재조정 + 레거시 ShipPawn 삭제
Priority: P1 (낮아짐 — 게임플레이 핵심은 다 끝남)
Reason: 물리·좌우 함포·조준 궤적(정확도 기준)은 2026-09-13에 전부 검증 완료.
        남은 건 밸런스 수치와 코드 정리뿐.
Prerequisites: 없음
Related Files: Private/Ship/CombatComponent.cpp(CalculateHitChance), Public/ShipPawn.h, Private/ShipPawn.cpp
Expected Result: 명중률이 기획 의도한 사거리 곡선을 따르고, 대체된 레거시 클래스가 정리됨
Definition of Done:
  - CalculateHitChance 계수를 김하선/기획 3.x 수치로 교체 (현재 95-0.15×Distance, 바닥 15%는 임시값)
  - ShipPawn.h/.cpp 삭제 (서민규 확인 후)
  - 조준 면 ProceduralMeshComponent+머티리얼 교체는 완료. 최종 떨림·표시 성능·Shipping 패키징 검증 남음(I7 최신 참고).
```

### P2 — 적 AI 함선 (최소 버전)
```
Task: AShipBase 상속 AI 함선 + 최소 상태 흐름
Priority: P2
Reason: 함선 전투에 상대가 필요. 기획서엔 없는 영역 — 최소 버전
Prerequisites: P1 (함선 조립 완료)
Related Files: 신규(AEnemyShipPawn : AShipBase), Ship/CombatComponent(CalculateHitChance)
Expected Result: 순찰 → 플레이어 발견 → 추격 → 사격 하는 적 배 1종
Definition of Done: 상태 전환 동작, CalculateHitChance → 실제 탄퍼짐 반경 변환 로직 반영
```

### P3 — UI 연동 + 후속 정리
```
Task: 최민승 WBP 위젯 연결
Priority: P3
Prerequisites: 상인 위젯은 이미 사용자 그래프로 작업 중. 다른 위젯 정보는 별도 확인
Related Files: WBP_QuestProposal1, BP_MerchantTestNPC, NPC/BaseNPC, NPC/MerchantNPC, NPC/MainQuestNPC
Definition of Done:
  - 다음 세션: 수락된 퀘스트 안내 + CloseButton(X), 상세 요구/보상 화면 검증
  - 완료: 상인 DialogueWidgetClass 할당/표시, 명시적 AcceptCurrentOffer/RejectCurrentOffer 로그 확인
  - 후속: 처분형/빈 상세/상태별 화면/구독 해제/입력 복귀/저장 복원 검증
  - 메인 대사 위젯 연결 및 퀘스트 완료/실패 화면 처리 (상인 OnOfferChanged는 존재)
  - UI 연동 완료 후: APlayerCharacter::Debug_* 4개 + 관찰 UE_LOG 제거 (AdvanceDays는 유지)
```
그 외 작은 후속 (여유 될 때):
- `CalculateReward` `DifficultyMultiplier` — Sell을 싸게(<1.0) 또는 항구 간 시세차
- 시간 만료 (`EQuestState::Expired`) — 기획 확정 후 `TryCompleteQuest` 옆에 `ExpireQuest` + `OnGameDayChanged` 구독
- `AMerchantNPC::HandleGameDayChanged` `DaysElapsed=1` 고정 — `LastRefillDay` 추적해 catch-up
- `AddMerchantExp(TargetAmount)` 임시 공식 — 기획서 3.3 확정 후
- `ShipPawn.h/.cpp` + `Variant_*` 템플릿 삭제 (+ Build.cs PublicIncludePaths 정리)
- `DA_LLMConfig`의 `ModelPath`를 실사용 모델(`gemma-4-12B-it-QAT-Q4_0.gguf`)로 확인
- FTradeGoodData `Weight` / `Categories` / `Merchant` 시트 연동
- 더블 인터랙션 가드 스트레스 테스트

---

## 13. Rules for Next AI

작업 시작 전 반드시:
```
1. Source/GameCapstone/CLAUDE.md 를 읽는다. (전체 설계 + "자주 겪은 함정" 21개)
2. Source/GameCapstone/AI_HANDOFF.md (이 파일)를 읽는다.
3. 작업할 폴더의 Private/<영역>/_WorkLog.md 를 읽는다. (LLM, NPC, SystemManager, Player, Ship)
4. Claude Memory(있으면)와 현재 코드가 충돌하는지 확인한다. (위 11번)
5. 사용자 빌드/테스트 결과를 확인한다. 과거 완료 기록과 이번 검증 범위를 구분한다.
6. 기존 설계(4번 Design Decisions, 5번 Immutable Rules)를 임의로 변경하지 않는다.
7. 필요한 최소 범위만 수정한다.
8. 완성 코드 + 변경사항 요약으로 응답한다. (Conflict 1 참고)
9. 새 파일·폴더·에셋은 사용자 생성. 기존 읽기 전용 파일은 사용자에게 해제 요청. 쓰기 가능한 기존 파일은 승인된 작업 범위에서 수정.
10. 빌드는 사용자가 수행한다(이번 세션 명시 지시). AI는 실행하지 않고 변경에 맞는 빌드·검증 절차를 안내한다. 헤더 리플렉션 변경은 전체 빌드 후 에디터 재시작 안내.
11. 작업 끝나면 해당 폴더 _WorkLog.md 갱신 (folder-worklog 규칙: 무엇을/다음에 뭘/완료 여부).
```

기획서 관련 특수 규칙:
- **기획서 표에 함수가 있어도 실제 구현·호출 여부는 코드로 재확인.** `CalculateReward`, `RefillOnArrival`, `CheckQuestExpiry` 전부 "표엔 있는데 코드엔 없거나 죽은 함수"였다.
- 팀원 작업물(`FTradeGoodData` 등 데이터)은 스키마/컬럼명 검증 후 사용.

---

## 14. Design Change Rules

기존 설계를 변경해야 한다고 판단하면, 코드 수정 전에 다음을 작성해 사용자 승인을 받는다:
```
현재 설계:
문제:
변경 필요성:
제안:
대안:
영향 범위: (어느 파일/시스템)
호환성: (세이브 데이터, 기존 BP 참조)
위험:
```
사용자가 명시적으로 승인하지 않으면 아키텍처를 임의로 재설계하지 않는다.
특히 5번 Immutable Design Rules, 4번 D1/D2/D3/D4/D6/D7/D10/D11 은 변경 시 반드시 사전 협의.

---

## 15. Current Work State — 2026-09-30 항구 복귀 코드 완료, 사용자 배치·검증 대기

- 현재 새 소스는 PortArea.h/.cpp의 캐릭터/배 복귀 지점과 충돌 확인, StarizonGameInstance.h/.cpp의 로드 후 복귀/저장 보호, MerchantNPC.cpp의 복귀 중 방문 차단이다. 생성/체크아웃/전체 빌드는 사용자가 담당한다.
- 다음 한 단계는 새 PlayerReturnBox 반영을 위한 사용자 에디터 종료 후 Development Editor 전체 빌드다. 이후 기존 PortArea의 PlayerReturnBox 컴포넌트만 선택해 End로 랜드스케이프/부두에 붙인다. 아래면 중앙이 발 기준이며 중심은 공중에 있어도 정상이다. ShipReturnBox 중심은 기존 배 루트 높이/정박 위치에 두고 각 ReturnDirection 화살표의 Yaw로 방향을 정한다. Return Points Configured 체크와 레벨 저장은 유지한다.
- Continue 연결은 LoadFromSlot → Return Value Branch → True Open Level(/Game/_Main/01_Level/LV_MainMap). 자동 복귀이므로 BeginPlay에 별도 복원 함수를 중복 호출하지 않는다. 초기화 API PrepareNewGame은 새 게임 전용으로 유지한다.
- 검증 로그 순서: 새 Island1 입항의 [Save] Saved Port=Island1 → 종료 후 이어하기 [Save] Loaded Port=Island1 → [PortRestore] Restored Port=Island1 → 실제 Island1 입항/저장. 그 전 Kingdom 저장이 없어야 한다. 배 한 척/도보 캐릭터/이동·시점·탑승·출항도 확인한다.
- 복귀 실패는 최대 대기 후 원인을 기록하고 저장/입항 보류를 유지한다. IsPortRestorePending만 보면 오류 후에도 true이므로 UI에서 GetPortRestoreError 또는 OnPortRestoreFinished도 확인해야 한다. 배포용 오류 UI, 상인 재고/메인 단계 보존은 후속 작업이다.
- 기본 복귀 코드의 실패 로그는 사용자 실행 확인됐지만 성공 복귀는 미확인이다. 최신 박스/오류 분리 후속은 소스 2개 + 기존 문서 3개 변경이며 정적 검토만 완료. AI 전체 빌드/UHT/PIE 없음. 상세는 SystemManager 작업 노트 최신 절과 최상단을 따른다.

### 이전 작업 상태 — 2026-09-30 새 게임 준비 구현 당시

- 현재 함수: UStarizonGameInstance::PrepareNewGame(FString& FailReason). 슬롯 삭제와 메모리 초기화를 함께 처리하고 실패 시 진행을 유지한다. ResetSaveData는 저장 파일만 삭제하므로 NewGame에는 새 함수를 연결한다.
- 다음 사용자 작업: 전체 Editor 빌드/재시작 후 WBP_Lobby.Btn_NewGame → Prepare New Game(Target=Game Instance) → Return Value Branch → True Open Level(/Game/_Main/01_Level/LV_MainMap) / False Fail Reason 안내.
- BP 설정 버튼 연결은 최신 사용자 화면에서 확인됐다. 새 게임/이어하기 목적지, Continue의 LoadFromSlot 결과 분기, 설정 닫기 복귀, 메뉴 GameMode/카메라의 저장 및 실행은 추가 확인한다.
- 같은 세션에서 기존 진행을 가진 채 메뉴로 돌아와 새 게임을 시작하는 시험이 핵심이다. 초기화는 인벤토리/골드, 수락 퀘스트, 레벨/경험치, 날짜, 메인 단계, 마지막 항구를 포함한다. 새 맵 첫 입항은 기존 코드에 따라 항구/저장 상태를 다시 갱신할 수 있다.
- 새 게임 준비 API 정적 검토만 완료. 사용자 전체 빌드·PIE 대기. 시작 자금·일반 플레이 목표 확보, 저장 실패 UX, 상인 재고/메인 단계/복귀 위치 저장은 후속 범위다.
- 사용자 부족 안내 확인 후 작업 주제가 시작 화면으로 이동했다. 아래의 상인 부족/제출 작업을 현재 우선순위로 되돌리지 않는다.
- 상세: [SystemManager/_WorkLog.md](Private/SystemManager/_WorkLog.md) 최신 절. Graft의 저장 설명은 새 초기화 API를 반영하기 전까지 현행 근거로 사용하지 않는다.

### 이전 작업 종료 상태 — 2026-09-25 제출 배선 및 완료 후 재대화 안내 사용자 확인

- 적용: MerchantNPC의 재대화 자동 완료 제거 + SubmitAcceptedQuest 신규 BP API. 입력은 화면 QuestID/VisitSerial, 출력은 bool/CompletedQuest/FailReason.
- 배선 확인: SubmitButton → SubmitAcceptedQuest와 완료/실패 처리. Completed 검사 실행선은 빈 Quest 경로에 연결한다. Proposed 경로에 붙어 퀘스트 없음 문구가 뜨던 문제를 사용자 그래프로 확인하고 수정 안내했으며 후속 배선도 확인했다.
- 실패 경로는 RefreshDialogue 이후 FailReason을 QuestDescription에 표시한다. QuestDetails는 요구/보상 표시 또는 빈칸이다.
- 사용자 확인: 완료 후 다시 말을 걸면 완료 문구 유지. 후속 PIE 로그에서 Fetch 제출의 Wheat 17→0/gold 0→136 확인. 상인 재고 최종 20만 출력돼 초기값 대비 증감은 미검증. 마지막 Debug_AddItem은 수동 추가이며 재제출은 없었다. 다음은 새 Fetch 부족 조건, Sell 성공/부족, 상인 재고 전후 차이, 중복 제출, 출항 후 제출 및 저장 복원이다. 전체 빌드 로그는 미제공, AI UHT/빌드/PIE는 없다.
- 이번 코드 변경 후 Graft의 예전 저장 설명이 변경 감지를 보고하는 것은 정상이다. 해당 설명을 현재 제출 흐름으로 다시 검토하기 전에는 최신 근거로 사용하지 않는다.

### 이전 작업 종료 상태 — 2026-09-24 Blueprint 문서 마무리

- **멈춘 지점**: WBP_QuestProposal1.RefreshDialogue의 `Set DisplayedVisitSerial → UpdateQuestDetails → QuestDescription.SetText` 배선. Quest 입력은 연결됐으나 선 원점은 마지막 화면 밖. False는 ID=None/Visit=-1 초기화에서 끝남.
- **다음 작업**: CloseButton(X)과 QuestState=Accepted 표시 분기. 사용자가 내일로 미뤘으므로 아직 구현하지 않은 것으로 기록.
- **완료 근거**: 사용자가 제공한 화면의 대화창·예/아니오, 수락/거절 그래프, Declined/Accepted 로그와 의도적 재수락 차단 설명.
- **미확인**: 요구량/골드 최종 PIE, 처분형 출력, 지역 TotalGold 초기화와 일부 선 원점, 빈 상세 초기화, Event Destruct 구독 해제, 닫기/입력 복귀 전체 상황, 저장·로드 및 최신 거래 완료/재고.
- **작업 경계**: 이번 마무리는 문서 네 개만 작성/갱신. 사용자가 생성 요청한 `Private/NPC/Blueprint_WorkLog.md`를 상세 기록으로 사용. C++/에셋 수정·AI 빌드·PIE 없음.
- **사용자 작업 방식**: 에디터 조작과 빌드는 사용자가 수행. 노드가 속한 함수/이벤트와 핀 연결을 작게 나눠 안내하고 최신 화면으로 확인한다. 과거의 스크린샷 확인을 현재 저장된 그래프 전체 보증으로 확대하지 않는다.
- **금지할 오해**: 두 번째 수락 실패를 자동 중복 이벤트로 단정하거나, 이미 분리된 수락을 GI 직접 호출/LLM 응답 자동 수락으로 되돌리지 않는다. UI 새로고침에 RequestNewQuest를 호출하지 않는다.
- 자세한 변수 목록, 그래프 재구성, 내일 배선, 런타임 증거는 [Blueprint_WorkLog](Private/NPC/Blueprint_WorkLog.md) 참조.

### 과거 작업 종료 상태 — 2026-09-18

- 현재 작업: 사용한도 때문에 중단됐던 문서 마무리를 완료. 기존 기능 결과와 남은 검증을 CLAUDE.md 및 Ship/Player 작업 기록에 동기화했다. 이번에는 소스·에셋 수정과 빌드 없이 문서만 갱신했다.
- 완료(사용자 확인): 무게중심 기준 추진의 앞 들림 개선, 배 탑승·갑판 하차, 돛 1~4 전개율 연동.
- 코드/표시 확인, 잔여 검증: 흰색 ProceduralMesh 조준 면. 현재는 디버그 구체가 아님. 선체 로컬 정점 보간까지 구현, 최종 떨림 해소 확인은 없음.
- 미확인: 푼툰 높이 실제 조정 여부·갑판 물 덮임 개선, 최종 BP 수치 전체, Shipping 패키징, 조준 성능. 사용자 테스트 범위를 전체 QA 완료로 확대하지 말 것.
- 원본 소스 변경 파일: GameCapstone.Build.cs, Public/Ship/{ShipBase,PlayerShipPawn}.h, Private/Ship/{ShipBase,PlayerShipPawn}.cpp, Private/Player/PlayerCharacter.cpp. 머티리얼 생성과 돛 ABP/BP 설정은 사용자 수행.
- 파일 작업 제약: 읽기 전용 해제와 새 파일 생성은 사용자 담당. 빌드도 사용자 담당. 기존 승인 범위의 수정에는 중복 승인 불필요.
- 다음 행동: 사용자의 다음 요청 우선. 필요 시 임시 ShipInteract/ShipBoard 로그 정리 및 조준 잔여 검증. 기존 적AI/UI/교역 데이터 확장·밸런스 후속은 그대로 남음.
- 주의: 반복 Possess Success는 사용자 수동 탑승/하차 테스트. 자동 하차 원인으로 판단하지 않는다. Yaw-only 조준은 논의만 했고 미구현.
- 자세한 현행 구조: CLAUDE.md 6.2 / Private/Ship/_WorkLog.md 및 Private/Player/_WorkLog.md 최신 마무리 항목.

---

## 16. Verification — 원 인수인계 작성 당시 기록 (2026-09-16 검증 범위는 최상단 참조)

이 문서 작성 시 확인한 항목:
- [x] Claude Memory에서 프로젝트 관련 정보만 선별 (3개 파일: full-code-mode, folder-worklog, tradegooddata-wired). userEmail은 식별용이라 제외.
- [x] Memory ↔ 현재 코드 충돌 검사 → 11번에 3건 (2건 "맥락별/해소됨", 1건 신규 규칙)
- [x] 오래된 Memory를 현재 사실로 기록하지 않음 (Conflict 1의 힌트 기반 관련, Conflict 2의 6.4 이전 상태는 Historical Context로만)
- [x] 설계 의도 보존 (Design Decisions에 Reason/Alternatives/Why Chosen)
- [x] 현재 코드 상태 반영 (전체 Public/Private 소스 읽음 + 이번 세션 모든 변경 반영)
- [x] 중요한 설계 결정 12건 기록 (4번)
- [x] 변경 금지 사항 기록 (5번, 11개 항목)
- [x] 현재 작업 상태 기록 (7번, 15번)
- [x] 알려진 버그 6건 (8번)
- [x] 실패한 접근 7건 (9번)
- [x] 앞으로 할 작업 P1/P2/P3 (12번)
- [x] 추측([INFERRED])과 확인된 사실([CONFIRMED]) 구분
- [x] 정보 충돌 숨기지 않음 (11번 별도 섹션)
- [~] 다른 AI가 바로 작업 가능 — 단, **에디터(BP/DataTable) 상태는 코드에서 확인 불가**한 부분 있음 (예: `DT_TradeGoods` 실제 임포트 여부, `BP_PlayerShipPawn` 튜닝값). 이 부분은 인게임 로그/에디터 확인 필요.

### 남은 불확실성 `[UNKNOWN]`
- Visual Studio / MSVC 정확한 버전
- `.uproject`의 플러그인 활성화 목록 (Water 플러그인은 모듈로 확인됨, 그 외 미확인)
- `Content/` 내 에셋 실제 상태 (미러 저장소엔 없음, Perforce 원본만) — BP 조립 진척은 CLAUDE.md 기록에 의존
- `DA_LLMConfig` 에셋의 실제 `ModelPath` 값 (기본값과 실사용 모델이 다름 — 에셋에서 오버라이드됐을 것으로 추정)
- 서민규의 섬 레벨 디자인 현황, 손정제 작업 내역
