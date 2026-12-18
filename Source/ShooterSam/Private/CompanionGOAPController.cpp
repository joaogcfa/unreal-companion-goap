// Fill out your copyright notice in the Description page of Project Settings.


#include "CompanionGOAPController.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"
#include "Navigation/PathFollowingComponent.h"
#include "GoapPlanner.h"


namespace
{
	constexpr int32 DebugKeyRunning = 1001;
	constexpr int32 DebugKeyState = 1002;
	constexpr float MoveTimeout = 6.0f;
	constexpr float FailCooldown = 3.0f;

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

	for (int32 i = 0; i < GoapActionId::Count; ++i)
	{
		FailedAt[i] = -100.0f;
	}
}

void ACompanionGOAPController::StartBehaviorTree(AShooterSamCharacter* Player)
{
	UE_LOG(LogTemp, Warning, TEXT("GOAP controller: no BT"));
}

void ACompanionGOAPController::FailCurrentAction(const TCHAR* Reason)
{
	if (CurrentAction == -1)
	{
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("GOAP: %s failed (%s)"), GoapActions[CurrentAction].Name, Reason);

	// Never block Regroup: it's the only action that gives WithPlayer,
	// so blocking it leaves no plan. Just stop; the normal replan tries again.
	if (CurrentAction == GoapActionId::RegroupToPlayer)
	{
		StopCurrentAction();
		return;
	}

	// Next flank goes to the other side
	if (CurrentAction == GoapActionId::Flank)
	{
		FlankSide = -LastFlankSide;
	}

	FailedAt[CurrentAction] = GetWorld()->GetTimeSeconds();
	StopCurrentAction();
	ReplanTimer = 1.0f;   // forces a replan on the next Tick
}

void ACompanionGOAPController::CommandMoveTo(const FVector& Location)
{
	bHasOrder = true;
	OrderLocation = Location;
	OrderTarget = nullptr;

	FailedAt[GoapActionId::MoveToRequestedPlace] = -100.0f;

	StopCurrentAction();
	ReplanTimer = 1.0f;

	UE_LOG(LogTemp, Warning, TEXT("GOAP: order Move"));
}

void ACompanionGOAPController::CommandAttack(AShooterSamCharacter* Target, const FVector& Location)
{
	CommandMoveTo(Location);
	if (!Target)
	{
		return;
	}

	OrderTarget = Target;

	if (Target->ActorHasTag(TEXT("Armoured")))
	{
		Armoured = Target;
	}
	else if (Target->ActorHasTag(TEXT("Grunt")))
	{
		Grunt = Target;
	}

	UE_LOG(LogTemp, Warning, TEXT("GOAP: order Attack %s"), *Target->GetName());
}

void ACompanionGOAPController::ClearCommand()
{
	bHasOrder = false;
	OrderTarget = nullptr;

	StopCurrentAction();
	ReplanTimer = 1.0f;

	UE_LOG(LogTemp, Warning, TEXT("GOAP: order cleared (regroup)"));
}

