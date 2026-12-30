#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "FogTownEnemy.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;

UCLASS()
class FOGTOWN_API AFogTownEnemy : public ACharacter
{
    GENERATED_BODY()

public:
    AFogTownEnemy();
    virtual void Tick(float DeltaTime) override;

    // 0 = far/silent, 1 = right next to the player. HUD uses it as radio static.
    float GetStaticIntensity(const FVector& PlayerLocation) const;

    UPROPERTY(EditAnywhere, Category = "FogTown")
    TArray<FVector> PatrolPoints;

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, Category = "FogTown")
    UStaticMeshComponent* BodyMesh;

    UPROPERTY(VisibleAnywhere, Category = "FogTown")
    UPointLightComponent* EyeGlow;

    int32 PatrolIndex = 0;
    float AttackCooldown = 0.0f;
};
