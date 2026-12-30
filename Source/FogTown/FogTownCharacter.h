#pragma once

#include "CoreMinimal.h"
#include "FogTownStrings.h"
#include "GameFramework/Character.h"
#include "FogTownCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class USpotLightComponent;
class UPointLightComponent;
class UStaticMeshComponent;
class UAudioComponent;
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
    void ShowMessage(EFogString Key, float Seconds = 4.0f);
    void ShowNote(EFogString TitleKey, EFogString BodyKey);
    bool HasItem(const FString& ItemId) const;
    void GiveItem(const FString& ItemId);
    void AdvanceStage(int32 NewStage);
    // Ending: 1 = escape, 2 = replacement, 3 = truth (all notes).
    void WinGame(int32 Ending);
    void SetObjective(EFogString Key);
    // Start menu: pick a language (number keys / L), then the opening
    // film plays. Opening camera data is stored by the level builder.
    void BeginLanguageSelect(const FVector& CamStart, const FVector& CamEnd,
        const FVector& LookTarget);
    void ChooseLanguage(int32 Index);
    // In-engine cinematic: camera glides CamStart->CamEnd looking at
    // LookTarget while Title/Lines fade over letterbox bars. Skippable.
    // TitleKey is only drawn when bHasTitle is true (opening uses the
    // literal game name instead, drawn by the HUD).
    void StartCutscene(float Duration, bool bHasTitle, EFogString TitleKey,
        const TArray<EFogString>& LineKeys,
        const FVector& CamStart, const FVector& CamEnd, const FVector& LookTarget,
        bool bIsEnding = false);
    void SkipCutscene();

    static constexpr int32 TotalNotes = 16;
    static constexpr int32 MagazineSize = 6;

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
    bool bHasPistol = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FogTown")
    int32 AmmoInMagazine = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FogTown")
    int32 ReserveAmmo = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FogTown")
    int32 NotesFound = 0;

    TSet<FString> Inventory;
    EFogString CurrentObjectiveKey = EFogString::ObjStart;
    EFogString CurrentMessageKey = EFogString::ObjStart;
    float MessageTimeLeft = 0.0f;
    EFogString NoteTitleKey = EFogString::Note1Title;
    EFogString NoteBodyKey = EFogString::Note1Body;
    float NoteTimeLeft = 0.0f;
    bool bDead = false;
    bool bWon = false;
    int32 EndingReached = 0;
    bool bChoosingLanguage = false;
    bool bReloading = false;

    // Cutscene state, read by the HUD overlay.
    bool bInCutscene = false;
    bool bEndingCutscene = false;
    float CutsceneTime = 0.0f;
    float CutsceneDuration = 0.0f;
    EFogString CutsceneTitleKey = EFogString::Open1;
    bool bCutsceneHasTitle = false;
    TArray<EFogString> CutsceneLineKeys;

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
    void Fire();
    void Reload();
    void CycleLanguage();
    void ChooseLanguage0() { ChooseLanguage(0); }
    void ChooseLanguage1() { ChooseLanguage(1); }
    void ChooseLanguage2() { ChooseLanguage(2); }
    void ChooseLanguage3() { ChooseLanguage(3); }
    void ChooseLanguage4() { ChooseLanguage(4); }
    void ChooseLanguage5() { ChooseLanguage(5); }
    void ChooseLanguage6() { ChooseLanguage(6); }
    void ChooseLanguage7() { ChooseLanguage(7); }
    void ChooseLanguage8() { ChooseLanguage(8); }
    void ChooseLanguage9() { ChooseLanguage(9); }
    void ChooseLanguage10() { ChooseLanguage(10); }
    void ChooseLanguage11() { ChooseLanguage(11); }

    UPROPERTY(VisibleAnywhere, Category = "FogTown")
    USpringArmComponent* CameraBoom;

    UPROPERTY(VisibleAnywhere, Category = "FogTown")
    UCameraComponent* FollowCamera;

    UPROPERTY(VisibleAnywhere, Category = "FogTown")
    USpotLightComponent* Flashlight;

    UPROPERTY(VisibleAnywhere, Category = "FogTown")
    UStaticMeshComponent* PistolMesh;

    UPROPERTY(VisibleAnywhere, Category = "FogTown")
    UPointLightComponent* MuzzleFlash;

    bool bSprinting = false;
    bool bFlashlightOn = false;
    float FireCooldown = 0.0f;
    float ReloadTimeLeft = 0.0f;
    float MuzzleFlashTimeLeft = 0.0f;
    float StepDistance = 0.0f;

    void UpdateAudio(float DeltaTime);
    UAudioComponent* WindLoop = nullptr;
    UAudioComponent* StaticLoop = nullptr;
    UAudioComponent* DroneLoop = nullptr;

    void EndCutscene();
    ACameraActor* CutsceneCamera = nullptr;
    FVector CutsceneCamStart = FVector::ZeroVector;
    FVector CutsceneCamEnd = FVector::ZeroVector;
    FVector CutsceneLookTarget = FVector::ZeroVector;
    FVector OpeningCamStart = FVector::ZeroVector;
    FVector OpeningCamEnd = FVector::ZeroVector;
    FVector OpeningLookTarget = FVector::ZeroVector;
};
