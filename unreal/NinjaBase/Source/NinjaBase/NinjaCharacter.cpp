#include "NinjaCharacter.h"

#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "UObject/ConstructorHelpers.h"

ANinjaCharacter::ANinjaCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(38.f, 92.f);

	// A câmera gira com o mouse; o corpo vira para onde anda.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.f, 900.f, 0.f);
	Move->MaxWalkSpeed = WalkSpeed;
	Move->JumpZVelocity = 820.f;
	Move->GravityScale = 1.7f;
	Move->AirControl = 0.65f;
	Move->BrakingDecelerationWalking = 2400.f;
	Move->BrakingDecelerationFalling = 1200.f;
	Move->MaxStepHeight = 55.f;
	Move->SetWalkableFloorAngle(50.f);
	JumpMaxCount = 2; // pulo duplo

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 420.f;
	CameraBoom->SocketOffset = FVector(0.f, 45.f, 70.f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 12.f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->SetFieldOfView(85.f);

	// Corpo provisório: cilindro + "nariz" para mostrar a frente.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));

	PlaceholderBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaceholderBody"));
	PlaceholderBody->SetupAttachment(RootComponent);
	PlaceholderBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlaceholderBody->SetRelativeScale3D(FVector(0.7f, 0.7f, 1.8f));
	if (Cylinder.Succeeded()) PlaceholderBody->SetStaticMesh(Cylinder.Object);

	PlaceholderFacing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaceholderFacing"));
	PlaceholderFacing->SetupAttachment(RootComponent);
	PlaceholderFacing->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlaceholderFacing->SetRelativeLocation(FVector(38.f, 0.f, 55.f));
	PlaceholderFacing->SetRelativeScale3D(FVector(0.25f, 0.5f, 0.15f));
	if (Cube.Succeeded()) PlaceholderFacing->SetStaticMesh(Cube.Object);

	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -92.f), FRotator(0.f, -90.f, 0.f));
}

void ANinjaCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Se o pacote Third Person estiver no projeto, usa o manequim animado no lugar do cilindro.
	if (!GetMesh()->GetSkeletalMeshAsset())
	{
		USkeletalMesh* SkMesh = Cast<USkeletalMesh>(CharacterMeshPath.TryLoad());
		UClass* AnimClass = CharacterAnimClassPath.TryLoadClass<UAnimInstance>();
		if (!SkMesh)
		{
			// Caminhos do pacote Third Person no UE 5.1 a 5.3.
			SkMesh = Cast<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple")).TryLoad());
			AnimClass = FSoftClassPath(TEXT("/Game/Characters/Mannequins/Animations/ABP_Quinn.ABP_Quinn_C")).TryLoadClass<UAnimInstance>();
		}
		if (SkMesh)
		{
			GetMesh()->SetSkeletalMesh(SkMesh);
			if (AnimClass) GetMesh()->SetAnimInstanceClass(AnimClass);
		}
	}

	const bool bHasRealModel = GetMesh()->GetSkeletalMeshAsset() != nullptr;
	PlaceholderBody->SetVisibility(!bHasRealModel);
	PlaceholderFacing->SetVisibility(!bHasRealModel);

	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	AddMappingContext();
}

void ANinjaCharacter::EnsureInputCreated()
{
	if (MappingContext) return;

	auto MakeAction = [this](const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(this, Name);
		Action->ValueType = Type;
		return Action;
	};

	MoveAction = MakeAction(TEXT("IA_Move"), EInputActionValueType::Axis2D);
	LookAction = MakeAction(TEXT("IA_Look"), EInputActionValueType::Axis2D);
	LookStickAction = MakeAction(TEXT("IA_LookStick"), EInputActionValueType::Axis2D);
	JumpAction = MakeAction(TEXT("IA_Jump"), EInputActionValueType::Boolean);
	SprintAction = MakeAction(TEXT("IA_Sprint"), EInputActionValueType::Boolean);
	DashAction = MakeAction(TEXT("IA_Dash"), EInputActionValueType::Boolean);

	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Ninja"));

	auto Swizzle = [this]()
	{
		UInputModifierSwizzleAxis* Mod = NewObject<UInputModifierSwizzleAxis>(this);
		Mod->Order = EInputAxisSwizzle::YXZ;
		return Mod;
	};
	auto Negate = [this](bool bX, bool bY)
	{
		UInputModifierNegate* Mod = NewObject<UInputModifierNegate>(this);
		Mod->bX = bX;
		Mod->bY = bY;
		Mod->bZ = false;
		return Mod;
	};

	// WASD -> vetor 2D (X = lado, Y = frente)
	MappingContext->MapKey(MoveAction, EKeys::D);
	MappingContext->MapKey(MoveAction, EKeys::A).Modifiers.Add(Negate(true, true));
	MappingContext->MapKey(MoveAction, EKeys::W).Modifiers.Add(Swizzle());
	{
		FEnhancedActionKeyMapping& S = MappingContext->MapKey(MoveAction, EKeys::S);
		S.Modifiers.Add(Swizzle());
		S.Modifiers.Add(Negate(true, true));
	}
	MappingContext->MapKey(MoveAction, EKeys::Gamepad_Left2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(this));

	MappingContext->MapKey(LookAction, EKeys::Mouse2D).Modifiers.Add(Negate(false, true));
	{
		FEnhancedActionKeyMapping& Stick = MappingContext->MapKey(LookStickAction, EKeys::Gamepad_Right2D);
		Stick.Modifiers.Add(NewObject<UInputModifierDeadZone>(this));
		Stick.Modifiers.Add(Negate(false, true));
	}

	MappingContext->MapKey(JumpAction, EKeys::SpaceBar);
	MappingContext->MapKey(JumpAction, EKeys::Gamepad_FaceButton_Bottom);
	MappingContext->MapKey(SprintAction, EKeys::LeftShift);
	MappingContext->MapKey(SprintAction, EKeys::Gamepad_LeftThumbstick);
	MappingContext->MapKey(DashAction, EKeys::Q);
	MappingContext->MapKey(DashAction, EKeys::Gamepad_FaceButton_Right);
}

