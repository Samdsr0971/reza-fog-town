#include "FogTownEnemy.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "FogTownAudio.h"
#include "FogTownCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AFogTownEnemy::AFogTownEnemy()
{
    PrimaryActorTick.bCanEverTick = true;
    // Perf: 20 creatures ticking at 10 Hz is plenty for patrol/chase.
    PrimaryActorTick.TickInterval = 0.1f;

    GetCapsuleComponent()->InitCapsuleSize(40.0f, 95.0f);
    GetCharacterMovement()->MaxWalkSpeed = 215.0f;
    GetCharacterMovement()->bOrientRotationToMovement = true;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

    // Tall, gaunt placeholder figure: stretched cylinder body, pale head.
    BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
    BodyMesh->SetupAttachment(RootComponent);
    if (Cylinder.Succeeded()) { BodyMesh->SetStaticMesh(Cylinder.Object); }
    BodyMesh->SetRelativeScale3D(FVector(0.55f, 0.55f, 1.85f));
    BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BodyMesh->SetCastShadow(false);

    HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
    HeadMesh->SetupAttachment(RootComponent);
    if (Sphere.Succeeded()) { HeadMesh->SetStaticMesh(Sphere.Object); }
    HeadMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 105.0f));
    HeadMesh->SetRelativeScale3D(FVector(0.32f, 0.32f, 0.42f));
    HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HeadMesh->SetCastShadow(false);

    EyeGlow = CreateDefaultSubobject<UPointLightComponent>(TEXT("EyeGlow"));
    EyeGlow->SetupAttachment(RootComponent);
    EyeGlow->SetRelativeLocation(FVector(18.0f, 0.0f, 108.0f));
    EyeGlow->SetIntensity(900.0f);
    EyeGlow->SetAttenuationRadius(420.0f);
    EyeGlow->SetLightColor(FLinearColor(1.0f, 0.15f, 0.1f));
    EyeGlow->SetCastShadows(false);
}

void AFogTownEnemy::BeginPlay()
{
    Super::BeginPlay();
}

void AFogTownEnemy::SetPatrolPoints(const TArray<FVector>& Points)
{
    PatrolPoints = Points;
}

float AFogTownEnemy::GetStaticIntensity(const FVector& PlayerLocation) const
{
    const float Dist = FVector::Dist(GetActorLocation(), PlayerLocation);
    const float MaxDist = 2600.0f;
    if (Dist >= MaxDist) { return 0.0f; }
    return 1.0f - (Dist / MaxDist);
}

bool AFogTownEnemy::ApplyFogDamage(float Amount)
{
    if (bDead) { return false; }
    EnemyHealth -= Amount;
    StaggerTimeLeft = 0.55f;
    FFogTownAudio::Play2D(this, TEXT("creature_groan.wav"), 0.8f,
        FMath::FRandRange(0.85f, 1.15f));
    if (EnemyHealth <= 0.0f)
    {
        bDead = true;
        FallTime = 0.0f;
        DeathStartRotation = GetActorRotation();
        GetCharacterMovement()->DisableMovement();
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        EyeGlow->SetVisibility(false);
        return true;
    }
    return false;
}

void AFogTownEnemy::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (bDead)
    {
        // Fall over, sink into the fog, then remove.
        FallTime += DeltaTime;
        const float Alpha = FMath::Clamp(FallTime / 1.1f, 0.0f, 1.0f);
        FRotator Rot = DeathStartRotation;
        Rot.Pitch = FMath::Lerp(0.0f, 88.0f, Alpha);
        SetActorRotation(Rot);
        if (FallTime > 2.6f)
        {
            SetActorLocation(GetActorLocation() - FVector(0.0f, 0.0f, 60.0f * DeltaTime));
        }
        if (FallTime > 5.0f) { Destroy(); }
        return;
    }

    AttackCooldown = FMath::Max(0.0f, AttackCooldown - DeltaTime);
    GroanCooldown = FMath::Max(0.0f, GroanCooldown - DeltaTime);
    if (StaggerTimeLeft > 0.0f)
    {
        StaggerTimeLeft -= DeltaTime;
        return; // reeling from the shot
    }

    AFogTownCharacter* Player = Cast<AFogTownCharacter>(
        UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
    if (!Player || Player->bDead || Player->bWon ||
        Player->bInCutscene || Player->bChoosingLanguage)
    {
        return;
    }

    const FVector MyLocation = GetActorLocation();
    const FVector PlayerLocation = Player->GetActorLocation();
    const float DistToPlayer = FVector::Dist(MyLocation, PlayerLocation);

    // Only burn a real light when close enough to be seen in the fog.
    EyeGlow->SetVisibility(DistToPlayer < 3200.0f);

    const float ChaseRange = 1900.0f;
    const bool bChasing = DistToPlayer < ChaseRange;
    if (bChasing && !bWasChasing && GroanCooldown <= 0.0f)
    {
        FFogTownAudio::Play2D(this, TEXT("creature_groan.wav"), 0.9f);
        GroanCooldown = 6.0f;
    }
    bWasChasing = bChasing;

    if (bChasing)
    {
        GetCharacterMovement()->MaxWalkSpeed = 330.0f;
        const FVector Direction = (PlayerLocation - MyLocation).GetSafeNormal2D();
        AddMovementInput(Direction, 1.0f);

        if (DistToPlayer < 175.0f && AttackCooldown <= 0.0f)
        {
            AttackCooldown = 1.2f;
            Player->TakeFogDamage(12.0f);
        }
        if (DistToPlayer < 900.0f && GroanCooldown <= 0.0f)
        {
            FFogTownAudio::Play2D(this, TEXT("creature_groan.wav"), 0.6f,
                FMath::FRandRange(0.8f, 1.2f));
            GroanCooldown = FMath::FRandRange(4.0f, 8.0f);
        }
        return;
    }

    if (PatrolPoints.Num() == 0) { return; }
    GetCharacterMovement()->MaxWalkSpeed = 215.0f;
    const FVector Target = PatrolPoints[PatrolIndex % PatrolPoints.Num()];
    if (FVector::Dist2D(MyLocation, Target) < 160.0f)
    {
        PatrolIndex = (PatrolIndex + 1) % PatrolPoints.Num();
        return;
    }
    AddMovementInput((Target - MyLocation).GetSafeNormal2D(), 1.0f);
}
