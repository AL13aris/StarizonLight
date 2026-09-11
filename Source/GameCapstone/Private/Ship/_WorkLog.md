# Ship 폴더 작업 노트

> Claude가 이 폴더 작업을 이어서 하기 위한 메모. 사람이 읽어도 됨.
> 이 노트는 `Private/Ship/` + `Public/Ship/` (+ Public/Private 직속 `ShipPawn.*`) 전체를 커버함.
> 작업을 시작하기 전에 이 파일부터 읽고, 끝나면 갱신할 것.
> **전체 설계 상세는 `CLAUDE.md`의 "6.2 함선 전투" 섹션 참고** — 여기엔 요약 + 현황만.

## 파일 구성
- `ShipBase.cpp` / `Public/Ship/ShipBase.h` — **`AShipBase`** (`APawn` + `IDamageable`). 공통 함선: 메시/부력/전투/함포/닻/이동/바람. 적 AI 함선도 이 클래스를 상속할 예정.
- `PlayerShipPawn.cpp` / `Public/Ship/PlayerShipPawn.h` — **`APlayerShipPawn`** (`AShipBase` + `IInteractable`). 플레이어 전용: 카메라, 입력(`IMC_Ship`), 탑승/하선(Possess), 조준 오프셋, 카메라 줌.
- `CannonballProjectile.cpp` / `Public/Ship/CannonballProjectile.h` — `ACannonballProjectile`. 구체 콜리전 + 메시 + `UProjectileMovementComponent`. `OnHit`에서 `IDamageable` 확인 후 데미지.
- `CombatComponent.cpp` / `Public/Ship/CombatComponent.h` — `UCombatComponent`. `CurrentHealth`/`MaxHealth`(600), `ApplyDamage`, `CalculateHitChance(Distance)`, `GetAccuracyBonus(CombatLevel)`.
- `Damageable.cpp` / `Public/Ship/Damageable.h` — `IDamageable` 인터페이스 (`ApplyDamage(float)`, `OnDestroyed()`, 둘 다 `BlueprintNativeEvent`). cpp 비어 있음, 정상.
- `../../ShipPawn.cpp` / `../../Public/ShipPawn.h` — ★**레거시 `AShipPawn`** (Ship/ 폴더 아님, Public/Private 직속). 서민규 초기버전, "가짜 부력"(깊이 초과 시 `SetActorLocation` 강제 보정)이라 물리와 충돌해 배가 통통 튐 → `AShipBase`로 전면 대체됨. **삭제 대상.**

---

## 현재 상태 요약
- **C++ 완료.** 함포 발사·조준 카메라는 2026-08-29(2차)에 인게임 튜닝하며 대폭 손봄 (아래 작업 기록 참고).
- 다음 세션 시작점: **P0 (BP 세팅 + 진단 로그 제거)** → P1 물리 밸런싱.
- 에디터 조립·물리 튜닝·좌현 함포 검증이 남음.
- `BP_PlayerShipPawn` 생성됨 (메시 연결, 함포/닻 위치, 마스트 소켓명 `"32"`, Buoyancy Pontoons 4개, Input Action 6개 + `IMC_Ship` 매핑). `BP_Cannonball` / `Curve_AnchorLower` 생성 확인됨.
- 물리 튜닝값(`ForceMax` / `ForceApplyOffsetZ` / `TurnTorqueStrength` / `SelfRightingStrength` / `MaxTiltAngle`) 전부 `EditDefaultsOnly` — **재빌드 없이 BP에서 조정**. 최종값 미확정.
- 구매 에셋: **`ShipSloopVol2`** 확정. 마스트 소켓 `"32"`. 소켓/뼈대 이름은 항상 스켈레톤 에디터에서 실물 확인 후 코드 반영.

