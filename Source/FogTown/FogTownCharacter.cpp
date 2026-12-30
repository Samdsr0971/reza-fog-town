#include "FogTownCharacter.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
#include "EngineUtils.h"
#include "FogTownDoor.h"
#include "FogTownPickup.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"

AFogTownCharacter::AFogTownCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);
    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
    GetCharacterMovement()->JumpZVelocity = 500.0f;
    GetCharacterMovement()->AirControl = 0.3f;
    GetCharacterMovement()->MaxWalkSpeed = 330.0f;

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 320.0f;
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->SocketOffset = FVector(0.0f, 55.0f, 65.0f);

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;

    Flashlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("Flashlight"));
    Flashlight->SetupAttachment(FollowCamera);
    Flashlight->SetRelativeLocation(FVector(25.0f, 18.0f, -12.0f));
    Flashlight->SetIntensity(45000.0f);
    Flashlight->SetAttenuationRadius(2600.0f);
    Flashlight->SetInnerConeAngle(24.0f);
    Flashlight->SetOuterConeAngle(42.0f);
    Flashlight->SetLightColor(FLinearColor(1.0f, 0.92f, 0.78f));
    Flashlight->SetCastShadows(true);
    Flashlight->SetVisibility(false); // earned in stage 1
}

void AFogTownCharacter::BeginPlay()
{
    Super::BeginPlay();
}

void AFogTownCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (bInCutscene)
    {
        CutsceneTime += DeltaTime;
        if (CutsceneCamera && CutsceneDuration > 0.0f)
        {
            const float Alpha = FMath::Clamp(CutsceneTime / CutsceneDuration, 0.0f, 1.0f);
            const float Smooth = Alpha * Alpha * (3.0f - 2.0f * Alpha);
            const FVector Pos = FMath::Lerp(CutsceneCamStart, CutsceneCamEnd, Smooth);
            CutsceneCamera->SetActorLocation(Pos);
            CutsceneCamera->SetActorRotation(
                UKismetMathLibrary::FindLookAtRotation(Pos, CutsceneLookTarget));
        }
        if (CutsceneTime >= CutsceneDuration)
        {
            EndCutscene();
        }
        return; // no gameplay while the film plays
    }

    const bool bMoving = GetVelocity().Size2D() > 40.0f;
    if (bSprinting && bMoving && Stamina > 0.0f && !bDead && !bWon)
    {
        Stamina = FMath::Max(0.0f, Stamina - 24.0f * DeltaTime);
        GetCharacterMovement()->MaxWalkSpeed = Stamina > 0.0f ? 560.0f : 330.0f;
    }
    else
    {
        Stamina = FMath::Min(100.0f, Stamina + 13.0f * DeltaTime);
        GetCharacterMovement()->MaxWalkSpeed = 330.0f;
    }

    if (MessageTimeLeft > 0.0f) { MessageTimeLeft -= DeltaTime; }
    if (NoteTimeLeft > 0.0f) { NoteTimeLeft -= DeltaTime; }

    if (bFlashlightOn && bHasFlashlight)
    {
        const float Flicker = 45000.0f + FMath::Sin(GetWorld()->GetTimeSeconds() * 31.0f) * 900.0f;
        Flashlight->SetIntensity(Flicker);
    }
}

void AFogTownCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &AFogTownCharacter::MoveForward);
    PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AFogTownCharacter::MoveRight);
    PlayerInputComponent->BindAxis(TEXT("Turn"), this, &AFogTownCharacter::Turn);
    PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &AFogTownCharacter::LookUp);
    PlayerInputComponent->BindAction(TEXT("Jump"), IE_Pressed, this, &ACharacter::Jump);
    PlayerInputComponent->BindAction(TEXT("Jump"), IE_Released, this, &ACharacter::StopJumping);
    PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Pressed, this, &AFogTownCharacter::StartSprint);
    PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Released, this, &AFogTownCharacter::StopSprint);
    PlayerInputComponent->BindAction(TEXT("Flashlight"), IE_Pressed, this, &AFogTownCharacter::ToggleFlashlight);
    PlayerInputComponent->BindAction(TEXT("Interact"), IE_Pressed, this, &AFogTownCharacter::Interact);
    PlayerInputComponent->BindAction(TEXT("SkipCutscene"), IE_Pressed, this, &AFogTownCharacter::SkipCutscene);
}

void AFogTownCharacter::MoveForward(float Value)
{
    if (bDead || bWon || bInCutscene || FMath::IsNearlyZero(Value)) { return; }
    const FRotator Yaw(0.0f, GetControlRotation().Yaw, 0.0f);
    AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Value);
}

