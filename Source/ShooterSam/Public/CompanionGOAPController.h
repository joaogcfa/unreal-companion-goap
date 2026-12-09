// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ShooterAIControllerBase.h"
#include "CompanionGOAPController.generated.h"

/**
 * 
 */
UCLASS()
class SHOOTERSAM_API ACompanionGOAPController : public AShooterAIControllerBase
{
	GENERATED_BODY()

public:
	ACompanionGOAPController();

	virtual void Tick(float DeltaTime) override;

	virtual void StartBehaviorTree(AShooterSamCharacter* Player) override;

protected:
	virtual UBehaviorTree* GetAIBehaviorTree() const override { return nullptr; }
};