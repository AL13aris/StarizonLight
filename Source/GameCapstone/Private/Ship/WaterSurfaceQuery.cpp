// 프로젝트 설정의 설명 페이지에 저작권 정보를 작성합니다.

// 이 구현이 선언을 사용하도록 자신의 헤더를 포함합니다.
#include "Ship/WaterSurfaceQuery.h"

// WaterBodyComponent.h에 선언된 물 영역 컴포넌트 형식과 함수를 사용할 수 있게 포함합니다.
#include "WaterBodyComponent.h"
// WaterBodyTypes.h에 선언된 수면 조회 플래그와 결과 형식을 사용할 수 있게 포함합니다.
#include "WaterBodyTypes.h"
// BuoyancyComponent.h에 선언된 Water 부력 컴포넌트를 사용할 수 있게 포함합니다.
#include "BuoyancyComponent.h"
// Engine/World.h에 선언된 월드 형식과 함수를 사용할 수 있게 포함합니다.
#include "Engine/World.h"
// GameFramework/Actor.h에 선언된 액터 형식과 함수를 사용할 수 있게 포함합니다.
#include "GameFramework/Actor.h"
// TimerManager.h에 선언된 다음 틱 예약 함수를 사용할 수 있게 포함합니다.
#include "TimerManager.h"
// UObjectHash.h에 선언된 클래스별 오브젝트 검색 함수를 사용할 수 있게 포함합니다.
#include "UObject/UObjectHash.h"
// StarizonOcean 플러그인의 Water 브리지 컴포넌트를 사용할 수 있게 포함합니다.
#include "WaterBridge/StarizonGPUBuoyancyBridgeComponent.h"
// StarizonOcean 플러그인의 바람 함수 라이브러리를 사용할 수 있게 포함합니다.
#include "Wind/StarizonWindLibrary.h"
// StarizonOcean 플러그인의 바람 상태 형식을 사용할 수 있게 포함합니다.
#include "Wind/StarizonWindTypes.h"
// StarizonOcean 프로젝트 설정의 돛 추진 모드 조회 함수를 사용할 수 있게 포함합니다.
#include "Settings/StarizonOceanProjectSettings.h"
// StarizonOcean 바다 표면 공급자 인터페이스를 사용할 수 있게 포함합니다.
#include "Ocean/StarizonOceanSurfaceProvider.h"
// 월드의 액터를 순회하는 TActorIterator를 사용할 수 있게 포함합니다.
#include "EngineUtils.h"

