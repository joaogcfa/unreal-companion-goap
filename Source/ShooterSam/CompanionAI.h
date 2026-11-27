// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ShooterAIControllerBase.h"
#include "CompanionConfig.h"
#include "CompanionAI.generated.h"

/**
 *
 */
UCLASS()
class SHOOTERSAM_API ACompanionAI : public AShooterAIControllerBase
{
	GENERATED_BODY()

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, Category = "AI")
	UBehaviorTree* CompanionBehaviorTree;

	void CommandMoveTo(const FVector& Location);

	void ClearCommand();

	UPROPERTY(EditDefaultsOnly, Category = "AI")
	UCompanionConfig* Config;


protected:
	virtual UBehaviorTree* GetAIBehaviorTree() const override { return CompanionBehaviorTree; }
};
