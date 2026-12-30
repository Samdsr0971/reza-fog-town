#include "FogTownDoor.h"
#include "Components/StaticMeshComponent.h"
#include "FogTownCharacter.h"
#include "UObject/ConstructorHelpers.h"

AFogTownDoor::AFogTownDoor()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    Mesh->SetupAttachment(RootComponent);
    Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) { Mesh->SetStaticMesh(Cube.Object); }
    ApplyScale();
}

void AFogTownDoor::ApplyScale()
{
    if (!Mesh) { return; }
    Mesh->SetRelativeScale3D(DoorScale);
    Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, DoorScale.Z * 50.0f));
}

void AFogTownDoor::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (bOpening && !bOpen)
    {
        OpenAmount = FMath::Min(1.0f, OpenAmount + DeltaTime * 0.45f);
        SetActorRotation(FRotator(0.0f, GetActorRotation().Yaw + DeltaTime * 48.0f, 0.0f));
        if (OpenAmount > 0.35f)
        {
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
        if (OpenAmount >= 1.0f)
        {
            bOpen = true;
        }
    }
}

void AFogTownDoor::TryOpen(AFogTownCharacter* Player)
{
    if (!Player || bOpen || bOpening) { return; }
    if (!Player->HasItem(RequiredItemId))
    {
        Player->ShowMessage(LockedMessage, 4.5f);
        return;
    }
    bOpening = true;
    Player->ShowMessage(OpenMessage, 6.0f);
    if (bWinOnOpen)
    {
        Player->WinGame();
    }
    else if (AdvancesToStage > 0)
    {
        Player->AdvanceStage(AdvancesToStage);
    }
}
