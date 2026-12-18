// Fill out your copyright notice in the Description page of Project Settings.


#include "BTService_PlayerLocationIfSeen.h"

#include "ShooterAI.h"
#include "BehaviorTree/BlackboardComponent.h"

UBTService_PlayerLocationIfSeen::UBTService_PlayerLocationIfSeen()
{
	NodeName = TEXT("Update Player Location If Seen");
}

void UBTService_PlayerLocationIfSeen::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	AShooterAI* OwnerController = Cast<AShooterAI>(OwnerComp.GetAIOwner());
	if (!OwnerController) return;

	UBlackboardComponent* BlackBoard = OwnerController->GetBlackboardComponent();
	APawn* MyPawn = OwnerController->GetPawn();
	if (!BlackBoard || !MyPawn) return;

	// Target = nearest of player / companion that is alive and in sight
	AShooterSamCharacter* Target = nullptr;
	float BestDist = TNumericLimits<float>::Max();

	AShooterSamCharacter* Candidates[] = { OwnerController->PlayerCharacter, OwnerController->Companion };
	for (AShooterSamCharacter* Candidate : Candidates)
	{
		if (!Candidate || !Candidate->IsAlive) continue;
		if (!OwnerController->LineOfSightTo(Candidate)) continue;

		const float Dist = FVector::Dist(MyPawn->GetActorLocation(), Candidate->GetActorLocation());
		if (Dist < BestDist)
		{
			BestDist = Dist;
			Target = Candidate;
		}
	}

	// Whoever shot me in the last 3 s wins over the nearest, if I can still see them
	AShooterSamCharacter* Me = Cast<AShooterSamCharacter>(MyPawn);
	if (Me && Me->LastAttacker && Me->LastAttacker->IsAlive
		&& (Me->LastAttacker == OwnerController->PlayerCharacter || Me->LastAttacker == OwnerController->Companion)
		&& OwnerController->GetWorld()->GetTimeSeconds() - Me->LastHitTime < 3.0f
		&& OwnerController->LineOfSightTo(Me->LastAttacker))
	{
		Target = Me->LastAttacker;
	}

	if (Target)
	{
		BlackBoard->SetValueAsVector(GetSelectedBlackboardKey(), Target->GetActorLocation());
		OwnerController->SetFocus(Target);
	}
	else
	{
		BlackBoard->ClearValue(GetSelectedBlackboardKey());
		OwnerController->ClearFocus(EAIFocusPriority::Gameplay);
	}
}
