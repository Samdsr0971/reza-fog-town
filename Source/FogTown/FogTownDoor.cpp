#include "FogTownDoor.h"
#include "Components/StaticMeshComponent.h"
#include "FogTownAudio.h"
#include "FogTownCharacter.h"
#include "UObject/ConstructorHelpers.h"

AFogTownDoor::AFogTownDoor()
{
    PrimaryActorTick.bCanEverTick = false;

    DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
    RootComponent = DoorMesh;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) { DoorMesh->SetStaticMesh(Cube.Object); }
    DoorMesh->SetCollisionProfileName(TEXT("BlockAll"));
    DoorMesh->SetCastShadow(false);
}

void AFogTownDoor::Configure(const FString& InRequiredItem, EFogString InLockedKey,
    EFogString InOpenedKey, int32 InAdvanceToStage, bool bInHotelDoor, bool bInShrine)
{
    RequiredItem = InRequiredItem;
    LockedKey = InLockedKey;
    OpenedKey = InOpenedKey;
    AdvanceToStage = InAdvanceToStage;
    bIsHotelDoor = bInHotelDoor;
    bIsShrine = bInShrine;
}

void AFogTownDoor::TryOpen(AFogTownCharacter* Player)
{
    if (!Player || bOpen) { return; }

    if (!Player->HasItem(RequiredItem))
    {
        Player->ShowMessage(LockedKey, 4.5f);
        return;
    }

    FFogTownAudio::Play2D(this, TEXT("door_creak.wav"), 0.95f);

    if (bIsHotelDoor)
    {
        bOpen = true;
        const bool bAllNotes = Player->NotesFound >= AFogTownCharacter::TotalNotes;
        Player->WinGame(bAllNotes ? 3 : 1);
        return;
    }
    if (bIsShrine)
    {
        bOpen = true;
        Player->WinGame(2);
        return;
    }

    bOpen = true;
    DoorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    DoorMesh->SetVisibility(false);
    Player->ShowMessage(OpenedKey, 4.0f);
    if (AdvanceToStage > 0)
    {
        Player->AdvanceStage(AdvanceToStage);
    }
}
