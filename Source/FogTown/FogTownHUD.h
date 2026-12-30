#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "FogTownHUD.generated.h"

class UFont;

// Canvas HUD: language menu, health/stamina, stage + objective, ammo,
// crosshair, radio static interference, messages, note reader,
// cutscene letterbox, death/win screens. All text localized.
UCLASS()
class FOGTOWN_API AFogTownHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;

protected:
    // Best-effort runtime font from Content/Fonts/Vazirmatn-Regular.ttf
    // for Persian/Arabic. Null when loading fails (engine font fallback).
    UFont* GetUiFont();
    UFont* CachedUiFont = nullptr;
    bool bFontLoadTried = false;
};
