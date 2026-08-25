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

    InitialLifeSpan = LifeSpanSeconds; // 아무것도 안 맞아도 일정 시간 후 자동 소멸
}

void ACannonballProjectile::BeginPlay()
{
    Super::BeginPlay();
}

void ACannonballProjectile::OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
    // 자기 자신이나 발사한 배(Owner)는 무시
    if (OtherActor && OtherActor != this && OtherActor != GetOwner())
    {
        if (OtherActor->GetClass()->ImplementsInterface(UDamageable::StaticClass()))
        {
            IDamageable::Execute_ApplyDamage(OtherActor, Damage);
        }
    }

    Destroy();
}



