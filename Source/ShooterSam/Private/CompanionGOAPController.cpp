// Fill out your copyright notice in the Description page of Project Settings.


#include "CompanionGOAPController.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"
#include "GoapPlanner.h"


namespace
{
	constexpr int32 DebugKeyRunning = 1001;
	constexpr int32 DebugKeyState = 1002;

	const TCHAR* const GoapKeyNames[] =
	{
		TEXT("GruntVisible"),
		TEXT("ArmouredVisible"),
		TEXT("HasFlankAngle"),
		TEXT("AtRequestedPosition"),
		TEXT("WithPlayer"),
		TEXT("CoverAvailable"),
		TEXT("GruntDead"),
		TEXT("ArmouredDead"),
		TEXT("InCover"),
	};

	AShooterSamCharacter* FindFirstWithTag(UWorld* World, const FName Tag)
	{
		TArray<AActor*> Found;
		UGameplayStatics::GetAllActorsWithTag(World, Tag, Found);

		for (AActor* Actor : Found)
		{
			if (AShooterSamCharacter* Character = Cast<AShooterSamCharacter>(Actor))
			{
				return Character;
			}
		}
		return nullptr;
	}

	FString KeysToText(uint16 Bits)
	{
		FString Text;
		for (int32 i = 0; i < UE_ARRAY_COUNT(GoapKeyNames); ++i)
		{
			if (Bits & (1 << i))
			{
				Text += FString(GoapKeyNames[i]) + TEXT("  ");
			}
		}
		if (Text.IsEmpty())
		{
			Text = TEXT("(none)");
		}
		return Text;
	}
}

void ACompanionGOAPController::BeginPlay()
{
	Super::BeginPlay();

	Grunt = FindFirstWithTag(GetWorld(), TEXT("Grunt"));
	Armoured = FindFirstWithTag(GetWorld(), TEXT("Armoured"));
	PlayerCharacter = Cast<AShooterSamCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));

	if (!Grunt)
	{
		UE_LOG(LogTemp, Warning, TEXT("GOAP controller: no actor with tag 'Grunt' found"));
	}
	if (!Armoured)
	{
		UE_LOG(LogTemp, Warning, TEXT("GOAP controller: no actor with tag 'Armoured' found"));
	}
	if (!PlayerCharacter)
	{
		UE_LOG(LogTemp, Warning, TEXT("GOAP controller: player character not found"));
	}
}


ACompanionGOAPController::ACompanionGOAPController()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ACompanionGOAPController::StartBehaviorTree(AShooterSamCharacter* Player)
{
	UE_LOG(LogTemp, Warning, TEXT("GOAP controller: no BT"));
}

uint16 ACompanionGOAPController::BuildWorldState() const
{
	uint16 State = 0;


	if (Grunt && !Grunt->IsAlive)
	{
		State |= GoapKey::GruntDead;
	}
	if (Armoured && !Armoured->IsAlive)
	{
		State |= GoapKey::ArmouredDead;
	}

	if (!Config) {
		UE_LOG(LogTemp, Error, TEXT("Missing Config"));

		return State;
	}


	const APawn* MyPawn = GetPawn();
	if (!MyPawn)
	{
		return State;
	}

	if (PlayerCharacter)
	{
		const float Dist = FVector::Dist(MyPawn->GetActorLocation(), PlayerCharacter->GetActorLocation());
		const bool bWasWithPlayer = (LastState != 0xFFFF) && (LastState & GoapKey::WithPlayer);
		const float Radius = bWasWithPlayer ? Config->WithPlayerRadius * 1.3f : Config->WithPlayerRadius;
		if (Dist < Radius)
		{
			State |= GoapKey::WithPlayer;
		}
	}

	if (Grunt && Grunt->IsAlive &&
		FVector::Dist(MyPawn->GetActorLocation(), Grunt->GetActorLocation()) <= Config->SearchRadius &&
		LineOfSightTo(Grunt))
	{
		State |= GoapKey::GruntVisible;
	}

	if (Armoured && Armoured->IsAlive &&
		FVector::Dist(MyPawn->GetActorLocation(), Armoured->GetActorLocation()) <= Config->SearchRadius &&
		LineOfSightTo(Armoured))
	{
		State |= GoapKey::ArmouredVisible;
	}

	if (Armoured && Armoured->IsAlive)
	{
		const FVector A = Armoured->GetActorLocation();
		const FVector Fwd = Armoured->GetActorForwardVector().GetSafeNormal2D();
		const FVector ToMe = (MyPawn->GetActorLocation() - A).GetSafeNormal2D();
		const float AngleDeg = FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(Fwd, ToMe)));
		if (AngleDeg >= 100.f)
		{
			State |= GoapKey::HasFlankAngle;
		}
	}

	return State;
}

