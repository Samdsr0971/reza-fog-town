#include "FogTownCharacter.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "FogTownAudio.h"
#include "FogTownDoor.h"
#include "FogTownEnemy.h"
#include "FogTownPickup.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "UObject/ConstructorHelpers.h"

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
    GetCharacterMovement()->MaxWalkSpeed = 360.0f;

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

    // Placeholder pistol: a dark box in the lower-right of the camera.
    PistolMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PistolMesh"));
    PistolMesh->SetupAttachment(FollowCamera);
    PistolMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PistolMesh->SetCastShadow(false);
    PistolMesh->SetRelativeLocation(FVector(55.0f, 28.0f, -22.0f));
    PistolMesh->SetRelativeScale3D(FVector(0.42f, 0.09f, 0.14f));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) { PistolMesh->SetStaticMesh(Cube.Object); }
    PistolMesh->SetVisibility(false); // earned in stage 2

    MuzzleFlash = CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleFlash"));
    MuzzleFlash->SetupAttachment(FollowCamera);
    MuzzleFlash->SetRelativeLocation(FVector(85.0f, 28.0f, -18.0f));
    MuzzleFlash->SetIntensity(60000.0f);
    MuzzleFlash->SetAttenuationRadius(1400.0f);
    MuzzleFlash->SetLightColor(FLinearColor(1.0f, 0.72f, 0.35f));
    MuzzleFlash->SetCastShadows(false);
    MuzzleFlash->SetVisibility(false);
}

void AFogTownCharacter::BeginPlay()
{
    Super::BeginPlay();
    WindLoop = FFogTownAudio::StartLoop(this, TEXT("wind_loop.wav"), 0.35f);
    StaticLoop = FFogTownAudio::StartLoop(this, TEXT("radio_static_loop.wav"), 0.0f);
    DroneLoop = FFogTownAudio::StartLoop(this, TEXT("cutscene_drone_loop.wav"), 0.0f);
}

void AFogTownCharacter::UpdateAudio(float DeltaTime)
{
    FFogTownAudio::PumpLoop(WindLoop, TEXT("wind_loop.wav"));
    FFogTownAudio::PumpLoop(StaticLoop, TEXT("radio_static_loop.wav"));
    FFogTownAudio::PumpLoop(DroneLoop, TEXT("cutscene_drone_loop.wav"));

    float StaticIntensity = 0.0f;
    for (TActorIterator<AFogTownEnemy> It(GetWorld()); It; ++It)
    {
        if (!It->IsDead())
        {
            StaticIntensity = FMath::Max(StaticIntensity,
                It->GetStaticIntensity(GetActorLocation()));
        }
    }
    if (StaticLoop) { StaticLoop->SetVolumeMultiplier(StaticIntensity * 0.85f); }
    if (DroneLoop) { DroneLoop->SetVolumeMultiplier(bInCutscene ? 0.55f : 0.0f); }
    if (WindLoop) { WindLoop->SetVolumeMultiplier(bInCutscene ? 0.18f : 0.35f); }
}

void AFogTownCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    UpdateAudio(DeltaTime);

    if (bChoosingLanguage) { return; }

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
        Stamina = FMath::Max(0.0f, Stamina - 22.0f * DeltaTime);
        GetCharacterMovement()->MaxWalkSpeed = Stamina > 0.0f ? 600.0f : 360.0f;
    }
    else
    {
        Stamina = FMath::Min(100.0f, Stamina + 14.0f * DeltaTime);
        GetCharacterMovement()->MaxWalkSpeed = 360.0f;
    }

    // Footsteps by distance travelled on the ground.
    if (bMoving && GetCharacterMovement()->IsMovingOnGround() && !bDead && !bWon)
    {
        StepDistance += GetVelocity().Size2D() * DeltaTime;
        const float StepLength = bSprinting ? 330.0f : 240.0f;
        if (StepDistance >= StepLength)
        {
            StepDistance = 0.0f;
            FFogTownAudio::Play2D(this, TEXT("footstep.wav"), 0.5f,
                FMath::FRandRange(0.9f, 1.1f));
        }
    }

    if (MessageTimeLeft > 0.0f) { MessageTimeLeft -= DeltaTime; }
    if (NoteTimeLeft > 0.0f) { NoteTimeLeft -= DeltaTime; }
    FireCooldown = FMath::Max(0.0f, FireCooldown - DeltaTime);

    if (MuzzleFlashTimeLeft > 0.0f)
    {
        MuzzleFlashTimeLeft -= DeltaTime;
        if (MuzzleFlashTimeLeft <= 0.0f) { MuzzleFlash->SetVisibility(false); }
    }

    if (bReloading)
    {
        ReloadTimeLeft -= DeltaTime;
        if (ReloadTimeLeft <= 0.0f)
        {
            bReloading = false;
            const int32 Needed = MagazineSize - AmmoInMagazine;
            const int32 Loaded = FMath::Min(Needed, ReserveAmmo);
            AmmoInMagazine += Loaded;
            ReserveAmmo -= Loaded;
        }
    }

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
    PlayerInputComponent->BindAction(TEXT("Fire"), IE_Pressed, this, &AFogTownCharacter::Fire);
    PlayerInputComponent->BindAction(TEXT("Reload"), IE_Pressed, this, &AFogTownCharacter::Reload);
    PlayerInputComponent->BindAction(TEXT("Language"), IE_Pressed, this, &AFogTownCharacter::CycleLanguage);
    PlayerInputComponent->BindAction(TEXT("Lang1"), IE_Pressed, this, &AFogTownCharacter::ChooseLanguage0);
    PlayerInputComponent->BindAction(TEXT("Lang2"), IE_Pressed, this, &AFogTownCharacter::ChooseLanguage1);
    PlayerInputComponent->BindAction(TEXT("Lang3"), IE_Pressed, this, &AFogTownCharacter::ChooseLanguage2);
    PlayerInputComponent->BindAction(TEXT("Lang4"), IE_Pressed, this, &AFogTownCharacter::ChooseLanguage3);
    PlayerInputComponent->BindAction(TEXT("Lang5"), IE_Pressed, this, &AFogTownCharacter::ChooseLanguage4);
    PlayerInputComponent->BindAction(TEXT("Lang6"), IE_Pressed, this, &AFogTownCharacter::ChooseLanguage5);
    PlayerInputComponent->BindAction(TEXT("Lang7"), IE_Pressed, this, &AFogTownCharacter::ChooseLanguage6);
    PlayerInputComponent->BindAction(TEXT("Lang8"), IE_Pressed, this, &AFogTownCharacter::ChooseLanguage7);
    PlayerInputComponent->BindAction(TEXT("Lang9"), IE_Pressed, this, &AFogTownCharacter::ChooseLanguage8);
    PlayerInputComponent->BindAction(TEXT("Lang10"), IE_Pressed, this, &AFogTownCharacter::ChooseLanguage9);
    PlayerInputComponent->BindAction(TEXT("Lang11"), IE_Pressed, this, &AFogTownCharacter::ChooseLanguage10);
    PlayerInputComponent->BindAction(TEXT("Lang12"), IE_Pressed, this, &AFogTownCharacter::ChooseLanguage11);
}

void AFogTownCharacter::BeginLanguageSelect(const FVector& CamStart,
    const FVector& CamEnd, const FVector& LookTarget)
{
    bChoosingLanguage = true;
    OpeningCamStart = CamStart;
    OpeningCamEnd = CamEnd;
    OpeningLookTarget = LookTarget;
}

void AFogTownCharacter::ChooseLanguage(int32 Index)
{
    if (Index < 0 || Index >= static_cast<int32>(EFogLanguage::Count)) { return; }
    FFogTownStrings::CurrentLanguage = static_cast<EFogLanguage>(Index);
    if (bChoosingLanguage)
    {
        bChoosingLanguage = false;
        StartCutscene(16.0f, false, EFogString::Open1,
            { EFogString::Open1, EFogString::Open2, EFogString::Open3, EFogString::Open4 },
            OpeningCamStart, OpeningCamEnd, OpeningLookTarget);
    }
    else
    {
        ShowMessage(EFogString::MsgLanguage, 2.5f);
    }
}

void AFogTownCharacter::CycleLanguage()
{
    const int32 Next = (static_cast<int32>(FFogTownStrings::CurrentLanguage) + 1) %
        static_cast<int32>(EFogLanguage::Count);
    ChooseLanguage(Next);
}

void AFogTownCharacter::MoveForward(float Value)
{
    if (bDead || bWon || bInCutscene || bChoosingLanguage || FMath::IsNearlyZero(Value)) { return; }
    const FRotator Yaw(0.0f, GetControlRotation().Yaw, 0.0f);
    AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Value);
}

