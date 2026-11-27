// Fill out your copyright notice in the Description page of Project Settings.


#include "BTTaskNode_Shoot.h"

#include "ShooterAIControllerBase.h"

UBTTaskNode_Shoot::UBTTaskNode_Shoot()
{
	NodeName = TEXT("Shoot");
}

EBTNodeResult::Type UBTTaskNode_Shoot::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::ExecuteTask(OwnerComp, NodeMemory);

	// Funciona tanto pro AShooterAI quanto pro ACompanionAI, ja que os dois
	// herdam de AShooterAIControllerBase. A validade do alvo (existe inimigo?
	// consigo ver o player?) e responsabilidade dos decorators/loops da BT,
	// nao dessa task - por isso ela so confere se ha um personagem pra atirar.
	AShooterAIControllerBase* OwnerController = Cast<AShooterAIControllerBase>(OwnerComp.GetAIOwner());
	if (OwnerController && OwnerController->MyCharacter)
	{
		OwnerController->MyCharacter->Shoot();
		return EBTNodeResult::Succeeded;
	}
	return EBTNodeResult::Failed;
}
