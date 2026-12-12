// 프로젝트 설정의 설명 페이지에 저작권 정보를 작성합니다.

// 같은 헤더가 여러 번 포함되어도 선언을 한 번만 읽게 합니다.
#pragma once

// CoreMinimal.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "CoreMinimal.h"

// UWaterBodyComponent 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class UWaterBodyComponent;
// UBuoyancyComponent 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class UBuoyancyComponent;
// AActor 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class AActor;
// UWorld 포인터나 참조를 선언할 수 있도록 형식을 미리 알립니다.
class UWorld;

// 수면 조회와 StarizonOcean 연결을 한곳에 모은 보조 함수 묶음입니다(UCLASS가 없어 UHT와 무관합니다).
namespace WaterSurfaceQuery
// 시작 블록: 수면 조회와 StarizonOcean 연결 보조 함수를 선언합니다.
{
    // 파도를 포함한 수면 정보를 조회합니다. 엔진 5.7의 GetWaterSurfaceInfoAtLocation은 파도 없는 평균 수면만 돌려주므로 이 함수가 대신합니다.
    // 입력과 출력은 기존 함수와 같고, 물 제외 영역 안이거나 조회에 실패하면 false를 돌려주며 출력은 바꾸지 않습니다.
    // OutDepth는 파도를 포함한 수면 기준 수심(cm)입니다. 기존 함수는 이 값을 채우지 않았습니다.
    // bIncludeWaves를 false로 주면 파도 없이 평균 수면만 조회해 비용을 줄일 수 있습니다.
    GAMECAPSTONE_API bool GetSurfaceInfoWithWaves(const UWaterBodyComponent* Water, const FVector& Location, FVector& OutSurface, FVector& OutNormal, FVector& OutVelocity, float& OutDepth, bool bIncludeWaves = true);

    // 부력 컴포넌트를 월드의 StarizonOcean 브리지에 등록해 FFT 파도가 기존 Water 부력에 전달되게 합니다.
    // 브리지가 없는 월드에서는 아무것도 하지 않고 false를 돌려줍니다(로그도 남기지 않습니다).
    // 브리지는 있으나 아직 설치 전이면 다음 틱에 몇 번 다시 시도합니다. 브리지에는 등록 해제 함수가 없고 소멸한 컴포넌트는 브리지가 스스로 정리합니다.
    GAMECAPSTONE_API bool RegisterWithStarizonBridge(UBuoyancyComponent* Buoyancy);

    // 월드에서 Location과 수평 거리가 가장 가까운 StarizonOcean 바다 표면(FFT 부력의 수면 공급자)을 찾습니다. 없으면 nullptr을 돌려줍니다.
    GAMECAPSTONE_API AActor* FindStarizonSurface(const UWorld* World, const FVector& Location);

    // 월드에 StarizonOcean 바람이 있고 프로젝트가 돛 추진 모드 A일 때만 플러그인의 돛 정렬 계수를 OutFactor에 돌려줍니다.
    // 그 밖의 경우에는 false를 돌려주므로 호출한 쪽은 기존 계산식을 그대로 쓰면 됩니다.
    // 플러그인 계수는 max(0, 수평 정렬도) x 풍속 / ReferenceSpeedMps이며 MaxFactor로 제한됩니다. 기존 MinWindAlignment 하한은 MinAlignment로 유지합니다.
    GAMECAPSTONE_API bool TryGetStarizonSailFactor(const AActor* Ship, const FVector& SailForward, float ReferenceSpeedMps, float MaxFactor, float MinAlignment, float& OutFactor);
// 종료 블록: 수면 조회와 StarizonOcean 연결 보조 함수 선언을 마칩니다.
}
