#include "Character/Lancer.h"

#include "Components/InputComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include  "GameFramework/CharacterMovementComponent.h"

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
}

// Called when the game starts or when spawned
void ALancer::BeginPlay()
{
	Super::BeginPlay();

	MovementComponent = GetCharacterMovement();
	CachedRunSpeed = MovementComponent->MaxWalkSpeed;
	TargetMaxSpeed = CachedRunSpeed;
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
	ALancer::Jump();
}

void ALancer::StartSprint()
{
	Sprinting = true;
	TargetMaxSpeed = SprintSpeed;
}

void ALancer::StopSprint()
{
	Sprinting = false;
	TargetMaxSpeed = CachedRunSpeed;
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

#pragma endregion

// Called every frame
void ALancer::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	InterpolateMaxVelocity(DeltaTime);
	InterpolateCamera(DeltaTime);
}

void ALancer::HandleMovement(float Right, float Forward)
{
	if (GetController() == nullptr) return;

	const FRotator Rotation = Controller->GetControlRotation();
	const FRotator YawRotation = FRotator(0.0f, Rotation.Yaw, 0.0f);

	const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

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
	const float FinalVelocity = FMath::FInterpTo(MovementComponent->MaxWalkSpeed, TargetMaxSpeed, DeltaTime, SpeedIntrpRate);
	MovementComponent->MaxWalkSpeed = FinalVelocity;
}

void ALancer::InterpolateCamera(float DeltaTime)
{
	const float FinalArmLength = FMath::FInterpTo(SpringArm->TargetArmLength, TargetSpringArmLength, DeltaTime, CameraAimIntrpRate);
	const FVector FinalSocketOffset = FMath::VInterpTo(SpringArm->SocketOffset, TargetSpringArmSocketOffset, DeltaTime, CameraAimIntrpRate);
	
	SpringArm->TargetArmLength = FinalArmLength;
	SpringArm->SocketOffset = FinalSocketOffset;
}
