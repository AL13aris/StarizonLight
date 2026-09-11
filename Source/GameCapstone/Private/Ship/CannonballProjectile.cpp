// Fill out your copyright notice in the Description page of Project Settings.


#include "Ship/CannonballProjectile.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Ship/Damageable.h"

// Sets default values
ACannonballProjectile::ACannonballProjectile()
{
    PrimaryActorTick.bCanEverTick = false;

    CollisionComponent = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComponent"));
    CollisionComponent->InitSphereRadius(75.f);
    CollisionComponent->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    RootComponent = CollisionComponent;

    ProjectileMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ProjectileMesh"));
    ProjectileMesh->SetupAttachment(RootComponent);
    ProjectileMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); // 충돌 판정은 CollisionComponent가 전담

    ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
    ProjectileMovement->UpdatedComponent = CollisionComponent;
    ProjectileMovement->InitialSpeed = 3000.f;
    ProjectileMovement->MaxSpeed = 3000.f;
    ProjectileMovement->bRotationFollowsVelocity = true;
    ProjectileMovement->ProjectileGravityScale = 0.5f; // 포물선 궤적, 값은 나중에 튜닝

    CollisionComponent->OnComponentHit.AddDynamic(this, &ACannonballProjectile::OnHit);
}

void ACannonballProjectile::BeginPlay()
{
    Super::BeginPlay();

    // 자동 소멸 시간 — BP에서 편집한 LifeSpanSeconds가 여기서 반영됨 (생성자에서 하면 C++ 기본값만 잡힘)
    SetLifeSpan(LifeSpanSeconds);

    // 발사한 배와는 충돌 자체를 무시 — 스폰 지점이 선체에 가까워도 자기 배에 걸려 즉시 사라지지 않게
    if (AActor* FiringActor = GetOwner())
    {
        CollisionComponent->IgnoreActorWhenMoving(FiringActor, true);
    }
}

void ACannonballProjectile::LifeSpanExpired()
{
    UE_LOG(LogTemp, Warning, TEXT("[Cannonball] 수명(%.1fs) 만료로 소멸 — 위치 %s"),
        LifeSpanSeconds, *GetActorLocation().ToString()); // [진단 — 검증 후 제거]
    Super::LifeSpanExpired();
}

void ACannonballProjectile::OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
    // 자기 자신 / 발사한 배 / 다른 포탄은 무시 — 파괴하지 않고 그대로 비행
    if (!OtherActor || OtherActor == this || OtherActor == GetOwner() || OtherActor->IsA<ACannonballProjectile>())
    {
        return;
    }

    UE_LOG(LogTemp, Warning, TEXT("[Cannonball] 명중: %s"), *OtherActor->GetName()); // [진단 — 검증 후 제거]

    if (OtherActor->GetClass()->ImplementsInterface(UDamageable::StaticClass()))
    {
        IDamageable::Execute_ApplyDamage(OtherActor, Damage);
    }

    Destroy();
}