// 이 파일 안에서만 쓰는 내부 함수와 상수를 모읍니다.
namespace
// 시작 블록: 이 파일 안에서만 쓰는 내부 함수와 상수를 정의합니다.
{
    // 브리지가 아직 설치되지 않았을 때 다음 틱에 다시 시도할 최대 횟수입니다.
    constexpr int32 MaxBridgeRegisterRetries = 3;

    // 월드 안의 StarizonOcean 브리지 컴포넌트를 찾습니다. 없으면 nullptr을 돌려줍니다.
    UStarizonGPUBuoyancyBridgeComponent* FindStarizonBridge(UWorld* World)
    // 시작 블록: 월드 안의 브리지 컴포넌트를 찾는 함수를 정의합니다.
    {
        // 직전에 찾은 브리지를 기억해 통이 여러 개 생성돼도 매번 전체를 순회하지 않게 합니다.
        static TWeakObjectPtr<UStarizonGPUBuoyancyBridgeComponent> CachedBridge;
        // 기억해 둔 브리지가 같은 월드에서 아직 유효하면 그대로 돌려줍니다.
        if (CachedBridge.IsValid() && CachedBridge->GetWorld() == World)
        // 시작 블록: 기억해 둔 브리지를 재사용합니다.
        {
            // 기억해 둔 브리지를 돌려줍니다.
            return CachedBridge.Get();
        // 종료 블록: 기억해 둔 브리지를 재사용합니다.
        }
        // 클래스별 해시 테이블로 로드된 브리지 컴포넌트를 찾습니다(전체 오브젝트 순회보다 훨씬 빠릅니다).
        TArray<UObject*> Candidates;
        // 기본 객체(CDO)는 제외하고 브리지 컴포넌트를 모읍니다.
        GetObjectsOfClass(UStarizonGPUBuoyancyBridgeComponent::StaticClass(), Candidates, true, RF_ClassDefaultObject);
        // 모은 후보 중 이 월드의 것을 찾습니다.
        for (UObject* Candidate : Candidates)
        // 시작 블록: 브리지 컴포넌트 후보를 하나씩 검사합니다.
        {
            // 후보를 브리지 컴포넌트로 변환합니다.
            UStarizonGPUBuoyancyBridgeComponent* Bridge = Cast<UStarizonGPUBuoyancyBridgeComponent>(Candidate);
            // 무효하거나 다른 월드(에디터 월드 등)의 컴포넌트는 건너뜁니다.
            if (!IsValid(Bridge) || Bridge->GetWorld() != World)
            // 시작 블록: 이 월드의 브리지가 아닌 경우를 건너뜁니다.
            {
                // 다음 후보를 검사합니다.
                continue;
            // 종료 블록: 이 월드의 브리지가 아닌 경우를 건너뜁니다.
            }
            // 찾은 브리지를 다음 조회를 위해 기억합니다.
            CachedBridge = Bridge;
            // 찾은 브리지를 돌려줍니다.
            return Bridge;
        // 종료 블록: 브리지 컴포넌트 후보를 하나씩 검사합니다.
        }
        // 월드에 브리지가 없으면 nullptr을 돌려줍니다.
        return nullptr;
    // 종료 블록: 월드 안의 브리지 컴포넌트를 찾는 함수를 마칩니다.
    }

    // 브리지 등록을 시도하고 설치 전이면 다음 틱에 다시 시도합니다.
    bool RegisterInternal(TWeakObjectPtr<UBuoyancyComponent> WeakBuoyancy, int32 RetriesLeft)
    // 시작 블록: 브리지 등록 시도 함수를 정의합니다.
    {
        // 등록할 부력 컴포넌트가 아직 살아 있는지 확인합니다.
        UBuoyancyComponent* Buoyancy = WeakBuoyancy.Get();
        // 부력 컴포넌트가 속한 월드를 가져옵니다.
        UWorld* World = Buoyancy ? Buoyancy->GetWorld() : nullptr;
        // 게임 월드가 아니면(에디터 미리보기 등) 아무것도 하지 않습니다.
        if (!World || !World->IsGameWorld())
        // 시작 블록: 게임 월드가 아닌 경우를 처리합니다.
        {
            // 등록하지 않았음을 돌려줍니다.
            return false;
        // 종료 블록: 게임 월드가 아닌 경우를 처리합니다.
        }
        // 월드의 브리지를 찾습니다.
        UStarizonGPUBuoyancyBridgeComponent* Bridge = FindStarizonBridge(World);
        // 브리지가 없는 월드는 기존 동작을 그대로 두기 위해 조용히 끝냅니다.
        if (!Bridge)
        // 시작 블록: 브리지가 없는 경우를 처리합니다.
        {
            // 등록하지 않았음을 돌려줍니다.
            return false;
        // 종료 블록: 브리지가 없는 경우를 처리합니다.
        }
        // 브리지가 아직 파도를 설치하지 않았으면 등록이 거부되므로 나중에 다시 시도합니다.
        if (!Bridge->IsInstalled())
        // 시작 블록: 브리지 설치 전 상태를 처리합니다.
        {
            // 남은 시도 횟수가 있으면 다음 틱에 다시 시도하도록 예약합니다.
            if (RetriesLeft > 0)
            // 시작 블록: 다음 틱 재시도를 예약합니다.
            {
                // 컴포넌트가 사라져도 안전하도록 약한 참조만 붙잡은 채 다음 틱에 다시 등록을 시도합니다.
                World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateLambda([WeakBuoyancy, RetriesLeft]()
                // 시작 블록: 다음 틱에 실행할 재시도 본문입니다.
                {
                    // 남은 시도 횟수를 하나 줄여 다시 등록을 시도합니다.
                    RegisterInternal(WeakBuoyancy, RetriesLeft - 1);
                // 종료 블록: 다음 틱에 실행할 재시도 본문입니다.
                }));
            // 종료 블록: 다음 틱 재시도를 예약합니다.
            }
            // 재시도 횟수를 모두 쓴 경우에만 설정 오류 가능성을 경고합니다.
            else
            // 시작 블록: 재시도를 모두 쓴 경우를 처리합니다.
            {
                // 브리지가 설치되지 않은 이유(대상 Water Body, 평균 수면 Z 불일치 등)를 확인하도록 안내합니다.
                UE_LOG(LogTemp, Warning, TEXT("[StarizonBridge] %s: bridge exists but is not installed; buoyancy was not registered. Check TargetWaterBody and the mean surface Z."), *GetNameSafe(Buoyancy->GetOwner()));
            // 종료 블록: 재시도를 모두 쓴 경우를 처리합니다.
            }
            // 이번에는 등록하지 않았음을 돌려줍니다.
            return false;
        // 종료 블록: 브리지 설치 전 상태를 처리합니다.
        }
        // 브리지에 부력 컴포넌트를 등록합니다(비동기 경로를 쓰는 컴포넌트는 브리지가 거부합니다).
        const bool bRegistered = Bridge->RegisterBuoyancyComponent(Buoyancy);
        // 등록 결과를 소유 액터 이름과 함께 기록합니다.
        UE_LOG(LogTemp, Log, TEXT("[StarizonBridge] %s: RegisterBuoyancyComponent -> %s"), *GetNameSafe(Buoyancy->GetOwner()), bRegistered ? TEXT("registered") : TEXT("rejected (check bUseAsyncPath=false)"));
        // 등록 결과를 돌려줍니다.
        return bRegistered;
    // 종료 블록: 브리지 등록 시도 함수를 마칩니다.
    }