void AFogTownCharacter::MoveRight(float Value)
{
    if (bDead || bWon || bInCutscene || FMath::IsNearlyZero(Value)) { return; }
    const FRotator Yaw(0.0f, GetControlRotation().Yaw, 0.0f);
    AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Value);
}

void AFogTownCharacter::Turn(float Value)
{
    if (!bInCutscene) { AddControllerYawInput(Value); }
}

void AFogTownCharacter::LookUp(float Value)
{
    if (!bInCutscene) { AddControllerPitchInput(Value); }
}

void AFogTownCharacter::StartSprint() { bSprinting = true; }
void AFogTownCharacter::StopSprint() { bSprinting = false; }

void AFogTownCharacter::ToggleFlashlight()
{
    if (bInCutscene) { SkipCutscene(); return; }
    if (!bHasFlashlight)
    {
        ShowMessage(TEXT("You have no flashlight yet. Search the entrance."), 3.0f);
        return;
    }
    bFlashlightOn = !bFlashlightOn;
    Flashlight->SetVisibility(bFlashlightOn);
}

void AFogTownCharacter::Interact()
{
    if (bInCutscene) { SkipCutscene(); return; }
    if (bDead || bWon) { return; }

    AActor* Best = nullptr;
    float BestDist = 340.0f;
    for (TActorIterator<AFogTownPickup> It(GetWorld()); It; ++It)
    {
        const float Dist = FVector::Dist(GetActorLocation(), It->GetActorLocation());
        if (Dist < BestDist) { BestDist = Dist; Best = *It; }
    }
    for (TActorIterator<AFogTownDoor> It(GetWorld()); It; ++It)
    {
        const float Dist = FVector::Dist(GetActorLocation(), It->GetActorLocation());
        if (Dist < BestDist) { BestDist = Dist; Best = *It; }
    }

    if (AFogTownPickup* Pickup = Cast<AFogTownPickup>(Best))
    {
        Pickup->Collect(this);
    }
    else if (AFogTownDoor* Door = Cast<AFogTownDoor>(Best))
    {
        Door->TryOpen(this);
    }
}

void AFogTownCharacter::TakeFogDamage(float Amount)
{
    if (bDead || bWon || bInCutscene) { return; }
    Health = FMath::Max(0.0f, Health - Amount);
    ShowMessage(TEXT("It touched you! Run!"), 2.5f);
    if (Health <= 0.0f)
    {
        bDead = true;
        GetCharacterMovement()->DisableMovement();
        ShowMessage(TEXT("The fog takes you. Press Esc and Play again."), 30.0f);
    }
}

void AFogTownCharacter::ShowMessage(const FString& Text, float Seconds)
{
    CurrentMessage = Text;
    MessageTimeLeft = Seconds;
}

void AFogTownCharacter::ShowNote(const FString& Title, const FString& Body)
{
    NoteTitle = Title;
    NoteBody = Body;
    NoteTimeLeft = 10.0f;
}

bool AFogTownCharacter::HasItem(const FString& ItemId) const
{
    return ItemId.IsEmpty() || Inventory.Contains(ItemId);
}

void AFogTownCharacter::GiveItem(const FString& ItemId)
{
    if (!ItemId.IsEmpty()) { Inventory.Add(ItemId); }
    // Each stage has 3 parts; picking up the stage item moves to part 3.
    if (ItemId == TEXT("Flashlight"))
    {
        SetObjective(TEXT("Part 2/3: cross the entrance district to the east gate"));
    }
    else if (ItemId == TEXT("ClinicKey"))
    {
        SetObjective(TEXT("Part 3/3: open the clinic district gate (east)"));
    }
    else if (ItemId == TEXT("SchoolKey"))
    {
        SetObjective(TEXT("Part 3/3: open the school district gate (east)"));
    }
    else if (ItemId == TEXT("HotelKey"))
    {
        SetObjective(TEXT("Part 3/3: open the hotel district gate (east)"));
    }
    else if (ItemId == TEXT("Truth"))
    {
        SetObjective(TEXT("Part 3/3: open the Hotel Mira door and leave the fog"));
    }
}

void AFogTownCharacter::SetObjective(const FString& Text)
{
    CurrentObjective = Text;
}

