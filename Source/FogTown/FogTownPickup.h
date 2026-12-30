#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FogTownPickup.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class AFogTownCharacter;

UENUM()
enum class EFogPickupType : uint8
{
    Note,
    Flashlight,
    StageItem,
    Truth
};

UCLASS()
class FOGTOWN_API AFogTownPickup : public AActor
{
    GENERATED_BODY()

public:
    AFogTownPickup();
    virtual void Tick(float DeltaTime) override;
    void Collect(AFogTownCharacter* Player);
    void SetGlowColor(const FLinearColor& Color);

    UPROPERTY(EditAnywhere, Category = "FogTown")
    EFogPickupType Type = EFogPickupType::Note;

    // Inventory id granted on collect, e.g. "ClinicKey". Empty for notes.
    UPROPERTY(EditAnywhere, Category = "FogTown")
    FString ItemId;

    UPROPERTY(EditAnywhere, Category = "FogTown")
    FString Title = TEXT("Torn note");

    UPROPERTY(EditAnywhere, Category = "FogTown")
    FString Body = TEXT("The fog came back. Do not follow the streetlights.");

    UPROPERTY(EditAnywhere, Category = "FogTown")
    FString CollectMessage;

protected:
    UPROPERTY(VisibleAnywhere, Category = "FogTown")
    UStaticMeshComponent* Mesh;

    UPROPERTY(VisibleAnywhere, Category = "FogTown")
    UPointLightComponent* Glow;

    float BaseZ = 0.0f;
    bool bCollected = false;
};
