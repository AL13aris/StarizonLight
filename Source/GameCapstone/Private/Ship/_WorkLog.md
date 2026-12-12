# Ship 폴더 작업 노트

> Claude가 이 폴더 작업을 이어서 하기 위한 메모. 사람이 읽어도 됨.
> 이 노트는 `Private/Ship/` + `Public/Ship/` (+ Public/Private 직속 `ShipPawn.*`) 전체를 커버함.
> 작업을 시작하기 전에 이 파일부터 읽고, 끝나면 갱신할 것.
> **전체 설계 상세는 `CLAUDE.md`의 "6.2 함선 전투" 섹션 참고** — 여기엔 요약 + 현황만.

## 2026-11-22 — ESC 메뉴 함선 재배치 + 공용 선체 배치 검사 (코드, 전체 빌드·PIE 대기)

- 사용자 요청: 뒤집히거나 끼인 배를 ESC 메뉴(`WBP_EscMenu1`)의 "함선 재배치" 버튼으로 근처 수면에 똑바로 다시 놓는다. 처음에는 입력 키(IA_ResetShip)로 작성했다가 사양이 바뀌어 입력 액션·바인딩을 제거했다. 항구로 배 불러오기는 PortArea 쪽이다([SystemManager 노트](../SystemManager/_WorkLog.md) 같은 날짜 절).
- `PlayerShipPawn.h/.cpp`(헤더 변경, Live Coding 불가):
  - `QueryHullPlacement(위치, 회전, 추가 제외 액터, OutOverlaps, bOutBlocked, OutBlockerName) const`(public): 루트 선체로 `ComponentOverlapMulti`, 자기 배 제외. 이어하기 복귀·배 불러오기·현장 복구가 함께 쓴다.
  - `static ResetPlayerShipNearby(WorldContext, FailReason)`(BlueprintCallable, Ship|Reset): `TActorIterator`로 월드의 유일한 APlayerShipPawn을 찾는다(보행·조종 상태 무관). `TryResetShipNearby`를 부르고 결과를 PC0 `ClientMessage`로 알린다.
  - `TryResetShipNearby(FailReason)`: 파괴된 배, 이어하기 복원 대기, 쿨다운(`ResetCooldownSeconds` 10초, 성공 시에만 시작, 전투 중에도 허용)이면 실패한다. **PC0의 보행 캐릭터가 이 배를 movement base로 삼고 있으면(갑판 위) 차단**한다. 캐릭터를 함께 옮기는 것보다 단순하고 안전하기 때문이다. 조종 중에는 숨긴 BoardedPlayer를 선체 검사에서 제외한다. 보행 중에는 플레이어 캡슐도 장애물로 본다.
  - `FindShipResetLocation`: 현재 위치 → `ResetSearchRadii`(1000/2000/4000cm) × `ResetSearchDirections`(8, 선수 기준) 순서로 찾는다. 후보마다 평균 수면(`GetSurfaceInfoWithWaves(..., false)`, 물 제외 영역은 제외)을 구하고, 수면+`ResetLandProbeHeight`(5000)부터 수면−`ResetMinWaterDepth`(400)까지 `ECC_WorldStatic` 선 추적을 한다(물 액터 제외). 맞으면 육지·얕은 곳으로 보고 뺀다. 선체 겹침이 막히면 뺀다. 루트 Z = 평균 수면 + `ResetRootHeightAboveWater`(기본 0, PIE에서 정상 부유 루트 높이에 맞춰 조정). 물 컴포넌트는 기존 `CameraWater` 캐시를 쓴다.
  - 적용: Pitch/Roll 0·Yaw 유지, `TeleportPhysics`, 선체 선속도·각속도 0, `Turn(0)`. 돛 전개는 유지한다. 로그는 `LogEnemyCombat` `[PlayerShip] Reset ...`(실패 Warning, 막힌 후보는 Verbose), 안내는 `ClientMessage`.
- 사용자 작업: `WBP_EscMenu1`에 "함선 재배치" 버튼 → `Reset Player Ship Nearby` → Branch. True면 메뉴 닫기와 입력 모드 복구(기존 ESC 닫기 경로 재사용), False면 Fail Reason 표시.
- 검증: AI는 빌드·UHT·PIE를 하지 않았다. 선언과 정의 일치, include, CRLF·인코딩 유지만 정적으로 확인했다. 확인할 것: 조종 중·보행 중(해안) ESC → 재배치 → 바로 섬, 갑판 위 보행 시 차단 문구, 쿨다운 메시지, 섬 옆·얕은 곳에서 후보 제외, `ResetRootHeightAboveWater` 값, 복구 직후 출렁임 정도.

## 2026-11-22 — StarizonOcean 플러그인 이식 1차 코드 (빌드·PIE 대기)

- 배경: FFT 바다 플러그인 StarizonOcean 0.15.2를 `Plugins/StarizonOcean`에 설치했다(미리 컴파일된 바이너리, 백업 `E:\UnrealBackup\GameCapstone_20261122-1452`). 방식은 A안: 기존 Water `UBuoyancyComponent`를 그대로 두고 플러그인 브리지가 FFT 파도를 전달한다. FFT 전용 부력을 같은 물체에 함께 쓰지 않는다.
- 새 파일 `Public/Ship/WaterSurfaceQuery.h`, `Private/Ship/WaterSurfaceQuery.cpp`(UCLASS 없는 namespace 함수 3개): `GetSurfaceInfoWithWaves`(엔진 5.7의 GetWaterSurfaceInfoAtLocation은 IncludeWaves 없이 파도 없는 평균 수면만 돌려주므로 대체, 물 제외 영역은 실패 처리, 마지막 인자 bIncludeWaves=false로 평균 수면 복귀 가능), `RegisterWithStarizonBridge`(월드에 브리지가 없으면 조용히 무동작, 설치 전이면 다음 틱 최대 3회 재시도, 브리지에 해제 API가 없어 EndPlay 처리 없음), `TryGetStarizonSailFactor`(플러그인 바람이 있고 프로젝트 돛 모드가 A일 때만 사용).
- `ShipBase.cpp`: 생성자에서 `Buoyancy->bUseAsyncPath=false`, BeginPlay 끝에서 브리지 등록, `ApplyWindModifier` 맨 앞에 플러그인 돛 정렬 계수 분기(아니면 기존 식 그대로). `PlayerShipPawn.cpp` 4곳(카메라 최저 높이 2, 조준 궤적 발사점 선택·종점 2)과 `CannonballProjectile.cpp` 2곳(착수 판정)의 수면 조회를 새 함수로 교체했다. `GameCapstone.Build.cs` Private에 `StarizonOcean`, `DeveloperSettings` 추가.
- 현재 LV_MainMap은 브리지·플러그인 바람이 없고 돛 모드 기본값이 B라 동작이 같아야 한다. 단, 수면 조회가 파도 포함 질의로 바뀌어 Gerstner 파도 높이를 반영한다(기존은 평균 수면). 예측 궤적은 최대 7열x96행x단계마다 질의하므로 조준 중 프레임 비용을 확인한다.
- 돛 모드 A 식 차이: 기존 = 세기비율 x (최소정렬 + (1-최소정렬) x 선형정렬도). 플러그인 = max(0, 수평 정렬도) x 풍속/기준. 최소 추진은 max(플러그인 계수, 최소정렬 x 세기비율)로 유지했다. 돛 전방은 돛대 소켓 요 방향이다. PIE 튜닝 필요. DefaultGame.ini의 `SailPropulsionMode=AlignmentFactor` 설정은 아직 하지 않았다.
- 검증: AI는 빌드·UHT·PIE를 하지 않았다. 호출한 엔진 5.7과 플러그인 0.15.2 API는 원문 헤더·소스와 대조했다. 사용자가 에디터를 닫고 전체 Development Editor Win64 빌드 후 확인한다.

## 2026-11-17 — 플레이어 선체 체력바 C++ 생성·제거 + 패배 화면 (코드, 전체 빌드·PIE 대기)
- `PlayerShipPawn`: `ShipHealthWidgetClass`(UI, EditDefaultsOnly)·`ShipHealthWidgetZOrder`(0)·`ShipHealthWidget`(Transient) 추가. `PossessedBy` override 신규 → 로컬 PlayerController면 `CreateWidget(PC, Class)`→`AddToViewport`. `UnPossessed`·`EndPlay`에서 `HideShipHealthWidget()`(RemoveFromParent). 파괴된 배·중복 생성 방지. 헤더 변경이라 Live Coding 불가.
- 위젯: 사용자 제작 `UIFinal/WBP_ShipHealth`(좌측 하단, PB_Health 빨강). Percent 바인딩 `GetHealthPercent` = Get Owning Player Pawn → Get Component By Class(CombatComponent) → Safe Divide(Current/Max), 무효면 0. PossessedBy 시점에는 PC의 Pawn이 아직 이전 폰이지만 바인딩이 매 프레임 조회라 문제없음. 사망 시 UnPossessed가 없어 0 상태로 남고 패배 화면(ZOrder 100)이 위에 뜸.
- 사용자 작업: BP_PlayerShipPawn `Ship Health Widget Class = WBP_ShipHealth`. 기존 UIFinal/WBP_PlayerHealthBar는 미사용(사용자 판단).
- 패배 화면 `WBP_DefeatResult`(사용자 BP): Btn_Continue → SetIsEnabled(false) → NavalCombatSubsystem.ContinueFromLastSave → Branch False → Txt_Error 표시·버튼 재활성. `DefeatWidgetClass` 지정. 사용자가 이어하기 복귀 확인함(배 위치는 해당 PortArea ShipReturnBox 중심·화살표 Yaw — 저장 시 좌표가 아님).

## 2026-11-16 — 서로 다른 배의 포탄끼리 공중 정지 버그 (코드, 빌드·PIE 대기)

- 원인: CollisionComponent가 BlockAllDynamic이라 다른 배 포탄끼리 Block 히트 → OnHit은 포탄이면 return하지만 ProjectileMovement는 이미 정지. 같은 일제사격만 IgnoreActorWhenMoving으로 피하고 있었음.
- 수정(`CannonballProjectile.cpp` BeginPlay만): 생성 시 `TActorIterator`로 월드의 모든 기존 포탄과 서로 `IgnoreActorWhenMoving`. 채널/ObjectType 변경안(ECC_Destructible 등)은 선체·WaterBody·랜드스케이프 프로필이 그 채널을 Block하는지 보장할 수 없어 채택하지 않음 → 배·물·지형 충돌/피해, 조준 trace, 탄도 예측 불변. ShipBase의 같은 일제사격 무시 로직은 중복이지만 무해해서 유지. 헤더·ShipBase 변경 없음.

## 2026-11-16 — 함선 명중 보조 이펙트 슬롯 (코드, 전체 빌드·PIE 대기)

- `CannonballProjectile.h`: `Projectile|FX`에 `ShipHitSecondaryEffect`(UFXSystemAsset, Cascade·Niagara), `ShipHitSecondaryEffectScale=0.3`, `ShipHitSecondaryEffectLifetime=2s` 추가.
- `CannonballProjectile.cpp` `OnCannonballImpact_Implementation`: 기본 재생 직후 Ship 명중이고 슬롯이 차 있으면 같은 위치·회전으로 `PlayCombatFXAtLocation`(소리 nullptr, 수명 상한 재사용). 소리는 기존 `ShipHitSound` 한 번. 물·기타 충돌 불변.
- 예정 에셋: 기본 P_Wood, 보조 P_Explosion_Side 또는 P_Sparks_*(Realistic_Starter_VFX_Pack_Vol2). BP 지정은 사용자.
- 같은 날 추가: 비행 꼬리 슬롯 `TrailEffect`(Niagara/Cascade), `TrailEffectScale=1`, `TrailFadeOutMaxTime=3s`. BeginPlay에서 `SpawnSystemAtLocation`/`SpawnEmitterAtLocation`(자동 제거)로 생성 후 루트에 KeepWorld 부착 — 위치 생성 함수는 WorldSettings 소유라 포탄 Destroy 때 같이 지워지지 않음(엔진 소스 확인). `EndPlay`에서 Detach(KeepWorld)+Deactivate, Destroyed면 3초 뒤 강제 DestroyComponent 예약, 맵 전환 등은 즉시 제거. 예정 에셋 `/Game/ArrowTrail/FX/NS_ArrowTrail_Basic`(또는 _Fire). BP 컴포넌트 수동 추가 대신 이 칸 사용.
- 수정(사용자 PIE "포탄 안따라가"): 위치 생성+부착 방식을 `SpawnSystemAttached`/`SpawnEmitterAttached`(루트=CollisionComponent, 오프셋0, KeepRelativeOffset, 배율 적용, 자동 제거, 풀링 없음)로 교체. 부착 생성은 포탄 소유라 Destroy 때 함께 지워지므로, `EndPlay`(Destroyed)에서 Detach 후 `Rename(nullptr, WorldSettings)`로 소유권을 월드 설정 액터로 옮기고 Deactivate·3초 강제 정리 유지. 에셋의 Local Space 설정은 사용자 확인 대상.

## 2026-11-16 — 일제사격 시차 발사(포문별 연속 발사음) (코드, 전체 빌드·PIE 대기)

- 요청: 5문이 같은 프레임에 나가 `bPlayFireSoundPerMuzzle`을 켜도 소리가 한 번으로 겹침 → 포문마다 약간씩 시차를 두고 포탄·포연·발사음을 연속으로.
- `ShipBase.h`: `Combat|Volley`에 `bStaggerVolley=true`, `VolleyShotInterval=0.08s`, `VolleyShotJitter=0.03s`(EditCondition). `PendingVolleyShotTimers`, `CancelPendingVolleyShots()`, `FireVolleyShot(...)`, `EndPlay` override 추가. `bPlayFireSoundPerMuzzle`은 시차를 끈 경우에만 의미(주석 갱신).
- `ShipBase.cpp`: `SpawnVolley`는 탄퍼짐·방향을 기존대로 한 번 계산한 뒤, 시차 모드이고 포문이 2개 이상이면 오프셋 순서를 섞어 첫 발은 즉시, 나머지는 `순번×간격 ± 지터`(음수→0) 뒤 타이머로 `FireVolleyShot`. 각 발은 그 시점 기준점·선체 자세로 위치를 다시 계산(방향·반각은 시작 시점 값), 먼저 나간 같은 일제사격 포탄과 상호 충돌 무시, `OnCannonVolleyFired({해당 위치})`로 발마다 포연+발사음. 시차 끔/포문 1개 이하이면 기존 동시 발사 코드 그대로.
- 안전: 람다는 함선·기준점 약참조, 발사 직전 `IsShipDestroyed` 재검사. 파괴 처리(`SetLifeSpan` 직후)와 `EndPlay`에서 남은 예약 해제. 이미 날아간 포탄은 유지. 재장전 시각은 기존대로 `FireCannonLeft/Right`에서 첫 발 기준. 적 `TryFireAtTarget`도 `FireCannonLeft/Right → SpawnVolley`라 같은 경로(동기 결과에 의존하는 코드 없음 확인).
- 주의: BP에서 `OnCannonVolleyFired`를 재정의했다면 이제 발마다(위치 1개 배열로) 호출됨. 같은 MetaSound가 0.3초 안에 5번 겹치므로 MS_CannonFire의 동시 재생 제한(Concurrency/Max Count)이 낮으면 일부 발이 잘릴 수 있음 — 사용자 확인 항목.
- 헤더 변경 → 에디터 종료 후 전체 빌드. AI 빌드·PIE 없음.

## 2026-11-16 — 환경음 자동 연결 버그 수정 (코드, 빌드·PIE 대기)

- 증상: PIE에서 `au.Debug.Sounds` Total 0, `[PlayerShip] Ambient sounds not found`·`[Port] ... Harbor ambient sound not found`. 생성자(CDO)의 LoadObject가 시작 시점에 실패해 null이 됐고, 에디터에 보이던 값은 네이티브 기본값과 같아서 BP에 저장되지 않았다(BP .uasset의 Amb_ 참조 0건).
- 수정(.cpp만): PlayerShipPawn/PortArea 생성자의 기본 사운드 로드를 제거했다. 재생 직전에 슬롯이 null이면 같은 경로로 LoadObject(LOAD_Quiet)를 시도한다. 위치는 `UpdateShipAmbientAudio`의 첫 시작(파도·선체), `HandleSailInput`에서 단계가 바뀔 때(돛), `StartHarborAmbientAudio` 앞부분(항구)이다. 그래도 없으면 기존 경고를 남긴다.
- 패키징 주의: 코드 경로로만 로드하면 쿠킹에서 빠질 수 있다. 패키징 전에 BP 슬롯에 직접 지정해 저장하거나(이제 기본값이 null이라 지정하면 저장된다) Ambient 폴더를 Always Cook에 추가할 것.

## 2026-11-08 — 항해 환경음(파도·선체 삐걱임)·돛 펄럭임 ✅ 코드, 전체 빌드·PIE 대기