void ACompanionGOAPController::PickGoal(uint16 State)
{
	GoalMask = 0;
	GoalValues = 0;

	if (State & GoapKey::GruntVisible)
	{
		GoalMask |= GoapKey::GruntDead;
		GoalValues |= GoapKey::GruntDead;
	}
	if (State & GoapKey::ArmouredVisible)
	{
		GoalMask |= GoapKey::ArmouredDead;
		GoalValues |= GoapKey::ArmouredDead;
	}

	// No enemy visible: stay with the player
	if (GoalMask == 0)
	{
		GoalMask = GoapKey::WithPlayer;
		GoalValues = GoapKey::WithPlayer;
	}
}

void ACompanionGOAPController::StopCurrentAction()
{
	StopMovement();
	ClearFocus(EAIFocusPriority::Gameplay);
	CurrentAction = -1;
}

void ACompanionGOAPController::StartAction(int32 ActionId)
{
	CurrentAction = ActionId;
	FireTimer = 0.0f;

	switch (ActionId)
	{
	case GoapActionId::ShootGrunt:
		if (Grunt)
		{
			SetFocus(Grunt);
		}
		break;

	case GoapActionId::RegroupToPlayer:
		if (PlayerCharacter && Config)
		{
			MoveToActor(PlayerCharacter, Config->WithPlayerRadius * 0.5f);
		}
		break;

	case GoapActionId::Flank:
	{
		APawn* MyPawn = GetPawn();
		if (!MyPawn || !Armoured) break;

		const FVector A = Armoured->GetActorLocation();
		const FVector Fwd = Armoured->GetActorForwardVector().GetSafeNormal2D();
		const FVector Right = Armoured->GetActorRightVector().GetSafeNormal2D();
		const FVector ToMe = (MyPawn->GetActorLocation() - A).GetSafeNormal2D();
		const float Side = FVector::DotProduct(ToMe, Right) >= 0.f ? 1.f : -1.f;
		MoveToLocation(A - Fwd * 400.f + Right * Side * 300.f, 50.f);
		SetFocus(Armoured);
		break;
	}

	case GoapActionId::ShootArmoured:
		if (Armoured)
		{
			SetFocus(Armoured);
		}
		break;

	default:
		UE_LOG(LogTemp, Warning, TEXT("GOAP controller: action %s not implemented yet"), GoapActions[ActionId].Name);
		break;
	}
}

void ACompanionGOAPController::RunCurrentAction(float DeltaTime)
{
	if (CurrentAction == GoapActionId::ShootGrunt || CurrentAction == GoapActionId::ShootArmoured)
	{
		FireTimer += DeltaTime;

		if (Config && FireTimer >= Config->FireInterval)
		{
			FireTimer = 0.0f;

			AShooterSamCharacter* Me = Cast<AShooterSamCharacter>(GetPawn());
			if (Me)
			{
				Me->Shoot();
			}
		}
	}

	// RegroupToPlayer: nothing to do per tick, MoveToActor was called once in StartAction
}

void ACompanionGOAPController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!GEngine)
	{
		return;
	}

	GEngine->AddOnScreenDebugMessage(DebugKeyRunning, 0.0f, FColor::Green, TEXT("GOAP controller running"));

	const uint16 State = BuildWorldState();

	GEngine->AddOnScreenDebugMessage(DebugKeyState, 0.0f, FColor::Yellow,
		FString::Printf(TEXT("State: %s"), *KeysToText(State)));

	// Replan once per second
	ReplanTimer += DeltaTime;
	if (ReplanTimer >= 0.2f || State != LastState)
	{
		ReplanTimer = 0.0f;
		LastState = State;

		PickGoal(State);

		FString PlanText;
		TArray<int32> PlanOut;

		if (GoapPlanner::Satisfies(State, GoalMask, GoalValues))
		{
			PlanText = TEXT("Plan: goal met");
		}
		else
		{
			float Cost = 0.f;

			if (Planner.Plan(State, GoalMask, GoalValues, PlanOut, Cost))
			{
				PlanText = TEXT("Plan: ");
				for (int32 i = 0; i < PlanOut.Num(); ++i)
				{
					if (i > 0)
					{
						PlanText += TEXT(" \u2192 ");
					}
					PlanText += GoapActions[PlanOut[i]].Name;
				}
				PlanText += FString::Printf(TEXT("   cost=%.1f  nodes=%d"), Cost, Planner.NodesExpanded);
			}
			else
			{
				PlanText = TEXT("Plan: no plan");
				PlanOut.Empty();
			}
		}

		// Switch action: empty/failed plan stops, same first action does nothing, different one restarts
		if (PlanOut.Num() == 0)
		{
			if (CurrentAction != -1)
			{
				StopCurrentAction();
			}
		}
		else if (PlanOut[0] != CurrentAction)
		{
			StopCurrentAction();
			StartAction(PlanOut[0]);
		}

		GEngine->AddOnScreenDebugMessage(1003, 1.5f, FColor::Cyan,
			FString::Printf(TEXT("Goal: %s"), *KeysToText(GoalMask)));
		GEngine->AddOnScreenDebugMessage(1004, 1.5f, FColor::Orange, PlanText);
	}

	RunCurrentAction(DeltaTime);
}
