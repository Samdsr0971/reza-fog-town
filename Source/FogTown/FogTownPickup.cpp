#include "FogTownPickup.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "FogTownCharacter.h"
#include "UObject/ConstructorHelpers.h"

AFogTownPickup::AFogTownPickup()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    Mesh->SetupAttachment(RootComponent);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) { Mesh->SetStaticMesh(Cube.Object); }
    Mesh->SetRelativeScale3D(FVector(0.45f, 0.06f, 0.32f));

    Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
    Glow->SetupAttachment(RootComponent);
    Glow->SetIntensity(900.0f);
    Glow->SetAttenuationRadius(420.0f);
    Glow->SetLightColor(FLinearColor(1.0f, 0.82f, 0.45f));
    Glow->SetCastShadows(false);
}

void AFogTownPickup::SetGlowColor(const FLinearColor& Color)
{
    if (Glow) { Glow->SetLightColor(Color); }
}

void AFogTownPickup::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (bCollected) { return; }
    if (BaseZ == 0.0f) { BaseZ = GetActorLocation().Z; }
    FVector Loc = GetActorLocation();
    Loc.Z = BaseZ + FMath::Sin(GetWorld()->GetTimeSeconds() * 2.2f) * 9.0f;
    SetActorLocation(Loc);
    AddActorLocalRotation(FRotator(0.0f, 55.0f * DeltaTime, 0.0f));
}

void AFogTownPickup::Collect(AFogTownCharacter* Player)
{
    if (bCollected || !Player) { return; }
    bCollected = true;
    switch (Type)
    {
    case EFogPickupType::Flashlight:
        Player->bHasFlashlight = true;
        Player->GiveItem(TEXT("Flashlight"));
        Player->ShowMessage(CollectMessage.IsEmpty()
            ? TEXT("Flashlight. Press F. Now the east gate can open.")
            : CollectMessage, 6.0f);
        break;
    case EFogPickupType::StageItem:
        Player->GiveItem(ItemId);
        Player->ShowMessage(CollectMessage.IsEmpty() ? Title : CollectMessage, 6.0f);
        break;
    case EFogPickupType::Truth:
        Player->GiveItem(TEXT("Truth"));
        Player->ShowNote(Title, Body);
        break;
    case EFogPickupType::Note:
    default:
        Player->NotesFound++;
        Player->ShowNote(Title, Body);
        break;
    }
    Destroy();
}
