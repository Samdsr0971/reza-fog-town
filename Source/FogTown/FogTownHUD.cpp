#include "FogTownHUD.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EngineUtils.h"
#include "FogTownCharacter.h"
#include "FogTownEnemy.h"
#include "FogTownStrings.h"
#include "Internationalization/Text.h"
#include "Misc/Paths.h"
#include "Styling/SlateTypes.h" // FFontData / FCompositeFont (SlateCore)

// Runtime font loading, best effort: build a UFont whose composite font
// points at the Vazirmatn TTF shipped in Content/Fonts. This is the
// documented shape of runtime font creation (FCompositeFont +
// FFontData with a file path), but it is UNTESTED in a real engine:
// canvas text shaping for Persian/Arabic (letter joining, RTL order)
// may still be imperfect, and if anything fails we fall back to the
// engine's built-in small font. Vazirmatn covers Persian/Arabic/Latin;
// Chinese/Japanese/Korean/Russian glyphs depend on the engine font.
UFont* AFogTownHUD::GetUiFont()
{
    if (bFontLoadTried) { return CachedUiFont; }
    bFontLoadTried = true;

    const FString FontPath = FPaths::ProjectContentDir() /
        TEXT("Fonts") / TEXT("Vazirmatn-Regular.ttf");
    if (!FPaths::FileExists(FontPath)) { return nullptr; }

    UFont* Font = NewObject<UFont>(this, TEXT("FogTownUiFont"));
    if (!Font) { return nullptr; }
    Font->FontCacheType = EFontCacheType::Runtime;

    FFontData FontData(FontPath, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
    FTypefaceEntry Entry;
    Entry.Name = FName(TEXT("Regular"));
    Entry.Font = FontData;
    Font->CompositeFont.DefaultTypeface.Fonts.Add(Entry);
    Font->CompositeFont.DefaultTypeface.Fonts.Add(Entry); // fallback entry
    Font->LegacyFontSize = 24;

    CachedUiFont = Font;
    return CachedUiFont;
}

namespace
{
    FString S(EFogString Key) { return FFogTownStrings::Get(Key); }
}

void AFogTownHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas) { return; }

    AFogTownCharacter* Player = Cast<AFogTownCharacter>(GetOwningPawn());
    if (!Player) { return; }

    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    UFont* EngineFont = GEngine ? GEngine->GetSmallFont() : nullptr;
    UFont* UiFont = GetUiFont();
    const bool bRtl = FFogTownStrings::IsRightToLeft(FFogTownStrings::CurrentLanguage);
    UFont* Font = (bRtl && UiFont) ? UiFont : EngineFont;
    if (!Font) { Font = EngineFont; }
    if (!Font) { return; }

    auto TextSize = [&](const FString& Text, float Scale, float& OutW, float& OutH)
    {
        Canvas->TextSize(Font, Text, OutW, OutH, Scale, Scale);
    };
    auto DrawCentered = [&](const FString& Text, float Y, float Scale,
        const FLinearColor& Color)
    {
        float Tw = 0.0f, Th = 0.0f;
        TextSize(Text, Scale, Tw, Th);
        DrawText(Text, Color, (W - Tw) * 0.5f, Y, Font, Scale, false);
        return Th;
    };
    auto DrawWrappedCentered = [&](const FString& Text, float Y, float Scale,
        const FLinearColor& Color, float MaxWidth)
    {
        // Simple word wrap (also works for CJK by character fallback).
        TArray<FString> Lines;
        FString Current;
        TArray<FString> Words;
        Text.ParseIntoArray(Words, TEXT(" "), true);
        if (Words.Num() <= 1)
        {
            // No spaces (e.g. Chinese/Japanese): wrap by characters.
            for (int32 i = 0; i < Text.Len(); i += 28)
            {
                Lines.Add(Text.Mid(i, 28));
            }
        }
        else
        {
            for (const FString& Word : Words)
            {
                const FString Trial = Current.IsEmpty() ? Word : Current + TEXT(" ") + Word;
                float Tw = 0.0f, Th = 0.0f;
                TextSize(Trial, Scale, Tw, Th);
                if (Tw > MaxWidth && !Current.IsEmpty())
                {
                    Lines.Add(Current);
                    Current = Word;
                }
                else
                {
                    Current = Trial;
                }
            }
            if (!Current.IsEmpty()) { Lines.Add(Current); }
        }
        float LineY = Y;
        for (const FString& Line : Lines)
        {
            LineY += DrawCentered(Line, LineY, Scale, Color) + 6.0f;
        }
        return LineY;
    };

    // ---- Language select menu (before the opening film) ----
    if (Player->bChoosingLanguage)
    {
        DrawRect(FLinearColor(0.01f, 0.01f, 0.02f, 0.92f), 0.0f, 0.0f, W, H);
        DrawCentered(TEXT("FOG TOWN"), H * 0.10f, 3.2f,
            FLinearColor(0.92f, 0.90f, 0.85f));
        // Title in Persian + English so everyone can read the menu.
        UFont* MenuFont = UiFont ? UiFont : EngineFont;
        {
            const FString Title = FString(S(EFogString::ChooseLanguage)) +
                TEXT("  /  Choose your language");
            float Tw = 0.0f, Th = 0.0f;
            Canvas->TextSize(MenuFont, Title, Tw, Th, 1.5f, 1.5f);
            DrawText(Title, FLinearColor(0.85f, 0.80f, 0.65f),
                (W - Tw) * 0.5f, H * 0.20f, MenuFont, 1.5f, false);
        }
        const TCHAR* Keys[12] = { TEXT("1"), TEXT("2"), TEXT("3"), TEXT("4"),
            TEXT("5"), TEXT("6"), TEXT("7"), TEXT("8"), TEXT("9"), TEXT("0"),
            TEXT("-"), TEXT("=") };
        for (int32 i = 0; i < 12; ++i)
        {
            const EFogLanguage Lang = static_cast<EFogLanguage>(i);
            const bool bSelected = FFogTownStrings::CurrentLanguage == Lang;
            const FString Line = FString::Printf(TEXT("[ %s ]  %s"), Keys[i],
                *FFogTownStrings::LanguageNativeName(Lang));
            UFont* LineFont = (FFogTownStrings::IsRightToLeft(Lang) && UiFont)
                ? UiFont : EngineFont;
            float Tw = 0.0f, Th = 0.0f;
            Canvas->TextSize(LineFont, Line, Tw, Th, 1.45f, 1.45f);
            const float ColX = (i < 6) ? W * 0.28f : W * 0.60f;
            const float RowY = H * 0.32f + (i % 6) * H * 0.075f;
            if (bSelected)
            {
                DrawRect(FLinearColor(0.45f, 0.36f, 0.12f, 0.55f),
                    ColX - 14.0f, RowY - 4.0f, Tw + 28.0f, Th + 10.0f);
            }
            DrawText(Line, bSelected
                    ? FLinearColor(1.0f, 0.9f, 0.6f)
                    : FLinearColor(0.88f, 0.88f, 0.86f),
                ColX, RowY, LineFont, 1.45f, false);
        }
        DrawCentered(S(EFogString::LanguageHint), H * 0.82f, 1.15f,
            FLinearColor(0.65f, 0.65f, 0.62f));
        return;
    }

    // ---- Cutscene overlay ----
    if (Player->bInCutscene)
    {
        const float BarH = H * 0.11f;
        DrawRect(FLinearColor::Black, 0.0f, 0.0f, W, BarH);
        DrawRect(FLinearColor::Black, 0.0f, H - BarH, W, BarH);

        const float T = Player->CutsceneTime;
        const float Dur = FMath::Max(1.0f, Player->CutsceneDuration);
        const float FadeIn = FMath::Clamp(T / 1.6f, 0.0f, 1.0f);
        const float FadeOut = FMath::Clamp((Dur - T) / 1.6f, 0.0f, 1.0f);
        const float Alpha = FMath::Min(FadeIn, FadeOut);

        if (!Player->bCutsceneHasTitle)
        {
            // Opening / ending: big game name.
            DrawCentered(TEXT("F O G   T O W N"), H * 0.30f, 3.4f,
                FLinearColor(0.93f, 0.91f, 0.86f, Alpha));
        }
        else
        {
            DrawCentered(S(Player->CutsceneTitleKey), H * 0.26f, 2.2f,
                FLinearColor(0.93f, 0.91f, 0.86f, Alpha));
        }

        const int32 LineCount = Player->CutsceneLineKeys.Num();
        if (LineCount > 0)
        {
            const float Slot = Dur / LineCount;
            const int32 Index = FMath::Clamp(
                static_cast<int32>(T / Slot), 0, LineCount - 1);
            const float Local = (T - Index * Slot) / Slot;
            const float LineAlpha = FMath::Min(
                FMath::Clamp(Local / 0.18f, 0.0f, 1.0f),
                FMath::Clamp((1.0f - Local) / 0.18f, 0.0f, 1.0f));
            DrawWrappedCentered(S(Player->CutsceneLineKeys[Index]), H * 0.72f,
                1.55f, FLinearColor(0.90f, 0.88f, 0.82f, LineAlpha), W * 0.78f);
        }

        DrawCentered(S(EFogString::Skip), H - BarH * 0.62f, 1.0f,
            FLinearColor(0.55f, 0.55f, 0.52f, 0.9f));
        return;
    }

    // ---- Radio static interference ----
    float StaticIntensity = 0.0f;
    for (TActorIterator<AFogTownEnemy> It(GetWorld()); It; ++It)
    {
        if (!It->IsDead())
        {
            StaticIntensity = FMath::Max(StaticIntensity,
                It->GetStaticIntensity(Player->GetActorLocation()));
        }
    }
    if (StaticIntensity > 0.03f)
    {
        const int32 Lines = static_cast<int32>(StaticIntensity * 46.0f);
        for (int32 i = 0; i < Lines; ++i)
        {
            const float Y = FMath::FRandRange(0.0f, H);
            const float X = FMath::FRandRange(0.0f, W * 0.7f);
            const float Len = FMath::FRandRange(40.0f, W * 0.3f);
            DrawRect(FLinearColor(0.9f, 0.9f, 0.9f, StaticIntensity * 0.16f),
                X, Y, Len, 2.0f);
        }
    }

    // ---- Crosshair (pistol owned) ----
    if (Player->bHasPistol && !Player->bDead && !Player->bWon)
    {
        const float Cx = W * 0.5f;
        const float Cy = H * 0.5f;
        const FLinearColor Dot(0.95f, 0.93f, 0.85f, 0.9f);
        DrawRect(Dot, Cx - 1.0f, Cy - 11.0f, 2.0f, 7.0f);
        DrawRect(Dot, Cx - 1.0f, Cy + 4.0f, 2.0f, 7.0f);
        DrawRect(Dot, Cx - 11.0f, Cy - 1.0f, 7.0f, 2.0f);
        DrawRect(Dot, Cx + 4.0f, Cy - 1.0f, 7.0f, 2.0f);
    }

    // ---- Health / stamina ----
    const float BarX = 36.0f;
    const float BarW = 250.0f;
    DrawRect(FLinearColor(0.05f, 0.05f, 0.05f, 0.65f), BarX - 4.0f, H - 92.0f,
        BarW + 8.0f, 56.0f);
    DrawText(S(EFogString::Health), FLinearColor(0.85f, 0.70f, 0.68f),
        BarX, H - 112.0f, Font, 0.95f, false);
    DrawRect(FLinearColor(0.55f, 0.10f, 0.10f, 0.95f), BarX, H - 84.0f,
        BarW * FMath::Clamp(Player->Health / 100.0f, 0.0f, 1.0f), 15.0f);
    DrawRect(FLinearColor(0.20f, 0.45f, 0.55f, 0.95f), BarX, H - 62.0f,
        BarW * FMath::Clamp(Player->Stamina / 100.0f, 0.0f, 1.0f), 10.0f);

    // ---- Stage + objective ----
    const FString StageLine = FString::Printf(TEXT("%s %d/5"),
        *S(EFogString::Stage), FMath::Min(Player->Stage, 5));
    DrawText(StageLine, FLinearColor(0.85f, 0.80f, 0.62f), 36.0f, 30.0f,
        Font, 1.35f, false);
    DrawText(FString::Printf(TEXT("%s: %s"), *S(EFogString::Objective),
            *S(Player->CurrentObjectiveKey)), FLinearColor(0.92f, 0.90f, 0.84f),
        36.0f, 62.0f, Font, 1.3f, false);

    // ---- Notes / radio / ammo (top right) ----
    const FString NotesLine = FString::Printf(TEXT("%s %d/%d"),
        *S(EFogString::Notes), Player->NotesFound, AFogTownCharacter::TotalNotes);
    {
        float Tw = 0.0f, Th = 0.0f;
        TextSize(NotesLine, 1.2f, Tw, Th);
        DrawText(NotesLine, FLinearColor(0.80f, 0.82f, 0.86f),
            W - Tw - 36.0f, 30.0f, Font, 1.2f, false);
    }
    const FString RadioLine = FString::Printf(TEXT("%s %d%%"),
        *S(EFogString::RadioStatic), static_cast<int32>(StaticIntensity * 100.0f));
    {
        float Tw = 0.0f, Th = 0.0f;
        TextSize(RadioLine, 1.2f, Tw, Th);
        const FLinearColor RadioColor = StaticIntensity > 0.55f
            ? FLinearColor(1.0f, 0.35f, 0.3f)
            : FLinearColor(0.80f, 0.82f, 0.86f);
        DrawText(RadioLine, RadioColor, W - Tw - 36.0f, 58.0f, Font, 1.2f, false);
    }
    if (Player->bHasPistol)
    {
        const FString AmmoLine = Player->bReloading
            ? S(EFogString::MsgReloading)
            : FString::Printf(TEXT("%s %d / %d"), *S(EFogString::Ammo),
                Player->AmmoInMagazine, Player->ReserveAmmo);
        float Tw = 0.0f, Th = 0.0f;
        TextSize(AmmoLine, 1.5f, Tw, Th);
        const FLinearColor AmmoColor = Player->AmmoInMagazine == 0
            ? FLinearColor(1.0f, 0.4f, 0.35f)
            : FLinearColor(0.95f, 0.90f, 0.75f);
        DrawText(AmmoLine, AmmoColor, W - Tw - 36.0f, H - 84.0f, Font, 1.5f, false);
    }

    // ---- Controls hint ----
    DrawText(S(EFogString::Controls), FLinearColor(0.62f, 0.62f, 0.60f, 0.9f),
        36.0f, H - 34.0f, Font, 1.05f, false);

    // ---- Message ----
    if (Player->MessageTimeLeft > 0.0f && !Player->bDead && !Player->bWon)
    {
        DrawWrappedCentered(S(Player->CurrentMessageKey), H * 0.78f, 1.45f,
            FLinearColor(0.96f, 0.93f, 0.85f), W * 0.8f);
    }

    // ---- Note reader ----
    if (Player->NoteTimeLeft > 0.0f)
    {
        const float PanelW = W * 0.52f;
        const float PanelX = (W - PanelW) * 0.5f;
        const float PanelY = H * 0.30f;
        DrawRect(FLinearColor(0.08f, 0.07f, 0.05f, 0.88f),
            PanelX, PanelY, PanelW, H * 0.34f);
        DrawWrappedCentered(S(Player->NoteTitleKey), PanelY + 22.0f, 1.5f,
            FLinearColor(0.95f, 0.88f, 0.66f), PanelW - 60.0f);
        DrawWrappedCentered(S(Player->NoteBodyKey), PanelY + 78.0f, 1.35f,
            FLinearColor(0.90f, 0.88f, 0.82f), PanelW - 60.0f);
    }

    // ---- Death / win ----
    if (Player->bDead)
    {
        DrawRect(FLinearColor(0.05f, 0.0f, 0.0f, 0.72f), 0.0f, 0.0f, W, H);
        DrawCentered(S(EFogString::DeadTitle), H * 0.42f, 2.6f,
            FLinearColor(0.85f, 0.25f, 0.22f));
        DrawWrappedCentered(S(EFogString::DeadHint), H * 0.52f, 1.4f,
            FLinearColor(0.85f, 0.82f, 0.78f), W * 0.7f);
    }
    if (Player->bWon)
    {
        DrawRect(FLinearColor(0.02f, 0.03f, 0.04f, 0.72f), 0.0f, 0.0f, W, H);
        const EFogString TitleKey = Player->EndingReached == 2
            ? EFogString::EndingReplaceTitle
            : (Player->EndingReached == 3
                ? EFogString::EndingTruthTitle
                : EFogString::EndingEscapeTitle);
        DrawCentered(S(TitleKey), H * 0.40f, 2.6f,
            FLinearColor(0.92f, 0.88f, 0.72f));
        DrawCentered(S(EFogString::WinCredit), H * 0.52f, 1.5f,
            FLinearColor(0.85f, 0.82f, 0.78f));
        DrawWrappedCentered(S(EFogString::WinHint), H * 0.60f, 1.25f,
            FLinearColor(0.75f, 0.73f, 0.70f), W * 0.7f);
    }
}
