// Fill out your copyright notice in the Description page of Project Settings.


#include "CompanionAI.h"
#include "BehaviorTree/BlackboardComponent.h"


void ACompanionAI::BeginPlay()
{
	Super::BeginPlay();
}

void ACompanionAI::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

static const FName CommandedLocationKey = TEXT("CommandedLocation");

void ACompanionAI::CommandMoveTo(const FVector& Location)
{
	UBlackboardComponent* BlackboardComp = GetBlackboardComponent();
	if (BlackboardComp)
	{
		BlackboardComp->SetValueAsVector(CommandedLocationKey, Location);
	}
}

void ACompanionAI::ClearCommand()
{
	UBlackboardComponent* BlackboardComp = GetBlackboardComponent();
	if (BlackboardComp)
	{
		BlackboardComp->ClearValue(CommandedLocationKey);
	}
}
