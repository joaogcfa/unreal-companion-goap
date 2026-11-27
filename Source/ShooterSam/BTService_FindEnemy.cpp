// Fill out your copyright notice in the Description page of Project Settings.


#include "BTService_FindEnemy.h"
#include "CompanionAI.h"
#include "ShooterSamCharacter.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Kismet/KismetSystemLibrary.h"

UBTService_FindEnemy::UBTService_FindEnemy()
{
	NodeName = TEXT("Find Enemy");
}

void UBTService_FindEnemy::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	ACompanionAI* OwnerController = Cast<ACompanionAI>(OwnerComp.GetAIOwner());
	UBlackboardComponent* BlackBoard = OwnerComp.GetBlackboardComponent();
	if (!OwnerController || !BlackBoard) return;

	APawn* MyPawn = OwnerController->GetPawn();
	if (!MyPawn) return;

	UCompanionConfig* Config = OwnerController->Config;
	const float RadiusToUse = Config ? Config->SearchRadius : SearchRadius;
	const FName EnemyTagToUse = Config ? Config->EnemyTag : EnemyTag;

	TArray<AActor*> OverlappedActors;
	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(MyPawn);

	UKismetSystemLibrary::SphereOverlapActors(
		GetWorld(),
		MyPawn->GetActorLocation(),
		RadiusToUse,
		TArray<TEnumAsByte<EObjectTypeQuery>>{ UEngineTypes::ConvertToObjectType(ECC_Pawn) },
		AShooterSamCharacter::StaticClass(),
		ActorsToIgnore,
		OverlappedActors);

	AActor* BestEnemy = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();

	for (AActor* Actor : OverlappedActors)
	{
		if (!Actor || !Actor->ActorHasTag(EnemyTagToUse)) continue;

		AShooterSamCharacter* EnemyCharacter = Cast<AShooterSamCharacter>(Actor);
		if (!EnemyCharacter || !EnemyCharacter->IsAlive) continue;

		if (!OwnerController->LineOfSightTo(Actor)) continue;

		const float DistSq = FVector::DistSquared(MyPawn->GetActorLocation(), Actor->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			BestEnemy = Actor;
		}
	}

	if (BestEnemy)
	{
		BlackBoard->SetValueAsObject(GetSelectedBlackboardKey(), BestEnemy);
		OwnerController->SetFocus(BestEnemy);
	}
	else
	{
		BlackBoard->ClearValue(GetSelectedBlackboardKey());
		OwnerController->ClearFocus(EAIFocusPriority::Gameplay);
	}
}