- 음원: `D:\UnrealProject\GameCapstone\SoundSource\Ambient\` (Stable Audio 3 로컬 생성, 48kHz/16bit, 루프는 끝 4초→처음 크로스페이드). 후보는 `candidates\`. AI는 청취하지 않았고 음량 변동 수치로만 기본 후보를 골랐다(HullCreak 1번은 변동 35dB라 2번 채택).
- `PlayerShipPawn`: `OceanWavesAudio`/`HullCreakAudio`(2D, 자동 재생 끔). Tick에서 `IsPlayerControlled()`일 때만 페이드 인, 하선(`UnPossessed`)·파괴(`OnShipDisabled`)에서 페이드 아웃. 볼륨은 |전진 속도|/MaxSpeed로 보간(파도 0.5~1.0, 선체 0.3~0.8, `AmbientFadeTime` 1.5초). `HandleSailInput`은 TargetSailPower가 실제로 바뀔 때만 `SailFlapSound`를 PlaySound2D로 재생한다.
- 기본 사운드: CDO 생성자에서 `LoadObject(LOAD_NoWarn|LOAD_Quiet)`로 `/Game/_Main/10_SFX/Ambient/Amb_OceanWaves_Loop`, `Amb_HullCreak_Loop`, `SFX_SailFlap`를 찾는다. 없으면 null이 되며, 조종 시작 때 경고를 한 번 남긴다. 웨이브에 Looping이 꺼져 있으면 경고한다. 타입이 USoundBase라 MetaSound Source로 바꿔도 된다.
- 주의: 11-08 작업 시점에 `Content/_Main/10_SFX/Ambient/` 폴더가 디스크에 없었다(임포트 후 저장하지 않은 것으로 추정). 에셋을 저장하고 에디터를 재시작해야 CDO 기본값이 채워진다.
- 사용자 할 일: 세 웨이브 에셋(OceanWaves, HullCreak, Harbor_Loop_Mono)에 Looping 체크·저장 → 에디터 종료 → 전체 빌드 → PIE(탑승 시 페이드 인, 속도에 따라 커짐, 하선 시 페이드 아웃, 돛 W/S로 한 단계 바뀔 때만 펄럭임, 끝 단계에서 더 눌렀을 때는 무음).

## 2026-11-07 — 배 항해 카메라(탑승 직후 물 밑 문제·선미 위 추적) ✅ 코드, 전체 빌드·PIE 대기

- 사용자 요청: "처음에 배 카메라가 물 밑에 있어 … 어쌔신크리드 마냥 조정". 원인(원문): `BoardShip`이 `SetControlRotation(Pitch 0, 배 Yaw)` → CameraArm(선체 루트 부착, TargetOffset 0, 길이 65m)이 선체 원점 높이로 수평으로 뻗어 카메라가 수면 근처/아래. Pitch 상한도 없어 위로 보면 더 내려감. 물은 스프링암 충돌 검사를 막지 않음.
- 수정(PlayerShipPawn.h/.cpp만): 탑승 시 `BoardingCameraPitch=-15`로 초기화. 조종 중에만 `UpdateSailingCameraControl`이 컨트롤 Pitch를 `ShipCameraPitchMin=-40`~`ShipCameraPitchMax=5`로 제한(하선 후 캐릭터는 영향 없음, ExitShip이 Pitch 0으로 복구). 입력 없음 `AutoRecenterDelay=2초` + 전진 `AutoRecenterMinSpeed=200cm/s` 이상이면 `AutoRecenterSpeed=1.5`로 (배 Yaw, -15)로 자동 복귀(`bAutoRecenterCamera` 기본 true, 조준 중 제외). `ApplySailingCameraArmSettings`(빙의마다): CameraArm `TargetOffset=(0,0,CameraTargetHeight=500)`, 위치·회전 지연(`bUseCameraLag`, `CameraLagSpeed=6`, `CameraRotationLagSpeed=10`). `CalcCamera`에서 최종 위치를 WaterBody 수면(실패 시 선체 원점 Z) + `MinCameraHeightAboveWater=150` 아래로 못 내려가게 클램프(조준 시점 포함). 조준 블렌드·줌 코드는 그대로.
- 추가(사용자 스크린샷: 에디터 미리보기 카메라가 수면 아래 용골 쪽에서 올려다봄 → HullMesh 피벗이 선체 바닥/수면 아래): `bCameraHeightFromHullBounds=true`(기본) — TargetOffset Z = 선체 StaticMesh bounds 윗면(로컬 Origin.Z+Extent.Z × 선체 Z 배율) + CameraTargetHeight(500). 빙의 때 `[PlayerShip] Camera target height=.. (hullTop=.. + 500) armLocation=..` 로그. 에디터 미리보기는 빙의 전이라 바뀌지 않음(런타임에만 적용). 권장: BP의 CameraArm Location은 (0,0,0)으로 리셋하고 높이는 CameraTargetHeight로 조정; BP에서 Location Z를 직접 올려 쓰려면 bCameraHeightFromHullBounds=false·CameraTargetHeight=0으로 이중 상승 방지.
- 추가(사용자 "배가 중앙이 아니라 좌측으로 크게", 참고 스크린샷 해적 범선 항해 장면): 어깨너머 구도. `bShoulderFraming=true`, Tick에서 `CameraArm->SocketOffset.Y = SailingSideOffsetRatio(0.3) × TargetArmLength × (1−AimBlend)` → 카메라가 배 오른쪽으로 빠지고 시선은 진행 방향 유지, 조준 블렌드 중엔 0으로 수렴. `bZoomFromHullBounds=true`: 선체 bounds 수평 길이(X·Y 중 긴 쪽 × 배율) × `SailingZoomHullRatioMin=1.2`/`Max=1.6`로 Min/MaxZoomDistance 재계산, 탑승 시 Max 거리(로그 `[PlayerShip] Camera zoom from hull length=..`). 켜져 있으면 BP의 Min/MaxZoomDistance는 덮어씀. `BoardingCameraPitch` 기본 -15→-8(자동 복귀 목표도 동일). 수면 클램프·자동 복귀·조준 블렌드 유지. 구도 미세조정: SailingSideOffsetRatio(배 좌우 위치), SailingZoomHullRatioMax(배 크기), CameraTargetHeight/BoardingCameraPitch(수평선 높이).
- BP 확인: BP_PlayerShipPawn.uasset에 SocketOffset/TargetOffset/CameraLag/TargetArmLength 재정의 이름은 없음(에셋 문자열). `RelativeLocation` 재정의는 있음(어느 컴포넌트인지 미상) → CameraArm Transform 위치가 선체 아래로 옮겨져 있지 않은지 확인. TargetOffset·랙은 코드가 빙의 때 덮어씀(BP 조정은 Camera|Sailing 값으로).

## 2026-11-07 — 전투 FX 수명 상한·종류별 크기 분리(물보라 잔류·포연 부족) ✅ 코드, 전체 빌드·PIE 대기

- 사용자 PIE 보고: 수면 물보라 이펙트가 사라지지 않음, 발사 포연이 너무 적음.
- 원인(에셋 이진 속성 판단, 에디터 미확인): Dreamscape `P_WaterSplash`·`_Large`·`_Wide`·`_LargeWide`에 `EmitterLoops`가 저장돼 있지 않음 = Cascade 기본 0(무한 반복) → `bAutoDestroy`가 끝나지 않음. `NS_WaterSplash`도 LoopBehavior Infinite로 보임. `P_Smoke`는 `EmitterLoops`가 설정된 유한 이펙트이며 작은 것은 크기 1배 때문. 생성 호출(`bAutoDestroy=true`) 자체는 문제 아님.
- 수정 4개(사용자 체크아웃 후): `ShipBase.h/.cpp`, `CannonballProjectile.h/.cpp`. Build.cs·EnemyShipPawn·PlayerShipPawn 미변경.
- `AShipBase::PlayCombatFXAtLocation(..., float EffectLifetime = 0)`: Cascade/Niagara 생성 결과를 `UFXSystemComponent`로 받아 수명 > 0이면 그 시간 뒤 `Deactivate()`(새 입자 중단 → 남은 입자 소멸 후 자동 제거), 추가 3초 뒤에도 남으면 `DestroyComponent()`. 약한 참조 람다 타이머, 월드는 `GEngine->GetWorldFromContextObject`. 0이면 기존과 동일.
- 새/변경 기본값: ShipBase `CannonFireEffectScale` 1→**3**, `CannonFireEffectLifetime=3`, `ShipDestroyedEffectLifetime=6`. Cannonball: 공통 `ImpactEffectScale` 삭제 → `ShipHitEffectScale`/`WaterSplashEffectScale`/`OtherImpactEffectScale`(모두 1), `ShipHitEffectLifetime`/`WaterSplashEffectLifetime`/`OtherImpactEffectLifetime`(모두 2초).
- BP 영향: `Content/_Main` .uasset에 `ImpactEffectScale`·`CannonFireEffectScale`·`ShipDestroyedEffectScale` 재정의 저장값이 없음(이진 검색) → 잃는 값 없음, 포연 3배는 BP 재지정 없이 적용. BP에서 물보라 크기를 키우려면 `WaterSplashEffectScale`을 새로 지정.
- 헤더 UPROPERTY 추가·삭제 → 에디터 종료 후 전체 빌드 필요(Live Coding 불가). UE5.7 원문으로 `UFXSystemComponent`(ParticleSystemComponent.h:379, Cascade·Niagara 공통 부모)·`Deactivate` 확인. BOM/CRLF 유지. AI 빌드·PIE 없음.
- PIE 확인: 빗나간 포탄 물보라가 약 2초 뒤 멈추고 사라지는지 / 포연 크기 / 명중·격침 이펙트 잔류 없음 / Output Log 오류 없음.

## 2026-11-06 (7) — 적 스포너 진단 로그 추가(첫 PIE에서 생성 0척) ✅ 코드, 빌드·PIE 대기

- 사용자 PIE(11:04~11:07, 로그 GameCapstone.log): `Started` 1회 → Kingdom `Entered harbor` → 11:05:18 `Departed harbor; voyage=1` → PIE 종료(11:07:52)까지 `Spawned` 없음. 출항 후 항해 약 2분 34초.
- 중복 인스턴스 아님(사용자 확인: 레벨에 BP_EnemySpawner 1개). 로그의 `_C_0`/`_C_1`은 드래그 배치 미리보기 액터. `Started` 로그에 인스턴스 이름만 추가했다.
- 코드 결함은 확인하지 못했다. 원인 후보: (1) 운: 1000m/35%는 목격 간격 약 1.8km인데 출항 후 항해 거리는 1.4~2.2km이고, 그중 Kingdom 600m 금지 구간과 450m 최소 거리를 빼면 기대 생성 수가 1척 미만이다. (2) 배치 검사가 바다에서 계속 실패: 수심 6m(통은 2m), 선체 둘레 15m 네 지점 물 확인, 반경 15m 구 Sweep(WorldStatic; 물 액터는 무시하지만 해저 랜드스케이프, 수면 근처 정적 메시, BlockingVolume 등에 걸릴 수 있음). 어느 쪽인지는 새 진단 로그로 판정한다.
- 추가: `bLogDiagnostics=true`, `DiagnosticLogInterval=10s`. 10초마다 `[EnemySpawner] Diag <이름>` 1줄: 항차·입항·살아 있는 적/상한·관리 수, 갱신 건너뜀 원인(noPawn/restore/harbor/cap/noWater/noView), 칸 계산(planned/chanceEmpty/enemy/noSpot/누적 칸/적 있는 칸/가장 가까운 적 배치 거리), 후보 탈락(water/port/volume/ring/terrain/obstacle), 실체화 탈락(band/view/spacing/sunk/water/ring/terrain/obstacle/spawned/spawnFail), 마지막으로 막은 지형·장애물 `액터.컴포넌트(z)`, 플레이어 위치(m).
- `bLogCellPlans=true`면 칸별 상세(확률 탈락 roll, 배치 성공 위치, 후보 전부 실패 시 원인별 수·차단 대상, 실체화 차단 이유).
- 구조 변경: `IsShipPlacementValid`에 실패 원인 출력 인자, `EEnemySpawnPlacementFail`(일반 enum), `FEnemySpawnerDiagnostics`, `CountPlacementFail`, `LogDiagnostics`, `ON_SCOPE_EXIT`로 모든 종료 경로에서 요약 출력. 항구 복원 대기는 UpdateSpawner에서 직접 세어 건너뜀. 생성 규칙 자체는 바꾸지 않았다.
- 2·3차 PIE 로그(11:09, 11:11) 분석: 업데이트 루프는 돈다. 3차에서 출항 6초 뒤 `Planned cell=(-2,1) location=(-1651m,1403m)`(bLogCellPlans 반영) → 타이머·출항 후 bIsInHarbor=false·배 추적·칸 계산 정상. 단 이 PIE들은 진단 코드 빌드 전 바이너리다(`Started` 줄에 인스턴스 이름 없음, Diag 줄 없음). 3차 항해는 출항 후 약 40초(PIE 종료 11:12 전후)로 짧았고, 적 배치 칸은 1개였으며 플레이어와 약 1.4km 떨어져 생성 띠(450~800m) 밖이었다. `Started chance=35%`라 확률 1.0 변경은 그 인스턴스에 반영되지 않았다(PIE 중 Details 변경은 시작 로그에 안 나옴, 레벨 인스턴스 값이 BP 기본값을 덮는지도 확인 필요).
- Diag 줄에 `pawn=`(현재 조종 폰, 보행/배 구분), `trackedShip=`(항구 판정용 플레이어 배), `chance=`(현재 확률) 추가. `updates=`가 갱신 실행 횟수, `harbor=`가 입항 플래그.
- 헤더에 UPROPERTY 2개 추가 → 에디터 종료 후 전체 빌드 필요(Live Coding 금지).
- 다음 확인: 출항 후 Diag 줄에서 `enemyKnown`·`nearestEnemyPlan`·planFail/activation 값을 본다. `planFail(terrain/obstacle)`이 대부분이면 lastTerrain/lastObstacle 대상 이름으로 원인 판단 후 `MinWaterDepth`/`ShipClearanceRadius` 조정 또는 무시 대상 추가. 동작 확인만 빨리 하려면 BP에서 `CellSpawnChance=1`로 임시 시험.

## 2026-11-06 (6) — 적 함선 랜덤 스포너 `AEnemyShipSpawner` ✅ 코드, 빌드·레벨 배치·PIE 대기

- 사용자가 만든 `Public/Ship/EnemyShipSpawner.h`, `Private/Ship/EnemyShipSpawner.cpp`(UE 마법사 기본, Actor 부모)에 구현. 다른 파일은 수정하지 않았다(EnemyShipPawn·AIController·NavalCombatSubsystem·SeaBarrelSpawner·MainQuestManager 미변경, 훅 추가 없음). 설계 전문: 공유 노트 `enemy-spawner-design-2026-11-06.md`.
- 구조: 통 스포너와 같은 방식. 항차 시드(WorldSeed·GenerationVersion·VoyageIndex·칸 좌표)로 칸마다 적 유무와 위치가 결정적으로 정해진다(맵 전역 분포). 실제 액터는 플레이어 근처 칸만 만든다. 1초 갱신, 갱신당 칸 계산 최대 4개, 생성 최대 1척.
- 기본값(전부 Details 편집 가능): 칸 1000m(`CellSize=100000`), 칸당 확률 35%, 칸당 후보 12개, 동시 활성 `MaxActiveEnemies=2`(수동 배치 적 포함), 생성 450~800m, 화면 안이면 700m 이상(`VisibleSpawnDistanceRatio≈0.714`, 여유 20%, 선체 반경 30m), 정리 1200m, 적 간격 400m, 항구 금지 600m(PortArea 위치와 ArrivalArea 박스 기준), 수심 6m(중심+반경 15m 둘레 4점), 선체 여유 구 15m, `SpawnHeightOffset=0`, `bRestoreFullHealthOnReappear=true`.
- 생성: `SpawnActorDeferred`→`FinishSpawning`. 생성 위치가 `PostInitializeComponents`에서 Home으로 기록되고 AI는 자동 빙의. 생성 직전 수면 높이·동적 장애물(WorldDynamic/PhysicsBody/Pawn)을 다시 확인.
- 정리: 거리 1200m 밖이면서 AI 상태가 Idle·Recover인 관리 적만 정리. Engage·Chase·Return·Dead와 수동 배치 적은 제거하지 않는다. 정리 때 AI 컨트롤러도 함께 제거. 체력 기억 옵션(`bRestoreFullHealthOnReappear=false`)이면 정리 직전 체력을 칸 기록에 남기고 재등장 때 `UCombatComponent::CurrentHealth`에 넣는다.
- 격침: `UNavalCombatSubsystem::OnEnemyDestroyed` 구독(놓친 경우 갱신 때 IsShipDestroyed로 보완). 같은 항차에서 생성한 적이면 그 칸을 이번 항차에 다시 생성하지 않는다.
- 항구: 통 스포너와 같은 판정(플레이어 배와 PortArea.ArrivalArea 겹침, 방송 구독, 이어하기 항구 복원 중 보류, 전투 중이면 상태 변경 보류). 입항하면 Idle·Recover 관리 적 제거·생성 중지. 출항하면 남은 대기 적 정리 후 VoyageIndex+1, 칸 기록·격침 기록 초기화.
- 안전: 같은 월드에 스포너가 둘이면 뒤의 것이 멈춘다. EnemyShipClass 미지정·거리 순서 오류·칸 크기 부족이면 Warning 후 정지. 실행 중 시드/버전/칸 크기가 바뀌면 정지. 칸 기록 4096개 상한.
- 메인 퀘스트 Event02 조우 보장 생성은 사용자 결정으로 넣지 않았다. 기존 교전·격파 통보로만 진행.
- 검증: UE5.7 원문으로 HashCombine, FWaterBodyQueryResult(GetWaterPlaneDepth·IsInExclusionVolume) 확인. 적 파괴 통보는 OnShipDisabled 경로에서만 나오고 일반 Destroy로는 나오지 않음 확인. CRLF·UTF-8 유지. AI 빌드·UHT·PIE 없음.
- 다음 사용자 단계: 에디터 종료 → Development Editor/Win64 전체 빌드(새 UCLASS, Live Coding 금지) → LV_MainMap에 `EnemyShipSpawner` 1개 배치(위치는 수면 근처 아무 곳) → Details `Enemy Ship Class = BP_EnemyShipPawn` → 수동 배치 적의 Z와 수면 차이를 보고 `Spawn Height Offset` 조정 → 레벨 저장(읽기 전용이면 체크아웃) → PIE `[EnemySpawner]` 로그 확인.
- 남은 확인: 실제 생성 높이·부력 안정, 육지·얕은 곳 회피 정확도, 생성 빈도 체감, 입항 정리·재출항 새 배치, 격침 칸 재생성 없음, 교전 중 1200m 밖에서도 유지. 스포너 검증 후 수동 배치 1척 삭제(사용자).

## 2026-11-06 (6) — Niagara 모듈 추가 ✅ 코드, 전체 빌드 대기

- 사용자 체크아웃 후 `GameCapstone.Build.cs` PrivateDependency에 `"Niagara"` 추가. `ShipBase.cpp` `PlayCombatFXAtLocation`이 `UNiagaraSystem`이면 `UNiagaraFunctionLibrary::SpawnSystemAtLocation`(UE5.7 원문 시그니처 확인)으로 재생 → 아래 (5)의 "Niagara는 C++ 재생 생략·[CombatFX] 경고"는 폐기. 이제 `NS_*` 에셋도 슬롯만 채우면 재생. Niagara 플러그인은 엔진 기본 활성(.uproject 수정 없음, 팩 NS_ 에셋 존재).
- Build.cs 변경 → 에디터 종료 후 전체 빌드(프로젝트 파일 재생성은 보통 불필요하나 VS IntelliSense가 Niagara 헤더를 못 찾으면 Generate Project Files).

## 2026-11-06 (5) — 전투 이펙트·사운드 슬롯(발사·명중·물보라·파괴) ✅ 코드, 빌드·BP 지정·PIE 대기

- 수정 4개: `ShipBase.h/.cpp`, `CannonballProjectile.h/.cpp`. Build.cs·EnemyShipPawn·PlayerShipPawn 미변경. 새 파일·에셋 없음.
- 이펙트 슬롯 타입은 `UFXSystemAsset`(Cascade·Niagara 공통 부모). Cascade(`P_*`)는 C++이 `SpawnEmitterAtLocation`으로 바로 재생. Niagara(`NS_*`)는 Build.cs에 Niagara 모듈이 없어 C++ 재생 생략 + 에셋별 1회 Warning `[CombatFX]` → BP 이벤트에서 Spawn System at Location으로 재생하거나 Build.cs에 `"Niagara"` 추가(사용자 결정).
- 공통 재생: `AShipBase::PlayCombatFXAtLocation(static)` — 빈 슬롯 건너뜀, 소리는 `PlaySoundAtLocation`(감쇠 비면 사운드 자체 설정).
- ShipBase `Combat|FX`: `CannonFireEffect`, `CannonFireEffectScale=1`, `CannonFireSound`, `bPlayFireSoundPerMuzzle=false`(기본은 포문 중앙에서 1회), `ShipDestroyedEffect`, `ShipDestroyedEffectScale=3`, `ShipDestroyedSound`, `CombatSoundAttenuation`.
- ShipBase 이벤트(BlueprintNativeEvent, BP에서 재정의 시 Parent 호출하면 슬롯 재생 유지): `OnCannonVolleyFired(MuzzleLocations, FireRotation)` — SpawnVolley에서 실제 포탄이 생성된 포문만, 한 발 이상일 때 1회. `OnShipDestroyedFX(Location)` — HandleCombatDeath의 파괴 잠금 안, `OnShipDisabled()` 직전 1회(플레이어·적 공통). 적의 `OnEnemySinkingStarted`(OnShipDisabled 이후)는 침몰 전용 추가 연출(거품 등)에만 쓰고 폭발을 또 넣지 말 것 → 중복 방지.
- Cannonball `Projectile|FX`: `ShipHitEffect/Sound`, `WaterSplashEffect/Sound`, `OtherImpactEffect/Sound`, `ImpactSoundAttenuation`, `ImpactEffectScale=1`, `bDetectWaterImpact=true`, `WaterCheckInterval=0.05`. 이벤트 `OnCannonballImpact(ImpactType Ship/Water/Other, Location, Normal, HitActor)`.
- 동작 변경: OnHit → `HandleImpact`(1회 잠금 → 연출 → Ship이면 기존 피해 → Destroy). 연출이 피해보다 먼저라 격침 시 명중→폭발 순. **수면 감지 신규**: BeginPlay에서 발사 위치 수면을 질의할 수 있는 WaterBody를 찾고 0.05초 타이머로 `중심Z <= 수면Z`이면 물보라 후 포탄 제거(기존엔 바다를 통과해 수명 12초까지 날아감). 물 질의 실패/`bDetectWaterImpact=false`면 기존 동작. 물 액터가 포탄을 Block하면 OnHit에서 Water로 분류.
- 구매 팩 후보: 포연·폭발 `/Game/ShipCollection/ShipOfTheLine/Particle/P_Smoke`(Cascade, 팩 BP_EffectExplosionStartCannon/End가 쓰는 것), 물보라 `/Game/DreamscapeSeries/DreamscapeTower/Effects/P_WaterSplash`·`_Large`·`_Wide`·`_LargeWide`(Cascade), Niagara 대안 `NS_WaterSplash`(Dreamscape SharedResources), `NS_Damage`(Variant_Combat), 연기 `P_Thin_Smoke`, 불 `AncientTreasures/VFX/P_Fire_01a`. 소리: `Cannon_SFX_Start_Cue`, `Boom_SFX_END_Cue`(ShipOfTheLine/SFX/Cue). 물보라·피격 전용 소리는 프로젝트에 없음.
- 검증: UE5.7 원문으로 `SpawnEmitterAtLocation`·`PlaySoundAtLocation(Rotation 오버로드)`·`UFXSystemAsset`(Particles/ParticleSystem.h)·`GetWaterSurfaceInfoAtLocation`·`FRotationMatrix::MakeFromZ` 시그니처 확인. BOM/CRLF 유지 확인. AI 빌드·UHT·PIE 없음. 헤더 UPROPERTY/UFUNCTION/UENUM 추가 → 에디터 종료 후 전체 빌드 필요.
- 미구현 제안만: 재장전 완료음(LastFireTime+ReloadTime 경과 시 1회), 돛 펼침/접힘음(SetSailPower 단계 변화), 닻 사슬음(DropAnchor/RaiseAnchor), 피격 시 선체 화재 지속 이펙트(체력 비율 임계).

## 2026-11-06 (4) — 격침 위치 통 5개(골드 1) ✅ 코드, 빌드·BP·PIE 대기

- 사용자 결정: 통 5개("5개 정도"), 골드 포함. 반경 15m, 골드 1통 50~150(ItemID "gold", 교역품 아님 — InitializeGeneratedLoot가 강제), 나머지 적 전용 테이블(기본 밀 60·5~15, 천 40·2~8). 수명은 사용자 미결정 → **기본값 180초로 넣음**(0=무제한). 플레이어 배 침몰은 이번에 안 함.
- 구현(EnemyShipPawn.h/.cpp만): Enemy Ship|Wreck Loot — `WreckBarrelClass`(TSubclassOf<AFloatingBarrel>), `WreckBarrelCount=5`, `WreckScatterRadius=1500`, `WreckSpawnHeightOffset=200`, `WreckGoldBarrelCount=1`, `WreckGoldMin=50`, `WreckGoldMax=150`, `WreckLootTable`(TArray<FSeaBarrelLootEntry>, SeaBarrelSpawner.h 구조체 재사용), `WreckBarrelLifetime=180`. `OnShipDisabled`의 침몰 시작 직후 `SpawnWreckBarrels`: 원 안 균일 분포 위치, SpawnActorDeferred(Owner 없음) → `InitializeGeneratedLoot(Wreck_<적이름>_<n>)` → FinishSpawning → SetLifeSpan. 로그 `[EnemyShip] Wreck barrel ... item=.. xN`, `Wreck barrels spawned=n/5`. 클래스 미지정이면 경고만.
- 규칙: Owner가 SeaBarrelSpawner가 아니므로 항차 소진 기록·입항 정리와 별개, 저장 안 함(맵 재로드 시 사라짐). 회수는 기존 배 회수 경로(전투 중 허용). SeaBarrelSpawner 동작은 변경 없음(간격 검사에서 다른 통 위치로만 참고).

## 2026-11-06 (3) — 적 침몰 연출 ✅ 코드, 격침 위치 통 생성은 사용자 결정 대기

- 원문 조사: `ShipBase::HandleCombatDeath`가 돛·조향·닻 0, 충돌 off, 부력 비활성, 선체 물리 off, Actor Tick off, `SetLifeSpan(5)` 후 `OnShipDisabled`. 즉 지금은 제자리에 멈췄다가 5초 뒤 사라짐.
- 구현(적 전용, 타임라인/Tick 보간 방식): `AEnemyShipPawn::OnShipDisabled`에서 시작 위치·회전 기록 → `SetLifeSpan(SinkDuration+0.5)`로 5초 제거 대체 → 30Hz 타이머 `UpdateSinking`이 깊이(제곱 곡선)·좌우/앞뒤 기울기(사인 곡선, 방향 무작위)로 `SetActorLocationAndRotation(Teleport)`. 새 BP 값(Enemy Ship|Sinking): SinkDuration 6초, SinkDepth 1500cm, SinkRollDegrees 25, SinkPitchDegrees 10. 효과음·이펙트 연결 지점 `OnEnemySinkingStarted(SinkLocation)` BlueprintImplementableEvent(bgm 세션용). 로그 `[EnemyShip] Sinking`. 물리 기반(부력만 끄고 중력 낙하)은 충돌이 꺼져 있어 속도·자세 제어가 어려워 채택 안 함. 플레이어 배는 변경 없음.
- 격침 통(미구현, 결정 대기): `AFloatingBarrel::InitializeGeneratedLoot`(SpawnActorDeferred 전 호출)과 `FSeaBarrelLootEntry`(ItemID/Weight/Min/Max/bIsTradeGood) 구조체 재사용 가능. Owner가 SeaBarrelSpawner가 아니면 `TryCollect`가 항차 기록을 건드리지 않음. SeaBarrelSpawner는 자기 ActiveBarrels만 제거하고 다른 통은 간격 검사에만 사용 → 격침 통은 항차 소진·입항 정리와 자동으로 별개, 저장 대상 아님(맵 재로드 시 사라짐). 결정 항목: 개수·반경, 보상 테이블(Wheat/Cloth 기본 재사용 여부), gold 포함 여부, 수명 제한 여부, 플레이어 배 침몰 연출 적용 여부.

## 2026-11-06 (2) — 적 명중률 하향 + 5단계(전투 중 하선·입항 금지) + 6단계(패배·결과 화면·이어하기) ✅ 코드, 빌드·PIE 대기

- 직전 PIE(ForceMax 30,000,000 / MaxSpeed 2060·1850): 근접 감속·6초 간격·재접근·바람 정규화·격침 후 `target lost` 정상. 문제: 110~120m에서도 Fire당 Damaged 3~4, 600→0 약 1분. 관찰: Engage 중 side=0·deltaYaw 85~110·turn=1.00 40초 = 80m 밖 접근 모드에서 선회 반경 때문에 표적 주위를 도는 궤도(의도 아님) → `ApproachTarget`에 선회 감속(30° 초과부터, 90°↑ 40%) 추가.
- 명중률: `ShipBase::GetShipAccuracyMultiplier()` virtual(기본 1, 플레이어 불변) → `GetVolleySpreadHalfAngle`에서 `max((거리공식+보너스)×배수, min(그 값,15))`. 적 override `EnemyAccuracyMultiplier=0.6`. 110m 기준 명중률 78.5→47, 탄퍼짐 반각 1.5°→3.7°(115m 횡 반경 약 3m→7.4m) → 추정 Fire당 1~2발, 25×1.5/약 7초 ≈ 600 체력 약 2분. 포탄 피해 25는 그대로.
- 5단계: `NavalCombatSubsystem::IsPlayerInCombat()` 기준. `PlayerShipPawn::ExitShip` 맨 앞에서 차단(ClientMessage "전투 중에는 하선할 수 없습니다.", `[PlayerShip] Exit blocked`), 통 회수(HandleExitShip 앞부분)는 허용. `PortArea::RefreshOverlappingShips` 전투 중 새 입항 배를 VisitingShips에서 빼고 입항 처리·SetLastPort 자동 저장·OnPortEntered(상인·통 스포너)·MainQuest NotifyPortEntered 모두 보류(출항은 그대로), 안내 "전투 중에는 입항할 수 없습니다…", `[Port] Entry deferred (in combat)`. `HandleCombatStateChanged`(UFUNCTION, BeginPlay 구독/EndPlay 해제)에서 Combat ENDED 시 QueueOverlapRefresh → 영역 안이면 그때 입항. `MerchantNPC::HasShipInHomePort` 전투 중 false. `SeaBarrelSpawner::RefreshHarborState` 전투 중 항구 상태 갱신 보류(항차 오판 방지).
- 6단계: `NavalCombatSubsystem` — `OnPlayerDefeated`(BlueprintAssignable), `IsPlayerDefeated()`(Pure), `NotifyPlayerShipDestroyed`(1회, 패배 확정·로그 `Player DEFEATED`·지연 타이머), `ShowDefeatScreen`(첫 PC로 CreateWidget→AddToViewport(100)·커서·UIOnly), `ContinueFromLastSave(FailReason)`(BlueprintCallable, DoesSaveExist→GI.LoadFromSlot→OpenLevel LV_MainMap). `PlayerShipPawn::OnShipDisabled`가 통보, 새 BP 값 `DefeatWidgetClass`(Combat|Defeat), `DefeatScreenDelay=2.5`. 동시 격침도 패배(패배 판정은 승리와 경쟁하지 않음, 별도 승리 화면 없음 → 추가 불필요). GI `IsGameplaySaveWorld()`에 패배 시 false 추가 → 모든 진행 저장·인벤토리/재고 dirty 차단, 맵 재로드 시 서브시스템과 함께 해제.
- 수정 파일: ShipBase.h/.cpp, EnemyShipPawn.h/.cpp, EnemyShipAIController.cpp, PlayerShipPawn.h/.cpp, NavalCombatSubsystem.h/.cpp, PortArea.h/.cpp, MerchantNPC.cpp, SeaBarrelSpawner.cpp, StarizonGameInstance.cpp. BOM/CRLF 유지 확인. AI 빌드/PIE 없음.
- 사용자 WBP: `/Game/_Main/05_Widget/UI/WBP_DefeatResult`(부모 UserWidget) — 텍스트 "격침되었습니다", 버튼 `Btn_Continue` OnClicked → Get World Subsystem(NavalCombatSubsystem) → Continue From Last Save → 실패 시 Fail Reason 표시. BP_PlayerShipPawn Class Defaults → Combat|Defeat → Defeat Widget Class 지정.

## 2026-11-06 — 공통 바람 정규화·최고 속도 상한 + 적 AI 지나침/재교전 수정 ✅ 코드, 빌드·PIE 대기

- 배경(사용자 PIE, 적 forceMax=10,000,000): 플레이어 피격(600→325)·Recover 정상. 추진 thrust=sail×forceMax×wind에서 wind가 3.5~9.94(바람 Strength 10 원값 × 정렬도) → 속도 15~43m/s. `Return -> Engage (damaged) chase=30.0s` 직후 `Chase -> Return (chase time limit)` 4회 반복(추격 누적 미리셋). 근접 시 2290~2614cm/s로 지나침, 해역 경계에서 Engage↔Chase 반복.
- 바람 질문 답(원문/에셋 문자열): 코드에 바람 랜덤·변경 없음(ShipBase는 BeginPlay에서 첫 WindDirectionalSource를 캐시하고 Strength/회전을 읽기만). LV_MainMap에 WindDirectionalSource 1개, Strength 재정의 있음(값은 로그 역산 10: 최소 3.5=0.35×10, 최대 9.94≈10). 맵에 SetStrength/랜덤 노드 이름 없음. 로그의 3.5~9.99 변화는 **세기 아닌 정렬도(배 방향) 변화**.
- **ShipBase 편집(h/cpp)**: `ApplyWindModifier` = clamp(Strength/ReferenceWindStrength, 0, MaxWindStrengthRatio) × (MinWindAlignment + (1−MinWindAlignment)×정렬도). 정렬도 요 차이를 FindDeltaAngleDegrees로 정규화(±180 경계 버그 수정). 새 EditDefaultsOnly: `MaxSpeed=1500`(cm/s, Movement; 0=무제한; 90%부터 추진 선형 감소, 상한에서 0), `ReferenceWindStrength=10`, `MaxWindStrengthRatio=1.5`, `MinWindAlignment=0.3`(Wind). `GetForwardSpeed()`(BlueprintPure), `GetMaxSpeed()` 추가. **플레이어·적 공통 → 같은 ForceMax에서 추진 약 1/10.**
- EnemyShipPawn: 적 전용 `ApplyWindModifier` override와 `EnemyMinThrustRatio` 제거(공통 MinWindAlignment 0.3과 중복). 생성자 `MaxSpeed=1350`(플레이어 0.9배). 새 설정 BroadsideTargetSpeed 700, MinSteerSailPower 0.15, TerritoryExitMargin 3000, ReengageChaseGrace 10, ReturnReengageDistance 8000. 낡은 툴팁 3곳(ChaseTimeLimit/ReturnAcceptanceRadius/RecoveryHealthPerSecond) 현재 동작으로 수정. 진단 텍스트에 fwdSpeed/maxSpeed 추가.
- EnemyShipAIController: `SailForSpeed`(목표 속도 대비 부족분 비례, 최소 조향 돛~최대 돛), `ApproachTarget`(근접거리 2배 지점부터 BroadsideTargetSpeed까지 선형 감속), 현측 기동 목표 속도 700(60°↑ 선회 필요 시 60%), 지나침(표적 120°↑ 후방) → `bTurningBack` 저속 선회 재접근(90° 안 복귀 시 해제, 측면 재선택). Chase도 근접 시 현측 기동. Engage→Chase는 해역+여유 30m 초과 시. `GrantReengageGrace`: 피격 재교전·복귀 중 80m 근접 재교전(새 사용자 결정 ②)·복귀 중 해역 내 재교전 때 추격 누적을 `제한−10초` 이하로 되돌림. 복귀는 50m 안부터 감속. Move 로그에 homeToTarget, chase=누적/제한, turningBack 추가.
- 적 연사 수정(사용자 "딜레이 없이 날린다"): 원인 원문 확인 — ① 재장전이 현측별(`LastFireTimeLeft/Right`, ReloadTime 3초)이라 좌우를 번갈아 쏘면 더 자주 발사 ② `SpawnVolley`는 모든 포문을 동시에 생성 → 한 번 Fire에 `[PlayerShip] Damaged` 2~4줄 ③ 재장전 시각 기록 위치(생성 전)는 정상. 수정(적 전용, 플레이어 무영향): `EnemyVolleyCooldown=6초` 좌우 공통 쿨다운(게임 시간), `EnemyAimHoldTime=0.75초` 사거리·현측 조건이 연속 유지돼야 발사(조건 깨짐·현측 변경·쿨다운 중이면 다시 셈, `ON_SCOPE_EXIT`로 초기화). 포문 순차 발사는 사용자 지시("순차 발사는 하지마")로 미구현, SpawnVolley 그대로.
- PlayerShipPawn: `bLogSpeedDebug`(기본 true, Movement|Debug) → 조종 중 1초 간격 `[PlayerShip] Move fwdSpeed speed maxSpeed sail wind thrust forceMax`.
- 검증: 접근 지정자·이름 충돌(MaxSpeed는 레거시 ShipPawn에만 별도) 원문 확인, BOM(ShipBase 유지)/CRLF 확인. AI 빌드/UHT/PIE 없음.

다음 사용자 단계:
1. [ ] 에디터 종료 → Development Editor/Win64 전체 빌드(헤더 UPROPERTY 추가).
2. [ ] Force Max 재조정: 추진이 약 1/10이 되므로 기존과 같은 순풍 가속을 원하면 ×10(플레이어 1,000,000 시험값 → 10,000,000, 적 = 플레이어의 75%). 최고 속도는 MaxSpeed가 제한.
3. [ ] PIE: `[PlayerShip] Move`로 플레이어 순풍/역풍 fwdSpeed가 MaxSpeed 근처에서 멈추는지, 적 `[EnemyAI] Move`에서 근접 시 fwdSpeed 700 부근·지나치면 turningBack=1 후 재접근, `Return -> Engage (damaged|target close while returning)` 뒤 최소 10초 추격(`chase=20.x/30`), 경계에서 Engage↔Chase 반복 감소.

## 2026-11-05 종료 시점 요약 (문서 정리 세션)

- 근거 구분: **코드 작성** = 아래 (1)·(2) 절의 새 클래스 `AEnemyShipAIController`·`UNavalCombatSubsystem`, 수정 `EnemyShipPawn`(최소 추진 35%, `TryFireAtTarget` 현측 사격, 회복, 피격 통보, `ForceMax<=0` 경고), `CombatComponent::Heal`, `ShipBase.h`(`ApplyWindModifier` virtual), `PlayerShipPawn`(피격 로그). 로그 카테고리 `LogEnemyCombat` 하나.
- **사용자 PIE 확인**: 빙의, 해역 체류 감지, Engage→Chase→30초 후 Return→Idle, 재교전, `Combat STARTED/ENDED`, 우현 사격 로그.
- **미검증/미구현**: 적 이동(원인 추정 `BP_EnemyShipPawn` ForceMax=0, 사용자가 BP 값 조정 중), 플레이어 체력 감소 로그, Recover 회복, 5단계 전투 중 하선·입항 금지, 6단계 승패·패배 결과 화면→이어하기.
- 메인 퀘스트 연결은 코드상 완료: `NavalCombatSubsystem.cpp`가 교전 등록 시 `UMainQuestManager::NotifyEnemyEngaged`, 격파 시 `NotifyEnemyShipDestroyed`를 호출한다(원문 확인). SystemManager 노트의 "미연결" 문구는 이 연결로 대체됐다.
- 효과음: `ShipBase`/`CannonballProjectile` 사운드 UPROPERTY는 아직 추가하지 않았다(조사만, 공유 노트 audio-plan). 소스의 사운드 사용처 0건.
- 주의: 새 UCLASS 추가 후 Live Coding 상태로 맵을 열면 크래시 → 에디터 종료 후 전체 빌드로 해결.

## 2026-11-05 (2) — 적 함선 AI 3단계(현측 사격·최소 추진) + 4단계(회복) ✅ 코드 작성, 빌드·PIE 대기

- 전제: 1·2단계 사용자 PIE 통과(Possessed / Idle→Engage / Engage→Chase / Chase→Return(30.0s) / Return→Idle / 재교전, NavalCombat STARTED·ENDED 정상, 조향 부호 정상, 바람 때문에 느림).
- **ShipBase 편집 완료**: `Public/Ship/ShipBase.h`의 `float ApplyWindModifier();` → `virtual float ApplyWindModifier();`(주석 1줄 갱신). `ShipBase.cpp`는 수정 없음. 효과음 세션은 이 위에서 이어서 수정.
- `CombatComponent`: `float Heal(float Amount)` BlueprintCallable 추가 — 사망/비정상/0 이하 무시, MaxHealth 상한, 실제 회복량 반환(부활 없음).
- `EnemyShipPawn`: 설정 추가 PreferredBroadsideDistance 5000, BroadsideAngleAdjust 30, EnemyMinThrustRatio 0.35, EnemyFireRange 20000, FireArcHalfAngle 25, MinAimPitch -10, MaxAimPitch 30(전부 시험값).
  - `ApplyWindModifier` override: `Max(부모 값, EnemyMinThrustRatio × 바람 Strength)`. 바람 액터가 없으면 부모 값 그대로(0). 플레이어 배 무영향.
  - `TryFireAtTarget(Target)`: 수평 사거리 → 표적 좌/우 판정(ActorRight 내적) → 해당 현측 `CanFireLeft/Right`(기존 ReloadTime 3초) → 포탄 CDO `GetInitialSpeed/GetProjectileGravityScale`로 저각 탄도 앙각 계산 + 표적 수평 속도로 2회 예측 → 현측 정면(선체 ±90°)에서 FireArcHalfAngle 이내일 때만 `FireCannonLeft/Right(AimOffset)`. AimOffset = 목표 회전 − 포문 컴포넌트 회전(포문이 BP에서 어느 쪽을 보든 동작). 탄퍼짐은 기존 GetVolleySpreadHalfAngle + 적 레벨 보너스 그대로. 로그 `[EnemyShip] Fire enemy=.. side=.. dist=.. pitch=.. offset=..`. 포탄 InitialSpeed 0이면 경고.
  - `RestoreEnemyHealth`, `IsEnemyHealthFull` 추가.
- `EnemyShipAIController`: 상태 `Recover` 추가. Engage에서 EngageHoldDistance(80m) 안이면 `SteerForBroadside`(표적 방위 ±90° 중 덜 도는 쪽, 유지 거리보다 멀면 최대 30° 안쪽·가까우면 바깥쪽, 돛 EngageHoldSailPower) 밖이면 접근. Engage·Chase 모두 매 판단 `TryFireAtTarget`. Home 도착 시 체력이 깎였으면 `Recover`(정지, RecoveryHealthPerSecond×dt 회복, 만피 → Idle "fully recovered"), 아니면 Idle. Recover 중 해역 체류/피격 시 Engage. 체류 감지는 `UpdateDwellDetection`으로 Idle/Recover 공유.
- 로그 카테고리 통일(사용자 요청): `LogEnemyCombat` 하나. `DECLARE_LOG_CATEGORY_EXTERN`은 `Public/Ship/NavalCombatSubsystem.h`, `DEFINE_LOG_CATEGORY`는 `NavalCombatSubsystem.cpp` 한 곳. 기존 `LogEnemyShipAI`/`LogNavalCombat` STATIC 정의 제거, EnemyShipPawn.cpp의 `LogTemp` 8곳 교체. 메시지 접두사 `[EnemyAI]`/`[NavalCombat]`/`[EnemyShip]`는 유지. Output Log Filters → Categories에서 LogEnemyCombat만 켜거나 검색창에 접두사 입력.
- 회귀 보고(3·4단계 빌드 후, 사용자 "적 배가 안움직이는데 회전만 하고 나한테 안와"): 로그 미수령 상태에서 코드 점검. 추진 하한은 `Max(부모, 하한)`이라 추진을 줄일 수 없고, 닻은 AI가 건드리지 않음(기본 풀림), 80m 밖 접근 경로는 2단계와 동일. 유력 원인(추정): ① 80m 안 현측 기동이 표적 방위 ±90° 중 가까운 쪽을 **매 판단 다시 골라**, 뱃머리가 표적을 향하면 두 후보가 동률이라 좌우 목표가 번갈아 바뀜 → 제자리 회전 ② 현측 기동 돛 0.3 × 바람 보정으로 추진이 거의 없는데 조향 토크는 바람과 무관해 회전만 남음. 수정: 현측 쪽(`BroadsideSide`)을 기동 진입 시 한 번만 고르고 유지(상태 변경·접근·추격 시 초기화), `EngageHoldSailPower` 기본 0.3→0.6. 진단 추가: `[EnemyAI] Move state dist desiredYaw deltaYaw side sailTarget sail turn wind hasWind thrust forceMax anchorUp speed` 1초 간격(`bLogMovementDebug`, `MovementDebugInterval`), 발사 분리 시험용 `bEnableFiring`(컨트롤러 BP/기본값, Enemy AI|Debug). 발사 포탄이 선체 물리와 부딪혀 회전시키는 가능성은 미확인 → bEnableFiring=false로 분리 확인.
- 회귀 원인 확정에 가까운 근거(사용자 PIE 로그 + 에셋 문자열): 추격 30초 뒤 `Chase -> Return` 직후 바로 `home reached` → 추격 중 사실상 이동 0. `ShipBase::ForceMax` C++ 기본값은 **0**(EditDefaultsOnly)이고, `BP_PlayerShipPawn.uasset`에는 `ForceMax`·`TurnTorqueStrength` 재정의 이름이 있으나 `BP_EnemyShipPawn.uasset`에는 없음 → 적 추진력 0, 조향 토크(기본 10)만 동작 = "회전만". 코드 수정 아님, **사용자 BP 설정**: 적 BP Class Defaults → Movement의 Force Max/Turn Torque Strength(필요 시 Force Apply Offset Z 등)를 플레이어 BP 값과 같게. 재발 방지로 `BeginPlay`에 `ForceMax<=0` 경고 추가. 로그의 발사 offset Y≈90은 포문이 선체 전방을 보기 때문(보정식이 처리, 정상). 추격 중 165m 발사(offset Y 114.85)는 현측 ±25° 경계 안이라 의도된 동작.
- 플레이어 피격 확인 로그(사용자 "맞긴 한 것 같은데 체력 감소 확인 못함"): `APlayerShipPawn::ApplyDamage_Implementation` override(public) 추가 → Super 후 `[PlayerShip] Damaged amount=.. health=전 -> 후 / 최대 destroyed=.. ship=..`를 LogEnemyCombat에 출력. PlayerShipPawn.cpp에 `Ship/NavalCombatSubsystem.h` include. 공격자는 IDamageable::ApplyDamage(float)에 정보가 없어 미출력(필요 시 6단계에서 포탄 Owner 전달 검토).
- 미구현: 5단계(전투 중 하선·입항 잠금), 6단계(승패·패배 결과 화면·이어하기 재사용). 폭발/침몰 연출 후속.
- 검증: 접근 지정자(ShipBase protected 멤버를 자식에서 사용) 원문 확인, BOM(ShipBase/CombatComponent 유지)/CRLF 확인. AI 빌드/UHT/PIE 없음.

다음 사용자 단계:
1. [ ] 에디터 종료 → Development Editor/Win64 전체 빌드(헤더 변경).
2. [ ] `BP_EnemyShipPawn`: ProjectileClass(BP_Cannonball), LeftCannonPoint/RightCannonPoint 위치(좌우 현측), CannonMuzzleOffsets 확인. Enemy Ship|AI Settings 값 확인.
3. [ ] PIE: 근접 시 적이 옆으로 돌아 현측을 보이는지 → `[EnemyShip] Fire ... side=Left|Right` 3초 간격 → 플레이어 배 피격(체력 감소). 역풍에서도 적이 움직이는지(하한). 적을 깎은 뒤 이탈 → 30초 → `Return -> Recover (home reached)` → `Recover -> Idle (fully recovered)`. Recover 중 접근/피격 시 재교전.
4. [ ] 포탄이 짧거나 길면 `pitch`/`dist` 로그와 함께 보고(탄도식 vs 실제 포탄 차이 조정).

## 2026-11-05 — 적 함선 AI 1·2단계(빙의·접근·추격·복귀) ✅ 코드 작성, 빌드·PIE 대기

- 사용자 확인 전제: 적 BP 배치·부력·플레이어 포탄 피격·제거는 이미 사용자 확인 완료(10-28 절의 '대기' 항목은 다시 하지 않음). 폭발/침몰 연출은 후속.
- 확정 규칙: 패배=결과 화면 후 기존 이어하기(LoadFromSlot+OpenLevel LV_MainMap), 동시 파괴=패배 / 복귀 중 피격 시 재교전 허용, 추격 30초 누적은 Home 도착 전 리셋 안 함 / 전투 중 통 회수 허용, 하선·입항만 금지 / 적 명중률은 적 레벨만.
- 방식: C++ AIController 상태기계(BT 미사용). 팀원 `BT_Enemy01`/`Enemy01`(07_kimgasun)은 Wait·Loop 골격뿐이고 참조처가 없어 건드리지 않음.
- 새 파일(사용자 생성, AI 작성): `Public|Private/Ship/EnemyShipAIController` (`AAIController`), `Public|Private/Ship/NavalCombatSubsystem` (`UWorldSubsystem`). UTF-8(BOM 없음, EnemyShipPawn과 동일)/CRLF.
- `AEnemyShipAIController`: 상태 Idle/Engage/Chase/Return/Dead. 0.2초 타이머 판단. Home 중심 `TerritoryRadius` 안에 플레이어 배가 `DetectDwellTime` 연속 체류 → Engage(접근, `EngageHoldDistance` 안에서는 저출력). 해역 밖 → Chase(`ChaseElapsed` 누적, `ChaseTimeLimit` 초과 시 Return, 재진입 시 Engage). Return 중 해역 내 대상/피격 → Engage. Home `ReturnAcceptanceRadius` 도착 → 정지·누적 초기화·Idle. 조향은 `Turn(각도차/SteeringFullAngle)` + `SetSailPower`(돛 0이면 조향 토크도 없음 — 기존 ShipBase 규칙). 로그 `[EnemyAI] Possessed ...`, `[EnemyAI] State A -> B (이유)`.
- `AEnemyShipPawn` 변경: 생성자에서 `AIControllerClass=AEnemyShipAIController`, `AutoPossessAI=PlacedInWorldOrSpawned`. AI 설정 추가(TerritoryRadius 15000, DetectDwellTime 2, ApproachSailPower 1, EngageHoldDistance 8000, EngageHoldSailPower 0.3, ReturnSailPower 0.6, SteeringFullAngle 45 — 모두 시험값). `ApplyDamage_Implementation` override로 생존 시 AI에 피격 통보. `OnShipDisabled`에서 AI 정지 + 서브시스템 `NotifyEnemyDestroyed`.
- `UNavalCombatSubsystem`: Game/PIE 월드만. 교전(Engage/Chase) 함선 집합, `IsPlayerInCombat()`/`GetEngagedEnemyCount()` BlueprintPure, BlueprintAssignable `OnCombatStateChanged(bool)`, `OnEnemyEngaged(Enemy)`, `OnEnemyDestroyed(Enemy)`. 등록 시 `UMainQuestManager::NotifyEnemyEngaged`, 격파 시 `NotifyEnemyShipDestroyed` 호출(메인 퀘스트 세션 요청 연결). 로그 `[NavalCombat] Engaged/Disengaged/Enemy destroyed/Combat STARTED|ENDED`.
- ShipBase/CombatComponent/PlayerShipPawn/PortArea/MerchantNPC/SeaBarrelSpawner는 이번에 수정하지 않음. 공격(현측 사격)·회복·하선/입항 잠금·승패는 미구현.
- 검증: 로컬 UE5.7 헤더로 `DoesSupportWorldType`(protected virtual), `FindDeltaAngleDegrees`, APawn 자동 AI 빙의 조건 확인. CRLF 확인. AI 빌드/UHT/PIE 없음.

- 새 UCLASS 추가 후 Live Coding 상태로 맵을 열면 크래시, 전체 빌드로 해결.
- 사용자 PIE 중간 결과(11-05): 1단계 통과 `[EnemyAI] Possessed controller=EnemyShipAIController_0 ship=BP_EnemyShipPawn_C_1 ... territory=15000`. 교전 시작 통과 `Idle -> Engage (target dwelled in territory)`, `[NavalCombat] Engaged ... count=1`, `Combat STARTED`. 조향 부호 정상(사용자: "방향은 틀고 있는데 바람이 강해서 그런지 느리네"). Chase·30초 복귀·Idle 복귀는 사용자 확인 중.
- 3단계 준비(미구현): 적 최소 추진 하한. 추진력=`Forward*CurrentSailPower*ForceMax*ApplyWindModifier()`이고 ApplyWindModifier=바람 Strength×정렬도(바람 액터 없으면 0)라 역풍에서 0에 가까움. 추천 A: `ShipBase.h`의 `float ApplyWindModifier();`에 `virtual`만 추가(cpp 무변경) → EnemyShipPawn override `Max(Super, EnemyMinThrustRatio × 바람 Strength(없으면 기준값))`. 플레이어 배 무영향. 대안 B: ShipBase 무수정, EnemyShipPawn::Tick에서 부족분 힘을 추가(ShipBase 추진 코드 중복이라 비추천). ShipBase.h는 효과음 세션도 수정 예정이므로 편집 직전 원문 재확인.

다음 사용자 단계:
1. [ ] 에디터 종료 → Development Editor/Win64 전체 빌드(헤더 변경, Live Coding 불가).
2. [ ] `BP_EnemyShipPawn` Class Defaults: Pawn → Auto Possess AI = Placed in World or Spawned, AI Controller Class = EnemyShipAIController 확인(BP에 Disabled가 저장돼 있으면 C++ 기본값이 안 먹음). Enemy Ship|AI Settings 값 확인.
3. [ ] PIE: `[EnemyAI] Possessed` 1회 → 해역 진입 2초 후 `Idle -> Engage` + `[NavalCombat] Combat STARTED` → 적이 접근 → 해역 이탈 시 `Engage -> Chase` → 30초 뒤 `Chase -> Return` → Home 도착 `Return -> Idle` + `Combat ENDED`. 원거리 피격 시 `damaged` 교전. 격파 시 `Dead` + `Enemy destroyed` 1회.
4. [ ] 역풍 방향으로 추격·복귀가 안 되면 보고(바람 정렬 추진 문제 → 3단계에서 적 최소 추진 검토). 조향 방향이 반대면 보고(Turn 부호).
5. [ ] 이후 3단계: 현측 정렬 + 좌우 발사(ShipBase 수정 가능성, 효과음 세션과 순서 조율).


- 파일 역할: `Public/Ship/EnemyShipPawn.h`는 적 전용 체력·레벨·후속 AI 설정과 BP 조회를 선언하고, `Private/Ship/EnemyShipPawn.cpp`는 최초 초기화·독립 명중률·준비/파괴 로그를 구현한다. 사용자 생성 파일만 편집했고 다른 C++ 파일은 변경하지 않았다.
- `AShipBase` 상속으로 선체·돛·부력·포문·함포·피해와 이전 1회 파괴 처리를 사용한다. 자체 사망 bool/피해 함수를 중복하지 않고 `IsShipDestroyed`와 `OnShipDisabled`를 사용한다. 시작 상태는 자동 플레이어/AI 빙의 Disabled, 적 레벨0(보너스0), 최대/시작 체력600이다.
- `PostInitializeComponents`: 게임 월드 최초1회 잠금 → 최대HP/레벨/AI 설정 유효성 보정 → HomeTransform 저장 → 살아 있는 Combat의 초기 HP 적용 → 부모 호출. 이후 base 사망 구독과 APawn 자동 빙의가 실행된다. 중복 초기화로 HP/Home을 갱신하지 않고 이미 사망/정지/제거 중인 배를 되살리지 않는다. Home은 배치/생성 완료 시점이며 이후 BP BeginPlay 텔레포트나 항해로 자동 변경되지 않는다.
- BP 조회: `GetEnemyCurrentHealth`, `GetEnemyMaxHealth`, `GetEnemyHealthRatio`, `HasHomeTransform`, `GetHomeTransform`. 실제 체력 원점은 CombatComponent 하나이며 비율은 유효한 숫자와 양수 분모일 때만0~1로 반환한다. 편집기 미리보기는 실행 초기화를 하지 않으므로 BP의 EnemyMaxHealth와 런타임 실제 HP 적용 시점을 구분한다.
- `GetShipAccuracyBonus`는 적 레벨만 Combat.GetAccuracyBonus에 전달하며 음수는0, 기존 보너스 상한20을 사용한다. 플레이어 GI/진행도를 읽지 않는다. `BeginPlay`의 `[EnemyShip] Ready`와 `OnShipDisabled`의 `[EnemyShip] Destroyed` 로그, 선체 메쉬/물리 설정 누락 경고를 추가했다. 사망 이벤트가 시작 중 호출되면 Ready 로그는 생략한다.
- AI 준비 설정은 값만: ChaseTimeLimit30초, ReturnAcceptanceRadius1000cm(10m), RecoveryHealthPerSecond15. 미확정 시험값이며 현재 추격/회복 타이머·복귀 조종·공격 판단은 없다. 죽은 적의 재생성은 새 액터이며 생존한 적의 복귀 후 회복과 구분한다.
- 검증: 실제 Enemy/ShipBase/Combat 함수10개 추출 독립 clang++13시나리오 통과. 초기화 순서/반복/사망/편집기·null월드, 잘못된 설정, 초기 자동빙의 콜백 중 치명타, 체력 비율, 독립 적 명중률을 확인했다. Unreal 월드/델리게이트/물리는 스텁이므로 Unreal 빌드/UHT/PIE·부력·BP 연결은 미검증이다. 실제 코드 리뷰와 UTF8/BOM/CRLF/각 코드줄 한국어 윗주석도 확인했다.
- 관련 경로 점검: PortArea 입항 판정, GI 플레이어 배 복원, SeaBarrelSpawner 주변 배 추적은 APlayerShipPawn을 사용한다. 새 적 클래스는 AShipBase 직계 자식으로 이 플레이어 배 검색에 포함되지 않는다. 해당 기존 파일은 변경하지 않았다.
- 외부 백업/검사: `C:/Users/user/.codex/.chatgpt-projects/g-p-6aa3c5ba26a88191bff8420b0384995b/enemy-ship-base-before-20261028-023538/`. 기존 Enemy2파일/문서3파일 백업, `enemy_probe.py`, `enemy-probe/result.txt`, 추출 함수 SHA256 기록. 개인 검증 자료이며 Perforce 프로젝트 신규 파일이 아니다.

다음 사용자 단계:
1. [ ] 에디터 종료 후 Development Editor/Win64 전체 빌드. 이전 공통 전투 수정의 빌드 성공도 아직 별도 보고받지 않았으므로 여기서 함께 확인한다.
2. [ ] EnemyShipPawn 기반 `BP_EnemyShipPawn` 생성. 새 BP에 HullMesh/SailMesh, 물리·충돌, 부력 폰툰을 지정한다. 기존 플레이어 배 BP의 에셋 설정이 C++ 상속만으로 복사되지는 않는다.
3. [ ] 좌우 포문/ProjectileClass 및 필요한 이동 값을 기존 배 설정을 참고해 준비한다. AI가 없으므로 이 단계에서는 자동 발사하지 않는다.
4. [ ] 바다에 한 척 배치해 Ready 로그의 체력600/600, 자연스러운 부유, 플레이어 포탄 피해, 파괴 로그1회와 기존 포탄 후속 피해를 확인한다.
5. [ ] 시험 후 EnemyShipAIController/BT/해역 관리자를 만들어 실제 표적/추격/복귀/회복을 연결한다. 전투 중 하선·입항 금지/동시파괴 플레이어 패배/게임오버·복귀도 후속이다.

같이 볼 것: [CLAUDE.md](../../CLAUDE.md), [AI_HANDOFF.md](../../AI_HANDOFF.md). 아래 기록은 각 날짜의 이전 상태다.

## 2026-10-27 — 적 함선 선행 전투 결함 수정 ✅ 완료 했음 (코드), 빌드·PIE 대기

- 범위: Public/Private의 `Ship/CombatComponent.h/.cpp`, `ShipBase.h/.cpp`, `PlayerShipPawn.h/.cpp` 6개 기존 파일. 새 파일/적 함선/BT/BP/맵 생성 없이 사용자가 지적한 선행 결함을 수정했다.
- `CombatComponent`: 0/음수/NaN/무한대 피해 거부, 과다 피해는 체력0 하한. 최초 체력 소진 전에 `bIsDead`를 잠가 native/BP 콜백 재진입에도 사망 알림 한 번. native `OnDeath`를 먼저 알리고, 소유자가 여전히 유효하고 파괴 중이 아닐 때만 기존 `IDamageable::Execute_OnDestroyed`를 호출한다. `IsDead()`는 BP 순수 조회이며 부활 API는 이번 범위가 아니다.
- `ShipBase`: 피해는 유효 Combat에 위임만 하므로 중복 파괴 호출/null 역참조가 없다. `PostInitializeComponents`에서 `Super`보다 먼저 native 사망을 구독하여 APawn 자동 AI 빙의 중 콜백에도 정지가 연결된다. `HandleCombatDeath`가 one-shot 잠금 → 돛/조향0·닻Stop → 충돌off·부력 활성화 차단/틱off·물리off → ActorTickoff·기존 LifeSpan5초 → `OnShipDisabled` 순으로 처리한다. BP Parent 누락에도 필수 정지가 수행되며 Parent 중복 호출도 무시한다.
- 발사/조작: `IsShipDestroyed`는 정지 잠금·컴포넌트 사망·액터 제거 상태를 합친다. 좌우 재장전 검사/SpawnVolley 진입/각 포탄 생성에 생존 조건을 추가했다. 포탄 SpawnActor 콜백에서 함선이 죽으면 아직 생성하지 않은 포문은 중단하고 생성된 포탄은 유지한다. 재장전 시각은 SpawnVolley 전에 기록한다. 기본 ReloadTime3초는 유지했다. 돛·조향·닻·부모/자식 Tick에도 가드가 있다.
- `PlayerShipPawn`: `OnShipDisabled`에서 조준·궤적·숨긴 선체·통 안내를 즉시 정리하고, 표시 콜백으로 액터가 제거되면 후속 조준 BP 알림은 생략한다. 사망 후 새 조준·승하선·통 회수/대상 탐색을 막는다. 생존 중 기존 조종·통 회수·일반 하선 규칙은 유지했다.
- 명중률: `ShipBase::GetShipAccuracyBonus`는0, 플레이어 배 override만 GI.GetCombatLevel→Combat.GetAccuracyBonus를 사용한다. 기존 거리별 기본 명중률, 최대20 레벨 보너스, 동일한 조준 예측/실제 탄퍼짐 계산은 유지한다. 적 함선의 별도 보너스는 후속 subclass에서 정한다.
- 검증: 최신 실제 함수18개 추출 회귀17시나리오 + 실제 SpawnVolley 본문을 사용한 발사중사망1시나리오가 독립 clang++에서 통과했다. 검사 스텁으로 Unreal 객체/월드/물리를 대체했으므로 UHT·에디터·PIE·BP 연결 확인으로 확대하지 않는다. UE5.7 API 원문/독립 리뷰/최종 diff·UTF8 BOM/CRLF·한국어 각 줄 위 주석 검사를 통과했다.
- 외부 백업/검사: `C:/Users/user/.codex/.chatgpt-projects/g-p-6aa3c5ba26a88191bff8420b0384995b/ship-combat-before-20261027-224708/`. 기존9파일 백업, `combat_probe.py`, `volley_probe.py`, `combat-probe/result.txt`, `combat-probe/volley-result.txt`, 추출 함수 SHA256 기록. 이 경로는 개인 검증 자료이며 Perforce 프로젝트 신규 파일이 아니다.
- 아직 미구현: 플레이어 패배 화면·탑승 캐릭터 복구·리스폰, 적 함선/AI/해역 스폰, 추격/복귀/회복, 전투 중 하선·항구 논리 입항 잠금. 파괴된 배에서 하선을 막는 가드와 전투 중 하선 잠금은 별개다. 이미 비행 중인 포탄은 종료/발사자 사망 여부와 무관하게 유효 상대에 기존 피해를 전달한다.

다음 사용자 확인:
1. [ ] 에디터 종료 후 Development Editor/Win64 전체 빌드와 BP 컴파일/저장.
2. [ ] 살아 있는 배의 조준·좌우 발사·재장전·항해·통 회수·하선 회귀.
3. [ ] 치명타와 반복 피해에서 파괴 이벤트 한 번, 파괴 시 조준선/통 안내 즉시 제거, 추가 발사/조작 차단.
4. [ ] 발사한 배가 파괴되어도 이미 날아간 포탄이 유효한 상대에게 피해를 주는지 확인.
5. [ ] 확인 후 새 EnemyShipPawn부터 만들고 위 미구현 전투 규칙을 단계별 연결.

같이 볼 것: [CLAUDE.md](../../CLAUDE.md), [AI_HANDOFF.md](../../AI_HANDOFF.md). 아래 기록은 각 날짜의 이전 상태다.

## 2026-10-10 마무리 — 통 부유 확인·배 회수 범위 조정, 다음은 절차 생성

- 사용자 전체 빌드 성공 보고 후 통의 Water 부력이 “잘뜨고”라고 확인됐다. 통 범위를 더 넓히기 위해 배 `BarrelPickupArea`의 Box Extent를 조정하도록 안내한 뒤 “되는거 같아”라고 보고했다. 범위 조정은 사용자 잠정 확인이며 정확한 지급·중복·저장·하선 전체 회귀 성공으로 확대하지 않는다.
- 안내한 시험값 `Box Extent=(1000,800,400)`cm는 중심에서 각 방향으로의 반크기다. 실제 BP/인스턴스 저장값을 읽어 확인하지 않았고, C++ 기본 `(700,500,400)`은 변경하지 않았다. 사용자 선체에 맞춰 위치와 폭을 조절하는 값을 계속 사용한다.
- 표시 방법: 통 `PickupSphere`와 배 `BarrelPickupArea`의 `Hidden in Game`을 해제하면 각 감지 형상을 볼 수 있다. 배 박스는 NoCollision이며 코드는 그 형상으로 명시적 검색을 하므로 전체 `show collision`만으로 해당 범위 표시를 가정하지 않는다. 검증 후 숨김 복구를 안내했으며 완료 여부는 미확인이다.
- 통의 감지 구체 크기는 메쉬 bounds에서 자동 갱신되므로 회수 거리는 배 박스에서 조절한다. 기존 물리 부력·비충돌·회수 우선 분기 코드는 이번 마무리에서 변경하지 않았다.
- 다음 작업은 작은 해역의 시드 기반 생성/랜덤 보상 → 배 주변 해역 활성화/정리 → 소진 ID와 인벤토리 동시 저장이다. 하선 중에도 실제 플레이어 배를 기준으로 활성 구역을 유지할 정책을 함께 구현한다. 정확한 단일 지급·연타·통 없음 하선·ESC와 종료/이어하기 검증은 남긴다.
- 사용자가 오늘은 마무리하고 다음에 이어가기로 했으므로 기존 문서만 갱신했다. 상세 재개 순서는 [Items 작업 노트](../Items/_WorkLog.md)와 [통 설계](../../StarizonLight_해상_통_회수_절차생성_설계_v1.md)를 따른다. 아래 기록은 각 작업 당시 상태다.

## 2026-10-10 — 배에서 통 회수 우선 처리 ✅ 완료 했음 (코드), 빌드·PIE 검증 대기

- 사용자 생성/체크아웃 완료 보고와 네 소스의 쓰기 가능 상태 확인 후 `FloatingBarrel` 및 `PlayerShipPawn`을 수정했다. 새 작업 노트 생성은 사용자 별도 허용을 받았다. Perforce CLI 연결은 기본 서버 이름 해석 실패로 확인하지 못했으며 체크아웃/submit/속성 변경은 수행하지 않았다.
- `BarrelPickupArea` 박스를 배 루트에 추가. 기본 Box Extent=(700,500,400)cm는 반크기이며 실제 선체에 맞춰 BP에서 위치·크기를 조정한다. 박스는 NoCollision/이벤트 없음으로 표시·범위 계산만 담당한다. 통의 WorldDynamic/QueryOnly 구체를 `OverlapMultiByObjectType`으로 조회한다.
- 0.15초마다 유효한 가장 가까운 통을 선택하고 입력 시 다시 조회한다. 회수 순간에도 박스와 구체의 실제 겹침을 검증하며, 기본으로 수면보다 150cm 높은 Visibility 경로 검사로 벽 등 가림을 검사한다. 필요 시 `Require Clear Barrel Path`를 조정할 수 있으나 실제 맵 충돌 설정부터 확인한다.
- 기존 `IA_Interact(Started) → HandleExitShip` 연결을 유지했다. 유효한 통이 있으면 네이티브 TryCollect 뒤 반환하므로 회수와 하선이 동시에 실행되지 않는다. 지급 실패도 해당 입력은 소비한다. 직전 안내 대상이 방금 사라졌다면 그 입력으로 갑자기 하선하지 않고 다음 입력을 요구한다. 대상이 없으면 기존 ExitShip을 호출한다.
- `GetCurrentFloatingBarrel`, `GetBarrelInteractionText`, `OnBarrelTargetChanged(NewTarget, PromptText)`를 BP에 공개했다. 파괴된 약한 참조도 이전 대상 존재 여부를 별도로 기억해 숨김 이벤트를 보낸다. UnPossessed/EndPlay에서도 대상을 지운다. WBP_InteractPrompt 에셋/배선은 사용자 후속 작업이다.
- 회수는 플레이어가 조종 중일 때만 가능하며 항구 복귀 보류 중에는 제외한다. 기존 이동/카메라/전투/BoardShip/ExitShip 본문은 유지했다. 보행·수영 통 회수, 절차 생성, 통의 소진 상태 저장은 이번 범위가 아니다.
- 로컬 UE 5.7 API, 선언/정의, 기존 함수 변경 범위, 소진 잠금과 인벤토리 동기 알림 순서, 파일 인코딩/줄바꿈을 정적으로 점검했다. AI 빌드/UHT/PIE는 하지 않았다.
- 다음: 사용자 전체 Editor 빌드/재시작 → C++ 상속 BP에 통 메쉬 설정 → 배 회수 박스 크기 조정 → 두 통 회수/하선/ESC 시험 → 안내 UI 연결. 상세 설정과 시험 항목은 [Items 작업 노트](../Items/_WorkLog.md).

## 2026-10-05 작업 계획 — 인벤토리 UI 마무리와 해상 회수 루프

- 기록일 2026-10-04. 사용자는 오늘 UI 작업을 종료하고 내일 남은 문제·골드 표시·바다의 통 획득을 연결해 플레이 반복을 만들기로 했다. 이 절은 계획이며 새 획득 코드/에셋 구현이나 AI 빌드·PIE는 수행하지 않았다.

### 내일 진행할 해상 회수 최소 범위

1. [ ] UI 선행 작업: **퀘스트 ESC 충돌은 2026-10-04 사용자 완료 확인으로 처리했다. 내일은 골드 표시부터 진행한다.** ESC는 공통 BP_StarizonPlayerController에 있으며 배 조종 중 메뉴 입력은 회수 기능 연결 후 회귀 확인한다. 기존 ESC 충돌 수정 자체를 미완료로 다시 요구하지 않는다.
2. [ ] 기존 통/박스 메쉬와 관련 BP 존재 여부를 확인한다. 필요한 새 클래스/에셋은 경로와 역할을 정해 사용자가 생성한다. 수면에 수동 배치한 통 한 종류부터 시작하고 내용물 ItemID/Quantity를 인스턴스에서 설정한다. 초기 품목은 Wheat/Cloth 후보다.
3. [ ] 배 기준 회수 범위와 대상 안내를 연결한다. 접근만으로 자동 지급하지 않고 기존 상호작용 키를 눌러 회수한다. 범위 밖 입력, 복수 대상 선택, 대상 소멸/참조 무효를 확인한다.
4. [ ] 입력 분기: 현재 PlayerShipPawn.cpp에서 IA_Interact(Started) → HandleExitShip, HandleExitShip → ExitShip이다. 회수 가능한 통이 있으면 회수 처리 후 종료하고, 없을 때 기존 하선 경로를 호출하는 우선순위로 연결한다. 같은 입력으로 지급과 하선이 모두 실행되면 실패다.
5. [ ] 회수 결과는 플레이어의 기존 InventorySubsystem.AddItem에 지급하고, 소진/중복 입력 방지 후 제거 또는 비활성화한다. 지급 품목/양 검증과 한 번만 지급되는지 확인한다. 기존 OnInventoryChanged 자동 저장과 UI 갱신으로 이어지는지 확인한다.
6. [ ] 통의 수면 위치와 단순한 부유 표현을 맞춘다. 최소 루프를 우선하고 복잡한 물리 부유·랜덤 분포·등급별 보상 확장은 후순위다.
7. [ ] 소진/재생성 정책을 구현 전에 정한다. 플레이어 아이템 저장 성공과 월드 통의 소진 상태 저장은 별개다. 우선 정책을 정하고 종료/이어하기에서 재생성/중복 회수 여부를 그 정책에 맞춰 시험한다.

### 선박 정보 UI의 남은 문제

- 사용자 런타임: ShipRank 기본 문구, 내구도 0/0 표시. GetDurabilityText에서 GetComponentByClass 반환값/AsShip_Base의 Accessed None이 반복됐고 사용자가 수정 시점을 미뤘다.
- 내일 실제 BP 함수에서 배 참조와 CombatComponent 유효성부터 확인한다. 보행 중 소유 Pawn과 플레이어 배는 다르며 아무 ShipBase 액터나 선택하지 않는다. 참조 실패를 실제 체력 0으로 표시하지 않는다.
- CombatComponent에 CurrentHealth/MaxHealth가 있고 ShipBase가 컴포넌트를 생성하는 것은 현재 소스에서 확인했지만, UI 참조 연결 성공은 미확인이다. ShipRank 네이티브 데이터 원점은 확인되지 않았고 BP 변수는 별도 조사한다.
- Cannonball은 보유량 UI 연결과 발사 소비를 구분한다. 현재 확인한 ShipBase 발사 경로에는 InventorySubsystem을 통한 포탄 차감/부족 차단이 없다. 정확한 아이템 ID와 연결 범위를 확인한 뒤 구현한다.
- 사용자 설명상 맨 아래 0은 속도다. 현재 속도 표시는 필수 범위에서 제외/숨김을 권했고 적용 여부는 미확인이다.

### 내일 완료 기준

상인 퀘스트 수락 → 출항 → 배에서 통 회수 → 인벤토리 확인 → 귀항/하선 → 물품 제출 → 보상·재고 확인 → 다음 출항을 디버그 물품 지급 없이 한 번 수행한다. 아이템 획득 후/제출 후 저장·이어하기와 배/플레이어 항구 복귀를 확인한다. 기존 수영·해상 재탑승·일반 하선도 회수 분기로 깨지지 않아야 한다.

같이 볼 것: ../Player/_WorkLog.md, ../NPC/Blueprint_WorkLog.md, ../../CLAUDE.md, ../../AI_HANDOFF.md.

## 2026-10-04 — 필드 획득 방향 구체화: 배에서 부유 통·박스 회수 (계획, 구현 미시작)

- 사용자 후속 방향: 물품은 바다에 둥둥 떠 있는 통/박스 형태이며 배가 가까이 가면 상호작용으로 획득한다. 배 조종 상태에서 회수하고 플레이어의 기존 InventorySubsystem에 내용물을 추가하는 흐름으로 계획한다.
- 플레이 흐름: 퀘스트 수락 → 출항 → 해상 부유물 접근 → 회수 안내 → 상호작용 입력 → 내용물 지급/획득 안내/인벤토리 UI·저장 반영 → 귀항/제출 → 보상·다음 항해.
- 구현 전 확인: 기존 통/박스 에셋·획득 액터 유무, 수면 높이/흔들림 표현, 배 기준 회수 범위, 여러 부유물 중 대상 선택. 지급 품목/수량, 일회성·재생성 및 획득 상태 저장 정책은 아직 미정. 첫 시험 내용물로 Wheat/Cloth를 제안했으나 품목 구성을 확정한 것은 아님.
- 현재 코드 근거: PlayerShipPawn.cpp에서 IA_Interact의 Started를 HandleExitShip에 바인딩하며 HandleExitShip은 ExitShip을 호출한다. 따라서 배에서 회수 기능을 추가할 때 하선과 입력 충돌을 처리해야 한다.
- 제안(미구현): 회수 가능한 대상이 있으면 회수 우선, 없으면 기존 하선 경로. 한 입력에 회수/하선 동시 실행 금지, 부유물 중복 지급 방지, 획득 성공 후 대상 제거/비활성화. 실제 조작 방식은 구현 때 확인한다.
- UI는 육상/배 조종 양쪽에서 같은 인벤토리 데이터를 표시하고 닫을 때 현재 조종 대상의 입력을 복구한다. 항해 중 UI를 열 때 정지 여부 등 세부 정책은 미정.
- 다음 시작 순서: 기존 UI 확인·인벤토리 UI부터 → 배 상호작용 분기와 부유물 회수 → 디버그 지급 없는 획득/제출/재실행 반복 시험. 새 파일/에셋이 필요하면 사용자 생성 절차를 따른다.
- 이번 후속은 CLAUDE.md/AI_HANDOFF.md 및 Player/Ship 기존 작업 노트만 수정. 소스/에셋 구현·빌드·PIE 없음. 같이 볼 것: ../Player/_WorkLog.md 및 ../../AI_HANDOFF.md.

## 2026-09-30 — 지정 갑판 하선 사용자 확인 ✅ 확인

- 사용자가 Use Custom Disembark Point를 켜는지 질문했고, 켜면 일반 갑판/바다 탑승 모두 DisembarkPoint로 하선하도록 안내했다.
- 직후 사용자 "확인했어 잘되네" 보고. 직전 설정 안내에 대한 지정 갑판 하선의 사용자 동작 확인으로 기록한다.
- 수면 유지·이동·해상 재탑승·해안 복귀·범위 밖 거절의 개별 시험 결과나 빌드 로그까지 제공된 것은 아니다. 이번 확인을 전체 경로 통과로 확대하지 않는다.
- 이번 갱신은 작업 노트/CLAUDE.md/AI_HANDOFF.md만 수정. C++·에셋 변경, AI 빌드·PIE 없음. 아래 구현 당시의 검증 대기는 이 사용자 확인 이전 기록이다.

## 2026-09-30 — 바다에서 배 옆 탑승과 갑판 복귀 ✅ 완료 했음 (코드), 빌드·PIE 대기

- 수면 이동을 선택한 사용자 요청에 따라 PlayerShipPawn에 WaterBoardingArea(UBoxComponent)를 추가했다. 기본 Extent=(700,400,300)cm는 반크기이며 선체 자동 측정값이 아니다. 실제 배에 맞춰 BP에서 위치/크기를 조절해야 한다.
- 박스는 선체 루트 자식, QueryOnly/WorldDynamic/Pawn Overlap/나머지 Ignore, 겹침 이벤트 없음/No Auto Weld/내비 영향 없음, 게임 중 숨김/청록 가이드. 입력 시 캡슐과 박스의 실제 형상 겹침을 직접 검사하므로 별도 BP BeginOverlap 그래프는 필요 없다. 포트 ArrivalArea/보행 상호작용 구체를 넓히는 용도가 아니다.
- CanBoardFromWater: 수영 상태/탑승자·Controller 없음/유효한 선체 충돌/항구 복귀 보류 아님/박스 안을 검사한다. 캐릭터→갑판 방향이 다른 액터에 막히면 후보에서 제외. 수영 중 Interact에서 가까운 유효 배로 기존 OnInteract를 호출한다. 원거리 순간 복귀는 아니다.
- 물에서 BoardShip할 때는 DisembarkPoint의 실제 갑판을 캡슐 Sweep/최종 Blocking Overlap으로 검사한다. 실패하면 조종·숨김 전환 없이 원인 메시지/[ShipBoard] Water boarding rejected를 남긴다.
- 해상 탑승은 bBoardedFromWater를 기록하고 이후 ExitShip에서 반드시 DisembarkPoint를 사용한다. 물에 있던 발 좌표를 갑판 하차점으로 쓰지 않는다. 일반 갑판 탑승은 기존 상대 발 위치 또는 bUseCustomDisembarkPoint 경로를 유지한다.
- FindSafeDeckLocation으로 기존 갑판 검사를 공유한다. 조종 전환 실패 시 숨김/충돌/Actor Tick/이동 모드/이동 Base를 복구한다. 이미 Controller가 있는 배에는 탑승하지 않으므로 배의 Auto Possess Player/AI를 Disabled로 유지한다.
- 사용자 설정: 전체 빌드/재시작 후 BP_PlayerShipPawn의 WaterBoardingArea를 선체 길이에 맞춰 늘리고 양옆 바다 쪽으로 약 150~200cm 여유를 둔다. 수면의 캐릭터 캡슐과 박스가 겹치는 높이를 포함한다. 부두/섬 전체를 덮을 만큼 크게 설정하지 않는다.
- DisembarkPoint 원점은 난간/돛대와 떨어진 빈 갑판 바닥(발 위치), 화살표 방향은 하선 후 바라볼 방향. 바다 탑승에서는 Use Custom Disembark Point가 꺼져 있어도 이 마커를 사용한다. PortArea의 PlayerReturnBox/ShipReturnBox는 별도 항구 복귀 기능이다.
- 사용자 시험: 먼 곳/박스 밖/장애물 뒤에서 탑승 차단 → 박스 안 수면에서 키 입력 → [ShipBoard] Possess result=Success ... fromWater=true → 조종/시점 → 갑판 하차/보행 → 재승선. 잘못 둔 DisembarkPoint에서 안전하게 거절되는지와 기존 갑판 승하선도 확인.
- 로컬 UE 5.7 API/기존 하선 검사 정적 검토만 완료. AI 에디터 종료·빌드/UHT·PIE 없음, 배 크기/WaterBody 충돌/AnimBP 및 실제 입력 키는 에셋·런타임 확인 대상. 소스 두 쌍과 기존 문서만 수정, 새 파일/체크아웃 없음.
- 수면 이동 구현/튜닝은 ../Player/_WorkLog.md의 같은 날짜 기록 참조. 수영 애니메이션·잠수·익사 및 침몰 후 구조 기능은 별도다.

## 2026-09-21 — 선체 복원 및 두 섬 왕복 사용자 검증 ✅ 확인

- 사용자가 "선체 기울기도 되고"라고 보고했다. 선회 후 기울어진 자세가 돌아오지 않던 증상에 대한 복원 토크 수정의 사용자 동작 확인으로 기록한다. 앞선 탑승 카메라 수평 유지 확인과 합쳐 두 문제 모두 사용자 해결 확인 상태다.
- 같은 메시지의 LogPortArea 로그에서 동일 배 BP_PlayerShipPawn_C_1의 Kingdom → Island1 → Kingdom 왕복 및 추가 반복 진입/이탈이 확인됐다. 로그는 Kingdom Enter/Exit → Island1 Enter/Exit → Kingdom Enter/Exit → Kingdom Enter/Exit → Island1 Enter/Exit → Kingdom Enter 순서다.
- 별도 빌드 로그 수집, AI PIE 실행, 패키징·장시간 물리·조준 전체 회귀 시험은 수행하지 않았다. 과거 절의 복원 미확인/검증 대기는 이 사용자 확인 이전의 이력이다.
- 다음 베타 작업: 섬별 상인 소속과 입항 시 방문별 제안 준비 연결. 입항·저장 범위는 ../SystemManager/_WorkLog.md의 같은 날짜 검증 결과 참조.

## 2026-09-21 — 탑승 카메라 수평 유지 사용자 동작 확인

- 카메라 수정 안내 후 사용자가 "어 된다"고 확인했다. 탑승 카메라 수평 유지가 동작한다는 사용자 확인으로 기록한다.
- 별도 빌드 로그를 수집하거나 AI가 PIE를 실행한 것은 아니다. 좌우현 조준 전환, 줌, 반복 하선/승선의 개별 시험 결과까지 확인된 것으로 확대하지 않는다.
- 앞서 수정한 선체 기울기 복원은 별도 해결 확인이 아직 없다. 현재 응답을 복원 토크 수정까지 검증 완료했다는 의미로 해석하지 않는다.
- 다음 베타 작업: Kingdom/Island1 입항 흐름에 섬별 상인 소속과 방문별 제안 준비를 연결. 기존 입항 로그와 카메라 확인을 기반으로 진행한다.

## 2026-09-21 — 탑승 카메라 수평 유지 ✅ 완료 했음 (코드), 빌드·PIE 대기

- 사용자 요청: 파도로 배가 기울어진 순간 승선하면 그 기울기로 시점이 맞춰지는 현상, 수평 시점 유지 요청.
- 근거: 로컬 UE 5.7 PlayerController::OnPossess가 Pawn의 ActorRotation을 ControlRotation으로 복사한다. 기존 BoardShip은 Possess 이후 이를 수평으로 보정하지 않았다. SpringArm은 Pawn ControlRotation을 사용하며 기존 코드에서 Roll 상속을 차단하지 않았다.
- 수정: `PlayerShipPawn.cpp`의 BoardShip에서 성공한 Possess 직후 Pitch=0/Roll=0/선체 Yaw로 ControlRotation 초기화. CameraArm의 Roll 상속을 끄고 상대 Roll을 0으로 정리하며 Pitch/Yaw는 컨트롤러 마우스 시점을 따르게 한다. 기존 BP 설정에도 적용되도록 SetupPlayerInputComponent에서 설정한다.
- `PlayerShipPawn.h/.cpp`에 CalcCamera override 추가. 부모 카메라 계산 후 최종 시점 Roll만 0으로 설정하여 일반 시점, 조준 및 조준 전환의 수평선을 유지한다. 카메라 위치/FOV/위아래 보기/좌우 보기/함포 발사 및 예측은 유지한다. 조준 중 파도에 따른 Pitch 변화와 선체를 따라가는 카메라 위치의 상하 움직임까지 제거한 것은 아니다.
- 정적 확인: 엔진 CalcCamera 시그니처/CameraTypes, OnPossess 회전 복사 순서, SpringArm GetTargetRotation의 Roll 처리, 기존 마우스/조준/하선 경로를 대조했다. 기존 세 파일의 쓰기 가능 상태 확인 후 수정했고 UTF-8/BOM을 보존하며 CRLF로 통일했다. 빌드/PIE 검증은 미실시이며 코드 완료와 사용자 동작 확인을 구분한다.
- 다음 사용자 시험: 전체 Development Editor 빌드 후 기운 상태에서 승선 → 수평선 확인 → 자유 시점 상하좌우/줌 → 좌우현 조준 및 해제 → 하선/재승선. 앞선 복원 토크 변경도 아직 사용자 해결 확인이 없으므로 같이 재검증한다.

## 2026-09-21 — 선회 후 기울기 복원 방향 수정 ✅ 완료 했음 (코드), 빌드·PIE 대기

- 사용자 증상: 섬 간 항해 중 방향을 돌리면 배는 계속 이동하지만 기울어진 자세가 돌아오지 않음. 이동/카메라 정지가 아니라 선체 기울기 유지라는 사용자 답변 확인.
- 현재 `ShipBase.cpp`의 복원 토크가 `(-Roll, -Pitch, 0)`을 월드 축 토크로 직접 적용하고 있었다. UE의 Euler 각도 규약 및 회전에 따른 축 변화를 반영하지 않아 진행 방향에 따라 수평 복원이 반대로 작용하거나 약해질 수 있었다. 최대 기울기 클램프에서 자세가 유지되는 증상과 부합하지만 실제 증상 해소는 PIE로 확인해야 한다.
- 수정: `HullMesh->GetUpVector()`에서 `FVector::UpVector`로 향하는 `FQuat::FindBetweenNormals`를 축/각도로 변환하고 각도를 degree로 환산해 기존 `SelfRightingStrength`와 `AddTorqueInDegrees`에 적용한다. 같은 기울기라면 진행 방향에 맞는 월드 복원 축을 사용한다. 기존 추진력/무게중심, 조향, 부력/푼툰, BP 수치, 최대 기울기 클램프는 유지.
- 검증: 로컬 UE 5.7의 RotationTranslationMatrix/Quat/PrimitiveComponent API 확인. 엔진 up-vector 수식을 사용한 독립 수학 점검에서 Yaw 8개(0~315도 45도 간격) × Pitch/Roll 각 7개(-20/-10/-1/0/1/10/20도), 총 392개 조합 확인. 모든 비수평 자세에서 기울기를 줄이는 방향, 수평 자세에서 0 토크, 월드 Z 토크 0 확인. 기존 수식은 180개 조합에서 기울기를 키우는 방향이었다. 이 결과는 방향 계산 검증이며 UE 빌드/물리 시뮬레이션/성능 시험이 아니다.
- 파일: 기존 `Private/Ship/ShipBase.cpp`와 이 작업 노트만 수정. 사용자 체크아웃 후 쓰기 가능 확인. UTF-8 인코딩/BOM 상태를 보존하고 줄 끝을 CRLF로 통일. 새 파일/에셋 생성, 자동 체크아웃, 에디터 종료, 빌드 실행 없음.
- 다음: 사용자 Development Editor 빌드 → 같은 장소에서 좌/우 선회 후 입력 해제 → 선체가 한쪽 기울기에 붙지 않고 수평 쪽으로 회복하는지 확인. 방향을 90/180/270도로 바꿔 반복하고 파도에 따른 정상 흔들림과 고정 기울기를 구분한다. 부력/감쇠 튜닝은 결과 확인 후 필요한 경우에만 진행.
- 별도 진행: 같은 사용자 스크린샷에 Kingdom 및 Island1의 Enter/Exit 로그가 보임. 입항 시스템의 물리 차단을 원인으로 확정하지 않는다. `PortID is None` 경고는 특정 입항 영역의 ID 누락으로 분리해 처리한다.

## 2026-09-18 — 마무리 문서 저장 재확인 ✅ 완료 했음 (문서)

- 사용자 재요청에 따라 기존 마무리 기록이 저장되어 있음을 확인하고 CLAUDE.md·AI_HANDOFF.md의 최신 확인 날짜를 갱신했다.
- 2026-09-16 기능 결과와 2026-09-17 문서 정리 이력은 보존했다. 완료 기능, 사용자 확인 범위, 남은 조준·파도·패키징 검증 상태는 그대로다.
- 네 문서의 UTF-8 읽기와 코드 블록 짝을 확인했다. 소스·에셋 수정, 파일 생성, 빌드·PIE 실행은 하지 않았다.

## 2026-09-17 — 중단된 문서 마무리 재개 ✅ 완료 했음 (문서)

- 사용한도로 중단됐던 마무리 기록을 재검토하고 CLAUDE.md·AI_HANDOFF.md·Player 작업 기록과 상태를 맞췄다. 아래 2026-09-16 기능 작업 이력은 보존했다.
- 정적 확인: ShipBase.cpp의 GetCenterOfMass 기준 추진, ShipBase.h의 GetCurrentSailPower, PlayerShipPawn.cpp의 선체 상대 궤적 좌표·갑판 하차 검사·ShipBoard 로그가 현재 코드에 존재한다.
- 사용자 확인 결과: 선수 들림 개선, 탑승·갑판 하차, 돛 접기·펼치기. 오늘 새로 실행한 테스트가 아니라 이전 대화의 사용자 확인이다.
- 남은 검증: 최종 조준 떨림, 파도 끝점과 움직이는 표적, 성능·Shipping, 푼툰 실제 조정 및 갑판 물 덮임 개선. 임시 진단 로그도 남아 있다.
- 이번 변경은 기존 문서 네 개만 대상으로 했다. 사용자 체크아웃 후 쓰기 가능 상태를 확인했으며 소스·에셋 수정, 파일 생성, 빌드, 에디터 조작은 수행하지 않았다.
- 다음 작업은 사용자의 새 요청을 우선한다. 상세 구현과 미검증 항목은 아래 최종 기록 및 ../../AI_HANDOFF.md 15절, ../Player/_WorkLog.md를 함께 참고한다.

## 2026-09-16 — 세션 마무리 / 사용자 검증 결과 반영 ✅ 완료 했음 (확인 범위 아래 명시)

### 완료 확인
- 추진력 기준 GetCenterOfMass로 변경 후 앞 들림: 사용자 "이 정도면 된 것 같다". Force Apply Offset Z=0 유지, 추가 튜닝 중단.
- 배 탑승·갑판 하차: 사용자 둘 다 정상 확인. ShipInteract 대상=BP_PlayerShipPawn, ShipBoard OnInteract, Possess Success 로그 확인. 반복 성공은 수동 탑승/하차 테스트이며 자동 하차 버그가 아님.
- 돛 1번: 사용자 EventGraph 스크린샷의 Cast/1-CurrentSailPower/UP_Sail_1 연결 확인, 사용자 "잘 접히고 잘 된다".
- 돛 2~4: 기존 ABP 대응 연결·할당 안내 후 사용자 "되었어". 네 장 연결 완료로 인계하되 2~4 내부 변수명/배선은 직접 열어 확인하지 않았음을 보존.
- 기존 탑승/하차 코드와 돛 구성 유지. 기획 승인 없이 다시 설계하거나 완료된 기능을 미착수로 되돌리지 않는다.

### 현재 구현과 변경 파일
- ShipBase.h/.cpp: GetCenterOfMass+LocalOffset 추진, GetCurrentSailPower BlueprintPure, 포탄을 제외하는 GetVolleySpreadHalfAngle 공용 helper.
- PlayerShipPawn.h/.cpp: 머티리얼 기반 ProceduralMesh 조준 면, 20Hz 예측/선체 로컬 매 프레임 보간, 탑승 위치 저장 및 안전한 갑판 하차, DisembarkPoint 옵션.
- PlayerCharacter.cpp: 입력 시 현재 overlap 재조회 및 EndOverlap 다중 컴포넌트 보완. Private/Player/_WorkLog.md 함께 참고.
- GameCapstone.Build.cs: ProceduralMeshComponent PrivateDependency. 사용자 생성 머티리얼 경로는 /Game/_Main/02_Blueprints/Ship/Player/Material/M_CannonAimTrajectory.
- 사용자 에디터 작업: 머티리얼 및 돛 ABP/BP 설정. 새 C++ 파일 생성 없음.

### 남은 것 / 사실 경계
- [ ] 최종 조준 떨림 해소, 파도에 따른 끝점/캐시 지연, 움직이는 표적, 20Hz sweep 성능 검증. 표시 자체는 확인됐으나 모든 탄도 정확도 검증 완료는 아님.
- [ ] Shipping 패키징 확인. 디버그 드로우 의존을 제거한 것과 배포 검증 완료는 구분.
- [ ] 파도가 갑판을 덮는 문제: 푼툰 전체 Z를 20cm씩 낮추는 비교 안내만 했음. 실제 수정 여부·개선 결과 미확인.
- [ ] 임시 [ShipInteract]/[ShipBoard] 로그 제거는 후속 작업. 이번 마무리에서는 문서만 수정.
- [ ] 명중률 계수 확정, 적AI, UI, 레거시 정리 등 기존 후속.
- Yaw-only 조준 방향/카메라 안정화와 복원 토크 수정은 논의만 했고 미구현.
- 빌드는 사용자 담당. AI의 빌드 승인 요청은 거절되었고 AI 컴파일 성공 기록은 없음. 사용자 후속 실행 테스트 결과만 확인.

### 다음 세션 작업 규칙
- 읽기 전용은 사용자가 해제, 새 파일/폴더/에셋은 사용자 생성. 기존 쓰기 가능 파일만 승인된 범위 내 수정.
- 빌드 실행·에디터 종료는 사용자가 수행. 로그 결과/사용자 확인/미검증을 구분.
- 현행 전체 구조는 CLAUDE.md 6.2 및 AI_HANDOFF.md 최신 상태·15절에 동기화됨.

> 아래 항목은 당시의 중간 기록이다. "검증 대기/연결 진행 중"은 위 최종 확인과 충돌하면 과거 상태로 해석한다.

## 2026-09-16 — 탑승 무반응 조사·상호작용 대상 재확인 (코드 완료, 사용자 빌드·재검증 대기)

- 사용자: 탑승 키를 눌러도 캐릭터·카메라 모두 무반응. 원인 아직 확정 아님.
- PlayerCharacter.cpp 읽기 전용 해제를 사용자에게 요청하고 쓰기 가능 상태 확인 후 수정.
- Interact에서 InteractionDetector의 현재 OverlappingActors를 조회. 유효한 기존 대상이 여전히 겹치면 유지하고, 없으면 인터페이스를 구현하는 겹친 액터 중 가장 가까운 액터 피벗을 선택. 감지 범위 밖 대상을 강제로 호출하지 않음.
- OnOverlapEnd는 같은 액터의 다른 컴포넌트와 아직 겹쳐 있으면 CurrentInteractable을 유지. 다중 컴포넌트 배에서 한 컴포넌트 EndOverlap으로 대상이 사라지는 경로 보완.
- 임시 진단: [ShipInteract] 입력/겹친 수/대상/대상 없음 시 액터 목록. [ShipBoard] 배 OnInteract 도달/거부 사유/컨트롤러 없음/Possess 결과. BoardedPlayer 가드는 IsValid로 변경.
- 다음: 빌드 후 1회 탑승 시도, Output Log의 ShipInteract 및 ShipBoard 로그 확인. 입력 로그 없으면 Input Mapping, target=None이면 거리·GenerateOverlapEvents·충돌 응답, 배 이벤트 없으면 BP override 경로 확인. 해결 후 임시 진단 로그 정리.
- 실제 반응/빌드 미검증. 빌드는 사용자 담당. 새 파일 없음. Player와 Ship 작업 기록을 함께 참고.

## 2026-09-16 — 기존 돛 AnimGraph 확인·전개율 조회 노출 (연결 진행 중)

- 사용자 ABP_Sail_1 AnimGraph 스크린샷 확인: WIND-SAIL1이 Wind(A)/NoWind(B) 블렌드 alpha, UP_Sail_1이 그 결과(A)/AS_UP2_Sail_1_Anim(B) 블렌드 alpha. 후단 bone rotation 노드 유지 필요. 다른 AS_UP_Sail_1_Anim2는 화면상 미연결.
- 쓰기 가능 상태 확인 후 ShipBase.h에 BlueprintPure GetCurrentSailPower() 추가. 0~1 보간된 CurrentSailPower를 읽기만 함. 새 파일 없음, 사용자 빌드 대기.
- UP_Sail_1=1이면 연결된 UP2 애니메이션 선택은 그래프로 확인. 해당 클립이 실제 완전 접힘인지와 루프 설정은 미확인. 확인 후 UP_Sail_1 = 1 - GetCurrentSailPower() 연결 후보.
- ABP EventGraph 기존 갱신 로직은 아직 미확인. 다음은 EventGraph 스크린샷과 BP_PlayerShipPawn의 각 돛 SkeletalMesh Anim Class 할당 확인. ABP 에셋 직접 변경은 하지 않음.

## 2026-09-16 — 갑판 복귀 위치·충돌 검사 (코드 완료, 사용자 빌드·테스트 대기) / 돛 연결 조사 중

- 사용자 확인: 무게중심 추진 변경 후 "이 정도면 된 것 같다". 앞 들림은 현 상태 유지. 조준 떨림 해결까지 확인된 것은 아님.
- 새 문제: 돛 애니메이션은 존재하지만 적용 안 함. 하선 플레이어가 공중/바다 아래로 이동.
- `PlayerShipPawn.h/.cpp`: 탑승 당시 발 위치를 선체 로컬 좌표로 저장. 기본 하선은 이동한 배 기준 같은 지점에서 갑판 탐색. 탑승 시 CharacterMovement 정지/DisableMovement 및 이전 이동 기반 해제.
- DisembarkPoint 화살표 + bUseCustomDisembarkPoint 추가. true이면 BP에서 지정한 갑판 발 위치 사용. 기본 false이므로 별도 배치 없이 이전 탑승 위치 사용.
- 하선 시 플레이어의 실제 캡슐 크기/충돌 응답으로 위 100cm~아래 200cm sweep, 자신 선체의 walkable hit만 허용, 캡슐 여유공간 overlap 검사. 실패 시 조종 상태 유지 + ClientMessage. 성공 시 캡슐 중심=hit 위치+2.5cm, 이동 모드 Walking/갑판 movement base/시선 복원.
- 갑판 충돌이 없거나 배가 별도 child actor 갑판을 쓰는 경우 현재 검사에서 거부될 수 있음. 실제 BP 갑판 충돌 검증 필요. 기존 임시 피벗+앞200+위100 위치 계산 제거.
- 돛: ShipSloopVol2/Animation/Sail/1~4에 ABP/AS_UP/AS_Wind/AS_NoWind 파일 존재 확인. 에셋 내부 상태·입력·재생 방향 미확인. 아직 돛 애니메이션 코드/BP 수정하지 않음. 다음은 ABP_Sail_1의 AnimGraph 및 상태 머신 확인.
- 새 파일 생성 없음. 기존 쓰기 가능 PlayerShipPawn.h/.cpp, 본 기록만 변경. 빌드는 사용자 담당, 미실행. 헤더 컴포넌트/UPROPERTY 추가로 전체 빌드 후 에디터 재시작 필요.

## 2026-09-16 — 추진력 적용 기준을 물리 무게중심으로 변경 (코드 완료, 사용자 빌드·인게임 검증 대기)

- 사용자 보고: 빠르게 전진할 때 뱃머리가 모터보트처럼 들림. BP의 Force Apply Offset Z는 사용자 확인 기준 0.
- `ShipBase.cpp`: ForceLocation 기준을 HullMesh->GetComponentLocation()에서 HullMesh->GetCenterOfMass()로 변경. 기존 AddForceAtLocation과 회전된 로컬 Z 오프셋 계산은 유지.
- 오프셋 0일 때 추진력이 물리 무게중심을 통과하도록 하는 비교 수정. 무게중심 자체, 부력, 추진력 크기, 복원 토크 및 조준 코드는 변경하지 않음.
- ShipBase.cpp와 이 작업 기록 모두 쓰기 가능 상태 확인 후 수정. 새 파일 없음. 사용자 지시에 따라 빌드 미실행.
- 다음: Force Apply Offset Z=0 유지, 동일 바람·돛 조건에서 저속/최대 전개 시 앞 들림 비교. 증상이 남으면 복원 토크 축·부호 및 부력점 힘 분배 확인. 실제 원인 및 해결 여부는 아직 미확정.

## 2026-09-13 — 잔여 떨림: 선체 로컬 좌표에서 형상 보간 (코드 작성, 사용자 검증 대기)

- 사용자 피드백: 이전 수정 후 조금 줄었지만 여전히 떨림. 정지 스크린샷만으로 렌더링 깜빡임/실제 형상 진동은 확정 불가.
- 확인한 구조적 문제: 메시를 absolute/world identity로 두고 월드 정점을 보간하여, 즉시 움직이는 선체·카메라에 비해 조준 면 전체가 뒤따라옴. 20Hz 예측 사이에도 선체와 상대 지연 발생 가능.
- `PlayerShipPawn.cpp`: AimTrajectoryMesh의 absolute 플래그 해제, 선체 루트에 상대 트랜스폼 identity로 부착. 실제 탄도/충돌/테두리 계산은 계속 월드 좌표에서 수행 후 최종 정점을 메시 로컬 좌표로 변환. 정점 보간도 로컬 좌표에서 수행하므로 선체 강체 이동·회전은 attachment가 즉시 반영하고 형상 변화만 보간.
- 기존 BP 인스턴스에도 적용되도록 조준 갱신 시 absolute/relative 설정을 명시. UPROPERTY 추가 없음. 헤더에는 캐시 좌표계 주석만 변경.
- 물리 안정화/카메라/실제 포탄 경로 변경 없음. 새 파일 없음. 빌드는 사용자 담당, 미실행.
- 한계: 계산 사이에는 캐시된 곡선이 선체를 따라 움직이므로 수면 끝점도 짧게 움직일 수 있음. 인게임에서 조준 정지 시 떨림과 수면 끝점 확인 필요. 해결 확정 아님.

## 2026-09-13 — 조준 면 떨림·발사 시 폭 변화 수정 (코드 작성, 사용자 재검증 대기)

- 사용자 인게임 피드백: 조준 면은 표시되지만 덜덜 떨리고 발사 시 모양이 변함. 이전 구현의 표시 자체는 사용자 확인, 외형 안정성은 실패.
- `ShipBase.cpp`: `GetVolleySpreadHalfAngle`의 거리 측정 Visibility trace에서 모든 ACannonballProjectile 제외. 탄도 sweep에는 이미 제외가 있었으나 퍼짐 계산에는 빠져 있었음. 발사한 포탄을 근거리 표적으로 인식해 폭이 바뀔 수 있는 코드 경로 제거. 실제 발사와 미리보기 모두 이 helper 사용.
- `PlayerShipPawn.h/.cpp`: 물리 예측은 20Hz 유지, 목표 정점 배열을 저장하고 매 프레임 현재 메시 정점을 목표로 지수 보간(rate=20/sec). 테두리와 면에 같은 alpha를 적용. 첫 조준/재조준은 즉시 새 위치를 적용하며, 해제·하선 시 캐시 초기화. 새 소스 파일 생성 없음.
- 제한: 보간은 표시 지연(시간상수 약 50ms)을 추가하며, 파도에 따른 실제 총구 변화/장애물 경계 변화 자체를 고정시키지는 않음. 원인 후보의 코드 경로를 수정한 것으로, 실제 떨림 해소는 재테스트 필요.
- 빌드는 사용자 담당이라는 지시 유지. 이번 변경도 빌드 및 PIE 미실행.
- 다음: 정지 조준 / 마우스 이동 / 조준 연속 발사 / 좌우 전환·하선 순서로 확인. 발사 시 폭 변화가 사라지는지와 잔여 떨림이 형상 이동인지 투명도 깜빡임인지 구분.

## 2026-09-13 — Codex: 흰색 반투명 일제사격 조준 면 (코드 작성, 빌드·인게임 검증 대기)

- 사용자 제공 해상전 이미지에 맞춰 기존 디버그 구체를 `UProceduralMeshComponent` 월드 메시로 교체. 화면 투영이나 카메라 방향 기반 폭 계산을 사용하지 않음.
- `PlayerShipPawn.h/.cpp`: 총구 배열 양 끝과 수평 퍼짐 사이를 7개 탄도로 샘플링, 각 경로 97개 점으로 재분배. 내부 면과 양옆/끝 경계 스트립에 서로 다른 정점 알파 적용. 충돌/그림자 없음, 고정 토폴로지 버퍼를 20Hz 갱신. 조준 해제 및 UnPossessed에서 숨김.
- `ShipBase.h/.cpp`: 기존 명중률→퍼짐 계산을 `GetVolleySpreadHalfAngle`로 추출하여 실제 발사와 미리보기가 공유. 발사 확률/수치/물리 안정화는 유지.
- `GameCapstone.Build.cs`: PrivateDependency에 ProceduralMeshComponent 추가. 엔진 설치본에서 해당 플러그인의 EnabledByDefault=true 확인.
- 사용자가 생성한 머티리얼 실제 경로: `/Game/_Main/02_Blueprints/Ship/Player/Material/M_CannonAimTrajectory`. 생성자 기본 참조 + BP의 Aim Trajectory Material 슬롯으로 재지정 가능. 사용자 스크린샷은 Vertex Color RGB→Emissive, A→Opacity Override 연결을 보여줌. 에셋 런타임 출력은 미검증.
- 예측은 CDO의 속도/중력/수명/MaxSpeed/구체 반경/충돌 응답을 읽음. 엔진 ProjectileMovement의 velocity-Verlet/속도 제한 식에 맞춰 30Hz 이상으로 근사 적분. 이전 PredictProjectilePath는 MaxSpeed를 반영하지 않았음. 무작위 상하 퍼짐 전체를 감싸는 부피가 아니라 수평 퍼짐 단면임.
- WaterBody 표면 조회 성공 시 수면+포탄 반경에서 시각화 종료. 이것은 표시용 종료이며 실제 포탄의 수면 충돌 동작을 바꾸지 않음. 수면 조회는 파도 변위 미포함이며, 다중 WaterBody 선택/움직이는 표적/프레임별 적분 차이/조준 중 성능은 인게임 확인 필요.
- 검증: 관련 엔진 헤더 및 적분 구현 확인, 고정 그리드 측면 경계 인덱스 범위 확인. MSBuild 실행 승인은 거절되었고 이후 사용자가 "빌드는 내가 할게"라고 지정. 빌드 성공을 확인한 상태가 아님. 앞으로도 이 작업의 빌드는 사용자가 담당.
- 새 소스 파일/폴더 생성 없음. 기존 쓰기 가능 파일만 변경. 루트 Build.cs 변경 기록도 이 항목에 함께 남김.

### 다음 확인
- [ ] 사용자 Development Editor / Win64 빌드 → 에디터 실행.
- [ ] BP_PlayerShipPawn의 Combat > Trajectory에서 머티리얼 슬롯 확인. 초기값 Fill Opacity 0.10, Edge Opacity 0.65, Edge Width 18cm.
- [ ] 좌/우 조준 면, 마우스 조준, 카메라 이동 시 월드 위치 유지, 조준 해제/하선 시 숨김 확인.
- [ ] 수면·섬·다른 배 앞에서 끝부분과 실제 포탄 비교. BP_Cannonball 속도/중력 변경도 확인.
- [ ] 목표 이미지와 폭/곡률/투명도 비교 후 조정. 20Hz 물리 sweep 및 물 조회 비용 프로파일링.

## 파일 구성
- `ShipBase.cpp` / `Public/Ship/ShipBase.h` — **`AShipBase`** (`APawn` + `IDamageable`). 공통 함선: 메시/부력/전투/함포/닻/이동/바람. 적 AI 함선도 이 클래스를 상속할 예정.
- `PlayerShipPawn.cpp` / `Public/Ship/PlayerShipPawn.h` — **`APlayerShipPawn`** (`AShipBase` + `IInteractable`). 플레이어 전용: 카메라, 입력(`IMC_Ship`), 탑승/하선(Possess), 조준 오프셋, 카메라 줌.
- `CannonballProjectile.cpp` / `Public/Ship/CannonballProjectile.h` — `ACannonballProjectile`. 구체 콜리전 + 메시 + `UProjectileMovementComponent`. `OnHit`에서 `IDamageable` 확인 후 데미지.
- `CombatComponent.cpp` / `Public/Ship/CombatComponent.h` — `UCombatComponent`. `CurrentHealth`/`MaxHealth`(600), `ApplyDamage`, `CalculateHitChance(Distance)`, `GetAccuracyBonus(CombatLevel)`.
- `Damageable.cpp` / `Public/Ship/Damageable.h` — `IDamageable` 인터페이스 (`ApplyDamage(float)`, `OnDestroyed()`, 둘 다 `BlueprintNativeEvent`). cpp 비어 있음, 정상.
- `AimTrajectoryWidget.cpp` / `Public/Ship/AimTrajectoryWidget.h` — `UAimTrajectoryWidget`(`UUserWidget`). 내용은 비어 있고(위저드 보일러플레이트 그대로), `APlayerShipPawn::UpdateAimTrajectoryUI()`가 `CreateWidget<UAimTrajectoryWidget>()`로 생성해 코드로 `CanvasPanel`을 채워 쓰는 용도(WBP 에셋 없음).
- `../../ShipPawn.cpp` / `../../Public/ShipPawn.h` — ★**레거시 `AShipPawn`** (Ship/ 폴더 아님, Public/Private 직속). 서민규 초기버전, "가짜 부력"(깊이 초과 시 `SetActorLocation` 강제 보정)이라 물리와 충돌해 배가 통통 튐 → `AShipBase`로 전면 대체됨. **삭제 대상.**

---

## 현재 상태 요약
- **C++ 완료 + 진단 로그 정리 완료 (2026-09-13).** 함포 발사·조준 카메라는 2026-08-29(2차)에 인게임 튜닝하며 대폭 손봄, 2026-09-13에 진단 로그 제거·명중률 공식 재조정·조준 궤적(디버그 드로우)·포탄 기본 메시/속도/중력 추가 (아래 작업 기록 참고).
- 다음 세션 시작점: **P1 (BP 세팅 + 물리 최종값 + 좌현 함포 검증)**. P0의 코드 항목(로그 제거, 명중률 공식)은 완료됨.
- 물리값은 사용자가 이미 BP에서 튜닝해 "잘 동작"하는 상태로 확인됨(2026-09-13) — 재조정 불필요, 그대로 유지.
- **빌드는 MSBuild 커맨드라인으로 직접 검증 가능함을 확인** — 에디터 열지 않고도 `GameCapstone.sln`을 `Development Editor|Win64`로 빌드해서 컴파일 에러를 바로 잡을 수 있음(아래 "빌드 방법" 참고). 단 PIE 실행 자체는 여전히 에디터에서 사람이 해야 함.
- `BP_PlayerShipPawn` 생성됨 (메시 연결, 함포/닻 위치, 마스트 소켓명 `"32"`, Buoyancy Pontoons 4개, Input Action 6개 + `IMC_Ship` 매핑). `BP_Cannonball` / `Curve_AnchorLower` 생성 확인됨.
- 물리 튜닝값(`ForceMax` / `ForceApplyOffsetZ` / `TurnTorqueStrength` / `SelfRightingStrength` / `MaxTiltAngle`) 전부 `EditDefaultsOnly` — **재빌드 없이 BP에서 조정**. BP에서 이미 튜닝됨(사용자 확인).
- 구매 에셋: **`ShipSloopVol2`** 확정. 마스트 소켓 `"32"`. 소켓/뼈대 이름은 항상 스켈레톤 에디터에서 실물 확인 후 코드 반영.

### 빌드 방법 (에디터 없이, 커맨드라인)
```
cd D:\UnrealProject\GameCapstone
"C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" GameCapstone.sln /p:Configuration="Development Editor" /p:Platform=Win64 /m /v:minimal
```
헤더(UPROPERTY/UFUNCTION) 변경 포함 증분 빌드 확인됨(UHT 재생성 포함). `Result: Succeeded` / `Result: Failed` + 에러 목록으로 바로 확인 가능 — 에디터 껐다 켤 필요 없음.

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
- `ACannonballProjectile` 콜리전 반경: **코드는 `InitSphereRadius(75.f)`** (CLAUDE.md엔 50이라 적혀 있으나 코드가 최신). `Damage 25`, `LifeSpan 12s`. **[2026-09-13]** `ProjectileGravityScale 0.5→0.15`, `InitialSpeed/MaxSpeed 3000→9000`, 기본 메시 `/Engine/BasicShapes/Sphere.Sphere`(스케일 1.5) 자동 지정 — BP 오버라이드 없어도 보이고 날아감.

---

## 작업 기록

### 2026-10-26 — 프로젝트 코드의 한국어 줄 위 주석 정리 ✅ 완료 했음 (주석)

- 사용자가 엔진 코드를 제외하고 프로젝트 Public/Private 코드 전체에 한국어 설명을 요청했다. 옆 주석보다 보기 편하다는 요청에 따라 각 코드 줄 바로 위에 같은 들여쓰기로 작성했다. 기존에 충분한 한국어 설명이 있는 부분은 살렸다. 이 기록은 Public/Private 직속 ShipPawn.h/.cpp도 함께 포함한다.
- 이 폴더에서는 부력·추진·함포, 조준 궤적, 승하선과 실패 복구, 통 회수 우선 처리의 현행 소스를 읽고 선언·설정값·함수 호출·조건문·반환·중괄호의 역할을 설명했다. 코드 동작에 대한 과거 계획을 현재 구현으로 가정하지 않았다.
- 전체 검사: Public/Private의 .h/.cpp 50개, 코드 5,616줄에서 한국어 위 주석 누락 0, 옆 주석 잔여 0. 설명 추가 직전 원본과 주석/공백을 제외한 C++ 토큰 및 모든 문자열·문자 리터럴이 동일하며 파일별 UTF-8 BOM 유무도 보존됐다. 주석 위치 이동으로 소스 줄 번호는 변경됐다.
- 통 절차 생성·랜덤 보상은 같은 날짜 Items 작업에 포함된 별도의 기능 변경이다. 이번 전체 주석 정리는 그 구현 이후의 원본을 기준으로 검사했으며 다른 폴더의 실행 로직·데이터·로그·프롬프트·에셋 경로를 바꾸지 않았다. 엔진 소스·맵·블루프린트 에셋·Build.cs는 수정하지 않았다.
- Unreal 빌드/UHT/에디터/PIE는 실행하지 않았다. 새 통 생성기까지 포함한 전체 빌드와 별도 Water 시험 맵의 생성·회수는 사용자 확인 대기다. 이전 기능의 미완료 시험도 그대로 남는다.
- 최신 통 구현과 시험 절차: [Items 작업 노트](../Items/_WorkLog.md). 중앙 CLAUDE.md/AI_HANDOFF.md는 읽기 전용이므로 이번 기록은 수정 가능한 폴더별 노트에 남겼다.

### 2026-09-13 — P0 코드 정리 + 명중률 재조정 + 조준 궤적(디버그) + 포탄 기본값 ✅ 코드 완료
사용자가 물리값은 "지금 상태에서는 잘 동작"한다고 확인 — 그 부분은 안 건드림. 에디터/PIE는 이번 세션에서 직접 못 돌렸고(MCP 미연결), **MSBuild 커맨드라인 빌드로 컴파일만 매 변경 후 확인**.

- **`UCombatComponent::CalculateHitChance` 재조정** (`CombatComponent.cpp`) — 기존 `90 - 0.25×Distance`(200m에서 바닥 40%)를 `95 - 0.15×Distance`, 바닥 15%로 교체. 근거리(~50m) 87%대 → 400m(=`MaxCannonRange`) 35%대. 계수는 여전히 임시 — 김하선/기획 3.x 수치 확정되면 교체.
- **조준 궤적 — 위젯 대신 인게임 디버그 드로우** (`PlayerShipPawn.h/.cpp`) — `DrawAimTrajectory()` 신규, `Tick`에서 `bIsAiming`일 때 매 프레임 호출. `FireAimedCannon`과 동일한 기준점(`bAimingRightSide`)·조준 오프셋 사용.
  - **v1(직선 트레이스) → v2(포물선) 교체** — 처음엔 단순 라인트레이스라 일직선으로만 보였음(사용자 피드백: "궤적은 보이는데 일직선이네"). `UGameplayStatics::PredictProjectilePath()`(엔진 내장, `Kismet/GameplayStaticsTypes.h`)로 교체 — 실제 `ACannonballProjectile`과 **같은 속도·중력**으로 시뮬레이션해서 진짜 낙차가 보이는 포물선을 그림.
  - 속도/중력은 하드코딩 안 하고 `ProjectileClass->GetDefaultObject<ACannonballProjectile>()`(CDO)에서 `GetInitialSpeed()`/`GetProjectileGravityScale()`로 읽어옴(신규 getter, `CannonballProjectile.h/.cpp`) — **나중에 `BP_Cannonball`에서 속도·중력을 바꾸면 궤적 미리보기도 자동으로 같이 따라감** (값 두 군데 따로 관리 안 해도 됨).
  - `FPredictProjectilePathParams::OverrideGravityZ = GetWorld()->GetGravityZ() * GravityScale`로 포탄의 중력 스케일 반영. `ProjectileRadius=75`(콜리전 반지름과 동기화), `MaxSimTime = MaxCannonRange / LaunchSpeed`(사거리만큼만 시뮬레이트), `DrawDebugType = ForOneFrame`(매 틱 갱신). 경로 자체는 엔진 기본 색(경로=빨강, 명중=초록), 탄착 지점엔 별도로 `DrawDebugSphere`(명중=주황/빈사거리=하늘색) 추가.
  - **v2(라인) → v3(리본) → v4(사인 곡선 폭)** — 사용자 피드백: "구체가 아닌 평면으로 포물선을 포함해야" → 이후 스크린샷 레퍼런스(Skull and Bones류 — 양 끝이 뾰족하고 가운데가 볼록한 흰색 반투명 "돛/이파리" 모양) 공유받음. 경로점마다 `T = i/(N-1)`(0=발사 지점, 1=탄착 지점)에 대해 `HalfWidth = 0.5 × TrajectoryRibbonMaxWidth × sin(π×T)`로 폭을 줘서 양 끝은 0, 가운데서 최대폭이 되는 리본 생성 (신규 `EditDefaultsOnly` `TrajectoryRibbonMaxWidth`=500, BP에서 조정 가능). 위/아래로 절반씩 벌려 사각형으로 채우고 `DrawDebugMesh(World, Verts, Indices, Color)`로 그림(재질 에셋 불필요, 앞/뒤 winding 둘 다 넣어 양면에서 보이게). 색도 레퍼런스에 맞춰 파스텔 톤으로 교체(명중 예상=옅은 골드, 빈사거리=옅은 하늘색).
  - **버그: 초록 구체가 잔뜩 뭉쳐서 그물처럼 보임 (수정 완료, 원인 두 개 겹침)** — 스크린샷으로 발견, 사용자가 "여러 개 구체로 궤적을 구성한 것 아니냐"고 정확히 지적함.
    - **① 진짜 원인**: `PredictParams.DrawDebugType = EDrawDebugTrace::ForOneFrame`으로 켜뒀던 게 문제 — `UGameplayStatics::PredictProjectilePath` 내부(`GameplayStatics.cpp`)가 이 옵션일 때 **경로점마다 `DrawDebugSphere(반지름=ProjectileRadius(75), FColor::Green, ...)`를 하나씩** 찍는 방식으로 시각화함(선이 아니라 구체 나열). 경로점이 ~89개라 매 틱 89개의 초록 구체가 찍힘.
    - **② 겹친 버그**: 그 내부 `DrawDebugSphere` 호출도 `LifeTime=0.f, bPersistent=false`로 넘겨져서 `GetDebugLineLifeTime()`이 다시 라인배처 기본 수명(1초)으로 폴백 — 매 틱 89개씩 새로 찍히는데 1초씩 안 지워지니 순식간에 수천 개가 겹쳐 뭉친 그물처럼 보임. 조준을 놓아도 ~1초간 잔상처럼 남아 "상시로 떠 있다"는 인상을 줌.
    - **내 리본(`DrawDebugMesh`)의 `LifeTime` 문제는 그 전 세션에 이미 고쳐놨었지만(`GetWorld()->GetDeltaSeconds()`), 이 수천 개의 초록 구체 더미에 완전히 파묻혀서 리본이 보이는지조차 확인 불가능했던 것.**
    - **수정**: `PredictParams.DrawDebugType = EDrawDebugTrace::None`으로 변경 — 엔진의 자동 시각화(구체 나열)를 끄고, 우리가 직접 그리는 리본만 남김.
    - **교훈**: `DrawDebug*` 계열 함수에 `LifeTime<=0`을 넘기면(`bPersistent=false`일 때) "한 프레임"이 아니라 라인배처 기본 수명(1초)으로 폴백되는 버그성 동작이 **엔진 내부 여러 곳에 공통으로 깔려 있음**(`PredictProjectilePath`도 마찬가지). 우리 코드뿐 아니라 엔진이 대신 그려주는 디버그 시각화 옵션(`DrawDebugType` 같은 파라미터)을 켤 때도 내부적으로 뭘 그리는지 소스로 확인할 것 — "선일 것"이라고 짐작하지 말 것.
  - **버그: 리본이 칼날처럼 에지온으로 보임 (수정 완료)** — 구체 스팸을 없애고 리본을 확인하니 하얗고 얇은 세로 칼날 모양으로만 보임(사용자: "좌우로 평면인걸 원하지 위아래는 원한적이 없는데"). **원인**: 리본 폭 방향을 월드 Z(위/아래)로 고정했는데, 조준 카메라(`AimCameraArrow`)가 발사 방향을 거의 그대로 보고 있어서 카메라 시야 방향이 리본이 놓인 수직 평면과 거의 일치 — 그 평면을 옆(에지)에서 보는 꼴이 되어 리본이 얇은 선처럼 찌그러져 보임. **수정**: 폭 방향을 월드 Z 대신 **`FollowCamera->GetRightVector()`**(카메라 오른쪽 벡터)로 변경 — 화면 기준 항상 좌우로 넓은 빌보드 리본이 되도록 함. `DrawAimTrajectory`가 `FollowCamera` 존재를 전제로 하도록 가드 추가.
  - **[진단] 알파 90→220(거의 불투명), LifeTime을 `GetDeltaSeconds()`→고정 `0.1f`로 임시 변경** — 리본이 안 보인다는 문제(사실은 위 에지온 버그였음)를 조사하며 눈에 확실히 띄게 하려고 임시로 올려둔 값. **최종 확정 후 알파·LifeTime 다시 낮춰서 정리할 것.**
  - **[진단] `AddOnScreenDebugMessage(1001, ...)`로 `Side/Points/bHit/PathLen/MaxSimTime/Speed/Pitch/Yaw` 출력 중** — 원인 규명용, 확정되면 제거.
  - **v5: DrawDebugMesh(3D 월드) → UMG 화면 UI로 전면 교체 (2026-09-13, 사용자 제안)** — 사용자가 "그냥 UI 만들어서 휘게 하면 되지 않냐"고 제안. `UProceduralMeshComponent`+커스텀 머티리얼안(플러그인 활성화·`.uproject`/`Build.cs` 수정·머티리얼 에셋 필요)보다 훨씬 가벼운 방법으로 결정:
    - `APlayerShipPawn::UpdateAimTrajectoryUI()`(신규, `DrawAimTrajectory` 대체) — 3D 포물선 예측(`PredictProjectilePath`, 로직은 기존과 동일)까지는 같고, 그 뒤가 다름: 각 경로점을 `APlayerController::ProjectWorldLocationToScreen()`으로 화면 좌표로 투영 → `UWidgetLayoutLibrary::GetViewportScale()`로 DPI 보정 → 그 점들 사이를 짧고 회전된 `UImage` 막대(세그먼트)로 이어서 곡선처럼 보이게 함.
    - 위젯은 **WBP 에셋도 새 플러그인도 새 머티리얼도 필요 없이 전부 코드로 구성**: `CreateWidget<UUserWidget>()` → `WidgetTree->ConstructWidget<UCanvasPanel>()`를 루트로 설정 → `AddToViewport()`. 세그먼트(`UImage`)는 `FSlateColorBrush(FLinearColor)`로 단색 칠함(텍스처/머티리얼 리소스 불필요). 회전은 `SetRenderTransformAngle()` + `SetRenderTransformPivot(0,0.5)`(세그먼트 시작점 기준 회전), 위치/크기는 `UCanvasPanelSlot::SetPosition/SetSize`.
    - 세그먼트는 매 틱 새로 만들지 않고 `AimTrajectorySegments`(`TArray<UImage*>`) 풀에 재사용, 필요 개수보다 많으면 나머지는 `Collapsed`.
    - **`ENABLE_DRAW_DEBUG`에 안 묶여 있어 Shipping 빌드에서도 정상 작동** — 기존 3D 디버그 드로우 방식의 근본적 한계(패키징하면 안 보임)가 해결됨.
    - 폭: `AimTrajectoryMinThickness`(4px)~`AimTrajectoryMaxThickness`(16px), 시작·끝도 Min은 유지(사용자 요청: "양끝 다 뾰족하지 않은게 레퍼런스").
    - `PredictParams.SimFrequency`를 `AimTrajectorySegmentCount / MaxSimTime`으로 역산해서, 사거리/속도가 달라져도 항상 세그먼트 개수가 `AimTrajectorySegmentCount`(기본 24) 근처가 되도록 함(성능 고정).
    - `HandleAimCompleted()`에서 `HideAimTrajectoryUI()` 호출 — 조준 놓으면 위젯 숨김(`ESlateVisibility::Collapsed`).
    - **경로점 중 하나라도 화면 밖/카메라 뒤쪽이면(`ProjectWorldLocationToScreen` 실패) 그 프레임은 통째로 숨김** — 임시 처리, 화면 경계에서 잘리는 게 더 자연스러우면 나중에 개선.
    - `TrajectoryRibbonMinWidth/MaxWidth`(3D 리본 시절 프로퍼티) 삭제됨, `AimTrajectoryMinThickness/MaxThickness`로 대체.
    - **버그: 조준해도 아무것도 안 보임 (수정 완료)** — 원인: 경로점 중 **하나라도** `ProjectWorldLocationToScreen` 실패하면 그 프레임 전체를 숨기게 짜놨는데, 조준 카메라(`AimCameraArrow`)가 배에서 떨어져 나가 발사 방향을 보므로 **발사 지점(함포)이 오히려 카메라보다 뒤/시야 밖에 있는 경우가 흔함** — 그래서 항상 첫 점에서 실패해 매번 전체가 숨겨짐. **수정**: 맨 앞쪽에서 투영 실패하는 점들(카메라 뒤쪽)은 건너뛰고, 화면에 처음 들어오는 지점부터 사용 — 한 번 들어왔다가 다시 나가면 그때 끊음.
    - **버그: `CreateWidget<UUserWidget>()`이 매번 실패해 위젯 자체가 안 생김 (수정 완료)** — 에디터 로그에 "Abstract, Deprecated or Replaced classes are not allowed to be used to construct a user widget. UserWidget is one of these." 스팸. **원인**: `UUserWidget` 클래스 자체가 엔진에서 `Abstract`로 지정돼 있어서(디자이너가 실제 콘텐츠를 채운 서브클래스 없이는 못 쓰게 막아둔 것), `CreateWidget<UUserWidget>(PC, UUserWidget::StaticClass())`가 항상 거부됨. **수정**: `PlayerShipPawn.h`에 빈 서브클래스 `UAimTrajectoryWidget : public UUserWidget`(구현 내용 없음, `GENERATED_BODY()`만)을 추가 — 새 파일 없이 같은 헤더 안에 선언. `AimTrajectoryWidget` 타입과 `CreateWidget` 호출을 이걸로 교체.
  - **⚠️ 알아둘 것**: `DrawDebug*` 계열은 전부 `ENABLE_DRAW_DEBUG`가 꺼지는 **Shipping/Test 빌드에서 안 그려짐**(Development/DebugGame/에디터에서만 동작). 데모·플레이테스트 단계에선 문제없지만, 나중에 실제 배포용 패키징을 하게 되면 이 조준 궤적은 안 보임 — 그때 가서 진짜 화면 UI(위젯) 또는 `UProceduralMeshComponent`+커스텀 머티리얼로 교체 필요.
  - `OnAimTrajectoryUpdated` BlueprintImplementableEvent는 그대로 유지 — 나중에 화면 UI(최민승 담당)를 얹고 싶으면 그쪽에 바인딩하면 됨. **에디터 작업 없이 지금 바로 동작.**
- **포탄 기본값 보강** (`CannonballProjectile.cpp`) — `BP_Cannonball`에 메시가 없어도 보이도록 생성자에서 엔진 기본 구체(`/Engine/BasicShapes/Sphere.Sphere`)를 기본 `ProjectileMesh`로 지정(스케일 1.5 = 콜리전 반지름 75에 맞춤). `ProjectileMovement` 속도 3000→**9000**, 중력 스케일 0.5→**0.15** (Ship/_WorkLog P0 권장값 8000~10000 / 0.1~0.2 반영). BP에서 커스텀 메시로 오버라이드하면 그쪽이 우선이라 기존 작업물엔 영향 없음.
- **진단 로그 전부 제거 + 원상 복구**:
  - `ShipBase.cpp` — `FireCannonLeft/Right`를 조건 분해 전 한 줄 가드(`if (!A || !B || !C || !D) return;`)로 복원, `SpawnVolley`의 `[SpawnVolley]` 로그 제거.
  - `PlayerShipPawn.cpp` — `SetupPlayerInputComponent`의 `[Ship Input]`, `FireAimedCannon`의 `[FireAimedCannon]`, `HandleAimStarted`의 `[Aim] 조준 시작` 로그 제거.
  - `CannonballProjectile.h/.cpp` — `LifeSpanExpired()` override 자체를 삭제(기본 `AActor::LifeSpanExpired()`가 처리 = `Destroy()`), `OnHit`의 `[Cannonball] 명중` 로그 제거. 실제 로직(owner/self/동종 무시, `IgnoreActorWhenMoving`, `SetLifeSpan`)은 그대로 유지.
- **좌현 함포 판별은 코드 리뷰로 재확인, 변경 안 함** — `IsCameraOnRightSide()`의 `CrossProduct(ShipForward, CameraForward).Z`는 카메라의 배 기준 상대 요(yaw) `θ`에 대해 `sin θ`와 같음. 우현(θ>0, 이미 검증됨)에서 맞다면 좌현(θ<0)은 삼각함수 부호 대칭 때문에 자동으로 반대 부호가 나와야 정상 — 반전 없이 그대로 둠. **다만 실제 PIE 검증은 여전히 필요** (아래 인게임 체크리스트 4번).

---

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
- [x] ~~**`BP_Cannonball`**: `ProjectileMesh`에 Static Mesh...~~ → 2026-09-13 코드 기본값으로 해결(엔진 기본 구체 + 속도 9000 + 중력 0.15). 더 나은 커스텀 메시로 BP에서 덮어써도 됨(선택 사항으로 격하).
- [x] ~~**진단 로그 제거**~~ → 2026-09-13 완료. `PlayerShipPawn.cpp`/`ShipBase.cpp`/`CannonballProjectile.cpp` 전부 정리, `FireCannonL/R` 한 줄 조건 복원, `LifeSpanExpired` override 삭제.
- [x] ~~**`UCombatComponent::CalculateHitChance` 공식 재조정**~~ → 2026-09-13 `95 - 0.15×Distance`, 바닥 15로 교체 (여전히 임시, 김하선/기획 3.x 확인 필요).

### P1 — 에디터 조립 마무리 + 인게임 테스트
- [ ] **좌현 함포 발사 검증** — 조준 안 한 상태에서 카메라를 배 **좌현**에 두고 좌클릭 → 좌현 함포 나가는지. 우현은 확인됨. (2026-09-13: 코드 리뷰로는 `sin θ` 대칭이라 정상일 가능성 높음 — 그래도 PIE로 실측 확인 필요. 반대면 `IsCameraOnRightSide()`의 `>= 0.f` 반전.)
- [ ] **물리 밸런싱 최종값 확정** — 2026-09-13 기준 사용자가 "잘 동작한다"고 확인함. 남은 건 손맛 다듬기 수준 (`ForceMax`, `TurnTorqueStrength`, `ForceApplyOffsetZ`, `SelfRightingStrength`, `MaxTiltAngle` + `SailStepSize`, `AimAdjustRange`, `AimAdjustSpeed`). 배가 물에 낮게 뜨는 것도(로그상 배중심 Z 하락) 있으면 확인.
- [x] ~~**조준 궤적 UI**~~ → 2026-09-13 여러 커스텀 시각화(3D 리본 → 화면 UI 투영 → 3D 리본 재시도) 전부 문제가 있어서, 최종적으로 `PredictProjectilePathParams::DrawDebugType = ForOneFrame`(엔진 자동 디버그 구체)로 확정 — 정확도 검증됨, 모양은 투박함(6차 작업 기록 참고). 예쁜 시각화는 보류. `OnAimTrajectoryUpdated`는 남겨둠 — 나중에 화면 UI(최민승) 얹고 싶으면 그쪽에 바인딩.
- [ ] 조준 시야 가림이 하드 on/off라 툭 사라짐 — 부드러운 페이드는 반투명(dither) 머티리얼 필요. 데모용이면 현재로 OK.
- [ ] 닻 연출 `AnchorDropDepth`(현재 임시 800) — 실제 배 크기/수심 보고 조정.

### P2 — 적 AI 함선 (기획서에 없는 영역, 최소 버전)
- [ ] `AEnemyShipPawn : AShipBase` 신규 (새 파일 — 사용자가 Perforce에서 생성). `AShipBase`의 `SetSailPower`/`Turn`/`FireCannonLeft/Right`를 AI 컨트롤러/BehaviorTree 또는 상태머신에서 호출.
- [ ] 최소 상태 흐름: 순찰 → 발견 → 추격 → 사격.
- [x] ~~`CalculateHitChance` → 탄퍼짐 변환 로직 신설~~ → 2026-08-29(2차) `AShipBase::SpawnVolley`에서 명중률→반각 변환 구현. **단 공식 계수 재조정은 P0에 남음.** 적 함선은 GI 대신 자기 전투레벨을 쓰도록 `SpawnVolley`의 `GI->GetCombatLevel()` 부분 오버라이드 필요.

### 정리 (여유 될 때)
- [ ] `Public/ShipPawn.h` + `Private/ShipPawn.cpp` 삭제 (`AShipBase`로 완전 대체됨). 서민규에게 확인 후.
- [ ] `AShipBase::OnDestroyed_Implementation` — 현재 침몰 연출 없이 조작 불가 + 5초 후 `SetLifeSpan`. 나중에 침몰 애니메이션/이펙트로 교체.

### 2026-09-13 (2차) — 조준 궤적을 정식 `AimTrajectoryWidget` 클래스로 분리 ✅ 완료
- **신규 파일**: `Public/Ship/AimTrajectoryWidget.h` / `Private/Ship/AimTrajectoryWidget.cpp` — 사용자가 에디터 New C++ Class(Parent: UserWidget)로 생성, 위저드 보일러플레이트 그대로(내용 없음, `UAimTrajectoryWidget : public UUserWidget`).
- `PlayerShipPawn.h`(전방 선언 `class UAimTrajectoryWidget;`, 멤버 타입) / `.cpp`(`#include "Ship/AimTrajectoryWidget.h"`, `CreateWidget<UAimTrajectoryWidget>(PC, UAimTrajectoryWidget::StaticClass())`)를 이걸로 연결. 처음엔 `PlayerShipPawn.h` 안에 빈 서브클래스로 임베드했다가 정식 파일로 분리한 것 — 파일 구성 위 목록에 `AimTrajectoryWidget.*` 추가됨.
- **삽질 기록(재발 방지)**:
  1. 임베드했던 클래스 이름이 마지막 빌드 바이너리(리플렉션)에 남아있어서, New C++ Class 위저드가 "이름 이미 사용 중"으로 생성을 거부함 → 에디터 재시작으로 리플렉션 초기화해서 해결.
  2. 그런데 에디터 재시작 자체가 실패함 — 이 시점에 `PlayerShipPawn.h`가 아직 존재하지 않는 `AimTrajectoryWidget` 타입을 **전방 선언만으로** 참조하고 있어서, UHT가 "클래스를 찾을 수 없음"으로 컴파일 실패 → 에디터가 아예 안 열림.
  3. **교훈**: 새 UCLASS 타입을 참조하는 코드는, 그 타입의 실제 파일이 생기기 전까지는 **컴파일 가능한 임시 대체 타입**(여기선 `UUserWidget`)으로 되돌려서 프로젝트를 항상 빌드 가능한 상태로 유지할 것 — "다음에 파일 생기면 바꾸겠지"로 반쯤 걸친 상태로 두면 에디터 자체가 안 켜지는 사고로 이어짐.