### 핵심 구현 포인트 (재작업 방지)
- **컴포넌트**: `HullMesh`(StaticMesh, 루트, 물리 적용 대상) / `SailMesh`(SkeletalMesh `SK_Mast`, 바람 정렬 판정) / `Buoyancy`(`UBuoyancyComponent`, `Water` 모듈 필요) / `Combat` / `LeftCannonPoint`·`RightCannonPoint`(함포 좌/우 2방향 확정) / `AnchorChainRoot`.
- **추진력**: `GetActorRotation()`의 Yaw만 반영한 수평 벡터 × `CurrentSailPower` × `ForceMax` × 바람계수. `AddForce()`가 아니라 **`AddForceAtLocation()`**, 오프셋은 반드시 `GetActorRotation().RotateVector(FVector(0,0,ForceApplyOffsetZ))`로 로컬 좌표 변환. (월드 좌표로 쓰면 회전 시 자기강화 회전 발생 — 오래 겪은 버그)
- **조향**: `AddTorqueInDegrees(FVector(0,0,CurrentTurnInput*TurnTorqueStrength), NAME_None, /*bAccelChange=*/true)` — 값이 곧 초당 각가속도(도/초²).
- **안정화**: (1) 복원 토크(`SelfRightingStrength`, 기울기 비례) (2) 하드 클램프(`MaxTiltAngle` 기본 20도, Roll/Pitch만 `SetActorRotation` + 해당 각속도 0, Yaw 각속도는 유지).
- **바람**: 엔진 내장 `AWindDirectionalSource` 액터를 `BeginPlay`에서 `GetAllActorsOfClass`로 캐싱. include는 `Engine/WindDirectionalSource.h` (⚠️ `GameFramework/` 아님), 컴포넌트는 `Components/WindDirectionalSourceComponent.h`. `ApplyWindModifier()` = 마스트 소켓 회전 vs 바람 액터 회전 정렬도(0~1) × 바람 액터의 실제 `Strength`.
- **함포** (2026-08-29 2차에서 확장):
  - 발사 쪽 판별: 비조준 시 `IsCameraOnRightSide()`(카메라 vs 배 forward CrossProduct.Z). 조준 중엔 `bAimingRightSide`(조준 시작 시점 고정).
  - `FireCannonLeft/Right(FRotator AimOffset)` → `AShipBase::SpawnVolley()` → `CannonMuzzleOffsets`의 각 위치에서 1발씩, 명중률→`VRandCone` 편향. 일제사격 포탄끼리 `IgnoreActorWhenMoving`.
  - 재장전 = `GetRealTimeSeconds() - LastFireTime >= ReloadTime`.
  - 조준 카메라: `AimCameraArrow`(`UArrowComponent`) pose로 `FollowCamera` 블렌드. 좌현 자동 미러. `AimYaw/PitchOffset`(±`AimAdjustRange`) 추가.
  - 조준 중 시야 가림: 태그 `HideOnAim` 컴포넌트 숨김.
- **`OnAimStateChanged(bool)` / `OnAimTrajectoryUpdated(float,float)` 는 `BlueprintImplementableEvent`** — C++에 정의부 작성 금지 (작성하면 `LNK2005`). 블루프린트 UI가 궤적선을 그리도록 이벤트만 던짐.
- **닻**: `FTimeline AnchorTimeline` — `AnchorChainRoot`의 `RelativeLocation.Z`를 `Curve_AnchorLower`((0,0)→(1,1))로 보간. `BeginPlay`에서 `FOnTimelineFloat`을 `BindUFunction` → `AddInterpFloat`, `Tick`에서 `TickTimeline(DeltaTime)` **직접 호출** (FTimeline은 자동 재생 안 됨). `bIsAnchorUntied`가 전진 게이팅.
- **탑승/하선**: 조타핸들 상호작용은 기존 `IInteractable` 재사용. `BoardShip` → 플레이어 `SetActorHiddenInGame(true)` + 콜리전/Tick off + `PC->Possess(this)`. 하선 시 반대로 + 배 앞쪽 재배치.
- **Enhanced Input**: 신규 6개 `IA_Sail`(Axis1D, 탭 방식 — `Started`로 바인딩, `SailStepSize` 0.25씩 증감, 스로틀) / `IA_Turn` / `IA_FireCannon` / `IA_Aim` / `IA_Anchor` / `IA_Zoom` (전부 `IMC_Ship`). 재사용: `IA_Look`, `IA_Interact`(탑승 중엔 하선). **`IA_Turn`은 `Completed`도 반드시 바인딩** — 안 하면 키 놓아도 마지막 값 유지 → 무한 회전.
- `ACannonballProjectile` 콜리전 반경: **코드는 `InitSphereRadius(75.f)`** (CLAUDE.md엔 50이라 적혀 있으나 코드가 최신). `ProjectileGravityScale 0.5`, `InitialSpeed/MaxSpeed 3000`, `Damage 25`, `LifeSpan 5s`.

