// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ShooterAIControllerBase.h"
#include "CompanionConfig.h"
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


protected:
	virtual UBehaviorTree* GetAIBehaviorTree() const override { return nullptr; }

	virtual void BeginPlay() override;


	UPROPERTY()
	AShooterSamCharacter* Grunt = nullptr;

	UPROPERTY()
	AShooterSamCharacter* Armoured = nullptr;
};