void ACompanionGOAPController::OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result)
{
	Super::OnMoveCompleted(RequestID, Result);

	// Aborted = we stopped it ourselves (StopMovement or switching action), not a failure
	if (Result.IsSuccess() || Result.Code == EPathFollowingResult::Aborted)
	{
		if (Result.IsSuccess() && (CurrentAction == GoapActionId::RegroupToPlayer
			|| CurrentAction == GoapActionId::MoveToRequestedPlace))
		{
			CurrentAction = -1;
		}
		return;
	}

	FailCurrentAction(TEXT("move failed"));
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
		if (Dist < Radius && LineOfSightTo(PlayerCharacter))
		{
			State |= GoapKey::WithPlayer;
		}
	}

	if (bHasOrder && FVector::Dist2D(MyPawn->GetActorLocation(), OrderLocation) < Config->RequestedPosRadius)
	{
		State |= GoapKey::AtRequestedPosition;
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

	if (OrderTarget && !OrderTarget->IsAlive)
	{
		UE_LOG(LogTemp, Warning, TEXT("GOAP: attack target dead, order done"));
		bHasOrder = false;
		OrderTarget = nullptr;
	}

	if (bHasOrder)
	{
		if (OrderTarget)
		{
			const bool bIsArmoured = (OrderTarget == Armoured);
			const uint16 VisibleKey = bIsArmoured ? GoapKey::ArmouredVisible : GoapKey::GruntVisible;
			const uint16 DeadKey = bIsArmoured ? GoapKey::ArmouredDead : GoapKey::GruntDead;

			if (State & VisibleKey)
			{
				GoalMask = DeadKey;
				GoalValues = DeadKey;
			}
			else
			{
				GoalMask = GoapKey::AtRequestedPosition;
				GoalValues = GoapKey::AtRequestedPosition;
			}
		}
		else
		{
			GoalMask = GoapKey::AtRequestedPosition;
			GoalValues = GoapKey::AtRequestedPosition;
		}
		return;
	}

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
	ActionStartTime = GetWorld()->GetTimeSeconds();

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
			const float Acceptance = LineOfSightTo(PlayerCharacter) ? Config->WithPlayerRadius * 0.5f : 50.f;
			if (MoveToActor(PlayerCharacter, Acceptance) == EPathFollowingRequestResult::Failed)
			{
				FailCurrentAction(TEXT("no path"));
			}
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

		const float NearSide = FVector::DotProduct(ToMe, Right) >= 0.f ? 1.f : -1.f;
		const float Side = (FlankSide != 0.f) ? FlankSide : NearSide;
		LastFlankSide = Side;

		SetFocus(Armoured);
		if (MoveToLocation(A - Fwd * 400.f + Right * Side * 300.f, 50.f) == EPathFollowingRequestResult::Failed)
		{
			FailCurrentAction(TEXT("no path"));
		}
		break;
	}

	case GoapActionId::MoveToRequestedPlace:
		if (!bHasOrder || !Config)
		{
			FailCurrentAction(TEXT("no order"));
			break;
		}
		if (MoveToLocation(OrderLocation, 20.f) == EPathFollowingRequestResult::Failed)
		{
			FailCurrentAction(TEXT("no path"));
		}
		break;

	case GoapActionId::ShootArmoured:
		FlankSide = 0.f;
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
	// Move actions that run too long count as failed
	const bool bIsMove = CurrentAction == GoapActionId::Flank
		|| CurrentAction == GoapActionId::MoveToRequestedPlace
		|| CurrentAction == GoapActionId::TakeCover;

	// Orders can be across the map, so they get longer before counting as stuck
	const float Timeout = (CurrentAction == GoapActionId::MoveToRequestedPlace) ? MoveTimeout * 3.0f : MoveTimeout;

	if (bIsMove && GetWorld()->GetTimeSeconds() - ActionStartTime > Timeout)
	{
		FailCurrentAction(TEXT("timeout"));
		return;
	}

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

	FString OrderText = TEXT("Order: none");
	if (bHasOrder)
	{
		OrderText = OrderTarget ? FString::Printf(TEXT("Order: Attack %s"), *OrderTarget->GetName()) : FString(TEXT("Order: Move"));
	}
	GEngine->AddOnScreenDebugMessage(1005, 0.0f, FColor::White, OrderText);

	// Replan once per second
	ReplanTimer += DeltaTime;
	if (ReplanTimer >= 0.2f || State != LastState)
	{
		ReplanTimer = 0.0f;
		LastState = State;

		PickGoal(State);

		// Actions that failed in the last FailCooldown seconds are blocked
		const float Now = GetWorld()->GetTimeSeconds();
		uint16 Blocked = 0;
		for (int32 i = 0; i < GoapActionId::Count; ++i)
		{
			if (Now - FailedAt[i] < FailCooldown)
			{
				Blocked |= (uint16)(1 << i);
			}
		}

		TArray<int32> PlanOut;
		float Cost = 0.f;
		bool bGoalMet = GoapPlanner::Satisfies(State, GoalMask, GoalValues);
		bool bFound = false;

		if (!bGoalMet)
		{
			bFound = Planner.Plan(State, GoalMask, GoalValues, PlanOut, Cost, Blocked);
		}

		// No plan: fall back to staying with the player
		if (!bGoalMet && !bFound && GoalMask != GoapKey::WithPlayer)
		{
			UE_LOG(LogTemp, Warning, TEXT("GOAP: no plan, falling back to WithPlayer"));

			GoalMask = GoapKey::WithPlayer;
			GoalValues = GoapKey::WithPlayer;
			bGoalMet = GoapPlanner::Satisfies(State, GoalMask, GoalValues);

			if (!bGoalMet)
			{
				bFound = Planner.Plan(State, GoalMask, GoalValues, PlanOut, Cost, Blocked);
			}
		}

		FString PlanText;
		if (bGoalMet)
		{
			PlanText = TEXT("Plan: goal met");
		}
		else if (!bFound)
		{
			PlanText = TEXT("Plan: no plan");
		}
		else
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

		// Switch action: empty/failed plan stops, same first action does nothing, different one restarts
		if (PlanOut.Num() == 0)
		{
			const bool bStillWalking = bGoalMet
				&& (CurrentAction == GoapActionId::RegroupToPlayer || CurrentAction == GoapActionId::MoveToRequestedPlace)
				&& GetMoveStatus() == EPathFollowingStatus::Moving;

			if (CurrentAction != -1 && !bStillWalking)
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

	const bool bOnOrder = bHasOrder
		&& (CurrentAction == GoapActionId::MoveToRequestedPlace || CurrentAction == -1);

	if (bOnOrder)
	{
		AShooterSamCharacter* FireTarget = nullptr;
		if (State & GoapKey::GruntVisible)
		{
			FireTarget = Grunt;
		}
		else if (State & GoapKey::ArmouredVisible)
		{
			FireTarget = Armoured;
		}

		if (FireTarget)
		{
			SetFocus(FireTarget);
			FireTimer += DeltaTime;
			if (Config && FireTimer >= Config->FireInterval)
			{
				FireTimer = 0.0f;
				if (AShooterSamCharacter* Me = Cast<AShooterSamCharacter>(GetPawn()))
				{
					Me->Shoot();
				}
			}
		}
		else
		{
			ClearFocus(EAIFocusPriority::Gameplay);
		}
	}
}
