// Fill out your copyright notice in the Description page of Project Settings.


#include "CompanionGOAPController.h"
#include "Engine/Engine.h"

ACompanionGOAPController::ACompanionGOAPController()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ACompanionGOAPController::StartBehaviorTree(AShooterSamCharacter* Player)
{
	UE_LOG(LogTemp, Warning, TEXT("GOAP controller: no BT"));
}

void ACompanionGOAPController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(1001, 0.0f, FColor::Green, TEXT("GOAP controller running"));
	}
}
