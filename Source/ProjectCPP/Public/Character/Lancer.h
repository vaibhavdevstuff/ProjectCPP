// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "InputActionValue.h"
#include "GameFramework/Character.h"
#include "Lancer.generated.h"

class UInputMappingContext;
class UInputAction;
class USpringArmComponent;
class UCameraComponent;

UENUM(BlueprintType)
enum class ELancerMovementMode : uint8
{
	Walking,
	Flying,
	Hovering,
	Freefall
};

UCLASS()
class PROJECTCPP_API ALancer : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ALancer();

#pragma region Inputs
	
protected:
	UPROPERTY(EditAnywhere, Category="Input")
	UInputMappingContext* InputMappingContext;
	
	UPROPERTY(EditAnywhere, Category="Input|Actions")
	UInputAction* MoveAction;
	
	UPROPERTY(EditAnywhere, Category="Input|Actions")
	UInputAction* LookAction;
	
	UPROPERTY(EditAnywhere, Category="Input|Actions")
	UInputAction* SprintAction;
	
	UPROPERTY(EditAnywhere, Category="Input|Actions")
	UInputAction* JumpAction;
	
	UPROPERTY(EditAnywhere, Category="Input|Actions")
	UInputAction* AimAction;
	
	UPROPERTY(EditAnywhere, Category="Input|Actions")
	UInputAction* HoverAction;

	UPROPERTY(EditAnywhere, Category="Input|Actions")
	UInputAction* DashAction;

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void PerformJump();
	
	void StartSprint();
	void StopSprint();
	
	void StartAim();
	void StopAim();
	
	void StartFlying();
	void StopFlying();
	
	void StartHover();
	
	void Dash();
	void EndDashFOV();
	
#pragma endregion 
	
#pragma region Camera
	
private:
	//Locomotion
	UPROPERTY(EditAnywhere, Category="Locomotion")
	float SprintSpeed = 600.f;
	UPROPERTY(EditAnywhere, Category="Locomotion")
	float SpeedIntrpRate = 6.f;

	//Dash
	UPROPERTY(EditAnywhere, Category="Locomotion|Dash", meta=(ClampMin="0.0"))
	float DashSpeed = 1500.f;
	UPROPERTY(EditAnywhere, Category="Locomotion|Dash", meta=(ClampMin="0.01"))
	float DashDuration = 0.2f;
	UPROPERTY(EditAnywhere, Category="Locomotion|Dash", meta=(ClampMin="0.0"))
	float DashCooldown = 1.f;

	UPROPERTY(EditAnywhere, Category="Locomotion|Dash")
	UAnimMontage* DashMontage;

	UPROPERTY(EditAnywhere, Category="Camera|Dash", meta=(ClampMin="5.0", ClampMax="170.0"))
	float DashFOV = 105.f;

	float NextDashTime = 0.f;
	FTimerHandle DashFOVTimer;
	
	//Camera
	UPROPERTY(EditAnywhere, Category="Camera|Aim")
	float DefaultSpringArmLength = 400.f;
	UPROPERTY(EditAnywhere, Category="Camera|Aim")
	float AimSpringArmLength = 70.f;
	UPROPERTY(EditAnywhere, Category="Camera|Aim")
	FVector DefaultSpringArmSocketOffset = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, Category="Camera|Aim")
	FVector AimSpringArmSocketOffset = FVector(0.f, 40.f, 50.f);
	UPROPERTY(EditAnywhere, Category="Camera|Aim")
	float CameraAimIntrpRate = 15.f;
	UPROPERTY(EditAnywhere, Category="Camera|Aim")
	float FOVChangeRate = 15.f;
	
	UPROPERTY(EditAnywhere, Category="Camera|Flying")
	float FlyingFOV = 110.f;

private:
	UPROPERTY(VisibleAnywhere)
	float DefaultFOV;
	
	UPROPERTY(VisibleAnywhere)
	USpringArmComponent* SpringArm;
	
	UPROPERTY(VisibleAnywhere)
	UCameraComponent* Camera;
	
private:
	void SetMoveCamera();
	void SetFlyingCamera();
	void SetHoverCamera();
	
	void InterpolateFOV(float DeltaTime);
	void InterpolateCamera(float DeltaTime);

	
#pragma endregion 
	
#pragma region Flying
	
private:
	UPROPERTY(EditAnywhere, Category="Flying")
	float FlyingSpeed = 800.f;
	
	UPROPERTY(EditAnywhere, Category="Flying")
	float FlyingBreaking = 600.f;
	
	UPROPERTY(EditAnywhere, Category="Flying")
	float HoveringSpeed = 200.f;

	// Lower = slower to reach full speed, feels heavier
	UPROPERTY(EditAnywhere, Category="Flying", meta=(ClampMin="0.0"))
	float FlyingAcceleration = 1000.f;

	// Slowdown in flight when no move input
	UPROPERTY(EditAnywhere, Category="Flying", meta=(ClampMin="0.0"))
	float FlightBraking = 400.f;

	// Body yaw speed in flight, deg/s
	UPROPERTY(EditAnywhere, Category="Flying", meta=(ClampMin="0.0"))
	float FlyingTurnRate = 200.f;

#pragma endregion 
	
protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Lancer")
	ELancerMovementMode LancerMovementMode = ELancerMovementMode::Walking;
	
private:
	UCharacterMovementComponent* MovementComponent;
	
private:
	float CachedRunSpeed;
	float CachedAcceleration;
	float CachedTurnRate;
	float TargetMaxSpeed;
	float TargetSpringArmLength;
	float TargetFOV;
	FVector TargetSpringArmSocketOffset;
	
	bool Sprinting;
	bool Aiming;

protected:
	virtual void BeginPlay() override;

public:	
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	
private:
	void PlayerCameraAndRotationSetup();
	void InitEnhanceInput();
	void SetLancerMode(ELancerMovementMode NewMode);
	
	void HandleMovement(float Right, float Forward);
	void HandleLook(float Yaw, float Pitch);
	void InterpolateMaxVelocity(float DeltaTime);

	
	
	
#pragma region Getters
	
public: 
	float GetSprintSpeed() const
	{
		return SprintSpeed;
	}
	bool IsSprinting() const
	{
		return Sprinting;
	}
	bool IsAiming() const
	{
		return Aiming;
	}
	float GetFlyingSpeed() const
	{
		return FlyingSpeed;
	}
	bool IsFlying() const
	{
		return LancerMovementMode == ELancerMovementMode::Flying;
	}
	bool IsHovering() const
	{
		return LancerMovementMode == ELancerMovementMode::Hovering;
	}
	
#pragma endregion 

};