---

## 인게임 검증 체크리스트 (P1)
빌드 후 `BP_PlayerShipPawn`을 물 있는 레벨에 배치, 조타핸들 상호작용으로 탑승:
1. 돛 입력(`IA_Sail`) 탭 → `CurrentSailPower`가 계단식으로 오르고 배가 전진
2. `IA_Turn` 좌/우 → 조향, **키 놓으면 회전 멈춤** (안 멈추면 `Completed` 바인딩 확인)
3. 파도/가속에도 배가 `MaxTiltAngle` 넘게 안 기울고, 기울면 서서히 복원
4. `IA_FireCannon`(좌클릭) → 시선 쪽 함포에서 브로드사이드(기본 5발)가 부채꼴로 발사, 포탄끼리 안 터짐, 수명(12s)까지 비행. 좌현도 확인.
5. `IA_Aim` 홀드 → 카메라가 발사 방향(배 옆, `AimCameraArrow` pose)으로 블렌드, 마우스로 ±조준, `HideOnAim` 태그 메시 숨겨짐. **조준 중엔 탄착 예상 지점까지 디버그 라인+구체가 보여야 함**(뭔가에 맞으면 주황, 빈 사거리면 하늘색) — Development/Editor 빌드는 별도 설정 없이 PIE 뷰포트에 바로 보임. 조준 놓으면 복원.
6. `IA_Anchor`(R) → 닻 내림/올림, 내린 상태에선 전진 불가·조향만 가능
7. `IA_Zoom`(휠) → 카메라 거리 보간
8. `IA_Interact` → 하선, 배 앞쪽에 플레이어 재배치

