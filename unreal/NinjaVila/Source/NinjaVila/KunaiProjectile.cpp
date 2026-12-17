#include "KunaiProjectile.h"
#include "NinjaCharacter.h"
#include "TrainingDummy.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	UStaticMeshComponent* MakeKunaiPart(AKunaiProjectile* Owner, USceneComponent* Parent, const TCHAR* Name,
		UStaticMesh* PartMesh, const FVector& Location, const FVector& SizeCm, const FRotator& Rotation)
	{
		UStaticMeshComponent* Part = Owner->CreateDefaultSubobject<UStaticMeshComponent>(FName(Name));
		Part->SetupAttachment(Parent);
		Part->SetStaticMesh(PartMesh);
		Part->SetRelativeLocation(Location);
		Part->SetRelativeRotation(Rotation);
		Part->SetRelativeScale3D(SizeCm / 100.f);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetGenerateOverlapEvents(false);
		return Part;
	}
}

AKunaiProjectile::AKunaiProjectile()
{
	PrimaryActorTick.bCanEverTick = false;
	InitialLifeSpan = 8.f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeFinder(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	BaseMaterial = MaterialFinder.Object;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(6.f);
	Collision->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	Collision->SetGenerateOverlapEvents(false);
	Collision->CanCharacterStepUpOn = ECB_No;
	RootComponent = Collision;

	// O cone da engine aponta para +Z; pitch -90 faz ele apontar para frente (+X)
	Blade = MakeKunaiPart(this, Collision, TEXT("Blade"), ConeFinder.Object, FVector(10.f, 0.f, 0.f), FVector(7.f, 3.f, 30.f), FRotator(-90.f, 0.f, 0.f));
	Grip = MakeKunaiPart(this, Collision, TEXT("Grip"), CylinderFinder.Object, FVector(-12.f, 0.f, 0.f), FVector(3.f, 3.f, 16.f), FRotator(-90.f, 0.f, 0.f));
	Ring = MakeKunaiPart(this, Collision, TEXT("Ring"), SphereFinder.Object, FVector(-22.f, 0.f, 0.f), FVector(6.f, 2.f, 6.f), FRotator::ZeroRotator);

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->UpdatedComponent = Collision;
	ProjectileMovement->InitialSpeed = 3500.f;
	ProjectileMovement->MaxSpeed = 3500.f;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bShouldBounce = false;
	ProjectileMovement->ProjectileGravityScale = 0.25f;
}

void AKunaiProjectile::BeginPlay()
{
	Super::BeginPlay();

	if (BaseMaterial)
	{
		UMaterialInstanceDynamic* Steel = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		Steel->SetVectorParameterValue(TEXT("Color"), FLinearColor(FColor(170, 176, 186)));
		UMaterialInstanceDynamic* Dark = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		Dark->SetVectorParameterValue(TEXT("Color"), FLinearColor(FColor(28, 26, 30)));
		Blade->SetMaterial(0, Steel);
		Ring->SetMaterial(0, Steel);
		Grip->SetMaterial(0, Dark);
	}

	ProjectileMovement->OnProjectileStop.AddDynamic(this, &AKunaiProjectile::OnProjectileStopped);
}

void AKunaiProjectile::OnProjectileStopped(const FHitResult& ImpactResult)
{
	if (ATrainingDummy* Dummy = Cast<ATrainingDummy>(ImpactResult.GetActor()))
	{
		Dummy->ReceiveKunai(GetActorForwardVector(), GetInstigator());
	}

	Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (UPrimitiveComponent* HitComponent = ImpactResult.GetComponent())
	{
		AttachToComponent(HitComponent, FAttachmentTransformRules::KeepWorldTransform);
	}
	SetLifeSpan(10.f);
}
