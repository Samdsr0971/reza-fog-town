#pragma once

#include "CoreMinimal.h"
#include "FogTownStrings.h"
#include "GameFramework/Actor.h"
#include "FogTownPickup.generated.h"

class AFogTownCharacter;
class UPointLightComponent;
class UStaticMeshComponent;

// A glowing pickup: flashlight, pistol, ammo, a key, the truth, or a
// story note. All shown text is localized through EFogString keys.
UCLASS()
class FOGTOWN_API AFogTownPickup : public AActor
{
    GENERATED_BODY()

public:
    AFogTownPickup();

    virtual void Tick(float DeltaTime) override;

    void Configure(const FString& InItemId, EFogString InMessageKey);
    void ConfigureNote(EFogString InTitleKey, EFogString InBodyKey);
    void ConfigureAmmo(int32 InAmount);
    void Collect(AFogTownCharacter* Player);

protected:
    UPROPERTY(VisibleAnywhere, Category = "FogTown")
    UStaticMeshComponent* PickupMesh;

    UPROPERTY(VisibleAnywhere, Category = "FogTown")
    UPointLightComponent* GlowLight;

    FString ItemId;
    EFogString MessageKey = EFogString::MsgTruth;
    EFogString NoteTitleKey = EFogString::Note1Title;
    EFogString NoteBodyKey = EFogString::Note1Body;
    bool bIsNote = false;
    int32 AmmoAmount = 0;
    float BobPhase = 0.0f;
};
