#pragma once

#include "CoreMinimal.h"
#include "FogTownStrings.h"
#include "GameFramework/Actor.h"
#include "FogTownLevelBuilder.generated.h"

class UStaticMesh;
class UMaterialInterface;

// Builds the whole Fog Town procedurally at BeginPlay on an empty map:
// a ~550m x 550m (30 hectare) foggy city in five gated districts,
// landmarks, creatures, pickups and story notes. No editor level work
// is needed; press Play and the city appears.
UCLASS()
class FOGTOWN_API AFogTownLevelBuilder : public AActor
{
    GENERATED_BODY()

public:
    AFogTownLevelBuilder();

protected:
    virtual void BeginPlay() override;

    // Shared helpers -------------------------------------------------
    UMaterialInterface* ColorMaterial(const FLinearColor& Color);
    AActor* SpawnBox(const FVector& Location, const FVector& Scale,
        const FLinearColor& Color, bool bCollide = true,
        const FRotator& Rotation = FRotator::ZeroRotator);
    AActor* SpawnCylinder(const FVector& Location, const FVector& Scale,
        const FLinearColor& Color, bool bCollide = true);
    void SpawnText(const FString& Text, const FVector& Location,
        float WorldSize, const FLinearColor& Color, float Yaw = 180.0f);
    void SpawnStreetlight(const FVector& Location, bool bLit);
    void SpawnCar(const FVector& Location, float Yaw, const FLinearColor& Color);
    void SpawnBuilding(const FVector& Center, float Width, float Depth,
        float Height, const FLinearColor& Color, bool bWindows = true);
    void SpawnFenceLine(float X, const TArray<float>& GateYs);
    class AFogTownDoor* SpawnGate(const FVector& Location,
        const FString& RequiredItem, EFogString LockedKey,
        EFogString OpenedKey, int32 AdvanceToStage);
    void SpawnPickup(const FVector& Location, const FString& ItemId,
        EFogString MessageKey);
    void SpawnNote(const FVector& Location, EFogString TitleKey, EFogString BodyKey);
    void SpawnAmmo(const FVector& Location, int32 Amount);
    void SpawnEnemy(const FVector& Location, const TArray<FVector>& Patrol);

    void BuildAtmosphere();
    void BuildCity();
    void BuildLandmarks();
    void BuildGameplay();

    UStaticMesh* CubeMesh = nullptr;
    UStaticMesh* CylinderMesh = nullptr;
    TMap<FString, UMaterialInterface*> MaterialCache;
    int32 RealLightCount = 0;
    int32 BuildingCount = 0;
};