// 종료 블록: 이 파일 안에서만 쓰는 내부 함수와 상수 정의를 마칩니다.
}

// 파도를 포함한 수면 정보를 조회합니다.
bool WaterSurfaceQuery::GetSurfaceInfoWithWaves(const UWaterBodyComponent* Water, const FVector& Location, FVector& OutSurface, FVector& OutNormal, FVector& OutVelocity, float& OutDepth, bool bIncludeWaves)
// 시작 블록: 파도를 포함한 수면 조회 함수를 정의합니다.
{
    // 물 영역 컴포넌트가 없거나 무효이면 실패로 처리합니다.
    if (!IsValid(Water))
    // 시작 블록: 무효한 물 영역을 처리합니다.
    {
        // 조회하지 못했음을 돌려줍니다.
        return false;
    // 종료 블록: 무효한 물 영역을 처리합니다.
    }
    // 기존 함수가 요구하던 위치·법선·유속에 수심을 더해 조회 항목을 구성합니다(파도 포함 조회는 어차피 수심을 계산합니다).
    EWaterBodyQueryFlags QueryFlags = EWaterBodyQueryFlags::ComputeLocation | EWaterBodyQueryFlags::ComputeNormal
        // 유속과 수심 계산 항목을 함께 지정합니다.
        | EWaterBodyQueryFlags::ComputeVelocity | EWaterBodyQueryFlags::ComputeDepth;
    // 파도 포함이 요청되면 파도 계산 항목을 추가합니다.
    if (bIncludeWaves)
    // 시작 블록: 파도 계산 항목을 추가합니다.
    {
        // 수면 위치와 법선에 파도 변위를 반영하도록 지정합니다.
        QueryFlags |= EWaterBodyQueryFlags::IncludeWaves;
    // 종료 블록: 파도 계산 항목을 추가합니다.
    }
    // 가장 가까운 수면 정보를 조회합니다(실패하면 값 대신 오류가 들어 있습니다).
    const TValueOrError<FWaterBodyQueryResult, EWaterBodyQueryError> QueryResult = Water->TryQueryWaterInfoClosestToWorldLocation(Location, QueryFlags);
    // 조회가 실패했으면 실패로 처리합니다.
    if (!QueryResult.HasValue())
    // 시작 블록: 조회 실패를 처리합니다.
    {
        // 조회하지 못했음을 돌려줍니다.
        return false;
    // 종료 블록: 조회 실패를 처리합니다.
    }
    // 조회 결과를 참조로 가져옵니다.
    const FWaterBodyQueryResult& Query = QueryResult.GetValue();
    // 물 제외 영역 안이면 물이 없는 곳이므로 PlayerCharacter의 기존 처리와 같게 실패로 처리합니다.
    if (Query.IsInExclusionVolume())
    // 시작 블록: 물 제외 영역을 처리합니다.
    {
        // 조회하지 못했음을 돌려줍니다.
        return false;
    // 종료 블록: 물 제외 영역을 처리합니다.
    }
    // 파도가 반영된 수면 위치를 출력합니다.
    OutSurface = Query.GetWaterSurfaceLocation();
    // 파도가 반영된 수면 법선을 출력합니다.
    OutNormal = Query.GetWaterSurfaceNormal();
    // 물의 유속을 출력합니다.
    OutVelocity = Query.GetVelocity();
    // 파도가 반영된 수면 기준 수심을 출력합니다.
    OutDepth = Query.GetWaterSurfaceDepth();
    // 조회에 성공했음을 돌려줍니다.
    return true;
// 종료 블록: 파도를 포함한 수면 조회 함수를 마칩니다.
}