void AFogTownCharacter::AdvanceStage(int32 NewStage)
{
    if (NewStage <= Stage) { return; }
    Stage = NewStage;
    const FVector P = GetActorLocation();
    switch (Stage)
    {
    case 2:
        SetObjective(TEXT("Part 1/3: search the main street for the clinic key"));
        StartCutscene(7.0f, TEXT("STAGE 2 - MAIN STREET"),
            { TEXT("The street you grew up on. Every shop is dark."),
              TEXT("The radio starts to hiss. Something remembers you.") },
            P + FVector(-500.0f, -500.0f, 420.0f), P + FVector(500.0f, 300.0f, 260.0f),
            P + FVector(900.0f, 0.0f, 150.0f));
        break;
    case 3:
        SetObjective(TEXT("Part 1/3: reach the clinic, north side of the district"));
        StartCutscene(7.0f, TEXT("STAGE 3 - THE CLINIC"),
            { TEXT("Mother worked nights here, the winter the fog first came."),
              TEXT("Her locker key is still inside. Find the school key.") },
            P + FVector(-500.0f, 500.0f, 420.0f), P + FVector(500.0f, -300.0f, 260.0f),
            P + FVector(900.0f, 0.0f, 150.0f));
        break;
    case 4:
        SetObjective(TEXT("Part 1/3: cross the square to the school"));
        StartCutscene(7.0f, TEXT("STAGE 4 - THE SCHOOL"),
            { TEXT("Your classroom window is lit. It should not be."),
              TEXT("The hotel key was hidden where children hide secrets.") },
            P + FVector(-500.0f, -500.0f, 420.0f), P + FVector(500.0f, 300.0f, 260.0f),
            P + FVector(900.0f, 0.0f, 150.0f));
        break;
    case 5:
        SetObjective(TEXT("Part 1/3: reach Hotel Mira at the east end of the city"));
        StartCutscene(8.0f, TEXT("STAGE 5 - HOTEL MIRA"),
            { TEXT("One room was never rented. Your name is in its register."),
              TEXT("Read the truth. Then walk out of the fog.") },
            P + FVector(-600.0f, 0.0f, 520.0f), P + FVector(600.0f, 0.0f, 300.0f),
            P + FVector(1400.0f, 0.0f, 200.0f));
        break;
    default:
        break;
    }
}

void AFogTownCharacter::WinGame()
{
    if (bWon) { return; }
    Stage = 6;
    SetObjective(TEXT("You left the fog."));
    const FVector P = GetActorLocation();
    StartCutscene(14.0f, TEXT("FOG TOWN"),
        { TEXT("You never left this town. You stayed, and the fog stayed with you."),
          TEXT("Grief is a street that loops. Today, you walked it to the end."),
          TEXT("The radio is silent now. The morning is only morning."),
          TEXT("THE END - a game by Samdsr0971") },
        P + FVector(300.0f, 0.0f, 260.0f), P + FVector(-2600.0f, 0.0f, 1900.0f),
        P + FVector(1200.0f, 0.0f, 200.0f), true);
}

void AFogTownCharacter::StartCutscene(float Duration, const FString& Title,
    const TArray<FString>& Lines, const FVector& CamStart, const FVector& CamEnd,
    const FVector& LookTarget, bool bIsEnding)
{
    if (!GetWorld()) { return; }
    if (!CutsceneCamera)
    {
        CutsceneCamera = GetWorld()->SpawnActor<ACameraActor>(CamStart, FRotator::ZeroRotator);
    }
    if (!CutsceneCamera) { return; }

    bInCutscene = true;
    bEndingCutscene = bIsEnding;
    CutsceneTime = 0.0f;
    CutsceneDuration = FMath::Max(1.0f, Duration);
    CutsceneTitle = Title;
    CutsceneLines = Lines;
    CutsceneCamStart = CamStart;
    CutsceneCamEnd = CamEnd;
    CutsceneLookTarget = LookTarget;
    CutsceneCamera->SetActorLocation(CamStart);
    CutsceneCamera->SetActorRotation(UKismetMathLibrary::FindLookAtRotation(CamStart, LookTarget));

    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        PC->SetViewTargetWithBlend(CutsceneCamera, 0.8f);
    }
}

void AFogTownCharacter::SkipCutscene()
{
    if (bInCutscene) { EndCutscene(); }
}

void AFogTownCharacter::EndCutscene()
{
    const bool bWasEnding = bEndingCutscene;
    bInCutscene = false;
    bEndingCutscene = false;
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        PC->SetViewTargetWithBlend(this, 0.6f);
    }
    if (bWasEnding)
    {
        bWon = true;
        GetCharacterMovement()->DisableMovement();
    }
}
