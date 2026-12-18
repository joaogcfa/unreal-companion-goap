// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ShooterSamGameMode.generated.h"

class AShooterSamCharacter;

/**
 *  Simple GameMode for a third person game
 */
UCLASS(abstract)
class AShooterSamGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:

	/** Constructor */
	AShooterSamGameMode();

	UPROPERTY(EditAnywhere, Category = "Evaluation")
	bool bRunPlannerTests = false;

	UPROPERTY(EditAnywhere, Category = "Evaluation")
	int32 PlannerTestRepeats = 1000;

	UPROPERTY(EditAnywhere, Category = "Evaluation")
	bool bLogRuns = true;

	UPROPERTY(EditAnywhere, Category = "Evaluation")
	bool bAutoRestart = true;

	UPROPERTY(EditAnywhere, Category = "Evaluation")
	FString Scenario = TEXT("A");

protected:
	virtual void BeginPlay() override;

	void RunPlannerTests();

	void CheckRunEnd();
	void WriteRunRow(bool bCleared);
	void RestartLevel();

	FString GetConditionName();

	FString Condition;
	TWeakObjectPtr<class ACompanionGOAPController> GoapController;
	float AvgSenseUs = -1.0f;
	float AvgPlanUs = -1.0f;
	void SampleTimings();


	float RunStartTime = 0.0f;
	bool bRunLogged = false;

	FTimerHandle CheckTimer;
	FTimerHandle RestartTimer;
};



