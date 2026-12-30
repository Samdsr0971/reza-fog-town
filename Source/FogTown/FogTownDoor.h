#pragma once

#include "CoreMinimal.h"
#include "FogTownStrings.h"
#include "GameFramework/Actor.h"
#include "FogTownDoor.generated.h"

class AFogTownCharacter;
class UStaticMeshComponent;

// A locked gate/door between districts, the hotel door, or the cult
// shrine. Opens (slides away) when the player interacts with the right
// item; otherwise shows a localized locked message. Special behaviours:
//  - AdvanceToStage > 0: opening starts that stage (with its film).
//  - bIsHotelDoor: interacting with the Truth starts an ending
//    (truth ending if all notes found, otherwise escape).
//  - bIsShrine: interacting with the Truth starts the replacement ending.
UCLASS()
class FOGTOWN_API AFogTownDoor : public AActor
{
    GENERATED_BODY()

public:
    AFogTownDoor();

    void Configure(const FString& InRequiredItem, EFogString InLockedKey,
        EFogString InOpenedKey, int32 InAdvanceToStage = 0,
        bool bInHotelDoor = false, bool bInShrine = false);
    void TryOpen(AFogTownCharacter* Player);
    bool IsOpen() const { return bOpen; }

protected:
    UPROPERTY(VisibleAnywhere, Category = "FogTown")
    UStaticMeshComponent* DoorMesh;

    FString RequiredItem;
    EFogString LockedKey = EFogString::Gate1Locked;
    EFogString OpenedKey = EFogString::Gate1Open;
    int32 AdvanceToStage = 0;
    bool bIsHotelDoor = false;
    bool bIsShrine = false;
    bool bOpen = false;
};
