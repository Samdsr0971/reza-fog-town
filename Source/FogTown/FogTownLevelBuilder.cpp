#include "FogTownLevelBuilder.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PointLight.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "FogTownCharacter.h"
#include "FogTownDoor.h"
#include "FogTownEnemy.h"
#include "FogTownPickup.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

// City layout (cm): 6x6 blocks, block pitch 2400, city spans
// X/Y -7200..7200 (144m x 144m). Roads run on multiples of 2400.
// Five districts west->east, separated by fences with locked gates
// on the main road (Y=0):
//   Stage 1 entrance   X -7200..-4800   flashlight
//   Stage 2 main street X -4800..-2400  clinic key
//   Stage 3 clinic     X -2400..0       school key
//   Stage 4 school     X 0..2400        hotel key
//   Stage 5 hotel      X 2400..7200     truth note + escape

namespace
{
    const float CityHalf = 7200.0f;
    const float Pitch = 2400.0f;

    int32 NextRand(int32& Seed)
    {
        Seed = static_cast<int32>((static_cast<int64>(Seed) * 1103515245 + 12345) % 2147483647);
        return Seed;
    }
}

AFogTownLevelBuilder::AFogTownLevelBuilder()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AFogTownLevelBuilder::BeginPlay()
{
    Super::BeginPlay();
    if (bBuilt) { return; }
    bBuilt = true;
    BuildAtmosphere();
    BuildCity();
    BuildLandmarks();
    BuildGameplay();
}

