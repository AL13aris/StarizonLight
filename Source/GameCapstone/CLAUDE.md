# Starizon Light — 프로젝트 컨텍스트

새 세션에서 이 파일을 먼저 읽고 시작할 것.

---

## 2026-11-24 — llama-server 고아 프로세스 정리 (코드 수정, 사용자 빌드·PIE 대기)

- 증상 [사용자 관찰]: 에디터 비정상 종료 뒤 `Binaries/Win64/LlamaCPP/CUDA/llama-server.exe`가 2개(약 12GB+7.8GB) 남아 VRAM 30.5/32.6GB 점유, 8080 포트 경합. 오래된 것을 끄자 VRAM 21.3GB, GPU Queue Total 111ms→16.7ms 회복.
- 원인 [코드]: 서버 종료가 `Deinitialize`에만 있어 크래시·강제 종료 시 남고, 다음 실행이 확인 없이 하나를 더 띄웠다. 정상 종료도 종료 대기가 없었다.
- 변경 [코드]: `LlamaServerLauncherSubsystem.h/.cpp`만 수정. (1) 실행 직전 이 프로젝트의 `LlamaCPP/CPU|CUDA/llama-server.exe`와 경로가 같은 프로세스만 종료(최대 5초 대기), 다른 경로는 건드리지 않음. (2) 실행 직후 `KILL_ON_JOB_CLOSE` Job Object에 배정해 부모 크래시 시 OS가 함께 종료. (3) `Deinitialize`에서 종료 대기·핸들·Job 정리. 8080 재사용안(이전 설정 서버 잔존)·PID 파일안(PID 재사용 위험)은 채택하지 않음.
- 블루프린트·에셋 변경 없음. 헤더는 private 멤버·함수만 추가(`ServerJobHandle`, `TerminateOrphanServers`, `AttachServerToKillOnCloseJob`, `StopLLMServer`). `bAutoLaunchServer`·`DA_LLMConfig`는 그대로. Live Coding 불가 → 에디터 종료 후 전체 빌드.
- 주의: 같은 프로젝트로 게임 2개 동시 실행·PIE 다중 클라이언트에서는 뒤에 시작한 쪽이 앞쪽 서버를 정리한다(싱글플레이 전제).
- [미검증] AI 빌드·PIE 없음. 확인: 전체 빌드 → PIE 시작 시 서버 1개·로그 `Job Object에 연결` → PIE 종료 시 0개·`종료확인=예` → PIE 중 `UnrealEditor.exe` 강제 종료 시 서버도 사라짐 → 재실행 후 1개. 상세: [LLM 작업 노트](Private/LLM/_WorkLog.md).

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


## 2026-10-10 마무리 — 통 부유 확인, 절차 생성·랜덤 보상은 다음 작업

- **사용자 결정:** 오늘은 여기서 마무리한다. 다음 구현은 작은 시험 해역의 절차 배치와 랜덤 보상이며, 이번 마무리에서는 기존 문서만 갱신한다.
- **확인된 결과:** 사용자가 전체 빌드 성공을 보고했고, 이후 “잘뜨고”라고 통의 기본 수면 부유를 확인했다. 회수 범위를 더 넓히는 안내 후 “되는거 같아”라고 보고했으므로 범위 조정은 잠정 확인으로 기록한다. 정확한 1회 지급량·연타 중복 방지·저장/재실행·퀘스트 제출 전체가 검증된 것은 아니다.
- **편집 지점:** 통 크기는 `Barrel Scale`, 회수 거리는 배 BP의 `BarrelPickupArea → Box Extent`로 조절한다. 안내한 시험 값은 `(1000,800,400)`cm 반크기이며 실제 저장된 BP 최종값은 확인하지 않았다. 통의 `PickupSphere` 반경은 메쉬 bounds로 자동 계산하므로 수동 반경 편집으로 거리 조절을 안내하지 않는다. 표시선은 해당 컴포넌트 `Hidden in Game`으로 켜고 끈다.
- **다음 순서:** 단일 회수의 지급량/중복 여부 짧게 확인 → `SeaBarrelSpawner`(제안 이름, 미생성)로 작은 해역의 유효 수면에 여러 통 배치 → Wheat/Cloth의 추첨 가중치·최소/최대 수량 설정 → 배 주변 구역 활성화/정리 → 통 ID 소진 기록과 인벤토리를 같은 저장에 반영 → 통 물품으로 의뢰 제출·이어하기 시험.
- **생성 원칙:** 월드 시드·생성 버전·구역 좌표·고정 후보 번호로 통의 기준 위치와 보상을 재현한다. 육지/부두/얕은 곳/금지 영역과 너무 가까운 후보는 제외한다. 멀어져서 비활성화한 통은 회수한 통과 다르며 재방문 때 보상을 다시 추첨하지 않는다. 확률·수량·구역 크기·밀도·활성 거리·재생성 주기는 다음에 정한다. PCG 플러그인 채택은 미정이다.
- 현재 내용물은 `ItemID/Quantity` 고정 설정이다. 절차 생성·랜덤 보상·영구 소진 저장은 미구현. PhysicsCore 의존성 추가/Build.cs 체크아웃 요청은 취소된 상태를 유지한다. AI가 빌드나 PIE를 실행한 것은 아니다.
- 상세: [Items 작업 노트](Private/Items/_WorkLog.md), [Ship 작업 노트](Private/Ship/_WorkLog.md), [통 설계와 다음 작업](StarizonLight_해상_통_회수_절차생성_설계_v1.md). 아래 기록은 각 작업 당시 상태이며 최신 판정은 이 절을 우선한다.

---

## 이전 단계 — 2026-10-10 해상 통 Water 부력 전환·크기 2배 빌드 성공 사용자 확인, BP 설정·PIE 대기

- **최신 빌드 상태:** `GetCollisionTraceFlag` 직접 호출 제거 후 사용자가 “빌드 되었고 이제 buoyancy 설정부터 해보자”라고 보고했다. 빌드 성공은 사용자 확인이며 별도 성공 로그는 미제공. PhysicsCore 추가/Build.cs 변경은 없었다. 현재는 BP 초기 설정 단계이며 새 부력·회수 PIE는 미확인이다.
- 사용자 수면 배치 결과 기존 통 움직임이 부자연스럽고 작다는 보고 후 C++ 수정 승인을 받았다. `FloatingBarrel.h/.cpp`만 변경하여 사인파/수면 추종 Actor Tick을 제거하고 `BarrelMesh` 물리 루트 + Water `UBuoyancyComponent`로 전환했다. 기존 배의 회수 입력/조종 소스는 변경하지 않았다.
- `BarrelScale=2`는 원본 메쉬의 절대 균일 배율이며 Class Defaults/인스턴스에서 조절한다. 메쉬 bounds로 폰툰 4개와 회수 구체를 맞추고 반경에 월드 스케일을 반영한다. UE 5.7의 폰툰 스케일 처리 차이 때문에 통은 부력 동기 경로를 사용한다. 기본 질량 20kg/FloatStrength=1이며 실제 수면 표현은 PIE 튜닝이 필요하다.
- 물리/중력/물 Overlap은 켜지만 모든 Block 응답은 꺼서 배를 밀지 않는다. 센서는 기존 WorldDynamic/QueryOnly를 유지한다. 회수 시 지급 전 소진 잠금에 이어 부력·물리도 멈춘다. 메쉬 단순 충돌 또는 물리 루트가 없으면 경고를 남기고 부력을 끈다.
- 다음은 **기존 통 BP Compile/Save와 부력 초기 설정**. BarrelMesh 루트/PickupSphere 자식/Buoyancy 1개/메쉬 Simple Collision을 확인하고 Class Defaults에서 BarrelScale=2/Mass=20/FloatStrength=1/PontoonHeightOffset=0으로 시작한다. 폰툰과 계수는 자동 계산한다. 크기는 Transform Scale이 아닌 Barrel Scale로 조절한다. 기존 SceneRoot/VisualRoot는 호환용 자식이며 메쉬 조절용이 아니다. 이전 BP 계층이 남을 때만 새 상속 BP로 비교한다.
- 정적 검토·독립 리뷰 완료. AI 빌드/UHT/PIE는 수행하지 않았다. 사용자에게 확인된 것은 이전 통의 수면 배치와 문제 보고이며, 새 부력/회수 성공은 미확인이다. 절차 생성·랜덤 내용물·영구 소진 저장은 여전히 미구현. 상세: [Items 작업 노트](Private/Items/_WorkLog.md).

---

## 이전 구현 — 2026-10-10 해상 통 단일 회수 코드 완료, 사용자 빌드·배치 대기

