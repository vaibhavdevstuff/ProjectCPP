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
	UpdateGroundSpeed();
	UpdateMoveBlendValue();
}

void ULancerAnimInstance::UpdateFalling()
{
	if (!MovementComponent) return;
	
	IsFalling = MovementComponent->IsFalling();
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
