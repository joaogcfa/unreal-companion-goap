// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ShooterAIControllerBase.h"
#include "CompanionConfig.h"
#include "GoapPlanner.h"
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

	uint16 BuildWorldState() const;

	UPROPERTY(EditDefaultsOnly, Category = "AI") 
	UCompanionConfig* Config;

	void PickGoal(uint16 State);

	void StartAction(int32 ActionId);
	void StopCurrentAction();
	void RunCurrentAction(float DeltaTime);

protected:
	virtual UBehaviorTree* GetAIBehaviorTree() const override { return nullptr; }

	virtual void BeginPlay() override;


	UPROPERTY()
	AShooterSamCharacter* Grunt = nullptr;

	UPROPERTY()
	AShooterSamCharacter* Armoured = nullptr;
	
	GoapPlanner Planner;
	float ReplanTimer = 1.0f; 
	uint16 GoalMask = 0;
	uint16 GoalValues = 0;

	int32 CurrentAction = -1;  
	float FireTimer = 0.0f;

	uint16 LastState = 0xFFFF;
};