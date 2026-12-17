#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TrainingDummy.generated.h"

class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

/** Boneco de treino: balança e pisca quando leva uma kunai. */
UCLASS()
class NINJAVILA_API ATrainingDummy : public AActor
{
	GENERATED_BODY()

public:
	ATrainingDummy();

	virtual void Tick(float DeltaSeconds) override;
	virtual void OnConstruction(const FTransform& Transform) override;

	void ReceiveKunai(const FVector& Direction, APawn* Thrower);
	int32 GetHitCount() const { return HitCount; }

private:
	UPROPERTY(VisibleAnywhere, Category = "Boneco")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Boneco")
	TObjectPtr<UStaticMeshComponent> Post;

	UPROPERTY(VisibleAnywhere, Category = "Boneco")
	TObjectPtr<USceneComponent> Pivot;

	UPROPERTY(VisibleAnywhere, Category = "Boneco")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Boneco")
	TObjectPtr<UStaticMeshComponent> Head;

	UPROPERTY(VisibleAnywhere, Category = "Boneco")
	TObjectPtr<UStaticMeshComponent> Arms;

	UPROPERTY(VisibleAnywhere, Category = "Boneco")
	TObjectPtr<UStaticMeshComponent> TargetOuter;

	UPROPERTY(VisibleAnywhere, Category = "Boneco")
	TObjectPtr<UStaticMeshComponent> TargetInner;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> BaseMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BodyMaterial;

	FVector WobbleAxisLocal = FVector::RightVector;
	float WobbleAngle = 0.f;
	float WobbleVelocity = 0.f;
	float Flash = 0.f;
	int32 HitCount = 0;

	UStaticMeshComponent* MakeDummyPart(const TCHAR* Name, USceneComponent* Parent, UStaticMesh* PartMesh,
		const FVector& Location, const FVector& SizeCm, const FRotator& Rotation = FRotator::ZeroRotator);
};
