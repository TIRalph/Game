#include "VillageGenerator.h"
#include "TrainingDummy.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

// ---------------------------------------------------------------------------
// Paleta (valores sRGB)
// ---------------------------------------------------------------------------
namespace VillagePalette
{
	FLinearColor C(uint8 R, uint8 G, uint8 B) { return FLinearColor(FColor(R, G, B, 255)); }

	FLinearColor Grass() { return C(86, 128, 58); }
	FLinearColor VillageGround() { return C(120, 128, 80); }
	FLinearColor Road() { return C(176, 150, 108); }
	FLinearColor Dirt() { return C(140, 112, 80); }
	FLinearColor Stone() { return C(140, 136, 128); }
	FLinearColor StoneDark() { return C(98, 96, 92); }
	FLinearColor WallStone() { return C(168, 156, 132); }
	FLinearColor Wood() { return C(110, 74, 46); }
	FLinearColor DarkWood() { return C(60, 40, 28); }
	FLinearColor Glass() { return C(36, 44, 58); }
	FLinearColor RoofDark() { return C(44, 48, 60); }
	FLinearColor Lacquer() { return C(150, 40, 32); }
	FLinearColor PagodaWall() { return C(170, 52, 40); }
	FLinearColor Gold() { return C(210, 170, 70); }
	FLinearColor Trunk() { return C(88, 62, 42); }
	FLinearColor Water() { return C(40, 96, 130); }
	FLinearColor Rock() { return C(110, 106, 100); }
	FLinearColor Rock2() { return C(92, 90, 86); }
	FLinearColor Hill() { return C(64, 98, 50); }
	FLinearColor LanternLight() { return C(240, 200, 120); }

	FLinearColor Leaves(FRandomStream& Rng)
	{
		switch (Rng.RandRange(0, 2))
		{
		case 0: return C(52, 98, 44);
		case 1: return C(70, 118, 50);
		default: return C(40, 80, 48);
		}
	}

	FLinearColor HouseWall(FRandomStream& Rng)
	{
		switch (Rng.RandRange(0, 4))
		{
		case 0: return C(222, 206, 170);
		case 1: return C(232, 228, 216);
		case 2: return C(205, 170, 120);
		case 3: return C(170, 182, 190);
		default: return C(190, 120, 90);
		}
	}

	FLinearColor HouseRoof(FRandomStream& Rng)
	{
		switch (Rng.RandRange(0, 4))
		{
		case 0: return C(150, 46, 36);
		case 1: return C(40, 104, 104);
		case 2: return C(54, 64, 86);
		case 3: return C(160, 84, 40);
		default: return C(84, 100, 56);
		}
	}
}

namespace
{
	// Layout (cm). X = norte, Y = leste.
	constexpr double WallRadius = 7000.0;
	constexpr double VillagePi = 3.14159265358979323846;
	constexpr double Sqrt2 = 1.41421356237309504880;
	constexpr double InvSqrt2 = 0.70710678118654752440;
	const FVector2D PagodaCenter(3000.0, 0.0);
	const FVector2D TrainingCenter(1500.0, 4300.0);
	const FVector2D TrainingHalfSize(1700.0, 1400.0);
	const FVector PlayerSpawnLocal(-8300.0, 0.0, 110.0);

	const FVector2D DummySpots[] = {
		FVector2D(400.0, 3600.0), FVector2D(1000.0, 3600.0), FVector2D(1600.0, 3600.0),
		FVector2D(400.0, 4400.0), FVector2D(1000.0, 4400.0), FVector2D(1600.0, 4400.0),
	};

	double AngleDeg(const FVector2D& P)
	{
		return FMath::RadiansToDegrees(FMath::Atan2(P.Y, P.X));
	}

	FVector2D Polar(double Radius, double Degrees)
	{
		const double Rad = FMath::DegreesToRadians(Degrees);
		return FVector2D(Radius * FMath::Cos(Rad), Radius * FMath::Sin(Rad));
	}
}

using namespace VillagePalette;

AVillageGenerator::AVillageGenerator()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SceneRoot->SetMobility(EComponentMobility::Static);
	RootComponent = SceneRoot;

	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(SceneRoot);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetRelativeRotation(FRotator(-38.f, 35.f, 0.f));
	Sun->bAtmosphereSunLight = true;
	Sun->Intensity = 8.f;

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(SceneRoot);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->bRealTimeCapture = true;

	Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"));
	Atmosphere->SetupAttachment(SceneRoot);

	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	Fog->SetupAttachment(SceneRoot);
	Fog->SetMobility(EComponentMobility::Movable);
	Fog->SetFogDensity(0.012f);
	Fog->SetFogHeightFalloff(0.15f);
}

