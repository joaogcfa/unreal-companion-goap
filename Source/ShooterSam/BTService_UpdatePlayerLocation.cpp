// Fill out your copyright notice in the Description page of Project Settings.


#include "BTService_UpdatePlayerLocation.h"
#include "CompanionAI.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Kismet/GameplayStatics.h"
#include "ShooterSamCharacter.h"

UBTService_UpdatePlayerLocation::UBTService_UpdatePlayerLocation()
{
	NodeName = TEXT("Update Player Location");
}


void UBTService_UpdatePlayerLocation::TickNode(UBehaviorTreeComponent& OwnerComp,
    uint8* NodeMemory, float DeltaSeconds)
{
    Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

    ACompanionAI* OwnerController = Cast<ACompanionAI>(OwnerComp.GetAIOwner());
    if (!OwnerController) return;

    APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
    UBlackboardComponent* BlackBoard = OwnerComp.GetBlackboardComponent();

    if (PlayerPawn && BlackBoard)
    {
        BlackBoard->SetValueAsVector(GetSelectedBlackboardKey(),
            PlayerPawn->GetActorLocation());
    }
}