- 사용자 생성/체크아웃 후 `FloatingBarrel.h/.cpp`와 `PlayerShipPawn.h/.cpp`를 수정했다. 비충돌 통, 수면 높이 추종/흔들림, 배 범위 내 명시적 회수, AddItem 전 중복 잠금, 회수 우선/대상 없음 하선을 연결했다. 기존 인벤토리·하선 구현을 재사용한다.
- UI용 `OnBarrelTargetChanged`와 조회 함수를 공개했지만 WBP 연결·메쉬 지정·레벨 배치는 사용자 작업이다. 다음은 전체 Development Editor 빌드/재시작 → FloatingBarrel 상속 BP 생성/SM_Barrel_1 지정 → 배 BarrelPickupArea 조정 → 회수 시험이다.
- AI는 정적 검토만 수행했다. 빌드/UHT/PIE 결과는 없고, 절차 생성·구역 활성화·통 소진 ID 저장은 아직 구현하지 않았다. 수동 배치 통은 레벨 재시작 시 다시 생긴다. 아이템 자동 저장과 통 상태 저장을 구분한다.
- 상세: [Items 작업 노트](Private/Items/_WorkLog.md), [Ship 작업 노트](Private/Ship/_WorkLog.md). Items 작업 노트 신규 생성은 사용자가 명시적으로 허용했다.

---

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

## 이전 상태 — 2026-09-30 이어하기 / 항구 복귀와 캐릭터 배치 박스

- **현재 작업:** 플레이어는 초록 PlayerReturnBox + 자식 PlayerReturnDirection, 배는 청록 ShipReturnBox + 자식 ShipReturnDirection으로 복귀 위치/방향을 표시한다. 플레이어 박스만 선택해 End로 랜드스케이프에 붙이며 아래면 중앙이 발 기준이다. 배 박스 중심은 기존 선체 루트 위치다. 각 화살표의 월드 Yaw로 복귀 방향을 정한다. 박스를 옮기면 화살표도 따라가고 실제 복귀 좌표에 반영된다. 기존 ReturnPoint들은 위치 호환용 부모로 유지하되 렌더링을 숨긴다.
- **박스 설정:** 플레이어 Extent=(50,50,100)/상대 Z=100, 배 Extent=(500,200,200)/상대 원점. 배 박스는 자동 측정된 선체 크기가 아닌 조절 가능한 공간 가이드다. 두 박스는 NoCollision/겹침 이벤트 없음, 박스와 화살표 모두 게임 중 숨김. 실제 바닥/선체 검사 유지, 바닥 없음/시작 장애물 겹침/보행 불가를 각각 좌표 또는 충돌 대상 이름과 함께 알린다.
- **복원 순서:** LoadFromSlot에서 별도 PendingPortID와 보호 상태를 설정 → 다음 OpenLevel 완료 콜백에서 배/캐릭터·충돌 확인 후 이동 → 성공 시 보호 해제 → 항구 겹침 재검사 → 실제 항구 입항/상인 방문/자동 저장. 복귀 전 기본 Kingdom 위치가 저장을 덮지 않도록 PortArea, GI 저장/SetLastPort, 상인 초기 겹침 조회까지 보류한다.
- **실패:** 준비 지연은 0.1초마다 재시도, 10초 경과 후 검사에서 종료. 실패 시 기존 저장 보호를 유지하고 로그/ClientMessage/OnPortRestoreFinished 및 GetPortRestoreError로 원인을 전달한다. 실제 배포용 오류 위젯은 미연결. LastPortID=None은 기본 시작 위치, 새 게임 준비 성공은 복귀 보류/오류도 초기화한다.
- **이전 작업 후속 근거:** 사용자 9월 30일 로그에 [NewGame] Prepared, LV_MainMap/BP_StarizonGameMode 진입, Kingdom→Island1 입항이 있다. LV_World는 BP_LobbyGameMode다. 새 게임 함수 실행/맵 선택은 확인됐으나 전체 초기화·실패 경로 검증은 별도다. 이어하기의 기본 위치 문제는 데이터만 로드하고 월드 배치를 복원하지 않던 코드와 일치한다.
- **다음 사용자 작업:** 새 박스 컴포넌트 추가 후 에디터 종료 → Development Editor/Win64 전체 빌드 → 재실행. LV_MainMap의 대상 PortArea에서 PlayerReturnBox만 선택해 End로 지면에 붙인다. ShipReturnBox 중심은 기존 배 루트 높이로 맞추고 각 ReturnDirection 화살표로 방향 지정 → Return Points Configured 체크/레벨 저장 → 이어하기 재시험. 기존 Load From Slot 성공 Branch → LV_MainMap 흐름 유지, 추가 BP 노드 없음.
- **복귀 실행 근거:** 사용자 로그에서 Island1의 컨트롤러/설정 검사 오류 후 Kingdom의 바닥 검사 실패까지 확인했다. 배의 Auto Possess Player와 Auto Possess AI를 모두 Disabled로 안내했다. 실제 복귀 성공과 반복된 바닥 실패 원인은 미확인이다.
- **검증/범위:** 최신 박스/오류 세분화는 정적 검토만 완료, 사용자 전체 빌드/PIE 대기. 이번 후속은 기존 PortArea.h/.cpp와 문서 3개만 변경. 이전 복귀 구현은 소스 5개/문서 4개 변경 이력이다. 새 파일/에셋·직접 체크아웃·AI UHT/빌드/PIE 없음. Saved/Loaded/PortRestore 로그로 항구를 비교한다.
- **남음:** 지정 부두에서 조작/탑승·출항, 잘못된 지점의 저장 보호, 저장 실패 UI, 상인 재고/메인 목표 단계 저장. Q08 전체 완료가 아니다. 기존 저장이 이미 Kingdom이면 패치 후 Island1에 다시 입항·저장해서 재시험한다.
- 상세 배치/검증: [SystemManager/_WorkLog.md](Private/SystemManager/_WorkLog.md), 상인 가드: [NPC/_WorkLog.md](Private/NPC/_WorkLog.md), 인수인계 최신/15절: [AI_HANDOFF.md](AI_HANDOFF.md).

## 이전 상태 — 2026-09-30 시작 화면 / 새 게임 초기화

- **현재 작업:** 사용자가 상인 부족 안내를 확인하고 시작 화면·새 게임·저장/이어하기로 이동했다. 기존 제출 버튼 작업을 다시 만들지 않는다. 부족 안내 확인을 차감 없음·Accepted 유지·Sell·중복 제출 전체 통과로 확대하지 않는다.
- **C++ 반영:** UStarizonGameInstance에 BlueprintCallable bool PrepareNewGame(FString& FailReason) 추가. 필요한 서브시스템 확인 → 기존 StarizonAutoSave(0) 삭제 성공 확인 → 메모리 초기화. 저장 없음은 성공이고, 서브시스템 누락/삭제 실패는 false 및 Fail Reason, 메모리 유지다.
- **초기화 범위:** 인벤토리/골드·ActiveQuests 비움, 상인/전투 레벨 1·경험치 0, 날짜·하루 경과 시간 0, 메인 퀘스트 단계 0, LastPortID=None. 시작 자금/아이템은 미정이라 지급하지 않는다. 기존 ResetSaveData는 슬롯 삭제 전용으로 유지한다.
- **호출 계약:** 시작 화면 LV_World에서 Prepare New Game 성공 직후 LV_MainMap으로 OpenLevel. 이 API는 맵 이동이나 새 저장 파일 작성 자체를 하지 않는다. 상인 재고/방문·플레이어/함선은 새 월드의 기본 설정으로 생성되며 실제 배치·진입/조작은 사용자 확인 대상이다.
- **경로:** /Game/_Main/01_Level/LV_World=시작 화면, /Game/_Main/01_Level/LV_MainMap=플레이. DefaultEngine.ini의 GameDefaultMap=LV_World, GameInstanceClass=StarizonGameInstance를 재확인했다. GlobalDefaultGameMode는 이번에 바꾸지 않았다.
- **BP 화면 확인:** 설정 버튼은 Create WBP Settings.ReturnValue가 Set CallRef.Target 및 AddToViewport.Target, Self가 CallRef 값에 연결됨. 이후 메뉴 Self를 Collapsed. 이 배선은 확인했고 설정 닫기/복귀 실행은 미검증이다. 최신 전체 새 게임/이어하기 그래프·저장 상태는 아직 확인되지 않았다.
- **다음 시작점:** 사용자 에디터 종료 → Development Editor 전체 빌드 → 재시작. WBP_Lobby에서 Btn_NewGame → Prepare New Game(Target=Game Instance 변수) → Branch(Return Value), True → Open Level(LV_MainMap), False → Fail Reason 안내. 기존 NewGame의 OpenLevel 직접 실행선은 교체한다. 이어하기는 LoadFromSlot 성공일 때만 LV_MainMap을 연다.
- **메뉴 전용 GameMode:** BP_LobbyGameMode(GameModeBase, DefaultPawn=None)를 LV_World에만 적용하고 LobbyCamera를 ViewTarget으로 쓰는 안내까지 진행했다. 실제 에셋 생성·World Settings·카메라의 최종 설정은 미확인. LV_MainMap의 기존 게임모드/플레이어 설정을 유지한다.
- **검증/범위:** 소스 정적 검토만 수행, AI UHT/빌드/PIE 없음. 사용자 체크아웃한 기존 소스 2개 + 문서 3개 갱신. 저장 없음/같은 세션의 기존 진행 초기화/실패 시 상태 유지/게임 진입은 사용자 시험 대기. Q01·Q08 완료로 표시하지 않는다.
- 상세 구현·BP 연결·시험은 [SystemManager/_WorkLog.md](Private/SystemManager/_WorkLog.md), 전체 인계는 [AI_HANDOFF.md](AI_HANDOFF.md) 최상단과 15절을 따른다.

