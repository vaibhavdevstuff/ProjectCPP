#include "Character/Lancer.h"

#include "Components/InputComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"

// Sets default values
ALancer::ALancer()
{
	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	PlayerCameraAndRotationSetup();
}

void ALancer::PlayerCameraAndRotationSetup()
{
	//Controller Setup
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	//Character Setup
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 400.0f, 0.0f);

	//Spring Arm Setup
	SpringArm = CreateDefaultSubobject<USpringArmComponent>(FName("SpringArm"));
	SpringArm->SetupAttachment(GetRootComponent());
	SpringArm->TargetArmLength = 300.0f;
	SpringArm->bUsePawnControlRotation = true;

	//Cmaera Setup
	Camera = CreateDefaultSubobject<UCameraComponent>(FName("Camera"));
	Camera->SetupAttachment(SpringArm);

	DefaultFOV = Camera->FieldOfView;
}

// Called when the game starts or when spawned
void ALancer::BeginPlay()
{
	Super::BeginPlay();

	MovementComponent = GetCharacterMovement();
	CachedRunSpeed = MovementComponent->MaxWalkSpeed;
	CachedAcceleration = MovementComponent->MaxAcceleration;
	CachedTurnRate = MovementComponent->RotationRate.Yaw;
	TargetMaxSpeed = CachedRunSpeed;
	TargetFOV = DefaultFOV;
	TargetSpringArmLength = DefaultSpringArmLength;
	TargetSpringArmSocketOffset = DefaultSpringArmSocketOffset;

	InitEnhanceInput();
}

#pragma region Input

void ALancer::InitEnhanceInput()
{
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* SubSystem = ULocalPlayer::GetSubsystem<
			UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			SubSystem->AddMappingContext(InputMappingContext, 0);
		}
	}
}

void ALancer::SetLancerMode(ELancerMovementMode NewMode)
{
	if (LancerMovementMode == NewMode)
		return;

	LancerMovementMode = NewMode;

	switch (LancerMovementMode)
	{
	case ELancerMovementMode::Walking:
		MovementComponent->SetMovementMode(MOVE_Walking);
		TargetFOV = DefaultFOV;
		break;

	case ELancerMovementMode::Flying:
		MovementComponent->SetMovementMode(MOVE_Flying);
		TargetFOV = FlyingFOV;
		break;

	case ELancerMovementMode::Hovering:
		TargetFOV = DefaultFOV;
		break;

	case ELancerMovementMode::Freefall:
		MovementComponent->SetMovementMode(MOVE_Falling);
		TargetFOV = DefaultFOV;
		break;
	}
}

void ALancer::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* InputComponent = CastChecked<UEnhancedInputComponent>(PlayerInputComponent))
	{
		//Movement
		InputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ALancer::Move);

		//Look
		InputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ALancer::Look);

		//Sprint
		InputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &ALancer::StartSprint);
		InputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &ALancer::StopSprint);
		InputComponent->BindAction(SprintAction, ETriggerEvent::Canceled, this, &ALancer::StopSprint);

		//Jump
		InputComponent->BindAction(JumpAction, ETriggerEvent::Triggered, this, &ALancer::PerformJump);

		//Aim
		InputComponent->BindAction(AimAction, ETriggerEvent::Started, this, &ALancer::StartAim);
		InputComponent->BindAction(AimAction, ETriggerEvent::Completed, this, &ALancer::StopAim);
		InputComponent->BindAction(AimAction, ETriggerEvent::Canceled, this, &ALancer::StopAim);

		//Hover
		InputComponent->BindAction(HoverAction, ETriggerEvent::Triggered, this, &ALancer::StartHover);

		//Dash
		InputComponent->BindAction(DashAction, ETriggerEvent::Started, this, &ALancer::Dash);
	}
}

void ALancer::Move(const FInputActionValue& Value)
{
	const FVector2D MovementVector = Value.Get<FVector2D>();
	HandleMovement(MovementVector.X, MovementVector.Y);
}

void ALancer::Look(const FInputActionValue& Value)
{
	const FVector2D LookVector = Value.Get<FVector2D>();
	HandleLook(LookVector.X, LookVector.Y);
}

void ALancer::PerformJump()
{
	if (IsFlying() || IsHovering())
	{
		StopFlying();
		return;
	}

	ALancer::Jump();
}

void ALancer::StartSprint()
{
	if (MovementComponent->IsFalling() || IsHovering())
	{
		StartFlying();
		return;
	}

	Sprinting = true;
	TargetMaxSpeed = SprintSpeed;
}

void ALancer::StopSprint()
{
	Sprinting = false;
	TargetMaxSpeed = CachedRunSpeed;
}