void AFogTownCharacter::MoveRight(float Value)
{
    if (bDead || bWon || bInCutscene || bChoosingLanguage || FMath::IsNearlyZero(Value)) { return; }
    const FRotator Yaw(0.0f, GetControlRotation().Yaw, 0.0f);
    AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Value);
}

void AFogTownCharacter::Turn(float Value)
{
    if (!bInCutscene && !bChoosingLanguage) { AddControllerYawInput(Value); }
}

void AFogTownCharacter::LookUp(float Value)
{
    if (!bInCutscene && !bChoosingLanguage) { AddControllerPitchInput(Value); }
}

void AFogTownCharacter::StartSprint() { bSprinting = true; }
void AFogTownCharacter::StopSprint() { bSprinting = false; }

void AFogTownCharacter::ToggleFlashlight()
{
    if (bInCutscene) { SkipCutscene(); return; }
    if (bChoosingLanguage) { return; }
    if (!bHasFlashlight)
    {
        ShowMessage(EFogString::MsgNoFlashlight, 3.0f);
        return;
    }
    bFlashlightOn = !bFlashlightOn;
    Flashlight->SetVisibility(bFlashlightOn);
}

void AFogTownCharacter::Interact()
{
    if (bInCutscene) { SkipCutscene(); return; }
    if (bDead || bWon || bChoosingLanguage) { return; }

    AActor* Best = nullptr;
    float BestDist = 380.0f;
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

void AFogTownCharacter::Fire()
{
    if (bDead || bWon || bInCutscene || bChoosingLanguage || !bHasPistol) { return; }
    if (FireCooldown > 0.0f || bReloading) { return; }
    FireCooldown = 0.38f;

    if (AmmoInMagazine <= 0)
    {
        FFogTownAudio::Play2D(this, TEXT("dry_fire.wav"), 0.8f);
        ShowMessage(EFogString::MsgNoAmmo, 2.5f);
        return;
    }
    AmmoInMagazine--;
    FFogTownAudio::Play2D(this, TEXT("gunshot.wav"), 1.0f);
    MuzzleFlash->SetVisibility(true);
    MuzzleFlashTimeLeft = 0.06f;

    // Hitscan from the camera centre (the HUD crosshair).
    const FVector Start = FollowCamera->GetComponentLocation();
    const FVector End = Start + FollowCamera->GetForwardVector() * 9000.0f;
    FHitResult Hit;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);
    if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
    {
        if (AFogTownEnemy* Enemy = Cast<AFogTownEnemy>(Hit.GetActor()))
        {
            const bool bKilled = Enemy->ApplyFogDamage(34.0f);
            if (bKilled) { ShowMessage(EFogString::MsgEnemyDown, 3.5f); }
        }
    }
}

void AFogTownCharacter::Reload()
{
    if (bDead || bWon || bInCutscene || bChoosingLanguage || !bHasPistol) { return; }
    if (bReloading || AmmoInMagazine >= MagazineSize || ReserveAmmo <= 0) { return; }
    bReloading = true;
    ReloadTimeLeft = 1.4f;
    FFogTownAudio::Play2D(this, TEXT("reload.wav"), 0.9f);
    ShowMessage(EFogString::MsgReloading, 1.4f);
}

void AFogTownCharacter::TakeFogDamage(float Amount)
{
    if (bDead || bWon || bInCutscene || bChoosingLanguage) { return; }
    Health = FMath::Max(0.0f, Health - Amount);
    FFogTownAudio::Play2D(this, TEXT("hurt.wav"), 0.9f);
    ShowMessage(EFogString::MsgTouched, 2.5f);
    if (Health <= 0.0f)
    {
        bDead = true;
        GetCharacterMovement()->DisableMovement();
        ShowMessage(EFogString::MsgDead, 30.0f);
    }
}

void AFogTownCharacter::ShowMessage(EFogString Key, float Seconds)
{
    CurrentMessageKey = Key;
    MessageTimeLeft = Seconds;
}