AActor* AFogTownLevelBuilder::SpawnBox(const FVector& Location, const FVector& Scale,
    const FLinearColor& Color, bool bCollide)
{
    AStaticMeshActor* Actor = GetWorld()->SpawnActor<AStaticMeshActor>(Location, FRotator::ZeroRotator);
    if (!Actor) { return nullptr; }
    UStaticMeshComponent* Mesh = Actor->GetStaticMeshComponent();
    if (!CubeMesh)
    {
        CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    }
    if (CubeMesh) { Mesh->SetStaticMesh(CubeMesh); }
    Mesh->SetWorldScale3D(Scale);
    Mesh->SetCollisionProfileName(bCollide ? TEXT("BlockAll") : TEXT("NoCollision"));
    Mesh->SetCastShadow(false); // fog + one flashlight carry the mood; saves perf

    const FString Key = FString::Printf(TEXT("%.3f,%.3f,%.3f"), Color.R, Color.G, Color.B);
    UMaterialInstanceDynamic* MID = nullptr;
    if (UMaterialInstanceDynamic** Found = MaterialCache.Find(Key))
    {
        MID = *Found;
    }
    else if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(
                 nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
    {
        MID = UMaterialInstanceDynamic::Create(Base, this);
        MID->SetVectorParameterValue(TEXT("Color"), Color);
        MaterialCache.Add(Key, MID);
    }
    if (MID) { Mesh->SetMaterial(0, MID); }
    return Actor;
}

void AFogTownLevelBuilder::SpawnStreetlight(const FVector& Location, bool bLit, bool bRealLight)
{
    SpawnBox(Location + FVector(0.0f, 0.0f, 260.0f), FVector(0.14f, 0.14f, 5.2f),
        FLinearColor(0.08f, 0.08f, 0.09f));
    SpawnBox(Location + FVector(0.0f, 0.0f, 512.0f), FVector(0.55f, 0.55f, 0.2f),
        bLit ? FLinearColor(1.0f, 0.75f, 0.4f) : FLinearColor(0.12f, 0.12f, 0.12f), false);
    // Most lamps are emissive-looking boxes only; a few carry real lights.
    if (bLit && bRealLight)
    {
        APointLight* Light = GetWorld()->SpawnActor<APointLight>(
            Location + FVector(0.0f, 0.0f, 490.0f), FRotator::ZeroRotator);
        if (Light)
        {
            Light->GetLightComponent()->SetIntensity(22000.0f);
            Light->GetLightComponent()->SetAttenuationRadius(1800.0f);
            Light->GetLightComponent()->SetLightColor(FLinearColor(1.0f, 0.72f, 0.42f));
            Light->GetLightComponent()->SetCastShadows(false);
        }
    }
}

void AFogTownLevelBuilder::SpawnSign(const FString& Text, const FVector& Location,
    const FRotator& Rotation, float Size, const FLinearColor& Color)
{
    AStaticMeshActor* Actor = GetWorld()->SpawnActor<AStaticMeshActor>(Location, Rotation);
    if (!Actor) { return; }
    UTextRenderComponent* Label = NewObject<UTextRenderComponent>(Actor);
    Label->RegisterComponent();
    Actor->AddInstanceComponent(Label);
    Label->SetText(FText::FromString(Text));
    Label->SetWorldSize(Size);
    Label->SetTextRenderColor(Color.ToFColor(true));
    Label->SetHorizontalAlignment(EHTA_Center);
}

void AFogTownLevelBuilder::SpawnBuilding(const FVector& Center, float Footprint,
    float Height, const FLinearColor& Color, int32& Seed)
{
    SpawnBox(FVector(Center.X, Center.Y, Height * 0.5f),
        FVector(Footprint / 100.0f, Footprint / 100.0f, Height / 100.0f), Color);
    // Roof slab
    SpawnBox(FVector(Center.X, Center.Y, Height + 25.0f),
        FVector(Footprint / 100.0f + 0.3f, Footprint / 100.0f + 0.3f, 0.5f),
        FLinearColor(0.10f, 0.10f, 0.11f), false);
    // Windows on two faces; roughly one in nine is lit.
    const int32 Floors = FMath::Clamp(static_cast<int32>(Height / 340.0f), 2, 6);
    for (int32 Face = 0; Face < 2; ++Face)
    {
        for (int32 Floor = 0; Floor < Floors; ++Floor)
        {
            for (int32 Col = 0; Col < 2; ++Col)
            {
                const bool bLitWindow = (NextRand(Seed) % 9) == 0;
                const float Off = -Footprint * 0.24f + Col * Footprint * 0.48f;
                const float Z = 300.0f + Floor * 330.0f;
                if (Z > Height - 120.0f) { continue; }
                const FLinearColor WinColor = bLitWindow
                    ? FLinearColor(0.95f, 0.72f, 0.38f) : FLinearColor(0.04f, 0.05f, 0.07f);
                if (Face == 0)
                {
                    SpawnBox(FVector(Center.X + Off, Center.Y - Footprint * 0.5f - 6.0f, Z),
                        FVector(1.4f, 0.08f, 2.0f), WinColor, false);
                }
                else
                {
                    SpawnBox(FVector(Center.X - Footprint * 0.5f - 6.0f, Center.Y + Off, Z),
                        FVector(0.08f, 1.4f, 2.0f), WinColor, false);
                }
            }
        }
    }
}

void AFogTownLevelBuilder::SpawnCar(const FVector& Location, float Yaw, const FLinearColor& Color)
{
    // Axis-aligned cars only (Yaw 0 or 90) keeps placeholder math simple.
    const bool bAlongY = FMath::Abs(Yaw) > 45.0f;
    const FVector Body = bAlongY ? FVector(1.9f, 4.4f, 0.75f) : FVector(4.4f, 1.9f, 0.75f);
    const FVector Cabin = bAlongY ? FVector(1.7f, 2.3f, 0.65f) : FVector(2.3f, 1.7f, 0.65f);
    SpawnBox(Location + FVector(0.0f, 0.0f, 62.0f), Body, Color);
    SpawnBox(Location + FVector(0.0f, 0.0f, 128.0f), Cabin, FLinearColor(0.05f, 0.06f, 0.08f));
    const float A = 150.0f, B = 88.0f;
    const FVector Offsets[4] = {
        bAlongY ? FVector(B, A, 36.0f) : FVector(A, B, 36.0f),
        bAlongY ? FVector(-B, A, 36.0f) : FVector(A, -B, 36.0f),
        bAlongY ? FVector(B, -A, 36.0f) : FVector(-A, B, 36.0f),
        bAlongY ? FVector(-B, -A, 36.0f) : FVector(-A, -B, 36.0f)
    };
    for (const FVector& O : Offsets)
    {
        SpawnBox(Location + O, FVector(0.72f, 0.72f, 0.72f), FLinearColor(0.03f, 0.03f, 0.03f));
    }
}

void AFogTownLevelBuilder::SpawnFenceWithGate(float X, const FString& RequiredItemId,
    const FString& LockedMessage, const FString& OpenMessage, int32 AdvancesToStage)
{
    const FLinearColor FenceColor(0.16f, 0.15f, 0.14f);
    // Fence wall across the whole city width, gap at the main road (Y=0).
    for (float Y = -CityHalf + 600.0f; Y < CityHalf; Y += 1200.0f)
    {
        if (FMath::Abs(Y) < 900.0f) { continue; } // gate gap
        SpawnBox(FVector(X, Y, 210.0f), FVector(0.35f, 12.0f, 4.2f), FenceColor);
    }
    // Fill fence pieces beside the gate so there is no walk-around gap.
    SpawnBox(FVector(X, -900.0f, 210.0f), FVector(0.35f, 6.0f, 4.2f), FenceColor);
    SpawnBox(FVector(X, 900.0f, 210.0f), FVector(0.35f, 6.0f, 4.2f), FenceColor);
    // Gate posts + the gate itself.
    SpawnBox(FVector(X, -520.0f, 260.0f), FVector(0.5f, 0.5f, 5.2f), FLinearColor(0.1f, 0.09f, 0.08f));
    SpawnBox(FVector(X, 520.0f, 260.0f), FVector(0.5f, 0.5f, 5.2f), FLinearColor(0.1f, 0.09f, 0.08f));
    AFogTownDoor* Gate = GetWorld()->SpawnActor<AFogTownDoor>(
        FVector(X, 0.0f, 0.0f), FRotator(0.0f, 90.0f, 0.0f));
    if (Gate)
    {
        Gate->RequiredItemId = RequiredItemId;
        Gate->LockedMessage = LockedMessage;
        Gate->OpenMessage = OpenMessage;
        Gate->AdvancesToStage = AdvancesToStage;
        Gate->DoorScale = FVector(9.6f, 0.3f, 4.4f);
        Gate->ApplyScale();
    }
}

void AFogTownLevelBuilder::SpawnNote(const FVector& Location, const FString& Title, const FString& Body)
{
    AFogTownPickup* Note = GetWorld()->SpawnActor<AFogTownPickup>(Location, FRotator::ZeroRotator);
    if (Note)
    {
        Note->Type = EFogPickupType::Note;
        Note->Title = Title;
        Note->Body = Body;
    }
}

void AFogTownLevelBuilder::SpawnItem(const FVector& Location, const FString& ItemId,
    const FString& Title, const FString& Message, const FLinearColor& GlowColor)
{
    AFogTownPickup* Item = GetWorld()->SpawnActor<AFogTownPickup>(Location, FRotator::ZeroRotator);
    if (Item)
    {
        Item->Type = EFogPickupType::StageItem;
        Item->ItemId = ItemId;
        Item->Title = Title;
        Item->CollectMessage = Message;
        Item->SetGlowColor(GlowColor);
        Item->SetActorScale3D(FVector(0.7f, 0.7f, 0.7f));
    }
}

void AFogTownLevelBuilder::SpawnCreature(const FVector& Location, const TArray<FVector>& Patrol)
{
    AFogTownEnemy* Enemy = GetWorld()->SpawnActor<AFogTownEnemy>(Location, FRotator::ZeroRotator);
    if (Enemy) { Enemy->PatrolPoints = Patrol; }
}

void AFogTownLevelBuilder::BuildAtmosphere()
{
    AExponentialHeightFog* Fog = GetWorld()->SpawnActor<AExponentialHeightFog>(
        FVector::ZeroVector, FRotator::ZeroRotator);
    if (Fog)
    {
        UExponentialHeightFogComponent* C = Fog->GetComponent();
        C->SetFogDensity(0.038f);
        C->SetFogHeightFalloff(0.10f);
        C->SetFogInscatteringColor(FLinearColor(0.62f, 0.66f, 0.70f));
        C->SetDirectionalInscatteringExponent(4.0f);
        C->SetVolumetricFog(true);
    }

    ADirectionalLight* Sun = GetWorld()->SpawnActor<ADirectionalLight>(
        FVector(0.0f, 0.0f, 6000.0f), FRotator(-38.0f, -35.0f, 0.0f));
    if (Sun)
    {
        Sun->GetLightComponent()->SetIntensity(1.1f);
        Sun->GetLightComponent()->SetLightColor(FLinearColor(0.75f, 0.8f, 0.88f));
    }

    ASkyLight* Sky = GetWorld()->SpawnActor<ASkyLight>(
        FVector(0.0f, 0.0f, 5000.0f), FRotator::ZeroRotator);
    if (Sky)
    {
        Sky->GetLightComponent()->SetIntensity(0.35f);
        Sky->GetLightComponent()->SetLightColor(FLinearColor(0.6f, 0.65f, 0.72f));
    }
}

void AFogTownLevelBuilder::BuildCity()
{
    const FLinearColor Asphalt(0.055f, 0.055f, 0.06f);
    const FLinearColor Ground(0.09f, 0.10f, 0.09f);
    const FLinearColor Sidewalk(0.15f, 0.15f, 0.16f);

    SpawnBox(FVector(0.0f, 0.0f, -60.0f), FVector(160.0f, 160.0f, 1.0f), Ground);

    // Road grid: strips on every pitch line, both directions.
    for (int32 i = -3; i <= 3; ++i)
    {
        const float P = i * Pitch;
        SpawnBox(FVector(P, 0.0f, -8.0f), FVector(9.0f, 148.0f, 0.12f), Asphalt, false);
        SpawnBox(FVector(0.0f, P, -8.0f), FVector(148.0f, 9.0f, 0.12f), Asphalt, false);
        SpawnBox(FVector(P + 560.0f, 0.0f, 0.0f), FVector(1.6f, 148.0f, 0.18f), Sidewalk, false);
        SpawnBox(FVector(P - 560.0f, 0.0f, 0.0f), FVector(1.6f, 148.0f, 0.18f), Sidewalk, false);
    }
    // Main-road center dashes.
    for (int32 i = -16; i <= 16; ++i)
    {
        SpawnBox(FVector(i * 420.0f, 0.0f, 1.0f), FVector(1.8f, 0.16f, 0.03f),
            FLinearColor(0.55f, 0.5f, 0.32f), false);
    }

    // 6x6 blocks, four buildings each. Clinic/school/hotel blocks are
    // replaced by landmarks in BuildLandmarks.
    const FLinearColor Palette[] = {
        FLinearColor(0.20f, 0.18f, 0.17f), FLinearColor(0.24f, 0.20f, 0.18f),
        FLinearColor(0.17f, 0.19f, 0.21f), FLinearColor(0.26f, 0.23f, 0.20f),
        FLinearColor(0.19f, 0.16f, 0.15f), FLinearColor(0.22f, 0.21f, 0.19f)
    };
    int32 Seed = 12345;
    for (int32 BX = 0; BX < 6; ++BX)
    {
        for (int32 BY = 0; BY < 6; ++BY)
        {
            const float CX = -6000.0f + BX * Pitch;
            const float CY = -6000.0f + BY * Pitch;
            const bool bClinicBlock = (BX == 2 && BY == 3);   // (-1200, 1200)
            const bool bSchoolBlock = (BX == 3 && BY == 2);   // (1200, -1200)
            const bool bSquareBlock = (BX == 3 && BY == 3);   // (1200, 1200) plaza
            if (bClinicBlock || bSchoolBlock || bSquareBlock) { continue; }
            for (int32 Q = 0; Q < 4; ++Q)
            {
                const float OX = (Q % 2 == 0) ? -560.0f : 560.0f;
                const float OY = (Q < 2) ? -560.0f : 560.0f;
                const float Height = 850.0f + static_cast<float>(NextRand(Seed) % 1650);
                SpawnBuilding(FVector(CX + OX, CY + OY, 0.0f), 920.0f, Height,
                    Palette[NextRand(Seed) % 6], Seed);
            }
        }
    }

    // Streetlights at intersections; half dead, real lights capped.
    int32 LightIndex = 0;
    for (int32 IX = -3; IX <= 3; ++IX)
    {
        for (int32 IY = -3; IY <= 3; ++IY)
        {
            if (IX == -3 || IX == 3 || IY == -3 || IY == 3) { continue; }
            const bool bLit = ((IX + IY) % 2 == 0);
            SpawnStreetlight(FVector(IX * Pitch + 500.0f, IY * Pitch + 500.0f, 0.0f),
                bLit, bLit && (LightIndex++ % 3 == 0));
        }
    }

    // Abandoned cars scattered on the roads.
    const FLinearColor CarColors[] = {
        FLinearColor(0.32f, 0.1f, 0.09f), FLinearColor(0.12f, 0.16f, 0.24f),
        FLinearColor(0.3f, 0.3f, 0.3f), FLinearColor(0.16f, 0.22f, 0.16f)
    };
    const FVector CarSpots[] = {
        FVector(-6200.0f, 230.0f, 0.0f), FVector(-5400.0f, -2400.0f + 230.0f, 0.0f),
        FVector(-3600.0f, -230.0f, 0.0f), FVector(-2400.0f + 230.0f, 1800.0f, 0.0f),
        FVector(-1500.0f, 2400.0f - 230.0f, 0.0f), FVector(-600.0f, 230.0f, 0.0f),
        FVector(900.0f, -230.0f, 0.0f), FVector(2400.0f - 230.0f, -3200.0f, 0.0f),
        FVector(3300.0f, 230.0f, 0.0f), FVector(4800.0f + 230.0f, 2600.0f, 0.0f),
        FVector(5600.0f, -230.0f, 0.0f), FVector(1200.0f, 4800.0f - 230.0f, 0.0f),
        FVector(-6000.0f, -4800.0f + 230.0f, 0.0f), FVector(6000.0f, 2400.0f - 230.0f, 0.0f)
    };
    for (int32 i = 0; i < 14; ++i)
    {
        SpawnCar(CarSpots[i], (i % 3 == 0) ? 90.0f : 0.0f, CarColors[i % 4]);
    }

    // Crates / barriers.
    const FVector CrateSpots[] = {
        FVector(-5800.0f, -520.0f, 55.0f), FVector(-3000.0f, 520.0f, 55.0f),
        FVector(-900.0f, -520.0f, 55.0f), FVector(1500.0f, 520.0f, 55.0f),
        FVector(3900.0f, -520.0f, 55.0f), FVector(5900.0f, 520.0f, 55.0f)
    };
    for (const FVector& P : CrateSpots)
    {
        SpawnBox(P, FVector(1.1f, 1.1f, 1.1f), FLinearColor(0.30f, 0.23f, 0.15f));
        SpawnBox(P + FVector(130.0f, 0.0f, 0.0f), FVector(1.1f, 1.1f, 1.1f),
            FLinearColor(0.27f, 0.20f, 0.13f));
    }

    // City boundary walls so the fog has an edge.
    SpawnBox(FVector(-CityHalf - 200.0f, 0.0f, 400.0f), FVector(2.0f, 150.0f, 8.0f),
        FLinearColor(0.13f, 0.13f, 0.14f));
    SpawnBox(FVector(CityHalf + 200.0f, 0.0f, 400.0f), FVector(2.0f, 150.0f, 8.0f),
        FLinearColor(0.13f, 0.13f, 0.14f));
    SpawnBox(FVector(0.0f, -CityHalf - 200.0f, 400.0f), FVector(150.0f, 2.0f, 8.0f),
        FLinearColor(0.13f, 0.13f, 0.14f));
    SpawnBox(FVector(0.0f, CityHalf + 200.0f, 400.0f), FVector(150.0f, 2.0f, 8.0f),
        FLinearColor(0.13f, 0.13f, 0.14f));

    // District fences + gates (stages 1->2, 2->3, 3->4, 4->5).
    SpawnFenceWithGate(-4800.0f, TEXT("Flashlight"),
        TEXT("The east gate is chained. You need light before you go deeper."),
        TEXT("The chain falls. Main street..."), 2);
    SpawnFenceWithGate(-2400.0f, TEXT("ClinicKey"),
        TEXT("Locked. A small sign: CLINIC STAFF ONLY."),
        TEXT("The clinic district. The radio is already hissing."), 3);
    SpawnFenceWithGate(0.0f, TEXT("SchoolKey"),
        TEXT("Locked. Chalk writing: NO RUNNING IN THE FOG."),
        TEXT("The school district. Bells that never ring."), 4);
    SpawnFenceWithGate(2400.0f, TEXT("HotelKey"),
        TEXT("Locked. A brass plate: HOTEL MIRA GUESTS ONLY."),
        TEXT("Hotel Mira district. Almost home. Almost out."), 5);
}

void AFogTownLevelBuilder::BuildLandmarks()
{
    int32 Seed = 777;

    // Stage 1: town entrance arch + sign.
    SpawnBox(FVector(-6600.0f, -620.0f, 340.0f), FVector(0.4f, 0.4f, 6.8f),
        FLinearColor(0.12f, 0.11f, 0.10f));
    SpawnBox(FVector(-6600.0f, 620.0f, 340.0f), FVector(0.4f, 0.4f, 6.8f),
        FLinearColor(0.12f, 0.11f, 0.10f));
    SpawnBox(FVector(-6600.0f, 0.0f, 690.0f), FVector(0.35f, 13.0f, 0.5f),
        FLinearColor(0.12f, 0.11f, 0.10f), false);
    SpawnSign(TEXT("WELCOME TO FOG TOWN"), FVector(-6650.0f, 0.0f, 560.0f),
        FRotator(0.0f, 180.0f, 0.0f), 130.0f, FLinearColor(0.75f, 0.78f, 0.8f));
    SpawnSign(TEXT("POPULATION: 1"), FVector(-6650.0f, 0.0f, 400.0f),
        FRotator(0.0f, 180.0f, 0.0f), 80.0f, FLinearColor(0.6f, 0.3f, 0.25f));

    // Stage 2: main-street shop signs.
    SpawnSign(TEXT("BAKERY"), FVector(-3600.0f, -1080.0f, 420.0f),
        FRotator(0.0f, 90.0f, 0.0f), 110.0f, FLinearColor(0.8f, 0.65f, 0.4f));
    SpawnSign(TEXT("RADIO REPAIR"), FVector(-3000.0f, 1080.0f, 420.0f),
        FRotator(0.0f, -90.0f, 0.0f), 100.0f, FLinearColor(0.55f, 0.7f, 0.75f));

    // Stage 3: clinic landmark, pale building + red cross.
    SpawnBuilding(FVector(-1200.0f, 1500.0f, 0.0f), 1500.0f, 1500.0f,
        FLinearColor(0.55f, 0.56f, 0.55f), Seed);
    SpawnBox(FVector(-1200.0f, 720.0f, 1050.0f), FVector(0.9f, 0.12f, 2.7f),
        FLinearColor(0.65f, 0.12f, 0.10f), false);
    SpawnBox(FVector(-1200.0f, 720.0f, 1050.0f), FVector(2.7f, 0.12f, 0.9f),
        FLinearColor(0.65f, 0.12f, 0.10f), false);
    SpawnSign(TEXT("FOG TOWN CLINIC"), FVector(-1200.0f, 700.0f, 650.0f),
        FRotator(0.0f, -90.0f, 0.0f), 120.0f, FLinearColor(0.85f, 0.85f, 0.82f));

    // Central square (stage 4 entry): plaza, dry fountain, statue.
    SpawnBox(FVector(1200.0f, 1200.0f, 4.0f), FVector(20.0f, 20.0f, 0.16f),
        FLinearColor(0.18f, 0.18f, 0.19f), false);
    SpawnBox(FVector(1200.0f, 1200.0f, 55.0f), FVector(6.0f, 6.0f, 1.1f),
        FLinearColor(0.25f, 0.27f, 0.29f));
    SpawnBox(FVector(1200.0f, 1200.0f, 130.0f), FVector(4.6f, 4.6f, 0.4f),
        FLinearColor(0.10f, 0.14f, 0.16f), false);
    SpawnBox(FVector(1200.0f, 1200.0f, 320.0f), FVector(0.7f, 0.7f, 3.6f),
        FLinearColor(0.30f, 0.31f, 0.33f));
    SpawnSign(TEXT("MIRA SQUARE"), FVector(1200.0f, 260.0f, 300.0f),
        FRotator(0.0f, -90.0f, 0.0f), 100.0f, FLinearColor(0.75f, 0.78f, 0.8f));

    // Stage 4: school landmark.
    SpawnBuilding(FVector(1200.0f, -1500.0f, 0.0f), 1600.0f, 1250.0f,
        FLinearColor(0.38f, 0.26f, 0.20f), Seed);
    SpawnSign(TEXT("FOG TOWN SCHOOL"), FVector(1200.0f, -680.0f, 700.0f),
        FRotator(0.0f, 90.0f, 0.0f), 120.0f, FLinearColor(0.85f, 0.80f, 0.65f));
    // Playground swings (frames only).
    for (int32 i = 0; i < 3; ++i)
    {
        const float X = 700.0f + i * 500.0f;
        SpawnBox(FVector(X, -420.0f, 150.0f), FVector(0.12f, 0.12f, 3.0f),
            FLinearColor(0.15f, 0.15f, 0.16f));
        SpawnBox(FVector(X, -420.0f, 305.0f), FVector(3.2f, 0.12f, 0.12f),
            FLinearColor(0.15f, 0.15f, 0.16f), false);
        SpawnBox(FVector(X, -420.0f, 90.0f), FVector(0.9f, 0.35f, 0.08f),
            FLinearColor(0.25f, 0.12f, 0.10f), false);
    }

    // Stage 5: Hotel Mira facade at the east end + final door.
    SpawnBox(FVector(6750.0f, 0.0f, 950.0f), FVector(6.0f, 30.0f, 19.0f),
        FLinearColor(0.23f, 0.19f, 0.17f));
    for (int32 Floor = 0; Floor < 5; ++Floor)
    {
        for (int32 Col = 0; Col < 6; ++Col)
        {
            const bool bLitWindow = ((Floor * 6 + Col) % 7) == 0;
            SpawnBox(FVector(6440.0f, -1250.0f + Col * 500.0f, 420.0f + Floor * 340.0f),
                FVector(0.1f, 1.7f, 2.2f),
                bLitWindow ? FLinearColor(0.95f, 0.72f, 0.38f) : FLinearColor(0.04f, 0.05f, 0.07f),
                false);
        }
    }
    SpawnSign(TEXT("HOTEL  MIRA"), FVector(6420.0f, 0.0f, 1500.0f),
        FRotator(0.0f, 180.0f, 0.0f), 190.0f, FLinearColor(0.85f, 0.62f, 0.3f));
    SpawnBox(FVector(6300.0f, -420.0f, 260.0f), FVector(0.4f, 0.4f, 5.2f),
        FLinearColor(0.12f, 0.11f, 0.10f));
    SpawnBox(FVector(6300.0f, 420.0f, 260.0f), FVector(0.4f, 0.4f, 5.2f),
        FLinearColor(0.12f, 0.11f, 0.10f));

    AFogTownDoor* HotelDoor = GetWorld()->SpawnActor<AFogTownDoor>(
        FVector(6400.0f, 0.0f, 0.0f), FRotator(0.0f, 90.0f, 0.0f));
    if (HotelDoor)
    {
        HotelDoor->RequiredItemId = TEXT("Truth");
        HotelDoor->LockedMessage = TEXT("The hotel door is locked from your side. Read the truth first.");
        HotelDoor->OpenMessage = TEXT("Morning light. Real morning.");
        HotelDoor->bWinOnOpen = true;
        HotelDoor->DoorScale = FVector(3.2f, 0.3f, 4.6f);
        HotelDoor->ApplyScale();
    }
}

void AFogTownLevelBuilder::BuildGameplay()
{
    GetWorld()->SpawnActor<APlayerStart>(FVector(-6800.0f, 0.0f, 180.0f),
        FRotator(0.0f, 0.0f, 0.0f));

    AFogTownCharacter* Player = Cast<AFogTownCharacter>(
        UGameplayStatics::GetPlayerCharacter(this, 0));
    if (Player)
    {
        Player->SetActorLocation(FVector(-6800.0f, 0.0f, 200.0f), false, nullptr,
            ETeleportType::TeleportPhysics);
        if (AController* Controller = Player->GetController())
        {
            Controller->SetControlRotation(FRotator(-4.0f, 0.0f, 0.0f));
        }
        // Opening film: glide down the foggy main road to the town sign.
        Player->StartCutscene(16.0f, TEXT("FOG TOWN"),
            { TEXT("You came back to the town that raised you."),
              TEXT("Nobody answered your letters. The fog answered instead."),
              TEXT("Find the pieces of the past. Learn why you stayed."),
              TEXT("STAGE 1 - THE ENTRANCE. Find a flashlight.") },
            FVector(-7600.0f, -900.0f, 900.0f), FVector(-6400.0f, 0.0f, 320.0f),
            FVector(-5600.0f, 0.0f, 220.0f));
    }

    // ---- Stage 1: entrance. Flashlight by the wrecked car. ----
    AFogTownPickup* Flashlight = GetWorld()->SpawnActor<AFogTownPickup>(
        FVector(-6100.0f, 560.0f, 110.0f), FRotator::ZeroRotator);
    if (Flashlight)
    {
        Flashlight->Type = EFogPickupType::Flashlight;
        Flashlight->Title = TEXT("Flashlight");
        Flashlight->CollectMessage = TEXT("Flashlight. Press F. Part 2: reach the east gate.");
        Flashlight->SetGlowColor(FLinearColor(1.0f, 0.95f, 0.75f));
    }
    SpawnNote(FVector(-6500.0f, -560.0f, 110.0f), TEXT("Bus ticket, unused"),
        TEXT("One way home. The driver would not look at the town sign."));
    SpawnNote(FVector(-5200.0f, 620.0f, 110.0f), TEXT("Torn note"),
        TEXT("Day 3. The fog does not lift. The radio screams before it comes."));

    // ---- Stage 2: main street. Clinic key by the radio repair shop. ----
    SpawnItem(FVector(-3000.0f, 620.0f, 110.0f), TEXT("ClinicKey"), TEXT("Clinic key"),
        TEXT("Clinic key. Part 3: open the clinic district gate, east."),
        FLinearColor(0.55f, 0.85f, 0.6f));
    SpawnNote(FVector(-4200.0f, -620.0f, 110.0f), TEXT("Bakery receipt"),
        TEXT("Two loaves, every morning, for a house with one chair. Mother never stopped."));
    SpawnNote(FVector(-2600.0f, -620.0f, 110.0f), TEXT("Radio repair tag"),
        TEXT("Static is not a fault. It is a warning. - R."));
    SpawnCreature(FVector(-3600.0f, 0.0f, 180.0f),
        { FVector(-4400.0f, 300.0f, 180.0f), FVector(-3600.0f, -300.0f, 180.0f),
          FVector(-2700.0f, 300.0f, 180.0f), FVector(-3600.0f, 2400.0f - 300.0f, 180.0f) });

    // ---- Stage 3: clinic. School key at the clinic entrance. ----
    SpawnItem(FVector(-1200.0f, 560.0f, 110.0f), TEXT("SchoolKey"), TEXT("School key"),
        TEXT("School key, from mother's locker. Part 3: open the school gate, east."),
        FLinearColor(0.6f, 0.75f, 1.0f));
    SpawnNote(FVector(-2000.0f, 620.0f, 110.0f), TEXT("Clinic log"),
        TEXT("Fog sickness: patients hear static, then walk east. None walked back."));
    SpawnNote(FVector(-500.0f, -620.0f, 110.0f), TEXT("Unsent letter"),
        TEXT("Son, if the fog finds you, do not run from the radio. Listen to it."));
    SpawnCreature(FVector(-1200.0f, -1200.0f, 180.0f),
        { FVector(-2000.0f, -300.0f, 180.0f), FVector(-1200.0f, 300.0f, 180.0f),
          FVector(-400.0f, -300.0f, 180.0f), FVector(-1200.0f, -2400.0f + 300.0f, 180.0f) });
    SpawnCreature(FVector(-1800.0f, 2400.0f, 180.0f),
        { FVector(-2200.0f, 2400.0f - 300.0f, 180.0f), FVector(-600.0f, 2400.0f + 300.0f, 180.0f) });

    // ---- Stage 4: school. Hotel key in the playground. ----
    SpawnItem(FVector(1200.0f, -420.0f, 110.0f), TEXT("HotelKey"), TEXT("Hotel key"),
        TEXT("Hotel key, buried under the swings. Part 3: open the hotel gate, east."),
        FLinearColor(1.0f, 0.75f, 0.35f));
    SpawnNote(FVector(500.0f, 620.0f, 110.0f), TEXT("Square plaque"),
        TEXT("Mira Square, named for the hotelier who fed the town one winter."));
    SpawnNote(FVector(1900.0f, -620.0f, 110.0f), TEXT("Child's drawing"),
        TEXT("A tall man made of fog holds our hands so we do not leave."));
    SpawnCreature(FVector(1200.0f, 0.0f, 180.0f),
        { FVector(400.0f, 300.0f, 180.0f), FVector(1200.0f, -300.0f, 180.0f),
          FVector(2000.0f, 300.0f, 180.0f), FVector(1200.0f, 1200.0f, 180.0f) });
    SpawnCreature(FVector(600.0f, -2400.0f, 180.0f),
        { FVector(400.0f, -2400.0f + 300.0f, 180.0f), FVector(2000.0f, -2400.0f - 300.0f, 180.0f) });

    // ---- Stage 5: hotel. Truth note before the final door. ----
    AFogTownPickup* Truth = GetWorld()->SpawnActor<AFogTownPickup>(
        FVector(5900.0f, 700.0f, 110.0f), FRotator::ZeroRotator);
    if (Truth)
    {
        Truth->Type = EFogPickupType::Truth;
        Truth->Title = TEXT("Hotel register, last page");
        Truth->Body = TEXT("Guest: you. Checked in the year mother died. Never checked out. The fog is not the town. It is the staying.");
        Truth->SetGlowColor(FLinearColor(1.0f, 0.9f, 0.6f));
        Truth->SetActorScale3D(FVector(0.8f, 0.8f, 0.8f));
    }
    SpawnNote(FVector(3200.0f, 620.0f, 110.0f), TEXT("Hotel flyer"),
        TEXT("HOTEL MIRA - rooms by the night. Checkout is whenever you forgive yourself."));
    SpawnNote(FVector(4800.0f, -620.0f, 110.0f), TEXT("Last page"),
        TEXT("If you read this, run. It is faster than your walk, slower than your fear."));
    SpawnCreature(FVector(4200.0f, 0.0f, 180.0f),
        { FVector(3000.0f, 300.0f, 180.0f), FVector(4200.0f, -300.0f, 180.0f),
          FVector(5600.0f, 300.0f, 180.0f), FVector(4200.0f, 2400.0f - 300.0f, 180.0f) });
    SpawnCreature(FVector(5400.0f, -1600.0f, 180.0f),
        { FVector(4800.0f, -300.0f, 180.0f), FVector(6000.0f, -1600.0f, 180.0f),
          FVector(5400.0f, -2400.0f + 300.0f, 180.0f) });
    SpawnCreature(FVector(3600.0f, 2400.0f, 180.0f),
        { FVector(3000.0f, 2400.0f - 300.0f, 180.0f), FVector(5600.0f, 2400.0f + 300.0f, 180.0f) });
}