## 이전 상태 — 2026-09-25 명시적 제출로 완료 처리

- 사용자 요청으로 **재대화 자동 완료를 제거**했다. `RequestNewQuest_Implementation`은 기존 Accepted를 표시만 하고 반환한다. 도착·수락·재대화만으로 거래하지 않는다.
- `AMerchantNPC::SubmitAcceptedQuest(ExpectedQuestID, ExpectedVisitSerial, CompletedQuest, FailReason)` 추가. Blueprint Return Value=성공 bool, Completed Quest=완료 데이터, Fail Reason=실패 이유. 화면의 ID/방문과 실제 입항·GI Accepted를 검사하고 기존 GI 거래·경험치·저장 요청 및 상인 재고 갱신을 재사용한다.
- `CheckQuestExpiry`는 기존 명시적 호출 호환용으로 남았다. 신규 UI는 SubmitAcceptedQuest를 사용한다. GI.TryCompleteQuest 직접 호출은 상인 재고 처리를 우회한다.
- 사용자 9월 25일 그래프에서 SubmitButton 생성, OnClicked → SubmitAcceptedQuest, 성공 RefreshDialogue / 실패 RefreshDialogue 후 FailReason 표시를 확인했다. Completed 검사 실행선을 Proposed 경로에서 **빈 Quest 경로의 SubmitButton 숨김 뒤**로 옮겨 잘못된 퀘스트 없음 안내를 수정했다.
- **사용자 확인:** 같은 입항 중 완료 후 재대화 안내 유지. 후속 PIE 로그의 Fetch(테스트 상인01_926480, Visit=1) 제출에서 Wheat 17→0/gold 0→136 확인. 상인 재고는 거래 후 Wheat 20이며 거래 전 값은 미출력이다. 마지막 Wheat 추가는 사용자의 두 번째 Debug_AddItem이고 재제출 시험은 아니다.
- **추가 로그:** 모델 로딩 503 → 재시도 1회 → 템플릿 제안 생성 확인. 커서/입력 캡처 모드 전환은 기록됐지만 실제 이동·카메라 복귀나 디스크 저장·재실행 복원까지 검증한 것은 아니다. 디버그 물품 지급은 Q01 일반 플레이 확보 시험과 구분한다.
- **다음 시작점:** 새 Fetch의 요구량보다 1개 부족하게 준비해 실패 이유/Accepted 유지/차감 없음 확인 후 보충·성공 시험. 이어서 Sell 성공/부족, 상인 재고 전후 차이, 중복 제출·출항 후 제출·저장 복원 검증. 완료 안내와 제출 클릭 배선을 처음부터 다시 만들지 않는다.
- 새 API 노드와 배선은 화면 확인, 완료 후 재대화 문구는 사용자 실행 확인. 전체 빌드 절차/성공 로그는 제공되지 않았고 AI UHT/빌드·PIE는 없다. 원래의 자동 완료 설명은 아래 날짜의 과거 기록이다.
- 자세한 배선/검증: [Blueprint_WorkLog.md](Private/NPC/Blueprint_WorkLog.md) 최상단. 코드 변경: [NPC/_WorkLog.md](Private/NPC/_WorkLog.md). 전체 인계: [AI_HANDOFF.md](AI_HANDOFF.md).

## 이전 상태 — 2026-09-24 상인 퀘스트 Blueprint 연결과 세션 마무리

**다음 작업은 수락된 퀘스트 안내와 X 버튼이다. 사용자가 내일로 미뤘으므로 아직 구현 완료로 취급하지 않는다.**
오늘 세션의 상세 배선·증거·체크리스트는 [Private/NPC/Blueprint_WorkLog.md](Private/NPC/Blueprint_WorkLog.md), C++ 변경 이력은 [Private/NPC/_WorkLog.md](Private/NPC/_WorkLog.md), 전체 인수인계는 [AI_HANDOFF.md](AI_HANDOFF.md)를 읽는다.

| 항목 | 종료 시 상태 / 확인 근거 |
|---|---|
| 상인 제안 구조 | 현재 C++는 `HomePortID` 입항별 제안 캐시 + 명시적 `AcceptCurrentOffer` / `RejectCurrentOffer`. 응답 직후 자동 수락하는 옛 흐름은 대체됨 |
| 실제 위젯 | `BP_MerchantTestNPC.DialogueWidgetClass=WBP_QuestProposal1`. 작업 복사본 `/Game/_Main/05_Widget/UI/UIFinal/WBP_QuestProposal1`; 원본 UI 보존 |
| 위젯 표시·버튼 | 사용자 PIE에서 대화창과 예/아니오 표시 확인. 아니오는 Collapsed 설정을 찾아 수정한 뒤 표시됨 |
| 초기화 / 대사 갱신 | `OnDialogueWidgetCreated` 훅과 `GetCurrentQuest` BP 호출 코드 존재. Construct에서 MerchantRef 확인 → 이름 → OnOfferChanged 바인딩 → RefreshDialogue 배선 확인 |
| 수락·거절 | 사용자 로그에서 같은 Visit/QuestID로 Declined, Accepted 확인. 두 번째 수락 시도는 사용자의 의도적 테스트였고 stale/unavailable 경고로 차단됨 |
| 커서 / 닫기 | ShowMouseCursor + GameAndUI, CloseDialogue의 GameOnly + RemoveFromParent 배선 확인. 모든 닫기·재열기·카메라 복귀는 별도 PIE 대기 |
| 요구량 / 골드 | `UpdateQuestDetails(Quest: Quest Data)` 조달형 표시 노드와 RefreshDialogue 호출 배선 확인. 최종 화면 숫자 일치·처분형 표시·빈 상세 초기화는 미확인 |
| 이미 수락 안내 / X | `QuestState == Accepted` 분기, 예/아니오 숨김, CloseButton 추가는 안내만 했음. **다음 세션 작업** |
| LLM 최초 요청 | 모델 Loading model / 503 → 재시도 소진 → 템플릿, 재입항 Visit=2에서는 LLM 응답 확인. 모델 준비 대기 자체는 미구현 |
| 검증 경계 | 위젯은 사용자 제공 그래프/화면/로그를 검토. AI 빌드·UHT·PIE 미실시. save requested는 저장 요청이며 디스크 저장·재시작 복원 확인이 아님 |

### 다음 시작점 — 이 순서로 재개

1. `WBP_QuestProposal1` Designer에 항상 보이는 `CloseButton`(X)을 만들고 `OnClicked → CloseDialogue`. GameAndUI 포커스도 CloseButton으로 변경.
2. `RefreshDialogue`의 `UpdateQuestDetails` 다음에 `Break Quest Data.Quest State == 수락됨,잠금(Accepted)` 분기. True는 `퀘스트가 이미 수락되었습니다.` + 예/아니오 Collapsed, False는 기존 대사 + 예/아니오 Visible. 상세는 양쪽에서 유지.
3. 마지막 화면의 `UpdateQuestDetails.Quest` 선 원점(`GetCurrentQuest.ReturnValue`), TotalGold=0 초기화, ForEach.Completed 이후 출력, 처분형 Format Text, Quest ID=None에서 상세 지우기 확인.
4. Event Destruct의 동일 HandleOfferChanged 구독 해제 확인. 수락 후 재대화 테스트는 아직 완료 조건을 채우지 않은 퀘스트로 진행(현재 재대화 경로에는 거래 완료 검사도 있음).
5. 사용자 Compile/Save/PIE: Ready 로그와 상세 일치, 수락 진행 중 UI, X 닫기·조작 복귀, 거절 후 같은 제안 확인. 이전 8월 거래 검증을 이번 UI 완료 근거로 사용하지 않는다.

### 현재 작업 규칙

- Blueprint는 노드가 속한 에셋/함수와 핀을 구체적으로 설명하고 사용자 스크린샷으로 확인한다. 화면 밖 배선·저장 상태·전체 런타임을 추정하지 않는다.
- 읽기 전용 파일을 직접 해제/체크아웃하지 않는다. 기존 문서 세 개가 쓰기 가능함을 확인하고 갱신했다.
- 새 파일·에셋은 사용자가 만드는 기존 관행을 유지한다. **이번 Blueprint_WorkLog.md는 사용자가 접두사를 지정해 생성을 명시적으로 요청한 문서이며 해당 요청 범위로 생성했다.** 일반적인 게임 파일/에셋 생성 권한으로 확대하지 않는다.
- 이번 마무리는 Markdown 문서 네 개만 작성/갱신한다. C++와 에셋은 변경하지 않고, Unreal 빌드·PIE는 사용자가 수행한다.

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

