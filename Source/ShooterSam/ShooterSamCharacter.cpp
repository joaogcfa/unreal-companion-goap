// Copyright Epic Games, Inc. All Rights Reserved.

#include "ShooterSamCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "ShooterSam.h"
#include "ShooterSamPlayerController.h"
#include "ShooterAIControllerBase.h"
#include "NavigationSystem.h"
#include "Kismet/GameplayStatics.h"

AShooterSamCharacter::AShooterSamCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

// Called when the game starts or when spawned
void AShooterSamCharacter::BeginPlay()
{
	Super::BeginPlay();

	OnTakeAnyDamage.AddDynamic(this, &AShooterSamCharacter::OnDamageTaken);
	Health = MaxHealth;
	UpdateHUD();

	GetMesh()->HideBoneByName(TEXT("weapon_r"), EPhysBodyOp::PBO_None);

	Gun = GetWorld()->SpawnActor<AGun>(GunClass);

	if (Gun)
	{
		Gun->SetOwner(this);
		Gun->AttachToComponent(GetMesh(), FAttachmentTransformRules::KeepRelativeTransform, TEXT("WeaponSocket"));
		Gun->OwnerController = GetController();
	}
	else
	{
		UE_LOG(LogShooterSam, Error, TEXT("'%s' Failed to spawn gun! Check that the GunClass is set in the character blueprint."), *GetNameSafe(this));
	}

}

void AShooterSamCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AShooterSamCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AShooterSamCharacter::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AShooterSamCharacter::Look);

		// Shooting
		EnhancedInputComponent->BindAction(ShootAction, ETriggerEvent::Started, this, &AShooterSamCharacter::Shoot);

		//Commanding
		EnhancedInputComponent->BindAction(CommandAction, ETriggerEvent::Started, this, &AShooterSamCharacter::Command);
		EnhancedInputComponent->BindAction(CancelCommandAction, ETriggerEvent::Started, this, &AShooterSamCharacter::CancelCommand);

	}
	else
	{
		UE_LOG(LogShooterSam, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AShooterSamCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void AShooterSamCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// route the input
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void AShooterSamCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void AShooterSamCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AShooterSamCharacter::DoJumpStart()
{
	// signal the character to jump
	Jump();
}

void AShooterSamCharacter::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}

void AShooterSamCharacter::Shoot()
{
	if (Gun)Gun->PullTrigger();
}


void AShooterSamCharacter::Command()
{
	AController* MyController = GetController();
	if (!MyController) return;

	// 1. Trace a partir do ponto de vista da camera
	FVector ViewLocation;
	FRotator ViewRotation;
	MyController->GetPlayerViewPoint(ViewLocation, ViewRotation);

	const FVector TraceEnd = ViewLocation + ViewRotation.Vector() * CommandTraceRange;

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	if (!GetWorld()->LineTraceSingleByChannel(Hit, ViewLocation, TraceEnd, ECC_Visibility, Params))
	{
		// Mirou no vazio (ceu, horizonte) - nao ha ordem a dar
		return;
	}

	// 2. Projeta o ponto atingido no NavMesh. Resolve dois problemas de uma vez:
	// se o player mirou numa parede, acha o chao navegavel mais proximo; e
	// garante que o destino e alcancavel pelo aliado.
	UNavigationSystemV1* NavSystem = UNavigationSystemV1::GetCurrent(GetWorld());
	if (!NavSystem) return;

	FNavLocation ProjectedLocation;
	const FVector ProjectionExtent(300.0f, 300.0f, 500.0f);
	if (!NavSystem->ProjectPointToNavigation(Hit.ImpactPoint, ProjectedLocation, ProjectionExtent))
	{
		// Fora do NavMesh - ordem recusada
		return;
	}

	// 3. Marcador visual: so pode haver um em cena
	if (ActiveWayPoint)
	{
		ActiveWayPoint->Destroy();
		ActiveWayPoint = nullptr;
	}

	if (WayPointClass)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ActiveWayPoint = GetWorld()->SpawnActor<AActor>(
			WayPointClass, ProjectedLocation.Location, FRotator::ZeroRotator, SpawnParams);
	}

	// 4. Avisa o companion
	AShooterSamCharacter* HitEnemy = nullptr;
	float BestDist = 100.0f;
	TArray<AActor*> Enemies;
	UGameplayStatics::GetAllActorsWithTag(GetWorld(), TEXT("Enemy"), Enemies);
	for (AActor* Actor : Enemies)
	{
		AShooterSamCharacter* Enemy = Cast<AShooterSamCharacter>(Actor);
		if (!Enemy || !Enemy->IsAlive) continue;

		const float Dist = FMath::PointDistToSegment(Enemy->GetActorLocation(), ViewLocation, Hit.ImpactPoint);
		if (Dist < BestDist)
		{
			BestDist = Dist;
			HitEnemy = Enemy;
		}
	}

	if (HitEnemy && ActiveWayPoint && ActiveWayPoint->GetRootComponent())
	{
		ActiveWayPoint->SetActorEnableCollision(false);
		ActiveWayPoint->GetRootComponent()->SetMobility(EComponentMobility::Movable);
		ActiveWayPoint->Tags.Add(TEXT("WayPoint"));
		ActiveWayPoint->AttachToActor(HitEnemy, FAttachmentTransformRules::KeepWorldTransform);
		ActiveWayPoint->SetActorRelativeLocation(FVector(0.f, 0.f, 100.f));
	}

	if (AShooterAIControllerBase* Companion = GetCompanion())
	{
		if (HitEnemy)
		{
			FVector AttackPoint = ProjectedLocation.Location;
			FNavLocation EnemyNav;
			if (NavSystem->ProjectPointToNavigation(HitEnemy->GetActorLocation(), EnemyNav, ProjectionExtent))
			{
				AttackPoint = EnemyNav.Location;
			}
			Companion->CommandAttack(HitEnemy, AttackPoint);
		}
		else
		{
			Companion->CommandMoveTo(ProjectedLocation.Location);
		}
	}
}