### 2026-09-13 (3차) — 조준 궤적 UI 두께·이음매 보완
- **피드백**: "곡선은 맞는데 너무 얇고, 탄착 지점 쪽에서 점들이 겹치면서 짤려 보임."
- **원인**: 경로점을 시간(`MaxSimTime`) 간격으로 균등하게 뽑았는데, 조준 카메라가 탄도를 거의 정면으로 보고 있어서 화면에 투영하면 원근 때문에 카메라에서 먼 쪽(탄착 지점 근처) 점들이 화면상에서 서로 훨씬 가까워짐 → 그 구간 세그먼트가 짧고 겹쳐서 이음매가 지저분하게(끊기듯) 보임.
- **수정** (`PlayerShipPawn.cpp` `UpdateAimTrajectoryUI`):
  - 원본 샘플을 최종 세그먼트 수보다 4배 촘촘히 뽑음(`RawSampleMultiplier=4`, `PredictParams.SimFrequency`에 반영).
  - 화면 좌표로 투영한 원본 점들을 **누적 거리(2D arc length) 기준으로 `AimTrajectorySegmentCount+1`개 균등 재배치**(리샘플) — 각 세그먼트 길이가 항상 고르게 나오도록 함. 시간 기준이 아니라 화면 거리 기준으로 뽑는 게 핵심.
  - 두께 `AimTrajectoryMinThickness/MaxThickness`를 `4~16px` → `12~34px`로 상향.
