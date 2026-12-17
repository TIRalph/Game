#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KunaiProjectile.generated.h"

class USphereComponent;
class UProjectileMovementComponent;
class UStaticMeshComponent;
class UMaterialInterface;

/** Kunai arremessada pelo ninja. Crava onde bate e avisa bonecos de treino. */
UCLASS()
class NINJAVILA_API AKunaiProjectile : public AActor
{
	GENERATED_BODY()

public:
	AKunaiProjectile();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnProjectileStopped(const FHitResult& ImpactResult);

private:
	UPROPERTY(VisibleAnywhere, Category = "Kunai")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Kunai")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	UPROPERTY(VisibleAnywhere, Category = "Kunai")
	TObjectPtr<UStaticMeshComponent> Blade;

	UPROPERTY(VisibleAnywhere, Category = "Kunai")
	TObjectPtr<UStaticMeshComponent> Grip;

	UPROPERTY(VisibleAnywhere, Category = "Kunai")
	TObjectPtr<UStaticMeshComponent> Ring;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> BaseMaterial;
};
