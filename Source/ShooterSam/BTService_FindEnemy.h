// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Services/BTService_BlackboardBase.h"
#include "BTService_FindEnemy.generated.h"

/**
 *
 */
UCLASS()
class SHOOTERSAM_API UBTService_FindEnemy : public UBTService_BlackboardBase
{
	GENERATED_BODY()

public:

	UBTService_FindEnemy();

	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category = "AI")
	float SearchRadius = 1500.0f;

	UPROPERTY(EditAnywhere, Category = "AI")
	FName EnemyTag = "Enemy";
};