- 헤더의 기본값(`float` 초기값)이 바뀌어서 이번에도 Live Coding 불가 — 에디터 재시작 필요.

### 2026-09-13 (4차) — 궤적 미리보기 길이가 실제 포탄보다 짧게 잘리던 문제
- **피드백**: "포탄은 멀리 나가는데 궤적은 짧게 나와."
- **원인**: `UpdateAimTrajectoryUI()`의 `PredictParams.MaxSimTime`을 `MaxCannonRange ÷ LaunchSpeed`(사거리 추정치, 예: 8초)로 계산했는데, 실제 포탄의 실제 비행 시간 상한은 `ACannonballProjectile::LifeSpanSeconds`(기본 12초)임 — 서로 다른 두 숫자. 낮은 각도로 평평하게 멀리 나가는 샷일수록 실제로는 사거리 추정 시간(8초)보다 오래(최대 12초까지) 날아가므로, 미리보기가 실제 포탄보다 일찍 끊겨서 짧게 보임.
- **수정**: `ACannonballProjectile`에 `GetLifeSpanSeconds()` getter 추가(`GetInitialSpeed`/`GetProjectileGravityScale`와 같은 패턴), `PredictParams.MaxSimTime`을 이 값으로 교체 — 실제 포탄과 정확히 같은 시간만큼 미리보기도 시뮬레이션함.
- **참고(재발 방지)**: 빌드 시도 중 "Unable to delete hot-reload file: ...UnrealEditor-GameCapstone-0002.dll" 에러 발생 — 에디터가 켜진 채로 Visual Studio에서 빌드하면 dll이 잠겨서 빌드가 조용히 실패하고, 그 상태로 계속 예전 dll을 테스트하게 됨. **빌드 전엔 항상 에디터를 완전히 종료(작업 관리자에 `UnrealEditor.exe` 없는지 확인)할 것.**
- 헤더에 새 `UFUNCTION` 추가돼서 이번에도 Live Coding 불가 — 에디터 완전 재시작 필요.

