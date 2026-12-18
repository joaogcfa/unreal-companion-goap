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
	void FailCurrentAction(const TCHAR* Reason);
	virtual void OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result) override;

	virtual void CommandMoveTo(const FVector& Location) override;
	virtual void CommandAttack(AShooterSamCharacter* Target, const FVector& Location) override;
	virtual void ClearCommand() override;

	// Timing for the evaluation CSV, summed in microseconds
	double SenseTimeUs = 0.0;
	int32 SenseCount = 0;
	double PlanTimeUs = 0.0;
	int32 PlanCount = 0;

protected:
	virtual UBehaviorTree* GetAIBehaviorTree() const override { return nullptr; }

	virtual void BeginPlay() override;

	void RefreshTargets();
	AShooterSamCharacter* FindBestWithTag(FName Tag) const;


	UPROPERTY()
	AShooterSamCharacter* Grunt = nullptr;

	UPROPERTY()
	AShooterSamCharacter* Armoured = nullptr;
	
	GoapPlanner Planner;
	float ReplanTimer = 1000.0f;
	uint16 GoalMask = 0;
	uint16 GoalValues = 0;

	int32 CurrentAction = -1;  
	float FireTimer = 0.0f;

	uint16 LastState = 0xFFFF;

	float ActionStartTime = 0.0f;
	float FailedAt[GoapActionId::Count];  

	float FlankSide = 0.0f;       // 0 = pick the nearer side, +1 / -1 = forced side
	float LastFlankSide = 1.0f;

	bool bHasOrder = false;
	FVector OrderLocation = FVector::ZeroVector;

	UPROPERTY()
	AShooterSamCharacter* OrderTarget = nullptr;
};