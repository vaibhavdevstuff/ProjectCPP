// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/LancerAnimInstance.h"
#include "Character/Lancer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"

void ULancerAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	
	LancerCharacter = Cast<ALancer>(TryGetPawnOwner());
	
	if (LancerCharacter)
	{
		MovementComponent = LancerCharacter->GetCharacterMovement();
		
		RunVelocity = MovementComponent->MaxWalkSpeed;
		SprintVelocity = LancerCharacter->GetSprintSpeed();
	}
}

void ULancerAnimInstance::NativeUpdateAnimation(float DeltaTime)
{
	Super::NativeUpdateAnimation(DeltaTime);
	
	UpdateFalling();
	UpdateFlying();
	UpdateHovering();
	UpdateLean(DeltaTime);

	UpdateGroundSpeed();
	UpdateMoveBlendValue();
	UpdateFlyBlendValue();
}

void ULancerAnimInstance::UpdateFalling()
{
	if (!MovementComponent) return;
	
	IsFalling = MovementComponent->IsFalling();
}

void ULancerAnimInstance::UpdateFlying()
{
	if (!LancerCharacter) return;
	
	IsFlying = LancerCharacter->IsFlying();
}

void ULancerAnimInstance::UpdateLean(float DeltaTime)
{
	if (!LancerCharacter || !MovementComponent || DeltaTime <= KINDA_SMALL_NUMBER) return;

	const FRotator ControlRotation = LancerCharacter->GetControlRotation();

	// First frame has nothing to compare against
	if (!bHasPrevControlRotation)
	{
		PrevControlRotation = ControlRotation;
		bHasPrevControlRotation = true;
		return;
	}

	const FRotator Delta = (ControlRotation - PrevControlRotation).GetNormalized();
	PrevControlRotation = ControlRotation;

	// Velocity relative to facing: Y = strafe, Z = climb
	const FVector LocalVelocity = LancerCharacter->GetActorRotation().UnrotateVector(MovementComponent->Velocity);
	const float FlySpeed = FMath::Max(LancerCharacter->GetFlyingSpeed(), 1.f);

	// Turning leans harder the faster we move
	const float TurnScale = FMath::Lerp(MinTurnLeanScale, 1.f,
	                                    FMath::Clamp(MovementComponent->Velocity.Size() / FlySpeed, 0.f, 1.f));

	const float TargetLR = FMath::Clamp(
		Delta.Yaw / DeltaTime / MaxYawRate * TurnScale + LocalVelocity.Y / FlySpeed, -1.f, 1.f); // + = right
	const float TargetUD = FMath::Clamp(
		Delta.Pitch / DeltaTime / MaxPitchRate * TurnScale + LocalVelocity.Z / FlySpeed, -1.f, 1.f); // + = up

	LeanLR = FMath::FInterpTo(LeanLR, TargetLR, DeltaTime, LeanInterpSpeed);
	LeanUD = FMath::FInterpTo(LeanUD, TargetUD, DeltaTime, LeanInterpSpeed);
	BankAngle = LeanLR * MaxBankAngle;
}

void ULancerAnimInstance::UpdateHovering()
{
	if (!LancerCharacter) return;
	
	IsHovering = LancerCharacter->IsHovering();
}

void ULancerAnimInstance::UpdateGroundSpeed()
{
	if (!MovementComponent) return;
	
	GroundVelocity = UKismetMathLibrary::VSizeXY(MovementComponent->Velocity);
}

void ULancerAnimInstance::UpdateMoveBlendValue()
{
	if(LancerCharacter)
	{
		if (GroundVelocity <= RunVelocity)
		{
			MoveBlendValue = GroundVelocity / RunVelocity;
		}
		else
			MoveBlendValue = 1.f + (GroundVelocity - RunVelocity) / (SprintVelocity - RunVelocity);
	}
}

void ULancerAnimInstance::UpdateFlyBlendValue()
{
	if(LancerCharacter && MovementComponent && LancerCharacter->IsFlying())
	{
		FlyBlendValue = GroundVelocity / MovementComponent->MaxFlySpeed;
	}
}