### 2026-09-13 (5차) — 조준 궤적: 화면 UI(UMG) 폐기 → 3D 월드 리본으로 최종 확정
- **경위**: UMG 화면 투영 방식은 "그 순간 카메라 기준으로 미리 계산된 2D 좌표"라 카메라를 바꾸거나(F8 자유비행) 검증하기 어렵고, 실제로 화면 UI 궤적이 실제 포탄과 맞지 않는 문제가 있었음. 반면 `PredictProjectilePath`의 3D 디버그 구체(`DrawDebugType=ForOneFrame`)는 **정확했음**(사용자 확인) — 즉 예측 계산(속도/중력/수명) 자체는 처음부터 맞았고, 문제는 화면 UI로 한 번 더 투영·재배치하는 그 레이어에 있었던 것.
- **최종 결정**: 화면 UI(UMG, `AimTrajectoryWidget`/`CanvasPanel`/`UImage` 세그먼트) 전부 제거. **3D 월드 좌표에 직접 그리는 `DrawDebugMesh` 리본으로 복귀** — 2026-09-13(2차)에 만들어뒀던 카메라 오른쪽 벡터 빌보드 + 사인 곡선 폭(양 끝 `AimTrajectoryMinThickness`, 가운데 `AimTrajectoryMaxThickness`) 로직 그대로 재사용, 물리 파라미터는 그동안 고친 것 유지(`MaxSimTime = 포탄 LifeSpanSeconds`).
- **제거된 것**: `AimTrajectoryWidget`(신규 파일, `Public/Ship/AimTrajectoryWidget.h`+`Private/Ship/AimTrajectoryWidget.cpp`)는 **더 이상 참조 안 함** — 파일 자체는 남아있으나(빈 클래스) 프로젝트에서 미사용 상태. `AimTrajectoryCanvas`/`AimTrajectorySegments`/`AimTrajectoryColorHit`/`AimTrajectoryColorNoHit`/`HideAimTrajectoryUI()` 전부 삭제.
- **남은 것**: `AimTrajectorySegmentCount`(24), `AimTrajectoryMinThickness`(120cm)/`MaxThickness`(500cm) — cm 단위로 되돌림(화면 픽셀 단위였던 값 그대로 두면 안 됨, 실수로 안 바꾸면 리본이 거의 안 보일 정도로 얇아짐 — 실제로 이 실수를 했다가 고침).
- **알아둘 것 (재확인)**: `DrawDebugMesh`는 Development/에디터 빌드에서만 보임(Shipping 미지원). 지금 단계(데모/플레이테스트)엔 문제없음 — 나중에 실제 배포 패키징 시점에 `UProceduralMeshComponent`+커스텀 머티리얼로 교체 필요(제안했으나 이번엔 보류, 필요해지면 다시 논의).
- 진단 로그 정리: `PlayerShipPawn.cpp`의 `[AimTrajPreview]` 화면 로그, `CannonballProjectile.cpp`의 `[CannonballReal]` 로그 전부 제거(원인 규명 끝).
- 헤더에서 멤버 여러 개 삭제돼서 이번에도 Live Coding 불가 — 에디터 완전 재시작 필요.

