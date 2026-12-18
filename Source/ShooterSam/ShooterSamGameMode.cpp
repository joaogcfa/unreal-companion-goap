// Copyright Epic Games, Inc. All Rights Reserved.

#include "ShooterSamGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "ShooterSamCharacter.h"
#include "ShooterAIControllerBase.h"
#include "CompanionAI.h"
#include "CompanionGOAPController.h"
#include "GoapPlanner.h"
#include "Engine/Engine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "TimerManager.h"

namespace
{
	void AppendLine(const FString& Path, const FString& Header, const FString& Line)
	{
		if (!FPaths::FileExists(Path))
		{
			FFileHelper::SaveStringToFile(Header + TEXT("\n"), *Path);
		}
		FFileHelper::SaveStringToFile(Line + TEXT("\n"), *Path,
			FFileHelper::EEncodingOptions::AutoDetect, &IFileManager::Get(), FILEWRITE_Append);
	}

	AShooterSamCharacter* FindPlayer(UWorld* World)
	{
		TArray<AActor*> Found;
		UGameplayStatics::GetAllActorsOfClass(World, AShooterSamCharacter::StaticClass(), Found);
		for (AActor* Actor : Found)
		{
			if (!Actor->ActorHasTag(TEXT("Enemy")) && !Actor->ActorHasTag(TEXT("Ally")))
			{
				return Cast<AShooterSamCharacter>(Actor);
			}
		}
		return nullptr;
	}
}

AShooterSamGameMode::AShooterSamGameMode()
{
	// stub
}

void AShooterSamGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (bRunPlannerTests)
	{
		RunPlannerTests();
	}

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

	if (bLogRuns)
	{
		Condition = GetConditionName();
		RunStartTime = GetWorld()->GetTimeSeconds();
		GetWorldTimerManager().SetTimer(CheckTimer, this, &AShooterSamGameMode::CheckRunEnd, 0.25f, true);
		UE_LOG(LogTemp, Warning, TEXT("EVAL: run started, condition %s"), *Condition);
	}
}

// ---------------------------------------------------------------- planner tests

void AShooterSamGameMode::RunPlannerTests()
{
	struct FTest
	{
		const TCHAR* Name;
		uint16 Start;
		uint16 GoalMask;
	};

	// Same plans as the table in the report. Goal values = goal mask (all goal keys true)
	const FTest Tests[] =
	{
		{ TEXT("P1"), GoapKey::GruntVisible, GoapKey::GruntDead },
		{ TEXT("P2"), GoapKey::ArmouredVisible, GoapKey::HasFlankAngle },
		{ TEXT("P3"), GoapKey::GruntVisible | GoapKey::ArmouredVisible,
			GoapKey::AtRequestedPosition | GoapKey::ArmouredDead },
		{ TEXT("P3-replan"), GoapKey::GruntVisible | GoapKey::ArmouredVisible | GoapKey::AtRequestedPosition | GoapKey::HasFlankAngle,
			GoapKey::AtRequestedPosition | GoapKey::ArmouredDead },
		{ TEXT("P4"), GoapKey::GruntVisible | GoapKey::ArmouredVisible | GoapKey::CoverAvailable,
			GoapKey::GruntDead | GoapKey::ArmouredDead | GoapKey::InCover },
	};

	const FString Path = FPaths::ProjectSavedDir() / TEXT("planner_tests.csv");
	FString Csv = TEXT("Test,Heuristic,Found,Cost,Actions,Plan,Nodes,Repeats,AvgMicroseconds\n");

	GoapPlanner TestPlanner;
	const int32 Repeats = FMath::Max(1, PlannerTestRepeats);

	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		TestPlanner.bUseHeuristic = (Pass == 0);

		for (const FTest& Test : Tests)
		{
			TArray<int32> PlanOut;
			float Cost = 0.f;

			// Once for the plan and the node count
			const bool bFound = TestPlanner.Plan(Test.Start, Test.GoalMask, Test.GoalMask, PlanOut, Cost);
			const int32 Nodes = TestPlanner.NodesExpanded;

			FString PlanText;
			for (int32 i = 0; i < PlanOut.Num(); ++i)
			{
				if (i > 0) PlanText += TEXT(" > ");
				PlanText += GoapActions[PlanOut[i]].Name;
			}

			// Then many times for the timing, one call is too fast to measure on its own
			const double Start = FPlatformTime::Seconds();
			for (int32 r = 0; r < Repeats; ++r)
			{
				TestPlanner.Plan(Test.Start, Test.GoalMask, Test.GoalMask, PlanOut, Cost);
			}
			const double AvgUs = (FPlatformTime::Seconds() - Start) * 1000000.0 / Repeats;

			UE_LOG(LogTemp, Warning, TEXT("PLANNER %s H=%d found=%d cost=%.1f nodes=%d avg=%.3f us  plan: %s"),
				Test.Name, TestPlanner.bUseHeuristic, bFound, Cost, Nodes, AvgUs, *PlanText);

			Csv += FString::Printf(TEXT("%s,%d,%d,%.1f,%d,%s,%d,%d,%.3f\n"),
				Test.Name, TestPlanner.bUseHeuristic ? 1 : 0, bFound ? 1 : 0, Cost, PlanOut.Num(),
				*PlanText, Nodes, Repeats, AvgUs);
		}
	}

	FFileHelper::SaveStringToFile(Csv, *Path);
	UE_LOG(LogTemp, Warning, TEXT("PLANNER tests written to %s"), *FPaths::ConvertRelativePathToFull(Path));
}

