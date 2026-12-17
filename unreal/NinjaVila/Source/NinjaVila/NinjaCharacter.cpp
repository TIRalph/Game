#include "NinjaCharacter.h"
#include "KunaiProjectile.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	FLinearColor Srgb(uint8 R, uint8 G, uint8 B)
	{
		return FLinearColor(FColor(R, G, B, 255));
	}
}

ANinjaCharacter::ANinjaCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	UStaticMesh* Cube = CubeFinder.Object;
	UStaticMesh* Cylinder = CylinderFinder.Object;
	UStaticMesh* Sphere = SphereFinder.Object;
	BaseMaterial = MaterialFinder.Object;

	GetCapsuleComponent()->InitCapsuleSize(35.f, 90.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	JumpMaxCount = 2;

	UCharacterMovementComponent* CMC = GetCharacterMovement();
	CMC->bOrientRotationToMovement = true;
	CMC->RotationRate = FRotator(0.f, 900.f, 0.f);
	CMC->JumpZVelocity = 950.f;
	CMC->AirControl = 0.7f;
	CMC->GravityScale = 1.7f;
	CMC->MaxWalkSpeed = WalkSpeed;
	CMC->MaxAcceleration = 3200.f;
	CMC->BrakingDecelerationWalking = 2600.f;
	CMC->BrakingDecelerationFalling = 600.f;
	CMC->MaxStepHeight = 55.f;
	CMC->SetWalkableFloorAngle(50.f);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.f;
	CameraBoom->SocketOffset = FVector(0.f, 55.f, 65.f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 14.f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->SetFieldOfView(85.f);

	// Paleta do ninja (original: roupa grafite, faixa e cachecol carmesim)
	const FLinearColor Outfit = Srgb(38, 42, 56);
	const FLinearColor Crimson = Srgb(150, 30, 36);
	const FLinearColor Skin = Srgb(226, 180, 140);
	const FLinearColor Hair = Srgb(30, 26, 28);
	const FLinearColor Band = Srgb(30, 40, 70);
	const FLinearColor Metal = Srgb(180, 186, 196);
	const FLinearColor Boots = Srgb(24, 24, 28);
	const FLinearColor Blade = Srgb(20, 20, 22);
	const FLinearColor Wrap = Srgb(120, 30, 30);

	// BodyRoot fica no centro da cápsula (gira no mortal). Os pés estão em Z = -90.
	BodyRoot = MakePivot(TEXT("BodyRoot"), GetCapsuleComponent(), FVector::ZeroVector);

	// Pernas
	LegPivotL = MakePivot(TEXT("LegPivotL"), BodyRoot, FVector(0.f, -11.f, -4.f));
	LegPivotR = MakePivot(TEXT("LegPivotR"), BodyRoot, FVector(0.f, 11.f, -4.f));
	MakePart(TEXT("LegL"), LegPivotL, Cylinder, FVector(0.f, 0.f, -42.f), FVector(15.f, 15.f, 84.f), Outfit);
	MakePart(TEXT("LegR"), LegPivotR, Cylinder, FVector(0.f, 0.f, -42.f), FVector(15.f, 15.f, 84.f), Outfit);
	MakePart(TEXT("FootL"), LegPivotL, Cube, FVector(6.f, 0.f, -82.f), FVector(26.f, 14.f, 10.f), Boots);
	MakePart(TEXT("FootR"), LegPivotR, Cube, FVector(6.f, 0.f, -82.f), FVector(26.f, 14.f, 10.f), Boots);

	// Tronco (pivô no quadril)
	UpperBody = MakePivot(TEXT("UpperBody"), BodyRoot, FVector(0.f, 0.f, -2.f));
	MakePart(TEXT("Torso"), UpperBody, Cylinder, FVector(0.f, 0.f, 32.f), FVector(26.f, 38.f, 62.f), Outfit);
	MakePart(TEXT("Sash"), UpperBody, Cylinder, FVector(0.f, 0.f, 5.f), FVector(29.f, 41.f, 9.f), Crimson);
	MakePart(TEXT("NeckWrap"), UpperBody, Cylinder, FVector(0.f, 0.f, 66.f), FVector(26.f, 28.f, 12.f), Crimson);

	// Cabeça
	MakePart(TEXT("Head"), UpperBody, Sphere, FVector(0.f, 0.f, 82.f), FVector(30.f, 30.f, 30.f), Skin);
	MakePart(TEXT("Hair"), UpperBody, Sphere, FVector(-3.f, 0.f, 87.f), FVector(32.f, 32.f, 29.f), Hair);
	MakePart(TEXT("Mask"), UpperBody, Sphere, FVector(1.5f, 0.f, 75.f), FVector(31.f, 31.f, 15.f), Outfit);
	MakePart(TEXT("EyeL"), UpperBody, Sphere, FVector(14.f, -5.f, 83.f), FVector(4.f, 4.f, 4.f), Hair);
	MakePart(TEXT("EyeR"), UpperBody, Sphere, FVector(14.f, 5.f, 83.f), FVector(4.f, 4.f, 4.f), Hair);
	MakePart(TEXT("Headband"), UpperBody, Cylinder, FVector(0.f, 0.f, 89.f), FVector(32.5f, 32.5f, 7.f), Band);
	MakePart(TEXT("HeadPlate"), UpperBody, Cube, FVector(16.f, 0.f, 89.f), FVector(3.f, 14.f, 7.f), Metal);

	// Espada nas costas
	MakePart(TEXT("SwordBlade"), UpperBody, Cube, FVector(-16.f, 0.f, 34.f), FVector(4.f, 5.f, 90.f), Blade, FRotator(0.f, 0.f, 35.f));
	MakePart(TEXT("SwordGrip"), UpperBody, Cylinder, FVector(-16.f, -26.f, 72.f), FVector(5.f, 5.f, 22.f), Wrap, FRotator(0.f, 0.f, 35.f));

	// Braços (pivô nos ombros)
	ArmPivotL = MakePivot(TEXT("ArmPivotL"), UpperBody, FVector(0.f, -24.f, 58.f));
	ArmPivotR = MakePivot(TEXT("ArmPivotR"), UpperBody, FVector(0.f, 24.f, 58.f));
	MakePart(TEXT("ArmL"), ArmPivotL, Cylinder, FVector(0.f, 0.f, -29.f), FVector(11.f, 11.f, 58.f), Outfit);
	MakePart(TEXT("ArmR"), ArmPivotR, Cylinder, FVector(0.f, 0.f, -29.f), FVector(11.f, 11.f, 58.f), Outfit);
	MakePart(TEXT("WrapL"), ArmPivotL, Cylinder, FVector(0.f, 0.f, -48.f), FVector(12.5f, 12.5f, 14.f), Metal);
	MakePart(TEXT("WrapR"), ArmPivotR, Cylinder, FVector(0.f, 0.f, -48.f), FVector(12.5f, 12.5f, 14.f), Metal);
	MakePart(TEXT("HandL"), ArmPivotL, Sphere, FVector(0.f, 0.f, -61.f), FVector(12.f, 12.f, 12.f), Skin);
	MakePart(TEXT("HandR"), ArmPivotR, Sphere, FVector(0.f, 0.f, -61.f), FVector(12.f, 12.f, 12.f), Skin);

	// Cachecol que balança com a velocidade
	ScarfPivot = MakePivot(TEXT("ScarfPivot"), UpperBody, FVector(-12.f, 0.f, 66.f));
	MakePart(TEXT("Scarf"), ScarfPivot, Cube, FVector(0.f, 0.f, -32.f), FVector(4.f, 14.f, 64.f), Crimson);

	KunaiClass = AKunaiProjectile::StaticClass();
}

USceneComponent* ANinjaCharacter::MakePivot(const TCHAR* Name, USceneComponent* Parent, const FVector& Location)
{
	USceneComponent* Pivot = CreateDefaultSubobject<USceneComponent>(FName(Name));
	Pivot->SetupAttachment(Parent);
	Pivot->SetRelativeLocation(Location);
	return Pivot;
}

UStaticMeshComponent* ANinjaCharacter::MakePart(const TCHAR* Name, USceneComponent* Parent, UStaticMesh* PartMesh,
	const FVector& Location, const FVector& SizeCm, const FLinearColor& Color, const FRotator& Rotation)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(FName(Name));
	Part->SetupAttachment(Parent);
	Part->SetStaticMesh(PartMesh);
	Part->SetRelativeLocation(Location);
	Part->SetRelativeRotation(Rotation);
	Part->SetRelativeScale3D(SizeCm / 100.f);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetGenerateOverlapEvents(false);
	Part->CanCharacterStepUpOn = ECB_No;
	ColoredParts.Add(TPair<UStaticMeshComponent*, FLinearColor>(Part, Color));
	return Part;
}

