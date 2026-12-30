#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FogTownDoor.generated.h"

class UStaticMeshComponent;
class AFogTownCharacter;

// A locked door or district gate. Opens when the player carries
// RequiredItemId (empty = always opens), optionally advancing the stage.
UCLASS()
class FOGTOWN_API AFogTownDoor : public AActor
{
    GENERATED_BODY()

public:
    AFogTownDoor();
    virtual void Tick(float DeltaTime) override;
    void TryOpen(AFogTownCharacter* Player);
    void ApplyScale();

    UPROPERTY(EditAnywhere, Category = "FogTown")
    FString RequiredItemId;

    UPROPERTY(EditAnywhere, Category = "FogTown")
    FString LockedMessage = TEXT("Locked.");

    UPROPERTY(EditAnywhere, Category = "FogTown")
    FString OpenMessage = TEXT("It opens...");

    // Stage to advance to when opened. 0 = no stage change.
    UPROPERTY(EditAnywhere, Category = "FogTown")
    int32 AdvancesToStage = 0;

    UPROPERTY(EditAnywhere, Category = "FogTown")
    bool bWinOnOpen = false;

    // Slab size in cube units (100cm each). Gates use a wide, tall slab.
    UPROPERTY(EditAnywhere, Category = "FogTown")
    FVector DoorScale = FVector(1.4f, 0.18f, 2.6f);

protected:
    UPROPERTY(VisibleAnywhere, Category = "FogTown")
    UStaticMeshComponent* Mesh;

    bool bOpening = false;
    bool bOpen = false;
    float OpenAmount = 0.0f;
};
