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

	if (PlayerCharacter &&
		FVector::Dist(MyPawn->GetActorLocation(), PlayerCharacter->GetActorLocation()) < Config->WithPlayerRadius)
	{
		State |= GoapKey::WithPlayer;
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

	return State;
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

	FString SetKeys;
	for (int32 i = 0; i < UE_ARRAY_COUNT(GoapKeyNames); ++i)
	{
		if (State & (1 << i))
		{
			SetKeys += FString(GoapKeyNames[i]) + TEXT("  ");
		}
	}
	if (SetKeys.IsEmpty())
	{
		SetKeys = TEXT("(none)");
	}

	GEngine->AddOnScreenDebugMessage(DebugKeyState, 0.0f, FColor::Yellow, FString::Printf(TEXT("State: %s"), *SetKeys));
}
