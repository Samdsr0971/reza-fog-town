#include "FogTownLevelBuilder.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "FogTownCharacter.h"
#include "FogTownDoor.h"
#include "FogTownEnemy.h"
#include "FogTownPickup.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

// City layout (centimetres). 20 x 20 blocks on a 2750 pitch =
// 550m x 550m = 30.25 hectares. Five districts, each 110m wide,
// gated by fences the player crosses eastward along the main road (Y=0).
namespace
{
    constexpr float Pitch = 2750.0f;
    constexpr int32 Blocks = 20;
    constexpr float CityHalf = Pitch * Blocks * 0.5f; // 27500
    constexpr float RoadHalf = 520.0f;
    // District fence X positions (between the five districts).
    constexpr float FenceX[4] = { -16500.0f, -5500.0f, 5500.0f, 16500.0f };
    // District centres.
    constexpr float DistrictX[5] = { -22000.0f, -11000.0f, 0.0f, 11000.0f, 22000.0f };

    FLinearColor Palette(int32 Index)
    {
        static const FLinearColor Colors[] = {
            FLinearColor(0.32f, 0.30f, 0.28f), FLinearColor(0.36f, 0.28f, 0.22f),
            FLinearColor(0.26f, 0.29f, 0.33f), FLinearColor(0.38f, 0.34f, 0.27f),
            FLinearColor(0.29f, 0.26f, 0.30f), FLinearColor(0.33f, 0.31f, 0.24f),
            FLinearColor(0.24f, 0.27f, 0.25f), FLinearColor(0.40f, 0.33f, 0.28f),
        };
        return Colors[FMath::Abs(Index) % 8];
    }
}

AFogTownLevelBuilder::AFogTownLevelBuilder()
{
    PrimaryActorTick.bCanEverTick = false;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if (Cube.Succeeded()) { CubeMesh = Cube.Object; }
    if (Cylinder.Succeeded()) { CylinderMesh = Cylinder.Object; }
}