FTransform AVillageGenerator::GetPlayerSpawnTransform() const
{
	return FTransform(FRotator::ZeroRotator, PlayerSpawnLocal) * GetActorTransform();
}

void AVillageGenerator::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyLightingToggle();

	const UWorld* World = GetWorld();
	const bool bGameWorld = World && World->IsGameWorld();
	if (!bGameWorld && !bBuildInEditor)
	{
		ClearGenerated();
		return;
	}
	Build();
}

void AVillageGenerator::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	if (!bSpawnTrainingDummies || !World)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	for (const FVector2D& Spot : DummySpots)
	{
		const FVector Location = GetActorTransform().TransformPosition(FVector(Spot.X, Spot.Y, 4.0));
		// Bonecos olham para o sul do campo (de onde o jogador chega)
		const FRotator Rotation(0.f, static_cast<float>(GetActorRotation().Yaw) - 90.f, 0.f);
		World->SpawnActor<ATrainingDummy>(ATrainingDummy::StaticClass(), Location, Rotation, Params);
	}
}

void AVillageGenerator::ApplyLightingToggle()
{
	Sun->SetVisibility(bAddSkyAndLight);
	SkyLight->SetVisibility(bAddSkyAndLight);
	Atmosphere->SetVisibility(bAddSkyAndLight);
	Fog->SetVisibility(bAddSkyAndLight);
}

void AVillageGenerator::ClearGenerated()
{
	for (UStaticMeshComponent* Part : GeneratedParts)
	{
		if (IsValid(Part))
		{
			Part->DestroyComponent();
		}
	}
	GeneratedParts.Reset();
	MaterialCache.Reset();
}