---

## 작업 기록

### (이전 세션들) — C++ 구현 + BP 초기 조립 ✅ 코드 완료
- `AShipPawn`(서민규) → `AShipBase`/`APlayerShipPawn` base/subclass 재작성. 상세 시행착오는 CLAUDE.md 6.2.
- 빌드 에러 시행착오 (재발 방지): `Water` 모듈 누락(`WATER_API`), `ACannonballProjectile` 전방선언만 + `TSubclassOf` UPROPERTY(`UHT001`), `APlayerShipPawn`의 `public IInteractable` 상속 누락(`E1455`), `BlueprintImplementableEvent` 정의부 .cpp 작성(`LNK2005`), `AddForce()` 안 지우고 `AddForceAtLocation()` 추가(힘 이중 적용).

### 2026-08-29 — 워크로그 신설
- 퀘스트/교역 파이프라인 작업 중 이 폴더는 코드 변경 없었음. 워크로그만 생성.

### 2026-08-29 (2차) — 함포 발사 + 조준 카메라 인게임 튜닝 🟡 코드 + 부분 검증, BP 세팅 남음
전부 인게임에서 반복 테스트하며 수정. 이번 세션 진단 로그(`[Ship Input]` / `[FireAimedCannon]` / `[SpawnVolley]` / `[Cannonball] ...` / `[Aim] ...` / `FireCannonL/R` 조건별)는 **검증 완료 후 제거 대상**.

**입력·발사·조준 파이프라인 — 정상 확인됨** (`[Ship Input]` 슬롯 8개 O, 입력→`FireAimedCannon`→`SpawnVolley` 정상, 조준 오프셋 마우스 반영). 조준 자체는 궤적 위젯이 없어 화면엔 안 보였던 것뿐.