## 프로젝트 개요

- **게임**: Starizon Light — PC 싱글플레이어 해상 무역 RPG (대항해시대 계열)
- **엔진**: UE 5.7 / **모듈명**: `GameCapstone` / API 매크로: `GAMECAPSTONE_API`
- **프로젝트 경로**: `D:\UnrealProject\GameCapstone`
- **소스 컨트롤**: Perforce (P4V). 코드 열람용 공개 저장소 `github.com/AL13aris/StarizonLight`도 있음 — Perforce 원본에서 `Source/`·`Config`·`.uproject`만 복사한 소스 전용 사본(`Content/`는 구매 에셋 문제로 제외, 빌드 불가). 미사용 템플릿/대체된 코드 정리해 약 3,000줄·20개 클래스만 유지
- **핵심 차별점**: 로컬 LLM(llama.cpp) 기반 동적 NPC 퀘스트 생성 — **논문 검증 목적**: "LLM으로 실시간 퀘스트 생성이 가능한가"가 핵심 연구 질문. → **2026-08-29 기준: 실시간 생성 → 수락 → 완료 → 보상 → 상인 재고 반영 → 자연 종료까지 전 경로 인게임 검증 완료** (6.3·6.4·6.5). 남은 건 함선/AI/UI. 최종 완성 조건에 "플랫폼(스팀) 승인"이 포함되어 있으나, 스팀은 첫 등록 시 앱 수수료 납부 후 최소 30일 규정이 있어 남은 기간 내 실제 라이브는 물리적으로 불가능 — 지도교수 확인 필요한 사안
- **기간**: 2개월(8주) 캡스톤, **마감 2026-11-09** (2026-11-05 기준 약 4일 남음)

## 팀 구성 및 역할

| 팀원 | 역할 |
|---|---|
| **김준희** (사용자) | 팀장/주 프로그래머 — 시스템 매니저, 플레이어, LLM 연동, NPC, 함선, 통합 |
| 서민규 | UE 입문, 함선 이동/물리(초기 버전), 섬 레벨 디자인 |
| 최민승 | UI/UX (WBP 위젯 전반) |
| 김하선 | 교역 데이터(FTradeGoodData), NPC 성격 태그, 메인 퀘스트 대사 JSON, QA |
| 손정제 | 보조 작업 (critical path 제외) |

---

## 사용자와의 작업 방식 (중요)

**기본은 힌트 기반 학습 방식.** 사용자가 직접 요청한 방식이며, 기본값으로 지킬 것.

- ❌ 완성된 함수 바디를 그대로 제공하지 않는다 (기본값)
- ✅ "이 함수가 뭘 해야 하는지"(의도/순서/주의점)와 필요한 API 이름 정도의 힌트만 제공
- ✅ 사용자가 작성한 코드를 보여주면 **틀린 부분만 짚어주고**, 정답을 다시 써주지 않는다
- ✅ 사용자가 "답을 알려줘"라고 명시적으로 요청하면 그때는 제공
- **실측 경향**: 시간 압박이 큰 작업(물리 튜닝, 버그 디버깅 등)에서는 사용자가 힌트 단계를 건너뛰고 "바로 코드 줘"라고 명시적으로 요청하는 경우가 잦음 — 이런 요청은 즉시 따를 것. 기본값을 부정하는 게 아니라 상황별 예외.

**기타 소통 방식**
- 새 시스템은 항상 "기획서 스펙 확인 → 헤더 작성 → cpp 구현 → 빌드 → 실전 검증" 순서로 진행
- 결정이 필요한 지점에서는 선택지를 제시하고 사용자가 고르게 한다
- 개발일지는 세션 종료 시 사용자가 요청하면 작성 (영문 파일명 하나만 생성 — 한글 파일명 중복 생성 금지)
- **기획서 표에 함수가 명시돼 있어도 실제 구현 여부는 반드시 코드로 재확인할 것** (아래 CalculateReward() 사례 참고 — 표에는 있었지만 실제로는 호출하는 곳이 어디에도 없었음)

---

## 완료된 작업

### 6.7 시스템 매니저 ✅ (완료·검증)
- `StarizonTypes.h` — `FItemSlot`(ItemID/Quantity/bIsTradeGood), `FQuestData`(RewardItems 포함), `EQuestType`(Sell/Fetch), `EQuestState`(None/Proposed/Accepted/Completed/Expired), `FMerchantInventory`, `FDialogueLine`
- `UInventorySubsystem` — AddItem/RemoveItem/GetItemCount/GetTradeGoods/GetAllItems/SetAllItems, `OnInventoryChanged` 델리게이트
- `UStarizonGameInstance` — 레벨/경험치(임계치 100×레벨), `SetLastPort()`(자동저장 트리거), 세이브/로드, `GetActiveQuests()`, `AcceptQuest()`, `HasAcceptedQuestFrom()`
- `UWorldTimeSubsystem` — 1초=N분 배속, `OnGameDayChanged` 델리게이트
- `USaveGameStarizon` — 인벤토리/퀘스트/레벨/항구/날짜 직렬화

**중요 설계 결정**: 골드는 별도 변수가 아니라 `FItemSlot{ItemID:"gold", bIsTradeGood:false}`로 관리. 인벤토리는 `UInventorySubsystem`이 단일 진실 공급원(컴포넌트 아님).

### 6.1 플레이어 ✅ (완료·검증)
- `IInteractable` 인터페이스 — `OnInteract(AActor* InstigatorActor)` ※ 파라미터명이 `Instigator`면 `AActor` 멤버와 충돌(C4458)
- `APlayerCharacter` — 콜리전 오버랩 기반 상호작용(라인트레이스 아님), Enhanced Input
  - `InteractionDetector`: `SetSphereRadius(150.f)`, `SetCollisionProfileName("OverlapAllDynamic")` 필수
  - `Move`/`Look`은 `ETriggerEvent::Triggered`, `Interact`/`Jump`는 `Started`/`Completed`
  - `Move`→`DoMove`, `Look`→`DoLook` 분리 패턴 (UI 등 다른 입력 경로 대비)
  - `DoLook`에서 `AddControllerPitchInput(-Pitch)` — 상하 반전 적용됨
  - 기존 Input 에셋: `IA_Interact`, `IA_Jump`, `IA_Look`, `IA_Move`, `IMC_Player` — 함선 쪽에서 `IA_Look`/`IA_Interact` 재사용함(아래 6.2 참고)
  - `SetupPlayerInputComponent()`에서 `AddMappingContext(DefaultMappingContext)` 직접 호출 — **`Possess()`될 때마다 자동 재실행되므로, 배 하선 후 재탑승해도 `IMC_Player` 재적용을 별도 코드로 안 챙겨도 됨**

### 6.5 LLM 연동 ✅ (완료·검증, 재시도/폴백 로직 추가 완료)
- `ULlamaServerLauncherSubsystem` — llama-server 자동 실행/종료, GPU 자동 감지, `ULLMConfigData`(DA_LLMConfig) 에셋에서 ModelPath/GPULayers 읽음
- `ULlamaClientSubsystem` — 엔드포인트 `http://localhost:8080/v1/chat/completions`

**핵심 설계 (3주차 검증 후 개정)**
- `DecideQuestParameters()`가 **코드로** quest_type/target_item_id/target_amount를 먼저 확정 (MaxStock 대비 비율: 25% 미만→Fetch, 75% 이상→Sell, 중간 구간은 중앙값에서 가장 먼 아이템 선택)
- **LLM은 `quest_text`(대사)만 생성** — 판단과 표현을 분리해 필드 간 논리 모순을 원천 차단
- GBNF에 quest_type/target 등을 **고정 리터럴로 박아넣음**

**[신규] 재시도/폴백 로직** (기획서상 "설계는 있었으나 구현 안 됨" 상태였다가 이번에 구현)
- `RequestQuest()` → `SendQuestRequest(..., AttemptNumber=0, ...)` 호출로 변경
- `OnHttpResponseReceived()`의 모든 실패 지점(HTTP 실패, JSON 파싱 실패, `choices`/`message.content`/`quest_text` 필드 없음)이 공통 `HandleFailure` 람다로 처리됨
  - `AttemptNumber < MaxRetryAttempts`(=1)면 `SendQuestRequest()`로 재시도
  - 재시도까지 소진되면 `BuildFallbackQuest()`가 하드코딩된 한국어 템플릿 문장으로 `FQuestData`를 만들어 `OnComplete(true, ...)` 반환 — 즉 플레이어 입장에선 항상 정상적인 퀘스트로 보임
  - `AMerchantNPC` 쪽 콜백 코드는 전혀 안 건드려도 됨 (`bSuccess`가 이제 "재고 안정 상태"일 때만 false)