void ALancer::Dash()
{
	if (LancerMovementMode != ELancerMovementMode::Walking || !MovementComponent->IsMovingOnGround()) return;

	const float Now = GetWorld()->GetTimeSeconds();
	if (Now < NextDashTime) return;
	NextDashTime = Now + DashCooldown;

	FVector Direction = GetLastMovementInputVector().GetSafeNormal2D();
	if (Direction.IsZero()) Direction = GetActorForwardVector();

	const TSharedPtr<FRootMotionSource_ConstantForce> Force = MakeShared<FRootMotionSource_ConstantForce>();
	Force->InstanceName = FName("Dash");
	Force->AccumulateMode = ERootMotionAccumulateMode::Override;
	Force->Duration = DashDuration;
	Force->Force = Direction * DashSpeed;
	Force->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::ClampVelocity;
	Force->FinishVelocityParams.ClampVelocity = MovementComponent->MaxWalkSpeed;
	MovementComponent->ApplyRootMotionSource(Force);

	PlayAnimMontage(DashMontage);

	TargetFOV = DashFOV;
	GetWorldTimerManager().SetTimer(DashFOVTimer, this, &ALancer::EndDashFOV, DashDuration);
}

void ALancer::EndDashFOV()
{
	// Flying or hovering may have set its own FOV during the dash
	if (LancerMovementMode == ELancerMovementMode::Walking) TargetFOV = DefaultFOV;
}

void ALancer::StartAim()
{
	Aiming = true;

	TargetSpringArmLength = AimSpringArmLength;
	TargetSpringArmSocketOffset = AimSpringArmSocketOffset;
}

void ALancer::StopAim()
{
	Aiming = false;

	TargetSpringArmLength = DefaultSpringArmLength;
	TargetSpringArmSocketOffset = DefaultSpringArmSocketOffset;
}

void ALancer::StartFlying()
{
	SetLancerMode(ELancerMovementMode::Flying);
	MovementComponent->MaxFlySpeed = FlyingSpeed;

	MovementComponent->BrakingDecelerationFlying = FlightBraking;
	MovementComponent->MaxAcceleration = FlyingAcceleration;
	MovementComponent->RotationRate.Yaw = FlyingTurnRate;

	MovementComponent->bOrientRotationToMovement = false;
	MovementComponent->bUseControllerDesiredRotation = true;
}

void ALancer::StopFlying()
{
	MovementComponent->SetMovementMode(MOVE_Walking);
	SetLancerMode(ELancerMovementMode::Walking);
	MovementComponent->MaxAcceleration = CachedAcceleration;
	MovementComponent->RotationRate.Yaw = CachedTurnRate;
	MovementComponent->bOrientRotationToMovement = true;
	MovementComponent->bUseControllerDesiredRotation = false;
}

void ALancer::StartHover()
{
	if (LancerMovementMode != ELancerMovementMode::Flying) return;

	SetLancerMode(ELancerMovementMode::Hovering);

	MovementComponent->MaxFlySpeed = HoveringSpeed;
	MovementComponent->BrakingDecelerationFlying = FlyingBreaking;
	MovementComponent->MaxAcceleration = CachedAcceleration;
	MovementComponent->RotationRate.Yaw = CachedTurnRate;
}

#pragma endregion

// Called every frame
void ALancer::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	InterpolateMaxVelocity(DeltaTime);
	InterpolateCamera(DeltaTime);
	InterpolateFOV(DeltaTime);
}

void ALancer::HandleMovement(float Right, float Forward)
{
	if (GetController() == nullptr) return;

	const FRotator Rotation = Controller->GetControlRotation();
	const FRotator YawRotation = FRotator(0.0f, Rotation.Yaw, 0.0f);

	const FRotator MoveRotation = IsFlying() ? Rotation : YawRotation;

	const FVector ForwardDirection = FRotationMatrix(MoveRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(MoveRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(ForwardDirection, Forward);
	AddMovementInput(RightDirection, Right);
}

void ALancer::HandleLook(float Yaw, float Pitch)
{
	if (GetController() == nullptr) return;

	AddControllerPitchInput(Pitch);
	AddControllerYawInput(Yaw);
}

void ALancer::InterpolateMaxVelocity(float DeltaTime)
{
	const float FinalVelocity = FMath::FInterpTo(MovementComponent->MaxWalkSpeed, TargetMaxSpeed, DeltaTime,
	                                             SpeedIntrpRate);
	MovementComponent->MaxWalkSpeed = FinalVelocity;
}

#pragma region Camera

void ALancer::SetMoveCamera()
{
}

void ALancer::SetFlyingCamera()
{
}

void ALancer::InterpolateFOV(float DeltaTime)
{
	const float FinalFOV = FMath::FInterpTo(Camera->FieldOfView, TargetFOV, DeltaTime, FOVChangeRate);
	Camera->FieldOfView = FinalFOV;
}

void ALancer::InterpolateCamera(float DeltaTime)
{
	const float FinalArmLength = FMath::FInterpTo(SpringArm->TargetArmLength, TargetSpringArmLength, DeltaTime,
	                                              CameraAimIntrpRate);
	const FVector FinalSocketOffset = FMath::VInterpTo(SpringArm->SocketOffset, TargetSpringArmSocketOffset, DeltaTime,
	                                                   CameraAimIntrpRate);

	SpringArm->TargetArmLength = FinalArmLength;
	SpringArm->SocketOffset = FinalSocketOffset;
}

#pragma endregion
