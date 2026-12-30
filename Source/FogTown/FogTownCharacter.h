#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "FogTownCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class USpotLightComponent;
class ACameraActor;

UCLASS()
class FOGTOWN_API AFogTownCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AFogTownCharacter();

    virtual void Tick(float DeltaTime) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    void TakeFogDamage(float Amount);
    void ShowMessage(const FString& Text, float Seconds = 4.0f);
    void ShowNote(const FString& Title, const FString& Body);
    bool HasItem(const FString& ItemId) const;
    void GiveItem(const FString& ItemId);
    void AdvanceStage(int32 NewStage);
    void WinGame();
    void SetObjective(const FString& Text);
    // In-engine cinematic: camera glides CamStart->CamEnd looking at
    // LookTarget while Title/Lines fade over letterbox bars. Skippable.
    void StartCutscene(float Duration, const FString& Title, const TArray<FString>& Lines,
        const FVector& CamStart, const FVector& CamEnd, const FVector& LookTarget, bool bIsEnding = false);
    void SkipCutscene();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FogTown")
    float Health = 100.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FogTown")
    float Stamina = 100.0f;

    // Current stage, 1..5. Stage 6 means the story is finished.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FogTown")
    int32 Stage = 1;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FogTown")
    bool bHasFlashlight = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FogTown")
    int32 NotesFound = 0;

    TSet<FString> Inventory;
    FString CurrentObjective = TEXT("Find a flashlight near the town entrance");
    FString CurrentMessage;
    float MessageTimeLeft = 0.0f;
    FString NoteTitle;
    FString NoteBody;
    float NoteTimeLeft = 0.0f;
    bool bDead = false;
    bool bWon = false;

    // Cutscene state, read by the HUD overlay.
    bool bInCutscene = false;
    bool bEndingCutscene = false;
    float CutsceneTime = 0.0f;
    float CutsceneDuration = 0.0f;
    FString CutsceneTitle;
    TArray<FString> CutsceneLines;

protected:
    virtual void BeginPlay() override;

    void MoveForward(float Value);
    void MoveRight(float Value);
    void Turn(float Value);
    void LookUp(float Value);
    void StartSprint();
    void StopSprint();
    void ToggleFlashlight();
    void Interact();

    UPROPERTY(VisibleAnywhere, Category = "FogTown")
    USpringArmComponent* CameraBoom;

    UPROPERTY(VisibleAnywhere, Category = "FogTown")
    UCameraComponent* FollowCamera;

    UPROPERTY(VisibleAnywhere, Category = "FogTown")
    USpotLightComponent* Flashlight;

    bool bSprinting = false;
    bool bFlashlightOn = false;

    void EndCutscene();
    ACameraActor* CutsceneCamera = nullptr;
    FVector CutsceneCamStart = FVector::ZeroVector;
    FVector CutsceneCamEnd = FVector::ZeroVector;
    FVector CutsceneLookTarget = FVector::ZeroVector;
};
