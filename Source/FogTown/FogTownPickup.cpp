#include "FogTownPickup.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "FogTownAudio.h"
#include "FogTownCharacter.h"
#include "UObject/ConstructorHelpers.h"

AFogTownPickup::AFogTownPickup()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 0.05f;

    PickupMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PickupMesh"));
    RootComponent = PickupMesh;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) { PickupMesh->SetStaticMesh(Cube.Object); }
    PickupMesh->SetRelativeScale3D(FVector(0.32f, 0.32f, 0.12f));
    PickupMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PickupMesh->SetCastShadow(false);

    GlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("GlowLight"));
    GlowLight->SetupAttachment(RootComponent);
    GlowLight->SetIntensity(2600.0f);
    GlowLight->SetAttenuationRadius(650.0f);
    GlowLight->SetLightColor(FLinearColor(1.0f, 0.85f, 0.55f));
    GlowLight->SetCastShadows(false);
}

void AFogTownPickup::Configure(const FString& InItemId, EFogString InMessageKey)
{
    ItemId = InItemId;
    MessageKey = InMessageKey;
    bIsNote = false;
    AmmoAmount = 0;
}

void AFogTownPickup::ConfigureNote(EFogString InTitleKey, EFogString InBodyKey)
{
    bIsNote = true;
    NoteTitleKey = InTitleKey;
    NoteBodyKey = InBodyKey;
    AmmoAmount = 0;
    PickupMesh->SetRelativeScale3D(FVector(0.36f, 0.26f, 0.04f));
    GlowLight->SetLightColor(FLinearColor(0.75f, 0.85f, 1.0f));
}

void AFogTownPickup::ConfigureAmmo(int32 InAmount)
{
    bIsNote = false;
    ItemId = TEXT("");
    MessageKey = EFogString::MsgAmmo;
    AmmoAmount = InAmount;
    PickupMesh->SetRelativeScale3D(FVector(0.28f, 0.2f, 0.16f));
    GlowLight->SetLightColor(FLinearColor(1.0f, 0.55f, 0.3f));
}

void AFogTownPickup::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    BobPhase += DeltaTime * 2.2f;
    AddActorWorldRotation(FRotator(0.0f, 55.0f * DeltaTime, 0.0f));
    const float Pulse = 2600.0f + FMath::Sin(BobPhase) * 700.0f;
    GlowLight->SetIntensity(Pulse);
}

void AFogTownPickup::Collect(AFogTownCharacter* Player)
{
    if (!Player) { return; }
    FFogTownAudio::Play2D(this, TEXT("pickup.wav"), 0.9f);
    if (bIsNote)
    {
        Player->NotesFound++;
        Player->ShowNote(NoteTitleKey, NoteBodyKey);
    }
    else if (AmmoAmount > 0)
    {
        Player->ReserveAmmo += AmmoAmount;
        Player->ShowMessage(MessageKey, 4.0f);
    }
    else
    {
        Player->GiveItem(ItemId);
        if (ItemId == TEXT("Flashlight")) { Player->bHasFlashlight = true; }
        Player->ShowMessage(MessageKey, 5.0f);
    }
    Destroy();
}
