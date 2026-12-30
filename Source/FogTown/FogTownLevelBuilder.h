#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FogTownLevelBuilder.generated.h"

class UMaterialInstanceDynamic;
class UStaticMesh;

// Builds the whole Fog Town city procedurally at BeginPlay: a 6x6-block
// foggy city with five districts/stages, so the game works on any empty
// map with no editor-placed content.
UCLASS()
class FOGTOWN_API AFogTownLevelBuilder : public AActor
{
    GENERATED_BODY()

public:
    AFogTownLevelBuilder();
    virtual void BeginPlay() override;

private:
    AActor* SpawnBox(const FVector& Location, const FVector& Scale, const FLinearColor& Color, bool bCollide = true);
    void SpawnStreetlight(const FVector& Location, bool bLit, bool bRealLight);
    void SpawnSign(const FString& Text, const FVector& Location, const FRotator& Rotation, float Size, const FLinearColor& Color);
    void SpawnBuilding(const FVector& Center, float Footprint, float Height, const FLinearColor& Color, int32& Seed);
    void SpawnCar(const FVector& Location, float Yaw, const FLinearColor& Color);
    void SpawnFenceWithGate(float X, const FString& RequiredItemId, const FString& LockedMessage,
        const FString& OpenMessage, int32 AdvancesToStage);
    void SpawnNote(const FVector& Location, const FString& Title, const FString& Body);
    void SpawnItem(const FVector& Location, const FString& ItemId, const FString& Title,
        const FString& Message, const FLinearColor& GlowColor);
    void SpawnCreature(const FVector& Location, const TArray<FVector>& Patrol);
    void BuildAtmosphere();
    void BuildCity();
    void BuildLandmarks();
    void BuildGameplay();

    // Shared mesh/material caches keep actor and material counts sane.
    UStaticMesh* CubeMesh = nullptr;
    TMap<FString, UMaterialInstanceDynamic*> MaterialCache;
    bool bBuilt = false;
};