void ANinjaCharacter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyColors();
}

void ANinjaCharacter::ApplyColors()
{
	if (!BaseMaterial)
	{
		return;
	}
	for (const TPair<UStaticMeshComponent*, FLinearColor>& Entry : ColoredParts)
	{
		if (IsValid(Entry.Key))
		{
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMaterial, this);
			MID->SetVectorParameterValue(TEXT("Color"), Entry.Value);
			Entry.Key->SetMaterial(0, MID);
		}
	}
}

void ANinjaCharacter::BeginPlay()
{
	Super::BeginPlay();
	Chakra = MaxChakra;
	StartLocation = GetActorLocation();
	StartRotation = GetActorRotation();
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

// ---------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------

namespace
{
	void AddMapping(UInputMappingContext* Context, UInputAction* Action, const FKey& Key,
		bool bSwizzle = false, bool bNegateX = false, bool bNegateY = false, float Scale = 1.f)
	{
		FEnhancedActionKeyMapping& Mapping = Context->MapKey(Action, Key);
		if (bSwizzle)
		{
			UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(Context);
			Swizzle->Order = EInputAxisSwizzle::YXZ;
			Mapping.Modifiers.Add(Swizzle);
		}
		if (bNegateX || bNegateY)
		{
			UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(Context);
			Negate->bX = bNegateX;
			Negate->bY = bNegateY;
			Negate->bZ = false;
			Mapping.Modifiers.Add(Negate);
		}
		if (!FMath::IsNearlyEqual(Scale, 1.f))
		{
			UInputModifierScalar* Scalar = NewObject<UInputModifierScalar>(Context);
			Scalar->Scalar = FVector(Scale, Scale, 1.f);
			Mapping.Modifiers.Add(Scalar);
		}
	}

	UInputAction* MakeAction(UObject* Outer, const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer, FName(Name));
		Action->ValueType = Type;
		return Action;
	}
}