void AFogTownLevelBuilder::BeginPlay()
{
    Super::BeginPlay();
    BuildAtmosphere();
    BuildCity();
    BuildLandmarks();
    BuildGameplay();

    // Place the player at the town entrance, facing east into the fog,
    // then show the language menu; the opening film follows the choice.
    if (AFogTownCharacter* Player = Cast<AFogTownCharacter>(
            UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
    {
        Player->SetActorLocation(FVector(-25600.0f, 0.0f, 220.0f));
        Player->SetActorRotation(FRotator(0.0f, 0.0f, 0.0f));
        if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
        {
            PC->SetControlRotation(FRotator(-4.0f, 0.0f, 0.0f));
        }
        Player->SetObjective(EFogString::ObjStart);
        Player->BeginLanguageSelect(
            FVector(-29200.0f, -1400.0f, 900.0f),
            FVector(-23800.0f, 300.0f, 420.0f),
            FVector(-22000.0f, 0.0f, 260.0f));
    }
}

UMaterialInterface* AFogTownLevelBuilder::ColorMaterial(const FLinearColor& Color)
{
    const FString Key = FString::Printf(TEXT("%.3f_%.3f_%.3f"),
        Color.R, Color.G, Color.B);
    if (UMaterialInterface** Found = MaterialCache.Find(Key))
    {
        return *Found;
    }
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMat(
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    UMaterialInterface* Result = nullptr;
    if (BaseMat.Succeeded())
    {
        UMaterialInstanceDynamic* Dyn =
            UMaterialInstanceDynamic::Create(BaseMat.Object, this);
        if (Dyn)
        {
            Dyn->SetVectorParameterValue(TEXT("Color"), Color);
            Result = Dyn;
        }
    }
    MaterialCache.Add(Key, Result);
    return Result;
}

AActor* AFogTownLevelBuilder::SpawnBox(const FVector& Location, const FVector& Scale,
    const FLinearColor& Color, bool bCollide, const FRotator& Rotation)
{
    if (!CubeMesh) { return nullptr; }
    AActor* Actor = GetWorld()->SpawnActor<AActor>(Location, Rotation);
    if (!Actor) { return nullptr; }
    UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(Actor);
    Mesh->SetStaticMesh(CubeMesh);
    Mesh->SetRelativeScale3D(Scale);
    Mesh->SetCastShadow(false); // fog hides shadows; big perf win
    if (UMaterialInterface* Mat = ColorMaterial(Color))
    {
        Mesh->SetMaterial(0, Mat);
    }
    Mesh->SetCollisionEnabled(bCollide
        ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
    Actor->SetRootComponent(Mesh);
    Mesh->RegisterComponent();
    return Actor;
}

AActor* AFogTownLevelBuilder::SpawnCylinder(const FVector& Location,
    const FVector& Scale, const FLinearColor& Color, bool bCollide)
{
    if (!CylinderMesh) { return nullptr; }
    AActor* Actor = GetWorld()->SpawnActor<AActor>(Location, FRotator::ZeroRotator);
    if (!Actor) { return nullptr; }
    UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(Actor);
    Mesh->SetStaticMesh(CylinderMesh);
    Mesh->SetRelativeScale3D(Scale);
    Mesh->SetCastShadow(false);
    if (UMaterialInterface* Mat = ColorMaterial(Color))
    {
        Mesh->SetMaterial(0, Mat);
    }
    Mesh->SetCollisionEnabled(bCollide
        ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
    Actor->SetRootComponent(Mesh);
    Mesh->RegisterComponent();
    return Actor;
}

void AFogTownLevelBuilder::SpawnText(const FString& Text, const FVector& Location,
    float WorldSize, const FLinearColor& Color, float Yaw)
{
    AActor* Actor = GetWorld()->SpawnActor<AActor>(Location, FRotator(0.0f, Yaw, 0.0f));
    if (!Actor) { return; }
    UTextRenderComponent* Label = NewObject<UTextRenderComponent>(Actor);
    Label->SetText(FText::FromString(Text));
    Label->SetWorldSize(WorldSize);
    Label->SetTextRenderColor(Color.ToFColor(true));
    Label->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
    Actor->SetRootComponent(Label);
    Label->RegisterComponent();
}

void AFogTownLevelBuilder::SpawnStreetlight(const FVector& Location, bool bLit)
{
    SpawnCylinder(Location + FVector(0.0f, 0.0f, 260.0f),
        FVector(0.16f, 0.16f, 5.2f), FLinearColor(0.16f, 0.17f, 0.18f), false);
    const FLinearColor LampColor = bLit
        ? FLinearColor(1.0f, 0.82f, 0.5f) : FLinearColor(0.25f, 0.25f, 0.24f);
    SpawnBox(Location + FVector(0.0f, 0.0f, 545.0f),
        FVector(0.55f, 0.55f, 0.3f), LampColor, false);

    // Cap real point lights hard: fog means only nearby lamps matter.
    if (bLit && RealLightCount < 42)
    {
        RealLightCount++;
        AActor* Actor = GetWorld()->SpawnActor<AActor>(
            Location + FVector(0.0f, 0.0f, 530.0f), FRotator::ZeroRotator);
        if (Actor)
        {
            UPointLightComponent* Light = NewObject<UPointLightComponent>(Actor);
            Light->SetIntensity(26000.0f);
            Light->SetAttenuationRadius(1900.0f);
            Light->SetLightColor(FLinearColor(1.0f, 0.80f, 0.52f));
            Light->SetCastShadows(false);
            Actor->SetRootComponent(Light);
            Light->RegisterComponent();
        }
    }
}

void AFogTownLevelBuilder::SpawnCar(const FVector& Location, float Yaw,
    const FLinearColor& Color)
{
    const FRotator Rot(0.0f, Yaw, 0.0f);
    SpawnBox(Location + FVector(0.0f, 0.0f, 55.0f),
        FVector(4.4f, 1.9f, 0.75f), Color, true, Rot);
    SpawnBox(Location + FVector(0.0f, 0.0f, 125.0f),
        FVector(2.3f, 1.7f, 0.65f), FLinearColor(0.12f, 0.14f, 0.17f), true, Rot);
}

void AFogTownLevelBuilder::SpawnBuilding(const FVector& Center, float Width,
    float Depth, float Height, const FLinearColor& Color, bool bWindows)
{
    BuildingCount++;
    SpawnBox(Center + FVector(0.0f, 0.0f, Height * 0.5f),
        FVector(Width / 100.0f, Depth / 100.0f, Height / 100.0f), Color, true);
    // Roof slab.
    SpawnBox(Center + FVector(0.0f, 0.0f, Height + 18.0f),
        FVector((Width + 70.0f) / 100.0f, (Depth + 70.0f) / 100.0f, 0.36f),
        FLinearColor(0.15f, 0.14f, 0.14f), false);

    if (!bWindows) { return; }
    // Sparse windows on the two street-facing sides only (actor budget).
    const int32 Floors = FMath::Max(1, static_cast<int32>(Height / 340.0f));
    const int32 Cols = FMath::Max(2, static_cast<int32>(Width / 420.0f));
    for (int32 Floor = 0; Floor < Floors; ++Floor)
    {
        for (int32 Col = 0; Col < Cols; ++Col)
        {
            const uint32 Hash = static_cast<uint32>(
                (Center.X + Col * 977.0f + Floor * 131.0f) * 0.37f);
            if (Hash % 5 >= 1) { continue; } // sparse: actor budget in a 30ha city
            const bool bLit = (Hash % 7) == 0;
            const FLinearColor WinColor = bLit
                ? FLinearColor(1.0f, 0.78f, 0.45f)
                : FLinearColor(0.08f, 0.10f, 0.13f);
            const float X = Center.X - Width * 0.5f + (Col + 0.5f) * (Width / Cols);
            const float Z = 230.0f + Floor * 340.0f;
            if (Z > Height - 120.0f) { continue; }
            // One road-facing side only.
            const float SideY = Center.Y + (Center.Y >= 0.0f
                ? -Depth * 0.5f - 6.0f : Depth * 0.5f + 6.0f);
            SpawnBox(FVector(X, SideY, Z),
                FVector(1.15f, 0.12f, 1.6f), WinColor, false);
        }
    }
}

void AFogTownLevelBuilder::BuildAtmosphere()
{
    // Ground: one huge slab.
    SpawnBox(FVector(0.0f, 0.0f, -60.0f),
        FVector((CityHalf * 2.0f + 6000.0f) / 100.0f,
            (CityHalf * 2.0f + 6000.0f) / 100.0f, 1.2f),
        FLinearColor(0.16f, 0.17f, 0.16f), true);

    // Dim dusk sun + sky.
    AActor* SunActor = GetWorld()->SpawnActor<AActor>(
        FVector(0.0f, 0.0f, 6000.0f), FRotator(-38.0f, -55.0f, 0.0f));
    if (SunActor)
    {
        UDirectionalLightComponent* Sun =
            NewObject<UDirectionalLightComponent>(SunActor);
        Sun->SetIntensity(1.1f);
        Sun->SetLightColor(FLinearColor(0.75f, 0.78f, 0.85f));
        Sun->SetCastShadows(false);
        SunActor->SetRootComponent(Sun);
        Sun->RegisterComponent();
    }
    AActor* SkyActor = GetWorld()->SpawnActor<AActor>(
        FVector::ZeroVector, FRotator::ZeroRotator);
    if (SkyActor)
    {
        USkyLightComponent* Sky = NewObject<USkyLightComponent>(SkyActor);
        Sky->SetIntensity(0.55f);
        SkyActor->SetRootComponent(Sky);
        Sky->RegisterComponent();
    }

    // Dense volumetric fog: the city's mood and its performance shield.
    AActor* FogActor = GetWorld()->SpawnActor<AActor>(
        FVector::ZeroVector, FRotator::ZeroRotator);
    if (FogActor)
    {
        UExponentialHeightFogComponent* Fog =
            NewObject<UExponentialHeightFogComponent>(FogActor);
        Fog->SetFogDensity(0.028f);
        Fog->SetFogHeightFalloff(0.12f);
        Fog->SetFogInscatteringColor(FLinearColor(0.52f, 0.55f, 0.58f));
        Fog->SetVolumetricFog(true);
        Fog->SetVolumetricFogExtinctionScale(1.6f);
        Fog->SetVolumetricFogDistance(6500.0f);
        FogActor->SetRootComponent(Fog);
        Fog->RegisterComponent();
    }
}

void AFogTownLevelBuilder::BuildCity()
{
    const FLinearColor RoadColor(0.10f, 0.10f, 0.11f);
    const FLinearColor SidewalkColor(0.30f, 0.30f, 0.29f);

    // Road grid: full-length strips both directions.
    for (int32 i = 0; i <= Blocks; ++i)
    {
        const float P = -CityHalf + i * Pitch;
        SpawnBox(FVector(P, 0.0f, 4.0f),
            FVector((RoadHalf * 2.0f) / 100.0f, (CityHalf * 2.0f) / 100.0f, 0.08f),
            RoadColor, false);
        SpawnBox(FVector(0.0f, P, 4.0f),
            FVector((CityHalf * 2.0f) / 100.0f, (RoadHalf * 2.0f) / 100.0f, 0.08f),
            RoadColor, false);
    }
    // Sidewalks along the main road only (actor budget).
    SpawnBox(FVector(0.0f, RoadHalf + 130.0f, 10.0f),
        FVector((CityHalf * 2.0f) / 100.0f, 2.6f, 0.2f), SidewalkColor, false);
    SpawnBox(FVector(0.0f, -RoadHalf - 130.0f, 10.0f),
        FVector((CityHalf * 2.0f) / 100.0f, 2.6f, 0.2f), SidewalkColor, false);

    // Buildings: two per block, deterministic variety, skipping the
    // landmark plots and the Mira Square plaza blocks.
    for (int32 Bx = 0; Bx < Blocks; ++Bx)
    {
        for (int32 By = 0; By < Blocks; ++By)
        {
            const float Cx = -CityHalf + (Bx + 0.5f) * Pitch;
            const float Cy = -CityHalf + (By + 0.5f) * Pitch;
            // Keep the plaza (district 4 centre) and landmark rows clear.
            if (FMath::Abs(Cx - DistrictX[3]) < Pitch && FMath::Abs(Cy) < Pitch)
            {
                continue;
            }
            const uint32 Seed = static_cast<uint32>(Bx * 73856093 ^ By * 19349663);
            for (int32 Part = 0; Part < 2; ++Part)
            {
                const uint32 H = Seed + Part * 83492791u;
                const float OffX = (Part == 0 ? -430.0f : 430.0f) +
                    static_cast<float>(H % 160) - 80.0f;
                const float OffY = static_cast<float>((H >> 8) % 500) - 250.0f;
                const float Width = 780.0f + static_cast<float>(H % 420);
                const float Depth = 780.0f + static_cast<float>((H >> 5) % 420);
                const float Height = 700.0f + static_cast<float>((H >> 11) % 2100);
                // Skip plots that would swallow a landmark on the main road.
                if (FMath::Abs(Cy + OffY) < 1150.0f &&
                    (FMath::Abs(Cx + OffX - DistrictX[0]) < 1500.0f ||
                     FMath::Abs(Cx + OffX - DistrictX[1]) < 1500.0f ||
                     FMath::Abs(Cx + OffX - DistrictX[2]) < 1500.0f ||
                     FMath::Abs(Cx + OffX - DistrictX[4]) < 1500.0f))
                {
                    continue;
                }
                SpawnBuilding(FVector(Cx + OffX, Cy + OffY, 0.0f),
                    Width, Depth, Height, Palette(static_cast<int32>(H % 8)));
            }
        }
    }

    // Streetlights at intersections; about half dead, real lights capped.
    for (int32 Ix = 0; Ix <= Blocks; ++Ix)
    {
        for (int32 Iy = 0; Iy <= Blocks; ++Iy)
        {
            if ((Ix + Iy) % 2 != 0) { continue; }
            const float X = -CityHalf + Ix * Pitch;
            const float Y = -CityHalf + Iy * Pitch;
            const bool bLit = ((Ix * 31 + Iy * 17) % 5) < 3;
            SpawnStreetlight(FVector(X + RoadHalf + 90.0f, Y + RoadHalf + 90.0f, 0.0f), bLit);
        }
    }

    // Abandoned cars and crates scattered on the streets.
    const FLinearColor CarColors[] = {
        FLinearColor(0.35f, 0.12f, 0.10f), FLinearColor(0.14f, 0.20f, 0.32f),
        FLinearColor(0.30f, 0.30f, 0.30f), FLinearColor(0.16f, 0.24f, 0.16f),
        FLinearColor(0.38f, 0.30f, 0.14f),
    };
    for (int32 i = 0; i < 34; ++i)
    {
        const uint32 H = static_cast<uint32>(i * 2654435761u);
        const float X = -CityHalf + 1200.0f +
            static_cast<float>(H % static_cast<uint32>(CityHalf * 2.0f - 2400.0f));
        const int32 RoadIndex = static_cast<int32>((H >> 9) % (Blocks + 1));
        const float Y = -CityHalf + RoadIndex * Pitch +
            ((H >> 14) % 2 == 0 ? 240.0f : -240.0f);
        SpawnCar(FVector(X, Y, 0.0f), ((H >> 17) % 2 == 0) ? 0.0f : 180.0f,
            CarColors[i % 5]);
    }
    for (int32 i = 0; i < 46; ++i)
    {
        const uint32 H = static_cast<uint32>(i * 40503u + 77u);
        const float X = -CityHalf + 900.0f +
            static_cast<float>(H % static_cast<uint32>(CityHalf * 2.0f - 1800.0f));
        const float Y = ((H >> 7) % 2 == 0 ? 1.0f : -1.0f) *
            (RoadHalf + 260.0f + static_cast<float>((H >> 11) % 700));
        const float S = 0.9f + static_cast<float>(H % 60) / 100.0f;
        SpawnBox(FVector(X, Y, S * 50.0f), FVector(S, S, S),
            FLinearColor(0.34f, 0.26f, 0.17f), true);
    }

    // Boundary walls so the fog city cannot be walked out of.
    const FLinearColor WallColor(0.22f, 0.22f, 0.23f);
    SpawnBox(FVector(-CityHalf - 200.0f, 0.0f, 500.0f),
        FVector(4.0f, (CityHalf * 2.0f) / 100.0f, 10.0f), WallColor, true);
    SpawnBox(FVector(CityHalf + 200.0f, 0.0f, 500.0f),
        FVector(4.0f, (CityHalf * 2.0f) / 100.0f, 10.0f), WallColor, true);
    SpawnBox(FVector(0.0f, -CityHalf - 200.0f, 500.0f),
        FVector((CityHalf * 2.0f) / 100.0f, 4.0f, 10.0f), WallColor, true);
    SpawnBox(FVector(0.0f, CityHalf + 200.0f, 500.0f),
        FVector((CityHalf * 2.0f) / 100.0f, 4.0f, 10.0f), WallColor, true);
}

void AFogTownLevelBuilder::SpawnFenceLine(float X, const TArray<float>& GateYs)
{
    // Chain-link fence look: posts + a translucent-feeling dark panel,
    // full city width except the gate gaps. No walk-around: the line
    // runs wall to wall.
    const FLinearColor FenceColor(0.20f, 0.22f, 0.24f);
    TArray<float> Sorted = GateYs;
    Sorted.Sort();
    float Cursor = -CityHalf;
    auto Panel = [&](float FromY, float ToY)
    {
        if (ToY - FromY < 60.0f) { return; }
        SpawnBox(FVector(X, (FromY + ToY) * 0.5f, 230.0f),
            FVector(0.35f, (ToY - FromY) / 100.0f, 4.6f), FenceColor, true);
        SpawnBox(FVector(X, (FromY + ToY) * 0.5f, 470.0f),
            FVector(0.18f, (ToY - FromY) / 100.0f, 0.18f),
            FLinearColor(0.35f, 0.36f, 0.38f), false);
    };
    for (float GateY : Sorted)
    {
        Panel(Cursor, GateY - 340.0f);
        Cursor = GateY + 340.0f;
    }
    Panel(Cursor, CityHalf);
    for (float Y = -CityHalf; Y <= CityHalf; Y += 1375.0f)
    {
        SpawnCylinder(FVector(X, Y, 250.0f), FVector(0.14f, 0.14f, 5.0f),
            FLinearColor(0.30f, 0.31f, 0.33f), false);
    }
}

AFogTownDoor* AFogTownLevelBuilder::SpawnGate(const FVector& Location,
    const FString& RequiredItem, EFogString LockedKey,
    EFogString OpenedKey, int32 AdvanceToStage)
{
    AFogTownDoor* Gate = GetWorld()->SpawnActor<AFogTownDoor>(
        Location + FVector(0.0f, 0.0f, 230.0f), FRotator::ZeroRotator);
    if (Gate)
    {
        Gate->Configure(RequiredItem, LockedKey, OpenedKey, AdvanceToStage);
        Gate->SetActorScale3D(FVector(0.45f, 6.8f, 4.6f));
    }
    return Gate;
}

void AFogTownLevelBuilder::SpawnPickup(const FVector& Location,
    const FString& ItemId, EFogString MessageKey)
{
    AFogTownPickup* Pickup = GetWorld()->SpawnActor<AFogTownPickup>(
        Location + FVector(0.0f, 0.0f, 110.0f), FRotator::ZeroRotator);
    if (Pickup) { Pickup->Configure(ItemId, MessageKey); }
}

void AFogTownLevelBuilder::SpawnNote(const FVector& Location,
    EFogString TitleKey, EFogString BodyKey)
{
    AFogTownPickup* Note = GetWorld()->SpawnActor<AFogTownPickup>(
        Location + FVector(0.0f, 0.0f, 110.0f), FRotator::ZeroRotator);
    if (Note) { Note->ConfigureNote(TitleKey, BodyKey); }
}

void AFogTownLevelBuilder::SpawnAmmo(const FVector& Location, int32 Amount)
{
    AFogTownPickup* Ammo = GetWorld()->SpawnActor<AFogTownPickup>(
        Location + FVector(0.0f, 0.0f, 110.0f), FRotator::ZeroRotator);
    if (Ammo) { Ammo->ConfigureAmmo(Amount); }
}

void AFogTownLevelBuilder::SpawnEnemy(const FVector& Location,
    const TArray<FVector>& Patrol)
{
    AFogTownEnemy* Enemy = GetWorld()->SpawnActor<AFogTownEnemy>(
        Location + FVector(0.0f, 0.0f, 120.0f), FRotator::ZeroRotator);
    if (Enemy) { Enemy->SetPatrolPoints(Patrol); }
}

void AFogTownLevelBuilder::BuildLandmarks()
{
    const FLinearColor SignColor(0.88f, 0.85f, 0.76f);
    const FLinearColor DarkWood(0.24f, 0.18f, 0.12f);

    // --- District 1: entrance arch ---
    SpawnBox(FVector(-25200.0f, -780.0f, 420.0f), FVector(0.9f, 0.9f, 8.4f),
        DarkWood, true);
    SpawnBox(FVector(-25200.0f, 780.0f, 420.0f), FVector(0.9f, 0.9f, 8.4f),
        DarkWood, true);
    SpawnBox(FVector(-25200.0f, 0.0f, 880.0f), FVector(0.7f, 17.5f, 2.2f),
        DarkWood, false);
    SpawnText(TEXT("WELCOME TO FOG TOWN"), FVector(-25260.0f, 0.0f, 920.0f),
        150.0f, SignColor);
    SpawnText(TEXT("POPULATION: 1"), FVector(-25260.0f, 0.0f, 760.0f),
        95.0f, FLinearColor(0.75f, 0.30f, 0.25f));
    // Bakery.
    SpawnBuilding(FVector(-22800.0f, -1500.0f, 0.0f), 1300.0f, 1100.0f, 850.0f,
        FLinearColor(0.42f, 0.34f, 0.24f));
    SpawnText(TEXT("BAKERY"), FVector(-22800.0f, -2120.0f, 640.0f), 110.0f,
        SignColor, 90.0f);

    // --- District 2: radio shop + train station ---
    SpawnBuilding(FVector(DistrictX[1], -1500.0f, 0.0f), 1400.0f, 1100.0f, 900.0f,
        FLinearColor(0.28f, 0.32f, 0.36f));
    SpawnText(TEXT("RADIO REPAIR"), FVector(DistrictX[1], -2120.0f, 680.0f),
        105.0f, FLinearColor(0.95f, 0.80f, 0.45f), 90.0f);
    // Station: platform, canopy, rails running north-south, a dead train.
    SpawnBox(FVector(DistrictX[1] + 2600.0f, 2600.0f, 60.0f),
        FVector(26.0f, 9.0f, 1.2f), FLinearColor(0.32f, 0.32f, 0.31f), true);
    for (int32 i = -2; i <= 2; ++i)
    {
        SpawnCylinder(FVector(DistrictX[1] + 2600.0f + i * 550.0f, 3000.0f, 300.0f),
            FVector(0.22f, 0.22f, 6.0f), FLinearColor(0.20f, 0.21f, 0.22f), false);
    }
    SpawnBox(FVector(DistrictX[1] + 2600.0f, 3000.0f, 640.0f),
        FVector(27.0f, 10.0f, 0.35f), FLinearColor(0.18f, 0.20f, 0.22f), false);
    SpawnText(TEXT("FOG TOWN STATION"), FVector(DistrictX[1] + 2600.0f, 2050.0f, 560.0f),
        100.0f, SignColor, 90.0f);
    SpawnBox(FVector(DistrictX[1] + 2600.0f, 3600.0f, 8.0f),
        FVector(80.0f, 0.35f, 0.16f), FLinearColor(0.45f, 0.46f, 0.48f), false);
    SpawnBox(FVector(DistrictX[1] + 2600.0f, 3750.0f, 8.0f),
        FVector(80.0f, 0.35f, 0.16f), FLinearColor(0.45f, 0.46f, 0.48f), false);
    for (int32 Car = 0; Car < 3; ++Car)
    {
        SpawnBox(FVector(DistrictX[1] + 900.0f + Car * 1750.0f, 3675.0f, 230.0f),
            FVector(16.5f, 3.1f, 3.6f), FLinearColor(0.22f, 0.26f, 0.30f), true);
        SpawnBox(FVector(DistrictX[1] + 900.0f + Car * 1750.0f, 3675.0f, 430.0f),
            FVector(16.5f, 3.2f, 0.4f), FLinearColor(0.15f, 0.16f, 0.18f), false);
    }

    // --- District 3: clinic + church ---
    SpawnBuilding(FVector(DistrictX[2], 1600.0f, 0.0f), 1700.0f, 1300.0f, 1500.0f,
        FLinearColor(0.62f, 0.63f, 0.60f));
    SpawnText(TEXT("CLINIC"), FVector(DistrictX[2], 890.0f, 1180.0f), 130.0f,
        FLinearColor(0.80f, 0.20f, 0.18f), -90.0f);
    SpawnBox(FVector(DistrictX[2], 920.0f, 860.0f), FVector(0.35f, 0.18f, 3.4f),
        FLinearColor(0.80f, 0.20f, 0.18f), false);
    SpawnBox(FVector(DistrictX[2], 920.0f, 860.0f), FVector(2.2f, 0.18f, 0.35f),
        FLinearColor(0.80f, 0.20f, 0.18f), false);
    // Church with a tall tower and cross.
    SpawnBuilding(FVector(DistrictX[2] + 3000.0f, -2400.0f, 0.0f),
        1500.0f, 2200.0f, 1100.0f, FLinearColor(0.45f, 0.42f, 0.38f), false);
    SpawnBox(FVector(DistrictX[2] + 3000.0f, -3600.0f, 1100.0f),
        FVector(6.0f, 6.0f, 22.0f), FLinearColor(0.42f, 0.39f, 0.35f), true);
    SpawnBox(FVector(DistrictX[2] + 3000.0f, -3600.0f, 2450.0f),
        FVector(0.4f, 0.4f, 5.0f), FLinearColor(0.85f, 0.82f, 0.72f), false);
    SpawnBox(FVector(DistrictX[2] + 3000.0f, -3600.0f, 2520.0f),
        FVector(2.6f, 0.4f, 0.4f), FLinearColor(0.85f, 0.82f, 0.72f), false);
    SpawnText(TEXT("CHAPEL OF THE FOG"), FVector(DistrictX[2] + 3000.0f, -1250.0f, 760.0f),
        85.0f, SignColor, 90.0f);

    // --- District 4: Mira Square + school + cemetery ---
    SpawnBox(FVector(DistrictX[3], 0.0f, 14.0f), FVector(34.0f, 34.0f, 0.28f),
        FLinearColor(0.34f, 0.34f, 0.33f), false);
    SpawnCylinder(FVector(DistrictX[3], 0.0f, 90.0f), FVector(7.5f, 7.5f, 1.8f),
        FLinearColor(0.40f, 0.41f, 0.42f), true);
    SpawnCylinder(FVector(DistrictX[3], 0.0f, 320.0f), FVector(0.8f, 0.8f, 4.6f),
        FLinearColor(0.38f, 0.39f, 0.40f), true);
    SpawnBox(FVector(DistrictX[3], 0.0f, 640.0f), FVector(1.1f, 1.1f, 2.6f),
        FLinearColor(0.30f, 0.31f, 0.34f), false);
    SpawnText(TEXT("MIRA SQUARE"), FVector(DistrictX[3], -1850.0f, 420.0f),
        110.0f, SignColor, 90.0f);
    // School with playground swings.
    SpawnBuilding(FVector(DistrictX[3] + 800.0f, 2600.0f, 0.0f),
        2100.0f, 1300.0f, 1150.0f, FLinearColor(0.48f, 0.36f, 0.26f));
    SpawnText(TEXT("SCHOOL"), FVector(DistrictX[3] + 800.0f, 1900.0f, 900.0f),
        120.0f, SignColor, -90.0f);
    for (int32 Swing = 0; Swing < 3; ++Swing)
    {
        const float Sx = DistrictX[3] - 500.0f + Swing * 500.0f;
        SpawnBox(FVector(Sx, 1500.0f, 170.0f), FVector(0.16f, 0.16f, 3.4f),
            FLinearColor(0.25f, 0.26f, 0.28f), false);
        SpawnBox(FVector(Sx, 1500.0f, 90.0f), FVector(1.1f, 0.5f, 0.12f),
            FLinearColor(0.30f, 0.20f, 0.14f), false);
    }
    // Cemetery: rows of crooked gravestones behind a low wall.
    SpawnBox(FVector(DistrictX[3] - 3200.0f, -3200.0f, 55.0f),
        FVector(30.0f, 0.5f, 1.1f), FLinearColor(0.28f, 0.28f, 0.27f), true);
    for (int32 Row = 0; Row < 4; ++Row)
    {
        for (int32 Col = 0; Col < 7; ++Col)
        {
            const uint32 H = static_cast<uint32>(Row * 131 + Col * 17);
            SpawnBox(FVector(DistrictX[3] - 4400.0f + Col * 400.0f,
                    -3900.0f + Row * 450.0f, 65.0f),
                FVector(0.85f, 0.22f, 1.3f), FLinearColor(0.44f, 0.45f, 0.46f),
                false, FRotator(0.0f, static_cast<float>(H % 24) - 12.0f,
                    static_cast<float>(H % 10) - 5.0f));
        }
    }
    SpawnText(TEXT("CEMETERY"), FVector(DistrictX[3] - 3200.0f, -3050.0f, 300.0f),
        90.0f, SignColor, 90.0f);

    // --- District 5: Hotel Mira + lighthouse pier ---
    SpawnBuilding(FVector(DistrictX[4] + 1800.0f, 0.0f, 0.0f),
        1500.0f, 2600.0f, 2400.0f, FLinearColor(0.40f, 0.30f, 0.26f));
    SpawnText(TEXT("HOTEL MIRA"), FVector(DistrictX[4] + 1000.0f, 0.0f, 2050.0f),
        170.0f, FLinearColor(0.95f, 0.80f, 0.45f), 180.0f);
    SpawnText(TEXT("ROOM 307"), FVector(DistrictX[4] + 1000.0f, 0.0f, 1720.0f),
        90.0f, FLinearColor(0.80f, 0.30f, 0.25f), 180.0f);
    // Lake pier + lighthouse in the south-east corner.
    SpawnBox(FVector(23800.0f, -23800.0f, 25.0f), FVector(46.0f, 46.0f, 0.5f),
        FLinearColor(0.10f, 0.16f, 0.20f), false); // dark lake water
    SpawnBox(FVector(22500.0f, -22500.0f, 70.0f), FVector(20.0f, 3.4f, 0.7f),
        DarkWood, true, FRotator(0.0f, -45.0f, 0.0f));
    SpawnCylinder(FVector(24700.0f, -24700.0f, 800.0f), FVector(3.4f, 3.4f, 16.0f),
        FLinearColor(0.72f, 0.70f, 0.66f), true);
    SpawnCylinder(FVector(24700.0f, -24700.0f, 1150.0f), FVector(3.55f, 3.55f, 3.4f),
        FLinearColor(0.70f, 0.22f, 0.18f), false);
    SpawnCylinder(FVector(24700.0f, -24700.0f, 1680.0f), FVector(2.2f, 2.2f, 2.2f),
        FLinearColor(1.0f, 0.88f, 0.55f), false);
    SpawnText(TEXT("MIRA LIGHT"), FVector(24700.0f, -23800.0f, 1450.0f),
        95.0f, SignColor, 90.0f);
}

void AFogTownLevelBuilder::BuildGameplay()
{
    // District fences with a single gate each on the main road.
    for (int32 i = 0; i < 4; ++i)
    {
        SpawnFenceLine(FenceX[i], { 0.0f });
    }
    SpawnGate(FVector(FenceX[0], 0.0f, 0.0f), TEXT("Flashlight"),
        EFogString::Gate1Locked, EFogString::Gate1Open, 2);
    SpawnGate(FVector(FenceX[1], 0.0f, 0.0f), TEXT("ClinicKey"),
        EFogString::Gate2Locked, EFogString::Gate2Open, 3);
    SpawnGate(FVector(FenceX[2], 0.0f, 0.0f), TEXT("SchoolKey"),
        EFogString::Gate3Locked, EFogString::Gate3Open, 4);
    SpawnGate(FVector(FenceX[3], 0.0f, 0.0f), TEXT("HotelKey"),
        EFogString::Gate4Locked, EFogString::Gate4Open, 5);

    // --- Stage 1: entrance. Flashlight by the bakery. ---
    SpawnPickup(FVector(-22800.0f, -820.0f, 0.0f), TEXT("Flashlight"),
        EFogString::MsgFlashlight);
    SpawnNote(FVector(-24600.0f, 700.0f, 0.0f),
        EFogString::Note1Title, EFogString::Note1Body);
    SpawnNote(FVector(-22400.0f, -900.0f, 0.0f),
        EFogString::Note2Title, EFogString::Note2Body);
    SpawnNote(FVector(-23100.0f, -1750.0f, 0.0f),
        EFogString::Note3Title, EFogString::Note3Body);

    // --- Stage 2: main street. Pistol + clinic key at the radio shop. ---
    SpawnPickup(FVector(DistrictX[1] - 500.0f, -820.0f, 0.0f), TEXT("Pistol"),
        EFogString::MsgPistol);
    SpawnPickup(FVector(DistrictX[1] + 500.0f, -820.0f, 0.0f), TEXT("ClinicKey"),
        EFogString::MsgClinicKey);
    SpawnAmmo(FVector(DistrictX[1] + 2600.0f, 2350.0f, 0.0f), 6);
    SpawnNote(FVector(DistrictX[1], -850.0f, 0.0f),
        EFogString::Note4Title, EFogString::Note4Body);
    SpawnNote(FVector(DistrictX[1] + 2600.0f, 2200.0f, 0.0f),
        EFogString::Note5Title, EFogString::Note5Body);

    // --- Stage 3: clinic. School key at the clinic entrance. ---
    SpawnPickup(FVector(DistrictX[2], 820.0f, 0.0f), TEXT("SchoolKey"),
        EFogString::MsgSchoolKey);
    SpawnAmmo(FVector(DistrictX[2] + 3000.0f, -1050.0f, 0.0f), 6);
    SpawnNote(FVector(DistrictX[2] - 700.0f, 850.0f, 0.0f),
        EFogString::Note6Title, EFogString::Note6Body);
    SpawnNote(FVector(DistrictX[2] + 700.0f, 850.0f, 0.0f),
        EFogString::Note7Title, EFogString::Note7Body);
    SpawnNote(FVector(DistrictX[2] + 300.0f, 850.0f, 0.0f),
        EFogString::Note8Title, EFogString::Note8Body);
    SpawnNote(FVector(DistrictX[2] + 3000.0f, -1000.0f, 0.0f),
        EFogString::Note13Title, EFogString::Note13Body);

    // --- Stage 4: square + school. Hotel key under the swings. ---
    SpawnPickup(FVector(DistrictX[3], 1500.0f, 0.0f), TEXT("HotelKey"),
        EFogString::MsgHotelKey);
    SpawnAmmo(FVector(DistrictX[3] - 3200.0f, -2900.0f, 0.0f), 6);
    SpawnNote(FVector(DistrictX[3] + 900.0f, -900.0f, 0.0f),
        EFogString::Note9Title, EFogString::Note9Body);
    SpawnNote(FVector(DistrictX[3] + 800.0f, 1800.0f, 0.0f),
        EFogString::Note10Title, EFogString::Note10Body);
    SpawnNote(FVector(DistrictX[3] + 1400.0f, 1800.0f, 0.0f),
        EFogString::Note11Title, EFogString::Note11Body);
    SpawnNote(FVector(DistrictX[3] - 3200.0f, -3600.0f, 0.0f),
        EFogString::Note12Title, EFogString::Note12Body);

    // --- Stage 5: hotel. Truth at the door, endings at door + shrine. ---
    SpawnPickup(FVector(DistrictX[4] + 700.0f, 0.0f, 0.0f), TEXT("Truth"),
        EFogString::MsgTruth);
    SpawnAmmo(FVector(DistrictX[4] - 600.0f, 900.0f, 0.0f), 6);
    SpawnNote(FVector(DistrictX[4] + 400.0f, -900.0f, 0.0f),
        EFogString::Note14Title, EFogString::Note14Body);
    SpawnNote(FVector(DistrictX[4] + 400.0f, 900.0f, 0.0f),
        EFogString::Note15Title, EFogString::Note15Body);
    SpawnNote(FVector(24200.0f, -24200.0f, 0.0f),
        EFogString::Note16Title, EFogString::Note16Body);

    // Hotel door (escape / truth ending) and cult shrine (replacement).
    AFogTownDoor* HotelDoor = GetWorld()->SpawnActor<AFogTownDoor>(
        FVector(DistrictX[4] + 1020.0f, 0.0f, 260.0f), FRotator::ZeroRotator);
    if (HotelDoor)
    {
        HotelDoor->Configure(TEXT("Truth"), EFogString::HotelLocked,
            EFogString::Gate1Open, 0, true, false);
        HotelDoor->SetActorScale3D(FVector(0.5f, 3.2f, 5.2f));
    }
    // Shrine: stone altar with candles beside the hotel.
    SpawnBox(FVector(DistrictX[4] + 700.0f, -1600.0f, 90.0f),
        FVector(3.4f, 2.2f, 1.8f), FLinearColor(0.30f, 0.29f, 0.30f), true);
    for (int32 i = 0; i < 5; ++i)
    {
        SpawnCylinder(FVector(DistrictX[4] + 580.0f + i * 60.0f, -1600.0f, 215.0f),
            FVector(0.12f, 0.12f, 0.7f), FLinearColor(1.0f, 0.75f, 0.4f), false);
    }
    SpawnText(TEXT("KEEPERS OF THE FOG"), FVector(DistrictX[4] + 700.0f, -1850.0f, 420.0f),
        80.0f, FLinearColor(0.85f, 0.30f, 0.25f), 90.0f);
    AFogTownDoor* Shrine = GetWorld()->SpawnActor<AFogTownDoor>(
        FVector(DistrictX[4] + 700.0f, -1600.0f, 200.0f), FRotator::ZeroRotator);
    if (Shrine)
    {
        Shrine->Configure(TEXT("Truth"), EFogString::ShrineLocked,
            EFogString::Gate1Open, 0, false, true);
        Shrine->SetActorScale3D(FVector(3.6f, 2.4f, 3.2f));
    }

    // --- Creatures: 20 total, patrolling their districts. ---
    auto Patrol = [](float Cx, float Cy, float R)
    {
        return TArray<FVector>{
            FVector(Cx - R, Cy - R, 120.0f), FVector(Cx + R, Cy - R, 120.0f),
            FVector(Cx + R, Cy + R, 120.0f), FVector(Cx - R, Cy + R, 120.0f) };
    };
    // Stage 1: one distant shape near the gate.
    SpawnEnemy(FVector(-18500.0f, 2600.0f, 0.0f), Patrol(-19500.0f, 2600.0f, 1600.0f));
    // Stage 2: four around main street and the station.
    SpawnEnemy(FVector(DistrictX[1] - 2600.0f, 1800.0f, 0.0f), Patrol(DistrictX[1] - 2600.0f, 1800.0f, 1800.0f));
    SpawnEnemy(FVector(DistrictX[1] + 1500.0f, -2600.0f, 0.0f), Patrol(DistrictX[1] + 1500.0f, -2600.0f, 1800.0f));
    SpawnEnemy(FVector(DistrictX[1] + 2600.0f, 4200.0f, 0.0f), Patrol(DistrictX[1] + 2600.0f, 4200.0f, 1500.0f));
    SpawnEnemy(FVector(DistrictX[1] - 800.0f, -4200.0f, 0.0f), Patrol(DistrictX[1] - 800.0f, -4200.0f, 1700.0f));
    // Stage 3: four around clinic and church.
    SpawnEnemy(FVector(DistrictX[2] - 2400.0f, -1800.0f, 0.0f), Patrol(DistrictX[2] - 2400.0f, -1800.0f, 1800.0f));
    SpawnEnemy(FVector(DistrictX[2] + 1800.0f, 2600.0f, 0.0f), Patrol(DistrictX[2] + 1800.0f, 2600.0f, 1700.0f));
    SpawnEnemy(FVector(DistrictX[2] + 3000.0f, -4200.0f, 0.0f), Patrol(DistrictX[2] + 3000.0f, -4200.0f, 1500.0f));
    SpawnEnemy(FVector(DistrictX[2] - 600.0f, 4800.0f, 0.0f), Patrol(DistrictX[2] - 600.0f, 4800.0f, 1700.0f));
    // Stage 4: five around square, school and cemetery.
    SpawnEnemy(FVector(DistrictX[3] - 2600.0f, 2400.0f, 0.0f), Patrol(DistrictX[3] - 2600.0f, 2400.0f, 1700.0f));
    SpawnEnemy(FVector(DistrictX[3] + 2600.0f, -2400.0f, 0.0f), Patrol(DistrictX[3] + 2600.0f, -2400.0f, 1700.0f));
    SpawnEnemy(FVector(DistrictX[3] + 800.0f, 4200.0f, 0.0f), Patrol(DistrictX[3] + 800.0f, 4200.0f, 1500.0f));
    SpawnEnemy(FVector(DistrictX[3] - 3200.0f, -4600.0f, 0.0f), Patrol(DistrictX[3] - 3200.0f, -4600.0f, 1400.0f));
    SpawnEnemy(FVector(DistrictX[3] + 3800.0f, 1200.0f, 0.0f), Patrol(DistrictX[3] + 3800.0f, 1200.0f, 1600.0f));
    // Stage 5: six guarding the hotel, shrine and pier.
    SpawnEnemy(FVector(DistrictX[4] - 2800.0f, 2200.0f, 0.0f), Patrol(DistrictX[4] - 2800.0f, 2200.0f, 1700.0f));
    SpawnEnemy(FVector(DistrictX[4] - 1200.0f, -2800.0f, 0.0f), Patrol(DistrictX[4] - 1200.0f, -2800.0f, 1700.0f));
    SpawnEnemy(FVector(DistrictX[4] + 600.0f, 2400.0f, 0.0f), Patrol(DistrictX[4] + 600.0f, 2400.0f, 1500.0f));
    SpawnEnemy(FVector(DistrictX[4] + 2600.0f, -2200.0f, 0.0f), Patrol(DistrictX[4] + 2600.0f, -2200.0f, 1500.0f));
    SpawnEnemy(FVector(23200.0f, -23200.0f, 0.0f), Patrol(23200.0f, -23200.0f, 1300.0f));
    SpawnEnemy(FVector(DistrictX[4] + 3800.0f, 3200.0f, 0.0f), Patrol(DistrictX[4] + 3800.0f, 3200.0f, 1500.0f));
}
