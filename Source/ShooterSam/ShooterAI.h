// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ShooterAIControllerBase.h"

#include "ShooterAI.generated.h"

/**
 *
 */
UCLASS()
class SHOOTERSAM_API AShooterAI : public AShooterAIControllerBase
{
	GENERATED_BODY()

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:
	UPROPERTY(EditAnywhere)
	UBehaviorTree* EnemyAIBehaviorTree;

	virtual void StartBehaviorTree(AShooterSamCharacter* Player) override;

	// The player's companion (actor tagged "Ally"), found once at start
	UPROPERTY()
	AShooterSamCharacter* Companion = nullptr;

protected:
	virtual UBehaviorTree* GetAIBehaviorTree() const override { return EnemyAIBehaviorTree; }
};
