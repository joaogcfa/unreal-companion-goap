// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Gun.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "ShooterSamCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class AShooterAIControllerBase;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  A simple player-controllable third person character
 *  Implements a controllable orbiting camera
 */
UCLASS(abstract)
class AShooterSamCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;
	
protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MouseLookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* ShootAction;
	
	
	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* CommandAction;

	/** Cancela a ordem de posicao dada ao aliado */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* CancelCommandAction;

public:

	/** Constructor */
	AShooterSamCharacter();	

protected:

	virtual void BeginPlay() override;

	/** Initialize input action bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

public:

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles look inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoLook(float Yaw, float Pitch);

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

public:

	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }

	void Shoot();

	void Command();

	void CancelCommand();

	UPROPERTY(EditAnywhere, Category = "Command")
	TSubclassOf<AActor> WayPointClass;

	UPROPERTY(EditAnywhere, Category = "Command")
	float CommandTraceRange = 10000.0f;

	UPROPERTY(EditAnywhere, Category = "Armour")
	float FlankAngleDeg = 90;
	
	UPROPERTY(EditAnywhere, Category = "Armour")
	float FrontDamageMultiplier = 0.2;

	UPROPERTY()
	AActor* ActiveWayPoint;

	UPROPERTY()
	AShooterAIControllerBase* CachedCompanion;

	AShooterAIControllerBase* GetCompanion();

	UPROPERTY(EditAnywhere)
	TSubclassOf<AGun> GunClass;

	AGun* Gun;

	void UpdateHUD();

	UPROPERTY(EditAnywhere)
	float MaxHealth = 100.0f;

	float Health;

	UPROPERTY(BlueprintReadOnly)
	bool IsAlive = true;

	// Stats for the evaluation CSV (filled in OnDamageTaken)
	int32 HitsTaken = 0;
	int32 FrontHits = 0;            // hits the armour reduced
	float DamageTakenTotal = 0.0f;  // after the armour multiplier
	float DamageFromAlly = 0.0f;    // part of it that came from the companion
	float DeathTime = -1.0f;        // world time, -1 = still alive

	// Who shot me last. Enemies turn to them (draw fire)
	UPROPERTY()
	AShooterSamCharacter* LastAttacker = nullptr;
	float LastHitTime = -100.0f;

	UFUNCTION()
	void OnDamageTaken(AActor* DamagedActor, float Damage, const class UDamageType* DamageType, class AController* InstigatedBy, AActor* DamageCauser);
};

