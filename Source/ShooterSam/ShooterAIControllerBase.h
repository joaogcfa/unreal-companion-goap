// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "ShooterSamCharacter.h"
#include "ShooterAIControllerBase.generated.h"


UCLASS(Abstract)
class SHOOTERSAM_API AShooterAIControllerBase : public AAIController
{
	GENERATED_BODY()

public:
	AShooterSamCharacter* PlayerCharacter;
	AShooterSamCharacter* MyCharacter;

	virtual void StartBehaviorTree(AShooterSamCharacter* Player);

	virtual void CommandMoveTo(const FVector& Location) {}
	virtual void ClearCommand() {}

	virtual void CommandAttack(AShooterSamCharacter* Target, const FVector& Location) { CommandMoveTo(Location); }

protected:
	virtual UBehaviorTree* GetAIBehaviorTree() const PURE_VIRTUAL(AShooterAIControllerBase::GetAIBehaviorTree, return nullptr;);
};