- ~~[TODO] 폴백 템플릿 아이템 표시명 내부 ID 노출~~ → **해결됨 (2026-08-29)**: `BuildFallbackQuest()`/`BuildRequestPayload()`가 `UStarizonGameInstance::GetItemDisplayName()`(FTradeGoodData의 한글 `DisplayName`) 사용. DataTable 로드 실패 시에만 ID 문자열 폴백.

**[신규] FTradeGoodData 연동 (2026-08-29)** — 아래 6.4 참고
- `CalculateReward()` — `static` 해제, `UStarizonGameInstance::GetItemBasePrice()`(FTradeGoodData) 조회. **이중 용도**: Fetch=플레이어가 받을 보상, Sell=플레이어가 낼 구매대금. 데이터 없으면 단가 10.
- `RequestQuest()`/`DecideQuestParameters()` — `MaxStockLookup` 파라미터 제거, 내부에서 `GI->GetItemMaxStock()` 조회 (데이터 없으면 50)
- `ULlamaClientSubsystem`(UGameInstanceSubsystem)에는 `GetGameInstance<T>()` 템플릿 없음 → `Cast<UStarizonGameInstance>(GetGameInstance())`

**시행착오 기록 (재발 방지)**
- `/completion`(raw) → `/v1/chat/completions`(chat) 전환이 대사 품질 문제의 근본 해결책이었음. instruction-tuned 모델은 chat 모드에서만 지시를 따름
- GBNF의 반복 규칙(`+`, `*`)은 반드시 상한 필요 — 없으면 숫자/문자 폭주
- 현재 GBNF: `string ::= "\"" [가-힣ㄱ-ㅎㅏ-ㅣ,.!?~· ]{10,120} "\""`, `ws ::= [ \t\n]{0,3}` — quest_type/target은 고정 리터럴
  - ⚠️ 초기엔 `[ㄱ-힣a-zA-Z...]`였는데 모델이 라틴 쓰레기(`"떨어졌awaedwaf..."`)를 뱉었음. `a-zA-Z` 제거. 또 `ㄱ-힣`(U+3131~U+D7A3)은 중간에 CJK 한자 블록 포함 → `가-힣`(U+AC00~)으로 좁혀 한자도 차단
- `repeat_penalty: 1.3` 적용
- 프롬프트를 너무 축약하면 모델이 맥락을 못 잡고 영어/헛소리 생성 → 충분한 맥락 유지 필요
- 모델: `gemma-4-12B-it-QAT-Q4_0.gguf` (E2B → 12B QAT로 교체, 응답 700~1300ms)

### 6.4 교역 데이터 (FTradeGoodData) 🟡 (코드·기본 데이터 연동·검증 완료, 데이터 검수·확장 남음)
원래 김하선 담당·미완 상태였으나 2026-08-29에 코드 연동. 상세: `Private/SystemManager/_WorkLog.md`, `Private/LLM/_WorkLog.md`.
- `FTradeGoodData : FTableRowBase` — `Public/Player/StarizonTypes.h`에 정의 (`#include "Engine/DataTable.h"`). 컬럼: `DisplayName`(한글), `Category`, `BaseProduction`, `MaxStock`, `BasePrice`. **행 Name = ItemID** (파스칼케이스 영문: `Wheat`, `Cloth`, `GoldBar`... — 화폐 `"gold"`와 구분)
- `DT_TradeGoods` DataTable — `Content/_Main/06_Data/DT_TradeGoods` (42행). `UStarizonGameInstance::Init()`에서 `LoadObject`로 로드 (경로 상수 `TradeGoodTablePath`, 다르면 여기 수정). **에셋 없어도 코드는 기본값(MaxStock 50 / BasePrice 10)으로 동작.**
- `UStarizonGameInstance` 조회 API: `FindTradeGood(FName)`, `GetItemMaxStock`, `GetItemBasePrice`, `GetItemDisplayName`, `GetTradeLookupMaps(OutBaseProd, OutMax)`
- 소비처: `AMerchantNPC`(재고 상한·리필·퀘스트 판단), `ULlamaClientSubsystem`(MaxStock 비율 판단·`CalculateReward` 단가·폴백/프롬프트 한글명)
- **남은 것**: 원본 엑셀(`FTradeGoodData v4.0.xlsx`)의 `Weight`(kg, 화물 적재량용) 컬럼 미반영, `Categories`·`Merchant`(상인 유형별 취급 카테고리·성격) 시트 미연동. 데이터 값 밸런스 검수는 김하선.

### 6.3 NPC/상인 — 2026-09-24 현재, UI 후속 작업 남음
- `ABaseNPC` — `ACharacter` + `IInteractable`, `OnInteract_Implementation()`(virtual), `ZoomToNPC()`
  - `ZoomToNPC()`는 카메라 이동이 아니라 **대화 UI 위젯을 띄우는 방식**으로 결정 (구현 비용 절감)
  - `CreateWidget(PC, DialogueWidgetClass)` → `OnDialogueWidgetCreated` BP 초기화 이벤트 → `AddToViewport`. `ActiveDialogueWidget`으로 같은 NPC의 중복 표시를 막고 EndPlay에서 정리. 테스트 상인에 `WBP_QuestProposal1` 할당 및 표시 확인.
- `IQuestGiver` 인터페이스 — `GetCurrentQuest()`, `RequestNewQuest()`
- `AMerchantNPC` — `ABaseNPC` + `IQuestGiver`, `MerchantID`(FName), `PersonalityTag`(**FString**), `Inventory`(FMerchantInventory)
  - `GetInventorySnapshot()` — TMap → TArray<FItemSlot> 변환
  - `HomePortID` 항구의 입항마다 `PrepareVisitOffer()`로 제안 준비 → 응답을 `CachedOffer`에 보관. 요청·방문 번호와 현재 입항 여부로 이전 응답을 차단한다. 수락은 UI가 화면의 QuestID/VisitSerial로 `AcceptCurrentOffer()`를 호출할 때만 수행.
  - `RequestNewQuest_Implementation()` — 이미 수락한 퀘스트가 있으면 `CheckQuestExpiry()`로 완료 검사, 없으면 방문 캐시 준비/재사용. `GetCurrentQuest()`는 GI Accepted를 우선 반환하고 그 외 현재 방문의 Ready/Declined 제안을 반환한다.
  - `RejectCurrentOffer()`는 같은 방문의 제안을 보존한다. `OnOfferChanged`는 위젯 갱신에 사용하며 UI 조회용으로 RequestNewQuest를 추가 호출하지 않는다. 상세 BP는 `Private/NPC/Blueprint_WorkLog.md` 참고.
  - `OnInteract_Implementation()` — `Super::` 호출 후 `IQuestGiver::Execute_RequestNewQuest(this)`
- `AMainQuestNPC` — `ABaseNPC` 상속(IQuestGiver 미구현), `ScriptedLines`, `CurrentLineIndex`, `LoadDialogueFromJson()`, `PlayDialogueSequence()`
- `UMainQuestManager` (GameInstanceSubsystem) — `ChapterSequence`(TArray<FString>), `CurrentStageIndex`, `AdvanceToNextStage()`, `GetCurrentStagePath()`
  - `Initialize()`에서 챕터 순서 하드코딩 (서브시스템은 블루프린트 자식을 못 만들어서)

**✅ 퀘스트 완료/보상 파이프라인 — 구현·인게임 검증 완료 (2026-08-29)**
기획서(6.5 표)에 설계만 있고 코드가 통째로 빠져있던 부분을 구현함. 상세는 `Private/NPC/_WorkLog.md`, `Private/SystemManager/_WorkLog.md`.

- `UStarizonGameInstance::TryCompleteQuest(FName MerchantID, FQuestData& OutCompletedQuest, FString& OutFailReason)` (신규) — 해당 상인의 `Accepted` 퀘스트를 인벤토리와 대조 → 조건 충족 시 처리 → `State=Completed` → `ActiveQuests`에서 제거 → `SaveToSlot()`
- `AMerchantNPC::CheckQuestExpiry()` (신규, 기획서 이름 유지) — `RequestNewQuest_Implementation()` 흐름에서 이미 수락한 퀘스트가 있으면 `TryCompleteQuest()` 호출. 완료 후 상인 `ItemStock` 갱신.
- **Fetch/Sell 대칭 모델** (사용자 결정):
  - **Fetch(조달)** = 플레이어가 상인에게 **판매**. 완료조건: `TargetItemID`를 `TargetAmount` 보유. → 물건 차감 + 골드 지급, 상인 재고 `+= TargetAmount`
  - **Sell(처분)** = 상인이 플레이어에게 **판매** (플레이어가 구매). 완료조건: **골드** `가격` 보유. → 골드 차감 + 물건 지급, 상인 재고 `-= TargetAmount`
  - 가격/보상 = `CalculateReward()` = `TargetAmount × BasePrice(FTradeGoodData) × DifficultyMultiplier(현재 1.0)`
