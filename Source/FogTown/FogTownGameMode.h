#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "FogTownGameMode.generated.h"

UCLASS()
class FOGTOWN_API AFogTownGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AFogTownGameMode();
    virtual void BeginPlay() override;
};
