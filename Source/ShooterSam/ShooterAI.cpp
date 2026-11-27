// Fill out your copyright notice in the Description page of Project Settings.


#include "ShooterAI.h"
#include "Kismet/GameplayStatics.h"
#include "BehaviorTree/BlackboardComponent.h"

void AShooterAI::BeginPlay()
{
	Super::BeginPlay();

}


void AShooterAI::StartBehaviorTree(AShooterSamCharacter* Player)
{
	Super::StartBehaviorTree(Player);

	// Initialize blackboard values
	UBlackboardComponent* BlackboardComp = GetBlackboardComponent();
	if (BlackboardComp && PlayerCharacter && MyCharacter)
	{
		BlackboardComp->SetValueAsVector("StartLocation", MyCharacter->GetActorLocation());
	}
}