void AShooterSamCharacter::CancelCommand()
{
	// Some com o marcador
	if (ActiveWayPoint)
	{
		ActiveWayPoint->Destroy();
		ActiveWayPoint = nullptr;
	}

	// Limpa a chave. O decorator do ramo de comando cai sozinho e a arvore
	// volta pro comportamento autonomo (seguir / combater).
	if (AShooterAIControllerBase* Companion = GetCompanion())
	{
		Companion->ClearCommand();
	}
}

AShooterAIControllerBase* AShooterSamCharacter::GetCompanion()
{
	if (!CachedCompanion)
	{
		TArray<AActor*> Allies;
		UGameplayStatics::GetAllActorsWithTag(GetWorld(), TEXT("Ally"), Allies);
		for (AActor* Actor : Allies)
		{
			APawn* AllyPawn = Cast<APawn>(Actor);
			if (AllyPawn && AllyPawn != this)
			{
				CachedCompanion = Cast<AShooterAIControllerBase>(AllyPawn->GetController());
				if (CachedCompanion)
				{
					break;
				}
			}
		}
	}
	return CachedCompanion;
}

void AShooterSamCharacter::UpdateHUD()
{
	AShooterSamPlayerController* PlayerController = Cast<AShooterSamPlayerController>(GetController());

	if (PlayerController)
	{
		float NewPercent = Health / MaxHealth;
		if (NewPercent < 0.0f) {
			NewPercent = 0.0f;
		}
		PlayerController->HUDWidget->SetHealthPercent(NewPercent);
	}
}

void AShooterSamCharacter::OnDamageTaken(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{

	if (IsAlive) {
		if (InstigatedBy)
		{
			LastAttacker = Cast<AShooterSamCharacter>(InstigatedBy->GetPawn());
			LastHitTime = GetWorld()->GetTimeSeconds();
		}

		float FinalDamage = Damage;

		if (ActorHasTag(TEXT("Armoured")))
		{
			if (DamageCauser != nullptr) {
				FVector Direction = (DamageCauser->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
				FVector FacingDirection = GetActorForwardVector().GetSafeNormal2D();

				const float CosThreshold = FMath::Cos(FMath::DegreesToRadians(FlankAngleDeg));

				if (FVector::DotProduct(Direction, FacingDirection) > CosThreshold)
				{
					FinalDamage *= FrontDamageMultiplier;
					FrontHits++;
				}

			}
		}

		// Can't do more damage than the health it has left
		const float DamageDone = FMath::Min(FinalDamage, Health);
		HitsTaken++;
		DamageTakenTotal += DamageDone;
		if (InstigatedBy && InstigatedBy->GetPawn() && InstigatedBy->GetPawn()->ActorHasTag(TEXT("Ally")))
		{
			DamageFromAlly += DamageDone;
		}

		Health -= FinalDamage;
		UpdateHUD();
		if (Health <= 0.0f )
		{
			IsAlive = false;
			DeathTime = GetWorld()->GetTimeSeconds();

			TArray<AActor*> Attached;
			GetAttachedActors(Attached);
			for (AActor* Child : Attached)
			{
				if (Child && Child->ActorHasTag(TEXT("WayPoint")))
				{
					Child->Destroy();
				}
			}

			Health = 0.0f;
			GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			DetachFromControllerPendingDestroy();
		}
	}
}