// ---------------------------------------------------------------- run logger

FString AShooterSamGameMode::GetConditionName()
{
	TArray<AActor*> Allies;
	UGameplayStatics::GetAllActorsWithTag(GetWorld(), TEXT("Ally"), Allies);

	for (AActor* Actor : Allies)
	{
		APawn* Pawn = Cast<APawn>(Actor);
		if (!Pawn || Pawn->IsPlayerControlled()) continue;

		if (ACompanionGOAPController* Goap = Cast<ACompanionGOAPController>(Pawn->GetController()))
		{
			GoapController = Goap;

			FString Name = TEXT("GOAP");
			if (Goap->Config)
			{
				Name += Goap->Config->bEnableFlank ? TEXT("_Flank") : TEXT("_NoFlank");
				if (!Goap->Config->bUseHeuristic) Name += TEXT("_NoHeuristic");
			}
			return Name;
		}
		if (Cast<ACompanionAI>(Pawn->GetController()))
		{
			return TEXT("BT");
		}
	}
	return TEXT("NoCompanion");
}

void AShooterSamGameMode::SampleTimings()
{
	if (!GoapController.IsValid()) return;

	if (GoapController->SenseCount > 0) AvgSenseUs = GoapController->SenseTimeUs / GoapController->SenseCount;
	if (GoapController->PlanCount > 0) AvgPlanUs = GoapController->PlanTimeUs / GoapController->PlanCount;
}


void AShooterSamGameMode::CheckRunEnd()
{
	if (bRunLogged) return;

	SampleTimings();

	AShooterSamCharacter* Player = FindPlayer(GetWorld());
	if (Player && !Player->IsAlive)
	{
		WriteRunRow(false);
		return;
	}

	TArray<AActor*> Enemies;
	UGameplayStatics::GetAllActorsWithTag(GetWorld(), TEXT("Enemy"), Enemies);
	if (Enemies.Num() == 0) return;

	for (AActor* Actor : Enemies)
	{
		AShooterSamCharacter* Enemy = Cast<AShooterSamCharacter>(Actor);
		if (Enemy && Enemy->IsAlive) return;
	}

	WriteRunRow(true);
}

