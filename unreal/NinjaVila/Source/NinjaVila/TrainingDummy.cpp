#include "TrainingDummy.h"
#include "NinjaCharacter.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	FLinearColor DummyWood() { return FLinearColor(FColor(150, 108, 66)); }
	FLinearColor DummyStraw() { return FLinearColor(FColor(196, 164, 92)); }
	FLinearColor DummyHit() { return FLinearColor(FColor(220, 60, 40)); }
}

ATrainingDummy::ATrainingDummy()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	BaseMaterial = MaterialFinder.Object;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	Post = MakeDummyPart(TEXT("Post"), SceneRoot, CylinderFinder.Object, FVector(0.f, 0.f, 80.f), FVector(24.f, 24.f, 160.f));

	Pivot = CreateDefaultSubobject<USceneComponent>(TEXT("Pivot"));
	Pivot->SetupAttachment(SceneRoot);
	Pivot->SetRelativeLocation(FVector(0.f, 0.f, 40.f));

	Body = MakeDummyPart(TEXT("Body"), Pivot, CylinderFinder.Object, FVector(0.f, 0.f, 90.f), FVector(70.f, 70.f, 110.f));
	Head = MakeDummyPart(TEXT("Head"), Pivot, SphereFinder.Object, FVector(0.f, 0.f, 172.f), FVector(52.f, 52.f, 52.f));
	Arms = MakeDummyPart(TEXT("Arms"), Pivot, CubeFinder.Object, FVector(0.f, 0.f, 115.f), FVector(20.f, 160.f, 20.f));
	TargetOuter = MakeDummyPart(TEXT("TargetOuter"), Pivot, CylinderFinder.Object, FVector(36.f, 0.f, 90.f), FVector(60.f, 60.f, 4.f), FRotator(90.f, 0.f, 0.f));
	TargetInner = MakeDummyPart(TEXT("TargetInner"), Pivot, CylinderFinder.Object, FVector(38.5f, 0.f, 90.f), FVector(26.f, 26.f, 4.f), FRotator(90.f, 0.f, 0.f));
}

UStaticMeshComponent* ATrainingDummy::MakeDummyPart(const TCHAR* Name, USceneComponent* Parent, UStaticMesh* PartMesh,
	const FVector& Location, const FVector& SizeCm, const FRotator& Rotation)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(FName(Name));
	Part->SetupAttachment(Parent);
	Part->SetStaticMesh(PartMesh);
	Part->SetRelativeLocation(Location);
	Part->SetRelativeRotation(Rotation);
	Part->SetRelativeScale3D(SizeCm / 100.f);
	Part->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	return Part;
}

void ATrainingDummy::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (!BaseMaterial)
	{
		return;
	}

	auto MakeColor = [this](const FLinearColor& Color)
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		return MID;
	};

	UMaterialInstanceDynamic* Wood = MakeColor(DummyWood());
	BodyMaterial = MakeColor(DummyStraw());
	Post->SetMaterial(0, Wood);
	Arms->SetMaterial(0, Wood);
	Head->SetMaterial(0, MakeColor(DummyStraw()));
	Body->SetMaterial(0, BodyMaterial);
	TargetOuter->SetMaterial(0, MakeColor(FLinearColor(FColor(235, 230, 220))));
	TargetInner->SetMaterial(0, MakeColor(FLinearColor(FColor(190, 30, 30))));
}

void ATrainingDummy::ReceiveKunai(const FVector& Direction, APawn* Thrower)
{
	++HitCount;
	Flash = 1.f;

	// Eixo horizontal perpendicular ao golpe: o boneco tomba na direção da kunai
	const FVector Flat = Direction.GetSafeNormal2D();
	const FVector AxisWorld = FVector::CrossProduct(FVector::UpVector, Flat).GetSafeNormal();
	if (!AxisWorld.IsNearlyZero())
	{
		WobbleAxisLocal = GetActorTransform().InverseTransformVectorNoScale(AxisWorld);
		WobbleVelocity += 6.f;
	}

	if (ANinjaCharacter* Ninja = Cast<ANinjaCharacter>(Thrower))
	{
		Ninja->RegisterTargetHit();
	}
}

void ATrainingDummy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);

	// Mola amortecida
	const float Stiffness = 60.f;
	const float Damping = 4.f;
	WobbleVelocity += (-Stiffness * WobbleAngle - Damping * WobbleVelocity) * Dt;
	WobbleAngle = FMath::Clamp(WobbleAngle + WobbleVelocity * Dt, -0.6f, 0.6f);
	Pivot->SetRelativeRotation(FQuat(WobbleAxisLocal, WobbleAngle));

	if (Flash > 0.f)
	{
		Flash = FMath::Max(0.f, Flash - Dt * 3.f);
		if (BodyMaterial)
		{
			BodyMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor::LerpUsingHSV(DummyStraw(), DummyHit(), Flash));
		}
	}
}