- `AMerchantNPC` 재고 리필 — `BeginPlay()`에서 `UWorldTimeSubsystem::OnGameDayChanged` 구독 → `HandleGameDayChanged()`가 매일 `FMerchantInventory::RefillOnArrival()` (FTradeGoodData의 BaseProduction/MaxStock 사용). `EndPlay()`에서 구독 해제.
- **현재 중복/오래된 응답 가드(2026-09-24)** — 방문 캐시·OfferState, RequestSerial/VisitSerial, 약한 상인 참조를 사용한다. 수락 때 화면의 ID/방문 번호와 GI 수락 이력을 검사한다. 이전 `bQuestRequestInProgress` 단독 가드 설명은 과거 구현이다.
- 완료 시 `AddMerchantExp(TargetAmount)` (임시 공식, 기획서 3.3 확정 후 교체)

**인게임 검증 완료**: 수락→완료→보상→상인 재고 반영→리필→(재고 균형되면)퀘스트 자연 종료까지 Wheat/Cloth로 반복 확인. Sell 골드 부족 실패 케이스, DataTable BasePrice/MaxStock/한글명 조회 전부 정상. llama-server(gemma-4-12B) 실사용.

### 6.2 함선 전투 — 2026-09-16 현재

**구조**: AShipBase는 선체/부력/추진/조향/닻/전투 공통, APlayerShipPawn은 카메라/입력/탑승·하차/조준 면. HullMesh=StaticMesh 루트, SailMesh=SK_Mast, 자식 SK_Sail1~4와 SK_Flag. 구매 에셋 ShipSloopVol2, 마스트 소켓 "32" 유지.

**추진·안정화**
- 돛 입력은 Started 탭당 0.25 전개율 증감, CurrentSailPower는 보간. 수평(Yaw) 방향 힘은 바람 정렬도·Strength·전개율·ForceMax를 반영.
- ForceLocation = HullMesh->GetCenterOfMass() + GetActorRotation().RotateVector(FVector(0,0,ForceApplyOffsetZ)). AddForceAtLocation 유지. 사용자 BP 오프셋 0, 앞 들림은 개선 확인.
- 기존 복원 토크+MaxTiltAngle 클램프 유지. 복원 토크의 축·부호 점검 필요성은 논의했으나 수정하지 않음. 무게중심 자체나 부력 파라미터를 AI가 변경하지 않음.

**돛 애니메이션 — 사용자 완료 확인**
- GetCurrentSailPower(): BlueprintPure, 보간된 전개율 0~1 조회.
- 1번 ABP EventGraph: Update Animation → Cast To ShipBase(Try Get Pawn Owner) → Set UP_Sail_1. 값=1-GetCurrentSailPower().
- 1번 AnimGraph: WIND-SAIL1이 Wind(A)/NoWind(B) 블렌드, UP_Sail_1이 그 결과(A)/AS_UP2_Sail_1_Anim(B) 블렌드. 기존 Modify Bone 유지.
- BP_PlayerShipPawn의 SK_Sail1~4 각각 Use Animation Blueprint + 대응 ABP_Sail_1~4. 부모 SailMesh(SK_Mast)에 돛 ABP를 할당하지 않는다.
- 1번 "잘 접히고 잘 된다", 나머지 적용 후 "되었어" 사용자 확인. 2~4 내부 변수명/배선 세부 및 에셋 값은 직접 검사하지 않았음. WIND 값의 실제 바람 연동을 새로 구현한 것은 아님.

**함포·조준 면**
- SpawnVolley: CannonMuzzleOffsets 각 위치에서 발사, GetVolleySpreadHalfAngle의 명중률을 VRandCone 편향으로 사용. 편향은 상하도 포함. 명중률 현재 임시식 95-0.15×거리(m), 하한15. 포탄끼리 충돌 무시.
- GetVolleySpreadHalfAngle 거리 trace에서도 ACannonballProjectile을 제외하여 발사한 포탄 때문에 폭이 바뀌는 경로 보완.
- 기존 PredictProjectilePath 디버그 구체에서 UProceduralMeshComponent로 교체. 7개 수평 탄도×97점, 옅은 내부 면과 밝은 경계 스트립. CDO 속도/중력/MaxSpeed/수명/캡슐 아닌 구체 충돌 설정을 읽어 근사 적분.
- 계산은 월드 좌표, 최종 메시 정점은 선체 로컬 좌표. 예측 20Hz, 표시는 매 프레임 지수 보간. 선체 강체 이동은 attachment로 즉시 반영. 조준 해제/UnPossessed에서 숨기고 캐시 초기화.
- 머티리얼: /Game/_Main/02_Blueprints/Ship/Player/Material/M_CannonAimTrajectory. 사용자 생성. Vertex Color RGB→Emissive, A→Opacity Override, Surface/TranslucentGreyTransmittance/Unlit/Two Sided 설정 안내 및 사용자 완료 보고. 초기 FillOpacity=.10, EdgeOpacity=.65, EdgeWidth=18cm.
- 수면 조회 성공 시 수면+포탄 반경에서 표시 종료(파도 변위 미포함). 실제 포탄 수면 충돌을 새로 구현한 것은 아님. Shipping에서 DrawDebug 의존은 제거됐지만 패키징 검증 전. UAimTrajectoryWidget은 미사용 파일로 잔존.
- 사용자 표시 확인, 떨림은 일부 감소 보고 후 선체 로컬 보간 보완. 최종 떨림/정확도/성능 확인 미완료. Yaw-only 발사/카메라 변경은 제안만, 적용 안 함.

**탑승·갑판 하차 — 사용자 정상 확인**
- PlayerCharacter::Interact에서 감지 구체의 현재 overlapping actors를 재확인. 유효한 기존 대상 우선, 없으면 인터페이스 구현 액터 중 가장 가까운 피벗 선택. EndOverlap 때 다른 컴포넌트와 여전히 겹치면 대상 유지.
- BoardShip은 탑승 전 발 위치를 선체 로컬에 저장, CharacterMovement 정지/DisableMovement, base 해제, 숨김·충돌/Tick off 후 Possess.
- ExitShip은 저장한 상대 발 위치 또는 DisembarkPoint에서 실제 플레이어 캡슐 sweep으로 자신 선체의 걸을 수 있는 바닥 및 여유 공간 확인. 실패 시 조종 상태 유지+메시지. 성공 시 hit center+2.5cm, Walking/base/시선 복원.
- bUseCustomDisembarkPoint 기본 false. true면 BP 화살표의 원점을 갑판 발 위치에 배치. 갑판 충돌이 없거나 별도 child actor 갑판이면 거부될 수 있음.
- [ShipInteract]/[ShipBoard] 임시 로그 남아 있음. 동일 성공 로그 반복은 사용자 수동 반복 테스트였음. 즉시 자동 하차 수정/입력 매핑 변경은 하지 않음.

**닻·입력·빌드**
- 기존 FTimeline AnchorChainRoot 이동, 커브 바인딩/수동 Tick 유지. IA_Turn의 Completed 리셋 유지.
- Build.cs PrivateDependency: ProceduralMeshComponent 추가. Water 유지. 설치 엔진 플러그인 기본 활성 확인; .uproject 수정 없음.
- 빌드는 사용자 담당. 이번 마무리에서는 문서만 갱신. 세부 시행착오는 Private/Ship/_WorkLog.md 참고.

---

## 진행 중 / 남은 작업 (과거 우선순위 — 최신은 최상단 2026-11-05 절의 "남은 우선순위(11-09 마감 기준)"를 따름)

> ~~1순위 퀘스트 완료/보상 파이프라인~~ → **2026-08-29 완료·검증** (6.3 참고). ~~6.4 FTradeGoodData~~ → **코드 연동·검증 완료** (6.4 참고). ~~1순위 함선 에디터 조립/물리/좌우 함포/조준 궤적~~ → **2026-09-13 완료·검증** (6.2 참고).

### 1순위 — 함선 마무리 (남은 자잘한 것)
- `UCombatComponent::CalculateHitChance` 공식 계수 재조정 (임시로 `95 - 0.15×Distance`, 바닥 15%로 고쳐뒀으나 김하선/기획 3.x 수치 확정 필요)
- 레거시 `Public/ShipPawn.h` + `Private/ShipPawn.cpp` 삭제 (서민규 확인 후, `AShipBase`로 완전 대체됨)
- 조준 면은 ProceduralMeshComponent로 교체됨. 남은 것은 최종 떨림·수면 끝점·성능·Shipping 패키징 검증(최신 6.2 참고)

### 2순위 — 적 AI 함선 (기획서에 없는 영역, 최소 버전) — 2026-11-05 1~4단계 코드 작성, 최상단 절 참고
`AShipBase` 상속. 최소 상태 흐름(순찰→발견→추격→사격)부터 설계 필요. 명중률(`CalculateHitChance`) → 실제 탄퍼짐 반경 변환 로직도 이 시점에 같이 반영