void ANinjaCharacter::AddMappingContext()
{
	EnsureInputCreated();
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->RemoveMappingContext(MappingContext);
			Subsystem->AddMappingContext(MappingContext, 0);
		}
	}
}

void ANinjaCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();
	AddMappingContext();
}

void ANinjaCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	EnsureInputCreated();

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		UE_LOG(LogTemp, Error, TEXT("NinjaCharacter: o projeto precisa usar EnhancedInputComponent (veja Config/DefaultInput.ini)."));
		return;
	}

	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ANinjaCharacter::Move);
	Input->BindAction(MoveAction, ETriggerEvent::Completed, this, &ANinjaCharacter::StopMove);
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &ANinjaCharacter::Look);
	Input->BindAction(LookStickAction, ETriggerEvent::Triggered, this, &ANinjaCharacter::LookStick);
	Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
	Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	Input->BindAction(SprintAction, ETriggerEvent::Started, this, &ANinjaCharacter::StartSprint);
	Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &ANinjaCharacter::StopSprint);
	Input->BindAction(DashAction, ETriggerEvent::Started, this, &ANinjaCharacter::Dash);
}

void ANinjaCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Input = Value.Get<FVector2D>();
	LastMoveInput = Input;
	if (!Controller) return;

	const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FRotationMatrix Basis(YawRotation);
	AddMovementInput(Basis.GetUnitAxis(EAxis::X), Input.Y);
	AddMovementInput(Basis.GetUnitAxis(EAxis::Y), Input.X);
}

void ANinjaCharacter::StopMove(const FInputActionValue& Value)
{
	LastMoveInput = FVector2D::ZeroVector;
}

void ANinjaCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Input = Value.Get<FVector2D>();
	AddControllerYawInput(Input.X);
	AddControllerPitchInput(Input.Y);
}

void ANinjaCharacter::LookStick(const FInputActionValue& Value)
{
	const FVector2D Input = Value.Get<FVector2D>();
	const float Dt = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016f;
	AddControllerYawInput(Input.X * GamepadLookRate * Dt);
	AddControllerPitchInput(Input.Y * GamepadLookRate * Dt);
}

void ANinjaCharacter::StartSprint(const FInputActionValue& Value)
{
	bSprinting = true;
	GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
}

void ANinjaCharacter::StopSprint(const FInputActionValue& Value)
{
	bSprinting = false;
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void ANinjaCharacter::Dash(const FInputActionValue& Value)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastDashTime < DashCooldown) return;

	const bool bInAir = GetCharacterMovement()->IsFalling();
	if (bInAir && !bAirDashAvailable) return;

	FVector Direction = GetActorForwardVector();
	if (Controller && !LastMoveInput.IsNearlyZero())
	{
		const FRotationMatrix Basis(FRotator(0.f, Controller->GetControlRotation().Yaw, 0.f));
		Direction = (Basis.GetUnitAxis(EAxis::X) * LastMoveInput.Y + Basis.GetUnitAxis(EAxis::Y) * LastMoveInput.X).GetSafeNormal();
	}

	// No ar o dash anula a queda e dá um pequeno impulso para cima.
	const FVector Launch = Direction * DashStrength + FVector(0.f, 0.f, bInAir ? 250.f : 0.f);
	LaunchCharacter(Launch, true, bInAir);

	LastDashTime = Now;
	if (bInAir) bAirDashAvailable = false;
}

bool ANinjaCharacter::UpdateWallRun(float DeltaSeconds)
{
	if (!bSprinting || LastMoveInput.Y < 0.5f || WallRunTime >= MaxWallRunTime) return false;

	const FVector Start = GetActorLocation();
	const FVector End = Start + GetActorForwardVector() * (GetCapsuleComponent()->GetScaledCapsuleRadius() + 45.f);
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(NinjaWallRun), false, this);
	if (!GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params)) return false;
	if (FMath::Abs(Hit.ImpactNormal.Z) > 0.3f) return false; // só paredes quase verticais

	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (Move->IsMovingOnGround())
	{
		Move->SetMovementMode(MOVE_Falling);
	}
	Move->Velocity.Z = WallRunUpSpeed;
	// Gruda um pouco na parede para não escorregar para trás.
	Move->Velocity += -Hit.ImpactNormal * 120.f * DeltaSeconds;
	WallRunTime += DeltaSeconds;
	return true;
}

void ANinjaCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const bool bWasWallRunning = bWallRunning;
	bWallRunning = UpdateWallRun(DeltaSeconds);

	// Ao chegar no topo da parede: pequeno empurrão para frente, para subir no telhado.
	if (bWasWallRunning && !bWallRunning && GetCharacterMovement()->IsFalling())
	{
		GetCharacterMovement()->Velocity += GetActorForwardVector() * 300.f;
	}
}

void ANinjaCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	bAirDashAvailable = true;
	WallRunTime = 0.f;
}
