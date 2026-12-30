#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "FogTownEnemy.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

// A fog creature: a former townsperson, neither alive nor dead. Patrols
// waypoints, chases the player in range, hurts on touch. The player's
// radio hisses louder the closer it is. It has health: pistol shots
// stagger it and finally make it fall.
UCLASS()
class FOGTOWN_API AFogTownEnemy : public ACharacter
{
    GENERATED_BODY()

public:
    AFogTownEnemy();

    virtual void Tick(float DeltaTime) override;

    void SetPatrolPoints(const TArray<FVector>& Points);
    // 0 = silent, 1 = creature right next to the player.
    float GetStaticIntensity(const FVector& PlayerLocation) const;
    // Returns true when this hit killed the creature.
    bool ApplyFogDamage(float Amount);
    bool IsDead() const { return bDead; }

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FogTown")
    float EnemyHealth = 100.0f;

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, Category = "FogTown")
    UStaticMeshComponent* BodyMesh;

    UPROPERTY(VisibleAnywhere, Category = "FogTown")
    UStaticMeshComponent* HeadMesh;

    UPROPERTY(VisibleAnywhere, Category = "FogTown")
    UPointLightComponent* EyeGlow;

    TArray<FVector> PatrolPoints;
    int32 PatrolIndex = 0;
    float AttackCooldown = 0.0f;
    float GroanCooldown = 0.0f;
    float StaggerTimeLeft = 0.0f;
    float FallTime = 0.0f;
    bool bDead = false;
    bool bWasChasing = false;
    FRotator DeathStartRotation = FRotator::ZeroRotator;
};