**`ACannonballProjectile` (`.h`/`.cpp`)**
- `OnHit` — owner/self/**다른 포탄**에 맞으면 `return` (파괴 안 함). 예전엔 무조건 `Destroy()` → 스폰 즉시 자기 배·옆 포탄에 맞아 소멸하던 버그.
- `BeginPlay` — `CollisionComponent->IgnoreActorWhenMoving(GetOwner())`. `SetLifeSpan(LifeSpanSeconds)` 이동 (생성자에서 `InitialLifeSpan = LifeSpanSeconds`는 **C++ 기본값만 캡처**해서 BP 편집이 무시됐음 — 이동으로 해결). `LifeSpanSeconds` 기본 5 → **12**.
- `LifeSpanExpired` override — 수명 만료 진단 로그 (임시).

**`AShipBase` (`.h`/`.cpp`) — 브로드사이드 + 명중률**
- `CannonMuzzleOffsets` (`TArray<FVector>`, EditDefaultsOnly) — 좌/우 기준점에서 배 앞뒤축 로컬 오프셋 목록. 각 위치에서 1발씩 발사 = 다위치 브로드사이드. 생성자 기본 5문 `{±400,±200,0}`. (※ 처음엔 "한 점 부채꼴"(`ShotsPerVolley`/`VolleySpreadDegrees`)로 했다가 사용자 요청으로 다위치로 교체 — 그 두 프로퍼티는 삭제됨.)
- `MaxCannonRange`(40000) / `MaxSpreadHalfAngleDegrees`(7) EditDefaultsOnly.
- `SpawnVolley(USceneComponent* MuzzlePoint, FRotator AimOffset)` 신규 — `FireCannonLeft/Right`가 호출.
  - **명중률 → 탄퍼짐**: 조준 방향 라인트레이스(`ECC_Visibility`)로 목표 거리 → `Combat->CalculateHitChance(거리/100)` + `Combat->GetAccuracyBonus(GI->GetCombatLevel())` → 0~100 clamp → `SpreadHalfAngle = MaxSpreadHalfAngleDegrees × (1 - 명중률/100)` → 발마다 `FMath::VRandCone`으로 편향.
  - **일제사격 포탄 상호 무시**: 스폰한 포탄들을 모아 `IgnoreActorWhenMoving` 교차 등록 → 총구 근처 충돌·궤도 튐 방지.
- include 추가: `SystemManager/StarizonGameInstance.h`, `Engine/World.h`, `CollisionQueryParams.h`.
- ⚠️ **`UCombatComponent::CalculateHitChance` 공식이 UE 단위에 안 맞음** (`90 - 0.25×Distance`, 미터로 넣어도 200m에서 40% 바닥). 임시로 거리를 `/100`(미터) 해서 넣음. **김하선/기획 3.x 재확인 필요** — 실제 함선 교전거리(수백~수천 m) 기준 계수 재조정.

**`APlayerShipPawn` (`.h`/`.cpp`) — 조준 카메라**
- `AimCameraArrow` (`UArrowComponent`) — 뷰포트에서 배치하는 조준 카메라 마커. **화살표 위치 = 카메라 위치, 방향 = 시선**. 게임 중 안 그려짐(`bHiddenInGame`), 트랜스폼만 읽음.
- `Tick` — `AimBlend`(→`bIsAiming`)로 `FollowCamera`를 스프링암 소켓 ↔ 화살표 pose 사이 블렌드(`AimCameraBlendSpeed`). 좌현 발사면 화살표 로컬 트랜스폼 **자동 미러**(Y·Yaw·Roll 반전). 마우스 조준(`AimYaw/PitchOffset`, ±`AimAdjustRange`)을 그 위에 추가. (※ "distance+pitch 파라미터" → "SceneComponent 2개" → "Arrow 1개" 순으로 바꿔가며 확정.)
- `bAimingRightSide` — 조준 **시작 시점** 좌/우현 판별을 고정 (측면 카메라에선 실시간 판별 불가). `IsCameraOnRightSide()` helper. `HandleAimStarted`에서 세팅, `FireAimedCannon`이 조준 중엔 이 값 사용.
- `SetAimObstructionHidden(bool bShouldHide)` — 컴포넌트 태그 `HideOnAim` 붙은 것들을 조준 중 숨김(자식 전파). 밧줄/삭구 시야 가림용. `HandleAimStarted/Completed`에서 호출.
  - ⚠️ 파라미터명 `bHidden` → `AActor::bHidden` 충돌(`C4458`) → `bShouldHide`로. (CLAUDE.md 함정 #7)

---

## 앞으로 할 일 (우선순위 순)

### P0 — BP 세팅 (다음에 바로) + 진단 로그 제거
- [ ] **`BP_PlayerShipPawn`**: `AimCameraArrow` 위치/방향 배치 / `CannonMuzzleOffsets` 배 크기에 맞게 조정 / 밧줄·삭구 메시에 컴포넌트 태그 `HideOnAim` / Combat·Camera EditDefaultsOnly 튜닝
- [ ] **`BP_Cannonball`**: `ProjectileMesh`에 Static Mesh + 머티리얼 / `ProjectileMovement` `Initial·Max Speed` 8000~10000, `Gravity Scale` 0.1~0.2 / `Life Span Seconds` (오버라이드면 12+)
- [ ] **진단 로그 제거** — `PlayerShipPawn.cpp`(`[Ship Input]`, `[FireAimedCannon]`, `[Aim]`), `ShipBase.cpp`(`FireCannonL/R` 조건별 → 원래 한 줄 조건으로 되돌리기, `[SpawnVolley]`), `CannonballProjectile.cpp`(`[Cannonball] 명중/수명`, `LifeSpanExpired` override 자체)
- [ ] **`UCombatComponent::CalculateHitChance` 공식 재조정** — `90 - 0.25×Distance`가 UE 거리 단위에 안 맞음. 김하선/기획 3.x 확인. 임시로 계수 `0.25`→`0.01`, 바닥 `40`→`20` 정도로도 거리 반영됨

### P1 — 에디터 조립 마무리 + 인게임 테스트
- [ ] **좌현 함포 발사 검증** — 조준 안 한 상태에서 카메라를 배 **좌현**에 두고 좌클릭 → 좌현 함포 나가는지 (`[FireAimedCannon] → 좌현(Left)` 로그). 우현은 확인됨. 반대면 `IsCameraOnRightSide()`의 `>= 0.f` 반전.
- [ ] **물리 밸런싱 최종값 확정** — `ForceMax`, `TurnTorqueStrength`, `ForceApplyOffsetZ`, `SelfRightingStrength`, `MaxTiltAngle` (+ `SailStepSize`, `AimAdjustRange`, `AimAdjustSpeed`). 지금은 "안 뒤집히고 안 무한회전" 수준까지만. 배가 물에 낮게 뜨는 것도(로그상 배중심 Z 하락) 확인.
- [ ] **조준 궤적 UI 블루프린트 위젯** — `OnAimTrajectoryUpdated(YawOffset, PitchOffset)` / `OnAimStateChanged(bNowAiming)` 이벤트를 받아 궤적선 표시/숨김. **최민승 담당인지 확인** (WBP 전반 담당). 조준 카메라가 이미 발사 방향을 보므로 우선순위는 내려감.
- [ ] 조준 시야 가림이 하드 on/off라 툭 사라짐 — 부드러운 페이드는 반투명(dither) 머티리얼 필요. 데모용이면 현재로 OK.
- [ ] 닻 연출 `AnchorDropDepth`(현재 임시 800) — 실제 배 크기/수심 보고 조정.

### P2 — 적 AI 함선 (기획서에 없는 영역, 최소 버전)
- [ ] `AEnemyShipPawn : AShipBase` 신규 (새 파일 — 사용자가 Perforce에서 생성). `AShipBase`의 `SetSailPower`/`Turn`/`FireCannonLeft/Right`를 AI 컨트롤러/BehaviorTree 또는 상태머신에서 호출.
- [ ] 최소 상태 흐름: 순찰 → 발견 → 추격 → 사격.
- [x] ~~`CalculateHitChance` → 탄퍼짐 변환 로직 신설~~ → 2026-08-29(2차) `AShipBase::SpawnVolley`에서 명중률→반각 변환 구현. **단 공식 계수 재조정은 P0에 남음.** 적 함선은 GI 대신 자기 전투레벨을 쓰도록 `SpawnVolley`의 `GI->GetCombatLevel()` 부분 오버라이드 필요.

### 정리 (여유 될 때)
- [ ] `Public/ShipPawn.h` + `Private/ShipPawn.cpp` 삭제 (`AShipBase`로 완전 대체됨). 서민규에게 확인 후.
- [ ] `AShipBase::OnDestroyed_Implementation` — 현재 침몰 연출 없이 조작 불가 + 5초 후 `SetLifeSpan`. 나중에 침몰 애니메이션/이펙트로 교체.

---

## 인게임 검증 체크리스트 (P1)
빌드 후 `BP_PlayerShipPawn`을 물 있는 레벨에 배치, 조타핸들 상호작용으로 탑승:
1. 돛 입력(`IA_Sail`) 탭 → `CurrentSailPower`가 계단식으로 오르고 배가 전진
2. `IA_Turn` 좌/우 → 조향, **키 놓으면 회전 멈춤** (안 멈추면 `Completed` 바인딩 확인)
3. 파도/가속에도 배가 `MaxTiltAngle` 넘게 안 기울고, 기울면 서서히 복원
4. `IA_FireCannon`(좌클릭) → 시선 쪽 함포에서 브로드사이드(기본 5발)가 부채꼴로 발사, 포탄끼리 안 터짐, 수명(12s)까지 비행. 좌현도 확인.
5. `IA_Aim` 홀드 → 카메라가 발사 방향(배 옆, `AimCameraArrow` pose)으로 블렌드, 마우스로 ±조준, `HideOnAim` 태그 메시 숨겨짐. 놓으면 복원.
6. `IA_Anchor`(R) → 닻 내림/올림, 내린 상태에선 전진 불가·조향만 가능
7. `IA_Zoom`(휠) → 카메라 거리 보간
8. `IA_Interact` → 하선, 배 앞쪽에 플레이어 재배치