### 3순위 — UI 연동
2026-09-24 현재 상인 위젯 `WBP_QuestProposal1`은 연결 진행 중이다. 이번 사용자가 지정한 다음 작업은 수락 상태 안내·X 버튼이며 상세는 최상단과 Blueprint_WorkLog를 우선한다. 다른 위젯(`WBP_MainDialogue`, `WBP_InteractPrompt`, `WBP_QuestSlot`, `WBP_QuestTracker`, `WBP_Trade`)의 연결 완료를 의미하지 않는다.
- 상인 위젯 수락/거절은 `AcceptCurrentOffer` / `RejectCurrentOffer`로 연결했고 사용자 로그 확인. GI `AcceptQuest()` 직접 호출 방식으로 되돌리지 않는다.
- 요구 수량·골드 상세의 최종 PIE, 처분형 표시, 빈 데이터 초기화, 구독 해제 확인 필요.
- 메인 퀘스트 대사 위젯과 완료/실패 안내 UI는 후속 작업. 상인 `OnOfferChanged`는 존재하지만 상태별 화면 처리는 미완료.
- **UI 연동 완료 후**: 디버그 코드 제거 — `APlayerCharacter::Debug_AddItem/PrintInventory/CompleteQuest/SkipDay` + 관찰용 `UE_LOG`들 (`UWorldTimeSubsystem::AdvanceDays`는 실기능이라 유지)

### 병행할 것
- 상인 제안 위젯은 실제 그래프를 보고 작업 중. 나머지 최민승 담당 위젯은 필요한 필드/함수 정보를 별도 확인.
- 김하선: FTradeGoodData 코드 연동 완료됨 → 데이터 값 밸런스 검수 + Weight/Categories/Merchant 시트 활용 방안 논의
- Steamworks 등록/앱 수수료 납부는 **오늘 중 처리 권장** — 개발 시간과 무관하게 늦출수록 30일 대기 시작만 늦어짐 (실제 라이브 여부와 별개로, 최소한 이 절차는 지금 시작해도 손해 없음)

### 작은 후속 (여유 될 때)
- `CalculateReward` `DifficultyMultiplier` 항상 1.0 — Fetch↔Sell 단가가 같아 한 상인 왕복 차익이 0. Sell을 싸게(<1.0) 하거나 항구 간 시세차 도입
- 시간 만료(`EQuestState::Expired`) 미구현 — `FQuestData::TimeLimit` 항상 0. 기획 확정 후
- `AMerchantNPC::HandleGameDayChanged` `DaysElapsed=1` 고정 — 세이브/로드로 여러 날 건너뛰면 catch-up 안 됨. `LastRefillDay` 추적
- `AddMerchantExp(TargetAmount)` 임시 공식 — 기획서 3.3 확정 후 교체

---

## 팀원에게 전달했거나 대기 중인 사항

- **서민규**: `AShipPawn`의 `AutoPossessPlayer = EAutoReceiveInput::Player0` 제거 요청 등 — 새 클래스(`AShipBase`/`APlayerShipPawn`)로 완전히 대체되면서 대부분 무의미해짐
- **김하선**: `FTradeGoodData v4.0.xlsx` 수령 → `DT_TradeGoods`로 임포트해 코드 연동 완료 (위 6.4). `GoldBar` ItemID·한글 `DisplayName`·`BaseProduction` 정수화 전부 반영됨. **남은 요청**: (1) 데이터 값 밸런스 검수 (2) `Weight`(kg) 활용처 미정 (3) `Categories`/`Merchant` 시트를 상인 스폰/성격 자동화에 쓸지 논의
- **최민승**: 상인 제안 위젯은 복사본 `WBP_QuestProposal1`에서 연결 진행 중. 다른 위젯의 필드/함수 정보는 별도 확인 필요.

---

## 남은 TODO (코드 내 `[TODO]` 주석과 연동)

**2026-08-29 해결됨** (기록만 남김): ~~`CheckQuestExpiry()` 없음~~ / ~~`CalculateReward()` 호출부 없음·고정단가~~ / ~~`BuildFallbackQuest()` 표시명 ID 노출~~ / ~~`MaxStockLookup` 빈 맵~~ / ~~`RefillOnArrival()` 재고 상한 미적용~~ — 전부 6.3·6.4에서 처리.

**남은 것:**
- `FQuestData::TimeLimit` — 항상 0, 기획 확정 후 `EQuestState::Expired` 처리 추가
- `CalculateReward` `DifficultyMultiplier` — 항상 1.0 (Fetch↔Sell 단가 동일)
- `AMerchantNPC::HandleGameDayChanged` — `DaysElapsed=1` 고정, 여러 날 catch-up 안 됨 (`LastRefillDay` 필요)
- `AddMerchantExp(TargetAmount)` — 임시 공식
- 퀘스트 완료/실패 UI 표시 미완료. 상인 `OnOfferChanged`는 존재하며 Completed 등의 화면 분기는 후속 작업.
- `APlayerCharacter::Debug_*` 4개 + 관찰 `UE_LOG` — UI 연동 후 제거
- `AMainQuestNPC` — JSON의 `on_complete` 필드(예: `"spawn_hub_island"`)를 아직 파싱/처리 안 함
- `WBP_QuestProposal1` — 수락 진행 중 안내·X 버튼·상세 표시 검증·구독 해제 확인. 테스트 상인의 DialogueWidgetClass는 할당/표시 확인했으며 메인 대사 위젯 연결은 별도.
- 함선 물리 튜닝값들(`ForceMax`, `TurnTorqueStrength`, `ForceApplyOffsetZ`, `SelfRightingStrength`, `MaxTiltAngle`, `SailStepSize`, `AimAdjustRange/Speed`) — 전부 EditDefaultsOnly라 블루프린트에서 조정 가능하나, 최종값 아직 확정 안 됨
- FTradeGoodData: `Weight` 컬럼 미반영, `Categories`/`Merchant` 시트 미연동 (6.4 참고)

---

## 자주 겪은 함정 (재발 방지)