void ANinjaCharacter::CreateInputAssets()
{
	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Ninja"));

	MoveAction = MakeAction(this, TEXT("IA_Move"), EInputActionValueType::Axis2D);
	LookAction = MakeAction(this, TEXT("IA_Look"), EInputActionValueType::Axis2D);
	JumpAction = MakeAction(this, TEXT("IA_Jump"), EInputActionValueType::Boolean);
	SprintAction = MakeAction(this, TEXT("IA_Sprint"), EInputActionValueType::Boolean);
	DashAction = MakeAction(this, TEXT("IA_Dash"), EInputActionValueType::Boolean);
	KunaiAction = MakeAction(this, TEXT("IA_Kunai"), EInputActionValueType::Boolean);
	HelpAction = MakeAction(this, TEXT("IA_Help"), EInputActionValueType::Boolean);
	ResetAction = MakeAction(this, TEXT("IA_Reset"), EInputActionValueType::Boolean);

	// Movimento: X = direita, Y = frente
	AddMapping(MappingContext, MoveAction, EKeys::W, true);
	AddMapping(MappingContext, MoveAction, EKeys::S, true, true, true);
	AddMapping(MappingContext, MoveAction, EKeys::A, false, true);
	AddMapping(MappingContext, MoveAction, EKeys::D);
	AddMapping(MappingContext, MoveAction, EKeys::Gamepad_Left2D);

	// Câmera
	AddMapping(MappingContext, LookAction, EKeys::Mouse2D, false, false, true);
	AddMapping(MappingContext, LookAction, EKeys::Gamepad_Right2D, false, false, true, 2.f);

	AddMapping(MappingContext, JumpAction, EKeys::SpaceBar);
	AddMapping(MappingContext, JumpAction, EKeys::Gamepad_FaceButton_Bottom);

	AddMapping(MappingContext, SprintAction, EKeys::LeftShift);
	AddMapping(MappingContext, SprintAction, EKeys::Gamepad_LeftThumbstick);
	AddMapping(MappingContext, SprintAction, EKeys::Gamepad_LeftShoulder);

	AddMapping(MappingContext, DashAction, EKeys::Q);
	AddMapping(MappingContext, DashAction, EKeys::Gamepad_FaceButton_Right);

	AddMapping(MappingContext, KunaiAction, EKeys::LeftMouseButton);
	AddMapping(MappingContext, KunaiAction, EKeys::Gamepad_RightTrigger);

	AddMapping(MappingContext, HelpAction, EKeys::H);
	AddMapping(MappingContext, ResetAction, EKeys::R);
	AddMapping(MappingContext, ResetAction, EKeys::Gamepad_Special_Left);
}

void ANinjaCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	CreateInputAssets();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->ClearAllMappings();
			Subsystem->AddMappingContext(MappingContext, 0);
		}
	}

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		UE_LOG(LogTemp, Error, TEXT("NinjaVila: o projeto precisa usar EnhancedInputComponent (veja Config/DefaultInput.ini)."));
		return;
	}

	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ANinjaCharacter::OnMove);
	Input->BindAction(MoveAction, ETriggerEvent::Completed, this, &ANinjaCharacter::OnMoveStop);
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &ANinjaCharacter::OnLook);
	Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ANinjaCharacter::OnJumpPressed);
	Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ANinjaCharacter::OnJumpReleased);
	Input->BindAction(SprintAction, ETriggerEvent::Started, this, &ANinjaCharacter::OnSprintStart);
	Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &ANinjaCharacter::OnSprintStop);
	Input->BindAction(DashAction, ETriggerEvent::Started, this, &ANinjaCharacter::OnDash);
	Input->BindAction(KunaiAction, ETriggerEvent::Triggered, this, &ANinjaCharacter::OnKunai);
	Input->BindAction(HelpAction, ETriggerEvent::Started, this, &ANinjaCharacter::OnToggleHelp);
	Input->BindAction(ResetAction, ETriggerEvent::Started, this, &ANinjaCharacter::ResetToStart);
}

void ANinjaCharacter::OnMove(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	if (!Controller)
	{
		return;
	}
	const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FVector Forward = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector Right = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	WishDir = (Forward * Axis.Y + Right * Axis.X).GetClampedToMaxSize(1.0);
	AddMovementInput(Forward, Axis.Y);
	AddMovementInput(Right, Axis.X);
}

void ANinjaCharacter::OnMoveStop(const FInputActionValue& Value)
{
	WishDir = FVector::ZeroVector;
}

void ANinjaCharacter::OnLook(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}

void ANinjaCharacter::OnJumpPressed()
{
	if (bClimbing)
	{
		WallJump();
		return;
	}
	Jump();
}

void ANinjaCharacter::OnJumpReleased()
{
	StopJumping();
}

void ANinjaCharacter::OnSprintStart()
{
	bSprinting = true;
	GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
}

void ANinjaCharacter::OnSprintStop()
{
	bSprinting = false;
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void ANinjaCharacter::OnDash()
{
	if (DashCooldownLeft > 0.f || Chakra < DashCost)
	{
		return;
	}
	const FVector Dir = WishDir.SizeSquared() > 0.04 ? WishDir.GetSafeNormal2D() : GetActorForwardVector();
	const double Lift = GetCharacterMovement()->IsFalling() ? 150.0 : 260.0;

	bClimbing = false;
	LaunchCharacter(Dir * DashStrength + FVector(0.0, 0.0, Lift), true, true);
	SetActorRotation(FRotator(0.f, Dir.Rotation().Yaw, 0.f));

	Chakra -= DashCost;
	DashCooldownLeft = DashCooldown;
	DashTimeLeft = 0.25f;
}

void ANinjaCharacter::OnKunai()
{
	UWorld* World = GetWorld();
	if (!World || KunaiCooldownLeft > 0.f || !KunaiClass)
	{
		return;
	}
	KunaiCooldownLeft = KunaiCooldown;

	FVector ViewLocation = GetActorLocation();
	FRotator ViewRotation = GetActorRotation();
	if (Controller)
	{
		Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}
	const FVector ViewDir = ViewRotation.Vector();

	// Mira: o que estiver no centro da tela
	FVector Target = ViewLocation + ViewDir * 20000.0;
	FHitResult AimHit;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(NinjaAim), false, this);
	const FVector TraceStart = ViewLocation + ViewDir * (CameraBoom->TargetArmLength + 50.0);
	if (World->LineTraceSingleByChannel(AimHit, TraceStart, Target, ECC_Visibility, Query))
	{
		Target = AimHit.ImpactPoint;
	}

	if (!bClimbing)
	{
		const FVector ToTarget = Target - GetActorLocation();
		SetActorRotation(FRotator(0.f, ToTarget.Rotation().Yaw, 0.f));
	}

	const FVector Hand = ArmPivotR->GetComponentLocation() + GetActorForwardVector() * 30.0;
	const FRotator ThrowRotation = (Target - Hand).Rotation();

	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.Instigator = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	World->SpawnActor<AKunaiProjectile>(KunaiClass, Hand, ThrowRotation, Params);

	ThrowAnimLeft = 0.2f;
}

