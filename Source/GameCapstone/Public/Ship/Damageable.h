// 프로젝트 설정의 설명 페이지에 저작권 정보를 작성합니다.

// 같은 헤더가 여러 번 포함되어도 선언을 한 번만 읽게 합니다.
#pragma once

// CoreMinimal.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "CoreMinimal.h"
// UObject/Interface.h에 선언된 형식과 함수를 이 구현에서 사용할 수 있게 포함합니다.
#include "UObject/Interface.h"
// 언리얼 헤더 도구가 생성한 Damageable 리플렉션 선언을 포함합니다.
#include "Damageable.generated.h"

// 언리얼 리플렉션용 인터페이스 형식입니다.
UINTERFACE(MinimalAPI)
// 언리얼 리플렉션에서 식별할 피해 처리 인터페이스 클래스를 선언합니다.
class UDamageable : public UInterface
// 시작 블록: 언리얼 리플렉션에서 식별할 피해 처리 인터페이스 클래스를 선언합니다.
{
	// 현재 클래스의 리플렉션과 생성에 필요한 언리얼 생성 코드를 삽입합니다.
	GENERATED_BODY()
// 종료 블록: 언리얼 리플렉션에서 식별할 피해 처리 인터페이스 클래스를 선언합니다.
};




// 피해 수신과 파괴 처리를 구현할 C++ 인터페이스 클래스를 선언합니다.
class GAMECAPSTONE_API IDamageable
// 시작 블록: 피해 수신과 파괴 처리를 구현할 C++ 인터페이스 클래스를 선언합니다.
{
	// 현재 클래스의 리플렉션과 생성에 필요한 언리얼 생성 코드를 삽입합니다.
	GENERATED_BODY()

// 구현 클래스가 상속하여 제공할 피해 처리 함수를 선언합니다.
public:

	// 받은 피해량을 내구도에 반영하는 처리를 C++ 기본 구현을 블루프린트에서 재정의할 수 있게 등록합니다.
	UFUNCTION(BlueprintNativeEvent, Category = "Combat")
	// 받은 피해량을 내구도에 반영하는 처리 함수를 선언합니다.
	void ApplyDamage(float Amount);

	// 내구도 소진 시 구현 객체에 파괴를 알리는 처리를 C++ 기본 구현을 블루프린트에서 재정의할 수 있게 등록합니다.
	UFUNCTION(BlueprintNativeEvent, Category = "Combat")
	// 내구도 소진 시 구현 객체에 파괴를 알리는 처리 함수를 선언합니다.
	void OnDestroyed();
// 종료 블록: 피해 수신과 파괴 처리를 구현할 C++ 인터페이스 클래스를 선언합니다.
};
