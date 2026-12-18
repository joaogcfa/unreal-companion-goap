// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CompanionConfig.generated.h"

/**
 * 
 */
UCLASS(BlueprintType)
class SHOOTERSAM_API UCompanionConfig : public UDataAsset
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, Category = "AI")
	float SearchRadius = 1500.0f;

	UPROPERTY(EditAnywhere, Category = "AI")
	FName EnemyTag = "Enemy";

	UPROPERTY(EditAnywhere, Category = "AI")
	float FireInterval = 1.0f;
	
	
	UPROPERTY(EditAnywhere, Category = "AI")
	float WithPlayerRadius = 400.0f;
	
	UPROPERTY(EditAnywhere, Category = "AI")
	float RequestedPosRadius = 150.0f;
	
	UPROPERTY(EditAnywhere, Category = "AI")
	float CoverSearchRadius = 1000.0f;
	
	UPROPERTY(EditAnywhere, Category = "AI")
	float InCoverRadius = 100.0f;

	UPROPERTY(EditAnywhere, Category = "Flank")
	float FlankAngleDeg = 100.0f;

	UPROPERTY(EditAnywhere, Category = "Flank")
	float FlankBackDistance = 400.0f;

	UPROPERTY(EditAnywhere, Category = "Flank")
	float FlankSideDistance = 300.0f;

	UPROPERTY(EditAnywhere, Category = "Flank")
	bool bEnableFlank = true;

	UPROPERTY(EditAnywhere, Category = "Planner")
	float ReplanInterval = 0.2f;

	UPROPERTY(EditAnywhere, Category = "Planner")
	bool bUseHeuristic = true;

	UPROPERTY(EditAnywhere, Category = "Planner")
	float MoveTimeout = 6.0f;

	UPROPERTY(EditAnywhere, Category = "Planner")
	float FailCooldown = 3.0f;

};
