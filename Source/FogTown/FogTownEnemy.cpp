#include "FogTownEnemy.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "FogTownCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AFogTownEnemy::AFogTownEnemy()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(45.0f, 105.0f);
    GetCharacterMovement()->MaxWalkSpeed = 215.0f;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    bUseControllerRotationYaw = false;

    BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
    BodyMesh->SetupAttachment(RootComponent);
    BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 20.0f));
    BodyMesh->SetRelativeScale3D(FVector(0.85f, 0.85f, 2.1f));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if (Cylinder.Succeeded()) { BodyMesh->SetStaticMesh(Cylinder.Object); }

    EyeGlow = CreateDefaultSubobject<UPointLightComponent>(TEXT("EyeGlow"));
    EyeGlow->SetupAttachment(RootComponent);
    EyeGlow->SetRelativeLocation(FVector(35.0f, 0.0f, 95.0f));
    EyeGlow->SetIntensity(1600.0f);
    EyeGlow->SetAttenuationRadius(650.0f);
    EyeGlow->SetLightColor(FLinearColor(0.85f, 0.08f, 0.05f));
}

void AFogTownEnemy::BeginPlay()
{
    Super::BeginPlay();
    if (PatrolPoints.Num() == 0)
    {
        const FVector Origin = GetActorLocation();
        PatrolPoints.Add(Origin + FVector(1600.0f, 0.0f, 0.0f));
        PatrolPoints.Add(Origin + FVector(1600.0f, 900.0f, 0.0f));
        PatrolPoints.Add(Origin + FVector(-1600.0f, 900.0f, 0.0f));
        PatrolPoints.Add(Origin + FVector(-1600.0f, 0.0f, 0.0f));
    }
}

float AFogTownEnemy::GetStaticIntensity(const FVector& PlayerLocation) const
{
    const float Dist = FVector::Dist(GetActorLocation(), PlayerLocation);
    return FMath::Clamp(1.0f - (Dist - 250.0f) / 2200.0f, 0.0f, 1.0f);
}

void AFogTownEnemy::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    AttackCooldown = FMath::Max(0.0f, AttackCooldown - DeltaTime);

    AFogTownCharacter* Player = Cast<AFogTownCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
    if (!Player || Player->bDead) { return; }

    const FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
    const float Dist = ToPlayer.Size2D();
    FVector Target;
    float Speed = 215.0f;

    if (Dist < 1500.0f)
    {
        // Chase. It is slower than a sprint, faster than a walk: keep moving.
        Target = Player->GetActorLocation();
        Speed = 390.0f;
        if (Dist < 150.0f && AttackCooldown <= 0.0f)
        {
            Player->TakeFogDamage(16.0f);
            AttackCooldown = 1.4f;
        }
    }
    else
    {
        Target = PatrolPoints[PatrolIndex];
        if (FVector::Dist2D(GetActorLocation(), Target) < 180.0f)
        {
            PatrolIndex = (PatrolIndex + 1) % PatrolPoints.Num();
        }
    }

    GetCharacterMovement()->MaxWalkSpeed = Speed;
    FVector Direction = Target - GetActorLocation();
    Direction.Z = 0.0f;
    if (!Direction.IsNearlyZero())
    {
        AddMovementInput(Direction.GetSafeNormal(), 1.0f);
    }
}