void AFogTownCharacter::ShowNote(EFogString TitleKey, EFogString BodyKey)
{
    NoteTitleKey = TitleKey;
    NoteBodyKey = BodyKey;
    NoteTimeLeft = 11.0f;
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
        SetObjective(EFogString::ObjS1P2);
    }
    else if (ItemId == TEXT("Pistol"))
    {
        bHasPistol = true;
        PistolMesh->SetVisibility(true);
        if (AmmoInMagazine == 0 && ReserveAmmo == 0)
        {
            AmmoInMagazine = MagazineSize;
            ReserveAmmo = 6;
        }
    }
    else if (ItemId == TEXT("ClinicKey"))
    {
        SetObjective(EFogString::ObjS2P3);
    }
    else if (ItemId == TEXT("SchoolKey"))
    {
        SetObjective(EFogString::ObjS3P3);
    }
    else if (ItemId == TEXT("HotelKey"))
    {
        SetObjective(EFogString::ObjS4P3);
    }
    else if (ItemId == TEXT("Truth"))
    {
        SetObjective(EFogString::ObjS5P3);
    }
}

void AFogTownCharacter::SetObjective(EFogString Key)
{
    CurrentObjectiveKey = Key;
}

void AFogTownCharacter::AdvanceStage(int32 NewStage)
{
    if (NewStage <= Stage) { return; }
    Stage = NewStage;
    const FVector P = GetActorLocation();
    switch (Stage)
    {
    case 2:
        SetObjective(EFogString::ObjS2P1);
        StartCutscene(8.0f, true, EFogString::Stage2Title,
            { EFogString::S2L1, EFogString::S2L2 },
            P + FVector(-700.0f, -700.0f, 520.0f), P + FVector(700.0f, 400.0f, 320.0f),
            P + FVector(1200.0f, 0.0f, 180.0f));
        break;
    case 3:
        SetObjective(EFogString::ObjS3P1);
        StartCutscene(8.0f, true, EFogString::Stage3Title,
            { EFogString::S3L1, EFogString::S3L2 },
            P + FVector(-700.0f, 700.0f, 520.0f), P + FVector(700.0f, -400.0f, 320.0f),
            P + FVector(1200.0f, 0.0f, 180.0f));
        break;
    case 4:
        SetObjective(EFogString::ObjS4P1);
        StartCutscene(8.0f, true, EFogString::Stage4Title,
            { EFogString::S4L1, EFogString::S4L2 },
            P + FVector(-700.0f, -700.0f, 520.0f), P + FVector(700.0f, 400.0f, 320.0f),
            P + FVector(1200.0f, 0.0f, 180.0f));
        break;
    case 5:
        SetObjective(EFogString::ObjS5P1);
        StartCutscene(9.0f, true, EFogString::Stage5Title,
            { EFogString::S5L1, EFogString::S5L2 },
            P + FVector(-800.0f, 0.0f, 620.0f), P + FVector(800.0f, 0.0f, 360.0f),
            P + FVector(1800.0f, 0.0f, 220.0f));
        break;
    default:
        break;
    }
}

void AFogTownCharacter::WinGame(int32 Ending)
{
    if (bWon || EndingReached != 0) { return; }
    EndingReached = Ending;
    Stage = 6;
    SetObjective(EFogString::ObjDone);
    const FVector P = GetActorLocation();
    TArray<EFogString> Lines;
    if (Ending == 2)
    {
        Lines = { EFogString::EndReplace1, EFogString::EndReplace2,
                  EFogString::EndReplace3, EFogString::TheEnd };
    }
    else if (Ending == 3)
    {
        Lines = { EFogString::EndTruth1, EFogString::EndTruth2,
                  EFogString::EndTruth3, EFogString::TheEnd };
    }
    else
    {
        Lines = { EFogString::EndEscape1, EFogString::EndEscape2,
                  EFogString::EndEscape3, EFogString::TheEnd };
    }
    StartCutscene(15.0f, false, EFogString::Open1, Lines,
        P + FVector(400.0f, 0.0f, 320.0f), P + FVector(-3200.0f, 0.0f, 2300.0f),
        P + FVector(1500.0f, 0.0f, 220.0f), true);
}

void AFogTownCharacter::StartCutscene(float Duration, bool bHasTitle,
    EFogString TitleKey, const TArray<EFogString>& LineKeys,
    const FVector& CamStart, const FVector& CamEnd,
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
    bCutsceneHasTitle = bHasTitle;
    CutsceneTitleKey = TitleKey;
    CutsceneLineKeys = LineKeys;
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
