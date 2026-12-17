#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "NinjaCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UInputAction;
class UInputMappingContext;

/**
 * Ninja em terceira pessoa: corrida, pulo duplo, dash (no chão e no ar)
 * e corrida vertical em paredes segurando Sprint + frente.
 * Os controles são criados em código, então não precisa de nenhum asset de input.
 */
UCLASS()
class NINJABASE_API ANinjaCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ANinjaCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void PawnClientRestart() override;

protected:
	virtual void BeginPlay() override;
	virtual void Landed(const FHitResult& Hit) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ninja|Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ninja|Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	/** Corpo provisório (cilindro) usado enquanto não há modelo de personagem. */
	UPROPERTY(VisibleAnywhere, Category = "Ninja|Visual")
	TObjectPtr<UStaticMeshComponent> PlaceholderBody;

	UPROPERTY(VisibleAnywhere, Category = "Ninja|Visual")
	TObjectPtr<UStaticMeshComponent> PlaceholderFacing;

	/** Modelo e animação tentados no BeginPlay (os do pacote Third Person da Epic). */
	UPROPERTY(EditAnywhere, Category = "Ninja|Visual")
	FSoftObjectPath CharacterMeshPath = FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));

	UPROPERTY(EditAnywhere, Category = "Ninja|Visual")
	FSoftClassPath CharacterAnimClassPath = FSoftClassPath(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C"));

	UPROPERTY(EditAnywhere, Category = "Ninja|Movement")
	float WalkSpeed = 500.f;

	UPROPERTY(EditAnywhere, Category = "Ninja|Movement")
	float SprintSpeed = 1100.f;

	UPROPERTY(EditAnywhere, Category = "Ninja|Movement")
	float DashStrength = 1800.f;

	UPROPERTY(EditAnywhere, Category = "Ninja|Movement")
	float DashCooldown = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Ninja|Movement")
	float WallRunUpSpeed = 750.f;

	/** Quanto tempo dá para subir uma parede antes de precisar tocar o chão de novo. */
	UPROPERTY(EditAnywhere, Category = "Ninja|Movement")
	float MaxWallRunTime = 1.2f;

	UPROPERTY(EditAnywhere, Category = "Ninja|Camera")
	float GamepadLookRate = 160.f;

private:
	void EnsureInputCreated();
	void AddMappingContext();

	void Move(const FInputActionValue& Value);
	void StopMove(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void LookStick(const FInputActionValue& Value);
	void StartSprint(const FInputActionValue& Value);
	void StopSprint(const FInputActionValue& Value);
	void Dash(const FInputActionValue& Value);

	bool UpdateWallRun(float DeltaSeconds);

	UPROPERTY() TObjectPtr<UInputMappingContext> MappingContext;
	UPROPERTY() TObjectPtr<UInputAction> MoveAction;
	UPROPERTY() TObjectPtr<UInputAction> LookAction;
	UPROPERTY() TObjectPtr<UInputAction> LookStickAction;
	UPROPERTY() TObjectPtr<UInputAction> JumpAction;
	UPROPERTY() TObjectPtr<UInputAction> SprintAction;
	UPROPERTY() TObjectPtr<UInputAction> DashAction;

	FVector2D LastMoveInput = FVector2D::ZeroVector;
	bool bSprinting = false;
	bool bAirDashAvailable = true;
	bool bWallRunning = false;
	float LastDashTime = -100.f;
	float WallRunTime = 0.f;
};