void AShooterSamGameMode::WriteRunRow(bool bCleared)
{
	bRunLogged = true;
	GetWorldTimerManager().ClearTimer(CheckTimer);

	const float Now = GetWorld()->GetTimeSeconds();

	// Player
	AShooterSamCharacter* Player = FindPlayer(GetWorld());
	const float PlayerDamage = Player ? Player->DamageTakenTotal : -1.f;
	const int32 PlayerDied = (Player && !Player->IsAlive) ? 1 : 0;

	// Companion
	float CompanionDamage = -1.f;
	int32 CompanionDied = 0;
	TArray<AActor*> Allies;
	UGameplayStatics::GetAllActorsWithTag(GetWorld(), TEXT("Ally"), Allies);
	for (AActor* Actor : Allies)
	{
		AShooterSamCharacter* Ally = Cast<AShooterSamCharacter>(Actor);
		if (Ally && Ally != Player)
		{
			CompanionDamage = Ally->DamageTakenTotal;
			CompanionDied = Ally->IsAlive ? 0 : 1;
			break;
		}
	}

	// Enemies. With several armoured ones the hits are summed and the time is the last kill
	int32 GruntCount = 0;
	int32 ArmouredCount = 0;
	int32 ArmouredHits = 0;
	int32 ArmouredFrontHits = 0;
	float ArmouredDamage = 0.f;
	float ArmouredDamageFromAlly = 0.f;
	float LastArmouredDeath = -1.f;
	bool bAllArmouredDead = true;

	TArray<AActor*> Enemies;
	UGameplayStatics::GetAllActorsWithTag(GetWorld(), TEXT("Enemy"), Enemies);
	for (AActor* Actor : Enemies)
	{
		AShooterSamCharacter* Enemy = Cast<AShooterSamCharacter>(Actor);
		if (!Enemy) continue;

		if (Enemy->ActorHasTag(TEXT("Grunt")))
		{
			GruntCount++;
		}
		if (Enemy->ActorHasTag(TEXT("Armoured")))
		{
			ArmouredCount++;
			ArmouredHits += Enemy->HitsTaken;
			ArmouredFrontHits += Enemy->FrontHits;
			ArmouredDamage += Enemy->DamageTakenTotal;
			ArmouredDamageFromAlly += Enemy->DamageFromAlly;
			if (Enemy->IsAlive) bAllArmouredDead = false;
			LastArmouredDeath = FMath::Max(LastArmouredDeath, Enemy->DeathTime);
		}
	}

	const float AvgDamagePerHit = ArmouredHits > 0 ? ArmouredDamage / ArmouredHits : 0.f;
	const float ArmouredKillTime = (ArmouredCount > 0 && bAllArmouredDead) ? LastArmouredDeath - RunStartTime : -1.f;

	// GOAP cost per tick, -1 for the other conditions
	SampleTimings();

	const FString Header = TEXT("Date,Scenario,Condition,Cleared,TimeToClear,PlayerDamage,PlayerDied,CompanionDamage,CompanionDied,")
		TEXT("Grunts,Armoured,ArmouredHits,ArmouredFrontHits,ArmouredDamage,ArmouredDamageFromCompanion,")
		TEXT("AvgDamagePerHit,ArmouredKillTime,AvgSenseMicroseconds,AvgPlanMicroseconds");

	const FString Line = FString::Printf(TEXT("%s,%s,%s,%d,%.2f,%.1f,%d,%.1f,%d,%d,%d,%d,%d,%.1f,%.1f,%.2f,%.2f,%.3f,%.3f"),
		*FDateTime::Now().ToString(), *Scenario.Replace(TEXT(","), TEXT(" ")), *Condition, bCleared ? 1 : 0, Now - RunStartTime,
		PlayerDamage, PlayerDied, CompanionDamage, CompanionDied,
		GruntCount, ArmouredCount, ArmouredHits, ArmouredFrontHits, ArmouredDamage, ArmouredDamageFromAlly,
		AvgDamagePerHit, ArmouredKillTime, AvgSenseUs, AvgPlanUs);

	const FString Path = FPaths::ProjectSavedDir() / TEXT("eval.csv");
	AppendLine(Path, Header, Line);

	UE_LOG(LogTemp, Warning, TEXT("EVAL: %s"), *Line);
	UE_LOG(LogTemp, Warning, TEXT("EVAL: written to %s"), *FPaths::ConvertRelativePathToFull(Path));

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(2001, 5.0f, FColor::Green,
			FString::Printf(TEXT("RUN LOGGED (%s, %s, %.1f s)"), *Condition, bCleared ? TEXT("cleared") : TEXT("player died"), Now - RunStartTime));
	}

	if (bAutoRestart)
	{
		GetWorldTimerManager().SetTimer(RestartTimer, this, &AShooterSamGameMode::RestartLevel, 3.0f, false);
	}
}

void AShooterSamGameMode::RestartLevel()
{
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
}
