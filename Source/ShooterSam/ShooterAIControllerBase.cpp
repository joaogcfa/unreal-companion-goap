// Fill out your copyright notice in the Description page of Project Settings.


#include "ShooterAIControllerBase.h"

void AShooterAIControllerBase::StartBehaviorTree(AShooterSamCharacter* Player)
{
	MyCharacter = Cast<AShooterSamCharacter>(GetPawn());

	if (Player)
	{
		PlayerCharacter = Player;
	}

	if (UBehaviorTree* BehaviorTree = GetAIBehaviorTree())
	{
		RunBehaviorTree(BehaviorTree);
	}
}
