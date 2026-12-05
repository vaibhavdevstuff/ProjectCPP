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
	UpdateLean();
	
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

void ULancerAnimInstance::UpdateLean()
{
	if (!LancerCharacter || !MovementComponent) return;

	// world velocity -> relative to the character's facing
	const FVector Local = LancerCharacter->GetActorRotation().UnrotateVector(MovementComponent->Velocity);
	const float MaxSpeed = FMath::Max(LancerCharacter->GetFlyingSpeed(), 1.f);

	LeanLR = FMath::Clamp(Local.Y / MaxSpeed, -1.f, 1.f); // + = moving right
	LeanUD = FMath::Clamp(Local.Z / MaxSpeed, -1.f, 1.f); // + = moving up
	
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
