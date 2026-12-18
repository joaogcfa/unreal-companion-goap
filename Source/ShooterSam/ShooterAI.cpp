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

	// Find the companion once so we can shoot at it too
	TArray<AActor*> Allies;
	UGameplayStatics::GetAllActorsWithTag(GetWorld(), TEXT("Ally"), Allies);
	for (AActor* Actor : Allies)
	{
		AShooterSamCharacter* Ally = Cast<AShooterSamCharacter>(Actor);
		if (Ally && Ally != PlayerCharacter)
		{
			Companion = Ally;
			break;
		}
	}

	if (!Companion)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: no actor with tag 'Ally', enemies will only shoot the player"), *GetName());
	}

	// Initialize blackboard values
	UBlackboardComponent* BlackboardComp = GetBlackboardComponent();
	if (BlackboardComp && PlayerCharacter && MyCharacter)
	{
		BlackboardComp->SetValueAsVector("StartLocation", MyCharacter->GetActorLocation());
	}
}
