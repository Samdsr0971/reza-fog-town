#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "FogTownHUD.generated.h"

UCLASS()
class FOGTOWN_API AFogTownHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;

private:
    void DrawBar(float X, float Y, float W, float H, float Fraction, const FLinearColor& Color);
    void DrawCenteredText(const FString& Text, float Y, float Scale, const FLinearColor& Color);
};