1. **빌드 안 하고 PIE 실행** — 코드 수정 후 반드시 빌드. 안 하면 이전 컴파일 결과로 실행되어 "코드가 반영 안 된 것처럼" 보임
2. **`.cpp` 첫 include는 반드시 자기 헤더** — UE 규칙, 어기면 "Expected X.h to be first header included"
3. **헤더는 전방 선언, `.cpp`는 실제 include** — 포인터 선언만 하면 전방 선언으로 충분, 실제 함수 호출/객체 생성 시엔 include 필요. **단, `UPROPERTY`가 붙은 `UCLASS`/`TSubclassOf<T>` 타입은 예외** — UHT의 별도 리플렉션 시스템이 실제 클래스 정의를 요구해서, 아직 없는 클래스를 참조하려면 최소 스텁이라도 `UCLASS()`로 먼저 만들어야 함(`UHT001` 에러로 나타남)
4. **`BlueprintNativeEvent`** — 정의는 `_Implementation` 접미사, 호출은 `Execute_` 접두사. `.cpp`에 `_Implementation`을 아예 안 써도 됨(블루프린트 전용 구현일 때). **`BlueprintImplementableEvent`는 이것과 다른 매크로 — C++에 정의부를 작성하면 안 됨**(선언만 하면 UHT가 자동 생성, 정의를 또 쓰면 `LNK2005` 중복 정의)
5. **헤더/cpp 시그니처 불일치** — 에러가 엔진 템플릿 코드까지 광범위하게 번짐. 에러가 많을 땐 "가장 먼저 발생한 에러"부터 볼 것
6. **`if (조건);`** — 세미콜론 하나로 조건문 무력화, 컴파일 에러 없이 조용히 깨짐
7. **엔진 기본 멤버와 이름 충돌** — `AActor::Instigator`, `AActor::TakeDamage` 등. 새 함수/파라미터 명명 시 먼저 확인
8. **UE 클래스 마법사** — 이름에 `U`/`A` 접두사를 직접 입력하면 `UU~`가 됨. USTRUCT만 있는 파일은 콘텐츠 브라우저 C++ 트리에 안 보임(정상)
9. **`FTradeGoodData` 등 콘텐츠 파일** — 팀원이 만든 데이터는 항상 스키마/컬럼명 검증 후 사용
10. **Perforce `DefaultEngine.ini` 충돌** — `GameInstanceClass` 설정이 팀원 간 자주 충돌. 병합 도구가 두 값을 다 남기는 경우가 있으니 결과를 눈으로 검증할 것
11. **다중 상속 목록에서 인터페이스 하나 누락** — `#include`는 했는데 `public IXxx` 상속을 빠뜨리면, 그 인터페이스 함수에 붙인 `override`가 "재정의 대상 없음"으로 처리되며(`E1455`) 뒤쪽 코드 파싱까지 연쇄로 깨짐. override 에러가 뜨면 상속 목록부터 확인
12. **물리: 위치 오프셋을 힘 적용에 쓸 때 월드/로컬 좌표 구분** — `FVector(0,0,offset)`을 그대로 쓰면 월드 좌표계 기준이라 액터가 회전하면 어긋남. `GetActorRotation().RotateVector(...)`로 감싸야 로컬 기준이 됨. 이거 놓치면 회전할수록 힘 방향도 같이 어긋나며 자기강화 진동/회전이 생김
13. **물리 리팩토링 시 예전 코드 삭제 누락** — `AddForce()`를 `AddForceAtLocation()`으로 바꾸면서 예전 줄을 안 지우면 힘이 중복 적용됨. 겉보기엔 "설정값이 이상해서 그런가" 싶은 증상으로 나타나 원인 찾기 오래 걸림 — 물리 이상 증상 디버깅 시 실제로 적용되는 코드 줄 자체를 먼저 눈으로 재확인
14. **Enhanced Input: "누르는 동안 값 갱신" 패턴은 `Completed`도 반드시 바인딩** — `Triggered`만 바인딩하면 키를 놓았을 때 값을 0으로 되돌리는 이벤트가 안 불려서, 마지막 입력값이 영원히 유지됨 (조향이 무한정 계속되는 형태로 나타남)
15. **엔진 클래스의 정확한 include 경로/API는 실제 소스 확인이 확실함** — 기억으로 안내하면 틀릴 수 있음(`AWindDirectionalSource` 경로를 처음에 잘못 안내했던 사례). Go to Definition이나 실제 헤더 원문 확인 권장
16. **기획서 표에 명시된 함수라도 실제 호출 여부는 별도 검증** — `CalculateReward()`처럼 구현은 있어도 아무도 안 부르는 "죽은 함수"가 있을 수 있음. 특히 "완료됨"으로 표시된 챕터라도 전체 흐름(수락→완료→보상)이 다 이어지는지 끝까지 추적할 것
17. **큰/무거운 배의 다중 부력점(Pontoon) 튜닝은 시간 제한 걸고 접근** — 업계에서도 어려운 문제로 알려져 있어 파라미터 조정만으로 끝없이 파고들 위험이 큼. 일정 시도 후 안 잡히면 각도 제한+복원 토크 같은 코드 안전장치로 우회하는 게 실용적
18. **`UGameInstanceSubsystem`에는 `GetGameInstance<T>()` 템플릿이 없음** — `AActor`엔 있어서 헷갈림. 서브시스템에서는 `Cast<UMyGI>(GetGameInstance())` 써야 함
19. **GBNF 문자 범위는 유니코드 코드포인트 기준** — `[ㄱ-힣]`(U+3131~U+D7A3)은 중간에 CJK 한자 블록(U+4E00~U+9FFF)을 통째로 포함함. 한글 음절만 원하면 `[가-힣]`(U+AC00~). 프롬프트로 "영어 금지" 해도 문법이 `a-zA-Z`를 허용하면 모델이 라틴 쓰레기를 뱉음 — 문법 쪽을 조여야 함
20. **비동기 콜백 전 재진입 가드** — LLM/HTTP처럼 응답이 늦는 비동기 요청은, 응답 오기 전 같은 트리거가 또 들어오면 중복 처리됨(퀘스트 2개 수락 등). `bXxxInProgress` 플래그로 막고, 콜백 람다는 `TWeakObjectPtr`로 대상을 안전 캡처
21. **읽기 전용(Perforce) 에셋에 넣은 값은 저장 안 됨** — `.uasset`/`.umap`이 체크아웃 안 됐으면 디테일 패널에서 편집해도 Save가 조용히 실패해 다음 실행 때 사라짐. 런타임 로그에서 값이 비어 보이면 이걸 먼저 의심. 테스트값은 코드 기본값으로 두거나 DataTable로 옮기는 게 안전
22. **`DrawDebug*` 계열의 `LifeTime<=0`은 "한 프레임만"이 아님** — `bPersistent=false`일 때 `LifeTime`이 0 이하면 라인배처 기본 수명(1~2초)으로 폴백됨(`GetDebugLineLifeTime()` 참고). 매 틱 다시 그리는 디버그 드로우에 `-1.f`나 `0.f`를 쓰면 프레임마다 안 지워지고 겹겹이 쌓여 지저분하게 보임. `GetWorld()->GetDeltaSeconds()`처럼 명시적인 양수 값을 넘길 것. `UGameplayStatics::PredictProjectilePath()`의 `DrawDebugType`도 내부적으로 이 함수들을 쓰므로 동일한 함정이 있음 — 게다가 "선"이 아니라 **경로점마다 구체를 하나씩** 찍는 방식이라 매 틱 호출하면 순식간에 수천 개가 겹쳐 뭉친 그물처럼 보일 수 있음(2026-09-13, 조준 궤적 작업에서 실제로 겪음)
23. **`UUserWidget`은 엔진에서 `Abstract`로 지정돼 있어서 `CreateWidget<UUserWidget>(..., UUserWidget::StaticClass())`로 직접 생성 불가** — "Abstract, Deprecated or Replaced classes are not allowed..." 경고만 뜨고 위젯이 조용히 안 만들어짐(리턴값 nullptr). WBP 에셋 없이 코드로만 UMG를 구성하고 싶어도, 최소한 빈 서브클래스(`UCLASS() class UMyWidget : public UUserWidget { GENERATED_BODY() };`)는 하나 있어야 함(2026-09-13)
24. **에디터가 켜진 채로 Visual Studio/커맨드라인에서 빌드하면 hot-reload dll이 잠겨서 빌드가 조용히 실패함** — "Unable to delete hot-reload file: ...UnrealEditor-GameCapstone-000N.dll" 에러. 이 상태로 계속 테스트하면 최신 코드가 하나도 반영 안 된 예전 빌드를 붙잡고 디버깅하게 됨(2026-09-13, 여러 번 겪음) — 빌드 전 항상 `UnrealEditor.exe` 프로세스가 완전히 종료됐는지 확인
25. **헤더에 `UPROPERTY`/`UFUNCTION`/`UCLASS`를 추가·변경·삭제하면 Live Coding 불가** — `.cpp`만 고친 경우와 달리 반드시 에디터를 완전히 재시작(또는 풀 컴파일)해야 반영됨. Live Coding으로 시도하면 절반만 반영된 상태가 되어 "코드를 고쳤는데도 더 이상해짐" 같은 증상으로 나타남

---

## 파일 경로 규칙

```
Source/GameCapstone/Public|Private/
    Player/      — StarizonTypes.h(FTradeGoodData 포함), Interactable.h, PlayerCharacter, InventorySubsystem
    SystemManager/ — StarizonGameInstance, WorldTimeSubsystem, SaveGameStarizon, MainQuestManager
    LLM/         — LlamaClientSubsystem, LlamaServerLauncherSubsystem, LLMConfigData(Public 직속)
    NPC/         — BaseNPC, MerchantNPC, MainQuestNPC, QuestGiver
    Ship/        — Damageable, CombatComponent, ShipBase, PlayerShipPawn, CannonballProjectile, AimTrajectoryWidget(미사용; 현재 조준 면은 ProceduralMeshComponent, 6.2 참고)
```

**대사 JSON 위치**: `Content/_Main/02_Blueprints/NPC/Dialogue/*.json`
- 코드에서는 `FPaths::ProjectContentDir() + TEXT("_Main/02_Blueprints/NPC/Dialogue/") + FileName + TEXT(".json")`
- 챕터1 파일: `Chapter1_Opening`, `Chapter1_Event01~03`, `Chapter1_IntermediateStage`, `Chapter1_Ending`
- `Chapter1_Ending0`은 같은 장면의 화자 다른 버전(선원 시점) — 미사용이나 보관 중

**함선 관련 콘텐츠 위치**: `Content/_Main/02_Blueprints/Ship/Player/` — `BP_PlayerShipPawn`, `BP_Cannonball`, `Curve_AnchorLower`. Input 자산은 `Content/_Main/02_Blueprints/Ship/Player/ShipInput/`(추정, 실제 경로는 콘텐츠 브라우저에서 재확인)

**교역 데이터**: `Content/_Main/06_Data/DT_TradeGoods` (Row Struct `FTradeGoodData`, 42행). `UStarizonGameInstance::TradeGoodTablePath` 상수와 일치해야 함. 원본 CSV/엑셀은 김하선 관리.

**폴더별 작업 노트**: `Source/GameCapstone/Private/<영역>/_WorkLog.md` — 그 영역에서 뭘 했고 뭘 해야 하는지 인수인계 메모. 해당 영역 작업 시작 전에 읽고, 끝나면 갱신 (`folder-worklog` 스킬).

**Build.cs 필수 모듈**: `ProceduralMeshComponent`(PrivateDependency, 조준 면), `HTTP`, `Json`, `JsonUtilities`, `Water`(함선 부력용, 누락 시 `WATER_API` 미정의 에러)

**구매 에셋**: 함선은 `ShipSloopVol2` 사용 확정. 마스트 소켓명 `"32"`, 소켓/뼈대 이름은 항상 스켈레톤 에디터에서 실물 확인 후 코드에 반영할 것 (블루프린트 참고 자료 캡처와 실제 프로젝트 에셋이 다를 수 있음)