void ANinjaCharacter::OnToggleHelp()
{
	bShowHelp = !bShowHelp;
}

void ANinjaCharacter::ResetToStart()
{
	bClimbing = false;
	GetCharacterMovement()->StopMovementImmediately();
	SetActorLocationAndRotation(StartLocation, StartRotation, false, nullptr, ETeleportType::TeleportPhysics);
	if (Controller)
	{
		Controller->SetControlRotation(StartRotation);
	}
	Chakra = MaxChakra;
}

// ---------------------------------------------------------------------------
// Pulo, escalada
// ---------------------------------------------------------------------------

void ANinjaCharacter::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();
	if (JumpCurrentCount >= 2)
	{
		FlipTimeLeft = FlipDuration;
	}
}

void ANinjaCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	FlipTimeLeft = 0.f;
	bClimbing = false;
}

void ANinjaCharacter::WallJump()
{
	bClimbing = false;
	ClimbRegrabBlock = 0.4f;
	LaunchCharacter(WallNormal * 950.0 + FVector(0.0, 0.0, 900.0), true, true);
	SetActorRotation(FRotator(0.f, WallNormal.Rotation().Yaw, 0.f));
	FlipTimeLeft = FlipDuration;
	// Depois do pulo de parede ainda sobra um pulo no ar
	JumpCurrentCount = 1;
}

void ANinjaCharacter::UpdateClimb(float Dt)
{
	UCharacterMovementComponent* CMC = GetCharacterMovement();
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const bool bWantsWall = WishDir.SizeSquared() > 0.25 && Chakra > 1.f && ClimbRegrabBlock <= 0.f
		&& (CMC->IsFalling() || bSprinting || bClimbing);

	FHitResult WallHit;
	bool bOnWall = false;
	if (bWantsWall)
	{
		const FVector Dir = WishDir.GetSafeNormal2D();
		const FVector Start = GetActorLocation() + FVector(0.0, 0.0, 20.0);
		const FVector End = Start + Dir * (GetCapsuleComponent()->GetScaledCapsuleRadius() + 40.0);
		FCollisionQueryParams Query(SCENE_QUERY_STAT(NinjaWall), false, this);
		if (World->LineTraceSingleByChannel(WallHit, Start, End, ECC_Visibility, Query)
			&& FMath::Abs(WallHit.ImpactNormal.Z) < 0.35
			&& FVector::DotProduct(Dir, -WallHit.ImpactNormal) > 0.5)
		{
			bOnWall = true;
		}
	}

	if (bOnWall)
	{
		bClimbing = true;
		WallNormal = WallHit.ImpactNormal.GetSafeNormal2D();
		if (CMC->MovementMode != MOVE_Falling)
		{
			CMC->SetMovementMode(MOVE_Falling);
		}
		CMC->Velocity = -WallNormal * 60.0 + FVector(0.0, 0.0, ClimbSpeed);
		Chakra = FMath::Max(0.f, Chakra - ClimbChakraPerSecond * Dt);
		SetActorRotation(FRotator(0.f, (-WallNormal).Rotation().Yaw, 0.f));
		ClimbPhase += Dt * 10.f;
	}
	else if (bClimbing)
	{
		bClimbing = false;
		// Chegou no topo segurando para frente: sobe na beirada
		if (WishDir.SizeSquared() > 0.25 && Chakra > 1.f)
		{
			LaunchCharacter(-WallNormal * 350.0 + FVector(0.0, 0.0, 420.0), true, true);
		}
		JumpCurrentCount = 1;
	}
}

// ---------------------------------------------------------------------------
// Tick e pose procedural
// ---------------------------------------------------------------------------

void ANinjaCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = DeltaSeconds;

	DashCooldownLeft = FMath::Max(0.f, DashCooldownLeft - Dt);
	DashTimeLeft = FMath::Max(0.f, DashTimeLeft - Dt);
	KunaiCooldownLeft = FMath::Max(0.f, KunaiCooldownLeft - Dt);
	ThrowAnimLeft = FMath::Max(0.f, ThrowAnimLeft - Dt);
	ClimbRegrabBlock = FMath::Max(0.f, ClimbRegrabBlock - Dt);

	UpdateClimb(Dt);

	if (!bClimbing)
	{
		const float Regen = GetCharacterMovement()->IsMovingOnGround() ? ChakraRegen : ChakraRegen * 0.5f;
		Chakra = FMath::Min(MaxChakra, Chakra + Regen * Dt);
	}

	UpdatePose(Dt);

	if (GetActorLocation().Z < -5000.0)
	{
		ResetToStart();
	}
}

