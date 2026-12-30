#include "FogTownHUD.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EngineUtils.h"
#include "FogTownCharacter.h"
#include "FogTownEnemy.h"
#include "Kismet/GameplayStatics.h"

void AFogTownHUD::DrawBar(float X, float Y, float W, float H, float Fraction, const FLinearColor& Color)
{
    DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f), X - 2.0f, Y - 2.0f, W + 4.0f, H + 4.0f);
    DrawRect(Color, X, Y, W * FMath::Clamp(Fraction, 0.0f, 1.0f), H);
}

void AFogTownHUD::DrawCenteredText(const FString& Text, float Y, float Scale, const FLinearColor& Color)
{
    float TextW = 0.0f;
    float TextH = 0.0f;
    GetTextSize(Text, TextW, TextH, GEngine->GetSmallFont(), Scale);
    DrawText(Text, Color, (Canvas->SizeX - TextW) * 0.5f, Y, GEngine->GetSmallFont(), Scale, false);
}

void AFogTownHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas) { return; }

    AFogTownCharacter* Player = Cast<AFogTownCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
    if (!Player) { return; }

    const float W = static_cast<float>(Canvas->SizeX);
    const float H = static_cast<float>(Canvas->SizeY);

    // ---- Cutscene / film overlay: letterbox bars, fading title + lines ----
    if (Player->bInCutscene)
    {
        const float BarH = H * 0.13f;
        DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 1.0f), 0.0f, 0.0f, W, BarH);
        DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 1.0f), 0.0f, H - BarH, W, BarH);

        const float T = Player->CutsceneDuration > 0.0f
            ? Player->CutsceneTime / Player->CutsceneDuration : 1.0f;
        const float FadeIn = FMath::Clamp(Player->CutsceneTime / 1.6f, 0.0f, 1.0f);
        const float FadeOut = FMath::Clamp((1.0f - T) * Player->CutsceneDuration / 1.2f, 0.0f, 1.0f);
        const float Alpha = FMath::Min(FadeIn, FadeOut);

        if (!Player->CutsceneTitle.IsEmpty())
        {
            DrawCenteredText(Player->CutsceneTitle, H * 0.30f, 3.0f,
                FLinearColor(0.92f, 0.88f, 0.80f, Alpha));
        }
        const int32 LineCount = Player->CutsceneLines.Num();
        if (LineCount > 0)
        {
            const int32 Index = FMath::Clamp(
                static_cast<int32>(T * static_cast<float>(LineCount)), 0, LineCount - 1);
            DrawCenteredText(Player->CutsceneLines[Index], H * 0.80f, 1.45f,
                FLinearColor(0.95f, 0.92f, 0.85f, Alpha));
        }
        DrawText(TEXT("Esc / Enter - skip"), FLinearColor(0.75f, 0.75f, 0.75f, 0.8f),
            W - 230.0f, H - BarH + 18.0f, GEngine->GetSmallFont(), 1.0f, false);
        return;
    }

    // Radio static: the closer a creature, the stronger the interference.
    float StaticIntensity = 0.0f;
    for (TActorIterator<AFogTownEnemy> It(GetWorld()); It; ++It)
    {
        StaticIntensity = FMath::Max(StaticIntensity, It->GetStaticIntensity(Player->GetActorLocation()));
    }
    if (StaticIntensity > 0.03f)
    {
        const int32 Lines = static_cast<int32>(StaticIntensity * 90.0f);
        for (int32 i = 0; i < Lines; ++i)
        {
            const float Y = FMath::FRand() * H;
            const float Alpha = StaticIntensity * FMath::FRandRange(0.05f, 0.35f);
            DrawRect(FLinearColor(0.9f, 0.9f, 0.9f, Alpha), 0.0f, Y, W, FMath::FRandRange(1.0f, 3.0f));
        }
        DrawText(FString::Printf(TEXT("RADIO STATIC %d%%"), static_cast<int32>(StaticIntensity * 100.0f)),
            FLinearColor(1.0f, 0.35f, 0.3f, 0.9f), 36.0f, 104.0f, GEngine->GetSmallFont(), 1.1f, false);
    }

    // Health / stamina
    DrawText(TEXT("HEALTH"), FLinearColor(0.9f, 0.9f, 0.9f), 36.0f, H - 92.0f, GEngine->GetSmallFont(), 1.0f, false);
    DrawBar(36.0f, H - 70.0f, 260.0f, 14.0f, Player->Health / 100.0f, FLinearColor(0.65f, 0.1f, 0.1f));
    DrawText(TEXT("STAMINA"), FLinearColor(0.9f, 0.9f, 0.9f), 36.0f, H - 48.0f, GEngine->GetSmallFont(), 1.0f, false);
    DrawBar(36.0f, H - 26.0f, 260.0f, 10.0f, Player->Stamina / 100.0f, FLinearColor(0.25f, 0.55f, 0.3f));

    // Stage + objective (each stage has 3 parts)
    const int32 ShownStage = FMath::Clamp(Player->Stage, 1, 5);
    DrawText(FString::Printf(TEXT("STAGE %d / 5"), ShownStage),
        FLinearColor(0.85f, 0.70f, 0.40f), 36.0f, 26.0f, GEngine->GetSmallFont(), 1.25f, false);
    DrawText(FString::Printf(TEXT("Objective: %s"), *Player->CurrentObjective),
        FLinearColor(0.95f, 0.9f, 0.75f), 36.0f, 54.0f, GEngine->GetSmallFont(), 1.15f, false);
    DrawText(FString::Printf(TEXT("Notes: %d    Flashlight: %s    Items: %d"),
            Player->NotesFound, Player->bHasFlashlight ? TEXT("YES") : TEXT("no"),
            Player->Inventory.Num()),
        FLinearColor(0.85f, 0.85f, 0.85f), 36.0f, 80.0f, GEngine->GetSmallFont(), 1.0f, false);
    DrawText(TEXT("WASD move  Mouse look  Shift run  F flashlight  E interact"),
        FLinearColor(0.7f, 0.7f, 0.7f, 0.8f), W - 560.0f, H - 34.0f, GEngine->GetSmallFont(), 1.0f, false);

    DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.7f), W * 0.5f - 2.0f, H * 0.5f - 2.0f, 4.0f, 4.0f);

    if (Player->MessageTimeLeft > 0.0f)
    {
        DrawCenteredText(Player->CurrentMessage, H * 0.78f, 1.35f, FLinearColor(0.98f, 0.94f, 0.82f));
    }

    if (Player->NoteTimeLeft > 0.0f)
    {
        DrawRect(FLinearColor(0.05f, 0.045f, 0.04f, 0.88f), W * 0.24f, H * 0.30f, W * 0.52f, H * 0.34f);
        DrawCenteredText(Player->NoteTitle, H * 0.34f, 1.5f, FLinearColor(0.95f, 0.85f, 0.6f));
        DrawCenteredText(Player->NoteBody, H * 0.44f, 1.15f, FLinearColor(0.92f, 0.9f, 0.85f));
    }

    if (Player->bDead)
    {
        DrawRect(FLinearColor(0.25f, 0.0f, 0.0f, 0.55f), 0.0f, 0.0f, W, H);
        DrawCenteredText(TEXT("THE FOG TAKES YOU"), H * 0.45f, 2.4f, FLinearColor(0.9f, 0.15f, 0.12f));
        DrawCenteredText(TEXT("Press Esc and Play again"), H * 0.54f, 1.2f, FLinearColor(0.9f, 0.85f, 0.8f));
    }

    if (Player->bWon)
    {
        DrawRect(FLinearColor(0.85f, 0.87f, 0.88f, 0.35f), 0.0f, 0.0f, W, H);
        DrawCenteredText(TEXT("YOU LEFT THE FOG"), H * 0.42f, 2.6f, FLinearColor(0.98f, 0.95f, 0.85f));
        DrawCenteredText(TEXT("FOG TOWN - a game by Samdsr0971"), H * 0.52f, 1.4f, FLinearColor(0.95f, 0.9f, 0.8f));
        DrawCenteredText(TEXT("Thank you for playing. Press Esc to stop."), H * 0.59f, 1.15f, FLinearColor(0.9f, 0.88f, 0.84f));
    }
}