void AVillageGenerator::LoadAssets()
{
	if (ShapeMeshes.Num() != 4)
	{
		ShapeMeshes.Reset();
		ShapeMeshes.Add(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		ShapeMeshes.Add(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
		ShapeMeshes.Add(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")));
		ShapeMeshes.Add(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone")));
	}
	if (!ShapeMaterial)
	{
		ShapeMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}
}

void AVillageGenerator::Build()
{
	ClearGenerated();
	LoadAssets();

	Rng.Initialize(Seed);
	Occupied.Reset();
	Roads.Reset();

	BuildGround();
	BuildRoads();
	BuildPlaza();
	BuildPagoda();
	BuildWallAndGate();
	BuildCliff();
	BuildTrainingGround();
	BuildHouses();
	BuildLanterns();
	BuildForest();
	BuildHills();

	UE_LOG(LogTemp, Log, TEXT("NinjaVila: vila gerada com %d pecas (semente %d)."), GeneratedParts.Num(), Seed);
}

// ---------------------------------------------------------------------------
// Peças
// ---------------------------------------------------------------------------

UMaterialInterface* AVillageGenerator::MaterialFor(const FLinearColor& Color)
{
	if (!ShapeMaterial)
	{
		return nullptr;
	}
	const FColor Key = Color.ToFColor(true);
	if (const TObjectPtr<UMaterialInstanceDynamic>* Found = MaterialCache.Find(Key))
	{
		return Found->Get();
	}
	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(ShapeMaterial, this);
	MID->SetVectorParameterValue(TEXT("Color"), Color);
	MaterialCache.Add(Key, MID);
	return MID;
}

UStaticMeshComponent* AVillageGenerator::AddPart(EVillageShape Shape, const FLinearColor& Color, const FVector& Center,
	const FVector& Size, const FRotator& Rotation, const FTransform& Parent, bool bCollide)
{
	const int32 Index = static_cast<int32>(Shape);
	UStaticMesh* ShapeMesh = ShapeMeshes.IsValidIndex(Index) ? ShapeMeshes[Index].Get() : nullptr;
	if (!ShapeMesh)
	{
		return nullptr;
	}

	// As formas básicas da engine medem 100 cm: escala = tamanho / 100
	const FTransform Local(Rotation, Center, Size / 100.0);
	const FTransform Final = Local * Parent;

	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
	Part->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Part->SetMobility(EComponentMobility::Static);
	Part->SetStaticMesh(ShapeMesh);
	Part->SetMaterial(0, MaterialFor(Color));
	if (!bCollide)
	{
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCanEverAffectNavigation(false);
	}
	Part->SetupAttachment(SceneRoot);
	Part->SetRelativeTransform(Final);
	Part->RegisterComponent();
	GeneratedParts.Add(Part);
	return Part;
}

void AVillageGenerator::Occupy(const FVector2D& Point, float Radius)
{
	Occupied.Add(FVector(Point.X, Point.Y, Radius));
}

bool AVillageGenerator::IsOccupied(const FVector2D& Point, float Radius) const
{
	for (const FVector& Circle : Occupied)
	{
		const double Min = Circle.Z + Radius;
		if (FVector2D::DistSquared(Point, FVector2D(Circle.X, Circle.Y)) < Min * Min)
		{
			return true;
		}
	}
	return false;
}

bool AVillageGenerator::IsNearRoad(const FVector2D& Point, float Clearance) const
{
	const FVector P(Point.X, Point.Y, 0.0);
	for (const FVillageRoad& Road : Roads)
	{
		const double Dist = FMath::PointDistToSegment(P, FVector(Road.A.X, Road.A.Y, 0.0), FVector(Road.B.X, Road.B.Y, 0.0));
		if (Dist < Road.Width * 0.5 + Clearance)
		{
			return true;
		}
	}
	return false;
}

bool AVillageGenerator::IsInTrainingGround(const FVector2D& Point, float Margin)
{
	return FMath::Abs(Point.X - TrainingCenter.X) < TrainingHalfSize.X + Margin
		&& FMath::Abs(Point.Y - TrainingCenter.Y) < TrainingHalfSize.Y + Margin;
}

// ---------------------------------------------------------------------------
// Terreno e ruas
// ---------------------------------------------------------------------------

void AVillageGenerator::BuildGround()
{
	// Chão grande (topo em Z = 0)
	AddPart(EVillageShape::Cube, Grass(), FVector(0.0, 0.0, -50.0), FVector(34000.0, 34000.0, 100.0));
	// Terra batida dentro da muralha (topo em Z = 1)
	AddPart(EVillageShape::Cylinder, VillageGround(), FVector(0.0, 0.0, -4.0), FVector(13600.0, 13600.0, 10.0));
}

void AVillageGenerator::AddRoad(const FVector2D& A, const FVector2D& B, float Width)
{
	FVillageRoad Road;
	Road.A = A;
	Road.B = B;
	Road.Width = Width;
	Roads.Add(Road);

	const FVector2D Delta = B - A;
	const FVector2D Mid = (A + B) * 0.5;
	const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X));
	AddPart(EVillageShape::Cube, VillagePalette::Road(), FVector(Mid.X, Mid.Y, 0.5),
		FVector(Delta.Size() + Width, Width, 4.0), FRotator(0.0, Yaw, 0.0));
}

void AVillageGenerator::BuildRoads()
{
	AddRoad(FVector2D(-8600.0, 0.0), FVector2D(-1550.0, 0.0), 900.f);     // rua principal (portão -> praça)
	AddRoad(FVector2D(-2700.0, -6200.0), FVector2D(-2700.0, 6200.0), 700.f); // avenida transversal
	AddRoad(FVector2D(1550.0, 0.0), FVector2D(1900.0, 0.0), 700.f);       // praça -> pagode
	AddRoad(FVector2D(0.0, 1550.0), FVector2D(0.0, 2950.0), 600.f);       // praça -> campo de treino
	AddRoad(FVector2D(0.0, -1550.0), FVector2D(0.0, -6000.0), 600.f);     // praça -> bairro oeste
	AddRoad(FVector2D(-5800.0, -3600.0), FVector2D(-2700.0, -3600.0), 500.f);
	AddRoad(FVector2D(-5800.0, 3600.0), FVector2D(-2700.0, 3600.0), 500.f);
}

// ---------------------------------------------------------------------------
// Praça e pagode
// ---------------------------------------------------------------------------

void AVillageGenerator::BuildPlaza()
{
	AddPart(EVillageShape::Cylinder, Stone(), FVector(0.0, 0.0, 0.0), FVector(3200.0, 3200.0, 8.0));
	AddPart(EVillageShape::Cylinder, StoneDark(), FVector(0.0, 0.0, 1.0), FVector(1300.0, 1300.0, 8.0));
	// Banco circular em volta da árvore sagrada
	AddPart(EVillageShape::Cylinder, Stone(), FVector(0.0, 0.0, 25.0), FVector(700.0, 700.0, 50.0));
	BuildTree(FVector(0.0, 0.0, 50.0), 2.4f);
	Occupy(FVector2D(0.0, 0.0), 1800.f);
}

void AVillageGenerator::BuildPagoda()
{
	// Frente local +X aponta para a praça (yaw 180)
	const FTransform T(FRotator(0.0, 180.0, 0.0), FVector(PagodaCenter.X, PagodaCenter.Y, 0.0));

	AddPart(EVillageShape::Cube, Stone(), FVector(0.0, 0.0, 90.0), FVector(2000.0, 2000.0, 180.0), FRotator::ZeroRotator, T);
	for (int32 Step = 0; Step < 6; ++Step)
	{
		const double H = 180.0 - Step * 30.0;
		AddPart(EVillageShape::Cube, Stone(), FVector(1060.0 + Step * 120.0, 0.0, H * 0.5), FVector(120.0, 700.0, H), FRotator::ZeroRotator, T);
	}

	double Z = 180.0;
	for (int32 Tier = 0; Tier < 5; ++Tier)
	{
		const double S = 1150.0 - Tier * 170.0;
		const double H = 400.0 - Tier * 20.0;
		AddPart(EVillageShape::Cube, PagodaWall(), FVector(0.0, 0.0, Z + H * 0.5), FVector(S, S, H), FRotator::ZeroRotator, T);
		// Varanda (dá para ficar em pé em cada andar)
		AddPart(EVillageShape::Cube, DarkWood(), FVector(0.0, 0.0, Z + H + 15.0), FVector(S + 240.0, S + 240.0, 30.0), FRotator::ZeroRotator, T);
		// Beirais em dois degraus
		AddPart(EVillageShape::Cube, RoofDark(), FVector(0.0, 0.0, Z + H + 55.0), FVector(S + 520.0, S + 520.0, 50.0), FRotator::ZeroRotator, T);
		AddPart(EVillageShape::Cube, RoofDark(), FVector(0.0, 0.0, Z + H + 100.0), FVector(S + 300.0, S + 300.0, 50.0), FRotator::ZeroRotator, T);
		// Pontas douradas nos cantos
		const double Corner = (S + 520.0) * 0.5;
		for (int32 Cx = -1; Cx <= 1; Cx += 2)
		{
			for (int32 Cy = -1; Cy <= 1; Cy += 2)
			{
				AddPart(EVillageShape::Cone, Gold(), FVector(Cx * Corner, Cy * Corner, Z + H + 110.0), FVector(50.0, 50.0, 90.0), FRotator::ZeroRotator, T, false);
			}
		}
		Z += H + 125.0;
	}

	AddPart(EVillageShape::Cube, DarkWood(), FVector(1150.0 * 0.5 + 6.0, 0.0, 180.0 + 160.0), FVector(14.0, 280.0, 320.0), FRotator::ZeroRotator, T, false);

	// Mastro no topo
	AddPart(EVillageShape::Cylinder, Gold(), FVector(0.0, 0.0, Z + 300.0), FVector(50.0, 50.0, 600.0), FRotator::ZeroRotator, T);
	for (int32 Ring = 0; Ring < 3; ++Ring)
	{
		const double D = 170.0 - Ring * 35.0;
		AddPart(EVillageShape::Cylinder, Gold(), FVector(0.0, 0.0, Z + 120.0 + Ring * 130.0), FVector(D, D, 24.0), FRotator::ZeroRotator, T, false);
	}
	AddPart(EVillageShape::Sphere, Gold(), FVector(0.0, 0.0, Z + 630.0), FVector(90.0, 90.0, 90.0), FRotator::ZeroRotator, T, false);

	Occupy(PagodaCenter, 1500.f);
}

// ---------------------------------------------------------------------------
// Muralha, portão e paredão
// ---------------------------------------------------------------------------

void AVillageGenerator::BuildWallAndGate()
{
	const int32 Segments = 72;
	const double Height = 1000.0;
	const double Thickness = 260.0;
	const double SegmentLength = 2.0 * VillagePi * WallRadius / Segments * 1.06;

	for (int32 i = 0; i < Segments; ++i)
	{
		const double Theta = i * 360.0 / Segments;
		const double Signed = FRotator::NormalizeAxis(static_cast<float>(Theta));
		if (FMath::Abs(FMath::Abs(Signed) - 180.0) < 7.0)
		{
			continue; // abertura do portão (sul)
		}
		if (FMath::Abs(Signed) < 44.0)
		{
			continue; // o paredão de pedra fecha o norte
		}
		const FVector2D P = Polar(WallRadius, Theta);
		const FRotator Rot(0.0, Theta + 90.0, 0.0);
		AddPart(EVillageShape::Cube, WallStone(), FVector(P.X, P.Y, Height * 0.5), FVector(SegmentLength, Thickness, Height), Rot);
		AddPart(EVillageShape::Cube, RoofDark(), FVector(P.X, P.Y, Height + 25.0), FVector(SegmentLength, Thickness + 80.0, 50.0), Rot);
	}

	// Portão principal
	const double GX = -WallRadius;
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		AddPart(EVillageShape::Cube, Lacquer(), FVector(GX, Side * 1000.0, 750.0), FVector(320.0, 320.0, 1500.0));
		// Portas abertas para dentro
		AddPart(EVillageShape::Cube, Wood(), FVector(GX + 520.0, Side * 880.0, 600.0), FVector(900.0, 60.0, 1200.0));
	}
	AddPart(EVillageShape::Cube, Lacquer(), FVector(GX, 0.0, 1380.0), FVector(360.0, 2500.0, 160.0));
	AddPart(EVillageShape::Cube, Lacquer(), FVector(GX, 0.0, 1150.0), FVector(240.0, 2100.0, 90.0));
	AddPart(EVillageShape::Cube, RoofDark(), FVector(GX, 0.0, 1520.0), FVector(700.0, 2900.0, 120.0));
	AddPart(EVillageShape::Cube, DarkWood(), FVector(GX - 135.0, 0.0, 1265.0), FVector(30.0, 600.0, 140.0), FRotator::ZeroRotator, FTransform::Identity, false);
}

void AVillageGenerator::BuildCliff()
{
	for (int32 Deg = -60; Deg <= 60; Deg += 5)
	{
		for (int32 Layer = 0; Layer < 2; ++Layer)
		{
			const double R = 7400.0 + Layer * 1700.0 + Rng.FRandRange(-300.f, 500.f);
			const double Center = FMath::Cos(FMath::DegreesToRadians(static_cast<double>(Deg)));
			const FVector Size(
				Rng.FRandRange(2200.f, 3600.f),
				Rng.FRandRange(2200.f, 3600.f),
				Rng.FRandRange(3500.f, 6000.f) + Layer * 1800.0 + Center * 1500.0);
			const FVector2D P = Polar(R, Deg + Rng.FRandRange(-2.f, 2.f));
			const FRotator Rot(Rng.FRandRange(-8.f, 8.f), Rng.FRandRange(0.f, 90.f), Rng.FRandRange(-8.f, 8.f));
			AddPart(EVillageShape::Cube, Rng.FRand() < 0.5f ? Rock() : Rock2(), FVector(P.X, P.Y, Size.Z * 0.35), Size, Rot);
		}
	}
}

// ---------------------------------------------------------------------------
// Campo de treino
// ---------------------------------------------------------------------------

void AVillageGenerator::BuildTrainingGround()
{
	const double X0 = TrainingCenter.X - TrainingHalfSize.X;
	const double X1 = TrainingCenter.X + TrainingHalfSize.X;
	const double Y0 = TrainingCenter.Y - TrainingHalfSize.Y;
	const double Y1 = TrainingCenter.Y + TrainingHalfSize.Y;
	const double GateMin = -250.0;
	const double GateMax = 450.0;

	AddPart(EVillageShape::Cube, Dirt(), FVector(TrainingCenter.X, TrainingCenter.Y, 1.5), FVector(X1 - X0, Y1 - Y0, 5.0));

	// Cerca
	const double Spacing = 320.0;
	for (double X = X0; X <= X1 + 1.0; X += Spacing)
	{
		AddPart(EVillageShape::Cube, Wood(), FVector(X, Y1, 90.0), FVector(24.0, 24.0, 180.0));
		if (X < GateMin || X > GateMax)
		{
			AddPart(EVillageShape::Cube, Wood(), FVector(X, Y0, 90.0), FVector(24.0, 24.0, 180.0));
		}
	}
	for (double Y = Y0 + Spacing; Y < Y1; Y += Spacing)
	{
		AddPart(EVillageShape::Cube, Wood(), FVector(X0, Y, 90.0), FVector(24.0, 24.0, 180.0));
		AddPart(EVillageShape::Cube, Wood(), FVector(X1, Y, 90.0), FVector(24.0, 24.0, 180.0));
	}
	const double RailHeights[] = { 70.0, 145.0 };
	for (double RailZ : RailHeights)
	{
		AddPart(EVillageShape::Cube, Wood(), FVector(TrainingCenter.X, Y1, RailZ), FVector(X1 - X0, 12.0, 16.0));
		AddPart(EVillageShape::Cube, Wood(), FVector((GateMax + X1) * 0.5, Y0, RailZ), FVector(X1 - GateMax, 12.0, 16.0));
		AddPart(EVillageShape::Cube, Wood(), FVector((X0 + GateMin) * 0.5, Y0, RailZ), FVector(GateMin - X0, 12.0, 16.0));
		AddPart(EVillageShape::Cube, Wood(), FVector(X0, TrainingCenter.Y, RailZ), FVector(12.0, Y1 - Y0, 16.0));
		AddPart(EVillageShape::Cube, Wood(), FVector(X1, TrainingCenter.Y, RailZ), FVector(12.0, Y1 - Y0, 16.0));
	}

	// Três troncos de treino
	for (int32 i = 0; i < 3; ++i)
	{
		AddPart(EVillageShape::Cylinder, Wood(), FVector(2800.0, 3350.0 + i * 260.0, 100.0), FVector(44.0, 44.0, 200.0));
	}

	// Lago (tem colisão: dá para andar sobre a água, como bom ninja)
	const FVector2D Pond(2450.0, 4950.0);
	AddPart(EVillageShape::Cylinder, Water(), FVector(Pond.X, Pond.Y, 1.0), FVector(1300.0, 900.0, 10.0));
	for (int32 i = 0; i < 12; ++i)
	{
		const double A = i * 30.0;
		const FVector2D P = Pond + FVector2D(FMath::Cos(FMath::DegreesToRadians(A)) * 680.0, FMath::Sin(FMath::DegreesToRadians(A)) * 480.0);
		const double S = Rng.FRandRange(70.f, 130.f);
		AddPart(EVillageShape::Sphere, Stone(), FVector(P.X, P.Y, 10.0), FVector(S, S, S * 0.6));
	}
}

// ---------------------------------------------------------------------------
// Casas
// ---------------------------------------------------------------------------

void AVillageGenerator::BuildHouses()
{
	for (double GX = -6300.0; GX <= 5000.0; GX += 1400.0)
	{
		for (double GY = -6300.0; GY <= 6300.0; GY += 1400.0)
		{
			const FVector2D P(GX + Rng.FRandRange(-120.f, 120.f), GY + Rng.FRandRange(-120.f, 120.f));
			const float Roll = Rng.FRand();
			const int32 Facing = Rng.RandRange(0, 3);

			if (P.Size() > 6000.0 || P.Size() < 2300.0)
			{
				continue;
			}
			if (FVector2D::Distance(P, PagodaCenter) < 1900.0)
			{
				continue;
			}
			if (P.X > 4200.0 && FMath::Abs(AngleDeg(P)) < 60.0)
			{
				continue; // pé do paredão
			}
			if (IsInTrainingGround(P, 700.f) || IsNearRoad(P, 560.f) || IsOccupied(P, 650.f))
			{
				continue;
			}

			if (Roll < 0.12f)
			{
				BuildTree(FVector(P.X, P.Y, 1.0), Rng.FRandRange(0.9f, 1.3f));
				Occupy(P, 300.f);
				continue;
			}
			BuildHouse(P, Facing * 90.f);
			Occupy(P, 650.f);
		}
	}
}

void AVillageGenerator::BuildHouse(const FVector2D& Position, float YawDegrees)
{
	const double W = Rng.FRandRange(700.f, 1000.f); // ao longo da cumeeira (X local)
	const double D = Rng.FRandRange(500.f, 700.f);
	const float FloorRoll = Rng.FRand();
	const int32 Floors = FloorRoll < 0.35f ? 1 : (FloorRoll < 0.8f ? 2 : 3);
	const double FH = 380.0;
	const double H = Floors * FH;
	const FLinearColor WallColor = HouseWall(Rng);
	const FLinearColor RoofColor = HouseRoof(Rng);
	const bool bGable = Rng.FRand() < 0.62f;
	const bool bShed = Rng.FRand() < 0.35f;

	const FTransform T(FRotator(0.0, YawDegrees, 0.0), FVector(Position.X, Position.Y, 0.0));
	const FRotator Zero = FRotator::ZeroRotator;

	AddPart(EVillageShape::Cube, Stone(), FVector(0.0, 0.0, 20.0), FVector(W + 60.0, D + 60.0, 40.0), Zero, T);
	AddPart(EVillageShape::Cube, WallColor, FVector(0.0, 0.0, H * 0.5), FVector(W, D, H), Zero, T);

	// Beirais entre andares (servem de apoio para pular)
	for (int32 Floor = 1; Floor < Floors; ++Floor)
	{
		AddPart(EVillageShape::Cube, Wood(), FVector(0.0, 0.0, Floor * FH), FVector(W + 50.0, D + 50.0, 28.0), Zero, T);
	}

	// Pilares de canto
	for (int32 Sx = -1; Sx <= 1; Sx += 2)
	{
		for (int32 Sy = -1; Sy <= 1; Sy += 2)
		{
			AddPart(EVillageShape::Cube, Wood(), FVector(Sx * W * 0.5, Sy * D * 0.5, H * 0.5), FVector(36.0, 36.0, H), Zero, T, false);
		}
	}

	// Porta e toldo na face +Y
	AddPart(EVillageShape::Cube, DarkWood(), FVector(0.0, D * 0.5 + 6.0, 125.0), FVector(180.0, 14.0, 250.0), Zero, T, false);
	AddPart(EVillageShape::Cube, RoofColor, FVector(0.0, D * 0.5 + 70.0, 285.0), FVector(300.0, 140.0, 14.0), FRotator(0.0, 0.0, 15.0), T);

	// Janelas
	for (int32 Floor = 0; Floor < Floors; ++Floor)
	{
		const double Z = Floor * FH + 210.0;
		for (int32 Sy = -1; Sy <= 1; Sy += 2)
		{
			for (int32 Sx = -1; Sx <= 1; Sx += 2)
			{
				if (Floor == 0 && Sy > 0 && FMath::Abs(Sx * W * 0.3) < 200.0)
				{
					continue;
				}
				AddPart(EVillageShape::Cube, Glass(), FVector(Sx * W * 0.3, Sy * (D * 0.5 + 4.0), Z), FVector(150.0, 10.0, 110.0), Zero, T, false);
			}
		}
	}

	if (bGable)
	{
		// Sótão: prisma a 45 graus (metade de baixo fica dentro da casa) + duas águas de telhado
		const double Q = D / Sqrt2;
		AddPart(EVillageShape::Cube, WallColor, FVector(0.0, 0.0, H), FVector(W, Q, Q), FRotator(0.0, 0.0, 45.0), T);

		const double Overhang = 70.0;
		const double SlopeLength = (D * 0.5 + Overhang) * Sqrt2;
		const FVector Ridge(0.0, 0.0, H + D * 0.5);
		for (int32 S = -1; S <= 1; S += 2)
		{
			const FVector Down(0.0, S * InvSqrt2, -InvSqrt2);
			const FVector Normal(0.0, S * InvSqrt2, InvSqrt2);
			const FVector Center = Ridge + Down * (SlopeLength * 0.5) + Normal * 15.0;
			AddPart(EVillageShape::Cube, RoofColor, Center, FVector(W + 140.0, SlopeLength, 30.0), FRotator(0.0, 0.0, S * 45.0), T);
		}
		AddPart(EVillageShape::Cube, RoofDark(), FVector(0.0, 0.0, H + D * 0.5 + 22.0), FVector(W + 160.0, 50.0, 50.0), FRotator(0.0, 0.0, 45.0), T);
	}
	else
	{
		// Telhado plano com mureta (bom para correr pelos telhados)
		AddPart(EVillageShape::Cube, RoofColor, FVector(0.0, 0.0, H + 15.0), FVector(W + 40.0, D + 40.0, 30.0), Zero, T);
		AddPart(EVillageShape::Cube, WallColor, FVector(W * 0.5 + 5.0, 0.0, H + 55.0), FVector(30.0, D + 40.0, 50.0), Zero, T);
		AddPart(EVillageShape::Cube, WallColor, FVector(-W * 0.5 - 5.0, 0.0, H + 55.0), FVector(30.0, D + 40.0, 50.0), Zero, T);
		AddPart(EVillageShape::Cube, WallColor, FVector(0.0, D * 0.5 + 5.0, H + 55.0), FVector(W + 40.0, 30.0, 50.0), Zero, T);
		AddPart(EVillageShape::Cube, WallColor, FVector(0.0, -D * 0.5 - 5.0, H + 55.0), FVector(W + 40.0, 30.0, 50.0), Zero, T);
		if (bShed)
		{
			AddPart(EVillageShape::Cube, WallColor, FVector(W * 0.2, 0.0, H + 145.0), FVector(220.0, 220.0, 230.0), Zero, T);
			AddPart(EVillageShape::Cube, RoofColor, FVector(W * 0.2, 0.0, H + 270.0), FVector(280.0, 280.0, 24.0), Zero, T);
		}
	}
}

// ---------------------------------------------------------------------------
// Lanternas, árvores, floresta, colinas
// ---------------------------------------------------------------------------

void AVillageGenerator::BuildLantern(const FVector& Base)
{
	AddPart(EVillageShape::Cube, Stone(), Base + FVector(0.0, 0.0, 30.0), FVector(70.0, 70.0, 60.0));
	AddPart(EVillageShape::Cylinder, Stone(), Base + FVector(0.0, 0.0, 120.0), FVector(30.0, 30.0, 120.0));
	AddPart(EVillageShape::Cube, LanternLight(), Base + FVector(0.0, 0.0, 210.0), FVector(64.0, 64.0, 60.0));
	AddPart(EVillageShape::Cube, StoneDark(), Base + FVector(0.0, 0.0, 252.0), FVector(100.0, 100.0, 24.0));
	AddPart(EVillageShape::Cone, StoneDark(), Base + FVector(0.0, 0.0, 285.0), FVector(90.0, 90.0, 50.0), FRotator::ZeroRotator, FTransform::Identity, false);
}

void AVillageGenerator::BuildLanterns()
{
	for (double X = -6600.0; X <= -1900.0; X += 950.0)
	{
		BuildLantern(FVector(X, 560.0, 1.0));
		BuildLantern(FVector(X, -560.0, 1.0));
	}
	for (int32 i = 0; i < 4; ++i)
	{
		const FVector2D P = Polar(1450.0, 45.0 + i * 90.0);
		BuildLantern(FVector(P.X, P.Y, 4.0));
	}
}

void AVillageGenerator::BuildTree(const FVector& Base, float Scale)
{
	const double S = Scale;
	AddPart(EVillageShape::Cylinder, Trunk(), Base + FVector(0.0, 0.0, 260.0 * S), FVector(45.0, 45.0, 520.0) * S);
	AddPart(EVillageShape::Sphere, Leaves(Rng), Base + FVector(0.0, 0.0, 560.0 * S), FVector(420.0, 420.0, 300.0) * S);
	AddPart(EVillageShape::Sphere, Leaves(Rng), Base + FVector(60.0, -40.0, 720.0) * S, FVector(300.0, 300.0, 230.0) * S);
}

void AVillageGenerator::BuildForest()
{
	int32 Placed = 0;
	int32 Tries = 0;
	while (Placed < ForestTrees && Tries < ForestTrees * 12)
	{
		++Tries;
		const double R = Rng.FRandRange(7900.f, 14500.f);
		const double A = Rng.FRandRange(0.f, 360.f);
		const float Scale = Rng.FRandRange(0.9f, 1.7f);
		const FVector2D P = Polar(R, A);

		if (FMath::Abs(AngleDeg(P)) < 62.0 && R < 11500.0)
		{
			continue; // paredão
		}
		if (P.X < -WallRadius && FMath::Abs(P.Y) < 900.0)
		{
			continue; // estrada de chegada
		}
		if (IsOccupied(P, 300.f))
		{
			continue;
		}
		BuildTree(FVector(P.X, P.Y, 0.0), Scale);
		Occupy(P, 280.f);
		++Placed;
	}
}

void AVillageGenerator::BuildHills()
{
	for (int32 i = 0; i < 20; ++i)
	{
		const FVector2D P = Polar(Rng.FRandRange(15500.f, 17500.f), i * 18.0 + Rng.FRandRange(-5.f, 5.f));
		const FVector Size(Rng.FRandRange(7000.f, 11000.f), Rng.FRandRange(7000.f, 11000.f), Rng.FRandRange(3500.f, 6000.f));
		AddPart(EVillageShape::Sphere, Hill(), FVector(P.X, P.Y, -600.0), Size, FRotator(0.0, Rng.FRandRange(0.f, 180.f), 0.0));
	}
}