// 부력 컴포넌트를 StarizonOcean 브리지에 등록합니다.
bool WaterSurfaceQuery::RegisterWithStarizonBridge(UBuoyancyComponent* Buoyancy)
// 시작 블록: 브리지 등록 함수를 정의합니다.
{
    // 부력 컴포넌트가 없으면 등록할 것이 없습니다.
    if (!IsValid(Buoyancy))
    // 시작 블록: 무효한 부력 컴포넌트를 처리합니다.
    {
        // 등록하지 않았음을 돌려줍니다.
        return false;
    // 종료 블록: 무효한 부력 컴포넌트를 처리합니다.
    }
    // 약한 참조로 감싸 등록을 시도하고 필요하면 다음 틱에 다시 시도합니다.
    return RegisterInternal(TWeakObjectPtr<UBuoyancyComponent>(Buoyancy), MaxBridgeRegisterRetries);
// 종료 블록: 브리지 등록 함수를 마칩니다.
}

// 월드에서 가장 가까운 StarizonOcean 바다 표면을 찾습니다.
AActor* WaterSurfaceQuery::FindStarizonSurface(const UWorld* World, const FVector& Location)
// 시작 블록: 가장 가까운 바다 표면을 찾는 함수를 정의합니다.
{
    // 월드가 없으면 찾을 수 없습니다.
    if (!World)
    // 시작 블록: 월드가 없는 경우를 처리합니다.
    {
        // 찾지 못했음을 돌려줍니다.
        return nullptr;
    // 종료 블록: 월드가 없는 경우를 처리합니다.
    }
    // 지금까지 찾은 가장 가까운 표면을 보관합니다.
    AActor* Best = nullptr;
    // 가장 가까운 표면까지의 수평 거리 제곱을 보관합니다.
    double BestDistanceSq = TNumericLimits<double>::Max();
    // 월드의 모든 액터 가운데 바다 표면 공급자 인터페이스를 구현한 것만 고릅니다(여러 장의 바다 지원).
    for (TActorIterator<AActor> It(World); It; ++It)
    // 시작 블록: 월드 액터를 하나씩 검사합니다.
    {
        // 지금 검사하는 액터를 보관합니다.
        AActor* Candidate = *It;
        // 무효하거나 수면 공급자가 아닌 액터는 건너뜁니다.
        if (!IsValid(Candidate) || !Candidate->Implements<UStarizonOceanSurfaceProvider>())
        // 시작 블록: 수면 공급자가 아닌 액터를 건너뜁니다.
        {
            // 다음 액터를 검사합니다.
            continue;
        // 종료 블록: 수면 공급자가 아닌 액터를 건너뜁니다.
        }
        // 배 위치와 표면 위치의 수평 거리 제곱을 계산합니다.
        const double DistanceSq = FVector::DistSquaredXY(Candidate->GetActorLocation(), Location);
        // 더 가까운 표면이면 기억합니다.
        if (DistanceSq < BestDistanceSq)
        // 시작 블록: 더 가까운 표면을 기억합니다.
        {
            // 가장 가까운 표면을 갱신합니다.
            Best = Candidate;
            // 가장 가까운 거리를 갱신합니다.
            BestDistanceSq = DistanceSq;
        // 종료 블록: 더 가까운 표면을 기억합니다.
        }
    // 종료 블록: 월드 액터를 하나씩 검사합니다.
    }
    // 찾은 표면(없으면 nullptr)을 돌려줍니다.
    return Best;
// 종료 블록: 가장 가까운 바다 표면을 찾는 함수를 마칩니다.
}

