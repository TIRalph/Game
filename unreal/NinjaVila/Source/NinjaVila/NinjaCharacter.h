#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "NinjaCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;
class AKunaiProjectile;

/**
 * Ninja em terceira pessoa.
 * Corre, corrida ninja (Shift), pulo duplo com mortal, escalada de parede com chakra,
 * pulo de parede, investida (Q) e arremesso de kunai (botão esquerdo).
 * O corpo é feito de formas básicas da engine, então funciona sem nenhum asset importado.
 */
UCLASS()
class NINJAVILA_API ANinjaCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ANinjaCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Landed(const FHitResult& Hit) override;
	virtual void OnJumped_Implementation() override;

	float GetChakra() const { return Chakra; }
	float GetMaxChakra() const { return MaxChakra; }
	float GetDashReadyRatio() const { return DashCooldown > 0.f ? 1.f - DashCooldownLeft / DashCooldown : 1.f; }
	int32 GetTargetHits() const { return TargetHits; }
	bool IsClimbing() const { return bClimbing; }
	bool IsSprinting() const { return bSprinting; }
	bool ShouldShowHelp() const { return bShowHelp; }
	void RegisterTargetHit() { ++TargetHits; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ninja|Movimento")
	float WalkSpeed = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ninja|Movimento")
	float SprintSpeed = 1300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ninja|Chakra")
	float MaxChakra = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ninja|Chakra")
	float ChakraRegen = 14.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ninja|Escalada")
	float ClimbSpeed = 650.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ninja|Escalada")
	float ClimbChakraPerSecond = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ninja|Investida")
	float DashStrength = 2400.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ninja|Investida")
	float DashCost = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ninja|Investida")
	float DashCooldown = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ninja|Kunai")
	float KunaiCooldown = 0.22f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ninja|Kunai")
	TSubclassOf<AKunaiProjectile> KunaiClass;

protected:
	virtual void BeginPlay() override;

private:
	// Câmera
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	// Esqueleto procedural (pivôs que animamos no Tick)
	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<USceneComponent> BodyRoot;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<USceneComponent> UpperBody;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<USceneComponent> LegPivotL;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<USceneComponent> LegPivotR;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<USceneComponent> ArmPivotL;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<USceneComponent> ArmPivotR;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<USceneComponent> ScarfPivot;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> BaseMaterial;

	// Input criado por código (não precisa de assets)
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> MappingContext;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SprintAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> DashAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> KunaiAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> HelpAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ResetAction;

	// Partes coloridas do corpo (cor aplicada em OnConstruction)
	TArray<TPair<UStaticMeshComponent*, FLinearColor>> ColoredParts;

	USceneComponent* MakePivot(const TCHAR* Name, USceneComponent* Parent, const FVector& Location);
	UStaticMeshComponent* MakePart(const TCHAR* Name, USceneComponent* Parent, UStaticMesh* PartMesh,
		const FVector& Location, const FVector& SizeCm, const FLinearColor& Color,
		const FRotator& Rotation = FRotator::ZeroRotator);
	void ApplyColors();
	void CreateInputAssets();

	// Handlers de input
	void OnMove(const FInputActionValue& Value);
	void OnMoveStop(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	void OnJumpPressed();
	void OnJumpReleased();
	void OnSprintStart();
	void OnSprintStop();
	void OnDash();
	void OnKunai();
	void OnToggleHelp();
	void ResetToStart();

	void UpdateClimb(float Dt);
	void UpdatePose(float Dt);
	void WallJump();

	// Estado
	FVector WishDir = FVector::ZeroVector;
	FVector WallNormal = FVector::ZeroVector;
	FVector StartLocation = FVector::ZeroVector;
	FRotator StartRotation = FRotator::ZeroRotator;

	float Chakra = 100.f;
	float DashCooldownLeft = 0.f;
	float DashTimeLeft = 0.f;
	float KunaiCooldownLeft = 0.f;
	float ThrowAnimLeft = 0.f;
	float FlipTimeLeft = 0.f;
	float FlipDuration = 0.45f;
	float ClimbRegrabBlock = 0.f;
	float WalkPhase = 0.f;
	float ClimbPhase = 0.f;

	float CurLegL = 0.f;
	float CurLegR = 0.f;
	float CurArmL = 0.f;
	float CurArmR = 0.f;
	float CurUpper = 0.f;
	float CurScarf = -15.f;

	int32 TargetHits = 0;
	bool bSprinting = false;
	bool bClimbing = false;
	bool bShowHelp = true;
};