### 2026-09-13 (6차) — 조준 궤적: 커스텀 리본도 폐기 → 엔진 자동 디버그 구체로 최종 확정
- **경위**: 3D `DrawDebugMesh` 리본(5차)도 사용자 확인 결과 "문제 있음" — 여러 차례(화면 UI, 3D 리본 재구성) 시도했지만 커스텀 시각화는 매번 예상과 다르게 나옴. **사용자 결정**: 더 이상 커스텀 시각화를 만들지 않고, `PredictProjectilePath`가 **자동으로** 그려주는 디버그 구체(`DrawDebugType = EDrawDebugTrace::ForOneFrame`) — 이 세션 초반에 "정상적인 궤적"이라고 직접 확인했던 바로 그 방식 — 으로 최종 확정.
- **수정**: `APlayerShipPawn::UpdateAimTrajectoryUI()`를 대폭 단순화 — `FPredictProjectilePathParams` 구성(속도/중력/수명 = 실제 `ACannonballProjectile` CDO 값, `MaxSimTime`=포탄 수명)까지만 하고, 커스텀 지오메트리(Verts/Indices/DrawDebugMesh)나 화면 투영 코드는 전부 제거. `PredictParams.DrawDebugType = EDrawDebugTrace::ForOneFrame`만 켜두면 엔진이 알아서 경로점마다 초록 구체를 그림.
- **제거된 프로퍼티**: `AimTrajectorySegmentCount`, `AimTrajectoryMinThickness`, `AimTrajectoryMaxThickness` (커스텀 지오메트리용, 더 이상 안 씀). `AimTrajectoryWidget.h/.cpp` 파일은 여전히 미사용 상태로 남아있음(삭제 여부는 나중에 결정).
- **트레이드오프(사용자도 인지)**: 모양은 투박함(경로점마다 반지름 75짜리 초록 구체 나열, 매 틱 다시 그려지며 라인배처 기본 수명(~1초) 폴백으로 살짝 뭉쳐 보임) — 대신 **정확도는 검증됨**. 예쁜 시각화(리본/UI)는 이번엔 보류, 필요해지면(예: 최종 데모 직전) 다시 시도.
- 헤더에서 프로퍼티 3개 삭제돼서 이번에도 Live Coding 불가 — 에디터 완전 재시작 필요.
- **교훈**: 이번 조준 궤적 작업 전체에서 — 커스텀 시각화(리본/화면 UI)를 여러 번 다르게 시도했지만 매번 새로운 문제(색상/방향/투영/원근)가 나왔음. 엔진이 이미 제공하는 자동 디버그 시각화가 "예쁘진 않지만 검증된" 선택지일 때는, 남은 시간이 촉박하면 커스텀 구현보다 그걸 그대로 쓰는 게 안전함.
