#include "FogTownGameMode.h"
#include "FogTownCharacter.h"
#include "FogTownHUD.h"
#include "FogTownLevelBuilder.h"

AFogTownGameMode::AFogTownGameMode()
{
    DefaultPawnClass = AFogTownCharacter::StaticClass();
    HUDClass = AFogTownHUD::StaticClass();
}

void AFogTownGameMode::BeginPlay()
{
    Super::BeginPlay();
    // The whole street is built in code, so any empty map becomes Fog Town.
    GetWorld()->SpawnActor<AFogTownLevelBuilder>(FVector::ZeroVector, FRotator::ZeroRotator);
}
