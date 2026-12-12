// Copyright Epic Games, Inc. All Rights Reserved.

#include "ShooterSamGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "ShooterSamCharacter.h"
#include "ShooterAIControllerBase.h"
#include "GoapPlanner.h"

AShooterSamGameMode::AShooterSamGameMode()
{
	// stub
}

void AShooterSamGameMode::BeginPlay()
{
    Super::BeginPlay();
    UE_LOG(LogTemp, Warning, TEXT("ShooterSamGameMode::BeginPlay()"));

    //GoapPlanner goapPlanner;

    //auto RunPlan = [&goapPlanner](const TCHAR* Label, auto Start, auto GoalMask, auto GoalValues)
    //    {
    //        TArray<int32> PlanOut;
    //        float CostOut = 0.f;
    //        goapPlanner.NodesExpanded = 0;

    //        const bool bSuccess = goapPlanner.Plan(Start, GoalMask, GoalValues, PlanOut, CostOut);

    //        UE_LOG(LogTemp, Warning, TEXT("%s H=%d ok=%d cost=%f actions=%d nodes=%d"),
    //            Label, goapPlanner.bUseHeuristic, bSuccess, CostOut, PlanOut.Num(), goapPlanner.NodesExpanded);

    //        for (int32 i = 0; i < PlanOut.Num(); ++i)
    //        {
    //            UE_LOG(LogTemp, Warning, TEXT("%s H=%d   step %d: %s"),
    //                Label, goapPlanner.bUseHeuristic, i, GoapActions[PlanOut[i]].Name);
    //        }
    //    };

    //for (int32 pass = 0; pass < 2; ++pass)
    //{
    //    goapPlanner.bUseHeuristic = (pass == 0);

    //    // Plan 1
    //    RunPlan(TEXT("P1"),
    //        GoapKey::GruntVisible,
    //        GoapKey::GruntDead,
    //        GoapKey::GruntDead);

    //    // Plan 2
    //    RunPlan(TEXT("P2"),
    //        GoapKey::ArmouredVisible,
    //        GoapKey::HasFlankAngle,
    //        GoapKey::HasFlankAngle);

    //    // Plan 3
    //    RunPlan(TEXT("P3"),
    //        GoapKey::GruntVisible | GoapKey::ArmouredVisible,
    //        GoapKey::AtRequestedPosition | GoapKey::ArmouredDead,
    //        GoapKey::AtRequestedPosition | GoapKey::ArmouredDead);

    //    // Plan 3 replan
    //    RunPlan(TEXT("P3-replan"),
    //        GoapKey::GruntVisible | GoapKey::ArmouredVisible | GoapKey::AtRequestedPosition | GoapKey::HasFlankAngle,
    //        GoapKey::AtRequestedPosition | GoapKey::ArmouredDead,
    //        GoapKey::AtRequestedPosition | GoapKey::ArmouredDead);

    //    // Plan 4
    //    RunPlan(TEXT("P4"),
    //        GoapKey::GruntVisible | GoapKey::ArmouredVisible | GoapKey::CoverAvailable,
    //        GoapKey::GruntDead | GoapKey::ArmouredDead | GoapKey::InCover,
    //        GoapKey::GruntDead | GoapKey::ArmouredDead | GoapKey::InCover);
    //}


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
