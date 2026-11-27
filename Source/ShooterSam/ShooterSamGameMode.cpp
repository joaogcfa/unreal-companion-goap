// Copyright Epic Games, Inc. All Rights Reserved.

#include "ShooterSamGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "ShooterSamCharacter.h"
#include "ShooterAIControllerBase.h"

AShooterSamGameMode::AShooterSamGameMode()
{
	// stub
}

void AShooterSamGameMode::BeginPlay()
{
	Super::BeginPlay();

	AShooterSamCharacter* PlayerCharacter = Cast<AShooterSamCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));

	TArray<AActor*> AIControllerActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AShooterAIControllerBase::StaticClass(), AIControllerActors);

	for (AActor* Actor : AIControllerActors)
	{
		if (AShooterAIControllerBase* AIController = Cast<AShooterAIControllerBase>(Actor))
		{
			AIController->StartBehaviorTree(PlayerCharacter);
		}
	}
}
