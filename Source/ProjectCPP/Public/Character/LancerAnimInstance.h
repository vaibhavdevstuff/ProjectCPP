// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "LancerAnimInstance.generated.h"

class ALancer;
class UCharacterMovementComponent;

/**
 * 
 */
UCLASS()
class PROJECTCPP_API ULancerAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
	
public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaTime) override;

private:
	float RunVelocity;
	float SprintVelocity;
	
public:
	UPROPERTY(BlueprintReadOnly)
	ALancer* LancerCharacter;
	
	UPROPERTY(BlueprintReadOnly)
	UCharacterMovementComponent* MovementComponent;
	
	UPROPERTY(BlueprintReadOnly)
	bool IsFalling;
	
	
	UPROPERTY(BlueprintReadOnly)
	float GroundVelocity;
	
	UPROPERTY(BlueprintReadOnly)
	float MoveBlendValue;
	
	UPROPERTY(BlueprintReadOnly, Category="Flying")
	float FlyBlendValue;
	
	UPROPERTY(BlueprintReadOnly, Category="Flying")
	bool IsFlying;
	
	UPROPERTY(BlueprintReadOnly, Category="Flying")
	bool IsHovering;
	
	UPROPERTY(BlueprintReadOnly, Category="Flying")
	float LeanLR;
	
	UPROPERTY(BlueprintReadOnly, Category="Flying")
	float LeanUD;

	// Camera turn speed (deg/s) that gives full lean
	UPROPERTY(EditDefaultsOnly, Category="Flying|Lean", meta=(ClampMin="1.0"))
	float MaxYawRate = 180.f;

	UPROPERTY(EditDefaultsOnly, Category="Flying|Lean", meta=(ClampMin="1.0"))
	float MaxPitchRate = 90.f;

	// How fast lean moves toward its target; lower feels heavier
	UPROPERTY(EditDefaultsOnly, Category="Flying|Lean", meta=(ClampMin="0.0"))
	float LeanInterpSpeed = 4.f;

	// Share of turn lean kept when barely moving
	UPROPERTY(EditDefaultsOnly, Category="Flying|Lean", meta=(ClampMin="0.0", ClampMax="1.0"))
	float MinTurnLeanScale = 0.3f;

	UPROPERTY(EditDefaultsOnly, Category="Flying|Lean")
	float MaxBankAngle = 30.f;

	// Body roll in degrees, for a Transform (Modify) Bone node
	UPROPERTY(BlueprintReadOnly, Category="Flying")
	float BankAngle;

private:
	FRotator PrevControlRotation;
	bool bHasPrevControlRotation = false;

	void UpdateFalling();
	void UpdateFlying();
	void UpdateLean(float DeltaTime);
	void UpdateHovering();
	void UpdateGroundSpeed();
	void UpdateMoveBlendValue();
	void UpdateFlyBlendValue();
	
public:
	bool IsRunning() const
	{
		return GroundVelocity >= RunVelocity && GroundVelocity < SprintVelocity;
	}
	bool IsSprinting() const
	{
		return GroundVelocity >= SprintVelocity;
	}
	UFUNCTION(BlueprintPure, Category="Lancer", meta=(BlueprintThreadSafe))
	bool IsAirborne() const
	{
		return IsFlying || IsHovering;
	}
	
};