void ANinjaCharacter::UpdatePose(float Dt)
{
	const UCharacterMovementComponent* CMC = GetCharacterMovement();
	const float Speed = static_cast<float>(GetVelocity().Size2D());
	const bool bAir = CMC->IsFalling();
	const float SpeedRatio = FMath::Clamp(Speed / FMath::Max(WalkSpeed, 1.f), 0.f, 2.f);

	if (Speed > 20.f)
	{
		WalkPhase += Dt * (4.f + 7.f * SpeedRatio);
	}
	const float Swing = FMath::Sin(WalkPhase) * FMath::Min(SpeedRatio, 1.2f) * 40.f;

	float TLegL = Swing;
	float TLegR = -Swing;
	float TArmL = -Swing * 0.8f;
	float TArmR = Swing * 0.8f;
	float TUpper = 0.f;

	const bool bNinjaRun = bSprinting && Speed > WalkSpeed * 1.05f && !bAir;

	if (bClimbing)
	{
		const float C = FMath::Sin(ClimbPhase) * 25.f;
		TArmL = 150.f + C;
		TArmR = 150.f - C;
		TLegL = 40.f - C;
		TLegR = 40.f + C;
		TUpper = 5.f;
	}
	else if (bAir)
	{
		TLegL = 45.f;
		TLegR = -15.f;
		TArmL = -40.f;
		TArmR = 30.f;
	}
	else if (bNinjaRun)
	{
		// Corrida ninja: tronco inclinado, braços para trás
		TArmL = -80.f;
		TArmR = -80.f;
		TUpper = -30.f;
		TLegL = Swing * 1.4f;
		TLegR = -Swing * 1.4f;
	}

	if (DashTimeLeft > 0.f)
	{
		TArmL = -85.f;
		TArmR = -85.f;
		TUpper = -35.f;
		TLegL = -30.f;
		TLegR = 30.f;
	}
	if (ThrowAnimLeft > 0.f)
	{
		TArmR = 95.f;
	}

	const float K = 16.f;
	CurLegL = FMath::FInterpTo(CurLegL, TLegL, Dt, K);
	CurLegR = FMath::FInterpTo(CurLegR, TLegR, Dt, K);
	CurArmL = FMath::FInterpTo(CurArmL, TArmL, Dt, K);
	CurArmR = FMath::FInterpTo(CurArmR, TArmR, Dt, ThrowAnimLeft > 0.f ? 40.f : K);
	CurUpper = FMath::FInterpTo(CurUpper, TUpper, Dt, 10.f);

	LegPivotL->SetRelativeRotation(FRotator(CurLegL, 0.f, 0.f));
	LegPivotR->SetRelativeRotation(FRotator(CurLegR, 0.f, 0.f));
	ArmPivotL->SetRelativeRotation(FRotator(CurArmL, 0.f, 0.f));
	ArmPivotR->SetRelativeRotation(FRotator(CurArmR, 0.f, 0.f));
	UpperBody->SetRelativeRotation(FRotator(CurUpper, 0.f, 0.f));

	const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	const float TScarf = -(15.f + SpeedRatio * 35.f + (bAir ? 20.f : 0.f))
		+ FMath::Sin(Time * 14.f) * (4.f + SpeedRatio * 4.f);
	CurScarf = FMath::FInterpTo(CurScarf, TScarf, Dt, 8.f);
	ScarfPivot->SetRelativeRotation(FRotator(CurScarf, 0.f, 0.f));

	float FlipPitch = 0.f;
	if (FlipTimeLeft > 0.f)
	{
		FlipTimeLeft = FMath::Max(0.f, FlipTimeLeft - Dt);
		FlipPitch = -360.f * (1.f - FlipTimeLeft / FlipDuration);
		if (FlipTimeLeft <= 0.f)
		{
			FlipPitch = 0.f;
		}
	}
	BodyRoot->SetRelativeRotation(FRotator(FlipPitch, 0.f, 0.f));
}