// StarizonOcean 바람이 있을 때 돛 정렬 계수를 구합니다.
bool WaterSurfaceQuery::TryGetStarizonSailFactor(const AActor* Ship, const FVector& SailForward, float ReferenceSpeedMps, float MaxFactor, float MinAlignment, float& OutFactor)
// 시작 블록: 돛 정렬 계수 함수를 정의합니다.
{
    // 선박이 없거나 게임 월드가 아니면 플러그인 바람을 쓰지 않습니다.
    if (!IsValid(Ship) || !Ship->GetWorld() || !Ship->GetWorld()->IsGameWorld())
    // 시작 블록: 사용할 수 없는 상태를 처리합니다.
    {
        // 기존 계산식을 쓰도록 false를 돌려줍니다.
        return false;
    // 종료 블록: 사용할 수 없는 상태를 처리합니다.
    }
    // 모드 B에서는 플러그인이 0과 오류 메시지를 돌려주므로 호출하지 않고 기존 계산식을 쓰게 합니다.
    if (UStarizonOceanProjectSettings::GetSailPropulsionMode() != EStarizonSailPropulsionMode::AlignmentFactor)
    // 시작 블록: 돛 추진 모드가 A가 아닌 경우를 처리합니다.
    {
        // 기존 계산식을 쓰도록 false를 돌려줍니다.
        return false;
    // 종료 블록: 돛 추진 모드가 A가 아닌 경우를 처리합니다.
    }
    // 선박 위치의 플러그인 바람을 조회합니다(바람 소스가 없으면 bIsValid가 false입니다).
    const FStarizonWindState Wind = UStarizonWindLibrary::GetStarizonWindAt(Ship, Ship->GetActorLocation());
    // 플러그인 바람이 없으면 기존 계산식을 쓰도록 false를 돌려줍니다.
    if (!Wind.bIsValid)
    // 시작 블록: 플러그인 바람이 없는 경우를 처리합니다.
    {
        // 기존 계산식을 쓰도록 false를 돌려줍니다.
        return false;
    // 종료 블록: 플러그인 바람이 없는 경우를 처리합니다.
    }
    // 플러그인의 돛 정렬 계수를 구합니다(이 호출이 이 액터를 모드 A 사용으로 기록합니다).
    const float PluginFactor = UStarizonWindLibrary::GetSailAlignmentFactor(Ship, Ship->GetActorLocation(), SailForward, ReferenceSpeedMps, MaxFactor);
    // 풍속만으로 정해지는 세기 비율을 기존 식과 같은 방법으로 구합니다.
    const float StrengthRatio = ReferenceSpeedMps > 0.f ? FMath::Clamp(Wind.InstantSpeedMps / ReferenceSpeedMps, 0.f, FMath::Max(MaxFactor, 0.f)) : 0.f;
    // 역풍에서도 기존 MinWindAlignment만큼의 최소 추진이 남도록 하한을 계산합니다.
    const float MinimumFactor = FMath::Clamp(MinAlignment, 0.f, 1.f) * StrengthRatio;
    // 플러그인 계수와 최소 추진 중 큰 값을 사용합니다.
    OutFactor = FMath::Max(PluginFactor, MinimumFactor);
    // 플러그인 바람을 사용했음을 돌려줍니다.
    return true;
// 종료 블록: 돛 정렬 계수 함수를 마칩니다.
}
