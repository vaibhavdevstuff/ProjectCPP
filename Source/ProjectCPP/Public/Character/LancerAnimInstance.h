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
	
private:
	void UpdateFalling();
	void UpdateFlying();
	void UpdateLean();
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
